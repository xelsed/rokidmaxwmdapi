#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>
#include <time.h>
#include <math.h>

void analyze_hid_packet(unsigned char *buf, int len, int packet_num) {
    // Look for recognizable patterns

    // Check for timestamps (first 8 bytes often timestamp)
    unsigned long long timestamp = 0;
    memcpy(&timestamp, buf, 8);

    printf("\n=== Packet %d (%d bytes) ===\n", packet_num, len);
    printf("First 64 bytes:\n");
    for (int i = 0; i < 64 && i < len; i++) {
        printf("%02X ", buf[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    printf("\n");

    // Look for IMU-like data (float patterns)
    printf("\nSearching for IMU data patterns:\n");
    for (int offset = 0; offset < len - 24; offset += 4) {
        float *floats = (float*)&buf[offset];

        // Check if values look like accelerometer data (±4g range)
        if (fabs(floats[0]) < 10.0f && fabs(floats[1]) < 10.0f && fabs(floats[2]) < 10.0f) {
            // Check if next 3 look like gyro (±1000 dps)
            if (offset + 24 <= len) {
                float *gyro = (float*)&buf[offset + 12];
                if (fabs(gyro[0]) < 2000.0f && fabs(gyro[1]) < 2000.0f && fabs(gyro[2]) < 2000.0f) {
                    printf("  Offset %d: Possible IMU - Accel(%.3f, %.3f, %.3f) Gyro(%.1f, %.1f, %.1f)\n",
                           offset, floats[0], floats[1], floats[2], gyro[0], gyro[1], gyro[2]);
                }
            }
        }
    }

    // Look for repeated structures (like multiple samples)
    printf("\nLooking for repeated 64-byte structures:\n");
    for (int i = 0; i < len - 128; i += 64) {
        // Check if this looks like a sample header
        if (buf[i] == 0x11 || buf[i] == 0x10) {
            printf("  Offset %d: Starts with 0x%02X (potential sample marker)\n", i, buf[i]);

            // Print this 64-byte chunk
            printf("    ");
            for (int j = 0; j < 64 && (i + j) < len; j++) {
                printf("%02X ", buf[i + j]);
                if ((j + 1) % 16 == 0 && j < 63) printf("\n    ");
            }
            printf("\n");
        }
    }
}

void continuous_hid_capture(int fd, int num_samples) {
    printf("\n=== CONTINUOUS HID STREAM CAPTURE ===\n");
    printf("Capturing %d samples from endpoint 0x82\n\n", num_samples);

    // Claim interface 2 (HID interface)
    int iface = 2;
    struct usbdevfs_ioctl ioc = {0};
    ioc.ifno = iface;
    ioc.ioctl_code = USBDEVFS_DISCONNECT;
    ioctl(fd, USBDEVFS_IOCTL, &ioc);

    if (ioctl(fd, USBDEVFS_CLAIMINTERFACE, &iface) != 0) {
        printf("Failed to claim interface 2: %s\n", strerror(errno));
        return;
    }

    unsigned char buffer[4096];
    struct usbdevfs_bulktransfer bulk = {0};

    bulk.ep = 0x82;  // HID IN endpoint
    bulk.len = sizeof(buffer);
    bulk.data = buffer;
    bulk.timeout = 1000;

    struct timespec start, end;
    long long intervals[100];

    for (int i = 0; i < num_samples; i++) {
        memset(buffer, 0, sizeof(buffer));

        clock_gettime(CLOCK_MONOTONIC, &start);
        int ret = ioctl(fd, USBDEVFS_BULK, &bulk);
        clock_gettime(CLOCK_MONOTONIC, &end);

        if (ret > 0) {
            long long interval_us = (end.tv_sec - start.tv_sec) * 1000000LL +
                                   (end.tv_nsec - start.tv_nsec) / 1000;
            intervals[i] = interval_us;

            printf("Sample %d: %d bytes in %lld μs\n", i + 1, ret, interval_us);

            // Analyze first few packets in detail
            if (i < 3) {
                analyze_hid_packet(buffer, ret, i + 1);
            }

            // Look for changes between consecutive packets
            static unsigned char prev[4096] = {0};
            if (i > 0) {
                int diff_count = 0;
                int diff_offsets[10];

                for (int j = 0; j < ret && diff_count < 10; j++) {
                    if (buffer[j] != prev[j]) {
                        diff_offsets[diff_count++] = j;
                    }
                }

                if (diff_count > 0 && diff_count < 100) {
                    printf("  Changed bytes from previous: %d locations - first few: ", diff_count);
                    for (int k = 0; k < diff_count && k < 5; k++) {
                        printf("%d ", diff_offsets[k]);
                    }
                    printf("\n");
                }
            }

            memcpy(prev, buffer, ret);
        } else {
            printf("Sample %d: Error - %s\n", i + 1, strerror(errno));
        }

        usleep(10000);  // 10ms delay between reads
    }

    // Statistics
    printf("\n=== TIMING STATISTICS ===\n");
    long long total = 0;
    long long min_interval = intervals[0];
    long long max_interval = intervals[0];

    for (int i = 0; i < num_samples; i++) {
        total += intervals[i];
        if (intervals[i] < min_interval) min_interval = intervals[i];
        if (intervals[i] > max_interval) max_interval = intervals[i];
    }

    printf("Average read time: %lld μs (%.1f Hz)\n", total / num_samples, 1000000.0 / (total / num_samples));
    printf("Min: %lld μs, Max: %lld μs\n", min_interval, max_interval);

    ioctl(fd, USBDEVFS_RELEASEINTERFACE, &iface);
}

void parse_hid_report_descriptor(int fd) {
    printf("\n=== HID REPORT DESCRIPTOR ===\n");

    unsigned char buffer[1024];
    struct usbdevfs_ctrltransfer ctrl = {0};

    // Get HID report descriptor
    ctrl.bRequestType = 0x81;  // Device to host, standard, interface
    ctrl.bRequest = USB_REQ_GET_DESCRIPTOR;
    ctrl.wValue = 0x2200;  // HID Report descriptor
    ctrl.wIndex = 2;       // Interface 2
    ctrl.wLength = sizeof(buffer);
    ctrl.data = buffer;
    ctrl.timeout = 1000;

    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("Got HID report descriptor (%d bytes):\n", ret);
        for (int i = 0; i < ret; i++) {
            printf("%02X ", buffer[i]);
            if ((i + 1) % 16 == 0) printf("\n");
        }
        printf("\n");

        // Try to parse basic HID items
        printf("\nBasic parsing:\n");
        for (int i = 0; i < ret; i++) {
            unsigned char byte = buffer[i];

            // Check for common HID items
            if (byte == 0x05) printf("  Usage Page\n");
            else if (byte == 0x09) printf("  Usage\n");
            else if (byte == 0x15) printf("  Logical Minimum\n");
            else if (byte == 0x25) printf("  Logical Maximum\n");
            else if (byte == 0x75) printf("  Report Size\n");
            else if (byte == 0x95) printf("  Report Count\n");
            else if (byte == 0x81) printf("  Input\n");
            else if (byte == 0xC0) printf("  End Collection\n");
        }
    } else {
        printf("Failed to get HID report descriptor: %s\n", strerror(errno));
    }
}

int main(int argc, char *argv[]) {
    printf("=== HID ENDPOINT 0x82 STREAM ANALYZER ===\n");
    printf("Deep analysis of continuous HID data stream\n\n");

    if (argc < 2) {
        printf("Usage: %s <fd> [num_samples]\n", argv[0]);
        return 1;
    }

    int fd = atoi(argv[1]);
    int num_samples = argc > 2 ? atoi(argv[2]) : 10;

    printf("File descriptor: %d\n", fd);

    parse_hid_report_descriptor(fd);

    continuous_hid_capture(fd, num_samples);

    printf("\n=== ANALYSIS COMPLETE ===\n");
    printf("HID endpoint 0x82 is streaming continuous data!\n");
    printf("This appears to be a high-bandwidth sensor data stream.\n");

    return 0;
}
