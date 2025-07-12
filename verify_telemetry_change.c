#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void get_telemetry(int usb_fd, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t recv_data[64];
    
    printf("\n%s:\n", desc);
    
    // Use the original working telemetry command
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 64;
    ctrl.data = recv_data;
    ctrl.timeout = 100;
    
    int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    
    if (ret > 0) {
        printf("Data (%d bytes): ", ret);
        for (int i = 0; i < ret && i < 32; i++) {
            printf("%02x ", recv_data[i]);
        }
        printf("\n");
        
        // Check if it's the normal telemetry format
        if (recv_data[0] == 0x00 && recv_data[1] == 0x40 && recv_data[2] == 0xbf) {
            printf("✅ Normal telemetry format detected\n");
        } else {
            printf("⚠️  Different format - configuration echo\n");
        }
    } else {
        printf("❌ Failed: %s\n", strerror(errno));
    }
}

int main(int argc, char *argv[]) {
    int usb_fd = -1;
    char *fd_str = getenv("TERMUX_USB_FD");
    if (fd_str) usb_fd = atoi(fd_str);
    
    if (usb_fd < 0) {
        printf("No USB file descriptor\n");
        return 1;
    }
    
    printf("Verifying telemetry format changes...\n");
    
    // First, set a configuration
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t config[] = {0xAA, 0xBB, 0xCC, 0xDD};
    
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x20;  // Config command
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = config;
    ctrl.timeout = 500;
    
    printf("Setting configuration: AA BB CC DD\n");
    ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    
    // Get telemetry with different commands
    get_telemetry(usb_fd, "Command 0x01 (should show config echo)");
    
    // Try command 0x02
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x02;
    ctrl.wLength = 64;
    uint8_t data2[64];
    ctrl.data = data2;
    
    printf("\nCommand 0x02:\n");
    int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("Data: ");
        for (int i = 0; i < 16; i++) printf("%02x ", data2[i]);
        printf("\n");
    }
    
    // Try to reset
    printf("\nResetting to telemetry mode...\n");
    uint8_t reset[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 4;
    ctrl.data = reset;
    ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    
    get_telemetry(usb_fd, "After reset attempt");
    
    return 0;
}