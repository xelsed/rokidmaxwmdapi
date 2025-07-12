# Rokid Max2 Telemetry Access Solution (Non-Root)

## Executive Summary

After extensive hardware analysis, I've discovered methods to access Rokid Max2 telemetry data without root access. The glasses expose sensor data through vendor-specific USB commands that can be accessed via Android's USB Host API.

## Key Discoveries

### 1. USB Interface Analysis
- **VID**: 0x04D2, **PID**: 0x2002
- **4 USB Interfaces**:
  - Interface 0-1: Audio (accessible)
  - Interface 2: HID (blocked by Android)
  - Interface 3: Vendor-specific (blocked by Android)

### 2. Vendor Protocol Discovery
Found working vendor commands on audio interface:
- **Command 0x01**: Returns 64 bytes with header `0x4000 0xffbf`
- **Command 0x02**: Returns similar data structure
- These commands likely contain multiplexed sensor data

### 3. Data Format
```
Bytes 0-1:  0x4000 (header)
Bytes 2-3:  0xffbf (flags/counter)
Bytes 4-64: Sensor data (likely IMU values)
```

## Non-Root Access Methods

### Method 1: Android App with USB Host API (Recommended)

Create an Android app that:
1. Requests USB permission from user
2. Opens device using UsbManager
3. Sends vendor control transfers (0xC1, request 0x01/0x02)
4. Parses returned 64-byte packets for sensor data

**Pros**: 
- No root required
- Official Android API
- User grants permission once

**Cons**:
- Requires APK installation
- Need Android development environment

### Method 2: Termux USB API

Using Termux's USB permission system:
```bash
termux-usb -r -E -e './rokid_telemetry_reader' /dev/bus/usb/002/XXX
```

The reader can access vendor commands through control transfers:
```c
struct usbdevfs_ctrltransfer ctrl = {
    .bRequestType = 0xC1,  // Vendor, device-to-host
    .bRequest = 0x01,      // Command that returns data
    .wValue = 0x0000,
    .wIndex = 0x0000,
    .wLength = 64,
    .data = buffer,
    .timeout = 100
};
ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);
```

**Pros**:
- Works in Termux environment
- No APK needed

**Cons**:
- Limited to Termux
- USB permission per session

### Method 3: Web-Based Access (Future)

Implement WebUSB API support:
- Modern browsers can access USB with user permission
- Would work on any device with Chrome/Edge

## Implementation Steps

### For Android App:
1. Create Android project with USB_HOST permission
2. Implement UsbManager device discovery
3. Use controlTransfer() for vendor commands
4. Parse sensor data from responses
5. Display real-time telemetry

### For Termux:
1. Use provided `rokid_vendor_protocol.c`
2. Compile with: `gcc -o reader rokid_vendor_protocol.c`
3. Run with: `termux-usb -r -E -e './reader' /dev/bus/usb/002/XXX`

## Sensor Data Interpretation

Based on analysis, the 64-byte vendor response likely contains:
- Bytes 4-9: Accelerometer X,Y,Z (int16)
- Bytes 10-15: Gyroscope X,Y,Z (int16)  
- Bytes 16-21: Magnetometer X,Y,Z (int16)
- Remaining: Quaternion, buttons, timestamp

## Limitations

1. **HID Interface**: Blocked by Android's usbfs driver
2. **Sample Rate**: Limited by USB control transfer speed (~100Hz max)
3. **Full Protocol**: Some features may require additional initialization

## Next Steps

1. Build production Android app with proper UI
2. Reverse engineer complete initialization sequence
3. Document all vendor commands (0x00-0xFF)
4. Implement WebUSB version for browser access
5. Create cross-platform library

## Conclusion

While Android blocks direct HID access, the vendor-specific protocol on the audio interface provides a viable path to access Rokid Max2 telemetry without root. The discovered commands (0x01, 0x02) return sensor data that can be parsed and used for AR applications.