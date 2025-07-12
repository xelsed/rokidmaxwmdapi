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

void log_result(FILE *log_file, int cmd, int ret, uint8_t *buffer, const char *status) {
    time_t now = time(NULL);
    char *time_str = ctime(&now);
    time_str[strlen(time_str)-1] = 0; // Remove newline
    
    fprintf(log_file, "[%s] Command 0x%02X: %s", time_str, cmd, status);
    if (ret > 0) {
        fprintf(log_file, " (%d bytes)", ret);
        if (ret <= 16) {
            fprintf(log_file, " Data: ");
            for (int i = 0; i < ret; i++) {
                fprintf(log_file, "%02x ", buffer[i]);
            }
        }
    } else if (ret < 0) {
        fprintf(log_file, " Error: %s", strerror(errno));
    }
    fprintf(log_file, "\n");
    fflush(log_file);
}

void analyze_response(int cmd, uint8_t *buffer, int len) {
    if (len < 4) return;
    
    uint32_t header = *(uint32_t*)buffer;
    
    // Check for known protocol headers
    if (header == 0x52494D55) { // "RIMU"
        printf("  -> IMU data packet detected!\n");
    } else if (header == 0x52445350) { // "RDSP" 
        printf("  -> Display control packet detected!\n");
    } else if (header == 0x52434647) { // "RCFG"
        printf("  -> Configuration packet detected!\n");
    } else if (header == 0x52505752) { // "RPWR"
        printf("  -> Power management packet detected!\n");
    } else if (buffer[0] == 0x00 && buffer[1] == 0x40) {
        printf("  -> Standard telemetry format (like cmd 0x01/0x02)\n");
    }
    
    // Check for structured data
    int zero_count = 0;
    int pattern_count = 0;
    for (int i = 0; i < len && i < 32; i++) {
        if (buffer[i] == 0x00) zero_count++;
        if (i > 0 && buffer[i] == buffer[i-1]) pattern_count++;
    }
    
    if (zero_count < len/4 && pattern_count < len/2) {
        printf("  -> Contains structured data (not just zeros/pattern)\n");
    }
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
        printf("Usage: termux-usb -r -E -e './complete_vendor_scanner' /dev/bus/usb/002/XXX\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("=== Complete Rokid Max2 Vendor Command Scanner ===\n");
    printf("USB FD: %d\n", usb_fd);
    printf("Scanning 256 commands (0x00-0xFF)...\n\n");
    
    // Open log file
    FILE *log_file = fopen("usb_scan_results.txt", "w");
    if (!log_file) {
        perror("Cannot create log file");
        return 1;
    }
    
    fprintf(log_file, "=== USB Vendor Command Scan Results ===\n");
    fprintf(log_file, "Device: Rokid Max2 (0x04D2:0x2002)\n");
    fprintf(log_file, "Started: %s\n", ctime(&(time_t){time(NULL)}));
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[256]; // Larger buffer for variable responses
    int working_commands = 0;
    int total_tested = 0;
    
    // Test all 256 commands
    for (int cmd = 0x00; cmd <= 0xFF && running; cmd++) {
        printf("\rTesting command 0x%02X... ", cmd);
        fflush(stdout);
        
        ctrl.bRequestType = 0xC1;  // Device to host, vendor, interface
        ctrl.bRequest = cmd;
        ctrl.wValue = 0x0000;
        ctrl.wIndex = 0x0003;      // Interface 3 (vendor)
        ctrl.wLength = 64;         // Standard request size
        ctrl.data = buffer;
        ctrl.timeout = 100;        // Short timeout
        
        memset(buffer, 0, sizeof(buffer));
        int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        total_tested++;
        
        if (ret > 0) {
            working_commands++;
            printf("✅ SUCCESS (%d bytes)\n", ret);
            
            // Show first 16 bytes
            printf("   Data: ");
            for (int i = 0; i < ret && i < 16; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
            
            // Analyze response
            analyze_response(cmd, buffer, ret);
            
            log_result(log_file, cmd, ret, buffer, "SUCCESS");
            
            // Test variations if this command works
            if (ret == 64) {
                printf("   Testing variations...\n");
                
                // Test different wValue
                for (int val = 1; val <= 3; val++) {
                    ctrl.wValue = val;
                    int ret2 = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
                    if (ret2 > 0 && memcmp(buffer, ctrl.data, ret2) != 0) {
                        printf("   wValue=%d: Different response (%d bytes)\n", val, ret2);
                        log_result(log_file, cmd | (val << 8), ret2, buffer, "VARIANT");
                    }
                }
                ctrl.wValue = 0; // Reset
                
                // Test different wIndex  
                for (int idx = 0; idx <= 2; idx++) {
                    if (idx == 3) continue; // Skip default
                    ctrl.wIndex = idx;
                    int ret2 = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
                    if (ret2 > 0) {
                        printf("   wIndex=%d: Response (%d bytes)\n", idx, ret2);
                        log_result(log_file, cmd | (idx << 12), ret2, buffer, "INDEX_VAR");
                    }
                }
                ctrl.wIndex = 3; // Reset
            }
            
        } else {
            if (errno == ETIMEDOUT) {
                log_result(log_file, cmd, ret, buffer, "TIMEOUT");
            } else if (errno == EPIPE) {
                log_result(log_file, cmd, ret, buffer, "STALL");
            } else {
                log_result(log_file, cmd, ret, buffer, "ERROR");
            }
        }
        
        // Update progress every 16 commands
        if ((cmd + 1) % 16 == 0) {
            printf("\nProgress: %d/256 commands tested, %d working\n", cmd + 1, working_commands);
            
            // Update log file
            FILE *progress_file = fopen("usb_command_enumeration_log.md", "a");
            if (progress_file) {
                fprintf(progress_file, "\n**Progress Update:** %d/256 commands tested, %d working commands found\n", 
                        cmd + 1, working_commands);
                fclose(progress_file);
            }
        }
        
        usleep(10000); // 10ms delay between commands
    }
    
    printf("\n\n=== SCAN COMPLETE ===\n");
    printf("Total commands tested: %d\n", total_tested);
    printf("Working commands found: %d\n", working_commands);
    printf("Success rate: %.1f%%\n", (float)working_commands / total_tested * 100);
    
    // Final log entry
    fprintf(log_file, "\n=== SCAN COMPLETE ===\n");
    fprintf(log_file, "Total tested: %d\n", total_tested);
    fprintf(log_file, "Working: %d\n", working_commands);
    fprintf(log_file, "Success rate: %.1f%%\n", (float)working_commands / total_tested * 100);
    
    fclose(log_file);
    
    printf("\nResults saved to:\n");
    printf("- usb_scan_results.txt (detailed log)\n");
    printf("- usb_command_enumeration_log.md (progress updates)\n");
    
    return 0;
}