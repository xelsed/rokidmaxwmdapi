#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void read_real_imu_data(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    
    printf("=== Reading actual IMU data ===\n");
    
    // First, ensure we're in telemetry mode
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = telemetry;
    ctrl.timeout = 500;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    // Now read telemetry multiple times
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 64;
    ctrl.data = buffer;
    ctrl.timeout = 100;
    
    printf("Reading 10 samples (move device to see changes):\n");
    
    for (int i = 0; i < 10; i++) {
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret >= 64) {
            printf("Sample %d: ", i + 1);
            
            // Show bytes 4-15 (where IMU data should be)
            for (int j = 4; j < 16; j++) {
                printf("%02x ", buffer[j]);
            }
            
            // Check if data is changing
            static uint8_t last[12];
            int changed = 0;
            for (int j = 4; j < 16; j++) {
                if (buffer[j] != last[j-4]) changed++;
                last[j-4] = buffer[j];
            }
            
            if (changed > 0) {
                printf(" (changed!)");
            }
            printf("\n");
        }
        
        usleep(100000);  // 100ms between samples
    }
}

void check_device_status(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[256];
    
    printf("\n=== Device Status Check ===\n");
    
    // Safe commands we know work
    uint8_t safe_cmds[] = {0x00, 0x01, 0x02, 0x04, 0x05, 0x10, 0x20, 0x80, 0x81, 0xF0};
    
    for (int i = 0; i < sizeof(safe_cmds); i++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = safe_cmds[i];
        ctrl.wValue = 0x0000;
        ctrl.wIndex = 0x0000;
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 100;
        
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("CMD 0x%02X: ", safe_cmds[i]);
            
            // Show first 16 bytes
            for (int j = 0; j < 16 && j < ret; j++) {
                printf("%02x ", buffer[j]);
            }
            
            // Check for ASCII
            int has_ascii = 0;
            for (int j = 0; j < ret && j < 32; j++) {
                if (buffer[j] >= 32 && buffer[j] < 127) {
                    has_ascii = 1;
                    break;
                }
            }
            
            if (has_ascii) {
                printf(" ASCII: ");
                for (int j = 0; j < ret && j < 32; j++) {
                    if (buffer[j] >= 32 && buffer[j] < 127) {
                        printf("%c", buffer[j]);
                    } else if (buffer[j] == 0) {
                        break;
                    }
                }
            }
            
            printf("\n");
        }
    }
}

void test_minimal_activation(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    printf("\n=== Minimal activation sequence ===\n");
    
    // Just try the most basic enable
    uint8_t enable[] = {0x01, 0x00, 0x00, 0x00};
    
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x20;  // Feature enable
    ctrl.wValue = 0x0001;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = enable;
    ctrl.timeout = 500;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
        printf("Feature enable sent\n");
    }
    
    // Return to telemetry
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequest = 0x01;
    ctrl.data = telemetry;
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
    
    printf("Safe exploration after crash...\n\n");
    
    // Check device is responding
    check_device_status(usb_fd);
    
    // Try minimal activation
    test_minimal_activation(usb_fd);
    
    // Read IMU data
    read_real_imu_data(usb_fd);
    
    printf("\n=== Summary ===\n");
    printf("Device crashed during command scan - likely hit cmd 0x03 or similar\n");
    printf("Safe commands: 0x00-0x02, 0x04-0x05, 0x10, 0x20, 0x80-0x85, 0xF0\n");
    printf("Avoid: 0x03 (causes disconnect)\n");
    printf("IMU data appears to be all zeros - sensors may need Station 2 to activate\n");
    
    return 0;
}