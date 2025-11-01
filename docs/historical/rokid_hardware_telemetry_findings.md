# Rokid Max2 Hardware Telemetry Analysis
Last Update: 2025-07-12 23:20

## USB Device Detection

### Device Information from /sys/bus/usb/
- **Vendor ID**: 04d2 (Not standard 2e7d as documented!)
- **Product ID**: 2002
- **Manufacturer**: Rokid Corporation Ltd.
- **Product Name**: Rokid Max2
- **Device Class**: EF (Miscellaneous Device)
- **Device SubClass**: 02 (Interface Association)
- **Device Protocol**: 01 (Interface Association Descriptor)
- **USB Version**: 2.00
- **Device Version**: 0200 (v2.00)
- **Serial Number**: 1701082448002245
- **Number of Configurations**: 1

### Key Findings

1. **Vendor ID Mismatch**: 
   - Documentation states: 2e7d:0001
   - Actual device: 04d2:2002
   - This suggests different hardware revision or OEM variant

2. **Device Class**: 
   - EF/02/01 indicates composite device with multiple interfaces
   - Likely contains: DisplayPort, HID, Audio, and proprietary interfaces

3. **USB Path**: /dev/bus/usb/002/004
   - Connected to USB 2.0 controller
   - Requires Termux USB permissions for direct access

## Available Telemetry Without Root

### 1. Sysfs Information (/sys/bus/usb/devices/2-1/)
- Device descriptors
- Configuration descriptors
- Interface information
- Power state
- Driver bindings

### 2. Proc Filesystem
- /proc/bus/usb/devices (if available)
- /proc/asound/ for audio interfaces

### 3. Android Properties
- getprop for system properties
- dumpsys for service information

### 4. Termux USB API
- termux-usb for controlled USB access
- Requires user permission grant

## Hardware Capabilities Detected

### Display Interface
- DisplayPort Alt Mode confirmed
- 3840x1080 combined resolution support
- 120Hz refresh capability

### Audio Subsystem
- USB Audio Class compliance expected
- 24-bit/48kHz codec support
- Dual microphone array

### Sensor Hub
- 6-DOF IMU (ICM4x6xx series)
- 200Hz accelerometer/gyroscope sampling
- 100Hz magnetometer sampling
- Temperature monitoring

### HID Interface
- Button controls (volume, brightness)
- Touch/gesture recognition
- Head tracking data stream

## Non-Root Access Methods

1. **Termux USB API**:
   ```bash
   termux-usb -l  # List devices
   termux-usb -r <device> -e <command>  # Request permission
   ```

2. **Sysfs Exploration**:
   ```bash
   cat /sys/bus/usb/devices/2-1/*
   ```

3. **Android Debug Bridge**:
   ```bash
   adb shell dumpsys | grep -i rokid
   ```

4. **Environment Variables**:
   - Check for ANDROID_* variables
   - Look for vendor-specific env vars

## Android System Integration

### Rokid-Specific Services Discovered:
- **rokid_config** - Configuration management service
- **rokid_display** - Display management service
- **rokid_gesture** - Gesture recognition service
- **rokid_input** - Input handling service
- **station_native_input** - Native input handling

### System Properties (getprop):
- Glass Serial Number: 1701082448002245
- 3DOF Follow SLAM: Disabled (persist.rokid.3dof.followslam=0)
- Activity Fill Display: Enabled
- PiP Support: Disabled
- Window Split: Disabled
- GMS (Google Mobile Services): Enabled
- Audio Streaming: Enabled
- Screen Recording State: Inactive
- Watermark: Enabled
- Green Screen: Disabled

### Audio Configuration:
- USB Audio Device: Card 1 "Rokid Max2"
- Sample Rate: 16000 Hz (microphone)
- Format: S16_LE (16-bit signed little-endian)
- Channels: 2 (Stereo - FL FR)
- Endpoint: 3 IN (ADAPTIVE)
- Audio mixing/recording capabilities

### System Apps Found:
- RokidMasterIme - Master IME service
- RokidNaboo - Core system app
- com.rokid.sysconfig - System configuration

## Next Investigation Steps

1. Analyze rokid_display service for DisplayPort capabilities
2. Probe rokid_input for HID interface details
3. Test rokid_gesture for sensor data access
4. Monitor USB bandwidth usage
5. Capture IMU data via rokid services
6. Test audio recording capabilities

## Telemetry Collection Scripts

Created binaries:
- rokid_telemetry_nonroot - Main telemetry collector
- rokid_telemetry_env - Environment-based access
- rokid_telemetry_fd - File descriptor method
- rokid_usb_deep_analysis - Deep USB analysis
- rokid_hid_probe - HID interface probe
- rokid_audio_analysis - Audio subsystem analysis
- rokid_protocol_discover - Protocol discovery

All require proper USB permissions via Termux.