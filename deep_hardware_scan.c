#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>
#include <math.h>

void print_hex_ascii(unsigned char *buf, int len) {
    for (int i = 0; i < len; i++) {
        printf("%02X ", buf[i]);
        if ((i + 1) % 16 == 0) {
            printf(" | ");
            for (int j = i - 15; j <= i; j++) {
                printf("%c", (buf[j] >= 32 && buf[j] < 127) ? buf[j] : '.');
            }
            printf("\n");
        }
    }
    printf("\n");
}

void scan_entire_telemetry_packet(int fd) {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║   COMPLETE 512-BYTE TELEMETRY PACKET ANALYSIS        ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    unsigned char buffer[512];
    struct usbdevfs_ctrltransfer ctrl = {0};

    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    ctrl.timeout = 1000;

    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret <= 0) {
        printf("Failed to read telemetry\n");
        return;
    }

    printf("Got %d bytes\n\n", ret);

    // Section by section analysis
    printf("=== SECTION 1: HEADER (0-63) ===\n");
    printf("Looking for: Serial number, device ID, firmware version\n\n");
    print_hex_ascii(buffer, 64);

    printf("\n=== SECTION 2: UNKNOWN REGION (64-127) ===\n");
    printf("Looking for: Status flags, sensor enables\n\n");
    print_hex_ascii(buffer + 64, 64);

    printf("\n=== SECTION 3: UNKNOWN REGION (128-191) ===\n");
    printf("Looking for: Additional sensor data\n\n");
    print_hex_ascii(buffer + 128, 64);

    printf("\n=== SECTION 4: UNKNOWN REGION (192-255) ===\n");
    print_hex_ascii(buffer + 192, 64);

    printf("\n=== SECTION 5: UNKNOWN REGION (256-319) ===\n");
    print_hex_ascii(buffer + 256, 64);

    printf("\n=== SECTION 6: UNKNOWN REGION (320-383) ===\n");
    print_hex_ascii(buffer + 320, 64);

    printf("\n=== SECTION 7: PRE-IMU (384-455) ===\n");
    printf("Looking for: Counters, timestamps, sensor flags\n\n");
    print_hex_ascii(buffer + 384, 72);

    printf("\n=== SECTION 8: IMU DATA (456-491) ===\n");
    printf("KNOWN: Accel(456-467), Gyro(468-479), Mag(480-491)\n\n");

    float *imu = (float*)&buffer[456];
    printf("Accelerometer: X=%.4f, Y=%.4f, Z=%.4f g\n", imu[0], imu[1], imu[2]);
    printf("Gyroscope:     X=%.4f, Y=%.4f, Z=%.4f °/s\n", imu[3], imu[4], imu[5]);
    printf("Magnetometer:  X=%.4f, Y=%.4f, Z=%.4f μT\n\n", imu[6], imu[7], imu[8]);
    print_hex_ascii(buffer + 456, 36);

    printf("\n=== SECTION 9: POST-IMU (492-511) ===\n");
    printf("Looking for: Temperature, pressure, light, proximity\n\n");
    print_hex_ascii(buffer + 492, 20);

    // Look for specific patterns
    printf("\n=== PATTERN ANALYSIS ===\n\n");

    // Temperature sensor (typical range: 15-50°C as float)
    printf("Searching for TEMPERATURE sensor (15-50°C range):\n");
    for (int i = 0; i < 512 - 4; i += 4) {
        float val = *(float*)&buffer[i];
        if (val > 15.0f && val < 50.0f && !isnan(val) && !isinf(val)) {
            printf("  Offset %3d: %.2f °C (possible temperature)\n", i, val);
        }
    }

    // Proximity sensor (0-255 as uint8, or 0.0-1.0 as float)
    printf("\nSearching for PROXIMITY sensor:\n");
    for (int i = 0; i < 512; i++) {
        if (buffer[i] > 0 && buffer[i] < 10) {
            printf("  Offset %3d: %d (possible proximity distance)\n", i, buffer[i]);
        }
    }

    // Light sensor (lux values, typically 0-10000)
    printf("\nSearching for LIGHT sensor (lux values):\n");
    for (int i = 0; i < 512 - 4; i += 4) {
        float val = *(float*)&buffer[i];
        if (val > 0.1f && val < 10000.0f && !isnan(val) && !isinf(val)) {
            // Could be light sensor
            if (i < 456 || i >= 492) {  // Skip IMU region
                printf("  Offset %3d: %.2f lux? (possible light sensor)\n", i, val);
            }
        }
    }

    // Pressure sensor (typical: 900-1100 hPa)
    printf("\nSearching for PRESSURE sensor (barometer):\n");
    for (int i = 0; i < 512 - 4; i += 4) {
        float val = *(float*)&buffer[i];
        if (val > 900.0f && val < 1100.0f && !isnan(val) && !isinf(val)) {
            printf("  Offset %3d: %.2f hPa (possible pressure)\n", i, val);
        }
    }

    // Timestamps (large uint32 or uint64 values)
    printf("\nSearching for TIMESTAMPS:\n");
    for (int i = 0; i < 512 - 8; i += 4) {
        unsigned long long ts = *(unsigned long long*)&buffer[i];
        if (ts > 1000000000ULL && ts < 100000000000000ULL) {
            printf("  Offset %3d: %llu (possible timestamp μs)\n", i, ts);
        }
    }

    // Counters (incrementing values)
    printf("\nSearching for COUNTERS:\n");
    for (int i = 0; i < 512 - 4; i += 4) {
        unsigned int val = *(unsigned int*)&buffer[i];
        if (val > 0 && val < 100000) {
            printf("  Offset %3d: %u (possible counter)\n", i, val);
        }
    }
}

void scan_hid_stream_deep(int fd) {
    printf("\n\n╔════════════════════════════════════════════════════════╗\n");
    printf("║   DEEP HID STREAM ANALYSIS (All 64 bytes)            ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    int iface = 2;
    struct usbdevfs_ioctl ioc = {0};
    ioc.ifno = iface;
    ioc.ioctl_code = USBDEVFS_DISCONNECT;
    ioctl(fd, USBDEVFS_IOCTL, &ioc);

    if (ioctl(fd, USBDEVFS_CLAIMINTERFACE, &iface) != 0) {
        printf("Failed to claim interface 2\n");
        return;
    }

    unsigned char buffer[4096];
    struct usbdevfs_bulktransfer bulk = {0};

    bulk.ep = 0x82;
    bulk.len = sizeof(buffer);
    bulk.data = buffer;
    bulk.timeout = 500;

    int ret = ioctl(fd, USBDEVFS_BULK, &bulk);
    if (ret > 0) {
        printf("Captured %d bytes (%d samples)\n\n", ret, ret / 64);

        printf("=== FIRST SAMPLE COMPLETE BREAKDOWN ===\n\n");

        printf("Byte 0 (Header): 0x%02X\n", buffer[0]);

        printf("Bytes 1-7 (Timestamp): ");
        for (int i = 1; i < 8; i++) printf("%02X ", buffer[i]);
        unsigned long long ts = 0;
        memcpy(&ts, &buffer[1], 7);
        printf(" = %llu μs\n", ts);

        printf("Bytes 8-11 (Unknown): ");
        for (int i = 8; i < 12; i++) printf("%02X ", buffer[i]);
        printf("\n");

        printf("Bytes 12-35 (IMU floats):\n");
        float *imu = (float*)&buffer[12];
        printf("  12-15: %.6f (Accel X)\n", imu[0]);
        printf("  16-19: %.6f (Accel Y)\n", imu[1]);
        printf("  20-23: %.6f (Accel Z)\n", imu[2]);
        printf("  24-27: %.6f (Gyro X)\n", imu[3]);
        printf("  28-31: %.6f (Gyro Y)\n", imu[4]);
        printf("  32-35: %.6f (Gyro Z)\n", imu[5]);

        printf("\nBytes 36-63 (PADDING - 28 bytes):\n");
        printf("Looking for hidden sensors here...\n\n");

        for (int i = 36; i < 64; i += 4) {
            printf("  %2d-%2d: ", i, i+3);
            for (int j = i; j < i+4 && j < 64; j++) {
                printf("%02X ", buffer[j]);
            }

            // Try as float
            if (i + 4 <= 64) {
                float val = *(float*)&buffer[i];
                printf(" | Float: ");
                if (!isnan(val) && !isinf(val)) {
                    printf("%.6f", val);
                } else {
                    printf("(invalid)");
                }
            }

            // Try as uint32
            unsigned int ival = *(unsigned int*)&buffer[i];
            printf(" | Uint: %u", ival);

            printf("\n");
        }

        // Check consistency across samples
        printf("\n=== PADDING CONSISTENCY CHECK ===\n");
        printf("Checking if padding bytes change across samples...\n\n");

        int num_samples = ret / 64;
        for (int byte_offset = 36; byte_offset < 64; byte_offset++) {
            int changes = 0;
            unsigned char first_val = buffer[byte_offset];

            for (int sample = 1; sample < num_samples && sample < 64; sample++) {
                if (buffer[sample * 64 + byte_offset] != first_val) {
                    changes++;
                }
            }

            if (changes > num_samples / 2) {
                printf("  Byte %2d: ACTIVE (changes in %d/%d samples)\n",
                       byte_offset, changes, num_samples);
            }
        }
    }

    ioctl(fd, USBDEVFS_RELEASEINTERFACE, &iface);
}

void check_all_string_descriptors(int fd) {
    printf("\n\n╔════════════════════════════════════════════════════════╗\n");
    printf("║   ALL USB STRING DESCRIPTORS                         ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    unsigned char buffer[256];
    struct usbdevfs_ctrltransfer ctrl = {0};

    for (int idx = 0; idx < 32; idx++) {
        memset(buffer, 0, sizeof(buffer));

        ctrl.bRequestType = 0x80;
        ctrl.bRequest = USB_REQ_GET_DESCRIPTOR;
        ctrl.wValue = (USB_DT_STRING << 8) | idx;
        ctrl.wIndex = 0x0409;  // English
        ctrl.wLength = 256;
        ctrl.data = buffer;
        ctrl.timeout = 500;

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 2) {
            printf("String %2d: ", idx);
            for (int i = 2; i < ret; i += 2) {
                if (buffer[i] >= 32 && buffer[i] < 127) {
                    printf("%c", buffer[i]);
                }
            }
            printf("\n");
        }
    }
}

void test_all_hid_reports(int fd) {
    printf("\n\n╔════════════════════════════════════════════════════════╗\n");
    printf("║   HID REPORT DESCRIPTOR & REPORTS                    ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    unsigned char buffer[1024];
    struct usbdevfs_ctrltransfer ctrl = {0};

    // Get HID report descriptor
    printf("=== HID Report Descriptor ===\n");
    ctrl.bRequestType = 0x81;
    ctrl.bRequest = USB_REQ_GET_DESCRIPTOR;
    ctrl.wValue = 0x2200;
    ctrl.wIndex = 2;
    ctrl.wLength = 1024;
    ctrl.data = buffer;
    ctrl.timeout = 1000;

    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("Got %d bytes:\n", ret);
        print_hex_ascii(buffer, ret);
    }

    // Try to get different HID reports
    printf("\n=== HID Input Reports ===\n");
    for (int report_id = 0; report_id < 16; report_id++) {
        memset(buffer, 0, sizeof(buffer));

        ctrl.bRequestType = 0xA1;  // Class, interface to host
        ctrl.bRequest = 0x01;      // GET_REPORT
        ctrl.wValue = (1 << 8) | report_id;  // Input report
        ctrl.wIndex = 2;
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 200;

        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("Report ID %d (%d bytes): ", report_id, ret);
            for (int i = 0; i < ret && i < 16; i++) {
                printf("%02X ", buffer[i]);
            }
            printf("\n");
        }
    }
}

int main(int argc, char *argv[]) {
    printf("\n");
    printf("████████████████████████████████████████████████████████████\n");
    printf("█                                                          █\n");
    printf("█         DEEP HARDWARE SCAN - FIND ALL SENSORS           █\n");
    printf("█                                                          █\n");
    printf("█  Searching for: Temperature, Proximity, Light, IR,      █\n");
    printf("█                 Pressure, Cameras, and more!            █\n");
    printf("█                                                          █\n");
    printf("████████████████████████████████████████████████████████████\n");

    if (argc < 2) {
        printf("\nUsage: %s <fd>\n", argv[0]);
        return 1;
    }

    int fd = atoi(argv[1]);
    printf("\nFile descriptor: %d\n", fd);

    scan_entire_telemetry_packet(fd);
    scan_hid_stream_deep(fd);
    check_all_string_descriptors(fd);
    test_all_hid_reports(fd);

    printf("\n\n████████████████████████████████████████████████████████████\n");
    printf("█              DEEP HARDWARE SCAN COMPLETE                 █\n");
    printf("████████████████████████████████████████████████████████████\n\n");

    printf("ANALYSIS SUMMARY:\n");
    printf("- Scanned all 512 bytes of telemetry\n");
    printf("- Analyzed all 64 bytes of HID samples\n");
    printf("- Checked USB string descriptors\n");
    printf("- Tested HID report descriptors\n");
    printf("\nLook for patterns above that indicate hidden sensors!\n\n");

    return 0;
}
