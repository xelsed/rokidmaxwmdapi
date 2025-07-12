#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <libusb-1.0/libusb.h>

#define VENDOR_ID 0x04D2
#define PRODUCT_ID 0x2002
#define INTERFACE_VENDOR 3

// Known protocol headers
#define RDSP_MAGIC 0x52445350  // "RDSP" - Display
#define RCFG_MAGIC 0x52434647  // "RCFG" - Config
#define RPWR_MAGIC 0x52505752  // "RPWR" - Power
#define RIMU_MAGIC 0x52494D55  // "RIMU" - IMU

struct vendor_command {
    uint8_t cmd;
    const char* name;
    const char* description;
};

struct vendor_command known_commands[] = {
    {0x01, "GET_DEVICE_INFO", "Get device information"},
    {0x02, "GET_SENSOR_DATA", "Get IMU sensor data"},
    {0x10, "DISPLAY_CONTROL", "Display control commands"},
    {0x11, "GET_DISPLAY_STATUS", "Get display status"},
    {0x12, "SET_BRIGHTNESS", "Set display brightness"},
    {0x13, "GET_BRIGHTNESS", "Get current brightness"},
    {0x14, "SET_IPD", "Set interpupillary distance"},
    {0x15, "GET_IPD", "Get current IPD"},
    {0x20, "AUDIO_CONTROL", "Audio control commands"},
    {0x21, "GET_VOLUME", "Get audio volume"},
    {0x22, "SET_VOLUME", "Set audio volume"},
    {0x30, "SENSOR_CONTROL", "Sensor control commands"},
    {0x31, "CALIBRATE_IMU", "Calibrate IMU sensors"},
    {0x32, "GET_CALIBRATION", "Get calibration data"},
    {0x40, "POWER_CONTROL", "Power management"},
    {0x41, "GET_POWER_STATUS", "Get power status"},
    {0x42, "SET_POWER_MODE", "Set power mode"},
    {0x50, "FIRMWARE_CONTROL", "Firmware commands"},
    {0x51, "GET_FIRMWARE_VER", "Get firmware version"},
    {0x52, "ENTER_DFU_MODE", "Enter firmware update mode"},
    {0xFF, NULL, NULL}
};

void print_hex(uint8_t* data, int len) {
    for (int i = 0; i < len; i++) {
        printf("%02X ", data[i]);
        if ((i + 1) % 16 == 0) printf("\n");
    }
    if (len % 16 != 0) printf("\n");
}

int scan_vendor_command(libusb_device_handle* handle, uint8_t cmd) {
    uint8_t data[256];
    int actual_length;
    int ret;
    
    // Try control transfer (most common for vendor commands)
    ret = libusb_control_transfer(handle,
        LIBUSB_ENDPOINT_IN | LIBUSB_REQUEST_TYPE_VENDOR | LIBUSB_RECIPIENT_INTERFACE,
        cmd,        // bRequest
        0,          // wValue
        INTERFACE_VENDOR,  // wIndex
        data,       // data
        sizeof(data),      // wLength
        1000        // timeout
    );
    
    if (ret > 0) {
        printf("Command 0x%02X succeeded (%d bytes):\n", cmd, ret);
        print_hex(data, ret);
        
        // Check for known headers
        if (ret >= 4) {
            uint32_t magic = *(uint32_t*)data;
            if (magic == RDSP_MAGIC) printf("  -> Display protocol detected!\n");
            else if (magic == RCFG_MAGIC) printf("  -> Configuration protocol detected!\n");
            else if (magic == RPWR_MAGIC) printf("  -> Power protocol detected!\n");
            else if (magic == RIMU_MAGIC) printf("  -> IMU protocol detected!\n");
        }
        return 1;
    }
    
    return 0;
}

void enumerate_all_commands(libusb_device_handle* handle) {
    printf("\n=== Enumerating All Vendor Commands (0x00-0xFF) ===\n");
    
    for (int cmd = 0; cmd <= 0xFF; cmd++) {
        // Check if it's a known command
        for (int i = 0; known_commands[i].name != NULL; i++) {
            if (known_commands[i].cmd == cmd) {
                printf("\nTrying known command: %s (0x%02X)\n", 
                       known_commands[i].name, cmd);
                break;
            }
        }
        
        if (scan_vendor_command(handle, cmd)) {
            printf("Command 0x%02X: SUCCESS\n", cmd);
        }
        
        usleep(10000); // 10ms delay between commands
    }
}

void test_display_protocol(libusb_device_handle* handle) {
    printf("\n=== Testing Display Protocol ===\n");
    
    // Test display-specific commands
    uint8_t display_cmds[] = {0x10, 0x11, 0x12, 0x13, 0x14, 0x15};
    
    for (int i = 0; i < sizeof(display_cmds); i++) {
        scan_vendor_command(handle, display_cmds[i]);
    }
}

void test_sensor_protocol(libusb_device_handle* handle) {
    printf("\n=== Testing Sensor Protocol ===\n");
    
    // Try to get continuous sensor stream
    uint8_t buffer[256];
    int transferred;
    
    // Try bulk transfer on vendor endpoint
    int ret = libusb_bulk_transfer(handle, 
        0x83,  // Endpoint 3 IN
        buffer, 
        sizeof(buffer),
        &transferred,
        100
    );
    
    if (ret == 0 && transferred > 0) {
        printf("Sensor data received (%d bytes):\n", transferred);
        print_hex(buffer, transferred);
        
        // Try to decode IMU packet
        if (transferred >= 64) {
            printf("\nPossible IMU packet structure:\n");
            printf("  Timestamp: %u\n", *(uint32_t*)&buffer[0]);
            printf("  Accel X: %d\n", *(int16_t*)&buffer[4]);
            printf("  Accel Y: %d\n", *(int16_t*)&buffer[6]);
            printf("  Accel Z: %d\n", *(int16_t*)&buffer[8]);
            printf("  Gyro X: %d\n", *(int16_t*)&buffer[10]);
            printf("  Gyro Y: %d\n", *(int16_t*)&buffer[12]);
            printf("  Gyro Z: %d\n", *(int16_t*)&buffer[14]);
        }
    }
}

int main() {
    libusb_device_handle* handle;
    int ret;
    
    printf("=== Rokid Max2 Vendor Protocol Scanner ===\n");
    printf("Comprehensive protocol enumeration tool\n\n");
    
    ret = libusb_init(NULL);
    if (ret < 0) {
        fprintf(stderr, "Failed to initialize libusb\n");
        return 1;
    }
    
    handle = libusb_open_device_with_vid_pid(NULL, VENDOR_ID, PRODUCT_ID);
    if (!handle) {
        fprintf(stderr, "Failed to open Rokid device\n");
        fprintf(stderr, "Make sure you have USB permissions\n");
        libusb_exit(NULL);
        return 1;
    }
    
    // Claim vendor interface
    ret = libusb_claim_interface(handle, INTERFACE_VENDOR);
    if (ret < 0) {
        fprintf(stderr, "Failed to claim interface: %s\n", libusb_error_name(ret));
        libusb_close(handle);
        libusb_exit(NULL);
        return 1;
    }
    
    // Run comprehensive tests
    enumerate_all_commands(handle);
    test_display_protocol(handle);
    test_sensor_protocol(handle);
    
    libusb_release_interface(handle, INTERFACE_VENDOR);
    libusb_close(handle);
    libusb_exit(NULL);
    
    return 0;
}