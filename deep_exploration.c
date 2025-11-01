#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>

void print_hex(unsigned char *buf, int len, int max) {
    for (int i = 0; i < len && i < max; i++) {
        printf("%02X ", buf[i]);
        if ((i + 1) % 32 == 0) printf("\n");
    }
    if (len > max) printf("... (%d more bytes)", len - max);
    printf("\n");
}

void test_bulk_endpoints(int fd) {
    printf("\n=== TESTING BULK ENDPOINTS ===\n");

    // Known endpoints from previous research:
    // 0x81 - Vendor bulk IN
    // 0x01 - Vendor bulk OUT
    // 0x82 - HID IN
    // 0x02 - HID OUT

    unsigned char buffer[4096] = {0};
    struct usbdevfs_bulktransfer bulk = {0};

    printf("\nAttempting bulk reads on different endpoints:\n");

    // Try endpoint 0x81 (Vendor bulk IN)
    printf("Endpoint 0x81 (Vendor bulk IN): ");
    bulk.ep = 0x81;
    bulk.len = sizeof(buffer);
    bulk.data = buffer;
    bulk.timeout = 500;

    int ret = ioctl(fd, USBDEVFS_BULK, &bulk);
    if (ret > 0) {
        printf("✓ Got %d bytes!\n", ret);
        print_hex(buffer, ret, 128);
    } else if (ret == 0) {
        printf("~ No data (timeout/empty)\n");
    } else {
        printf("✗ Error: %s\n", strerror(errno));
    }

    // Try endpoint 0x82 (HID IN)
    printf("Endpoint 0x82 (HID IN): ");
    memset(buffer, 0, sizeof(buffer));
    bulk.ep = 0x82;

    ret = ioctl(fd, USBDEVFS_BULK, &bulk);
    if (ret > 0) {
        printf("✓ Got %d bytes!\n", ret);
        print_hex(buffer, ret, 128);
    } else if (ret == 0) {
        printf("~ No data (timeout/empty)\n");
    } else {
        printf("✗ Error: %s\n", strerror(errno));
    }

    // Try endpoint 0x83
    printf("Endpoint 0x83: ");
    memset(buffer, 0, sizeof(buffer));
    bulk.ep = 0x83;

    ret = ioctl(fd, USBDEVFS_BULK, &bulk);
    if (ret > 0) {
        printf("✓ Got %d bytes!\n", ret);
        print_hex(buffer, ret, 128);
    } else if (ret == 0) {
        printf("~ No data (timeout/empty)\n");
    } else {
        printf("✗ Error: %s\n", strerror(errno));
    }

    // Try endpoint 0x84
    printf("Endpoint 0x84: ");
    memset(buffer, 0, sizeof(buffer));
    bulk.ep = 0x84;

    ret = ioctl(fd, USBDEVFS_BULK, &bulk);
    if (ret > 0) {
        printf("✓ Got %d bytes!\n", ret);
        print_hex(buffer, ret, 128);
    } else if (ret == 0) {
        printf("~ No data (timeout/empty)\n");
    } else {
        printf("✗ Error: %s\n", strerror(errno));
    }
}

void test_interrupt_endpoints(int fd) {
    printf("\n=== TESTING INTERRUPT ENDPOINTS ===\n");

    unsigned char buffer[4096] = {0};
    struct usbdevfs_bulktransfer intr = {0};

    printf("Trying interrupt reads (endpoints 0x81-0x8F):\n");

    for (int ep = 0x81; ep <= 0x8F; ep++) {
        memset(buffer, 0, sizeof(buffer));
        intr.ep = ep;
        intr.len = 64;  // Interrupt transfers usually small
        intr.data = buffer;
        intr.timeout = 200;

        int ret = ioctl(fd, USBDEVFS_BULK, &intr);  // Same ioctl for interrupt
        if (ret > 0) {
            printf("  EP 0x%02X: ✓ %d bytes - ", ep, ret);
            for (int i = 0; i < ret && i < 16; i++) {
                printf("%02X ", buffer[i]);
            }
            printf("\n");
        }
    }
}

void test_command_0x86_deep(int fd) {
    printf("\n=== DEEP DIVE: Command 0x86 ===\n");

    unsigned char buffer[512] = {0};
    struct usbdevfs_ctrltransfer ctrl = {0};

    // Test with different request types
    printf("Testing different bRequestType values:\n");

    unsigned char request_types[] = {0xC1, 0xC2, 0xC3, 0x41, 0x21, 0xA1};
    const char *type_names[] = {"Vendor IN (0xC1)", "Vendor IN Iface2 (0xC2)",
                                 "Vendor IN Iface3 (0xC3)", "Vendor OUT (0x41)",
                                 "Class OUT (0x21)", "Class IN (0xA1)"};

    for (int i = 0; i < 6; i++) {
        memset(buffer, 0, sizeof(buffer));
        ctrl.bRequestType = request_types[i];
        ctrl.bRequest = 0x86;
        ctrl.wValue = 0;
        ctrl.wIndex = 0;
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 500;

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("  %s: %d bytes = ", type_names[i], ret);
            for (int j = 0; j < ret && j < 8; j++) {
                printf("%02X ", buffer[j]);
            }
            printf("\n");
        } else if (ret < 0) {
            // Don't print errors
        }
    }

    // Test with different wIndex (interface numbers)
    printf("\nTesting different interfaces (wIndex):\n");
    for (int iface = 0; iface <= 3; iface++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x86;
        ctrl.wValue = 0;
        ctrl.wIndex = iface;
        ctrl.wLength = 64;
        ctrl.data = buffer;
        ctrl.timeout = 500;

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("  Interface %d: %d bytes = ", iface, ret);
            for (int j = 0; j < ret && j < 8; j++) {
                printf("%02X ", buffer[j]);
            }
            printf("\n");
        }
    }

    // Test with different wLength
    printf("\nTesting different wLength values:\n");
    int lengths[] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512};
    for (int i = 0; i < 10; i++) {
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x86;
        ctrl.wValue = 0;
        ctrl.wIndex = 0;
        ctrl.wLength = lengths[i];
        ctrl.data = buffer;
        ctrl.timeout = 500;

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("  wLength=%d: got %d bytes\n", lengths[i], ret);
        }
    }
}

void test_wvalue_sweep(int fd) {
    printf("\n=== WVALUE PARAMETER SWEEP ===\n");

    unsigned char buffer[512] = {0};
    struct usbdevfs_ctrltransfer ctrl = {0};

    // Test command 0x01 with extended wValue range
    printf("Command 0x01 with wValue 0-255:\n");

    int interesting_values[256];
    int interesting_count = 0;

    for (int val = 0; val < 256; val++) {
        memset(buffer, 0, sizeof(buffer));
        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x01;
        ctrl.wValue = val;
        ctrl.wIndex = 0;
        ctrl.wLength = 512;
        ctrl.data = buffer;
        ctrl.timeout = 300;

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            // Check if data is different from wValue=0 baseline
            // Compare first 32 bytes
            static unsigned char baseline[32] = {0};
            if (val == 0) {
                memcpy(baseline, buffer, 32);
            } else {
                if (memcmp(baseline, buffer, 32) != 0) {
                    interesting_values[interesting_count++] = val;
                }
            }
        }

        if (val % 32 == 31) {
            printf(".");
            fflush(stdout);
        }
    }

    printf("\n\nInteresting wValue variations found: %d\n", interesting_count);
    for (int i = 0; i < interesting_count && i < 20; i++) {
        printf("  wValue=%d: ", interesting_values[i]);

        ctrl.bRequestType = 0xC1;
        ctrl.bRequest = 0x01;
        ctrl.wValue = interesting_values[i];
        ctrl.wIndex = 0;
        ctrl.wLength = 512;
        ctrl.data = buffer;
        ctrl.timeout = 500;

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("First 16 bytes: ");
            for (int j = 0; j < 16; j++) {
                printf("%02X ", buffer[j]);
            }
            printf("\n");
        }
    }
}

void test_multi_command_comparison(int fd) {
    printf("\n=== MULTI-COMMAND DETAILED COMPARISON ===\n");

    unsigned char buffers[16][512];
    int sizes[16];

    unsigned char commands[] = {0x01, 0x02, 0x04, 0x05, 0x06, 0x07, 0x08,
                                 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88};

    printf("Capturing data from 16 commands...\n");

    struct usbdevfs_ctrltransfer ctrl = {0};
    ctrl.bRequestType = 0xC1;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = 512;
    ctrl.timeout = 500;

    for (int i = 0; i < 16; i++) {
        memset(buffers[i], 0, 512);
        ctrl.bRequest = commands[i];
        ctrl.data = buffers[i];

        sizes[i] = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (sizes[i] > 0) {
            printf("  0x%02X: %d bytes\n", commands[i], sizes[i]);
        }
        usleep(10000);
    }

    // Find unique patterns
    printf("\nAnalyzing for unique data patterns:\n");

    for (int i = 0; i < 16; i++) {
        if (sizes[i] <= 0) continue;

        int unique = 1;
        for (int j = 0; j < i; j++) {
            if (sizes[j] == sizes[i] &&
                memcmp(buffers[i], buffers[j], sizes[i]) == 0) {
                unique = 0;
                printf("  0x%02X is identical to 0x%02X\n", commands[i], commands[j]);
                break;
            }
        }

        if (unique) {
            printf("  0x%02X: UNIQUE pattern - first 32 bytes:\n    ", commands[i]);
            for (int k = 0; k < 32 && k < sizes[i]; k++) {
                printf("%02X ", buffers[i][k]);
                if ((k + 1) % 16 == 0) printf("\n    ");
            }
            printf("\n");
        }
    }
}

void test_string_descriptors(int fd) {
    printf("\n=== STRING DESCRIPTOR EXPLORATION ===\n");

    unsigned char buffer[256];
    struct usbdevfs_ctrltransfer ctrl = {0};

    printf("Scanning string descriptors 0-15:\n");

    for (int str_idx = 0; str_idx < 16; str_idx++) {
        memset(buffer, 0, sizeof(buffer));

        ctrl.bRequestType = 0x80;  // Device to host, standard
        ctrl.bRequest = USB_REQ_GET_DESCRIPTOR;
        ctrl.wValue = (USB_DT_STRING << 8) | str_idx;
        ctrl.wIndex = 0x0409;  // English
        ctrl.wLength = 256;
        ctrl.data = buffer;
        ctrl.timeout = 500;

        int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 2) {
            printf("  String %d: ", str_idx);
            // USB strings are UTF-16LE, skip first 2 bytes (length, type)
            for (int i = 2; i < ret; i += 2) {
                if (buffer[i] >= 32 && buffer[i] < 127) {
                    printf("%c", buffer[i]);
                }
            }
            printf("\n");
        }
    }
}

int main(int argc, char *argv[]) {
    printf("=== DEEP EXPLORATION - Rokid Max2 ===\n");
    printf("Comprehensive testing for new functionality\n\n");

    if (argc < 2) {
        printf("Usage: %s <fd>\n", argv[0]);
        return 1;
    }

    int fd = atoi(argv[1]);
    printf("Using file descriptor: %d\n", fd);

    // Claim all interfaces for testing
    printf("\nClaiming interfaces...\n");
    for (int i = 0; i <= 3; i++) {
        struct usbdevfs_ioctl ioc = {0};
        ioc.ifno = i;
        ioc.ioctl_code = USBDEVFS_DISCONNECT;
        ioctl(fd, USBDEVFS_IOCTL, &ioc);

        if (ioctl(fd, USBDEVFS_CLAIMINTERFACE, &i) == 0) {
            printf("  Interface %d claimed\n", i);
        }
    }

    // Run all deep tests
    test_bulk_endpoints(fd);
    usleep(100000);

    test_interrupt_endpoints(fd);
    usleep(100000);

    test_command_0x86_deep(fd);
    usleep(100000);

    test_string_descriptors(fd);
    usleep(100000);

    test_multi_command_comparison(fd);
    usleep(100000);

    test_wvalue_sweep(fd);

    // Release interfaces
    printf("\n\nReleasing interfaces...\n");
    for (int i = 0; i <= 3; i++) {
        ioctl(fd, USBDEVFS_RELEASEINTERFACE, &i);
    }

    printf("\n=== DEEP EXPLORATION COMPLETE ===\n");
    printf("Check output for new discoveries!\n");

    return 0;
}
