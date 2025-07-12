#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

int main(int argc, char *argv[]) {
    int usb_fd = -1;
    
    if (argc > 1) {
        usb_fd = atoi(argv[1]);
    } else {
        char *fd_str = getenv("TERMUX_USB_FD");
        if (fd_str) usb_fd = atoi(fd_str);
    }
    
    if (usb_fd < 0) {
        printf("Usage: termux-usb -r -E -e './simple_interface_test' /dev/bus/usb/002/005\n");
        return 1;
    }
    
    printf("=== Simple Interface Test ===\n");
    printf("USB FD: %d\n", usb_fd);
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    
    // Test commands 0x01 and 0x02 on different interfaces
    for (int interface = 0; interface <= 3; interface++) {
        printf("\n--- Testing Interface %d ---\n", interface);
        
        ctrl.bRequestType = 0xC1;
        ctrl.wValue = 0x0000;
        ctrl.wIndex = interface;
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 1000;
        
        // Test command 0x01
        ctrl.bRequest = 0x01;
        memset(buffer, 0, sizeof(buffer));
        int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        
        if (ret > 0) {
            printf("Command 0x01: SUCCESS (%d bytes)\n", ret);
            printf("Data: ");
            for (int i = 0; i < ret && i < 16; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
        } else {
            printf("Command 0x01: FAILED (%s)\n", strerror(errno));
        }
        
        // Test command 0x02
        ctrl.bRequest = 0x02;
        memset(buffer, 0, sizeof(buffer));
        ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        
        if (ret > 0) {
            printf("Command 0x02: SUCCESS (%d bytes)\n", ret);
            printf("Data: ");
            for (int i = 0; i < ret && i < 16; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
        } else {
            printf("Command 0x02: FAILED (%s)\n", strerror(errno));
        }
    }
    
    return 0;
}