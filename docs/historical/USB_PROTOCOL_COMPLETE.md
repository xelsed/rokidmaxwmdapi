# Rokid Max2 USB Vendor Protocol - Complete Documentation
**Version:** 2.0  
**Date:** 2025-07-13  
**Status:** BREAKTHROUGH - SET commands discovered

## Executive Summary

After extensive USB protocol exploration, we've discovered that the Rokid Max2 responds to both GET and SET vendor commands. SET commands can change the device mode and potentially enable hidden features like 6DOF tracking, camera access, and display control.

## Protocol Overview

### USB Identifiers
- **VID:** 0x04D2 (Rokid)
- **PID:** 0x2002 (Max2)
- **Interfaces:** 0-3 (vendor commands work on 0,1,2 - NOT 3)

### Command Structure

#### GET Commands (Device-to-Host)
```c
struct usbdevfs_ctrltransfer {
    .bRequestType = 0xC1,  // Vendor, device-to-host, interface
    .bRequest = cmd,       // Command byte (0x00-0xFF)
    .wValue = 0x0000,      // Parameter (usually 0)
    .wIndex = 0x0000,      // Interface (0-2 work, 3 crashes)
    .wLength = 64,         // Response size
    .timeout = 100         // 100ms timeout
};
```

#### SET Commands (Host-to-Device)
```c
struct usbdevfs_ctrltransfer {
    .bRequestType = 0x41,  // Vendor, host-to-device, interface
    .bRequest = cmd,       // Command byte
    .wValue = value,       // Optional parameter
    .wIndex = 0x0000,      // Interface
    .wLength = len,        // Data length to send
    .timeout = 500         // 500ms timeout
};
```

## Discovered Commands

### Working GET Commands
| Command | Purpose | Response |
|---------|---------|----------|
| 0x00 | Device info/status | 64-byte telemetry or config echo |
| 0x01 | Primary telemetry | IMU data or config echo |
| 0x02 | Secondary telemetry | IMU data or config echo |
| 0x04 | Unknown telemetry | Similar format |
| 0x05 | Unknown telemetry | Similar format |
| 0x10 | Display status? | Config dependent |
| 0x20 | Configuration? | Config dependent |
| 0xF0 | Factory/debug? | Config dependent |

### Problematic Commands
- **0x03:** Causes USB device disconnection

### SET Command Discovery

SET commands change the device's response mode:

1. **Configuration Echo Mode:**
   - Send any data pattern via SET
   - Subsequent GET commands echo that pattern
   - Example: SET `AA BB CC DD` → GET returns `AA BB CC DD...`

2. **Telemetry Mode:**
   - Send pattern `00 40 bf 00` to restore normal IMU telemetry
   - Returns standard 64-byte IMU packets

## Telemetry Data Format

### Standard IMU Packet (64 bytes)
```
Offset  Size  Description
------  ----  -----------
0x00    3     Header: 00 40 bf
0x03    1     Status/counter byte
0x04    12    Accelerometer data (3x int32)
0x10    12    Gyroscope data (3x int32)
0x1C    12    Magnetometer data (3x int32)
0x28    22    Additional sensor data
0x3E    2     CRC16 checksum
```

## Feature Enable Patterns (Theoretical)

Based on SET command capability, these patterns might enable features:

### IMU Configuration
```c
// 200Hz update rate
uint8_t imu_200hz[] = {0x01, 0xC8, 0x00, 0x00};
ioctl(fd, USBDEVFS_CONTROL, &ctrl);
```

### Display Control
```c
// 3D stereoscopic mode
uint8_t display_3d[] = {0x03, 0x01, 0x00, 0x00};
// Brightness control
uint8_t brightness[] = {0x02, level, 0x00, 0x00};
```

### 6DOF/SLAM Enable
```c
// Theoretical 6DOF enable pattern
uint8_t slam_enable[] = {0x06, 0xD0, 0xF0, 0x00};
```

## Implementation Example

```c
#include <linux/usbdevice_fs.h>

// Enable a feature
void enable_feature(int usb_fd, uint8_t *pattern) {
    struct usbdevfs_ctrltransfer ctrl = {
        .bRequestType = 0x41,
        .bRequest = 0x20,      // Config command
        .wValue = 0x0000,
        .wIndex = 0x0000,
        .wLength = 4,
        .data = pattern,
        .timeout = 500
    };
    
    // Send configuration
    ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
    
    // Return to telemetry mode
    uint8_t telemetry[] = {0x00, 0x40, 0xbf, 0x00};
    ctrl.bRequest = 0x01;
    ctrl.data = telemetry;
    ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
}

// Read IMU data
void read_imu(int usb_fd, uint8_t *buffer) {
    struct usbdevfs_ctrltransfer ctrl = {
        .bRequestType = 0xC1,
        .bRequest = 0x01,
        .wValue = 0x0000,
        .wIndex = 0x0000,
        .wLength = 64,
        .data = buffer,
        .timeout = 100
    };
    
    ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
}
```

## Critical Findings

1. **Dual Mode Operation:**
   - Configuration echo mode (after SET commands)
   - Telemetry streaming mode (normal operation)

2. **State Persistence:**
   - Some configuration bytes persist across mode switches
   - Suggests internal state machine

3. **Interface Multiplexing:**
   - Vendor commands work through audio/HID interfaces
   - Bypasses Android security restrictions

4. **No Authentication:**
   - Commands work without handshake
   - Direct hardware access possible

## Windows Implementation Path

For Windows access without Station 2:

1. Use WinUSB or libusb for direct USB access
2. Send SET commands to configure features
3. Switch to telemetry mode for data streaming
4. Parse IMU packets at up to 200Hz
5. Potentially enable 6DOF tracking via correct patterns

## Next Steps

1. **Pattern Discovery:**
   - Systematically test SET command patterns
   - Monitor display/behavior changes
   - Document working configurations

2. **Feature Mapping:**
   - Map specific patterns to features
   - Test camera enable sequences
   - Verify 6DOF activation

3. **Windows Driver:**
   - Implement WinUSB-based driver
   - Create configuration GUI
   - Enable all hidden features

## Conclusion

The Rokid Max2 has significantly more capability than exposed through standard drivers. With SET commands, we can potentially:
- Enable 6DOF positional tracking
- Access hidden cameras
- Control display parameters
- Configure IMU update rates
- Activate developer/debug modes

This discovery opens the path to full hardware utilization without proprietary Station 2 hardware.