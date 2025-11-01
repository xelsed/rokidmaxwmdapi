/*
 * Rokid Max2 Interrupt Endpoint Test
 *
 * Tests interrupt endpoint 0x82 for IMU data
 * According to ar-drivers-rs, this is the proper way to get 400Hz IMU data
 *
 * Usage: termux-usb -e ./test_interrupt_endpoint /dev/bus/usb/002/002
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>
#include <math.h>
#include <time.h>

#define COLOR_RESET   "\033[0m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_BOLD    "\033[1m"

// Test different packet sizes
#define PACKET_SIZE_64   64
#define PACKET_SIZE_128  128
#define PACKET_SIZE_512  512

void print_hex_data(uint8_t *data, int length) {
    for (int i = 0; i < length; i++) {
        printf("%02X ", data[i]);
        if ((i + 1) % 16 == 0) printf("\n            ");
    }
    printf("\n");
}

void analyze_packet_as_floats(uint8_t *buffer, int size, const char *label) {
    printf(COLOR_BOLD "\n%s - Float Analysis:\n" COLOR_RESET, label);

    int found = 0;
    for (int offset = 0; offset < size - 3; offset += 4) {
        float *fval = (float*)&buffer[offset];

        // Look for reasonable sensor values
        if (fabs(*fval) > 0.001 && fabs(*fval) < 1000.0 && !isnan(*fval) && !isinf(*fval)) {
            printf("  Offset %3d: %+10.6f", offset, *fval);

            if (fabs(*fval) > 0.8 && fabs(*fval) < 1.2) {
                printf(COLOR_GREEN " ← GRAVITY?" COLOR_RESET);
            } else if (fabs(*fval) > 10.0 && fabs(*fval) < 100.0) {
                printf(COLOR_YELLOW " ← MAG?" COLOR_RESET);
            }
            printf("\n");
            found = 1;
        }
    }

    if (!found) {
        printf("  No significant float values found\n");
    }
}

void analyze_packet_as_int16(uint8_t *buffer, int size, const char *label) {
    printf(COLOR_BOLD "\n%s - Int16 Analysis:\n" COLOR_RESET, label);

    int found = 0;
    for (int offset = 0; offset < size - 1; offset += 2) {
        int16_t *ival = (int16_t*)&buffer[offset];

        if (*ival == 0) continue;

        // Try different scaling factors
        float as_accel = (*ival) * 4.0f / 32768.0f;
        float as_gyro = (*ival) * 1000.0f / 32768.0f;

        if ((fabs(as_accel) > 0.1 && fabs(as_accel) < 2.0) ||
            (fabs(as_gyro) > 1.0 && fabs(as_gyro) < 500.0)) {

            printf("  Offset %3d: raw=%6d", offset, *ival);

            if (fabs(as_accel) > 0.8 && fabs(as_accel) < 1.2) {
                printf(" as_accel=%+7.3fg" COLOR_GREEN " ← GRAVITY!" COLOR_RESET, as_accel);
                found = 1;
            } else if (fabs(as_accel) < 2.0) {
                printf(" as_accel=%+7.3fg", as_accel);
            }

            if (fabs(as_gyro) > 5.0) {
                printf(" as_gyro=%+7.1f°/s", as_gyro);
            }
            printf("\n");
        }
    }

    if (!found) {
        printf("  No gravity values found\n");
    }
}

int test_interrupt_read(int fd, uint8_t endpoint, int packet_size) {
    printf(COLOR_CYAN COLOR_BOLD "\n╔══ Testing Interrupt Endpoint 0x%02X (Size: %d) ══╗\n" COLOR_RESET,
           endpoint, packet_size);

    uint8_t buffer[packet_size];
    memset(buffer, 0, packet_size);

    struct usbdevfs_bulktransfer bulk = {
        .ep = endpoint,
        .len = packet_size,
        .timeout = 1000,
        .data = buffer
    };

    printf("Attempting interrupt read...\n");
    int ret = ioctl(fd, USBDEVFS_BULK, &bulk);

    if (ret < 0) {
        printf(COLOR_YELLOW "Failed to read from endpoint 0x%02X: %d\n" COLOR_RESET, endpoint, ret);
        return -1;
    }

    printf(COLOR_GREEN "✓ Successfully read %d bytes!\n" COLOR_RESET, ret);

    printf("\nFirst 64 bytes:\n");
    printf("            ");
    print_hex_data(buffer, ret < 64 ? ret : 64);

    // Analyze the data
    analyze_packet_as_floats(buffer, ret, "Interrupt Data");
    analyze_packet_as_int16(buffer, ret, "Interrupt Data");

    return ret;
}

int test_bulk_read(int fd, uint8_t endpoint, int packet_size) {
    printf(COLOR_CYAN COLOR_BOLD "\n╔══ Testing Bulk Endpoint 0x%02X (Size: %d) ══╗\n" COLOR_RESET,
           endpoint, packet_size);

    uint8_t buffer[packet_size];
    memset(buffer, 0, packet_size);

    struct usbdevfs_bulktransfer bulk = {
        .ep = endpoint,
        .len = packet_size,
        .timeout = 1000,
        .data = buffer
    };

    printf("Attempting bulk read...\n");
    int ret = ioctl(fd, USBDEVFS_BULK, &bulk);

    if (ret < 0) {
        printf(COLOR_YELLOW "Failed to read from endpoint 0x%02X: %d\n" COLOR_RESET, endpoint, ret);
        return -1;
    }

    printf(COLOR_GREEN "✓ Successfully read %d bytes!\n" COLOR_RESET, ret);

    printf("\nFirst 64 bytes:\n");
    printf("            ");
    print_hex_data(buffer, ret < 64 ? ret : 64);

    analyze_packet_as_floats(buffer, ret, "Bulk Data");
    analyze_packet_as_int16(buffer, ret, "Bulk Data");

    return ret;
}

int test_control_with_different_commands(int fd) {
    printf(COLOR_CYAN COLOR_BOLD "\n╔══ Testing All Telemetry Commands ══╗\n" COLOR_RESET);

    uint8_t commands[] = {0x01, 0x02, 0x04, 0x05};
    const char *names[] = {"Cmd 0x01", "Cmd 0x02", "Cmd 0x04", "Cmd 0x05"};

    for (int i = 0; i < 4; i++) {
        uint8_t buffer[PACKET_SIZE_512];

        struct usbdevfs_ctrltransfer ctrl = {
            .bRequestType = 0xC1,
            .bRequest = commands[i],
            .wValue = 0,
            .wIndex = 0,
            .wLength = PACKET_SIZE_512,
            .timeout = 1000,
            .data = buffer
        };

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);

        if (ret < 0) {
            printf(COLOR_YELLOW "%s failed\n" COLOR_RESET, names[i]);
            continue;
        }

        printf(COLOR_GREEN "\n✓ %s returned %d bytes\n" COLOR_RESET, names[i], ret);

        // Quick scan for gravity in int16 format
        printf("Scanning for gravity (int16):\n");
        int found_gravity = 0;
        for (int offset = 0; offset < ret - 1; offset += 2) {
            int16_t *ival = (int16_t*)&buffer[offset];
            float as_accel = (*ival) * 4.0f / 32768.0f;

            if (fabs(as_accel) > 0.85 && fabs(as_accel) < 1.15) {
                printf("  Offset %3d: raw=%6d → %+7.3fg" COLOR_GREEN " ← GRAVITY!\n" COLOR_RESET,
                       offset, *ival, as_accel);
                found_gravity = 1;
            }
        }

        if (!found_gravity) {
            // Try float format
            printf("Scanning for gravity (float):\n");
            for (int offset = 0; offset < ret - 3; offset += 4) {
                float *fval = (float*)&buffer[offset];
                if (fabs(*fval) > 0.85 && fabs(*fval) < 1.15 && !isnan(*fval)) {
                    printf("  Offset %3d: %+7.3fg" COLOR_GREEN " ← GRAVITY!\n" COLOR_RESET,
                           offset, *fval);
                    found_gravity = 1;
                }
            }
        }

        if (!found_gravity) {
            printf(COLOR_YELLOW "  No gravity found in this command\n" COLOR_RESET);
        }
    }

    return 0;
}

int claim_interface(int fd, int interface) {
    struct usbdevfs_ioctl command = {
        .ifno = interface,
        .ioctl_code = USBDEVFS_DISCONNECT
    };

    // Try to disconnect kernel driver
    ioctl(fd, USBDEVFS_IOCTL, &command);

    // Claim interface
    int ret = ioctl(fd, USBDEVFS_CLAIMINTERFACE, &interface);
    return ret;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: termux-usb -e %s /dev/bus/usb/002/002\n", argv[0]);
        return 1;
    }

    int fd = atoi(argv[1]);

    printf(COLOR_CYAN COLOR_BOLD "\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║     ROKID MAX2 INTERRUPT ENDPOINT TEST                    ║\n");
    printf("║     Testing ar-drivers-rs method (400Hz interrupts)       ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf(COLOR_RESET "\n");

    printf(COLOR_GREEN "✓ USB file descriptor: %d\n" COLOR_RESET, fd);

    // Test control transfers first (baseline)
    test_control_with_different_commands(fd);

    // Try to claim interface 0
    printf("\nClaiming Interface 0...\n");
    if (claim_interface(fd, 0) == 0) {
        printf(COLOR_GREEN "✓ Interface 0 claimed\n" COLOR_RESET);
    } else {
        printf(COLOR_YELLOW "⚠ Could not claim interface 0\n" COLOR_RESET);
    }

    // Test interrupt endpoint 0x82 (common for HID devices)
    test_interrupt_read(fd, 0x82, PACKET_SIZE_64);
    test_interrupt_read(fd, 0x82, PACKET_SIZE_128);

    // Test other possible interrupt endpoints
    test_interrupt_read(fd, 0x81, PACKET_SIZE_64);
    test_interrupt_read(fd, 0x83, PACKET_SIZE_64);
    test_interrupt_read(fd, 0x84, PACKET_SIZE_64);

    // Test bulk endpoints
    test_bulk_read(fd, 0x02, PACKET_SIZE_64);
    test_bulk_read(fd, 0x03, PACKET_SIZE_64);

    printf(COLOR_CYAN COLOR_BOLD "\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║  TEST COMPLETE                                             ║\n");
    printf("║  Review results above for working endpoints               ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf(COLOR_RESET);

    return 0;
}
