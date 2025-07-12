#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>
#include <pthread.h>
#include <signal.h>
#include <time.h>
#include <stdint.h>

#define ROKID_VID 0x04d2
#define ROKID_PID 0x2002

// USB endpoints discovered
#define HID_ENDPOINT_IN  0x82  // HID data IN (from device)
#define HID_ENDPOINT_OUT 0x02  // HID data OUT (to device)
#define VENDOR_EP_IN     0x81  // Vendor bulk IN
#define VENDOR_EP_OUT    0x01  // Vendor bulk OUT

volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

void analyze_hid_reports(int fd) {
    printf("\n=== Analyzing HID Reports ===\n");
    
    // Try different report IDs and types
    for (int report_id = 0; report_id <= 5; report_id++) {
        for (int report_type = 1; report_type <= 3; report_type++) {
            uint8_t buffer[64] = {0};
            struct usbdevfs_ctrltransfer ctrl = {0};
            
            ctrl.bRequestType = 0xA1;  // Device to host, class, interface
            ctrl.bRequest = 0x01;      // GET_REPORT
            ctrl.wValue = (report_type << 8) | report_id;
            ctrl.wIndex = 0x0002;      // Interface 2
            ctrl.wLength = sizeof(buffer);
            ctrl.data = buffer;
            ctrl.timeout = 100;
            
            int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
            if (ret > 0) {
                printf("Report Type %d, ID %d (%d bytes): ", report_type, report_id, ret);
                for (int i = 0; i < ret && i < 16; i++) {
                    printf("%02x ", buffer[i]);
                }
                printf("\n");
            }
        }
    }
}

void try_interrupt_transfer(int fd) {
    printf("\n=== Trying Interrupt Transfer ===\n");
    
    struct usbdevfs_urb *urb = calloc(1, sizeof(struct usbdevfs_urb));
    uint8_t buffer[64] = {0};
    
    urb->type = USBDEVFS_URB_TYPE_INTERRUPT;
    urb->endpoint = HID_ENDPOINT_IN;
    urb->buffer = buffer;
    urb->buffer_length = sizeof(buffer);
    urb->usercontext = (void*)1;
    
    int ret = ioctl(fd, USBDEVFS_SUBMITURB, urb);
    if (ret < 0) {
        printf("Submit URB failed: %s\n", strerror(errno));
        free(urb);
        return;
    }
    
    printf("URB submitted, waiting for data...\n");
    
    // Wait for URB completion
    struct usbdevfs_urb *completed_urb;
    ret = ioctl(fd, USBDEVFS_REAPURB, &completed_urb);
    if (ret >= 0 && completed_urb == urb) {
        printf("Interrupt data received (%d bytes): ", urb->actual_length);
        for (int i = 0; i < urb->actual_length && i < 32; i++) {
            printf("%02x ", buffer[i]);
        }
        printf("\n");
        
        // Parse if it looks like sensor data
        if (urb->actual_length >= 12) {
            float *floats = (float*)buffer;
            printf("As floats: %.3f %.3f %.3f\n", floats[0], floats[1], floats[2]);
        }
    }
    
    free(urb);
}

void send_feature_reports(int fd) {
    printf("\n=== Sending Feature Reports ===\n");
    
    // Common HID feature reports to enable sensors
    uint8_t enable_sensors[] = {0x01, 0x00};  // Report ID 1, Enable
    uint8_t set_rate[] = {0x02, 0xC8, 0x00};  // Report ID 2, 200Hz
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    // Enable sensors
    ctrl.bRequestType = 0x21;  // Host to device, class, interface
    ctrl.bRequest = 0x09;      // SET_REPORT
    ctrl.wValue = 0x0301;      // Feature report, ID 1
    ctrl.wIndex = 0x0002;      // Interface 2
    ctrl.wLength = sizeof(enable_sensors);
    ctrl.data = enable_sensors;
    ctrl.timeout = 1000;
    
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    printf("Enable sensors: %s\n", ret >= 0 ? "Success" : strerror(errno));
    
    // Set sample rate
    ctrl.wValue = 0x0302;      // Feature report, ID 2
    ctrl.wLength = sizeof(set_rate);
    ctrl.data = set_rate;
    
    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    printf("Set sample rate: %s\n", ret >= 0 ? "Success" : strerror(errno));
}

void continuous_read(int fd) {
    printf("\n=== Continuous Read Mode ===\n");
    printf("Reading sensor data... Press Ctrl+C to stop\n\n");
    
    struct usbdevfs_bulktransfer bulk = {0};
    uint8_t buffer[64];
    int packet_count = 0;
    
    while (running) {
        // Try interrupt endpoint
        bulk.ep = HID_ENDPOINT_IN;
        bulk.len = sizeof(buffer);
        bulk.timeout = 50;  // 50ms timeout
        bulk.data = buffer;
        
        int ret = ioctl(fd, USBDEVFS_BULK, &bulk);
        if (ret > 0) {
            packet_count++;
            printf("\rPacket %d (%d bytes): ", packet_count, ret);
            
            // Try to interpret as sensor data
            if (ret >= 24) {  // Minimum for 6 floats
                int16_t *vals = (int16_t*)buffer;
                printf("Accel[%+6d %+6d %+6d] Gyro[%+6d %+6d %+6d]",
                       vals[0], vals[1], vals[2], vals[3], vals[4], vals[5]);
            } else {
                for (int i = 0; i < ret && i < 16; i++) {
                    printf("%02x ", buffer[i]);
                }
            }
            fflush(stdout);
        }
        
        // Also try vendor endpoint
        bulk.ep = VENDOR_EP_IN;
        ret = ioctl(fd, USBDEVFS_BULK, &bulk);
        if (ret > 0) {
            printf("\nVendor data: ");
            for (int i = 0; i < ret && i < 16; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
        }
    }
    printf("\n");
}

int main() {
    // File descriptor is passed as fd 3 by termux-usb
    int usb_fd = 3;
    
    signal(SIGINT, signal_handler);
    
    printf("=== Rokid Max2 Non-Root Telemetry ===\n");
    printf("Using file descriptor: %d\n", usb_fd);
    
    // Verify we have a valid file descriptor
    struct stat st;
    if (fstat(usb_fd, &st) < 0) {
        perror("Invalid file descriptor");
        return 1;
    }
    
    // Claim interfaces
    int ret;
    for (int i = 2; i <= 3; i++) {
        ret = ioctl(usb_fd, USBDEVFS_CLAIMINTERFACE, &i);
        if (ret < 0) {
            printf("Failed to claim interface %d: %s\n", i, strerror(errno));
        } else {
            printf("Claimed interface %d\n", i);
        }
    }
    
    // Try different methods to get sensor data
    analyze_hid_reports(usb_fd);
    send_feature_reports(usb_fd);
    try_interrupt_transfer(usb_fd);
    continuous_read(usb_fd);
    
    // Release interfaces
    for (int i = 2; i <= 3; i++) {
        ioctl(usb_fd, USBDEVFS_RELEASEINTERFACE, &i);
    }
    
    return 0;
}