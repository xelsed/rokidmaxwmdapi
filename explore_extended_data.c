#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void analyze_extended_telemetry(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];  // Large buffer for extended data
    
    printf("=== Analyzing Extended Telemetry ===\n");
    
    // Enable all features first
    uint8_t enable_all[] = {0xFF, 0xFF, 0xFF, 0xFF};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x20;
    ctrl.wValue = 0xFFFF;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = enable_all;
    ctrl.timeout = 500;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    // Set 6DOF mode
    uint8_t mode_6dof[] = {0x06, 0xD0, 0x0F, 0x00};
    ctrl.bRequest = 0x50;
    ctrl.data = mode_6dof;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    // Return to telemetry
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequest = 0x01;
    ctrl.data = telemetry;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    // Try different buffer sizes
    int sizes[] = {64, 128, 256, 512};
    
    for (int i = 0; i < 4; i++) {
        memset(buffer, 0, sizeof(buffer));
        
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x01;
        ctrl.wValue = 0x0000;
        ctrl.wIndex = 0x0000;
        ctrl.wLength = sizes[i];
        ctrl.data = buffer;
        ctrl.timeout = 100;
        
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        
        printf("\nBuffer size %d: ", sizes[i]);
        if (ret > 0) {
            printf("Got %d bytes\n", ret);
            
            // Show first 64 bytes
            printf("Standard data: ");
            for (int j = 0; j < 64 && j < ret; j++) {
                if (j % 16 == 0) printf("\n  ");
                printf("%02x ", buffer[j]);
            }
            printf("\n");
            
            // Check for extended data
            if (ret > 64) {
                int non_zero = 0;
                for (int j = 64; j < ret; j++) {
                    if (buffer[j] != 0) non_zero++;
                }
                
                if (non_zero > 0) {
                    printf("Extended data (%d non-zero bytes):", non_zero);
                    for (int j = 64; j < ret && j < 128; j++) {
                        if (j % 16 == 0) printf("\n  ");
                        printf("%02x ", buffer[j]);
                    }
                    printf("\n");
                    
                    // Analyze extended data structure
                    if (ret >= 128) {
                        printf("\nPotential extended fields:\n");
                        printf("  Bytes 64-67: %02x %02x %02x %02x (header?)\n", 
                               buffer[64], buffer[65], buffer[66], buffer[67]);
                        printf("  Bytes 68-79: ");
                        for (int j = 68; j < 80; j++) printf("%02x ", buffer[j]);
                        printf("(position?)\n");
                        printf("  Bytes 80-91: ");
                        for (int j = 80; j < 92; j++) printf("%02x ", buffer[j]);
                        printf("(orientation?)\n");
                    }
                }
            }
        } else {
            printf("Failed: %s\n", strerror(errno));
        }
    }
    
    // Try command 0x02 for extended data
    printf("\n\n=== Trying command 0x02 ===\n");
    ctrl.bRequest = 0x02;
    ctrl.wLength = 256;
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    if (ret > 64) {
        printf("Got %d bytes from cmd 0x02!\n", ret);
        printf("Extended portion: ");
        for (int i = 64; i < ret && i < 96; i++) {
            if (i % 16 == 0) printf("\n  ");
            printf("%02x ", buffer[i]);
        }
        printf("\n");
    }
}

int main() {
    int usb_fd = -1;
    char *fd_str = getenv("TERMUX_USB_FD");
    if (fd_str) usb_fd = atoi(fd_str);
    
    if (usb_fd < 0) {
        printf("No USB file descriptor\n");
        return 1;
    }
    
    analyze_extended_telemetry(usb_fd);
    
    return 0;
}