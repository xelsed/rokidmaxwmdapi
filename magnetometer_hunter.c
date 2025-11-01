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

void compare_telemetry_commands(int fd) {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║   COMPARING ALL TELEMETRY COMMANDS (0x01-0x05)       ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    unsigned char cmd01[512], cmd02[512], cmd04[512], cmd05[512];
    struct usbdevfs_ctrltransfer ctrl = {0};

    // Capture all 4 telemetry commands
    unsigned char commands[] = {0x01, 0x02, 0x04, 0x05};
    unsigned char *buffers[] = {cmd01, cmd02, cmd04, cmd05};
    const char *names[] = {"0x01", "0x02", "0x04", "0x05"};

    printf("Capturing telemetry from all 4 commands...\n");

    for (int i = 0; i < 4; i++) {
        memset(buffers[i], 0, 512);
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = commands[i];
        ctrl.wValue = 0;
        ctrl.wIndex = 0;
        ctrl.wLength = 512;
        ctrl.data = buffers[i];
        ctrl.timeout = 1000;

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        printf("  Command %s: %d bytes\n", names[i], ret);
        usleep(20000);
    }

    // Compare IMU sections (known location: 456-479)
    printf("\n=== IMU DATA (bytes 456-479) ===\n");
    for (int i = 0; i < 4; i++) {
        float *imu = (float*)&buffers[i][456];
        printf("%s: Accel(%.3f, %.3f, %.3f) Gyro(%.1f, %.1f, %.1f)\n",
               names[i], imu[0], imu[1], imu[2], imu[3], imu[4], imu[5]);
    }

    // Look for sections that differ between commands
    printf("\n=== SEARCHING FOR UNIQUE DATA IN EACH COMMAND ===\n");

    for (int offset = 0; offset < 512; offset += 4) {
        if (offset >= 456 && offset < 480) continue;  // Skip known IMU

        // Check if this offset has different data across commands
        int all_same = 1;
        for (int i = 1; i < 4; i++) {
            if (memcmp(&buffers[0][offset], &buffers[i][offset], 4) != 0) {
                all_same = 0;
                break;
            }
        }

        if (!all_same) {
            printf("\nOffset %3d - DIFFERS between commands:\n", offset);
            for (int i = 0; i < 4; i++) {
                printf("  %s: %02X %02X %02X %02X (float: %.6f)\n",
                       names[i],
                       buffers[i][offset], buffers[i][offset+1],
                       buffers[i][offset+2], buffers[i][offset+3],
                       *(float*)&buffers[i][offset]);
            }
        }
    }

    // Specifically look for magnetometer patterns
    // Magnetometer typically: -100 to +100 μT (Earth's field ~25-65 μT)
    printf("\n=== SEARCHING FOR MAGNETOMETER PATTERNS ===\n");
    printf("Looking for 3-axis magnetic field data (±100 μT range)...\n\n");

    for (int i = 0; i < 4; i++) {
        printf("Command %s:\n", names[i]);
        int found_mag = 0;

        for (int offset = 0; offset < 512 - 12; offset += 4) {
            float *vec = (float*)&buffers[i][offset];

            // Check if 3 consecutive floats look like magnetometer
            if (fabs(vec[0]) < 150.0f && fabs(vec[1]) < 150.0f && fabs(vec[2]) < 150.0f &&
                (fabs(vec[0]) > 1.0f || fabs(vec[1]) > 1.0f || fabs(vec[2]) > 1.0f)) {

                // Calculate magnitude (Earth's field should be 25-65 μT)
                float mag = sqrtf(vec[0]*vec[0] + vec[1]*vec[1] + vec[2]*vec[2]);

                if (mag > 10.0f && mag < 150.0f) {
                    printf("  Offset %3d: (%.2f, %.2f, %.2f) μT? |mag|=%.2f\n",
                           offset, vec[0], vec[1], vec[2], mag);
                    found_mag = 1;
                }
            }
        }

        if (!found_mag) {
            printf("  No magnetometer pattern found\n");
        }
        printf("\n");
    }

    // Check the unknown floats at 480-491
    printf("=== ANALYZING OFFSETS 480-491 (UNKNOWN FLOATS) ===\n");
    for (int i = 0; i < 4; i++) {
        float *vals = (float*)&buffers[i][480];
        printf("%s: %.2f, %.2f, %.2f\n", names[i], vals[0], vals[1], vals[2]);
    }
}

void analyze_hid_padding(int fd) {
    printf("\n\n╔════════════════════════════════════════════════════════╗\n");
    printf("║   ANALYZING HID STREAM PADDING (28 BYTES)            ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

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
        int num_samples = ret / 64;
        printf("Captured %d samples\n\n", num_samples);

        // Analyze padding across multiple samples
        printf("Sample | Bytes 36-39 | Bytes 40-43 | Bytes 44-47 | Bytes 48-63\n");
        printf("-------|-------------|-------------|-------------|------------------\n");

        for (int i = 0; i < num_samples && i < 10; i++) {
            unsigned char *sample = &buffer[i * 64];

            printf("  %2d   | ", i + 1);

            // Bytes 36-39
            printf("%02X %02X %02X %02X | ",
                   sample[36], sample[37], sample[38], sample[39]);

            // Bytes 40-43
            printf("%02X %02X %02X %02X | ",
                   sample[40], sample[41], sample[42], sample[43]);

            // Bytes 44-47
            printf("%02X %02X %02X %02X | ",
                   sample[44], sample[45], sample[46], sample[47]);

            // Check bytes 8-11 (unknown field before IMU)
            printf("Unk: %02X %02X %02X %02X\n",
                   sample[8], sample[9], sample[10], sample[11]);
        }

        // Look for patterns in padding
        printf("\n=== PADDING ANALYSIS ===\n");

        // Check if padding contains magnetometer
        printf("\nChecking for 3-axis magnetometer in padding:\n");
        for (int i = 0; i < num_samples && i < 5; i++) {
            float *padding = (float*)&buffer[i * 64 + 36];

            printf("Sample %d padding floats:\n", i + 1);
            for (int j = 0; j < 7; j++) {  // 28 bytes / 4 = 7 floats
                if (!isnan(padding[j]) && !isinf(padding[j])) {
                    printf("  Offset +%d: %.6f\n", 36 + j*4, padding[j]);
                }
            }
        }

        // Check bytes 8-11 across samples
        printf("\n=== BYTES 8-11 ANALYSIS (Unknown field) ===\n");
        printf("This field appears before IMU data in each sample\n\n");

        for (int i = 0; i < num_samples && i < 10; i++) {
            unsigned char *sample = &buffer[i * 64];
            unsigned int val = *(unsigned int*)&sample[8];

            printf("Sample %2d: %02X %02X %02X %02X (uint32: %u, float: %.6f)\n",
                   i + 1,
                   sample[8], sample[9], sample[10], sample[11],
                   val, *(float*)&sample[8]);
        }
    }

    ioctl(fd, USBDEVFS_RELEASEINTERFACE, &iface);
}

void test_wvalue_sensor_selection(int fd) {
    printf("\n\n╔════════════════════════════════════════════════════════╗\n");
    printf("║   TESTING WVALUE FOR SENSOR MODE SELECTION           ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    printf("Testing if wValue parameter selects different sensors...\n\n");

    struct usbdevfs_ctrltransfer ctrl = {0};
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wIndex = 0;
    ctrl.wLength = 512;
    ctrl.timeout = 1000;

    unsigned char baseline[512], test[512];

    // Get baseline (wValue=0)
    memset(baseline, 0, 512);
    ctrl.wValue = 0;
    ctrl.data = baseline;
    ioctl(fd, USBDEVFS_CONTROL, &ctrl);

    printf("wValue | IMU Offset 456 | Offset 480 | Offset 100 | Offset 200\n");
    printf("-------|----------------|------------|------------|------------\n");

    // Test different wValue
    for (int val = 0; val < 16; val++) {
        memset(test, 0, 512);
        ctrl.wValue = val;
        ctrl.data = test;

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("  %2d   | ", val);

            // Check if IMU data changed
            int imu_same = (memcmp(&baseline[456], &test[456], 24) == 0);
            printf("%s | ", imu_same ? "SAME" : "DIFF");

            // Check offset 480
            int o480_same = (memcmp(&baseline[480], &test[480], 4) == 0);
            printf("%s | ", o480_same ? "SAME" : "DIFF");

            // Check offset 100
            int o100_same = (memcmp(&baseline[100], &test[100], 4) == 0);
            printf("%s | ", o100_same ? "SAME" : "DIFF");

            // Check offset 200
            int o200_same = (memcmp(&baseline[200], &test[200], 4) == 0);
            printf("%s\n", o200_same ? "SAME" : "DIFF");

            // If something differs, show the values
            if (!imu_same || !o480_same || !o100_same || !o200_same) {
                if (!o480_same) {
                    printf("        Offset 480: %.6f vs %.6f\n",
                           *(float*)&baseline[480], *(float*)&test[480]);
                }
            }
        }

        usleep(20000);
    }
}

void deep_scan_all_offsets(int fd) {
    printf("\n\n╔════════════════════════════════════════════════════════╗\n");
    printf("║   DEEP SCAN: ALL 512 BYTES FOR SENSOR PATTERNS       ║\n");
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

    // Capture 10 samples over time
    printf("Capturing 10 samples over 200ms to see what changes...\n\n");

    unsigned char samples[10][512];
    for (int i = 0; i < 10; i++) {
        ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        memcpy(samples[i], buffer, 512);
        usleep(20000);
    }

    // Find offsets that change (active sensors)
    printf("Offsets that CHANGE (active sensor data):\n\n");

    for (int offset = 0; offset < 512; offset += 4) {
        int changes = 0;
        for (int i = 1; i < 10; i++) {
            if (memcmp(&samples[0][offset], &samples[i][offset], 4) != 0) {
                changes++;
            }
        }

        if (changes > 5) {  // Changes in majority of samples
            float min_val = *(float*)&samples[0][offset];
            float max_val = min_val;

            printf("Offset %3d: ACTIVE - ", offset);

            // Get range
            for (int i = 0; i < 10; i++) {
                float val = *(float*)&samples[i][offset];
                if (!isnan(val) && !isinf(val)) {
                    if (val < min_val) min_val = val;
                    if (val > max_val) max_val = val;
                }
            }

            printf("Range: %.6f to %.6f", min_val, max_val);

            // Classify sensor type by range
            float range = max_val - min_val;
            if (range < 0.1f && fabs(min_val) < 20.0f) {
                printf(" [ACCEL/GYRO?]");
            } else if (fabs(min_val) < 100.0f && fabs(max_val) < 100.0f) {
                printf(" [MAG?]");
            } else if (range > 10.0f) {
                printf(" [OTHER SENSOR]");
            }

            printf("\n");
        }
    }
}

int main(int argc, char *argv[]) {
    printf("\n");
    printf("████████████████████████████████████████████████████████\n");
    printf("█  MAGNETOMETER & HIDDEN SENSOR HUNTER                █\n");
    printf("█  Reverse Engineering Piggybacked Data Streams       █\n");
    printf("████████████████████████████████████████████████████████\n");

    if (argc < 2) {
        printf("\nUsage: %s <fd>\n", argv[0]);
        return 1;
    }

    int fd = atoi(argv[1]);
    printf("\nFile descriptor: %d\n", fd);

    // Run all analysis
    compare_telemetry_commands(fd);
    usleep(200000);

    analyze_hid_padding(fd);
    usleep(200000);

    test_wvalue_sensor_selection(fd);
    usleep(200000);

    deep_scan_all_offsets(fd);

    printf("\n\n████████████████████████████████████████████████████████\n");
    printf("█              SENSOR HUNT COMPLETE                   █\n");
    printf("████████████████████████████████████████████████████████\n\n");

    return 0;
}
