#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void test_pattern(int usb_fd, uint8_t cmd, uint8_t *data, int len, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t recv_data[64];
    
    printf("\n=== %s ===\n", desc);
    printf("Sending: ");
    for (int i = 0; i < len; i++) printf("%02x ", data[i]);
    printf("\n");
    
    // SET with data pattern
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = cmd;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = len;
    ctrl.data = data;
    ctrl.timeout = 500;
    
    int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    
    if (ret >= 0) {
        printf("✅ SET successful\n");
        
        // GET to see response
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x01;  // Get telemetry
        ctrl.wLength = 64;
        ctrl.data = recv_data;
        
        ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("Telemetry: ");
            for (int i = 0; i < 16 && i < ret; i++) {
                printf("%02x ", recv_data[i]);
            }
            printf("\n");
        }
    } else {
        printf("❌ Failed: %s\n", strerror(errno));
    }
    
    usleep(200000);
}

int main(int argc, char *argv[]) {
    int usb_fd = -1;
    char *fd_str = getenv("TERMUX_USB_FD");
    if (fd_str) usb_fd = atoi(fd_str);
    
    if (usb_fd < 0) {
        printf("No USB file descriptor\n");
        return 1;
    }
    
    printf("Testing different data patterns...\n");
    
    // Reset to default
    uint8_t reset[] = {0x00, 0x00, 0x00, 0x00};
    test_pattern(usb_fd, 0x01, reset, 4, "Reset to default");
    
    // Try IMU rate configs
    uint8_t rate_200hz[] = {0xC8, 0x00, 0x00, 0x00};  // 200 decimal
    test_pattern(usb_fd, 0x01, rate_200hz, 4, "Set IMU rate 200Hz?");
    
    // Try enable pattern
    uint8_t enable_all[] = {0xFF, 0xFF, 0xFF, 0xFF};
    test_pattern(usb_fd, 0x01, enable_all, 4, "Enable all features?");
    
    // Try specific sensor enables
    uint8_t accel_only[] = {0x01, 0x00, 0x00, 0x00};
    test_pattern(usb_fd, 0x01, accel_only, 4, "Accelerometer only?");
    
    uint8_t gyro_only[] = {0x02, 0x00, 0x00, 0x00};
    test_pattern(usb_fd, 0x01, gyro_only, 4, "Gyroscope only?");
    
    uint8_t mag_only[] = {0x04, 0x00, 0x00, 0x00};
    test_pattern(usb_fd, 0x01, mag_only, 4, "Magnetometer only?");
    
    // Try longer patterns
    uint8_t long_pattern[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
    test_pattern(usb_fd, 0x01, long_pattern, 8, "8-byte pattern");
    
    // Try display control pattern
    uint8_t display_ctrl[] = {0x10, 0x01, 0x00, 0x00};
    test_pattern(usb_fd, 0x10, display_ctrl, 4, "Display control pattern");
    
    return 0;
}