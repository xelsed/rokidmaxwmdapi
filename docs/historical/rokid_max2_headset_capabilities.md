# Rokid Max2 Headset Hardware Capabilities
Generated: 2025-07-12 23:40

## 1. USB Architecture

### Device Identification
- **Vendor ID**: 0x04D2 (Rokid Corporation Ltd.)
- **Product ID**: 0x2002
- **Serial**: 1701082448002245 (16-digit unique identifier)
- **USB Speed**: Full Speed (12 Mbps)
- **Device Class**: Composite (EF/02/01)

### Interface Mapping
1. **Interface 0-1**: USB Audio Class (UAC)
   - Audio streaming (speakers)
   - Audio capture (microphones)
   - 16kHz stereo microphone array
   - 24-bit/48kHz codec support

2. **Interface 2**: Human Interface Device (HID)
   - Physical button controls
   - Volume up/down
   - Brightness adjustment
   - Gesture inputs

3. **Interface 3**: Vendor-Specific (0xFF)
   - DisplayPort alternate mode
   - IMU sensor data streaming
   - Proprietary control protocol

## 2. Display Subsystem

### DisplayPort Configuration
- **Display ID**: External Display 2
- **Layer Stack ID**: 2
- **Unique Display ID**: 4625289482200878852
- **Resolution**: 3840×1080 (1920×1080 per eye)
- **Refresh Rate**: 120Hz
- **Display Type**: Micro-OLED
- **Deep Sleep**: Enabled for power saving

### Display Features
- Activity Fill Display mode
- Watermark overlay support
- Screen recording capability
- Green screen mode (disabled by default)
- DisplayPort audio enabled
- Hardware-accelerated rendering

## 3. Sensor Hub

### Available Sensors
- **6-DOF IMU**: Present but 3-DOF mode active
- **Proximity Sensor**: Active (positive state)
- **Ambient Light Sensor**: For auto-brightness
- **Temperature Sensor**: For thermal management

### Tracking Capabilities
- 3-DOF rotational tracking (pitch/yaw/roll)
- SLAM follow mode: Disabled
- Sensor calibration service: Running
- Multiple sensor HALs active

## 4. Audio System

### Hardware Configuration
- **ALSA Card**: Card 1 "Rokid Max2"
- **Microphone Array**: 
  - 2 channels (stereo FL/FR)
  - 16kHz sampling rate
  - 16-bit depth (S16_LE)
  - Adaptive endpoint
  
### Audio Features
- Stream audio: Enabled
- Mic mix recording: Disabled
- Boot animation audio: Enabled
- USB audio offload support
- Directional speakers (open-ear)

## 5. Control Interface

### Physical Controls
- GPIO keys (event0)
- Volume up/down buttons
- Brightness control
- Power/wake button

### Gesture Recognition
- rokid_gesture service active
- Touch gesture support
- Head movement detection

## 6. Power Management

### USB Power
- Power Level: Auto
- Runtime Status: Active
- Control Mode: Auto
- Bus-powered device
- Suspend/resume support

### Power Features
- Deep sleep for display
- Thermal management v1
- Auto power state transitions
- Low power mode support

## 7. Software Stack

### Core Services
1. **rokid_display**: Display management
2. **rokid_gesture**: Gesture engine
3. **rokid_input**: Input handling
4. **rokid_config**: Configuration
5. **station_native_input**: Native input

### Frameworks
- **XRBIS**: v1.154 (AR/XR framework)
- **Naboo**: Core system app
- **UXR**: User experience runtime

### System Integration
- Android 13 (TKQ1.231110.001)
- Google Mobile Services enabled
- Custom IME (RokidMasterIme)
- SAAS URL: https://saas-ar.rokid.com

## 8. Developer Access Points

### Without Root
1. USB device info via sysfs
2. ALSA audio interface
3. Android properties (getprop)
4. Partial dumpsys access

### With Permissions
1. Termux USB API for direct access
2. HID raw device access
3. Sensor data streaming
4. Audio recording

## 9. Unique Features

### AR/XR Capabilities
- XRBIS framework for AR apps
- Green screen mode
- Watermark overlay
- Activity fill display
- Lock auto-change interactor

### Cloud Integration
- SAAS AR platform integration
- Third-party cloud package support
- Remote configuration capability

## 10. Hardware Limitations

### Current Constraints
- USB 2.0 Full Speed (12 Mbps)
- 3-DOF tracking only (6-DOF disabled)
- 16kHz microphone limitation
- No direct sensor access without root

### Power Constraints
- Bus-powered only
- Auto power management
- Thermal throttling enabled

## Summary

The Rokid Max2 headset is a sophisticated AR display device with:
- Dual 1920×1080 Micro-OLED displays at 120Hz
- Comprehensive sensor suite (IMU, proximity, ambient light)
- USB composite device architecture
- Deep Android integration with custom services
- AR/XR framework (XRBIS v1.154)
- Cloud-enabled AR capabilities

The headset operates as a USB composite device with distinct interfaces for audio, controls, and display/sensors, making it accessible for developers while maintaining proprietary features through vendor-specific protocols.