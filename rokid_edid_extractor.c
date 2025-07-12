#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

#define EDID_LENGTH 128
#define EDID_EXTENSION_LENGTH 128

struct edid_info {
    uint16_t h_active;
    uint16_t v_active;
    uint16_t h_blank;
    uint16_t v_blank;
    uint8_t h_sync_offset;
    uint8_t h_sync_width;
    uint8_t v_sync_offset;
    uint8_t v_sync_width;
    uint16_t h_size_mm;
    uint16_t v_size_mm;
    uint8_t h_border;
    uint8_t v_border;
    uint32_t pixel_clock;
    uint8_t refresh_rate;
};

void print_edid_hex(uint8_t* edid) {
    printf("\n=== Raw EDID Data ===\n");
    for (int i = 0; i < EDID_LENGTH; i++) {
        printf("%02X ", edid[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    printf("\n");
}

void parse_edid_header(uint8_t* edid) {
    printf("\n=== EDID Header Information ===\n");
    
    // Check EDID header
    uint8_t header[] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00};
    if (memcmp(edid, header, 8) == 0) {
        printf("Valid EDID header found\n");
    } else {
        printf("Invalid EDID header!\n");
        return;
    }
    
    // Manufacturer ID
    uint16_t mfg_id = (edid[8] << 8) | edid[9];
    char mfg[4];
    mfg[0] = ((mfg_id >> 10) & 0x1F) + 'A' - 1;
    mfg[1] = ((mfg_id >> 5) & 0x1F) + 'A' - 1;
    mfg[2] = (mfg_id & 0x1F) + 'A' - 1;
    mfg[3] = '\0';
    printf("Manufacturer: %s\n", mfg);
    
    // Product code
    uint16_t product_code = edid[10] | (edid[11] << 8);
    printf("Product Code: 0x%04X\n", product_code);
    
    // Serial number
    uint32_t serial = edid[12] | (edid[13] << 8) | (edid[14] << 16) | (edid[15] << 24);
    printf("Serial Number: %u\n", serial);
    
    // Week and year
    printf("Manufacture Week: %d\n", edid[16]);
    printf("Manufacture Year: %d\n", 1990 + edid[17]);
    
    // EDID version
    printf("EDID Version: %d.%d\n", edid[18], edid[19]);
}

void parse_edid_basic_display(uint8_t* edid) {
    printf("\n=== Basic Display Parameters ===\n");
    
    uint8_t video_input = edid[20];
    if (video_input & 0x80) {
        printf("Digital Display\n");
        printf("  Color Bit Depth: ");
        switch ((video_input >> 4) & 0x07) {
            case 0: printf("Undefined\n"); break;
            case 1: printf("6 bits per color\n"); break;
            case 2: printf("8 bits per color\n"); break;
            case 3: printf("10 bits per color\n"); break;
            case 4: printf("12 bits per color\n"); break;
            case 5: printf("14 bits per color\n"); break;
            case 6: printf("16 bits per color\n"); break;
            default: printf("Reserved\n");
        }
    }
    
    // Screen size
    uint8_t h_size = edid[21];
    uint8_t v_size = edid[22];
    if (h_size && v_size) {
        printf("Screen Size: %d x %d cm\n", h_size, v_size);
    }
    
    // Gamma
    if (edid[23] != 0xFF) {
        printf("Gamma: %.2f\n", (edid[23] + 100) / 100.0);
    }
}

void parse_detailed_timing(uint8_t* timing, int index) {
    // Check if this is a timing descriptor
    if (timing[0] == 0 && timing[1] == 0) {
        return;
    }
    
    printf("\n=== Detailed Timing #%d ===\n", index);
    
    uint32_t pixel_clock = timing[0] | (timing[1] << 8);
    printf("Pixel Clock: %.2f MHz\n", pixel_clock / 100.0);
    
    uint16_t h_active = timing[2] | ((timing[4] & 0xF0) << 4);
    uint16_t h_blank = timing[3] | ((timing[4] & 0x0F) << 8);
    uint16_t v_active = timing[5] | ((timing[7] & 0xF0) << 4);
    uint16_t v_blank = timing[6] | ((timing[7] & 0x0F) << 8);
    
    printf("Resolution: %d x %d\n", h_active, v_active);
    printf("Total: %d x %d\n", h_active + h_blank, v_active + v_blank);
    
    // Calculate refresh rate
    if (pixel_clock > 0) {
        float refresh = (pixel_clock * 10000.0) / 
                       ((h_active + h_blank) * (v_active + v_blank));
        printf("Refresh Rate: %.2f Hz\n", refresh);
    }
    
    // Physical size
    uint16_t h_size = timing[12] | ((timing[14] & 0xF0) << 4);
    uint16_t v_size = timing[13] | ((timing[14] & 0x0F) << 8);
    if (h_size && v_size) {
        printf("Physical Size: %d x %d mm\n", h_size, v_size);
    }
}

void extract_edid_from_sysfs() {
    printf("\n=== Attempting EDID Extraction from Sysfs ===\n");
    
    // Common sysfs paths for EDID
    const char* edid_paths[] = {
        "/sys/class/drm/card0-DP-1/edid",
        "/sys/class/drm/card0-DP-2/edid",
        "/sys/class/drm/card1-DP-1/edid",
        "/sys/class/drm/card1-DP-2/edid",
        "/sys/devices/platform/soc/ae90000.qcom,dp_display/drm/card*/edid",
        NULL
    };
    
    for (int i = 0; edid_paths[i]; i++) {
        FILE* f = fopen(edid_paths[i], "rb");
        if (f) {
            printf("Found EDID at: %s\n", edid_paths[i]);
            
            uint8_t edid[EDID_LENGTH];
            if (fread(edid, 1, EDID_LENGTH, f) == EDID_LENGTH) {
                print_edid_hex(edid);
                parse_edid_header(edid);
                parse_edid_basic_display(edid);
                
                // Parse detailed timings
                for (int j = 0; j < 4; j++) {
                    parse_detailed_timing(&edid[54 + j * 18], j + 1);
                }
            }
            fclose(f);
            return;
        }
    }
    
    printf("No EDID found in sysfs\n");
}

void check_displayport_status() {
    printf("\n=== DisplayPort Status ===\n");
    
    // Check DP link status
    FILE* f = popen("find /sys -name '*dp*' -o -name '*displayport*' 2>/dev/null | grep -E 'status|enabled|connected' | head -20", "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\n")] = 0;
            
            FILE* status = fopen(line, "r");
            if (status) {
                char value[64];
                if (fgets(value, sizeof(value), status)) {
                    printf("%s: %s", line, value);
                }
                fclose(status);
            }
        }
        pclose(f);
    }
}

int main() {
    printf("=== Rokid Max2 EDID Extractor ===\n");
    printf("Extracting display identification data\n");
    
    // Try sysfs extraction
    extract_edid_from_sysfs();
    
    // Check DisplayPort status
    check_displayport_status();
    
    // Try to get EDID via DDC/I2C (if available)
    printf("\n=== Checking for DDC/I2C Access ===\n");
    system("ls /dev/i2c-* 2>/dev/null | head -10");
    
    // Display current resolution
    printf("\n=== Current Display Configuration ===\n");
    system("wm size 2>/dev/null");
    system("wm density 2>/dev/null");
    
    // Check for Rokid-specific display properties
    printf("\n=== Rokid Display Properties ===\n");
    system("getprop | grep -E 'display.*rokid|rokid.*display' | head -20");
    
    return 0;
}