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
#include <time.h>
#include <math.h>

volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

// Rokid packet structures based on findings
typedef struct {
    uint16_t header;    // 0x4000 seems to be a header
    int16_t data[31];   // Rest of the 64-byte packet
} RokidPacket;

void decode_sensor_data(uint8_t *data, int len) {
    if (len < 64) return;
    
    // The pattern 0x00 0x40 0xbf 0xff suggests:
    // 0x4000 = header (little endian)
    // 0xffbf = possibly flags or counter
    
    uint16_t header = *(uint16_t*)data;
    uint16_t flags = *(uint16_t*)(data + 2);
    
    printf("Header: 0x%04x, Flags: 0x%04x\n", header, flags);
    
    // Try interpreting rest as sensor data
    int16_t *values = (int16_t*)(data + 4);
    float *floats = (float*)(data + 4);
    
    // Check if values look like sensor data (reasonable ranges)
    int looks_like_imu = 1;
    for (int i = 0; i < 6; i++) {
        if (abs(values[i]) > 32000) {
            looks_like_imu = 0;
            break;
        }
    }
    
    if (looks_like_imu && values[0] != 0) {
        printf("Possible IMU data (int16):\n");
        printf("  Accel: %+6d %+6d %+6d\n", values[0], values[1], values[2]);
        printf("  Gyro:  %+6d %+6d %+6d\n", values[3], values[4], values[5]);
        if (len >= 24) {
            printf("  Mag:   %+6d %+6d %+6d\n", values[6], values[7], values[8]);
        }
    }
    
    // Also try as floats
    int looks_like_float = 1;
    for (int i = 0; i < 3; i++) {
        if (!isfinite(floats[i]) || fabs(floats[i]) > 1000.0f) {
            looks_like_float = 0;
            break;
        }
    }
    
    if (looks_like_float && floats[0] != 0.0f) {
        printf("Possible IMU data (float):\n");
        printf("  Values: %.3f %.3f %.3f\n", floats[0], floats[1], floats[2]);
    }
}

void explore_vendor_protocol(int fd) {
    printf("\n=== Exploring Vendor Protocol ===\n");
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[256];
    
    // Map out all vendor commands
    printf("Mapping vendor command space...\n");
    
    for (int req = 0x00; req <= 0xFF; req++) {
        ctrl.bRequestType = 0xC1;  // Device to host, vendor, interface
        ctrl.bRequest = req;
        ctrl.wValue = 0x0000;
        ctrl.wIndex = 0x0000;
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 50;
        
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("\nCommand 0x%02x: %d bytes\n", req, ret);
            
            // Show first 32 bytes
            for (int i = 0; i < ret && i < 32; i++) {
                printf("%02x ", buffer[i]);
                if ((i + 1) % 16 == 0) printf("\n");
            }
            if (ret % 16 != 0) printf("\n");
            
            // Try to decode
            decode_sensor_data(buffer, ret);
            
            // If this looks promising, try different wValue/wIndex
            if (ret == 64) {
                printf("Testing variations of command 0x%02x...\n", req);
                
                // Try different wValue
                for (int val = 0; val <= 3; val++) {
                    ctrl.wValue = val;
                    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
                    if (ret > 0 && memcmp(buffer, ctrl.data, ret) != 0) {
                        printf("  wValue=%d gives different data\n", val);
                    }
                }
                ctrl.wValue = 0;
                
                // Try different wIndex
                for (int idx = 0; idx <= 3; idx++) {
                    ctrl.wIndex = idx;
                    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
                    if (ret > 0 && memcmp(buffer, ctrl.data, ret) != 0) {
                        printf("  wIndex=%d gives different data\n", idx);
                    }
                }
            }
        }
    }
}

void continuous_vendor_read(int fd) {
    printf("\n=== Continuous Vendor Data Stream ===\n");
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    uint8_t last_buffer[64] = {0};
    
    // Use the commands that returned data (0x01, 0x02)
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;  // This returned data
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;
    ctrl.wLength = 64;
    ctrl.data = buffer;
    ctrl.timeout = 20;  // Fast timeout for high rate
    
    int packets = 0;
    time_t start = time(NULL);
    
    printf("Reading vendor command 0x01 continuously...\n");
    
    while (running) {
        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret == 64) {
            packets++;
            
            // Check if data changed
            if (memcmp(buffer, last_buffer, 64) != 0) {
                time_t elapsed = time(NULL) - start;
                float rate = elapsed > 0 ? (float)packets / elapsed : 0;
                
                printf("\r[%d packets, %.1f Hz] Changed: ", packets, rate);
                
                // Find what changed
                int changes = 0;
                for (int i = 0; i < 64; i += 2) {
                    if (*(uint16_t*)(buffer + i) != *(uint16_t*)(last_buffer + i)) {
                        if (changes++ < 6) {
                            printf("[%d]:%04x->%04x ", i/2, 
                                   *(uint16_t*)(last_buffer + i),
                                   *(uint16_t*)(buffer + i));
                        }
                    }
                }
                
                memcpy(last_buffer, buffer, 64);
                fflush(stdout);
            }
        }
        
        // Also try command 0x02
        ctrl.bRequest = 0x02;
        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret == 64 && memcmp(buffer, last_buffer, 64) != 0) {
            printf("\nCmd 0x02 data: ");
            for (int i = 0; i < 16; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
        }
        ctrl.bRequest = 0x01;  // Back to 0x01
    }
    
    printf("\n\nTotal packets: %d\n", packets);
}

void try_enable_sensors(int fd) {
    printf("\n=== Trying to Enable Sensors ===\n");
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    
    // Common sensor enable patterns
    uint8_t enable_cmds[][8] = {
        {0x01, 0x00, 0x00, 0x00},  // Simple enable
        {0x01, 0x01, 0x00, 0x00},  // Enable with mode
        {0xFF, 0xFF, 0xFF, 0xFF},  // All on
        {0x52, 0x4B, 0x49, 0x44},  // "RKID"
        {0x53, 0x54, 0x52, 0x54},  // "STRT"
    };
    
    // Try vendor SET commands
    for (int cmd = 0x01; cmd <= 0x10; cmd++) {
        for (int i = 0; i < sizeof(enable_cmds)/sizeof(enable_cmds[0]); i++) {
            ctrl.bRequestType = 0x41;  // Host to device, vendor, interface
            ctrl.bRequest = cmd;
            ctrl.wValue = 0x0000;
            ctrl.wIndex = 0x0000;
            ctrl.wLength = 4;
            ctrl.data = enable_cmds[i];
            ctrl.timeout = 100;
            
            int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
            if (ret >= 0) {
                printf("SET command 0x%02x with pattern %d: Success\n", cmd, i);
                
                // Check if it changed the GET response
                ctrl.bRequestType = 0xC1;
                ctrl.bRequest = 0x01;
                ctrl.wLength = 64;
                ctrl.data = buffer;
                
                ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
                if (ret > 0) {
                    printf("  Response changed to: ");
                    for (int j = 0; j < 16; j++) {
                        printf("%02x ", buffer[j]);
                    }
                    printf("\n");
                }
            }
        }
    }
}

int main(int argc, char *argv[]) {
    int usb_fd = -1;
    
    if (argc > 1) {
        usb_fd = atoi(argv[1]);
    } else {
        char *fd_str = getenv("TERMUX_USB_FD");
        if (fd_str) usb_fd = atoi(fd_str);
    }
    
    if (usb_fd < 0) {
        printf("Usage: termux-usb -r -E -e './rokid_vendor_protocol' /dev/bus/usb/002/002\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("=== Rokid Max2 Vendor Protocol Analysis ===\n");
    printf("FD: %d\n", usb_fd);
    
    // We already know audio interfaces work, focus on vendor
    explore_vendor_protocol(usb_fd);
    try_enable_sensors(usb_fd);
    continuous_vendor_read(usb_fd);
    
    return 0;
}