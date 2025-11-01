#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>

void print_hex_detailed(unsigned char *buf, int len, const char *label) {
    printf("%s (%d bytes):\n", label, len);
    for (int i = 0; i < len; i++) {
        printf("%02X ", buf[i]);
        if ((i + 1) % 32 == 0) printf("\n");
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    printf("=== Rokid Max2 Detailed Finding Analysis ===\n\n");

    if (argc < 2) {
        printf("Usage: %s <fd>\n", argv[0]);
        return 1;
    }

    int fd = atoi(argv[1]);

    unsigned char buffer[512] = {0};
    struct usbdevfs_ctrltransfer ctrl = {0};
    int ret;

    // Finding 1: Command 0x86 returns only 1 byte
    printf("=== Finding 1: Command 0x86 (1 byte response) ===\n");
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x86;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    ctrl.timeout = 1000;

    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    printf("Response: %d bytes\n", ret);
    if (ret > 0) {
        printf("Value: 0x%02X (decimal: %d)\n", buffer[0], buffer[0]);
        printf("This could be a status flag or boolean\n");
    }

    // Try with different wValue
    printf("\nTesting 0x86 with wValue variations:\n");
    for (int val = 0; val <= 5; val++) {
        ctrl.wValue = val;
        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("  wValue=%d: 0x%02X\n", val, buffer[0]);
        }
    }

    // Finding 2: Command 0x80 has different first byte
    printf("\n=== Finding 2: Command 0x80 (different first byte) ===\n");
    memset(buffer, 0, sizeof(buffer));
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x80;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    ctrl.timeout = 1000;

    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    printf("Response: %d bytes\n", ret);
    if (ret > 0) {
        printf("First 16 bytes: ");
        for (int i = 0; i < 16; i++) printf("%02X ", buffer[i]);
        printf("\n");
        printf("Note: First byte is 0x00 instead of 0x30\n");
        printf("Could be: null-terminated vs non-terminated, or different data type\n");
    }

    // Finding 3: Interface-specific firmware queries
    printf("\n=== Finding 3: Interface-Specific Firmware Strings ===\n");
    for (int iface = 0; iface <= 3; iface++) {
        memset(buffer, 0, sizeof(buffer));
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x81;
        ctrl.wValue = 0;
        ctrl.wIndex = iface;
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 1000;

        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("Interface %d: ", iface);

            // Print as string
            int has_text = 0;
            for (int i = 0; i < ret; i++) {
                if (buffer[i] >= 32 && buffer[i] < 127) {
                    printf("%c", buffer[i]);
                    has_text = 1;
                } else if (buffer[i] == 0 && has_text) {
                    break;
                }
            }

            if (!has_text) {
                printf("(no text)");
            }

            printf(" | Hex: ");
            for (int i = 0; i < 16 && i < ret; i++) {
                printf("%02X ", buffer[i]);
            }
            printf("\n");
        }
    }

    // Finding 4: Check if command 0x03 is still dangerous
    printf("\n=== Finding 4: Testing Command 0x03 (Previously Dangerous) ===\n");
    printf("WARNING: This command previously caused device disconnection\n");
    printf("Skipping to avoid disconnection. To test, modify this program.\n");

    // Finding 5: Look for differences in telemetry commands
    printf("\n=== Finding 5: Comparing Telemetry Commands ===\n");

    unsigned char cmd01[512] = {0};
    unsigned char cmd02[512] = {0};
    unsigned char cmd04[512] = {0};
    unsigned char cmd05[512] = {0};

    // Get command 0x01
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = 512;
    ctrl.data = cmd01;
    ctrl.timeout = 1000;
    int ret01 = ioctl(fd, USBDEVFS_CONTROL, &ctrl);

    usleep(20000);

    // Get command 0x02
    ctrl.bRequest = 0x02;
    ctrl.data = cmd02;
    int ret02 = ioctl(fd, USBDEVFS_CONTROL, &ctrl);

    usleep(20000);

    // Get command 0x04
    ctrl.bRequest = 0x04;
    ctrl.data = cmd04;
    int ret04 = ioctl(fd, USBDEVFS_CONTROL, &ctrl);

    usleep(20000);

    // Get command 0x05
    ctrl.bRequest = 0x05;
    ctrl.data = cmd05;
    int ret05 = ioctl(fd, USBDEVFS_CONTROL, &ctrl);

    printf("Command 0x01: %d bytes\n", ret01);
    printf("Command 0x02: %d bytes\n", ret02);
    printf("Command 0x04: %d bytes\n", ret04);
    printf("Command 0x05: %d bytes\n", ret05);

    // Compare IMU regions (bytes 456-479)
    if (ret01 >= 480 && ret02 >= 480 && ret04 >= 480 && ret05 >= 480) {
        printf("\nIMU Data Comparison (bytes 456-479):\n");

        printf("0x01: ");
        for (int i = 456; i < 480; i++) printf("%02X ", cmd01[i]);
        printf("\n");

        printf("0x02: ");
        for (int i = 456; i < 480; i++) printf("%02X ", cmd02[i]);
        printf("\n");

        printf("0x04: ");
        for (int i = 456; i < 480; i++) printf("%02X ", cmd04[i]);
        printf("\n");

        printf("0x05: ");
        for (int i = 456; i < 480; i++) printf("%02X ", cmd05[i]);
        printf("\n");

        // Check if they're different
        int same_01_02 = memcmp(cmd01 + 456, cmd02 + 456, 24) == 0;
        int same_01_04 = memcmp(cmd01 + 456, cmd04 + 456, 24) == 0;
        int same_01_05 = memcmp(cmd01 + 456, cmd05 + 456, 24) == 0;

        printf("\nIMU Data Same?\n");
        printf("  0x01 vs 0x02: %s\n", same_01_02 ? "YES" : "NO");
        printf("  0x01 vs 0x04: %s\n", same_01_04 ? "YES" : "NO");
        printf("  0x01 vs 0x05: %s\n", same_01_05 ? "YES" : "NO");
    }

    // Finding 6: Deeper dive into live IMU data
    printf("\n=== Finding 6: Real-Time IMU Data Stream ===\n");
    printf("Sampling IMU 10 times with 20ms intervals:\n\n");

    for (int sample = 0; sample < 10; sample++) {
        memset(buffer, 0, sizeof(buffer));
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x01;
        ctrl.wValue = 0;
        ctrl.wIndex = 0;
        ctrl.wLength = 512;
        ctrl.data = buffer;
        ctrl.timeout = 1000;

        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);

        if (ret >= 480) {
            float *imu = (float*)&buffer[456];
            float accel_x = imu[0] * 4.0f / 32768.0f;
            float accel_y = imu[1] * 4.0f / 32768.0f;
            float accel_z = imu[2] * 4.0f / 32768.0f;
            float gyro_x = imu[3] * 1000.0f / 32768.0f;
            float gyro_y = imu[4] * 1000.0f / 32768.0f;
            float gyro_z = imu[5] * 1000.0f / 32768.0f;

            printf("Sample %2d: Accel(%.3f, %.3f, %.3f) Gyro(%.1f, %.1f, %.1f)\n",
                   sample + 1, accel_x, accel_y, accel_z, gyro_x, gyro_y, gyro_z);
        }

        usleep(20000);  // 20ms delay
    }

    printf("\n=== Analysis Complete ===\n");

    return 0;
}
