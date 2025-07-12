#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>
#include <pthread.h>
#include <signal.h>
#include <time.h>

#define ROKID_VID 0x04d2
#define ROKID_PID 0x2002

// USB endpoints discovered
#define HID_ENDPOINT_IN  0x82  // HID data IN (from device)
#define HID_ENDPOINT_OUT 0x02  // HID data OUT (to device)
#define VENDOR_EP_IN     0x81  // Vendor bulk IN
#define VENDOR_EP_OUT    0x01  // Vendor bulk OUT

// Packet headers
#define RIMU_HEADER 0x52494D55  // "RIMU" - IMU data
#define RCFG_HEADER 0x52434647  // "RCFG" - Config
#define RDSP_HEADER 0x52445350  // "RDSP" - Display

typedef struct {
    uint32_t header;  // Should be RIMU
    uint32_t timestamp;
    float accel_x, accel_y, accel_z;
    float gyro_x, gyro_y, gyro_z;
    float mag_x, mag_y, mag_z;
    float quaternion[4];
    uint8_t buttons;
    uint8_t reserved[3];
    uint16_t crc16;
} __attribute__((packed)) ImuPacket;

int usb_fd = -1;
volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

uint16_t calculate_crc16(const uint8_t *data, size_t len) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i] << 8;
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc = crc << 1;
            }
        }
    }
    return crc;
}

int claim_interface(int fd, int interface) {
    int ret = ioctl(fd, USBDEVFS_CLAIMINTERFACE, &interface);
    if (ret < 0) {
        printf("Failed to claim interface %d: %s\n", interface, strerror(errno));
    } else {
        printf("Successfully claimed interface %d\n", interface);
    }
    return ret;
}

int send_init_command(int fd) {
    // Try to initialize the HID interface for sensor streaming
    struct usbdevfs_urb urb = {0};
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    // Standard HID SET_IDLE request to start streaming
    ctrl.bRequestType = 0x21;  // Host to device, class request, interface
    ctrl.bRequest = 0x0A;      // SET_IDLE
    ctrl.wValue = 0x0000;      // 0 = infinite duration
    ctrl.wIndex = 0x0002;      // Interface 2 (HID)
    ctrl.wLength = 0;
    ctrl.timeout = 1000;
    
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret < 0) {
        printf("SET_IDLE failed: %s\n", strerror(errno));
    } else {
        printf("SET_IDLE successful\n");
    }
    
    // Try HID GET_REPORT to see if we can read
    uint8_t report_buffer[64] = {0};
    ctrl.bRequestType = 0xA1;  // Device to host, class request, interface
    ctrl.bRequest = 0x01;      // GET_REPORT
    ctrl.wValue = 0x0100;      // Report type: Input, Report ID: 0
    ctrl.wIndex = 0x0002;      // Interface 2
    ctrl.wLength = sizeof(report_buffer);
    ctrl.data = report_buffer;
    ctrl.timeout = 1000;
    
    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("GET_REPORT returned %d bytes:\n", ret);
        for (int i = 0; i < ret && i < 32; i++) {
            printf("%02x ", report_buffer[i]);
            if ((i + 1) % 16 == 0) printf("\n");
        }
        printf("\n");
    }
    
    return 0;
}

void* read_hid_data(void* arg) {
    struct usbdevfs_bulktransfer bulk = {0};
    uint8_t buffer[64];
    
    bulk.ep = HID_ENDPOINT_IN;
    bulk.len = sizeof(buffer);
    bulk.timeout = 100;  // 100ms timeout
    bulk.data = buffer;
    
    printf("Starting HID data read thread...\n");
    
    while (running) {
        int ret = ioctl(usb_fd, USBDEVFS_BULK, &bulk);
        if (ret > 0) {
            printf("HID data (%d bytes): ", ret);
            
            // Check if it's an IMU packet
            if (ret >= sizeof(ImuPacket)) {
                ImuPacket *imu = (ImuPacket*)buffer;
                if (imu->header == RIMU_HEADER) {
                    printf("\nIMU Data:\n");
                    printf("  Accel: %.3f, %.3f, %.3f\n", imu->accel_x, imu->accel_y, imu->accel_z);
                    printf("  Gyro: %.3f, %.3f, %.3f\n", imu->gyro_x, imu->gyro_y, imu->gyro_z);
                    printf("  Mag: %.3f, %.3f, %.3f\n", imu->mag_x, imu->mag_y, imu->mag_z);
                    printf("  Buttons: 0x%02x\n", imu->buttons);
                    continue;
                }
            }
            
            // Raw data dump
            for (int i = 0; i < ret && i < 32; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
        } else if (errno != ETIMEDOUT) {
            printf("HID read error: %s\n", strerror(errno));
            usleep(100000);  // 100ms delay on error
        }
    }
    
    return NULL;
}

void* read_vendor_data(void* arg) {
    struct usbdevfs_bulktransfer bulk = {0};
    uint8_t buffer[64];
    
    bulk.ep = VENDOR_EP_IN;
    bulk.len = sizeof(buffer);
    bulk.timeout = 100;
    bulk.data = buffer;
    
    printf("Starting vendor endpoint read thread...\n");
    
    while (running) {
        int ret = ioctl(usb_fd, USBDEVFS_BULK, &bulk);
        if (ret > 0) {
            printf("Vendor data (%d bytes): ", ret);
            for (int i = 0; i < ret && i < 32; i++) {
                printf("%02x ", buffer[i]);
            }
            printf("\n");
        } else if (errno != ETIMEDOUT) {
            // Vendor endpoint might not be active without init
        }
    }
    
    return NULL;
}

int probe_all_descriptors(int fd) {
    printf("\n=== Probing USB descriptors ===\n");
    
    // Get device descriptor
    struct usb_device_descriptor dev_desc;
    struct usbdevfs_ctrltransfer ctrl = {0};
    
    ctrl.bRequestType = 0x80;  // Device to host
    ctrl.bRequest = 0x06;      // GET_DESCRIPTOR
    ctrl.wValue = 0x0100;      // Device descriptor
    ctrl.wIndex = 0;
    ctrl.wLength = sizeof(dev_desc);
    ctrl.data = &dev_desc;
    ctrl.timeout = 1000;
    
    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("Device descriptor: VID=0x%04x PID=0x%04x\n", 
               dev_desc.idVendor, dev_desc.idProduct);
    }
    
    // Try to get HID report descriptor
    uint8_t hid_desc[256];
    ctrl.bRequestType = 0x81;  // Device to host, interface
    ctrl.bRequest = 0x06;      // GET_DESCRIPTOR
    ctrl.wValue = 0x2200;      // HID report descriptor
    ctrl.wIndex = 0x0002;      // Interface 2
    ctrl.wLength = sizeof(hid_desc);
    ctrl.data = hid_desc;
    
    ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret > 0) {
        printf("\nHID Report Descriptor (%d bytes):\n", ret);
        for (int i = 0; i < ret && i < 64; i++) {
            printf("%02x ", hid_desc[i]);
            if ((i + 1) % 16 == 0) printf("\n");
        }
        printf("\n");
    }
    
    return 0;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <usb_device_path>\n", argv[0]);
        printf("Get path from: termux-usb -l\n");
        return 1;
    }
    
    signal(SIGINT, signal_handler);
    
    printf("=== Rokid Max2 Telemetry (Non-Root) ===\n");
    printf("Opening USB device: %s\n", argv[1]);
    
    usb_fd = open(argv[1], O_RDWR);
    if (usb_fd < 0) {
        perror("Failed to open USB device");
        return 1;
    }
    
    printf("USB device opened successfully!\n");
    
    // Probe descriptors first
    probe_all_descriptors(usb_fd);
    
    // Claim interfaces
    claim_interface(usb_fd, 2);  // HID interface
    claim_interface(usb_fd, 3);  // Vendor interface
    
    // Try to initialize
    send_init_command(usb_fd);
    
    // Start reading threads
    pthread_t hid_thread, vendor_thread;
    pthread_create(&hid_thread, NULL, read_hid_data, NULL);
    pthread_create(&vendor_thread, NULL, read_vendor_data, NULL);
    
    printf("\nReading telemetry data... Press Ctrl+C to stop\n\n");
    
    // Main loop
    while (running) {
        sleep(1);
    }
    
    printf("\nShutting down...\n");
    pthread_join(hid_thread, NULL);
    pthread_join(vendor_thread, NULL);
    
    close(usb_fd);
    return 0;
}