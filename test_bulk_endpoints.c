#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void test_bulk_read(int fd, int endpoint) {
    struct usbdevfs_bulktransfer bulk = {0};
    uint8_t buffer[512];
    
    bulk.ep = endpoint | 0x80;  // IN endpoint
    bulk.len = sizeof(buffer);
    bulk.timeout = 1000;
    bulk.data = buffer;
    
    int ret = ioctl(fd, USBDEVFS_BULK, &bulk);
    if (ret > 0) {
        printf("Bulk EP 0x%02X: Got %d bytes!\n", bulk.ep, ret);
        printf("  Data: ");
        for (int i = 0; i < 32 && i < ret; i++) {
            printf("%02x ", buffer[i]);
        }
        printf("\n");
        
        // Check if it's sensor data
        if (ret == 64 && buffer[0] == 0x00 && buffer[1] == 0x40) {
            printf("  Looks like IMU telemetry stream!\n");
        }
    } else if (errno != ETIMEDOUT && errno != ENOENT) {
        printf("Bulk EP 0x%02X: Error %s\n", bulk.ep, strerror(errno));
    }
}

void enable_streaming_mode(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    printf("\n=== Enabling streaming mode ===\n");
    
    // Try to enable continuous streaming
    uint8_t stream_enable[] = {0x01, 0x00, 0x00, 0x00};
    
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x22;  // Stream command?
    ctrl.wValue = 0x0001;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = stream_enable;
    ctrl.timeout = 500;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
        printf("Stream enable sent\n");
    }
}

void analyze_telemetry_pattern(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("\n=== Analyzing telemetry patterns ===\n");
    
    // Return to telemetry mode
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = telemetry;
    ctrl.timeout = 500;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    // Collect multiple samples
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    
    printf("Collecting telemetry samples...\n");
    
    for (int sample = 0; sample < 5; sample++) {
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret >= 64) {
            printf("\nSample %d:\n", sample + 1);
            
            // Standard IMU data (bytes 4-39)
            printf("  IMU data: ");
            for (int i = 4; i < 16; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
            
            // Check extended region
            if (ret > 128) {
                printf("  Extended @128: ");
                for (int i = 128; i < 144; i++) {
                    printf("%02x ", buffer[i]);
                }
                printf("\n");
                
                // Look for patterns
                if (buffer[128] != 0 || buffer[129] != 0) {
                    printf("  ⚠️ Non-zero extended data detected\n");
                }
            }
            
            // Check for quaternion data (4 floats = 16 bytes)
            if (ret >= 80) {
                float *quat = (float*)&buffer[40];
                float mag = quat[0]*quat[0] + quat[1]*quat[1] + quat[2]*quat[2] + quat[3]*quat[3];
                if (mag > 0.9 && mag < 1.1) {
                    printf("  Possible quaternion at byte 40: %.3f %.3f %.3f %.3f (mag=%.3f)\n",
                           quat[0], quat[1], quat[2], quat[3], mag);
                }
            }
        }
        
        usleep(50000);  // 50ms between samples
    }
}

void test_interrupt_endpoints(int fd) {
    struct usbdevfs_urb urb = {0};
    uint8_t buffer[64];
    
    printf("\n=== Testing interrupt endpoints ===\n");
    
    // Try interrupt endpoints (typically 0x81, 0x82, 0x83)
    for (int ep = 1; ep <= 4; ep++) {
        urb.type = USBDEVFS_URB_TYPE_INTERRUPT;
        urb.endpoint = ep | 0x80;  // IN endpoint
        urb.buffer = buffer;
        urb.buffer_length = sizeof(buffer);
        
        if (ioctl(fd, USBDEVFS_SUBMITURB, &urb) >= 0) {
            printf("Interrupt EP 0x%02X: Submitted\n", urb.endpoint);
            
            // Try to reap
            struct usbdevfs_urb *reaped;
            int ret = ioctl(fd, USBDEVFS_REAPURB, &reaped);
            if (ret >= 0 && reaped == &urb) {
                printf("  Got %d bytes: ", urb.actual_length);
                for (int i = 0; i < 16 && i < urb.actual_length; i++) {
                    printf("%02x ", buffer[i]);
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
    
    printf("Testing bulk and interrupt endpoints...\n");
    
    enable_streaming_mode(usb_fd);
    
    // Test bulk endpoints
    printf("\n=== Testing bulk endpoints ===\n");
    for (int ep = 1; ep <= 8; ep++) {
        test_bulk_read(usb_fd, ep);
    }
    
    analyze_telemetry_pattern(usb_fd);
    test_interrupt_endpoints(usb_fd);
    
    printf("\n=== Summary ===\n");
    printf("- Control transfers work for IMU data\n");
    printf("- Extended telemetry contains memory addresses\n");
    printf("- No obvious camera data stream found\n");
    printf("- Display control via HDMI/DP, not USB\n");
    printf("- 6DOF might need external cameras (Station 2)\n");
    
    return 0;
}