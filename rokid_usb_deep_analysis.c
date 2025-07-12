#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <dirent.h>
#include <libusb-1.0/libusb.h>

#define ROKID_VID 0x04d2
#define ROKID_PID 0x2002

void print_endpoint(const struct libusb_endpoint_descriptor *endpoint) {
    printf("      Endpoint Address: 0x%02x\n", endpoint->bEndpointAddress);
    printf("      Transfer Type: ");
    switch (endpoint->bmAttributes & 0x03) {
        case LIBUSB_TRANSFER_TYPE_CONTROL: printf("Control\n"); break;
        case LIBUSB_TRANSFER_TYPE_ISOCHRONOUS: printf("Isochronous\n"); break;
        case LIBUSB_TRANSFER_TYPE_BULK: printf("Bulk\n"); break;
        case LIBUSB_TRANSFER_TYPE_INTERRUPT: printf("Interrupt\n"); break;
    }
    printf("      Max Packet Size: %d\n", endpoint->wMaxPacketSize);
    printf("      Interval: %d\n", endpoint->bInterval);
    printf("\n");
}

void analyze_sysfs_endpoints() {
    printf("\n=== Analyzing sysfs USB endpoints ===\n");
    
    char path[512];
    for (int intf = 0; intf < 4; intf++) {
        snprintf(path, sizeof(path), "/sys/bus/usb/devices/2-1/2-1:1.%d/", intf);
        DIR *dir = opendir(path);
        if (!dir) continue;
        
        printf("\nInterface %d endpoints:\n", intf);
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (strncmp(entry->d_name, "ep_", 3) == 0) {
                char ep_path[1024];
                snprintf(ep_path, sizeof(ep_path), "%s%s/", path, entry->d_name);
                
                // Read endpoint info
                char type_path[1024], direction_path[1024], interval_path[1024];
                snprintf(type_path, sizeof(type_path), "%stype", ep_path);
                snprintf(direction_path, sizeof(direction_path), "%sdirection", ep_path);
                snprintf(interval_path, sizeof(interval_path), "%sinterval", ep_path);
                
                FILE *f = fopen(type_path, "r");
                if (f) {
                    char type[32];
                    fscanf(f, "%s", type);
                    fclose(f);
                    printf("  Endpoint %s: Type=%s", entry->d_name, type);
                }
                
                f = fopen(direction_path, "r");
                if (f) {
                    char dir[32];
                    fscanf(f, "%s", dir);
                    fclose(f);
                    printf(", Direction=%s", dir);
                }
                
                f = fopen(interval_path, "r");
                if (f) {
                    char interval[32];
                    fscanf(f, "%s", interval);
                    fclose(f);
                    printf(", Interval=%s", interval);
                }
                printf("\n");
            }
        }
        closedir(dir);
    }
}

void check_android_usb_permissions() {
    printf("\n=== Checking Android USB permissions ===\n");
    
    // Check if we can access USB device nodes
    system("ls -la /dev/bus/usb/002/* 2>&1 | grep '04d2\\|2002'");
    
    // Check SELinux context
    printf("\nSELinux context:\n");
    system("ls -Z /dev/bus/usb/002/* 2>&1 | head -5");
    
    // Check process capabilities
    printf("\nProcess capabilities:\n");
    system("cat /proc/self/status | grep Cap");
}

void analyze_usb_with_libusb() {
    printf("\n=== LibUSB Analysis ===\n");
    
    libusb_context *ctx = NULL;
    int r = libusb_init(&ctx);
    if (r < 0) {
        printf("Failed to initialize libusb: %s\n", libusb_error_name(r));
        return;
    }
    
    libusb_device **devs;
    ssize_t cnt = libusb_get_device_list(ctx, &devs);
    if (cnt < 0) {
        printf("Failed to get device list\n");
        libusb_exit(ctx);
        return;
    }
    
    printf("Found %zd USB devices\n", cnt);
    
    for (ssize_t i = 0; i < cnt; i++) {
        struct libusb_device_descriptor desc;
        r = libusb_get_device_descriptor(devs[i], &desc);
        if (r < 0) continue;
        
        if (desc.idVendor == ROKID_VID && desc.idProduct == ROKID_PID) {
            printf("\nFound Rokid Max2!\n");
            printf("  Bus: %d, Port: %d\n", 
                   libusb_get_bus_number(devs[i]),
                   libusb_get_port_number(devs[i]));
            
            // Try to open device
            libusb_device_handle *handle;
            r = libusb_open(devs[i], &handle);
            if (r < 0) {
                printf("  Cannot open device: %s\n", libusb_error_name(r));
                printf("  This is expected without root on Android\n");
            } else {
                printf("  Device opened successfully!\n");
                
                // Get string descriptors
                unsigned char string[256];
                if (libusb_get_string_descriptor_ascii(handle, desc.iManufacturer, string, sizeof(string)) > 0) {
                    printf("  Manufacturer: %s\n", string);
                }
                if (libusb_get_string_descriptor_ascii(handle, desc.iProduct, string, sizeof(string)) > 0) {
                    printf("  Product: %s\n", string);
                }
                if (libusb_get_string_descriptor_ascii(handle, desc.iSerialNumber, string, sizeof(string)) > 0) {
                    printf("  Serial: %s\n", string);
                }
                
                libusb_close(handle);
            }
            
            // Get config descriptor
            struct libusb_config_descriptor *config;
            r = libusb_get_active_config_descriptor(devs[i], &config);
            if (r == 0) {
                printf("\n  Configuration:\n");
                printf("    Number of interfaces: %d\n", config->bNumInterfaces);
                
                for (int j = 0; j < config->bNumInterfaces; j++) {
                    const struct libusb_interface *interface = &config->interface[j];
                    printf("\n    Interface %d:\n", j);
                    
                    for (int k = 0; k < interface->num_altsetting; k++) {
                        const struct libusb_interface_descriptor *altsetting = &interface->altsetting[k];
                        printf("      Class: 0x%02x, SubClass: 0x%02x, Protocol: 0x%02x\n",
                               altsetting->bInterfaceClass,
                               altsetting->bInterfaceSubClass,
                               altsetting->bInterfaceProtocol);
                        printf("      Number of endpoints: %d\n", altsetting->bNumEndpoints);
                        
                        for (int m = 0; m < altsetting->bNumEndpoints; m++) {
                            print_endpoint(&altsetting->endpoint[m]);
                        }
                    }
                }
                
                libusb_free_config_descriptor(config);
            }
        }
    }
    
    libusb_free_device_list(devs, 1);
    libusb_exit(ctx);
}

void check_termux_api_usb() {
    printf("\n=== Checking Termux API USB capabilities ===\n");
    system("termux-usb -l 2>&1");
}

void analyze_proc_usb() {
    printf("\n=== Analyzing /proc USB info ===\n");
    
    // Check if old /proc/bus/usb exists
    FILE *f = fopen("/proc/bus/usb/devices", "r");
    if (f) {
        char line[1024];
        int found_rokid = 0;
        while (fgets(line, sizeof(line), f)) {
            if (strstr(line, "04d2") || strstr(line, "2002")) {
                found_rokid = 1;
            }
            if (found_rokid && strlen(line) > 2) {
                printf("%s", line);
            }
            if (found_rokid && line[0] == '\n') {
                break;
            }
        }
        fclose(f);
    } else {
        printf("/proc/bus/usb/devices not available\n");
    }
}

void check_udev_rules() {
    printf("\n=== Checking for udev rules ===\n");
    system("ls -la /etc/udev/rules.d/ 2>&1 | head -10");
    system("ls -la /system/etc/udev/rules.d/ 2>&1 | head -10");
}

int main() {
    printf("=== Rokid Max2 Deep Hardware Analysis ===\n");
    
    check_android_usb_permissions();
    analyze_sysfs_endpoints();
    analyze_usb_with_libusb();
    check_termux_api_usb();
    analyze_proc_usb();
    check_udev_rules();
    
    printf("\n=== Summary ===\n");
    printf("The Rokid Max2 has HID and vendor interfaces that contain sensor data.\n");
    printf("Android's security model prevents direct access without root.\n");
    printf("Possible non-root solutions:\n");
    printf("1. Use Android USB Host API in a Java/Kotlin app\n");
    printf("2. Use Termux:API if it supports USB devices\n");
    printf("3. Find alternative communication channel\n");
    
    return 0;
}