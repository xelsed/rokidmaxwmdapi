#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <linux/hidraw.h>
#include <sys/ioctl.h>
#include <linux/input.h>

#define MAX_DESCRIPTOR_SIZE 4096

// HID Report IDs
#define REPORT_ID_BUTTONS    0x01
#define REPORT_ID_GESTURE    0x02
#define REPORT_ID_SENSOR     0x03
#define REPORT_ID_TOUCH      0x04

// Button masks
#define BTN_VOLUME_UP    0x01
#define BTN_VOLUME_DOWN  0x02
#define BTN_BRIGHTNESS_UP 0x04
#define BTN_BRIGHTNESS_DOWN 0x08
#define BTN_POWER        0x10
#define BTN_MENU         0x20

struct hid_button_report {
    uint8_t report_id;
    uint8_t buttons;
    uint8_t modifiers;
    uint8_t reserved;
} __attribute__((packed));

struct hid_gesture_report {
    uint8_t report_id;
    uint8_t gesture_id;
    int16_t x_delta;
    int16_t y_delta;
    uint8_t confidence;
    uint8_t reserved;
} __attribute__((packed));

void print_hex_dump(uint8_t* data, int len) {
    for (int i = 0; i < len; i++) {
        printf("%02X ", data[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    if (len % 16 != 0) printf("\n");
}

void decode_hid_descriptor(uint8_t* desc, int size) {
    printf("\n=== HID Report Descriptor Analysis ===\n");
    printf("Descriptor Size: %d bytes\n", size);
    
    int i = 0;
    while (i < size) {
        uint8_t prefix = desc[i];
        uint8_t tag = (prefix >> 4) & 0x0F;
        uint8_t type = (prefix >> 2) & 0x03;
        uint8_t size_code = prefix & 0x03;
        
        int data_size = 0;
        if (size_code == 0) data_size = 0;
        else if (size_code == 1) data_size = 1;
        else if (size_code == 2) data_size = 2;
        else if (size_code == 3) data_size = 4;
        
        // Print item type
        printf("\n[%04X] ", i);
        
        // Main items
        if (type == 0) {
            switch (tag) {
                case 0x8: printf("Input"); break;
                case 0x9: printf("Output"); break;
                case 0xA: printf("Collection"); break;
                case 0xB: printf("Feature"); break;
                case 0xC: printf("End Collection"); break;
                default: printf("Unknown Main 0x%X", tag);
            }
        }
        // Global items
        else if (type == 1) {
            switch (tag) {
                case 0x0: printf("Usage Page"); break;
                case 0x1: printf("Logical Minimum"); break;
                case 0x2: printf("Logical Maximum"); break;
                case 0x3: printf("Physical Minimum"); break;
                case 0x4: printf("Physical Maximum"); break;
                case 0x5: printf("Unit Exponent"); break;
                case 0x6: printf("Unit"); break;
                case 0x7: printf("Report Size"); break;
                case 0x8: printf("Report ID"); break;
                case 0x9: printf("Report Count"); break;
                default: printf("Unknown Global 0x%X", tag);
            }
        }
        // Local items
        else if (type == 2) {
            switch (tag) {
                case 0x0: printf("Usage"); break;
                case 0x1: printf("Usage Minimum"); break;
                case 0x2: printf("Usage Maximum"); break;
                default: printf("Unknown Local 0x%X", tag);
            }
        }
        
        // Print data
        if (data_size > 0) {
            printf(" (");
            for (int j = 0; j < data_size; j++) {
                if (i + 1 + j < size) {
                    printf("%02X", desc[i + 1 + j]);
                    if (j < data_size - 1) printf(" ");
                }
            }
            printf(")");
            
            // Decode common values
            if (type == 1 && tag == 0 && data_size >= 1) { // Usage Page
                uint16_t page = desc[i + 1];
                if (data_size == 2) page |= (desc[i + 2] << 8);
                
                printf(" -> ");
                switch (page) {
                    case 0x01: printf("Generic Desktop"); break;
                    case 0x07: printf("Keyboard/Keypad"); break;
                    case 0x08: printf("LED"); break;
                    case 0x09: printf("Button"); break;
                    case 0x0C: printf("Consumer"); break;
                    case 0x0D: printf("Digitizer"); break;
                    case 0xFF00: printf("Vendor Defined"); break;
                    default: printf("Page 0x%04X", page);
                }
            }
        }
        
        i += 1 + data_size;
    }
    printf("\n");
}

void monitor_hid_events(const char* device) {
    int fd = open(device, O_RDONLY);
    if (fd < 0) {
        perror("Failed to open HID device");
        return;
    }
    
    printf("\n=== Monitoring HID Events on %s ===\n", device);
    printf("Press buttons on the Rokid glasses...\n");
    
    uint8_t buffer[256];
    while (1) {
        int res = read(fd, buffer, sizeof(buffer));
        if (res > 0) {
            printf("\nHID Report (%d bytes):\n", res);
            print_hex_dump(buffer, res);
            
            // Try to decode based on report ID
            if (res >= 1) {
                uint8_t report_id = buffer[0];
                
                if (report_id == REPORT_ID_BUTTONS && res >= sizeof(struct hid_button_report)) {
                    struct hid_button_report* btn = (struct hid_button_report*)buffer;
                    printf("Button Report:\n");
                    if (btn->buttons & BTN_VOLUME_UP) printf("  - Volume Up\n");
                    if (btn->buttons & BTN_VOLUME_DOWN) printf("  - Volume Down\n");
                    if (btn->buttons & BTN_BRIGHTNESS_UP) printf("  - Brightness Up\n");
                    if (btn->buttons & BTN_BRIGHTNESS_DOWN) printf("  - Brightness Down\n");
                    if (btn->buttons & BTN_POWER) printf("  - Power\n");
                    if (btn->buttons & BTN_MENU) printf("  - Menu\n");
                }
                else if (report_id == REPORT_ID_GESTURE && res >= sizeof(struct hid_gesture_report)) {
                    struct hid_gesture_report* gest = (struct hid_gesture_report*)buffer;
                    printf("Gesture Report:\n");
                    printf("  - Gesture ID: %d\n", gest->gesture_id);
                    printf("  - Delta: (%d, %d)\n", gest->x_delta, gest->y_delta);
                    printf("  - Confidence: %d%%\n", gest->confidence);
                }
            }
        }
        usleep(10000); // 10ms
    }
    
    close(fd);
}

void extract_hid_info() {
    printf("=== Rokid Max2 HID Decoder ===\n");
    
    // Try to get HID descriptor from hidraw device
    int fd = open("/dev/hidraw0", O_RDONLY);
    if (fd < 0) {
        printf("Cannot open /dev/hidraw0 - need permissions\n");
        printf("\nTrying sysfs approach...\n");
        
        // Try sysfs
        system("find /sys/bus/hid/devices -name 'report_descriptor' 2>/dev/null | while read f; do echo \"=== $f ===\"; xxd -g 1 \"$f\" 2>/dev/null | head -20; done");
        
        return;
    }
    
    // Get HID info
    struct hidraw_devinfo info;
    if (ioctl(fd, HIDIOCGRAWINFO, &info) >= 0) {
        printf("\n=== HID Device Info ===\n");
        printf("Bus Type: %d\n", info.bustype);
        printf("Vendor ID: 0x%04X\n", info.vendor);
        printf("Product ID: 0x%04X\n", info.product);
        
        if (info.vendor == 0x04D2 && info.product == 0x2002) {
            printf("This is the Rokid Max2!\n");
        }
    }
    
    // Get report descriptor size
    int desc_size = 0;
    if (ioctl(fd, HIDIOCGRDESCSIZE, &desc_size) >= 0) {
        printf("\nReport Descriptor Size: %d bytes\n", desc_size);
        
        if (desc_size > 0 && desc_size < MAX_DESCRIPTOR_SIZE) {
            uint8_t* desc = malloc(desc_size);
            
            struct hidraw_report_descriptor rpt_desc;
            rpt_desc.size = desc_size;
            
            if (ioctl(fd, HIDIOCGRDESC, &rpt_desc) >= 0) {
                printf("\n=== Raw Report Descriptor ===\n");
                print_hex_dump(rpt_desc.value, desc_size);
                
                // Decode the descriptor
                decode_hid_descriptor(rpt_desc.value, desc_size);
            }
            
            free(desc);
        }
    }
    
    close(fd);
    
    // Try monitoring events
    monitor_hid_events("/dev/hidraw0");
}

int main() {
    extract_hid_info();
    
    // Also check input devices
    printf("\n=== Input Devices ===\n");
    system("grep -H '' /sys/class/input/event*/device/name 2>/dev/null | grep -i rokid");
    
    return 0;
}