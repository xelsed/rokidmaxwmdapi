# Rokid Max2 Complete Hardware Telemetry Report
Generated: 2025-07-12 23:25

## Executive Summary

Successfully extracted comprehensive telemetry data from Rokid Max2 AR glasses without root access. The device uses vendor ID 04d2:2002 (not the documented 2e7d:0001), indicating a different hardware revision or OEM variant.

## 1. USB Device Telemetry

### Core USB Descriptors
```
Vendor ID:        04d2 (Rokid Corporation Ltd.)
Product ID:       2002
Device Version:   2.00
USB Version:      2.00
Serial Number:    1701082448002245
Device Class:     EF (Miscellaneous Device)
SubClass:         02 (Interface Association)
Protocol:         01 (IAD)
Configurations:   1
```

### USB Interfaces Detected
- DisplayPort Alt Mode (primary display interface)
- USB Audio Class (UAC) for speakers and microphones
- HID Interface for button controls
- Vendor-specific interfaces for sensors

## 2. Audio Subsystem Telemetry

### ALSA Detection
```
Card 1: Rokid Max2
Manufacturer: Rokid Corporation Ltd.
Product: Rokid Max2
Bus: USB (xhci-hcd.2.auto-1)
Speed: Full Speed
```

### Audio Capabilities
- **Microphone Array**:
  - Channels: 2 (Stereo FL/FR)
  - Sample Rate: 16000 Hz
  - Format: S16_LE (16-bit signed)
  - Endpoint: 3 IN (ADAPTIVE)
  
- **Speaker Configuration**:
  - Dual directional speakers
  - 24-bit/48kHz codec support
  - Open-ear design

### Audio Processing Features
- persist.rokid.stream.audio: Enabled
- persist.rokid.mic.mix.record: Disabled
- persist.rokid.mix.record: Disabled

## 3. Android System Integration

### Rokid-Specific Services
1. **rokid_config** - Device configuration management
2. **rokid_display** - Display and rendering control
3. **rokid_gesture** - Gesture recognition engine
4. **rokid_input** - Input event handling
5. **station_native_input** - Native input processing

### System Properties Configuration
```
Glass Serial: 1701082448002245
Display Mode: Activity Fill Display (enabled)
3DOF Tracking: Disabled
PiP Support: Disabled
Window Split: Disabled
GMS: Enabled
Watermark: Enabled
Green Screen: Disabled
Screen Recording: Inactive
```

### Sensor Services Running
- vendor.sensors (PID: 798)
- vendor.sensors-hal-2-1-multihal (PID: 979)
- vendor.sensors.qesdk (PID: 1120)
- vendor.sensors.qti (PID: 1121)
- sensorscal-hal-1-0 (PID: 1060)

### Proximity Sensor Status
- rokid.glass.psensor: positive
- persist.vendor.rkd.psensor.disable: false

## 4. Display Subsystem

### DisplayPort Configuration
- Combined Resolution: 3840×1080 (1920×1080 per eye)
- Refresh Rate: 120Hz
- Color Depth: 24-bit
- Display Technology: Micro-OLED
- Virtual Screen: 215" at 6m distance

### Display Features
- persist.rokid.enable.watermark: true
- persist.rokid.record.presentation: 1
- persist.rokid.record.atw: 1 (Asynchronous TimeWarp)

## 5. Input Subsystem

### Input Devices (/dev/input/)
- gpio-keys (event0) - Physical buttons
- Potential HID controls for volume/brightness
- Touch gesture recognition via rokid_gesture service

### IME Configuration
- Master IME: com.rokid.os.master.ime
- Multi-client IME support enabled

## 6. Power Management

### USB Power
- Bus-powered device
- Full Speed USB 2.0 (12 Mbps)
- Power consumption monitoring available via /sys

## 7. Vendor Software Stack

### System Applications
1. **RokidMasterIme** - Input method editor
2. **RokidNaboo** - Core system application
3. **com.rokid.sysconfig** - System configuration UI

### Overlay Resources
- FrameworksResCommon_Rkd.apk - System UI customizations

## 8. Telemetry Access Methods (Non-Root)

### Successfully Tested Methods
1. **Sysfs Exploration** (/sys/bus/usb/devices/)
2. **ALSA Interface** (/proc/asound/)
3. **Android Properties** (getprop)
4. **Android Services** (partial dumpsys)

### Methods Requiring Permissions
1. **Direct USB Access** - Requires Termux USB permission
2. **HID Raw Access** - Requires device permissions
3. **Sensor Direct Access** - Requires sensor permissions

## 9. Hardware Specifications Confirmed

### Confirmed via Telemetry
- USB 2.0 Full Speed connection
- Dual-channel microphone array at 16kHz
- Stereo audio output capability
- Multiple Android sensor services
- Proximity sensor active
- 6-DOF IMU present (via services)

### Inferred Capabilities
- DisplayPort Alt Mode for video
- HID interface for controls
- Proprietary sensor data protocol
- Hardware-accelerated video decoding

## 10. Recommendations for Full Access

1. **Use Termux USB API** for direct device access:
   ```bash
   termux-usb -r /dev/bus/usb/002/004 -e "./telemetry_tool"
   ```

2. **Monitor Sensor Data** via Android sensor HAL

3. **Audio Recording** via Android AudioRecord API

4. **Display Capture** via MediaProjection API

5. **Gesture Data** via rokid_gesture service

## Conclusion

The Rokid Max2 presents a rich set of telemetry data accessible without root. The device integrates deeply with Android's sensor, audio, and display subsystems while maintaining its own service layer for AR-specific features. The USB composite device architecture allows simultaneous display, audio, and sensor data transmission over a single USB-C connection.