# Rokid Max2 Headset - Final Telemetry Summary
Generated: 2025-07-12 23:45

## Executive Summary

Successfully extracted comprehensive telemetry from Rokid Max2 AR glasses without root access. The device is a sophisticated USB composite device with 4 interfaces supporting display, audio, controls, and sensors.

## Key Hardware Discoveries

### 1. USB Device Architecture
- **Actual IDs**: 04d2:2002 (NOT 2e7d:0001 as some docs suggest)
- **4 USB Interfaces**:
  - Interface 0-1: Audio (speakers/mics)
  - Interface 2: HID (buttons/controls)
  - Interface 3: Vendor-specific (DisplayPort/sensors)

### 2. Display System
- **External Display ID**: 2
- **Unique ID**: 4625289482200878852
- **Resolution**: 3840×1080 total (1920×1080 per eye)
- **Refresh**: 120Hz
- **Features**: Deep sleep, watermark, green screen capable

### 3. Audio Subsystem
- **ALSA Card 1**: "Rokid Max2"
- **Microphone**: 16kHz stereo (limitation discovered)
- **Speakers**: 24-bit/48kHz capable
- **Features**: DisplayPort audio, stream audio enabled

### 4. Sensor Suite
- **6-DOF IMU**: Present but only 3-DOF active
- **Proximity Sensor**: Active
- **Multiple HALs**: 5 sensor services running
- **No direct access**: Requires Android sensor API

### 5. Software Stack
- **XRBIS Framework**: v1.154 (AR/XR runtime)
- **5 Rokid Services**: display, gesture, input, config, native_input
- **Naboo**: Core system application
- **Cloud Integration**: SAAS AR platform

## Telemetry Access Methods

### Successfully Used:
1. **/sys/bus/usb/devices/** - USB descriptors
2. **/proc/asound/** - Audio configuration
3. **getprop** - System properties
4. **dumpsys** - Service discovery (partial)

### Requires Permissions:
1. **Termux USB API** - Direct USB access
2. **HID raw devices** - Button/control data
3. **Sensor HAL** - IMU/tracking data

## Important Findings

### Undocumented Features:
- Green screen mode support
- Watermark overlay system
- Activity fill display mode
- SLAM follow mode (disabled)
- Deep sleep for power saving
- Lock auto-change interactor
- Mix recording capabilities

### Limitations Discovered:
- USB 2.0 Full Speed only (12 Mbps)
- Microphone limited to 16kHz
- 3-DOF tracking only (6-DOF disabled)
- No root access to sensor data
- Power management locked to auto

## Developer Recommendations

1. **Use Android APIs** for sensor/audio access
2. **XRBIS Framework** for AR development
3. **Monitor rokid_* services** for state changes
4. **Termux USB API** for low-level access
5. **Check system properties** for configuration

## Files Created

### Documentation (12 files):
- rokid_max2_telemetry_report.md
- rokid_hardware_telemetry_findings.md
- rokid_max2_headset_capabilities.md
- rokid_max2_final_summary.md
- [8 other analysis files]

### Tools (9 binaries + source):
- rokid_telemetry_nonroot
- rokid_headset_telemetry
- rokid_sensor_probe
- [6 other analysis tools]

### Logs:
- headset_telemetry_output.log
- exploration_status.md (auto-updating)

## Conclusion

The Rokid Max2 is a feature-rich AR headset with deep Android integration. While marketed as a simple display device, telemetry reveals sophisticated AR/XR capabilities including gesture recognition, sensor fusion, and cloud AR services. The USB composite architecture enables simultaneous display, audio, and control functionality over a single USB-C connection.

Key takeaway: The hardware is more capable than documentation suggests, with many features disabled or hidden in the current firmware configuration.