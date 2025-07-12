#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/hidraw.h>
#include <linux/input.h>
#include <dirent.h>

// Try to find and communicate with Rokid HID interface
// The glasses should expose sensor data through HID reports

int probe_hidraw_device(const char* device) {
    printf("\nProbing %s:\n", device);
    
    int fd = open(device, O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        printf("  Cannot open: %s\n", strerror(errno));
        return -1;
    }
    
    // Get device info
    struct hidraw_devinfo info;
    if (ioctl(fd, HIDIOCGRAWINFO, &info) >= 0) {
        printf("  VID: 0x%04X, PID: 0x%04X\n", info.vendor, info.product);
        
        // Check if it's Rokid
        if (info.vendor == 0x04D2 && info.product == 0x2002) {
            printf("  *** ROKID MAX2 FOUND! ***\n");
            
            // Get device name
            char name[256] = {0};
            if (ioctl(fd, HIDIOCGRAWNAME(256), name) >= 0) {
                printf("  Name: %s\n", name);
            }
            
            // Get report descriptor size
            int desc_size = 0;
            if (ioctl(fd, HIDIOCGRDESCSIZE, &desc_size) >= 0) {
                printf("  Report descriptor size: %d bytes\n", desc_size);
                
                // Get report descriptor
                struct hidraw_report_descriptor desc;
                desc.size = desc_size;
                if (ioctl(fd, HIDIOCGRDESC, &desc) >= 0) {
                    printf("  Report descriptor (first 64 bytes):\n  ");
                    for (int i = 0; i < (desc_size < 64 ? desc_size : 64); i++) {
                        printf("%02X ", desc.value[i]);
                        if ((i + 1) % 16 == 0) printf("\n  ");
                    }
                    printf("\n");
                }
            }
            
            // Try to read data
            printf("\n  Attempting to read sensor data...\n");
            
            unsigned char buffer[256];
            int attempts = 10;
            
            while (attempts-- > 0) {
                int n = read(fd, buffer, sizeof(buffer));
                if (n > 0) {
                    printf("  Got %d bytes: ", n);
                    for (int i = 0; i < (n < 32 ? n : 32); i++) {
                        printf("%02X ", buffer[i]);
                    }
                    printf("\n");
                    
                    // Try to interpret as sensor data
                    if (n >= 12) {
                        float* floats = (float*)buffer;
                        printf("  As floats: %.3f, %.3f, %.3f\n", 
                               floats[0], floats[1], floats[2]);
                    }
                } else if (errno != EAGAIN) {
                    printf("  Read error: %s\n", strerror(errno));
                    break;
                }
                
                usleep(100000); // 100ms
            }
            
            close(fd);
            return 1; // Found Rokid
        }
    }
    
    close(fd);
    return 0;
}

int main() {
    printf("=== Rokid HID Protocol Probe ===\n");
    
    // First, let's see what the kernel knows about USB HID devices
    printf("\nChecking kernel HID devices:\n");
    system("cat /sys/kernel/debug/hid/*/rdesc 2>/dev/null | head -20");
    
    // Check all hidraw devices
    DIR* dir = opendir("/dev");
    if (dir) {
        struct dirent* ent;
        while ((ent = readdir(dir)) != NULL) {
            if (strncmp(ent->d_name, "hidraw", 6) == 0) {
                char path[256];
                snprintf(path, sizeof(path), "/dev/%s", ent->d_name);
                if (probe_hidraw_device(path) > 0) {
                    // Found Rokid device
                    break;
                }
            }
        }
        closedir(dir);
    }
    
    // Also check if Android exposed it differently
    printf("\nChecking for Android-specific interfaces:\n");
    system("ls -la /sys/class/android_usb/android0/");
    
    return 0;
}