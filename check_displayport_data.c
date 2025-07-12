#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void check_displayport_related_commands(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[256];
    
    printf("=== Checking DisplayPort related commands ===\n");
    printf("DisplayPort AUX channel can carry data!\n\n");
    
    // DisplayPort related command ranges
    uint8_t dp_cmds[] = {
        0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, // DP range
        0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, // Video range
        0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, // Display range
    };
    
    for (int i = 0; i < sizeof(dp_cmds); i++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = dp_cmds[i];
        ctrl.wValue = 0x0000;
        ctrl.wIndex = 0x0000;
        ctrl.wLength = 256;
        ctrl.data = buffer;
        ctrl.timeout = 100;
        
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            // Check if response is interesting
            int non_zero = 0;
            int unique = 0;
            
            for (int j = 0; j < ret; j++) {
                if (buffer[j] != 0) non_zero++;
                if (j > 0 && buffer[j] != buffer[0]) unique++;
            }
            
            if (non_zero > 4 && unique > ret/4) {
                printf("DP CMD 0x%02X: Interesting data (%d bytes)!\n", dp_cmds[i], ret);
                printf("  First 32 bytes: ");
                for (int j = 0; j < 32 && j < ret; j++) {
                    printf("%02x ", buffer[j]);
                }
                printf("\n");
                
                // Check for DP/video patterns
                if (buffer[0] == 0x00 && buffer[1] == 0x00 && buffer[2] == 0xFF) {
                    printf("  Possible EDID/DisplayID data!\n");
                }
            }
        }
    }
}

void check_video_interfaces(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("\n=== Checking video interface status ===\n");
    
    // Check if DP is active
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x52;  // DP status?
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 64;
    ctrl.data = buffer;
    ctrl.timeout = 500;
    
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("DisplayPort status: ");
        for (int i = 0; i < 16 && i < ret; i++) {
            printf("%02x ", buffer[i]);
        }
        printf("\n");
    }
    
    // Try to read EDID
    ctrl.bRequest = 0x60;  // EDID read?
    ctrl.wLength = 256;
    
    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret >= 128) {
        printf("\nPossible EDID data (%d bytes):\n", ret);
        
        // EDID header check: 00 FF FF FF FF FF FF 00
        if (buffer[0] == 0x00 && buffer[1] == 0xFF && buffer[7] == 0x00) {
            printf("  Valid EDID header found!\n");
            
            // Extract manufacturer and product info
            uint16_t mfg = (buffer[8] << 8) | buffer[9];
            uint16_t prod = (buffer[10] << 8) | buffer[11];
            printf("  Manufacturer ID: %04X\n", mfg);
            printf("  Product code: %04X\n", prod);
            
            // Resolution info at bytes 54-71
            if (ret >= 72) {
                printf("  Display info present\n");
            }
        }
    }
}

void monitor_data_flow(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    static uint8_t last_buffer[512];
    
    printf("\n=== Monitoring data flow (DP might send sensor data!) ===\n");
    printf("The glasses might be sending IMU data through DisplayPort!\n\n");
    
    // Enable telemetry mode
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = telemetry;
    ctrl.timeout = 500;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    printf("Reading data 5 times (move device):\n");
    
    for (int sample = 0; sample < 5; sample++) {
        // Read extended telemetry
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x01;
        ctrl.wLength = 512;
        ctrl.data = buffer;
        
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 64) {
            printf("\nSample %d: %d bytes\n", sample + 1, ret);
            
            // Check what changed
            int changes = 0;
            for (int i = 0; i < ret; i++) {
                if (buffer[i] != last_buffer[i]) {
                    changes++;
                }
            }
            
            if (changes > 0) {
                printf("  %d bytes changed from last sample\n", changes);
                
                // Show changed regions
                for (int i = 0; i < ret; i += 16) {
                    int line_changed = 0;
                    for (int j = 0; j < 16 && i+j < ret; j++) {
                        if (buffer[i+j] != last_buffer[i+j]) {
                            line_changed = 1;
                            break;
                        }
                    }
                    
                    if (line_changed) {
                        printf("  Changed at %03d: ", i);
                        for (int j = 0; j < 16 && i+j < ret; j++) {
                            if (buffer[i+j] != last_buffer[i+j]) {
                                printf("[%02x] ", buffer[i+j]);
                            } else {
                                printf("%02x ", buffer[i+j]);
                            }
                        }
                        printf("\n");
                    }
                }
            }
            
            memcpy(last_buffer, buffer, ret);
        }
        
        sleep(1);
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
    
    printf("Checking DisplayPort data channels...\n");
    printf("DisplayPort AUX can carry sensor data back to host!\n\n");
    
    check_displayport_related_commands(usb_fd);
    check_video_interfaces(usb_fd);
    monitor_data_flow(usb_fd);
    
    printf("\n=== KEY INSIGHT ===\n");
    printf("The Rokid Max2 might be sending sensor data through:\n");
    printf("1. DisplayPort AUX channel (bidirectional data)\n");
    printf("2. USB HID reports (we saw endpoints busy)\n");
    printf("3. Custom DP vendor packets\n\n");
    
    printf("This would explain why:\n");
    printf("- USB shows zero IMU data\n");
    printf("- Station 2 gets full sensor data\n");
    printf("- Regular Android/PC only gets video\n\n");
    
    printf("The glasses are ACTIVE and sending data,\n");
    printf("just not through the USB control transfers!\n");
    
    return 0;
}