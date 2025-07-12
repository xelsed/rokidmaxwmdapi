#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void test_camera_pattern(int fd, uint8_t cmd, uint8_t *pattern, const char *desc) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t response[256];  // Larger buffer for potential camera data
    
    printf("\n=== %s ===\n", desc);
    printf("Sending cmd=0x%02X: ", cmd);
    for (int i = 0; i < 4; i++) printf("%02x ", pattern[i]);
    printf("\n");
    
    // Send enable pattern
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = cmd;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = pattern;
    ctrl.timeout = 1000;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) < 0) {
        printf("❌ SET failed: %s\n", strerror(errno));
        return;
    }
    
    printf("✅ Pattern sent successfully\n");
    usleep(500000); // 500ms delay for camera init
    
    // Try to read camera data with various commands
    uint8_t test_cmds[] = {0x30, 0x31, 0x32, 0x33, 0x40, 0x41, 0x50, 0x51};
    
    for (int i = 0; i < sizeof(test_cmds); i++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = test_cmds[i];
        ctrl.wLength = 256;
        ctrl.data = response;
        ctrl.timeout = 1000;
        
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("Command 0x%02X returned %d bytes: ", test_cmds[i], ret);
            for (int j = 0; j < 16 && j < ret; j++) {
                printf("%02x ", response[j]);
            }
            printf("\n");
            
            // Check if it's camera data (not telemetry echo)
            if (ret > 64 || (response[0] != pattern[0] && response[0] != 0x00)) {
                printf("⚠️  Potential camera data detected!\n");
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
    
    printf("Testing camera enable patterns...\n");
    printf("Note: Camera access may require specific initialization sequences\n");
    
    // Camera enable patterns
    uint8_t cam_enable1[] = {0x01, 0x00, 0x00, 0x00};
    test_camera_pattern(usb_fd, 0x30, cam_enable1, "Camera enable (basic)");
    
    uint8_t cam_enable2[] = {0xCA, 0xFE, 0x00, 0x00};
    test_camera_pattern(usb_fd, 0x30, cam_enable2, "Camera enable (CAFE magic)");
    
    uint8_t cam_power[] = {0x01, 0x01, 0x00, 0x00};
    test_camera_pattern(usb_fd, 0x31, cam_power, "Camera power on");
    
    uint8_t cam_stream[] = {0x02, 0x01, 0x00, 0x00};
    test_camera_pattern(usb_fd, 0x32, cam_stream, "Camera stream start");
    
    // Tracking mode patterns
    uint8_t track_enable[] = {0x01, 0x00, 0x01, 0x00};
    test_camera_pattern(usb_fd, 0x40, track_enable, "Tracking enable");
    
    uint8_t slam_enable[] = {0x06, 0xD0, 0x0F, 0x00};
    test_camera_pattern(usb_fd, 0x41, slam_enable, "SLAM enable");
    
    // Debug/factory patterns
    uint8_t debug_cam[] = {0xDE, 0xBU, 0x66, 0x01};
    test_camera_pattern(usb_fd, 0xF0, debug_cam, "Debug camera mode");
    
    uint8_t factory[] = {0xFA, 0xC7, 0x00, 0x01};
    test_camera_pattern(usb_fd, 0xF1, factory, "Factory mode");
    
    // Reset to normal
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t reset[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 4;
    ctrl.data = reset;
    ctrl.timeout = 100;
    ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    
    printf("\nCamera enable test complete.\n");
    
    return 0;
}