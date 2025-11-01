/*
 * Rokid Max2 Sensor Initialization Test
 *
 * Tests if sensors need to be enabled/initialized before reading
 * Tries various SET commands to activate sensors
 *
 * Usage: termux-usb -e ./test_sensor_initialization /dev/bus/usb/002/002
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>
#include <math.h>

#define COLOR_RESET   "\033[0m"
#define COLOR_GREEN   "\033[32m"
#define COLOR_YELLOW  "\033[33m"
#define COLOR_CYAN    "\033[36m"
#define COLOR_BOLD    "\033[1m"

#define PACKET_SIZE 512

int send_set_command(int fd, uint8_t cmd, uint16_t value, uint16_t index) {
    uint8_t buffer[64] = {0};

    struct usbdevfs_ctrltransfer ctrl = {
        .bRequestType = 0x41,  // Host to device, vendor, interface
        .bRequest = cmd,
        .wValue = value,
        .wIndex = index,
        .wLength = sizeof(buffer),
        .timeout = 1000,
        .data = buffer
    };

    return ioctl(fd, USBDEVFS_CONTROL, &ctrl);
}

int read_telemetry(int fd, uint8_t *buffer) {
    struct usbdevfs_ctrltransfer ctrl = {
        .bRequestType = 0xC1,
        .bRequest = 0x01,
        .wValue = 0,
        .wIndex = 0,
        .wLength = PACKET_SIZE,
        .timeout = 1000,
        .data = buffer
    };

    return ioctl(fd, USBDEVFS_CONTROL, &ctrl);
}

int check_for_gravity(uint8_t *buffer, int size) {
    // Check int16 format
    for (int offset = 0; offset < size - 1; offset += 2) {
        int16_t *ival = (int16_t*)&buffer[offset];
        float as_accel = (*ival) * 4.0f / 32768.0f;

        if (fabs(as_accel) > 0.85 && fabs(as_accel) < 1.15) {
            printf("    Offset %3d: %+7.3fg" COLOR_GREEN " ← GRAVITY FOUND!\n" COLOR_RESET,
                   offset, as_accel);
            return 1;
        }
    }

    // Check float format
    for (int offset = 0; offset < size - 3; offset += 4) {
        float *fval = (float*)&buffer[offset];
        if (fabs(*fval) > 0.85 && fabs(*fval) < 1.15 && !isnan(*fval)) {
            printf("    Offset %3d: %+7.3fg" COLOR_GREEN " ← GRAVITY FOUND!\n" COLOR_RESET,
                   offset, *fval);
            return 1;
        }
    }

    return 0;
}

void test_initialization_sequence(int fd) {
    printf(COLOR_CYAN COLOR_BOLD "\n╔══ Testing Initialization Commands ══╗\n" COLOR_RESET);

    struct {
        uint8_t cmd;
        uint16_t value;
        uint16_t index;
        const char *description;
    } init_commands[] = {
        {0x10, 0x0001, 0x0000, "Enable sensors (0x10, value=1)"},
        {0x10, 0x0001, 0x0001, "Enable IMU (0x10, value=1, index=1)"},
        {0x20, 0x0001, 0x0000, "Activate device (0x20, value=1)"},
        {0x02, 0x0064, 0x0000, "Set sample rate to 100Hz"},
        {0x05, 0x0001, 0x0000, "Start streaming"},
        {0x01, 0x0001, 0x0000, "Power on sensors"},
    };

    for (int i = 0; i < sizeof(init_commands) / sizeof(init_commands[0]); i++) {
        printf("\n" COLOR_BOLD "Test %d: %s\n" COLOR_RESET, i + 1, init_commands[i].description);

        // Send initialization command
        printf("  Sending command...\n");
        int ret = send_set_command(fd, init_commands[i].cmd,
                                   init_commands[i].value,
                                   init_commands[i].index);

        if (ret < 0) {
            printf(COLOR_YELLOW "  Failed to send command\n" COLOR_RESET);
            continue;
        }

        printf(COLOR_GREEN "  ✓ Command sent successfully\n" COLOR_RESET);

        // Wait a bit for sensor to initialize
        usleep(100000);

        // Try to read telemetry
        uint8_t buffer[PACKET_SIZE];
        printf("  Reading telemetry...\n");

        if (read_telemetry(fd, buffer) > 0) {
            printf(COLOR_GREEN "  ✓ Telemetry received\n" COLOR_RESET);
            printf("  Checking for gravity:\n");

            if (check_for_gravity(buffer, PACKET_SIZE)) {
                printf(COLOR_GREEN COLOR_BOLD "\n  ★ SUCCESS! This initialization worked!\n" COLOR_RESET);

                // Show first 32 bytes of successful packet
                printf("\n  First 32 bytes of packet:\n  ");
                for (int j = 0; j < 32; j++) {
                    printf("%02X ", buffer[j]);
                    if ((j + 1) % 16 == 0) printf("\n  ");
                }
                printf("\n");

                return;  // Found working initialization!
            } else {
                printf(COLOR_YELLOW "  No gravity found after this init\n" COLOR_RESET);
            }
        } else {
            printf(COLOR_YELLOW "  Failed to read telemetry\n" COLOR_RESET);
        }
    }

    printf(COLOR_YELLOW "\n⚠ No initialization sequence found gravity data\n" COLOR_RESET);
}

void test_without_initialization(int fd) {
    printf(COLOR_CYAN COLOR_BOLD "\n╔══ Baseline: Reading Without Initialization ══╗\n" COLOR_RESET);

    uint8_t buffer[PACKET_SIZE];
    printf("Reading telemetry without any initialization...\n");

    if (read_telemetry(fd, buffer) > 0) {
        printf(COLOR_GREEN "✓ Telemetry received\n" COLOR_RESET);
        printf("Checking for gravity:\n");

        if (check_for_gravity(buffer, PACKET_SIZE)) {
            printf(COLOR_GREEN "\n✓ Gravity found WITHOUT initialization!\n" COLOR_RESET);
            printf("  This means sensors are already active\n");
        } else {
            printf(COLOR_YELLOW "No gravity found - sensors may need initialization\n" COLOR_RESET);
        }
    } else {
        printf(COLOR_YELLOW "Failed to read telemetry\n" COLOR_RESET);
    }
}

void test_continuous_reading(int fd) {
    printf(COLOR_CYAN COLOR_BOLD "\n╔══ Continuous Reading Test ══╗\n" COLOR_RESET);
    printf("Reading 10 consecutive packets to see if data changes...\n\n");

    int gravity_count = 0;

    for (int i = 0; i < 10; i++) {
        uint8_t buffer[PACKET_SIZE];

        if (read_telemetry(fd, buffer) > 0) {
            printf("Packet %2d: ", i + 1);

            if (check_for_gravity(buffer, PACKET_SIZE)) {
                gravity_count++;
            } else {
                printf("No gravity\n");
            }
        } else {
            printf("Packet %2d: Read failed\n", i + 1);
        }

        usleep(50000);  // 50ms between reads
    }

    printf("\nGravity found in %d/10 packets\n", gravity_count);

    if (gravity_count > 0) {
        printf(COLOR_GREEN "✓ Sensor data is available!\n" COLOR_RESET);
    } else {
        printf(COLOR_YELLOW "⚠ No sensor data in any packet\n" COLOR_RESET);
    }
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: termux-usb -e %s /dev/bus/usb/002/002\n", argv[0]);
        return 1;
    }

    int fd = atoi(argv[1]);

    printf(COLOR_CYAN COLOR_BOLD "\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║     ROKID MAX2 SENSOR INITIALIZATION TEST                 ║\n");
    printf("║     Testing if sensors need activation commands           ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf(COLOR_RESET "\n");

    printf(COLOR_GREEN "✓ USB file descriptor: %d\n" COLOR_RESET, fd);

    // Test 1: Baseline - no initialization
    test_without_initialization(fd);
    sleep(1);

    // Test 2: Try different initialization sequences
    test_initialization_sequence(fd);
    sleep(1);

    // Test 3: Continuous reading to verify data stream
    test_continuous_reading(fd);

    printf(COLOR_CYAN COLOR_BOLD "\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║  TEST COMPLETE                                             ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf(COLOR_RESET);

    return 0;
}
