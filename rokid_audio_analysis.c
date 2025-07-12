#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>
#include <signal.h>

volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

void analyze_audio_channel(int fd) {
    printf("\n=== Analyzing Audio Interfaces ===\n");
    
    // Audio interfaces might contain hidden telemetry data
    // Some devices multiplex sensor data through audio channels
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[256];
    
    // Get audio control interface descriptor
    ctrl.bRequestType = 0x81;  // Device to host, class, interface
    ctrl.bRequest = 0x06;      // GET_DESCRIPTOR
    ctrl.wValue = 0x2400;      // CS_INTERFACE
    ctrl.wIndex = 0x0000;      // Interface 0 (audio control)
    ctrl.wLength = sizeof(buffer);
    ctrl.data = buffer;
    ctrl.timeout = 1000;
    
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("Audio control descriptor (%d bytes):\n", ret);
        for (int i = 0; i < ret && i < 64; i++) {
            printf("%02x ", buffer[i]);
            if ((i + 1) % 16 == 0) printf("\n");
        }
        printf("\n");
    }
    
    // Check for vendor-specific audio requests
    printf("\nChecking for vendor-specific audio commands...\n");
    
    // Try vendor-specific GET requests on audio interface
    for (int req = 0x01; req <= 0x10; req++) {
        ctrl.bRequestType = 0xC1;  // Device to host, vendor, interface
        ctrl.bRequest = req;
        ctrl.wValue = 0x0000;
        ctrl.wIndex = 0x0000;      // Audio interface
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 100;
        
        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("Vendor request 0x%02x returned %d bytes: ", req, ret);
            for (int i = 0; i < ret && i < 16; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
            
            // Check if it looks like sensor data
            if (ret >= 12) {
                int16_t *vals = (int16_t*)buffer;
                printf("  As int16: %d %d %d %d %d %d\n", 
                       vals[0], vals[1], vals[2], vals[3], vals[4], vals[5]);
            }
        }
    }
}

void monitor_isochronous_audio(int fd) {
    printf("\n=== Monitoring Audio Stream for Hidden Data ===\n");
    
    // The audio isochronous endpoint might contain multiplexed sensor data
    // Endpoint 0x83 is the audio streaming endpoint
    
    struct usbdevfs_urb *urb = calloc(1, sizeof(struct usbdevfs_urb) + 8 * sizeof(struct usbdevfs_iso_packet_desc));
    uint8_t buffer[1024];
    
    urb->type = USBDEVFS_URB_TYPE_ISO;
    urb->endpoint = 0x83;  // Audio IN endpoint
    urb->buffer = buffer;
    urb->buffer_length = sizeof(buffer);
    urb->number_of_packets = 8;
    
    // Setup ISO packets
    for (int i = 0; i < 8; i++) {
        urb->iso_frame_desc[i].length = 128;  // 128 bytes per packet
    }
    
    int ret = ioctl(fd, USBDEVFS_SUBMITURB, urb);
    if (ret < 0) {
        printf("Failed to submit ISO URB: %s\n", strerror(errno));
        free(urb);
        return;
    }
    
    printf("Monitoring audio stream for patterns...\n");
    
    // Wait for completion
    struct usbdevfs_urb *completed;
    ret = ioctl(fd, USBDEVFS_REAPURB, &completed);
    if (ret >= 0 && completed == urb) {
        printf("Audio data received:\n");
        
        // Analyze each ISO packet
        for (int i = 0; i < urb->number_of_packets; i++) {
            if (urb->iso_frame_desc[i].actual_length > 0) {
                printf("Packet %d (%d bytes): ", i, urb->iso_frame_desc[i].actual_length);
                
                int offset = i * 128;
                for (int j = 0; j < 16 && j < urb->iso_frame_desc[i].actual_length; j++) {
                    printf("%02x ", buffer[offset + j]);
                }
                printf("\n");
                
                // Look for patterns that might be sensor data
                // Sensor data often has specific patterns or headers
                if (urb->iso_frame_desc[i].actual_length >= 24) {
                    uint32_t *header = (uint32_t*)&buffer[offset];
                    if (*header == 0x52494D55 || // "RIMU"
                        (*header & 0xFF) == 0xAA || // Common sync byte
                        (*header & 0xFF) == 0x55) { // Another sync byte
                        printf("  Possible sensor data detected!\n");
                    }
                }
            }
        }
    }
    
    // Cancel URB
    ioctl(fd, USBDEVFS_DISCARDURB, urb);
    free(urb);
}

void check_alternate_settings(int fd) {
    printf("\n=== Checking Alternate Settings ===\n");
    
    // Some devices hide functionality in alternate interface settings
    struct usbdevfs_setinterface setintf;
    
    // Try alternate settings on the vendor interface
    for (int alt = 0; alt <= 3; alt++) {
        setintf.interface = 3;  // Vendor interface
        setintf.altsetting = alt;
        
        int ret = ioctl(fd, USBDEVFS_SETINTERFACE, &setintf);
        if (ret >= 0) {
            printf("Set interface 3 alt setting %d: Success\n", alt);
            
            // Try to read from vendor endpoint after changing setting
            struct usbdevfs_bulktransfer bulk = {0};
            uint8_t buffer[64];
            bulk.ep = 0x81;  // Vendor IN
            bulk.len = sizeof(buffer);
            bulk.timeout = 100;
            bulk.data = buffer;
            
            ret = ioctl(fd, USBDEVFS_BULK, &bulk);
            if (ret > 0) {
                printf("  Data available on alt %d: ", alt);
                for (int i = 0; i < ret && i < 16; i++) {
                    printf("%02x ", buffer[i]);
                }
                printf("\n");
            }
        }
    }
}

int main(int argc, char *argv[]) {
    int usb_fd = -1;
    
    // Get FD from argument or environment
    if (argc > 1) {
        usb_fd = atoi(argv[1]);
    } else {
        char *fd_str = getenv("TERMUX_USB_FD");
        if (fd_str) usb_fd = atoi(fd_str);
    }
    
    if (usb_fd < 0) {
        printf("No USB file descriptor\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("=== Rokid Max2 Alternative Access Methods ===\n");
    printf("Using FD: %d\n", usb_fd);
    
    // Try audio interfaces which we CAN access
    int ret = 0;
    for (int i = 0; i <= 1; i++) {
        ret = ioctl(usb_fd, USBDEVFS_CLAIMINTERFACE, &i);
        if (ret >= 0) {
            printf("Claimed audio interface %d\n", i);
        }
    }
    
    // Try vendor interface
    int vendor_intf = 3;
    ret = ioctl(usb_fd, USBDEVFS_CLAIMINTERFACE, &vendor_intf);
    if (ret >= 0) {
        printf("Claimed vendor interface!\n");
    }
    
    analyze_audio_channel(usb_fd);
    check_alternate_settings(usb_fd);
    monitor_isochronous_audio(usb_fd);
    
    // Release interfaces
    for (int i = 0; i <= 3; i++) {
        ioctl(usb_fd, USBDEVFS_RELEASEINTERFACE, &i);
    }
    
    return 0;
}