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

void log_command_result(FILE *log, int interface, int cmd, int ret, uint8_t *buffer) {
    fprintf(log, "Interface %d, Command 0x%02X: ", interface, cmd);
    if (ret > 0) {
        fprintf(log, "SUCCESS (%d bytes) - ", ret);
        for (int i = 0; i < ret && i < 16; i++) {
            fprintf(log, "%02x ", buffer[i]);
        }
        fprintf(log, "\n");
    } else {
        fprintf(log, "FAILED (%s)\n", strerror(errno));
    }
    fflush(log);
}

int test_interface_commands(int usb_fd, int interface, FILE *log) {
    printf("\n=== Testing Interface %d ===\n", interface);
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    int working_commands = 0;
    
    ctrl.bRequestType = 0xC1;  // Device to host, vendor, interface
    ctrl.wValue = 0x0000;
    ctrl.wIndex = interface;
    ctrl.wLength = 64;
    ctrl.data = buffer;
    ctrl.timeout = 200;  // Longer timeout
    
    // Test critical commands first
    int priority_commands[] = {0x01, 0x02, 0x00, 0x03, 0x04, 0x05, 0x10, 0x20, 0x30, 0x40, 0x50, 0xF0, 0xFF};
    int num_priority = sizeof(priority_commands) / sizeof(priority_commands[0]);
    
    printf("Testing priority commands...\n");
    for (int i = 0; i < num_priority; i++) {
        int cmd = priority_commands[i];
        ctrl.bRequest = cmd;
        memset(buffer, 0, sizeof(buffer));
        
        int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            working_commands++;
            printf("✅ Command 0x%02X: SUCCESS (%d bytes)\n", cmd, ret);
            printf("   Data: ");
            for (int j = 0; j < ret && j < 16; j++) {
                printf("%02x ", buffer[j]);
            }
            printf("\n");
            
            // Check for interesting patterns
            uint32_t header = *(uint32_t*)buffer;
            if (header == 0x52494D55) printf("   -> IMU data packet!\n");
            else if (header == 0x52445350) printf("   -> Display control packet!\n");
            else if (header == 0x52434647) printf("   -> Configuration packet!\n");
            else if (buffer[0] == 0x00 && buffer[1] == 0x40) printf("   -> Telemetry format\n");
            
            log_command_result(log, interface, cmd, ret, buffer);
        } else {
            printf("❌ Command 0x%02X: %s\n", cmd, strerror(errno));
            log_command_result(log, interface, cmd, ret, buffer);
        }
    }
    
    // If we found working commands, test all 256
    if (working_commands > 0) {
        printf("\nFound %d working priority commands. Testing all 256...\n", working_commands);
        
        for (int cmd = 0x00; cmd <= 0xFF && running; cmd++) {
            // Skip if already tested
            int already_tested = 0;
            for (int i = 0; i < num_priority; i++) {
                if (priority_commands[i] == cmd) {
                    already_tested = 1;
                    break;
                }
            }
            if (already_tested) continue;
            
            printf("\rTesting 0x%02X... ", cmd);
            fflush(stdout);
            
            ctrl.bRequest = cmd;
            memset(buffer, 0, sizeof(buffer));
            
            int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
            if (ret > 0) {
                working_commands++;
                printf("\n✅ Command 0x%02X: SUCCESS (%d bytes)\n", cmd, ret);
                log_command_result(log, interface, cmd, ret, buffer);
            }
            
            usleep(5000); // 5ms delay
        }
    }
    
    printf("\nInterface %d: %d working commands found\n", interface, working_commands);
    return working_commands;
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
        printf("Usage: termux-usb -r -E -e './corrected_vendor_scanner' /dev/bus/usb/002/XXX\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("=== Corrected Rokid Max2 Vendor Command Scanner ===\n");
    printf("USB FD: %d\n", usb_fd);
    printf("Testing vendor commands on all interfaces...\n");
    
    FILE *log = fopen("corrected_usb_scan.txt", "w");
    if (!log) {
        perror("Cannot create log file");
        return 1;
    }
    
    fprintf(log, "=== Corrected USB Vendor Command Scan ===\n");
    fprintf(log, "Device: Rokid Max2 (0x04D2:0x2002)\n");
    fprintf(log, "Started: %s\n", ctime(&(time_t){time(NULL)}));
    
    int total_working = 0;
    
    // Test interfaces 0, 1, 2, 3
    for (int interface = 0; interface <= 3; interface++) {
        total_working += test_interface_commands(usb_fd, interface, log);
    }
    
    printf("\n=== FINAL RESULTS ===\n");
    printf("Total working commands across all interfaces: %d\n", total_working);
    
    fprintf(log, "\n=== FINAL RESULTS ===\n");
    fprintf(log, "Total working commands: %d\n", total_working);
    
    fclose(log);
    
    printf("\nDetailed results saved to: corrected_usb_scan.txt\n");
    
    return 0;
}