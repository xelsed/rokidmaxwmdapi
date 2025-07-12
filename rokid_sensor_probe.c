#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <string.h>
#include <errno.h>

void probe_sysfs_sensors() {
    printf("=== Probing /sys Filesystem for Sensors ===\n");
    
    // Common sensor paths
    const char* sensor_paths[] = {
        "/sys/class/input",
        "/sys/devices/virtual/input",
        "/sys/bus/iio/devices",
        "/sys/class/sensors",
        "/sys/devices/platform",
        NULL
    };
    
    for (int i = 0; sensor_paths[i]; i++) {
        DIR* dir = opendir(sensor_paths[i]);
        if (!dir) continue;
        
        printf("\nChecking %s:\n", sensor_paths[i]);
        struct dirent* entry;
        while ((entry = readdir(dir))) {
            if (entry->d_name[0] == '.') continue;
            
            char path[512];
            snprintf(path, sizeof(path), "%s/%s/name", sensor_paths[i], entry->d_name);
            
            FILE* f = fopen(path, "r");
            if (f) {
                char name[256];
                if (fgets(name, sizeof(name), f)) {
                    name[strcspn(name, "\n")] = 0;
                    if (strstr(name, "rokid") || strstr(name, "Rokid") ||
                        strstr(name, "icm") || strstr(name, "akm") ||
                        strstr(name, "gyro") || strstr(name, "accel")) {
                        printf("  Found: %s -> %s\n", entry->d_name, name);
                    }
                }
                fclose(f);
            }
        }
        closedir(dir);
    }
}

void check_android_sensors() {
    printf("\n=== Checking Android Sensor Properties ===\n");
    
    FILE* p = popen("getprop | grep -i sensor", "r");
    if (p) {
        char line[256];
        while (fgets(line, sizeof(line), p)) {
            printf("%s", line);
        }
        pclose(p);
    }
}

void check_input_devices() {
    printf("\n=== Checking Input Devices ===\n");
    
    DIR* dir = opendir("/dev/input");
    if (!dir) {
        printf("Cannot open /dev/input\n");
        return;
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir))) {
        if (strncmp(entry->d_name, "event", 5) == 0) {
            char path[256];
            snprintf(path, sizeof(path), "/sys/class/input/%s/device/name", entry->d_name);
            
            FILE* f = fopen(path, "r");
            if (f) {
                char name[256];
                if (fgets(name, sizeof(name), f)) {
                    name[strcspn(name, "\n")] = 0;
                    printf("  %s: %s\n", entry->d_name, name);
                }
                fclose(f);
            }
        }
    }
    closedir(dir);
}

int main() {
    printf("=== Rokid Sensor Probe ===\n");
    printf("Searching for IMU, accelerometer, gyroscope data...\n\n");
    
    probe_sysfs_sensors();
    check_android_sensors();
    check_input_devices();
    
    return 0;
}