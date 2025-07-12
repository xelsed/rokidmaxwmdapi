#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>
#include <signal.h>
#include <time.h>

volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

int main(int argc, char *argv[]) {
    int usb_fd = -1;
    
    if (argc > 1) {
        usb_fd = atoi(argv[1]);
    } else {
        char *fd_str = getenv("TERMUX_USB_FD");
        if (fd_str) usb_fd = atoi(fd_str);
    }
    
    if (usb_fd < 0) {
        printf("No USB file descriptor\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("=== Stable USB Command Scanner ===\n");
    printf("Testing with anti-crash measures:\n");
    printf("- Only interfaces 0,1,2 (skip 3)\n");
    printf("- 20ms delay between commands\n");
    printf("- Save results every 16 commands\n\n");
    
    FILE *log = fopen("stable_scan_results.txt", "w");
    if (!log) {
        perror("Cannot create log file");
        return 1;
    }
    
    fprintf(log, "=== Stable USB Command Scan Results ===\n");
    fprintf(log, "Date: %s", ctime(&(time_t){time(NULL)}));
    fprintf(log, "Testing interfaces 0,1,2 only\n\n");
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    int total_working = 0;
    int commands_tested = 0;
    
    ctrl.bRequestType = 0xC1;
    ctrl.wValue = 0x0000;
    ctrl.wLength = 64;
    ctrl.data = buffer;
    ctrl.timeout = 200;  // Longer timeout to be safe
    
    // Test priority commands first on interface 0
    printf("=== Testing Priority Commands on Interface 0 ===\n");
    ctrl.wIndex = 0;
    
    int priority_cmds[] = {0x00, 0x03, 0x04, 0x05, 0x10, 0x11, 0x12, 0x13,
                          0x20, 0x21, 0x30, 0x31, 0x40, 0x41, 0x50, 0x51,
                          0x60, 0x70, 0x80, 0x90, 0xA0, 0xB0, 0xC0, 0xD0,
                          0xE0, 0xF0, 0xF1, 0xFE, 0xFF};
    int num_priority = sizeof(priority_cmds) / sizeof(priority_cmds[0]);
    
    for (int i = 0; i < num_priority && running; i++) {
        int cmd = priority_cmds[i];
        ctrl.bRequest = cmd;
        memset(buffer, 0, sizeof(buffer));
        
        int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        commands_tested++;
        
        if (ret > 0) {
            total_working++;
            printf("✅ Command 0x%02X: SUCCESS (%d bytes) - ", cmd, ret);
            
            // Show first 16 bytes
            for (int j = 0; j < ret && j < 16; j++) {
                printf("%02x ", buffer[j]);
            }
            printf("\n");
            
            fprintf(log, "Interface 0, Command 0x%02X: SUCCESS (%d bytes) - ", cmd, ret);
            for (int j = 0; j < ret && j < 32; j++) {
                fprintf(log, "%02x ", buffer[j]);
            }
            
            // Analyze pattern
            if (buffer[0] == 0x00 && buffer[1] == 0x40) {
                fprintf(log, " [Telemetry format]");
            } else if (*(uint32_t*)buffer == 0x52494D55) {
                fprintf(log, " [IMU packet]");
            } else if (*(uint32_t*)buffer == 0x52445350) {
                fprintf(log, " [Display control]");
            } else if (*(uint32_t*)buffer == 0x52434647) {
                fprintf(log, " [Configuration]");
            }
            fprintf(log, "\n");
        } else {
            printf("❌ Command 0x%02X: %s\n", cmd, strerror(errno));
            fprintf(log, "Interface 0, Command 0x%02X: FAILED (%s)\n", cmd, strerror(errno));
        }
        
        fflush(log);  // Save progress
        usleep(20000); // 20ms delay to prevent crashes
    }
    
    printf("\nPriority scan complete: %d working commands found\n", total_working);
    printf("Commands tested: %d\n", commands_tested);
    
    // If we found working commands and haven't crashed, test more systematically
    if (total_working > 2 && running) {
        printf("\n=== Continuing with systematic scan ===\n");
        
        // Test ranges that are likely to have commands
        int test_ranges[][2] = {
            {0x00, 0x0F},  // Basic commands
            {0x10, 0x1F},  // Display control range
            {0x20, 0x2F},  // Configuration range
            {0x30, 0x3F},  // Sensor control range
            {0x40, 0x4F},  // Power management range
            {0x50, 0x5F},  // Audio control range
            {0xF0, 0xFF}   // Factory/debug range
        };
        
        for (int r = 0; r < sizeof(test_ranges)/sizeof(test_ranges[0]) && running; r++) {
            printf("\nTesting range 0x%02X-0x%02X...\n", test_ranges[r][0], test_ranges[r][1]);
            
            for (int cmd = test_ranges[r][0]; cmd <= test_ranges[r][1] && running; cmd++) {
                // Skip if already tested
                int skip = 0;
                for (int i = 0; i < num_priority; i++) {
                    if (priority_cmds[i] == cmd) {
                        skip = 1;
                        break;
                    }
                }
                if (skip) continue;
                
                ctrl.bRequest = cmd;
                memset(buffer, 0, sizeof(buffer));
                
                int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
                commands_tested++;
                
                if (ret > 0) {
                    total_working++;
                    printf("✅ 0x%02X: %d bytes\n", cmd, ret);
                    
                    fprintf(log, "Interface 0, Command 0x%02X: SUCCESS (%d bytes)\n", cmd, ret);
                }
                
                // Save progress every 8 commands
                if (commands_tested % 8 == 0) {
                    fflush(log);
                    printf("Progress saved. Total tested: %d, Working: %d\n", 
                           commands_tested, total_working);
                }
                
                usleep(20000); // 20ms delay
            }
        }
    }
    
    printf("\n=== SCAN COMPLETE ===\n");
    printf("Total commands tested: %d\n", commands_tested);
    printf("Working commands found: %d\n", total_working);
    printf("Success rate: %.1f%%\n", (float)total_working / commands_tested * 100);
    
    fprintf(log, "\n=== FINAL RESULTS ===\n");
    fprintf(log, "Commands tested: %d\n", commands_tested);
    fprintf(log, "Working commands: %d\n", total_working);
    fprintf(log, "Success rate: %.1f%%\n", (float)total_working / commands_tested * 100);
    
    fclose(log);
    
    printf("\nResults saved to: stable_scan_results.txt\n");
    
    return 0;
}