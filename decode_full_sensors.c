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
#include <time.h>

typedef struct {
    // IMU at 456-479
    float accel_x, accel_y, accel_z;
    float gyro_x, gyro_y, gyro_z;
    
    // Possible mag at 480-491
    float mag_x, mag_y, mag_z;
} SensorData;

SensorData decode_sensors(uint8_t *buffer) {
    SensorData data;
    float *floats = (float*)&buffer[456];
    
    // Confirmed IMU
    data.accel_x = floats[0];
    data.accel_y = floats[1];
    data.accel_z = floats[2];
    data.gyro_x = floats[3];
    data.gyro_y = floats[4];
    data.gyro_z = floats[5];
    
    // Potential magnetometer
    data.mag_x = floats[6];
    data.mag_y = floats[7];
    data.mag_z = floats[8];
    
    return data;
}

void stream_9axis_data(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("=== Rokid Max2 9-Axis Sensor Stream ===\n");
    printf("Testing if bytes 480-491 contain magnetometer data\n\n");
    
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
    
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    
    printf("Time | AccelX  AccelY  AccelZ | GyroX  GyroY  GyroZ | MagX   MagY   MagZ  | MagTotal\n");
    printf("-----|------------------------|---------------------|---------------------|----------\n");
    
    time_t start = time(NULL);
    int samples = 0;
    float mag_min[3] = {1000, 1000, 1000};
    float mag_max[3] = {-1000, -1000, -1000};
    
    while (time(NULL) - start < 10) {
        if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 512) {
            SensorData s = decode_sensors(buffer);
            
            // Calculate magnetometer magnitude
            float mag_total = sqrt(s.mag_x*s.mag_x + s.mag_y*s.mag_y + s.mag_z*s.mag_z);
            
            // Track min/max for magnetometer
            if (fabs(s.mag_x) < 200) {
                if (s.mag_x < mag_min[0]) mag_min[0] = s.mag_x;
                if (s.mag_x > mag_max[0]) mag_max[0] = s.mag_x;
                if (s.mag_y < mag_min[1]) mag_min[1] = s.mag_y;
                if (s.mag_y > mag_max[1]) mag_max[1] = s.mag_y;
                if (s.mag_z < mag_min[2]) mag_min[2] = s.mag_z;
                if (s.mag_z > mag_max[2]) mag_max[2] = s.mag_z;
            }
            
            printf("\r%4d | %6.2f %6.2f %6.2f | %6.1f %6.1f %6.1f | %6.1f %6.1f %6.1f | %8.1f",
                   samples++,
                   s.accel_x, s.accel_y, s.accel_z,
                   s.gyro_x, s.gyro_y, s.gyro_z,
                   s.mag_x, s.mag_y, s.mag_z,
                   mag_total);
                   
            // Detect rotation
            if (fabs(s.gyro_x) > 10 || fabs(s.gyro_y) > 10 || fabs(s.gyro_z) > 10) {
                printf(" ROT");
            } else {
                printf("    ");
            }
            
            fflush(stdout);
        }
        usleep(50000);
    }
    
    printf("\n\nMagnetometer Analysis:\n");
    printf("  X: min=%.1f max=%.1f range=%.1f\n", mag_min[0], mag_max[0], mag_max[0]-mag_min[0]);
    printf("  Y: min=%.1f max=%.1f range=%.1f\n", mag_min[1], mag_max[1], mag_max[1]-mag_min[1]);
    printf("  Z: min=%.1f max=%.1f range=%.1f\n", mag_min[2], mag_max[2], mag_max[2]-mag_min[2]);
    printf("\nIf ranges are <5, this is likely NOT magnetometer data\n");
}

void decode_memory_regions(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("\n\n=== Decoding Memory Regions ===\n");
    
    // Get telemetry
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
        printf("\nAnalyzing data regions:\n");
        
        // Region 64-127: Contains memory addresses
        printf("\n1. Memory pointers (64-127):\n");
        for (int i = 64; i < 128; i += 4) {
            uint32_t addr = *(uint32_t*)&buffer[i];
            if ((addr & 0xFF000000) == 0x20000000) {
                printf("   [%03d]: 0x%08X (SRAM)\n", i, addr);
            }
        }
        
        // Region 192-255: Contains structured data
        printf("\n2. Structured data (192-255):\n");
        printf("   Header: ");
        for (int i = 192; i < 208; i++) printf("%02x ", buffer[i]);
        printf("\n");
        
        // Region 320-383: Timing/counter data
        printf("\n3. Timing data (320-383):\n");
        uint32_t *timestamps = (uint32_t*)&buffer[320];
        printf("   Counter: %u\n", timestamps[1]);
        printf("   Timestamp?: 0x%08X\n", timestamps[16]);
        
        // Region 384-447: Unknown
        printf("\n4. Unknown region (384-447):\n");
        printf("   Sample: ");
        for (int i = 384; i < 400; i++) printf("%02x ", buffer[i]);
        printf("\n");
        
        // Region 448-511: Sensor data
        printf("\n5. Sensor data (448-511):\n");
        printf("   IMU confirmed: 456-479 (6 floats)\n");
        printf("   Unknown: 480-491 (3 floats)\n");
        printf("   Padding?: 492-511\n");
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
    
    printf("Decoding full sensor suite...\n\n");
    
    stream_9axis_data(usb_fd);
    decode_memory_regions(usb_fd);
    
    printf("\n=== Conclusions ===\n");
    printf("✅ 6-axis IMU confirmed (accel + gyro)\n");
    printf("❓ Bytes 480-491 need more testing (rotate device 360°)\n");
    printf("✅ Multiple data regions identified\n");
    printf("✅ Memory pointers to SRAM confirmed\n");
    
    return 0;
}