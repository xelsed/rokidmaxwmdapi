#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>

void print_hex(unsigned char *buf, int len) {
    for (int i = 0; i < len && i < 64; i++) {
        printf("%02X ", buf[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    if (len > 64) printf("... (%d more bytes)\n", len - 64);
    printf("\n");
}

void test_command(int fd, unsigned char cmd, const char *name) {
    unsigned char buffer[512] = {0};
    struct usbdevfs_ctrltransfer ctrl = {0};

    ctrl.bRequestType = 0xC1;  // Device to host, vendor, interface
    ctrl.bRequest = cmd;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = sizeof(buffer);
    ctrl.data = buffer;
    ctrl.timeout = 500;

    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("  ✓ 0x%02X (%s): %d bytes\n", cmd, name, ret);
        print_hex(buffer, ret);

        // Try to interpret as string
        int printable = 0;
        for (int i = 0; i < ret && i < 32; i++) {
            if (buffer[i] >= 32 && buffer[i] < 127) printable++;
        }
        if (printable > 4) {
            printf("    String: ");
            for (int i = 0; i < ret && buffer[i] != 0; i++) {
                if (buffer[i] >= 32 && buffer[i] < 127) {
                    printf("%c", buffer[i]);
                }
            }
            printf("\n");
        }
    } else if (ret == 0) {
        printf("  ~ 0x%02X (%s): 0 bytes (ack only)\n", cmd, name);
    } else {
        // Don't print errors for every failed command (too noisy)
    }
}

void test_interface_3(int fd) {
    printf("\n=== EXPLORING INTERFACE 3 (Previously Dangerous) ===\n");

    // Try to claim interface 3
    int iface = 3;
    struct usbdevfs_ioctl ioc = {0};
    ioc.ifno = iface;
    ioc.ioctl_code = USBDEVFS_DISCONNECT;
    ioctl(fd, USBDEVFS_IOCTL, &ioc);

    int ret = ioctl(fd, USBDEVFS_CLAIMINTERFACE, &iface);
    if (ret != 0) {
        printf("Failed to claim Interface 3: %s\n", strerror(errno));
        return;
    }
    printf("✓ Successfully claimed Interface 3\n");

    // Test commands on Interface 3
    unsigned char buffer[512] = {0};
    struct usbdevfs_ctrltransfer ctrl = {0};

    printf("\nTesting standard commands on Interface 3:\n");
    for (int cmd = 0x01; cmd <= 0x10; cmd++) {
        ctrl.bRequestType = 0xC3;  // Device to host, vendor, INTERFACE 3
        ctrl.bRequest = cmd;
        ctrl.wValue = 0;
        ctrl.wIndex = 3;  // Interface 3
        ctrl.wLength = sizeof(buffer);
        ctrl.data = buffer;
        ctrl.timeout = 300;

        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("  ✓ Interface 3, Cmd 0x%02X: %d bytes\n", cmd, ret);
            print_hex(buffer, ret);
        }
    }

    // Release interface 3
    ioctl(fd, USBDEVFS_RELEASEINTERFACE, &iface);
}

void test_extended_commands(int fd) {
    printf("\n=== TESTING EXTENDED COMMAND RANGE ===\n");
    printf("Searching for new commands beyond known range...\n\n");

    // Known working: 0x01, 0x02, 0x04, 0x05, 0x81
    // Dangerous: 0x03
    // Configuration: 0x10, 0x20

    printf("Range 0x00-0x2F:\n");
    test_command(fd, 0x00, "NULL");
    // Skip 0x01-0x05 (already tested)
    test_command(fd, 0x06, "unknown");
    test_command(fd, 0x07, "unknown");
    test_command(fd, 0x08, "unknown");
    test_command(fd, 0x09, "unknown");
    test_command(fd, 0x0A, "unknown");
    test_command(fd, 0x0B, "unknown");
    test_command(fd, 0x0C, "unknown");
    test_command(fd, 0x0D, "unknown");
    test_command(fd, 0x0E, "unknown");
    test_command(fd, 0x0F, "unknown");
    // Skip 0x10, 0x20 (configuration SET)
    test_command(fd, 0x11, "unknown");
    test_command(fd, 0x12, "unknown");
    test_command(fd, 0x13, "unknown");
    test_command(fd, 0x15, "unknown");
    test_command(fd, 0x18, "unknown");
    test_command(fd, 0x1F, "unknown");
    test_command(fd, 0x21, "unknown");
    test_command(fd, 0x22, "unknown");
    test_command(fd, 0x25, "unknown");
    test_command(fd, 0x28, "unknown");
    test_command(fd, 0x30, "unknown");

    printf("\nRange 0x80-0x9F (vendor GET commands):\n");
    // Skip 0x81 (firmware version)
    test_command(fd, 0x80, "unknown");
    test_command(fd, 0x82, "unknown");
    test_command(fd, 0x83, "unknown");
    test_command(fd, 0x84, "unknown");
    test_command(fd, 0x85, "unknown");
    test_command(fd, 0x86, "unknown");
    test_command(fd, 0x87, "unknown");
    test_command(fd, 0x88, "unknown");
    test_command(fd, 0x89, "unknown");
    test_command(fd, 0x8A, "unknown");
    test_command(fd, 0x90, "unknown");
    test_command(fd, 0x95, "unknown");
    test_command(fd, 0x9F, "unknown");

    printf("\nRange 0xA0-0xBF:\n");
    test_command(fd, 0xA0, "unknown");
    test_command(fd, 0xA1, "unknown");
    test_command(fd, 0xA5, "unknown");
    test_command(fd, 0xAA, "unknown");
    test_command(fd, 0xB0, "unknown");
    test_command(fd, 0xBF, "unknown");

    printf("\nRange 0xC0-0xFF:\n");
    test_command(fd, 0xC0, "unknown");
    test_command(fd, 0xC5, "unknown");
    test_command(fd, 0xD0, "unknown");
    test_command(fd, 0xE0, "unknown");
    test_command(fd, 0xF0, "unknown");
    test_command(fd, 0xFF, "unknown");
}

void test_with_parameters(int fd) {
    printf("\n=== TESTING KNOWN COMMANDS WITH PARAMETERS ===\n");

    unsigned char buffer[512] = {0};
    struct usbdevfs_ctrltransfer ctrl = {0};
    int ret;

    // Test command 0x01 with different wValue
    printf("\nCommand 0x01 with wValue variations:\n");
    for (int val = 0; val <= 5; val++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x01;
        ctrl.wValue = val;
        ctrl.wIndex = 0;
        ctrl.wLength = 512;
        ctrl.data = buffer;
        ctrl.timeout = 500;

        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("  wValue=%d: %d bytes\n", val, ret);
            // Check if data differs from default
            if (val > 0) {
                printf("    First 32 bytes: ");
                for (int i = 0; i < 32 && i < ret; i++) {
                    printf("%02X ", buffer[i]);
                }
                printf("\n");
            }
        }
    }

    // Test command 0x02 with different wValue
    printf("\nCommand 0x02 with wValue variations:\n");
    for (int val = 0; val <= 3; val++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x02;
        ctrl.wValue = val;
        ctrl.wIndex = 0;
        ctrl.wLength = 512;
        ctrl.data = buffer;
        ctrl.timeout = 500;

        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("  wValue=%d: %d bytes\n", val, ret);
        }
    }

    // Test different wIndex values (interfaces)
    printf("\nCommand 0x81 (firmware) on different interfaces:\n");
    for (int iface = 0; iface <= 3; iface++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x81;
        ctrl.wValue = 0;
        ctrl.wIndex = iface;
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 500;

        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("  Interface %d: %d bytes - ", iface, ret);
            for (int i = 0; i < ret && buffer[i] != 0; i++) {
                if (buffer[i] >= 32 && buffer[i] < 127) {
                    printf("%c", buffer[i]);
                }
            }
            printf("\n");
        }
    }
}

int main(int argc, char *argv[]) {
    printf("=== Rokid Max2 New Feature Explorer (Post OS Update) ===\n");
    printf("Testing for new commands and capabilities\n\n");

    if (argc < 2) {
        printf("Usage: %s <fd>\n", argv[0]);
        return 1;
    }

    int fd = atoi(argv[1]);
    printf("Using file descriptor: %d\n", fd);

    // Run all exploration tests
    test_interface_3(fd);
    usleep(100000);  // 100ms delay

    test_extended_commands(fd);
    usleep(100000);

    test_with_parameters(fd);

    printf("\n=== Exploration Complete ===\n");
    printf("Check output above for any new functional commands\n");

    return 0;
}
