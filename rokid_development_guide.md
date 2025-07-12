# Rokid Max2 Development Guide
**For Developers Building AR Applications**

## Quick Start - Access Sensors Without Root

### 1. Android App Approach (Recommended)
```java
public class RokidSensorReader {
    private static final int ROKID_VID = 0x04D2;
    private static final int ROKID_PID = 0x2002;
    
    public void readIMU(UsbDeviceConnection connection) {
        byte[] buffer = new byte[64];
        
        // Read telemetry via vendor command
        int result = connection.controlTransfer(
            0xC1,    // bmRequestType: Vendor, Device-to-Host
            0x01,    // bRequest: Command 0x01
            0,       // wValue
            0,       // wIndex: Interface 0 (Audio Control)
            buffer,  // data buffer
            64,      // length
            1000     // timeout ms
        );
        
        if (result == 64) {
            // Parse IMU data
            ByteBuffer bb = ByteBuffer.wrap(buffer);
            bb.order(ByteOrder.LITTLE_ENDIAN);
            
            short accelX = bb.getShort(4);  // Offset 4
            short accelY = bb.getShort(6);  // Offset 6
            short accelZ = bb.getShort(8);  // Offset 8
            
            short gyroX = bb.getShort(10);  // Offset 10
            short gyroY = bb.getShort(12);  // Offset 12
            short gyroZ = bb.getShort(14);  // Offset 14
            
            // Convert to physical units
            float ax = accelX * 4.0f / 32768.0f;  // ±4g range
            float gx = gyroX * 1000.0f / 32768.0f; // ±1000°/s
        }
    }
}
```

### 2. Termux/Linux Approach
```c
#include <linux/usbdevice_fs.h>

int read_rokid_sensors(int usb_fd) {
    struct usbdevfs_ctrltransfer ctrl = {
        .bRequestType = 0xC1,
        .bRequest = 0x01,
        .wValue = 0x0000,
        .wIndex = 0x0000,  // Use interface 0, NOT 3!
        .wLength = 64,
        .data = buffer,
        .timeout = 200
    };
    
    return ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
}
```

### 3. Python Example
```python
import usb.core
import struct

# Find Rokid Max2
dev = usb.core.find(idVendor=0x04D2, idProduct=0x2002)

# Read telemetry
data = dev.ctrl_transfer(0xC1, 0x01, 0, 0, 64)

# Parse IMU data
accel_x, accel_y, accel_z = struct.unpack('<hhh', data[4:10])
gyro_x, gyro_y, gyro_z = struct.unpack('<hhh', data[10:16])
```

## Sensor Data Format

### Telemetry Packet Structure (64 bytes)
```
00 40 bf 00 XX XX XX XX XX XX XX XX XX XX XX XX ...
│  │  │  │  └─ IMU data starts here (offset 4)
│  │  │  └──── Flags/status
│  │  └─────── Header byte 2 (0xbf)
│  └────────── Header byte 1 (0x40)
└───────────── Header byte 0 (0x00)
```

### IMU Data Scaling
```c
// Accelerometer (±4g range assumed)
float accel_g = raw_value * 4.0f / 32768.0f;

// Gyroscope (±1000°/s range assumed)
float gyro_dps = raw_value * 1000.0f / 32768.0f;

// Magnetometer (±4900μT range)
float mag_ut = raw_value * 0.15f;  // 0.15μT/LSB
```

## Important Implementation Notes

### 1. Interface Selection (Critical!)
```
✅ USE THESE INTERFACES:
- Interface 0: Audio Control (works)
- Interface 1: Audio Streaming (works)
- Interface 2: HID (works)

❌ NEVER USE:
- Interface 3: Vendor (causes USB disconnect)
```

### 2. Timing Considerations
```c
// Add delays to prevent USB crashes
usleep(20000);  // 20ms between commands

// For 200Hz streaming:
while (running) {
    read_sensors();
    usleep(5000);  // 5ms = 200Hz
}
```

### 3. Error Handling
```c
if (result < 0) {
    if (errno == ETIMEDOUT) {
        // Normal timeout, retry
    } else if (errno == ENODEV) {
        // Device disconnected, re-enumerate
    } else if (errno == EPIPE) {
        // USB stall, reset needed
    }
}
```

## Known Working Commands

| Command | Interface | Response | Description |
|---------|-----------|----------|-------------|
| 0x01 | 0,1,2 | 64 bytes | Primary telemetry (IMU + sensors) |
| 0x02 | 0,1,2 | 64 bytes | Secondary telemetry (same format) |

## Unexplored Commands (Community TODO)

### Display Control (Expected 0x10-0x1F)
- Brightness adjustment
- IPD control
- AR overlay modes

### Configuration (Expected 0x20-0x2F)
- Sensor calibration
- Sampling rate control
- Power modes

### Advanced Features (Expected 0x30-0x3F)
- Camera enable/disable
- SLAM activation
- Hand tracking mode

## Building AR Applications

### 1. Basic Head Tracking
```java
// Use quaternion from telemetry or calculate from IMU
Quaternion orientation = calculateOrientation(accel, gyro, mag);
renderScene(orientation);
```

### 2. Compass Heading
```java
float heading = Math.atan2(magY, magX) * 180 / Math.PI;
```

### 3. Motion Detection
```java
float motion = Math.sqrt(gyroX*gyroX + gyroY*gyroY + gyroZ*gyroZ);
if (motion > threshold) {
    // User is moving head
}
```

## Troubleshooting

### Device Keeps Disconnecting
- Don't use Interface 3
- Add delays between commands
- Reduce polling frequency
- Check power consumption

### No Data Returned
- Verify device permissions
- Check interface number (use 0, not 3)
- Ensure correct command (0x01 or 0x02)

### Data Looks Wrong
- Check byte order (little-endian)
- Verify scaling factors
- Account for sensor mounting orientation

## Community Resources

- **GitHub**: https://github.com/xelsed/rokidmaxwmdapi
- **Protocol Docs**: See ROKID_MAX2_COMPREHENSIVE_SUMMARY.md
- **Tools**: See /tools directory for working examples

## Contributing

Help complete the remaining 25%:
1. Test commands 0x03-0xFF
2. Document new discoveries
3. Share working code examples
4. Report USB stability improvements

Together we can unlock the full potential of this hidden AR powerhouse!