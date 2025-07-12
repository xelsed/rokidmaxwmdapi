#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void test_feature(int usb_fd, uint8_t cmd, uint8_t *pattern, int len, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t telemetry[64];
    
    printf("\n=== %s ===\n", desc);
    
    // Set the feature pattern
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = cmd;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = len;
    ctrl.data = pattern;
    ctrl.timeout = 500;
    
    if (ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl) < 0) {
        printf("❌ SET failed\n");
        return;
    }
    
    // Reset to telemetry mode
    uint8_t telemetry_mode[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequest = 0x01;
    ctrl.wLength = 4;
    ctrl.data = telemetry_mode;
    ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    
    // Get telemetry to see if format changed
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 64;
    ctrl.data = telemetry;
    
    usleep(50000); // 50ms delay
    
    int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("Telemetry: ");
        for (int i = 0; i < 24 && i < ret; i++) {
            printf("%02x ", telemetry[i]);
        }
        printf("\n");
        
        // Check for changes
        if (telemetry[3] != 0x00 || telemetry[4] != 0x00) {
            printf("✅ Feature appears to be enabled (bytes 3-4 changed)\n");
        }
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
    
    printf("Exploring feature enable patterns...\n");
    
    // IMU configurations
    uint8_t imu_200hz[] = {0x01, 0xC8, 0x00, 0x00};  // Enable + 200Hz
    test_feature(usb_fd, 0x02, imu_200hz, 4, "IMU 200Hz mode");
    
    // Display configurations
    uint8_t display_3d[] = {0x03, 0x01, 0x00, 0x00};  // 3D mode enable?
    test_feature(usb_fd, 0x10, display_3d, 4, "Display 3D mode");
    
    uint8_t display_brightness[] = {0x02, 0xFF, 0x00, 0x00};  // Max brightness?
    test_feature(usb_fd, 0x11, display_brightness, 4, "Display max brightness");
    
    // Sensor fusion
    uint8_t fusion_enable[] = {0x0F, 0x01, 0x00, 0x00};  // All sensors + fusion
    test_feature(usb_fd, 0x20, fusion_enable, 4, "Sensor fusion enable");
    
    // Camera/tracking
    uint8_t tracking[] = {0x01, 0x01, 0x01, 0x00};  // Enable tracking
    test_feature(usb_fd, 0x30, tracking, 4, "Tracking enable");
    
    // Factory/debug
    uint8_t debug[] = {0xDE, 0xBU, 0x66, 0x00};  // Debug pattern
    test_feature(usb_fd, 0xF0, debug, 4, "Debug mode");
    
    // Extended data format
    uint8_t extended[] = {0xFF, 0x00, 0x40, 0x00};  // Extended telemetry
    test_feature(usb_fd, 0x01, extended, 4, "Extended telemetry format");
    
    // SLAM/6DOF attempt
    uint8_t slam[] = {0x06, 0xD0, 0xF0, 0x00};  // 6DOF pattern
    test_feature(usb_fd, 0x40, slam, 4, "6DOF/SLAM enable");
    
    return 0;
}