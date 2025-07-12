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
        printf("Usage: termux-usb -r -E -e './focused_command_scanner' /dev/bus/usb/002/005\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("=== Focused USB Command Scanner ===\n");
    printf("Testing all 256 commands on interfaces 0, 1, 2\n\n");
    
    FILE *log = fopen("complete_vendor_commands.txt", "w");
    if (!log) {
        perror("Cannot create log file");
        return 1;
    }
    
    fprintf(log, "=== Complete USB Vendor Command Discovery ===\n");
    fprintf(log, "Device: Rokid Max2 (0x04D2:0x2002)\n");
    fprintf(log, "Date: %s\n", ctime(&(time_t){time(NULL)}));
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    int total_working = 0;
    
    ctrl.bRequestType = 0xC1;
    ctrl.wValue = 0x0000;
    ctrl.wLength = 64;
    ctrl.data = buffer;
    ctrl.timeout = 100;
    
    // Test interfaces 0, 1, 2 (skip 3 - confirmed not working)
    for (int interface = 0; interface <= 2; interface++) {
        printf("=== Testing Interface %d ===\n", interface);
        fprintf(log, "\n=== Interface %d Results ===\n", interface);
        
        ctrl.wIndex = interface;
        int interface_working = 0;
        
        for (int cmd = 0x00; cmd <= 0xFF && running; cmd++) {
            printf("\rInterface %d: Testing 0x%02X (%d/256)... ", interface, cmd, cmd + 1);
            fflush(stdout);
            
            ctrl.bRequest = cmd;
            memset(buffer, 0, sizeof(buffer));
            
            int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
            
            if (ret > 0) {
                interface_working++;
                total_working++;
                
                printf("\n✅ Command 0x%02X: SUCCESS (%d bytes)\n", cmd, ret);
                
                // Log detailed results
                fprintf(log, "Command 0x%02X: SUCCESS (%d bytes) - ", cmd, ret);
                for (int i = 0; i < ret && i < 32; i++) {
                    fprintf(log, "%02x ", buffer[i]);
                }
                fprintf(log, "\n");
                
                // Check for interesting patterns
                uint32_t header = *(uint32_t*)buffer;
                if (header == 0x52494D55) {
                    printf("   -> IMU data packet detected!\n");
                    fprintf(log, "   Pattern: IMU data packet\n");
                } else if (header == 0x52445350) {
                    printf("   -> Display control packet detected!\n");
                    fprintf(log, "   Pattern: Display control packet\n");
                } else if (header == 0x52434647) {
                    printf("   -> Configuration packet detected!\n");
                    fprintf(log, "   Pattern: Configuration packet\n");
                } else if (buffer[0] == 0x00 && buffer[1] == 0x40) {
                    printf("   -> Telemetry format (like 0x01/0x02)\n");
                    fprintf(log, "   Pattern: Standard telemetry\n");
                } else if (ret > 8) {
                    // Check for structured data
                    int zeros = 0;
                    for (int i = 0; i < ret; i++) {
                        if (buffer[i] == 0) zeros++;
                    }
                    if (zeros < ret * 0.8) {
                        printf("   -> Contains structured data\n");
                        fprintf(log, "   Pattern: Structured data\n");
                    }
                }
            } else {
                // Log failures for interesting commands
                if (cmd == 0x00 || cmd == 0x03 || cmd == 0x10 || cmd == 0x20 || 
                    cmd == 0x30 || cmd == 0x40 || cmd == 0x50 || cmd == 0xF0 || cmd == 0xFF) {
                    fprintf(log, "Command 0x%02X: FAILED (%s)\n", cmd, strerror(errno));
                }
            }
            
            usleep(2000); // 2ms delay
        }
        
        printf("\nInterface %d complete: %d working commands\n", interface, interface_working);
        fprintf(log, "Interface %d total: %d working commands\n", interface, interface_working);
    }
    
    printf("\n=== FINAL RESULTS ===\n");
    printf("Total working commands across all interfaces: %d\n", total_working);
    printf("Results saved to: complete_vendor_commands.txt\n");
    
    fprintf(log, "\n=== FINAL SUMMARY ===\n");
    fprintf(log, "Total working commands: %d\n", total_working);
    fprintf(log, "Scan completed: %s", ctime(&(time_t){time(NULL)}));
    
    fclose(log);
    
    return 0;
}