#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

int send_cmd(int fd, uint8_t bRequestType, uint8_t cmd, uint16_t value, 
             uint8_t *data, int len, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    printf("%s: ", desc);
    
    ctrl.bRequestType = bRequestType;
    ctrl.bRequest = cmd;
    ctrl.wValue = value;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = len;
    ctrl.data = data;
    ctrl.timeout = 500;
    
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret >= 0) {
        printf("✅ (%d bytes)\n", ret);
        if (bRequestType == 0xC1 && ret > 0) {
            printf("  Data: ");
            for (int i = 0; i < 16 && i < ret; i++) {
                printf("%02x ", data[i]);
            }
            printf("\n");
        }
    } else {
        printf("❌ %s\n", strerror(errno));
    }
    
    return ret;
}

void test_sequence(int fd, const char *name) {
    uint8_t buffer[256];
    
    printf("\n=== Testing %s ===\n", name);
    
    // Try initialization sequence similar to Station 2
    printf("Step 1: Reset device state\n");
    uint8_t reset[] = {0x00, 0x00, 0x00, 0x00};
    send_cmd(fd, 0x41, 0xFF, 0x0000, reset, 4, "  Reset all");
    usleep(100000);
    
    printf("\nStep 2: Query device capabilities\n");
    send_cmd(fd, 0xC1, 0x00, 0x0000, buffer, 64, "  Get device info");
    send_cmd(fd, 0xC1, 0x80, 0x0000, buffer, 64, "  Get capabilities");
    send_cmd(fd, 0xC1, 0x81, 0x0000, buffer, 64, "  Get version");
    
    printf("\nStep 3: Enable subsystems\n");
    uint8_t enable_imu[] = {0x01, 0x00, 0x00, 0x00};
    send_cmd(fd, 0x41, 0x01, 0x0001, enable_imu, 4, "  Enable IMU");
    
    uint8_t enable_display[] = {0x01, 0x00, 0x00, 0x00};
    send_cmd(fd, 0x41, 0x10, 0x0001, enable_display, 4, "  Enable display");
    
    uint8_t enable_tracking[] = {0x01, 0x00, 0x00, 0x00};
    send_cmd(fd, 0x41, 0x40, 0x0001, enable_tracking, 4, "  Enable tracking");
    
    printf("\nStep 4: Set operational mode\n");
    uint8_t mode_6dof[] = {0x06, 0x00, 0x00, 0x00};
    send_cmd(fd, 0x41, 0x50, 0x0000, mode_6dof, 4, "  Set 6DOF mode");
    
    // Return to telemetry mode
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    send_cmd(fd, 0x41, 0x01, 0x0000, telemetry, 4, "  Telemetry mode");
    
    printf("\nStep 5: Check telemetry format\n");
    send_cmd(fd, 0xC1, 0x01, 0x0000, buffer, 128, "  Read telemetry");
    
    // Check if format changed
    if (buffer[0] == 0x00 && buffer[1] == 0x40 && buffer[2] == 0xbf) {
        printf("  Standard telemetry format\n");
        
        // Check for extended data
        int zeros = 0;
        for (int i = 64; i < 128; i++) {
            if (buffer[i] != 0) zeros++;
        }
        if (zeros > 0) {
            printf("  ⚠️ Extended data detected past 64 bytes!\n");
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
    
    printf("Testing initialization sequences...\n");
    
    // Test different initialization approaches
    test_sequence(usb_fd, "Station 2 style init");
    
    // Try alternate sequence
    printf("\n\n=== Testing alternate sequence ===\n");
    
    uint8_t buffer[256];
    
    // Try handshake pattern
    uint8_t handshake[] = {0x52, 0x4B, 0x44, 0x32}; // "RKD2"
    send_cmd(usb_fd, 0x41, 0x00, 0x0000, handshake, 4, "Handshake");
    send_cmd(usb_fd, 0xC1, 0x00, 0x0000, buffer, 64, "Response");
    
    // Try unlock pattern
    uint8_t unlock[] = {0xDE, 0xAD, 0xBE, 0xEF};
    send_cmd(usb_fd, 0x41, 0xFE, 0x0000, unlock, 4, "Unlock");
    send_cmd(usb_fd, 0xC1, 0xFE, 0x0000, buffer, 64, "Status");
    
    // Try feature request
    uint8_t features[] = {0xFF, 0xFF, 0xFF, 0xFF};
    send_cmd(usb_fd, 0x41, 0x20, 0xFFFF, features, 4, "All features");
    
    // Reset to telemetry
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    send_cmd(usb_fd, 0x41, 0x01, 0x0000, telemetry, 4, "Telemetry");
    send_cmd(usb_fd, 0xC1, 0x01, 0x0000, buffer, 128, "Read data");
    
    return 0;
}