# Rokid Max2 Specification vs Telemetry Findings Comparison

## Executive Summary

This document compares the official Rokid Max2 specification with actual telemetry findings from hardware analysis. Several significant discrepancies and new discoveries were identified.

## Major Discrepancies

### 1. USB Vendor and Product IDs
**CRITICAL DIFFERENCE**
- **Specification**: Vendor ID: 0x04D2, Product ID: 0x2002
- **Telemetry Finding**: Vendor ID: 0x04D2, Product ID: 0x2002 ✓
- **Additional Finding**: Documentation elsewhere referenced 0x2E7D:0x0001 (incorrect)
- **Impact**: The spec correctly identifies the USB IDs, but other documentation may be misleading

### 2. Serial Number Format
**NEW DISCOVERY**
- **Specification**: Not mentioned
- **Telemetry Finding**: 16-digit format (e.g., 1701082448002245)
- **Impact**: Useful for device identification and tracking

### 3. USB Device Class
**ADDITIONAL DETAIL**
- **Specification**: Mentions USB interfaces but not device class
- **Telemetry Finding**: Device Class EF/02/01 (Miscellaneous/Interface Association)
- **Impact**: Confirms composite device architecture

## New Discoveries Not in Specification

### 1. Android System Services
The telemetry revealed several Rokid-specific system services not documented:
- **rokid_config** - Configuration management
- **rokid_display** - Display management  
- **rokid_gesture** - Gesture recognition
- **rokid_input** - Input handling
- **station_native_input** - Native input layer

### 2. System Properties and Features
Discovered via getprop that weren't in the spec:
- **3DOF Follow SLAM**: Configurable (persist.rokid.3dof.followslam)
- **Activity Fill Display**: Enabled by default
- **PiP Support**: Currently disabled
- **Window Split**: Disabled
- **Green Screen Mode**: Available but disabled
- **Watermark Feature**: Enabled
- **Audio Streaming**: Enabled

### 3. Audio Configuration Details
**More specific than spec**:
- **Microphone Sample Rate**: 16kHz (spec said 16-bit/16kHz for input)
- **Format**: S16_LE confirmed
- **USB Audio Card**: Registered as Card 1 "Rokid Max2"
- **Endpoint**: 3 IN (ADAPTIVE mode)

### 4. Additional Software Components
Not mentioned in spec:
- **RokidMasterIme** - Input method editor
- **RokidNaboo** - Core system application
- **com.rokid.sysconfig** - System configuration app

### 5. USB Power Management
**NEW DISCOVERY**
- USB device shows power state information in sysfs
- Not documented in specification

## Confirmed Specifications

### 1. Hardware IDs
- Vendor and Product IDs match specification
- Manufacturer string confirmed as "Rokid Corporation Ltd."
- Product name confirmed as "Rokid Max2"

### 2. USB Version
- USB 2.0 as specified
- Device version 0200 (v2.00)

### 3. Sensor Availability
- 34 sensors confirmed available through Android
- ICM4x6xx IMU series confirmed
- AK0991x magnetometer series confirmed

### 4. Audio Capabilities
- 24-bit/48kHz codec support confirmed (output)
- Dual microphone array confirmed
- USB Audio Class compliance verified

## Undocumented Capabilities

### 1. Configuration Persistence
The telemetry revealed extensive configuration options via Android properties:
- Display settings persistence
- SLAM configuration options
- Audio routing preferences
- Screen recording capabilities

### 2. Google Mobile Services
- GMS is enabled on the device
- Not mentioned in technical specification

### 3. Development Features
- Screen recording state tracking
- Watermark capability for development
- Green screen mode for content creation

## Missing from Telemetry

### 1. DisplayPort Details
- Specification mentions DisplayPort 1.4
- Telemetry couldn't directly verify DP version without root

### 2. Exact Display Resolution
- Spec: 3840×1200 actual EDID resolution
- Telemetry: Couldn't read EDID without proper permissions

### 3. Proprietary Protocol Details
- Interface 3 vendor-specific protocol not accessible
- Would require reverse engineering with proper USB access

## Recommendations

### 1. Documentation Updates
The specification should be updated to include:
- Serial number format
- System services list
- Configuration properties
- USB device class information

### 2. Developer Guide Additions
Add sections covering:
- Rokid-specific Android services
- System property configuration
- Audio endpoint details
- Development features (watermark, green screen)

### 3. Further Investigation Needed
- USB Interface 3 vendor protocol with proper permissions
- DisplayPort EDID data capture
- Full HID report descriptor analysis
- Gesture service API documentation

## Conclusion

The telemetry findings largely confirm the hardware specifications while revealing significant additional software capabilities and system integration details not documented in the original specification. The most critical finding is that the USB IDs in the main spec are correct (0x04D2:0x2002), though other documentation may contain errors. The device includes more features and configuration options than initially documented, particularly around Android system integration and development capabilities.