# Rokid Max2 Android Limitations

## Overview
This document explains why Rokid Max2 glasses have limited functionality on regular Android devices compared to Station 2, based on actual USB interface analysis.

## USB Interface Analysis

### What Android Sees
When connected to Android, the Rokid Max2 exposes:
```
Vendor: 0x04D2 (Rokid Corporation Ltd.)
Product: 0x2002 (Rokid Max2)
Interfaces:
  0: Audio Output (speakers) - WORKS ✓
  1: Audio Input (microphones) - WORKS ✓
  2: HID (sensors, buttons) - BLOCKED ✗
  3: Vendor (control, config) - BLOCKED ✗
```

### Why Features Don't Work

#### 1. **Display Works (No Control)**
- DisplayPort Alt Mode works on any device
- Shows as 3840×1200 external display
- BUT: No brightness, IPD, or mode control
- Control requires Interface 3 (blocked)

#### 2. **No Sensor Access**
- IMU, magnetometer, buttons on Interface 2
- Android claims it with `usbfs` driver
- Does NOT create `/dev/hidraw` device
- Requires root or USB Host API

#### 3. **No AR Features**
- AR mode switching needs Interface 3
- Transparency control blocked
- Spatial tracking unavailable
- OpenXR runtime can't access hardware

#### 4. **Limited Audio**
- Basic stereo output works
- Microphone might work (app-dependent)
- No spatial audio processing
- No custom audio modes

## Station 2 vs Regular Android

| Feature | Regular Android | Station 2 |
|---------|----------------|-----------|
| Display Output | ✓ Works | ✓ Works |
| Display Control | ✗ No | ✓ Full |
| IMU Sensors | ✗ No | ✓ 200Hz |
| Magnetometer | ✗ No | ✓ Yes |
| Button Input | ✗ No | ✓ Yes |
| AR Overlay | ✗ No | ✓ Yes |
| Hand Tracking | ✗ No | ✓ Yes |
| Spatial Audio | ✗ No | ✓ Yes |
| OpenXR | ✗ No | ✓ Yes |

## Technical Reasons

### 1. **Android USB Permission Model**
- System apps only for raw USB access
- User apps need explicit permissions
- HID devices reserved for system
- Vendor interfaces need privileges

### 2. **Missing Drivers**
```
Regular Android:
  Interface 2 → usbfs (generic)
  Interface 3 → usbfs (generic)
  
Station 2:
  Interface 2 → rokid-hid (custom)
  Interface 3 → rokid-control (custom)
```

### 3. **No Standard API**
- Android has no AR glasses standard
- No API for display control
- No API for glasses sensors
- Each vendor needs custom solution

## Workarounds

### For Developers

#### Option 1: USB Host API (Root Not Required)
```java
UsbManager usbManager = (UsbManager) getSystemService(Context.USB_SERVICE);
// Request permission for device
UsbDevice device = findRokidDevice(); // VID: 0x04D2, PID: 0x2002
UsbDeviceConnection connection = usbManager.openDevice(device);

// Claim interfaces
UsbInterface hidInterface = device.getInterface(2);
UsbInterface vendorInterface = device.getInterface(3);
connection.claimInterface(hidInterface, true);
connection.claimInterface(vendorInterface, true);

// Now can send/receive data
```

#### Option 2: Root Access
- Install custom kernel module
- Create /dev/rokid_hid device
- Bypass Android restrictions
- Full hardware access

#### Option 3: Custom ROM
- Modify Android to include drivers
- Add Rokid services
- Enable all features

### For Users

**Without Root:**
- Display only (movies, games)
- Basic audio
- No AR features
- No sensors

**With Root:**
- Potential full access
- Requires technical knowledge
- Voids warranty
- Security risks

## Why Station 2 Exists

Station 2 provides:
1. **Pre-installed drivers** for all interfaces
2. **System permissions** for USB access
3. **Rokid services** (XR, OpenXR, etc.)
4. **Cameras** for 6DOF tracking
5. **Optimized OS** (YodaOS-Master)

## Conclusion

The Rokid Max2 hardware is fully capable, but Android's security model prevents access to advanced features. The glasses contain:
- High-speed IMU sensors
- Magnetometer
- Display control
- AR capabilities

But without proper drivers and permissions, they function only as a basic display. This is an Android limitation, not a hardware limitation.

## Future Possibilities

### Android XR
Google's upcoming Android XR platform may standardize:
- AR glasses communication
- Sensor data access
- Display control APIs
- Spatial computing

### Open Source Drivers
Community could develop:
- Linux kernel modules
- Android HAL implementations
- Open source Station alternative

Until then, Station 2 remains necessary for full functionality.