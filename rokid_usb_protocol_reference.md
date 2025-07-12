# Rokid Max2 USB Protocol Reference
**Technical Reference for Low-Level Development**

## USB Device Descriptors

### Device Descriptor
```
bLength                18
bDescriptorType         1
bcdUSB               2.00
bDeviceClass          239 (Miscellaneous)
bDeviceSubClass         2 
bDeviceProtocol         1 
bMaxPacketSize0        64
idVendor           0x04d2 Rokid Corporation Ltd.
idProduct          0x2002 Rokid Max2
bcdDevice            2.00
iManufacturer           1 Rokid
iProduct                2 Rokid Max2
iSerial                 3 1701082448002245
bNumConfigurations      1
```

### Configuration Descriptor
```
bLength                 9
bDescriptorType         2
wTotalLength          XXX
bNumInterfaces          4
bConfigurationValue     1
iConfiguration          0
bmAttributes         0x80 (Bus Powered)
MaxPower              500mA
```

### Interface Descriptors

#### Interface 0 - Audio Control
```
bInterfaceNumber        0
bAlternateSetting       0
bNumEndpoints           0
bInterfaceClass         1 (Audio)
bInterfaceSubClass      1 (Control Device)
bInterfaceProtocol      0
iInterface              0
```

#### Interface 1 - Audio Streaming
```
bInterfaceNumber        1
bAlternateSetting       0
bNumEndpoints           0
bInterfaceClass         1 (Audio)
bInterfaceSubClass      2 (Streaming)
bInterfaceProtocol      0
iInterface              0

Alternate Setting 1:
bNumEndpoints           1
  Endpoint 0x83 IN
  bmAttributes         0x0D (Isochronous, Sync, Adaptive)
  wMaxPacketSize        68
  bInterval             1
```

#### Interface 2 - HID
```
bInterfaceNumber        2
bAlternateSetting       0
bNumEndpoints           2
bInterfaceClass         3 (HID)
bInterfaceSubClass      0 (No Subclass)
bInterfaceProtocol      0 (None)
iInterface              0

HID Descriptor:
bLength                 9
bDescriptorType        33
bcdHID               1.11
bCountryCode            0
bNumDescriptors         1
bDescriptorType        34 (Report)
wDescriptorLength     XXX

Endpoints:
  0x82 IN  - Interrupt, 64 bytes, 2ms interval
  0x02 OUT - Interrupt, 64 bytes, 2ms interval
```

#### Interface 3 - Vendor Specific
```
bInterfaceNumber        3
bAlternateSetting       0
bNumEndpoints           2
bInterfaceClass       255 (Vendor Specific)
bInterfaceSubClass    255
bInterfaceProtocol    255
iInterface              0

Endpoints:
  0x81 IN  - Bulk, 64 bytes
  0x01 OUT - Bulk, 64 bytes
```

## Control Transfer Protocol

### Request Format
```c
struct usb_ctrlrequest {
    __u8 bRequestType;  // 0xC1 for vendor device-to-host
    __u8 bRequest;      // Command (0x00-0xFF)
    __le16 wValue;      // Parameter (usually 0x0000)
    __le16 wIndex;      // Interface (0-3)
    __le16 wLength;     // Data length (usually 64)
};
```

### Working Commands

#### Command 0x01 - Primary Telemetry
```
Request:
  bmRequestType: 0xC1 (Device-to-Host, Vendor, Interface)
  bRequest:      0x01
  wValue:        0x0000
  wIndex:        0x0000 (Interface 0, 1, or 2)
  wLength:       64

Response: 64 bytes
  [0x00-0x01]: 0x4000 (Header)
  [0x02-0x03]: 0x00bf (Flags)
  [0x04-0x09]: Accelerometer XYZ (3x int16)
  [0x0A-0x0F]: Gyroscope XYZ (3x int16)
  [0x10-0x15]: Magnetometer XYZ (3x int16)
  [0x16-0x3D]: Additional data
  [0x3E-0x3F]: CRC16
```

#### Command 0x02 - Secondary Telemetry
```
Same format as 0x01, possibly different update rate or filtering
```

## Discovered Protocol Headers

These 4-byte headers may appear in future command responses:

```
RIMU (0x52494D55) - IMU data packet
RDSP (0x52445350) - Display control packet
RCFG (0x52434647) - Configuration packet
RPWR (0x52505752) - Power management packet
```

## USB Communication Flow

### 1. Device Enumeration
```
1. Detect device (VID:PID = 0x04d2:0x2002)
2. Get device descriptor
3. Get configuration descriptor
4. Parse interfaces
```

### 2. Permission Request (Android)
```java
UsbManager usbManager = (UsbManager) getSystemService(USB_SERVICE);
PendingIntent pi = PendingIntent.getBroadcast(...);
usbManager.requestPermission(device, pi);
```

### 3. Open Device
```java
UsbDeviceConnection connection = usbManager.openDevice(device);
```

### 4. Send Control Transfer
```java
connection.controlTransfer(0xC1, 0x01, 0, 0, buffer, 64, 1000);
```

## Data Types and Structures

### IMU Data Structure
```c
typedef struct {
    int16_t accel_x;  // Raw accelerometer X
    int16_t accel_y;  // Raw accelerometer Y
    int16_t accel_z;  // Raw accelerometer Z
    int16_t gyro_x;   // Raw gyroscope X
    int16_t gyro_y;   // Raw gyroscope Y
    int16_t gyro_z;   // Raw gyroscope Z
    int16_t mag_x;    // Raw magnetometer X
    int16_t mag_y;    // Raw magnetometer Y
    int16_t mag_z;    // Raw magnetometer Z
} imu_data_t;
```

### Telemetry Packet
```c
typedef struct {
    uint16_t header;      // 0x4000
    uint16_t flags;       // 0x00bf typical
    imu_data_t imu;       // 18 bytes of IMU data
    uint8_t reserved[40]; // Unknown data
    uint16_t crc16;       // CRC16 checksum
} __attribute__((packed)) telemetry_packet_t;
```

## Timing and Performance

### USB Transfer Rates
```
Control Transfers: ~1000 transfers/second max
Bulk Transfers: ~8000 transfers/second max
Interrupt Transfers: 500Hz (2ms interval)
Isochronous: 1000Hz (1ms interval)
```

### Recommended Polling Rates
```
IMU Data: 200Hz (5ms) - Matches sensor capability
Display Updates: 90Hz - Matches display refresh
Button Events: 100Hz - Good responsiveness
```

## Error Codes and Recovery

### Common USB Errors
```
ETIMEDOUT (110) - Transfer timed out
ENODEV (19) - Device disconnected
EPIPE (32) - Endpoint stalled
EBUSY (16) - Resource busy
EACCES (13) - Permission denied
```

### Recovery Strategies
```c
switch (errno) {
    case ETIMEDOUT:
        // Retry with longer timeout
        ctrl.timeout = 500;
        break;
    case ENODEV:
        // Re-enumerate USB devices
        reconnect_device();
        break;
    case EPIPE:
        // Clear halt condition
        ioctl(fd, USBDEVFS_CLEAR_HALT, &endpoint);
        break;
}
```

## Security Considerations

### Android Permissions
```xml
<uses-feature android:name="android.hardware.usb.host" />
<uses-permission android:name="android.permission.USB_PERMISSION" />
```

### Interface Access Levels
```
Interface 0-1: Standard audio driver access
Interface 2: Standard HID driver access
Interface 3: Requires special permissions (causes crashes)
```

## Future Protocol Research

### Unexplored Command Ranges
```
0x00, 0x03-0x0F: Basic control
0x10-0x1F: Display control (brightness, IPD, modes)
0x20-0x2F: Configuration (calibration, rates)
0x30-0x3F: Sensor control (enable/disable, ranges)
0x40-0x4F: Power management (sleep, wake)
0x50-0x5F: Audio control (volume, effects)
0x60-0x6F: Reserved
0x70-0x7F: Camera control (if accessible)
0x80-0x8F: SLAM/tracking control
0x90-0x9F: Reserved
0xA0-0xEF: Extended features
0xF0-0xFF: Factory/debug commands
```

### Testing Methodology
```c
for (int cmd = 0x03; cmd <= 0xFF; cmd++) {
    if (test_command(cmd, interface_0) == SUCCESS) {
        log_discovery(cmd, response);
        test_variations(cmd);  // Try different wValue/wIndex
    }
    usleep(20000);  // Prevent crashes
}
```

## References

- USB 2.0 Specification
- USB Audio Class 1.0 Specification  
- USB HID 1.11 Specification
- Android USB Host API Documentation

---

This reference represents the current state of Rokid Max2 USB protocol knowledge. Community contributions to fill in the remaining commands are welcome.