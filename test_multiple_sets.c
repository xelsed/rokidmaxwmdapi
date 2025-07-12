#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void test_set_command(int usb_fd, uint8_t cmd, uint16_t value, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t send_data[4] = {0x01, 0x00, 0x00, 0x00};
    uint8_t recv_data[64];
    
    printf("\n=== Testing %s (cmd=0x%02X, value=0x%04X) ===\n", desc, cmd, value);
    
    // SET command
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = cmd;
    ctrl.wValue = value;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = send_data;
    ctrl.timeout = 500;
    
    int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    
    if (ret >= 0) {
        printf("✅ SET successful (%d bytes sent)\n", ret);
        
        // GET to verify
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = cmd;
        ctrl.wLength = 64;
        ctrl.data = recv_data;
        
        ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("Response: ");
            for (int i = 0; i < 16 && i < ret; i++) {
                printf("%02x ", recv_data[i]);
            }
            printf("\n");
        }
    } else {
        printf("❌ SET failed: %s\n", strerror(errno));
    }
    
    usleep(100000); // 100ms delay
}

int main(int argc, char *argv[]) {
    int usb_fd = -1;
    char *fd_str = getenv("TERMUX_USB_FD");
    if (fd_str) usb_fd = atoi(fd_str);
    
    if (usb_fd < 0) {
        printf("No USB file descriptor\n");
        return 1;
    }
    
    printf("Testing multiple SET commands on Rokid Max2...\n");
    
    // Test display control commands
    test_set_command(usb_fd, 0x10, 0x0001, "Display ON");
    test_set_command(usb_fd, 0x10, 0x0000, "Display OFF");
    test_set_command(usb_fd, 0x11, 0x0001, "Display brightness?");
    
    // Test configuration commands
    test_set_command(usb_fd, 0x20, 0x0001, "Config enable");
    test_set_command(usb_fd, 0x21, 0x0001, "Config parameter");
    
    // Test sensor commands
    test_set_command(usb_fd, 0x01, 0x0001, "Sensor enable");
    test_set_command(usb_fd, 0x02, 0x0001, "Sensor mode");
    
    // Test potential camera commands
    test_set_command(usb_fd, 0x30, 0x0001, "Camera enable?");
    test_set_command(usb_fd, 0x40, 0x0001, "Unknown feature");
    
    return 0;
}