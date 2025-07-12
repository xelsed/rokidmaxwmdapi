#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/hidraw.h>
#include <sys/ioctl.h>
#include <string.h>
#include <dirent.h>

int main() {
    printf("=== Searching for Rokid Glasses Hardware ===\n\n");
    
    // Check all hidraw devices
    DIR *dir = opendir("/dev");
    struct dirent *ent;
    
    printf("Checking HID devices:\n");
    while ((ent = readdir(dir)) != NULL) {
        if (strncmp(ent->d_name, "hidraw", 6) == 0) {
            char path[256];
            snprintf(path, sizeof(path), "/dev/%s", ent->d_name);
            
            int fd = open(path, O_RDONLY);
            if (fd >= 0) {
                struct hidraw_devinfo info;
                char name[256] = {0};
                
                if (ioctl(fd, HIDIOCGRAWINFO, &info) >= 0) {
                    printf("\n%s:\n", path);
                    printf("  VID: 0x%04X, PID: 0x%04X\n", info.vendor, info.product);
                    
                    if (ioctl(fd, HIDIOCGRAWNAME(256), name) >= 0) {
                        printf("  Name: %s\n", name);
                    }
                    
                    // Check if this might be Rokid
                    if (info.vendor == 0x04D2) {
                        printf("  *** ROKID DEVICE FOUND! ***\n");
                    }
                }
                close(fd);
            }
        }
    }
    closedir(dir);
    
    // Check video devices
    printf("\n\nChecking video devices:\n");
    dir = opendir("/sys/class/video4linux");
    if (dir) {
        while ((ent = readdir(dir)) != NULL) {
            if (strncmp(ent->d_name, "video", 5) == 0) {
                char path[512];
                char name[256] = {0};
                
                snprintf(path, sizeof(path), "/sys/class/video4linux/%s/name", ent->d_name);
                FILE *f = fopen(path, "r");
                if (f) {
                    fgets(name, sizeof(name), f);
                    printf("  %s: %s", ent->d_name, name);
                    fclose(f);
                }
            }
        }
        closedir(dir);
    }
    
    // Check i2c devices (sensors often on i2c)
    printf("\n\nChecking I2C devices:\n");
    for (int i = 0; i < 10; i++) {
        char path[256];
        snprintf(path, sizeof(path), "/sys/class/i2c-adapter/i2c-%d/name", i);
        FILE *f = fopen(path, "r");
        if (f) {
            char name[256] = {0};
            fgets(name, sizeof(name), f);
            printf("  i2c-%d: %s", i, name);
            fclose(f);
        }
    }
    
    return 0;
}