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
    char *fd_str = getenv("TERMUX_USB_FD");
    if (fd_str) usb_fd = atoi(fd_str);
    
    if (usb_fd < 0) {
        printf("No USB file descriptor\n");
        return 1;
    }
    
    printf("Testing SET command to enable features...\n");
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t send_data[4] = {0x01, 0x00, 0x00, 0x00};  // Enable command
    uint8_t recv_data[64];
    
    // Try SET command (host-to-device)
    ctrl.bRequestType = 0x41;  // Host-to-device, vendor, interface
    ctrl.bRequest = 0x10;      // Try display control
    ctrl.wValue = 0x0001;      // Enable parameter
    ctrl.wIndex = 0x0000;      // Interface 0
    ctrl.wLength = 4;
    ctrl.data = send_data;
    ctrl.timeout = 500;
    
    printf("Sending SET command 0x10 with enable flag...\n");
    int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    
    if (ret >= 0) {
        printf("✅ SET command successful (%d bytes)\n", ret);
        
        // Now try GET to see if response changed
        ctrl.bRequestType = 0xC1;  // Device-to-host
        ctrl.wLength = 64;
        ctrl.data = recv_data;
        
        printf("Reading response after SET...\n");
        ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        
        if (ret > 0) {
            printf("Response (%d bytes): ", ret);
            for (int i = 0; i < ret && i < 32; i++) {
                printf("%02x ", recv_data[i]);
            }
            printf("\n");
        }
    } else {
        printf("❌ SET command failed: %s\n", strerror(errno));
    }
    
    return 0;
}