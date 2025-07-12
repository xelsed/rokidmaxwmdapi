#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>

void decode_memory_addresses(uint8_t *data, int len) {
    printf("\n=== Analyzing Memory Addresses ===\n");
    
    // The pattern appears to be 32-bit ARM addresses
    for (int i = 64; i < len && i < 128; i += 4) {
        uint32_t addr = data[i] | (data[i+1] << 8) | (data[i+2] << 16) | (data[i+3] << 24);
        if (addr != 0) {
            printf("Offset %d: 0x%08X", i, addr);
            
            // ARM memory regions
            if ((addr & 0xFF000000) == 0x20000000) {
                printf(" (SRAM region)");
            } else if ((addr & 0xFF000000) == 0x08000000) {
                printf(" (Flash region)");
            } else if ((addr & 0xFF000000) == 0x40000000) {
                printf(" (Peripheral region)");
            }
            
            printf("\n");
        }
    }
}

void test_streaming_mode(int fd) {
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    printf("\n=== Testing Streaming Modes ===\n");
    
    // Try to enable streaming with different patterns
    uint8_t patterns[][4] = {
        {0x53, 0x54, 0x52, 0x4D},  // "STRM"
        {0x01, 0x00, 0x01, 0x00},  // Stream enable
        {0xFF, 0x00, 0xFF, 0x00},  // Alternate pattern
        {0x06, 0xD0, 0x0F, 0x01},  // 6DOF + stream
    };
    
    for (int i = 0; i < 4; i++) {
        printf("\nTrying pattern %d: ", i);
        for (int j = 0; j < 4; j++) printf("%02x ", patterns[i][j]);
        printf("\n");
        
        // Send enable
        ctrl.bRequestType = 0x41;
        ctrl.bRequest = 0x50;  // Mode command
        ctrl.wValue = 0x0001;  // Enable
        ctrl.wIndex = 0x0000;
        ctrl.wLength = 4;
        ctrl.data = patterns[i];
        ctrl.timeout = 500;
        
        if (ioctl(fd, USBDEVFS_CONTROL, &ctrl) >= 0) {
            printf("✅ Pattern sent\n");
            
            // Try bulk/interrupt endpoints
            printf("Checking for streaming data...\n");
            
            // Return to telemetry mode
            uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
            ctrl.bRequest = 0x01;
            ctrl.data = telemetry;
            ioctl(fd, USBDEVFS_CONTROL, &ctrl);
            
            // Read extended format
            ctrl.bRequestType = 0xC1;
            ctrl.bRequest = 0x01;
            ctrl.wLength = 512;
            ctrl.data = buffer;
            
            int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
            if (ret > 128) {
                printf("Extended data received: %d bytes\n", ret);
                
                // Check for changing data beyond standard telemetry
                int changes = 0;
                for (int j = 128; j < ret; j++) {
                    if (buffer[j] != 0) changes++;
                }
                
                if (changes > 10) {
                    printf("⚠️ Significant data in extended region!\n");
                    decode_memory_addresses(buffer, ret);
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
    
    printf("Checking extended capabilities...\n");
    
    // First, query all info commands
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[512];
    
    uint8_t info_cmds[] = {0x80, 0x81, 0x82, 0x83, 0x84, 0x85};
    
    for (int i = 0; i < sizeof(info_cmds); i++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = info_cmds[i];
        ctrl.wValue = 0x0000;
        ctrl.wIndex = 0x0000;
        ctrl.wLength = 256;
        ctrl.data = buffer;
        ctrl.timeout = 500;
        
        int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("\nCommand 0x%02X returned %d bytes:\n", info_cmds[i], ret);
            
            // Show first line as hex
            for (int j = 0; j < 16 && j < ret; j++) {
                printf("%02x ", buffer[j]);
            }
            printf("\n");
            
            // Show as ASCII if readable
            printf("ASCII: ");
            for (int j = 0; j < ret && j < 64; j++) {
                if (buffer[j] >= 32 && buffer[j] < 127) {
                    printf("%c", buffer[j]);
                } else if (buffer[j] == 0) {
                    break;
                }
            }
            printf("\n");
        }
    }
    
    // Test streaming modes
    test_streaming_mode(usb_fd);
    
    return 0;
}