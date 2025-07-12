#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void test_control(int fd, uint8_t cmd, uint8_t *data, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t response[64];
    
    printf("\n=== %s ===\n", desc);
    
    // Send control command
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = cmd;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = data;
    ctrl.timeout = 500;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
        printf("✅ Command sent\n");
        
        // Check device state
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x80;  // Status query
        ctrl.wLength = 64;
        ctrl.data = response;
        
        if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) > 0) {
            printf("Status: ");
            for (int i = 0; i < 16; i++) printf("%02x ", response[i]);
            printf("\n");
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
    
    printf("Testing actual device controls (not display)...\n");
    printf("The Rokid glasses don't have displays - they're just pass-through!\n\n");
    
    // What the glasses might actually control:
    
    // LED indicators
    uint8_t led_on[] = {0x01, 0x00, 0x00, 0x00};
    test_control(usb_fd, 0x60, led_on, "LED indicator ON");
    
    uint8_t led_off[] = {0x00, 0x00, 0x00, 0x00};
    test_control(usb_fd, 0x60, led_off, "LED indicator OFF");
    
    // Audio routing (if any)
    uint8_t audio_enable[] = {0x01, 0x00, 0x00, 0x00};
    test_control(usb_fd, 0x70, audio_enable, "Audio enable");
    
    // Power management
    uint8_t low_power[] = {0x01, 0x00, 0x00, 0x00};
    test_control(usb_fd, 0x90, low_power, "Low power mode");
    
    uint8_t normal_power[] = {0x00, 0x00, 0x00, 0x00};
    test_control(usb_fd, 0x90, normal_power, "Normal power mode");
    
    // Sensor calibration
    uint8_t calibrate[] = {0xCA, 0x1B, 0x00, 0x00};
    test_control(usb_fd, 0xA0, calibrate, "Sensor calibration");
    
    // Check what's actually in the device
    printf("\n=== Checking device components ===\n");
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[256];
    
    // Query hardware info
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x82;  // Hardware query
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 256;
    ctrl.data = buffer;
    ctrl.timeout = 500;
    
    int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("Hardware info (%d bytes):\n", ret);
        for (int i = 0; i < ret; i++) {
            if (i % 16 == 0) printf("\n  ");
            printf("%02x ", buffer[i]);
            
            // Print ASCII if readable
            if (i % 16 == 15) {
                printf(" | ");
                for (int j = i-15; j <= i; j++) {
                    if (buffer[j] >= 32 && buffer[j] < 127) {
                        printf("%c", buffer[j]);
                    } else {
                        printf(".");
                    }
                }
            }
        }
        printf("\n");
    }
    
    return 0;
}