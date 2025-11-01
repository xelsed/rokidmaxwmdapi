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
    for (int i = 0; i < len; i++) {
        printf("%02X ", buf[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    printf("=== USB FD Probe for Rokid Glasses (OS Update Test) ===\n");

    if (argc < 2) {
        printf("Usage: %s <fd>\n", argv[0]);
        printf("This program expects termux-usb to pass a file descriptor\n");
        return 1;
    }

    int fd = atoi(argv[1]);
    printf("Using file descriptor: %d\n", fd);

    // Test 1: Get device descriptor
    printf("\n=== Test 1: Device Descriptor ===\n");
    struct usb_device_descriptor desc;
    int ret = read(fd, &desc, sizeof(desc));
    if (ret == sizeof(desc)) {
        printf("✓ Read device descriptor successfully\n");
        printf("  Vendor ID: %04X\n", desc.idVendor);
        printf("  Product ID: %04X\n", desc.idProduct);
        printf("  USB Version: %04X\n", desc.bcdUSB);
        printf("  Device Version: %04X\n", desc.bcdDevice);
        printf("  Configurations: %d\n", desc.bNumConfigurations);

        if (desc.idVendor == 0x04D2 && desc.idProduct == 0x2002) {
            printf("  *** CONFIRMED: Rokid Max/Max2 Glasses ***\n");
        }
    } else {
        printf("✗ Failed to read device descriptor: %s\n", strerror(errno));
    }

    // Test 2: Get firmware version (command 0x81)
    printf("\n=== Test 2: Firmware Version (0x81) ===\n");
    unsigned char fw_buffer[64] = {0};
    struct usbdevfs_ctrltransfer ctrl = {0};

    ctrl.bRequestType = 0xC1;  // Device to host, vendor, interface
    ctrl.bRequest = 0x81;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = sizeof(fw_buffer);
    ctrl.data = fw_buffer;
    ctrl.timeout = 1000;

    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("✓ Firmware query succeeded (%d bytes)\n", ret);
        printf("  Data: ");
        print_hex(fw_buffer, ret);

        // Try to interpret as string
        printf("  As string: ");
        for (int i = 0; i < ret && fw_buffer[i] != 0; i++) {
            if (fw_buffer[i] >= 32 && fw_buffer[i] < 127) {
                printf("%c", fw_buffer[i]);
            }
        }
        printf("\n");
    } else {
        printf("✗ Firmware query failed: %s\n", strerror(errno));
    }

    // Test 3: Get telemetry (command 0x01)
    printf("\n=== Test 3: Telemetry Data (0x01) ===\n");
    unsigned char telem_buffer[512] = {0};

    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = 512;
    ctrl.data = telem_buffer;
    ctrl.timeout = 1000;

    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("✓ Telemetry query succeeded (%d bytes)\n", ret);
        printf("  First 64 bytes:\n");
        print_hex(telem_buffer, ret < 64 ? ret : 64);

        // Check for IMU data at offset 456 (if we got 512 bytes)
        if (ret >= 480) {
            printf("  IMU data region (bytes 456-479):\n");
            print_hex(telem_buffer + 456, 24);
        }
    } else {
        printf("✗ Telemetry query failed: %s\n", strerror(errno));
    }

    // Test 4: Claim interface
    printf("\n=== Test 4: Interface Claims ===\n");
    for (int iface = 0; iface <= 3; iface++) {
        struct usbdevfs_ioctl ioc = {0};
        ioc.ifno = iface;
        ioc.ioctl_code = USBDEVFS_DISCONNECT;

        // Try to disconnect kernel driver first
        ioctl(fd, USBDEVFS_IOCTL, &ioc);

        // Try to claim
        ret = ioctl(fd, USBDEVFS_CLAIMINTERFACE, &iface);
        if (ret == 0) {
            printf("  Interface %d: ✓ Claimed successfully\n", iface);
            ioctl(fd, USBDEVFS_RELEASEINTERFACE, &iface);
        } else {
            printf("  Interface %d: ✗ Claim failed (%s)\n", iface, strerror(errno));
        }
    }

    printf("\n=== Baseline Test Complete ===\n");
    printf("Ready for new command exploration\n");

    close(fd);
    return 0;
}
