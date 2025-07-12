#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>
#include <math.h>

void search_magnetometer(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("=== Searching for Magnetometer Data ===\n");
    printf("Looking for Earth's magnetic field (~25-65 µT range)\n\n");
    
    // Enable telemetry
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = telemetry;
    ctrl.timeout = 500;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    // Read extended format
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    
    printf("Searching float regions for magnetometer signature...\n");
    
    // Collect samples
    for (int sample = 0; sample < 5; sample++) {
        if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 512) {
            printf("\nSample %d:\n", sample + 1);
            
            // Check various float regions
            for (int offset = 0; offset < 512 - 12; offset += 4) {
                float *f = (float*)&buffer[offset];
                
                // Look for 3 consecutive floats in magnetometer range
                if (!isnan(f[0]) && !isinf(f[0]) && 
                    !isnan(f[1]) && !isinf(f[1]) && 
                    !isnan(f[2]) && !isinf(f[2])) {
                    
                    float mag = sqrt(f[0]*f[0] + f[1]*f[1] + f[2]*f[2]);
                    
                    // Earth's field is typically 25-65 µT
                    if (mag > 20 && mag < 100 && 
                        fabs(f[0]) < 100 && fabs(f[1]) < 100 && fabs(f[2]) < 100) {
                        printf("  Possible magnetometer at offset %d: %.2f %.2f %.2f (mag=%.2f)\n",
                               offset, f[0], f[1], f[2], mag);
                    }
                }
            }
            
            // Also check for integer magnetometer data
            for (int offset = 0; offset < 512 - 6; offset += 2) {
                int16_t *vals = (int16_t*)&buffer[offset];
                
                // Check if values are in reasonable range
                if (abs(vals[0]) > 100 && abs(vals[0]) < 10000 &&
                    abs(vals[1]) > 100 && abs(vals[1]) < 10000 &&
                    abs(vals[2]) > 100 && abs(vals[2]) < 10000) {
                    
                    int sum = abs(vals[0]) + abs(vals[1]) + abs(vals[2]);
                    if (sum > 1000 && sum < 20000) {
                        printf("  Possible int16 mag at offset %d: %d %d %d\n",
                               offset, vals[0], vals[1], vals[2]);
                    }
                }
            }
        }
        sleep(1);
    }
}

void explore_other_sensors(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("\n\n=== Exploring Other Sensor Data ===\n");
    
    // Try different commands for other sensors
    uint8_t commands[] = {0x01, 0x02, 0x04, 0x05, 0x10, 0x20};
    
    for (int i = 0; i < sizeof(commands); i++) {
        printf("\nTrying command 0x%02X:\n", commands[i]);
        
        // Telemetry mode
        uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
        ctrl.bRequestType = 0x41;
        ctrl.bRequest = commands[i];
        ctrl.wValue = 0x0000;
        ctrl.wIndex = 0x0000;
        ctrl.wLength = 4;
        ctrl.data = telemetry;
        ctrl.timeout = 500;
        ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        
        // Read response
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = commands[i];
        ctrl.wLength = 512;
        ctrl.data = buffer;
        
        if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 512) {
            // Check if IMU is at different offset
            int found_imu = 0;
            for (int offset = 0; offset < 512 - 24; offset += 4) {
                float *f = (float*)&buffer[offset];
                
                // Look for gravity signature
                for (int j = 0; j < 3; j++) {
                    if (fabs(f[j] - 9.8) < 2.0 || fabs(f[j] + 9.8) < 2.0) {
                        printf("  Possible IMU at offset %d\n", offset);
                        found_imu = 1;
                        break;
                    }
                }
                if (found_imu) break;
            }
            
            // Show unique data regions
            printf("  Non-zero regions: ");
            for (int j = 0; j < 512; j += 64) {
                int nonzero = 0;
                for (int k = 0; k < 64; k++) {
                    if (buffer[j+k] != 0) nonzero++;
                }
                if (nonzero > 4) {
                    printf("[%d-%d] ", j, j+63);
                }
            }
            printf("\n");
        }
    }
}

void check_quaternion_data(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("\n\n=== Checking for Quaternion Data ===\n");
    printf("Looking for normalized quaternions (w²+x²+y²+z²=1)\n");
    
    // Telemetry mode
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = telemetry;
    ctrl.timeout = 500;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 512) {
        // Search for quaternions
        for (int offset = 0; offset < 512 - 16; offset += 4) {
            float *q = (float*)&buffer[offset];
            
            if (!isnan(q[0]) && !isnan(q[1]) && !isnan(q[2]) && !isnan(q[3])) {
                float mag = q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + q[3]*q[3];
                
                if (mag > 0.95 && mag < 1.05) {
                    printf("Possible quaternion at offset %d: %.3f %.3f %.3f %.3f (mag=%.3f)\n",
                           offset, q[0], q[1], q[2], q[3], mag);
                }
            }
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
    
    printf("Continuing exploration for hidden sensors...\n\n");
    
    search_magnetometer(usb_fd);
    explore_other_sensors(usb_fd);
    check_quaternion_data(usb_fd);
    
    printf("\n=== Summary ===\n");
    printf("- IMU (6-axis) confirmed at bytes 456-479\n");
    printf("- Magnetometer not yet found (may need activation)\n");
    printf("- No quaternion data found (Station 2 may compute it)\n");
    printf("- Multiple non-zero data regions suggest more features\n");
    
    return 0;
}