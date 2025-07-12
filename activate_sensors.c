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

int activate_imu(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    printf("=== Activating IMU sensors ===\n");
    
    // Method 1: Simple enable
    uint8_t enable[] = {0x01, 0x00, 0x00, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0x0001;  // Enable
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = enable;
    ctrl.timeout = 500;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
        printf("Method 1: Enable command sent\n");
    }
    
    // Method 2: Sensor power on
    uint8_t power_on[] = {0x50, 0x57, 0x52, 0x31};  // "PWR1"
    ctrl.bRequest = 0x90;  // Power command
    ctrl.data = power_on;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
        printf("Method 2: Power on sent\n");
    }
    
    // Method 3: Start streaming
    uint8_t stream[] = {0x53, 0x54, 0x52, 0x54};  // "STRT"
    ctrl.bRequest = 0x21;
    ctrl.data = stream;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
        printf("Method 3: Start stream sent\n");
    }
    
    // Return to telemetry mode
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequest = 0x01;
    ctrl.data = telemetry;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    return 0;
}

void monitor_imu_data(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    int16_t *accel, *gyro, *mag;
    
    printf("\n=== Monitoring IMU data ===\n");
    printf("Move the device to see sensor values...\n\n");
    
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 64;
    ctrl.data = buffer;
    ctrl.timeout = 100;
    
    time_t start = time(NULL);
    int samples = 0;
    int non_zero_samples = 0;
    
    while (time(NULL) - start < 3) {  // Monitor for 3 seconds
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret >= 64) {
            samples++;
            
            // Check if we have non-zero data
            int non_zero = 0;
            for (int i = 4; i < 40; i++) {
                if (buffer[i] != 0) non_zero++;
            }
            
            if (non_zero > 0) {
                non_zero_samples++;
                
                // Parse IMU data (assuming int16_t format)
                accel = (int16_t*)&buffer[4];
                gyro = (int16_t*)&buffer[10];
                mag = (int16_t*)&buffer[16];
                
                printf("\rAccel: %6d %6d %6d | Gyro: %6d %6d %6d | Mag: %6d %6d %6d",
                       accel[0], accel[1], accel[2],
                       gyro[0], gyro[1], gyro[2],
                       mag[0], mag[1], mag[2]);
                fflush(stdout);
            }
        }
        
        usleep(10000);  // 10ms delay
    }
    
    printf("\n\nSamples: %d total, %d with data (%.1f%%)\n", 
           samples, non_zero_samples, 
           samples > 0 ? (100.0 * non_zero_samples / samples) : 0);
}

void find_working_commands(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[256];
    
    printf("\n=== Finding working sensor commands ===\n");
    
    // Test every command from 0x00 to 0xFF
    for (int cmd = 0; cmd < 256; cmd++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = cmd;
        ctrl.wValue = 0x0000;
        ctrl.wIndex = 0x0000;
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 50;
        
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            // Check for actual sensor data (not echo or zeros)
            int zeros = 0;
            int pattern = 0;
            
            for (int i = 0; i < ret; i++) {
                if (buffer[i] == 0) zeros++;
                if (i > 0 && buffer[i] == buffer[0]) pattern++;
            }
            
            // Interesting if not all zeros and not all same value
            if (zeros < ret - 4 && pattern < ret - 4) {
                printf("CMD 0x%02X: Interesting data! ", cmd);
                for (int i = 0; i < 16 && i < ret; i++) {
                    printf("%02x ", buffer[i]);
                }
                
                // Check if it's IMU format
                if (buffer[0] == 0x00 && buffer[1] == 0x40 && buffer[2] == 0xbf) {
                    printf(" (IMU format)");
                }
                printf("\n");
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
    
    printf("Attempting to activate Rokid Max2 sensors...\n\n");
    
    // Try to activate sensors
    activate_imu(usb_fd);
    
    // Wait a bit for sensors to initialize
    usleep(500000);
    
    // Monitor IMU data
    monitor_imu_data(usb_fd);
    
    // Find all working commands
    find_working_commands(usb_fd);
    
    printf("\n=== Conclusions ===\n");
    printf("If IMU data was all zeros:\n");
    printf("- Sensors might need different activation sequence\n");
    printf("- Could require Station 2 for full activation\n");
    printf("- Android might be blocking sensor access\n");
    printf("- Device might be in low-power mode\n");
    
    return 0;
}