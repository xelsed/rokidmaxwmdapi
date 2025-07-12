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

int main() {
    printf("=== USB Device Probe for Rokid Glasses ===\n\n");
    
    // Try USB device 002/002
    int fd = open("/dev/bus/usb/002/002", O_RDWR);
    if (fd < 0) {
        printf("Failed to open USB device: %s\n", strerror(errno));
        printf("Trying with different permissions...\n");
        
        // Try read-only
        fd = open("/dev/bus/usb/002/002", O_RDONLY);
        if (fd < 0) {
            printf("Still failed: %s\n", strerror(errno));
            return 1;
        }
        printf("Opened read-only\n");
    }
    
    // Get device descriptor
    struct usb_device_descriptor desc;
    int ret = read(fd, &desc, sizeof(desc));
    if (ret == sizeof(desc)) {
        printf("Device Descriptor:\n");
        printf("  bLength: %d\n", desc.bLength);
        printf("  bDescriptorType: %d\n", desc.bDescriptorType);
        printf("  bcdUSB: %04X\n", desc.bcdUSB);
        printf("  bDeviceClass: %02X\n", desc.bDeviceClass);
        printf("  bDeviceSubClass: %02X\n", desc.bDeviceSubClass);
        printf("  bDeviceProtocol: %02X\n", desc.bDeviceProtocol);
        printf("  bMaxPacketSize0: %d\n", desc.bMaxPacketSize0);
        printf("  idVendor: %04X\n", desc.idVendor);
        printf("  idProduct: %04X\n", desc.idProduct);
        printf("  bcdDevice: %04X\n", desc.bcdDevice);
        printf("  iManufacturer: %d\n", desc.iManufacturer);
        printf("  iProduct: %d\n", desc.iProduct);
        printf("  iSerialNumber: %d\n", desc.iSerialNumber);
        printf("  bNumConfigurations: %d\n", desc.bNumConfigurations);
        
        // Check if this is Rokid
        if (desc.idVendor == 0x04D2) {
            printf("\n*** This is a ROKID device! ***\n");
        }
    }
    
    // Try to get string descriptors
    if (desc.iProduct > 0) {
        struct usbdevfs_ctrltransfer ctrl;
        unsigned char buffer[256];
        
        ctrl.bRequestType = 0x80;  // Device to host
        ctrl.bRequest = USB_REQ_GET_DESCRIPTOR;
        ctrl.wValue = (USB_DT_STRING << 8) | desc.iProduct;
        ctrl.wIndex = 0x0409;  // English
        ctrl.wLength = sizeof(buffer);
        ctrl.timeout = 1000;
        ctrl.data = buffer;
        
        ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
        if (ret > 0) {
            printf("\nProduct String: ");
            for (int i = 2; i < ret; i += 2) {
                printf("%c", buffer[i]);
            }
            printf("\n");
        }
    }
    
    // Try to probe for HID interface
    printf("\nProbing for HID interface...\n");
    
    // Get configuration descriptor
    unsigned char config_buf[256];
    lseek(fd, sizeof(desc), SEEK_SET);
    ret = read(fd, config_buf, sizeof(config_buf));
    if (ret > 0) {
        printf("\nConfiguration data (%d bytes):\n", ret);
        print_hex(config_buf, ret > 64 ? 64 : ret);
        
        // Look for HID descriptors
        for (int i = 0; i < ret - 2; i++) {
            if (config_buf[i] == 0x21) { // HID descriptor type
                printf("\nFound HID descriptor at offset %d!\n", i);
            }
        }
    }
    
    close(fd);
    return 0;
}