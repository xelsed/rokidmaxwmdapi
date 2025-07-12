#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void read_memory_region(int fd, uint32_t addr, int len) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[256];
    
    printf("\nReading memory at 0x%08X:\n", addr);
    
    // Try different approaches to read memory
    
    // Method 1: Direct address in wValue/wIndex
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0xA0;  // Memory read command?
    ctrl.wValue = (addr >> 16) & 0xFFFF;
    ctrl.wIndex = addr & 0xFFFF;
    ctrl.wLength = len;
    ctrl.data = buffer;
    ctrl.timeout = 500;
    
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("Method 1 success (%d bytes):\n", ret);
        for (int i = 0; i < ret && i < 32; i++) {
            printf("%02x ", buffer[i]);
        }
        printf("\n");
    }
    
    // Method 2: Address in data payload
    uint8_t cmd[8] = {0};
    cmd[0] = 0x52;  // 'R' for read?
    memcpy(&cmd[1], &addr, 4);
    cmd[5] = len;
    
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0xB0;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 6;
    ctrl.data = cmd;
    
    if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
        // Now read response
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0xB0;
        ctrl.wLength = len;
        ctrl.data = buffer;
        
        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("Method 2 success (%d bytes):\n", ret);
            for (int i = 0; i < ret && i < 32; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
        }
    }
}

void explore_camera_endpoints(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("\n=== Exploring potential camera access ===\n");
    
    // Camera-related command ranges
    uint8_t cam_cmds[] = {0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A};
    
    for (int i = 0; i < sizeof(cam_cmds); i++) {
        // Try to enable camera subsystem
        uint8_t enable[] = {0x01, 0x00, 0x00, 0x00};
        ctrl.bRequestType = 0x41;
        ctrl.bRequest = cam_cmds[i];
        ctrl.wValue = 0x0001;
        ctrl.wIndex = 0x0000;
        ctrl.wLength = 4;
        ctrl.data = enable;
        ctrl.timeout = 500;
        
        if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
            printf("Camera cmd 0x%02X accepted\n", cam_cmds[i]);
            
            // Try to read camera data
            ctrl.bRequestType = 0xC1;
            ctrl.bRequest = cam_cmds[i];
            ctrl.wLength = 512;
            ctrl.data = buffer;
            
            int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
            if (ret > 64) {
                printf("  Got %d bytes! ", ret);
                
                // Check if it's image data (not just echo)
                int unique = 0;
                for (int j = 1; j < ret && j < 256; j++) {
                    if (buffer[j] != buffer[0]) unique++;
                }
                
                if (unique > ret/2) {
                    printf("⚠️ Possible image data!\n");
                    printf("  First 32 bytes: ");
                    for (int j = 0; j < 32; j++) {
                        printf("%02x ", buffer[j]);
                    }
                    printf("\n");
                }
                printf("\n");
            }
        }
    }
}

void test_6dof_activation(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("\n=== Testing 6DOF activation sequences ===\n");
    
    // Complete initialization sequence
    printf("Step 1: Full system reset\n");
    uint8_t reset[] = {0x00, 0x00, 0x00, 0x00};
    ctrl.bRequestType = 0x41;
    ctrl.bRequest = 0xFF;
    ctrl.wValue = 0xFFFF;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 4;
    ctrl.data = reset;
    ctrl.timeout = 1000;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    usleep(500000);
    
    printf("Step 2: Enable all subsystems\n");
    uint8_t enable_all[] = {0xFF, 0xFF, 0xFF, 0xFF};
    ctrl.bRequest = 0x20;
    ctrl.data = enable_all;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    printf("Step 3: Set 6DOF mode with magic\n");
    uint8_t dof6_magic[] = {0x36, 0x44, 0x4F, 0x46};  // "6DOF"
    ctrl.bRequest = 0x40;
    ctrl.wValue = 0x0006;  // 6 degrees
    ctrl.data = dof6_magic;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    printf("Step 4: Enable tracking subsystem\n");
    uint8_t track[] = {0x01, 0x01, 0x01, 0x01};
    ctrl.bRequest = 0x41;
    ctrl.data = track;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    printf("Step 5: Return to telemetry and check format\n");
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequest = 0x01;
    ctrl.data = telemetry;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    
    // Read extended telemetry
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 128) {
        printf("Extended telemetry: %d bytes\n", ret);
        
        // Check bytes 128-256 for position data
        printf("Checking for 6DOF data at bytes 128+:\n");
        for (int i = 128; i < ret && i < 192; i += 4) {
            float *f = (float*)&buffer[i];
            if (*f != 0.0 && *f > -1000 && *f < 1000) {
                printf("  Possible float at %d: %f\n", i, *f);
            }
        }
    }
}

void scan_all_interfaces(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[256];
    
    printf("\n=== Scanning all interface/endpoint combinations ===\n");
    
    for (int iface = 0; iface < 4; iface++) {
        printf("\nInterface %d:\n", iface);
        
        for (int ep = 0; ep < 16; ep++) {
            ctrl.bRequestType = 0xC1;
            ctrl.bRequest = 0x01;
            ctrl.wValue = 0x0000;
            ctrl.wIndex = (iface << 8) | ep;
            ctrl.wLength = 64;
            ctrl.data = buffer;
            ctrl.timeout = 100;
            
            int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
            if (ret > 0) {
                // Check if response is unique
                if (buffer[0] != 0x00 || buffer[1] != 0x40) {
                    printf("  Endpoint %d: Unique data! ", ep);
                    for (int i = 0; i < 16; i++) {
                        printf("%02x ", buffer[i]);
                    }
                    printf("\n");
                }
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
    
    printf("Deep exploration of Rokid Max2 capabilities...\n");
    
    // Explore SRAM addresses we found
    printf("\n=== Exploring SRAM regions ===\n");
    uint32_t addrs[] = {0x20000500, 0x20000544, 0x200005B4, 0x20000634};
    for (int i = 0; i < 4; i++) {
        read_memory_region(usb_fd, addrs[i], 64);
    }
    
    explore_camera_endpoints(usb_fd);
    test_6dof_activation(usb_fd);
    scan_all_interfaces(usb_fd);
    
    return 0;
}