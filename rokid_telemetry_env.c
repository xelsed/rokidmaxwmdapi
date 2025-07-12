#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>
#include <signal.h>
#include <time.h>
#include <stdint.h>

#define HID_ENDPOINT_IN  0x82
#define VENDOR_EP_IN     0x81

volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

void hexdump(const uint8_t *data, int len) {
    for (int i = 0; i < len; i++) {
        printf("%02x ", data[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    if (len % 16 != 0) printf("\n");
}

int main(int argc, char *argv[]) {
    int usb_fd = -1;
    
    // Check if fd passed as argument
    if (argc > 1) {
        usb_fd = atoi(argv[1]);
        printf("Using FD from argument: %d\n", usb_fd);
    } else {
        // Check environment variable
        char *fd_str = getenv("TERMUX_USB_FD");
        if (fd_str) {
            usb_fd = atoi(fd_str);
            printf("Using FD from TERMUX_USB_FD: %d\n", usb_fd);
        }
    }
    
    if (usb_fd < 0) {
        printf("No USB file descriptor provided\n");
        printf("Use: termux-usb -E -e './rokid_telemetry_env' /dev/bus/usb/002/002\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("=== Rokid Max2 Telemetry Reader ===\n");
    
    // Claim HID interface
    int interface = 2;
    int ret = ioctl(usb_fd, USBDEVFS_CLAIMINTERFACE, &interface);
    printf("Claim interface 2 (HID): %s\n", ret < 0 ? strerror(errno) : "Success");
    
    // Try to reset the device to a known state
    printf("\nResetting device...\n");
    ioctl(usb_fd, USBDEVFS_RESET, 0);
    usleep(100000);  // 100ms delay
    
    // Reclaim after reset
    ioctl(usb_fd, USBDEVFS_CLAIMINTERFACE, &interface);
    
    // Send various HID commands to enable sensor streaming
    printf("\nSending initialization commands...\n");
    
    // HID SET_PROTOCOL (Report Protocol)
    struct usbdevfs_ctrltransfer ctrl = {0};
    ctrl.bRequestType = 0x21;  // Host to device, class, interface
    ctrl.bRequest = 0x0B;      // SET_PROTOCOL
    ctrl.wValue = 0x0001;      // Report protocol
    ctrl.wIndex = 0x0002;      // Interface 2
    ctrl.wLength = 0;
    ctrl.timeout = 1000;
    
    ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    printf("SET_PROTOCOL: %s\n", ret < 0 ? strerror(errno) : "Success");
    
    // Try to read HID descriptor
    uint8_t hid_desc[256];
    ctrl.bRequestType = 0x81;
    ctrl.bRequest = 0x06;      // GET_DESCRIPTOR
    ctrl.wValue = 0x2100;      // HID descriptor
    ctrl.wIndex = 0x0002;
    ctrl.wLength = 9;          // Standard HID descriptor size
    ctrl.data = hid_desc;
    
    ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("\nHID Descriptor (%d bytes):\n", ret);
        hexdump(hid_desc, ret);
        
        if (ret >= 9) {
            uint16_t report_desc_len = hid_desc[7] | (hid_desc[8] << 8);
            printf("Report descriptor length: %d\n", report_desc_len);
        }
    }
    
    // Main reading loop
    printf("\nStarting continuous read... Press Ctrl+C to stop\n\n");
    
    uint8_t buffer[64];
    struct usbdevfs_bulktransfer bulk = {0};
    int total_packets = 0;
    time_t last_time = time(NULL);
    
    while (running) {
        // Try interrupt transfer on HID endpoint
        bulk.ep = HID_ENDPOINT_IN;
        bulk.len = sizeof(buffer);
        bulk.timeout = 100;  // 100ms
        bulk.data = buffer;
        
        ret = ioctl(usb_fd, USBDEVFS_BULK, &bulk);
        if (ret > 0) {
            total_packets++;
            time_t now = time(NULL);
            
            printf("\r[%d packets, %.1f Hz] ", total_packets, 
                   (float)total_packets / (now - last_time + 1));
            
            // Interpret data based on size
            if (ret == 64) {
                // Full packet - might be IMU data
                int16_t *vals = (int16_t*)buffer;
                printf("Data: ");
                for (int i = 0; i < 6; i++) {
                    printf("%+6d ", vals[i]);
                }
            } else {
                // Show raw hex
                printf("Raw(%d): ", ret);
                for (int i = 0; i < ret && i < 16; i++) {
                    printf("%02x ", buffer[i]);
                }
            }
            fflush(stdout);
        } else if (errno == ETIMEDOUT) {
            // Normal timeout, keep trying
        } else {
            printf("\nError reading: %s\n", strerror(errno));
            break;
        }
    }
    
    printf("\n\nTotal packets received: %d\n", total_packets);
    
    // Release interface
    ioctl(usb_fd, USBDEVFS_RELEASEINTERFACE, &interface);
    
    return 0;
}