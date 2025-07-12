#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>
#include <time.h>

void get_telemetry_rate(int fd, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    int count = 0;
    time_t start = time(NULL);
    
    printf("\n=== %s ===\n", desc);
    printf("Measuring telemetry rate for 2 seconds...\n");
    
    // Reset to telemetry mode first
    uint8_t reset[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 4;
    ctrl.data = reset;
    ctrl.timeout = 100;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    // Count telemetry packets
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 64;
    ctrl.data = buffer;
    
    while (time(NULL) - start < 2) {
        if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) > 0) {
            count++;
        }
        usleep(1000); // 1ms delay
    }
    
    printf("Received %d packets in 2 seconds = %d Hz\n", count, count/2);
    
    // Show sample data
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) > 0) {
        printf("Sample: ");
        for (int i = 0; i < 16; i++) printf("%02x ", buffer[i]);
        printf("\n");
    }
}

void set_imu_config(int fd, uint8_t cmd, uint8_t *config, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    printf("\nConfiguring: %s\n", desc);
    
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = cmd;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = config;
    ctrl.timeout = 500;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
        printf("✅ Configuration sent\n");
        usleep(100000); // 100ms delay
    } else {
        printf("❌ Failed: %s\n", strerror(errno));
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
    
    printf("Testing IMU configuration patterns...\n");
    
    // Baseline measurement
    get_telemetry_rate(usb_fd, "Baseline telemetry rate");
    
    // Try different update rates
    uint8_t rate_50hz[] = {0x32, 0x00, 0x00, 0x00};   // 50 decimal
    set_imu_config(usb_fd, 0x02, rate_50hz, "IMU 50Hz");
    get_telemetry_rate(usb_fd, "After 50Hz config");
    
    uint8_t rate_100hz[] = {0x64, 0x00, 0x00, 0x00};  // 100 decimal
    set_imu_config(usb_fd, 0x02, rate_100hz, "IMU 100Hz");
    get_telemetry_rate(usb_fd, "After 100Hz config");
    
    uint8_t rate_200hz[] = {0xC8, 0x00, 0x00, 0x00};  // 200 decimal
    set_imu_config(usb_fd, 0x02, rate_200hz, "IMU 200Hz");
    get_telemetry_rate(usb_fd, "After 200Hz config");
    
    // Try sensor enable patterns
    uint8_t all_sensors[] = {0x07, 0x00, 0x00, 0x00}; // Accel+Gyro+Mag
    set_imu_config(usb_fd, 0x20, all_sensors, "All sensors enable");
    get_telemetry_rate(usb_fd, "After all sensors");
    
    // Extended data format attempts
    uint8_t extended[] = {0xFF, 0x01, 0x00, 0x00};
    set_imu_config(usb_fd, 0x01, extended, "Extended format");
    get_telemetry_rate(usb_fd, "After extended format");
    
    // Fusion mode
    uint8_t fusion[] = {0x0F, 0x00, 0x00, 0x00};
    set_imu_config(usb_fd, 0x21, fusion, "Sensor fusion");
    get_telemetry_rate(usb_fd, "After fusion mode");
    
    return 0;
}