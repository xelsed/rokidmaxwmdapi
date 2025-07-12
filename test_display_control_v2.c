#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void test_display_cmd(int fd, uint8_t cmd, uint16_t value, uint8_t *data, int len, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    printf("\n=== %s ===\n", desc);
    printf("CMD=0x%02X VALUE=0x%04X DATA=", cmd, value);
    for (int i = 0; i < len; i++) printf("%02x ", data[i]);
    printf("\n");
    
    // Try different request types
    uint8_t request_types[] = {
        0x21,  // Class, host-to-device, interface
        0x41,  // Vendor, host-to-device, interface  
        0xA1,  // Class, device-to-host, interface
        0x40,  // Vendor, host-to-device, device
    };
    
    for (int i = 0; i < 4; i++) {
        ctrl.bRequestType = request_types[i];
        ctrl.bRequest = cmd;
        ctrl.wValue = value;
        ctrl.wIndex = 0x0000;
        ctrl.wLength = len;
        ctrl.data = data;
        ctrl.timeout = 500;
        
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret >= 0) {
            printf("  Type 0x%02X: ✅ Success\n", request_types[i]);
            usleep(500000); // Wait to see effect
        }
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
    
    printf("Testing display control with corrected understanding...\n");
    printf("Rokid Max2 HAS built-in displays!\n");
    printf("Watch for any display changes...\n\n");
    
    // Common display control patterns
    uint8_t data[8];
    
    // Brightness control attempts
    memset(data, 0, 8);
    data[0] = 0x10;  // Brightness ID
    data[1] = 0x00;  // Minimum
    test_display_cmd(usb_fd, 0x06, 0x0301, data, 4, "Brightness MIN");
    
    data[1] = 0xFF;  // Maximum
    test_display_cmd(usb_fd, 0x06, 0x0301, data, 4, "Brightness MAX");
    
    // Power control
    data[0] = 0x01;
    test_display_cmd(usb_fd, 0x05, 0x0001, data, 1, "Display ON");
    
    data[0] = 0x00;
    test_display_cmd(usb_fd, 0x05, 0x0000, data, 1, "Display OFF");
    
    // HID-style reports
    data[0] = 0x01;  // Report ID
    data[1] = 0xFF;  // Brightness
    test_display_cmd(usb_fd, 0x09, 0x0201, data, 2, "HID Brightness");
    
    // Direct register writes
    data[0] = 0x80;  // Register address
    data[1] = 0xFF;  // Value
    test_display_cmd(usb_fd, 0xB0, 0x0000, data, 2, "Register Write");
    
    // Check if displays are controlled via different interface
    printf("\n=== Trying different interfaces ===\n");
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    for (int iface = 0; iface < 4; iface++) {
        data[0] = 0x01;
        ctrl.bRequestType = 0x41;
        ctrl.bRequest = 0x10;
        ctrl.wValue = 0x0001;
        ctrl.wIndex = iface;  // Different interface
        ctrl.wLength = 1;
        ctrl.data = data;
        ctrl.timeout = 500;
        
        int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        if (ret >= 0) {
            printf("Interface %d: ✅ Accepted\n", iface);
        }
    }
    
    return 0;
}