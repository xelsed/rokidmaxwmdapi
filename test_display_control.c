#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void send_command(int fd, uint8_t cmd, uint8_t *data, int len, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    printf("\n=== %s ===\n", desc);
    printf("Sending cmd=0x%02X: ", cmd);
    for (int i = 0; i < len; i++) printf("%02x ", data[i]);
    printf("\n");
    
    // Send SET command
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = cmd;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = len;
    ctrl.data = data;
    ctrl.timeout = 500;
    
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret >= 0) {
        printf("✅ Success (%d bytes)\n", ret);
        
        // Check if display changed
        printf("Check display for any changes...\n");
        usleep(2000000); // 2 second pause
    } else {
        printf("❌ Failed: %s\n", strerror(errno));
    }
}

void reset_telemetry(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t reset[] = {0x00, 0x40, 0xbf, 0x00};
    
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 4;
    ctrl.data = reset;
    ctrl.timeout = 100;
    
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
}

int main() {
    int usb_fd = -1;
    char *fd_str = getenv("TERMUX_USB_FD");
    if (fd_str) usb_fd = atoi(fd_str);
    
    if (usb_fd < 0) {
        printf("No USB file descriptor\n");
        return 1;
    }
    
    printf("Testing display control patterns...\n");
    printf("Watch the Rokid display for changes!\n\n");
    
    // Display power patterns
    uint8_t display_off[] = {0x00, 0x00, 0x00, 0x00};
    send_command(usb_fd, 0x10, display_off, 4, "Display OFF attempt");
    
    uint8_t display_on[] = {0x01, 0x00, 0x00, 0x00};
    send_command(usb_fd, 0x10, display_on, 4, "Display ON attempt");
    
    // Brightness patterns
    uint8_t brightness_min[] = {0x02, 0x00, 0x00, 0x00};
    send_command(usb_fd, 0x11, brightness_min, 4, "Brightness MIN");
    
    uint8_t brightness_mid[] = {0x02, 0x80, 0x00, 0x00};
    send_command(usb_fd, 0x11, brightness_mid, 4, "Brightness MID");
    
    uint8_t brightness_max[] = {0x02, 0xFF, 0x00, 0x00};
    send_command(usb_fd, 0x11, brightness_max, 4, "Brightness MAX");
    
    // 3D mode patterns
    uint8_t mode_2d[] = {0x00, 0x00, 0x00, 0x00};
    send_command(usb_fd, 0x12, mode_2d, 4, "2D Mode");
    
    uint8_t mode_3d[] = {0x01, 0x00, 0x00, 0x00};
    send_command(usb_fd, 0x12, mode_3d, 4, "3D Mode");
    
    uint8_t mode_sbs[] = {0x02, 0x00, 0x00, 0x00};
    send_command(usb_fd, 0x12, mode_sbs, 4, "Side-by-Side Mode");
    
    // IPD adjustment patterns
    uint8_t ipd_narrow[] = {0x03, 0x3C, 0x00, 0x00}; // 60mm
    send_command(usb_fd, 0x13, ipd_narrow, 4, "IPD 60mm");
    
    uint8_t ipd_normal[] = {0x03, 0x41, 0x00, 0x00}; // 65mm
    send_command(usb_fd, 0x13, ipd_normal, 4, "IPD 65mm");
    
    uint8_t ipd_wide[] = {0x03, 0x46, 0x00, 0x00}; // 70mm
    send_command(usb_fd, 0x13, ipd_wide, 4, "IPD 70mm");
    
    // Reset to normal
    reset_telemetry(usb_fd);
    printf("\nDisplay control test complete.\n");
    
    return 0;
}