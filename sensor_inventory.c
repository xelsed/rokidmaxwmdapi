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

void print_hex(unsigned char *buf, int len) {
    for (int i = 0; i < len; i++) {
        printf("%02X ", buf[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    printf("\n");
}

void get_full_descriptors(int fd) {
    printf("\n=== COMPLETE USB DEVICE DESCRIPTORS ===\n");

    unsigned char buffer[4096];
    struct usbdevfs_ctrltransfer ctrl = {0};

    // Get full configuration descriptor
    ctrl.bRequestType = 0x80;  // Device to host, standard
    ctrl.bRequest = USB_REQ_GET_DESCRIPTOR;
    ctrl.wValue = (USB_DT_CONFIG << 8) | 0;  // Config 0
    ctrl.wIndex = 0;
    ctrl.wLength = sizeof(buffer);
    ctrl.data = buffer;
    ctrl.timeout = 1000;

    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("\nConfiguration Descriptor (%d bytes):\n", ret);
        print_hex(buffer, ret);

        // Parse descriptor
        int offset = 0;
        while (offset < ret) {
            unsigned char len = buffer[offset];
            unsigned char type = buffer[offset + 1];

            if (len == 0) break;

            printf("\nDescriptor at offset %d:\n", offset);
            printf("  Length: %d, Type: 0x%02X ", len, type);

            switch (type) {
                case 0x02: printf("(Configuration)\n"); break;
                case 0x04: printf("(Interface)\n");
                    if (len >= 9) {
                        printf("    Interface Number: %d\n", buffer[offset + 2]);
                        printf("    Alternate Setting: %d\n", buffer[offset + 3]);
                        printf("    Num Endpoints: %d\n", buffer[offset + 4]);
                        printf("    Interface Class: 0x%02X ", buffer[offset + 5]);
                        switch (buffer[offset + 5]) {
                            case 0x03: printf("(HID)\n"); break;
                            case 0x01: printf("(Audio)\n"); break;
                            case 0x0E: printf("(Video)\n"); break;
                            case 0xFF: printf("(Vendor)\n"); break;
                            default: printf("(Other)\n");
                        }
                        printf("    Interface SubClass: 0x%02X\n", buffer[offset + 6]);
                        printf("    Interface Protocol: 0x%02X\n", buffer[offset + 7]);
                    }
                    break;
                case 0x05: printf("(Endpoint)\n");
                    if (len >= 7) {
                        unsigned char ep_addr = buffer[offset + 2];
                        unsigned char ep_attr = buffer[offset + 3];
                        unsigned short max_pkt = buffer[offset + 4] | (buffer[offset + 5] << 8);
                        printf("    Endpoint Address: 0x%02X (%s)\n",
                               ep_addr, (ep_addr & 0x80) ? "IN" : "OUT");
                        printf("    Attributes: 0x%02X ", ep_attr);
                        switch (ep_attr & 0x03) {
                            case 0: printf("(Control)\n"); break;
                            case 1: printf("(Isochronous)\n"); break;
                            case 2: printf("(Bulk)\n"); break;
                            case 3: printf("(Interrupt)\n"); break;
                        }
                        printf("    Max Packet Size: %d bytes\n", max_pkt);
                        printf("    Interval: %d\n", buffer[offset + 6]);
                    }
                    break;
                case 0x21: printf("(HID)\n");
                    if (len >= 9) {
                        unsigned short hid_ver = buffer[offset + 2] | (buffer[offset + 3] << 8);
                        printf("    HID Version: %d.%d\n", hid_ver >> 8, hid_ver & 0xFF);
                        printf("    Country Code: %d\n", buffer[offset + 4]);
                        printf("    Num Descriptors: %d\n", buffer[offset + 5]);
                        printf("    Report Descriptor Type: 0x%02X\n", buffer[offset + 6]);
                        unsigned short report_len = buffer[offset + 7] | (buffer[offset + 8] << 8);
                        printf("    Report Descriptor Length: %d bytes\n", report_len);
                    }
                    break;
                default: printf("(Unknown)\n");
            }

            offset += len;
        }
    } else {
        printf("Failed to get configuration descriptor: %s\n", strerror(errno));
    }
}

void analyze_telemetry_structure(int fd) {
    printf("\n\n=== ANALYZING TELEMETRY DATA STRUCTURE ===\n");
    printf("Searching for all sensor data in 512-byte packet...\n\n");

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
    if (ret > 0) {
        printf("Got %d bytes of telemetry data\n", ret);

        // Known IMU location: bytes 456-479
        printf("\n1. IMU DATA (bytes 456-479, 24 bytes = 6 floats):\n");
        printf("   Offset 456: ");
        print_hex(buffer + 456, 24);

        float *imu = (float*)&buffer[456];
        printf("   Accel X: %.4f g\n", imu[0]);
        printf("   Accel Y: %.4f g\n", imu[1]);
        printf("   Accel Z: %.4f g\n", imu[2]);
        printf("   Gyro X:  %.4f °/s\n", imu[3]);
        printf("   Gyro Y:  %.4f °/s\n", imu[4]);
        printf("   Gyro Z:  %.4f °/s\n", imu[5]);

        // Look for other float patterns (sensors)
        printf("\n2. SCANNING FOR OTHER FLOAT PATTERNS:\n");
        int found_count = 0;

        for (int i = 0; i < ret - 4; i += 4) {
            if (i >= 456 && i < 480) continue;  // Skip known IMU

            float val = *(float*)&buffer[i];

            // Look for realistic sensor values
            if (!isnan(val) && !isinf(val) && fabs(val) < 1000.0f && fabs(val) > 0.00001f) {
                printf("   Offset %3d: %.6f (possible sensor)\n", i, val);
                found_count++;
                if (found_count > 20) {
                    printf("   ... (more float values detected)\n");
                    break;
                }
            }
        }

        // Look for temperature sensors (typically 0-100°C range)
        printf("\n3. POSSIBLE TEMPERATURE DATA:\n");
        for (int i = 0; i < ret - 4; i += 4) {
            float val = *(float*)&buffer[i];
            if (val > 15.0f && val < 80.0f && !isnan(val)) {
                printf("   Offset %3d: %.2f °C (possible temp)\n", i, val);
            }
        }

        // Look for integers (counters, status)
        printf("\n4. POSSIBLE STATUS/COUNTER VALUES:\n");
        for (int i = 0; i < ret - 4; i += 4) {
            unsigned int val = *(unsigned int*)&buffer[i];
            if (val > 0 && val < 100000 && val != 0xFFFFFFFF) {
                printf("   Offset %3d: %u (0x%08X)\n", i, val, val);
                if (i > 200) break;  // Show first few only
            }
        }

        // Firmware version at start
        printf("\n5. FIRMWARE/VERSION INFO:\n");
        printf("   Bytes 0-16: ");
        for (int i = 0; i < 16; i++) {
            if (buffer[i] >= 32 && buffer[i] < 127) {
                printf("%c", buffer[i]);
            } else {
                printf(".");
            }
        }
        printf("\n");

        // Display full packet structure
        printf("\n6. FULL 512-BYTE PACKET STRUCTURE:\n");
        printf("   Header (0-63):\n   ");
        print_hex(buffer, 64);

        printf("   Mid section (128-191):\n   ");
        print_hex(buffer + 128, 64);

        printf("   Pre-IMU (392-455):\n   ");
        print_hex(buffer + 392, 64);

        printf("   IMU section (456-479):\n   ");
        print_hex(buffer + 456, 24);

        printf("   Post-IMU (480-511):\n   ");
        print_hex(buffer + 480, 32);
    }
}

void scan_for_sensors_in_hid_stream(int fd) {
    printf("\n\n=== SCANNING HID STREAM FOR ADDITIONAL SENSORS ===\n");
    printf("Analyzing 64-byte sample structure from endpoint 0x82...\n\n");

    // Claim interface 2
    int iface = 2;
    struct usbdevfs_ioctl ioc = {0};
    ioc.ifno = iface;
    ioc.ioctl_code = USBDEVFS_DISCONNECT;
    ioctl(fd, USBDEVFS_IOCTL, &ioc);

    if (ioctl(fd, USBDEVFS_CLAIMINTERFACE, &iface) != 0) {
        printf("Could not claim interface 2\n");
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
        printf("Got %d bytes (%d samples) from HID stream\n", ret, ret / 64);

        // Analyze first sample structure
        printf("\nFIRST SAMPLE STRUCTURE (64 bytes):\n");

        printf("Byte 0 (Header): 0x%02X\n", buffer[0]);

        printf("Bytes 1-7 (Timestamp): ");
        for (int i = 1; i < 8; i++) printf("%02X ", buffer[i]);
        unsigned long long ts = 0;
        memcpy(&ts, &buffer[1], 7);
        printf("(decimal: %llu μs)\n", ts);

        printf("Bytes 8-11 (Unknown): ");
        for (int i = 8; i < 12; i++) printf("%02X ", buffer[i]);
        printf("\n");

        float *floats = (float*)&buffer[12];
        printf("\nBytes 12-15 (Float 1): %.6f - ACCEL X\n", floats[0]);
        printf("Bytes 16-19 (Float 2): %.6f - ACCEL Y\n", floats[1]);
        printf("Bytes 20-23 (Float 3): %.6f - ACCEL Z\n", floats[2]);
        printf("Bytes 24-27 (Float 4): %.6f - GYRO X\n", floats[3]);
        printf("Bytes 28-31 (Float 5): %.6f - GYRO Y\n", floats[4]);
        printf("Bytes 32-35 (Float 6): %.6f - GYRO Z\n", floats[5]);

        printf("\nBytes 36-63 (28 bytes padding/unknown):\n");
        for (int i = 36; i < 64; i++) {
            printf("%02X ", buffer[i]);
            if ((i - 35) % 16 == 0) printf("\n");
        }

        // Check if padding contains more sensor data
        printf("\nANALYZING PADDING SECTION:\n");
        float *padding_floats = (float*)&buffer[36];
        for (int i = 0; i < 7; i++) {  // 28 bytes / 4 = 7 floats
            if (!isnan(padding_floats[i]) && !isinf(padding_floats[i])) {
                printf("  Float at offset %d: %.6f\n", 36 + i*4, padding_floats[i]);
            }
        }

        // Check last bytes
        printf("\nLAST 4 BYTES: ");
        for (int i = 60; i < 64; i++) printf("%02X ", buffer[i]);
        printf("\n");
    }

    ioctl(fd, USBDEVFS_RELEASEINTERFACE, &iface);
}

void check_android_sensors(int fd) {
    printf("\n\n=== CHECKING ANDROID SENSOR SERVICE ===\n");
    printf("Note: This requires Android sensor API, checking USB data instead\n\n");

    // The glasses may expose additional sensors via Android APIs
    // We can only see USB-level sensor data here
}

int main(int argc, char *argv[]) {
    printf("╔════════════════════════════════════════════════════════╗\n");
    printf("║     ROKID MAX2 COMPLETE SENSOR INVENTORY TOOL        ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n");

    if (argc < 2) {
        printf("\nUsage: %s <fd>\n", argv[0]);
        return 1;
    }

    int fd = atoi(argv[1]);
    printf("\nFile descriptor: %d\n", fd);

    // Run all sensor detection tests
    get_full_descriptors(fd);
    usleep(200000);

    analyze_telemetry_structure(fd);
    usleep(200000);

    scan_for_sensors_in_hid_stream(fd);
    usleep(200000);

    check_android_sensors(fd);

    printf("\n\n╔════════════════════════════════════════════════════════╗\n");
    printf("║              SENSOR INVENTORY COMPLETE                ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n");

    return 0;
}
