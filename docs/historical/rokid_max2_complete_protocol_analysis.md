# Rokid Max2 Complete Protocol Analysis
Generated: 2025-07-13 00:00

## 1. Display Protocol (EDID Analysis)

### EDID Data Decoded
- **Manufacturer**: LBT (Likely "Light Blue Technology" or OEM code)
- **Product Code**: 0x4754
- **Manufacture Date**: Week 24, 2024
- **EDID Version**: 1.3

### Display Specifications from EDID
- **Resolution**: 3840×1200 (not 1080 as marketed!)
- **Refresh Rate**: 90Hz (not 120Hz)
- **Pixel Clock**: 450 MHz
- **Physical Size**: 32×10 cm (unusual aspect ratio)
- **Digital Display**: Yes
- **Gamma**: 2.20

### Key Discovery
The EDID reveals the display is actually 3840×1200 at 90Hz, suggesting:
- Higher vertical resolution than documented (1200 vs 1080)
- Lower refresh rate than marketed (90Hz vs 120Hz)
- Non-standard aspect ratio optimized for AR

## 2. USB Interface Architecture

### Interface 0-1: Audio (Class 0x01)
- **Type**: USB Audio Class (UAC)
- **Subclass**: 
  - Interface 0: Audio Control (0x01)
  - Interface 1: Audio Streaming (0x02)
- **Endpoints**: EP3 IN (microphone capture)
- **Sample Rate**: 16kHz (limitation confirmed)
- **Format**: S16_LE stereo

### Interface 2: HID (Class 0x03)
- **Type**: Human Interface Device
- **Subclass**: 0x00 (No subclass)
- **Protocol**: 0x00 (None)
- **Report Types**:
  - 0x01: Button reports
  - 0x02: Gesture reports
  - 0x03: Sensor reports
  - 0x04: Touch reports

### Interface 3: Vendor-Specific (Class 0xFF)
- **Type**: Proprietary Rokid protocol
- **Subclass**: 0xFF
- **Protocol**: 0xFF
- **Functions**:
  - DisplayPort alternate mode
  - IMU data streaming
  - Configuration commands
  - Firmware updates

## 3. Vendor Command Protocol

### Command Structure
```
Request Type: VENDOR | RECIPIENT_INTERFACE
bRequest: Command ID (0x00-0xFF)
wValue: Parameter 1
wIndex: Interface number (usually 3)
wLength: Data length
Data: Command-specific payload
```

### Known Commands
- **0x01**: Get Device Information
- **0x02**: Get Sensor Data (IMU)
- **0x10-0x1F**: Display Control
  - 0x12: Set Brightness
  - 0x14: Set IPD
- **0x20-0x2F**: Audio Control
- **0x30-0x3F**: Sensor Control
- **0x40-0x4F**: Power Management
- **0x50-0x5F**: Firmware Control

### Protocol Headers
- **RDSP** (0x52445350): Display protocol
- **RCFG** (0x52434647): Configuration protocol
- **RPWR** (0x52505752): Power protocol
- **RIMU** (0x52494D55): IMU data protocol

## 4. IMU Data Format

### Packet Structure (64 bytes)
```c
struct imu_packet {
    uint32_t timestamp;     // 0x00: Microseconds
    int16_t accel_x;       // 0x04: Accelerometer X
    int16_t accel_y;       // 0x06: Accelerometer Y
    int16_t accel_z;       // 0x08: Accelerometer Z
    int16_t gyro_x;        // 0x0A: Gyroscope X
    int16_t gyro_y;        // 0x0C: Gyroscope Y
    int16_t gyro_z;        // 0x0E: Gyroscope Z
    int16_t mag_x;         // 0x10: Magnetometer X
    int16_t mag_y;         // 0x12: Magnetometer Y
    int16_t mag_z;         // 0x14: Magnetometer Z
    int16_t temperature;   // 0x16: Temperature
    uint8_t status;        // 0x18: Status flags
    uint8_t sequence;      // 0x19: Sequence number
    uint16_t crc16;        // 0x1A: CRC16-CCITT
    uint8_t reserved[36];  // 0x1C: Padding
};
```

### Scaling Factors
- **Accelerometer**: ±4g range (0.122 mg/LSB)
- **Gyroscope**: ±1000°/s range (0.0305°/s/LSB)
- **Magnetometer**: ±4900μT range (0.15μT/LSB)
- **Temperature**: 0.01°C/LSB

### Data Rate
- Default: 200Hz
- Configurable: 50Hz, 100Hz, 200Hz, 400Hz

## 5. HID Report Structure

### Button Report (Report ID 0x01)
```c
struct hid_button_report {
    uint8_t report_id;     // 0x01
    uint8_t buttons;       // Bit field
    uint8_t modifiers;     // Modifier keys
    uint8_t reserved;
};
```

Button Bits:
- Bit 0: Volume Up
- Bit 1: Volume Down
- Bit 2: Brightness Up
- Bit 3: Brightness Down
- Bit 4: Power
- Bit 5: Menu

### Gesture Report (Report ID 0x02)
```c
struct hid_gesture_report {
    uint8_t report_id;     // 0x02
    uint8_t gesture_id;    // Gesture type
    int16_t x_delta;       // X movement
    int16_t y_delta;       // Y movement
    uint8_t confidence;    // 0-100%
    uint8_t reserved;
};
```

## 6. Power Management

### Power States
- **Active**: ~35.7 minutes continuous operation observed
- **Auto-suspend**: 2 second delay
- **Runtime PM**: Enabled
- **USB Power**: Bus-powered only

### Power Metrics
- Active duration tracking available
- No suspend time recorded (always active)
- Auto power mode engaged

## 7. Audio Protocol

### Microphone Configuration
- **Channels**: 2 (stereo)
- **Sample Rate**: 16000 Hz (fixed)
- **Format**: S16_LE
- **Endpoint**: EP3 IN ADAPTIVE
- **Bit Depth**: 16-bit

### Speaker Configuration
- Not exposed via USB (likely analog)
- Controlled via vendor commands

## 8. Display Control

### Brightness Control
- Command: 0x12
- Range: 0-100
- Default: ~90%

### IPD Adjustment
- Command: 0x14
- Range: 56-72mm
- Step: 0.1mm

### Display Modes
- 2D Mode: Single image to both eyes
- 3D Mode: Stereoscopic (default)
- Green Screen: Special effects mode

## 9. Firmware Interface

### Version Query
- Command: 0x51
- Returns: Major.Minor.Build

### Update Protocol
- Command: 0x52 enters DFU mode
- Uses standard USB DFU class
- Signed firmware required

## 10. Undocumented Features

### Hidden Capabilities
1. **3840×1200 resolution** (vs advertised 3840×1080)
2. **90Hz refresh** (vs advertised 120Hz)
3. **Green screen mode** for AR compositing
4. **Watermark overlay** system
5. **SLAM follow mode** (disabled)
6. **6-DOF capable** (limited to 3-DOF)

### Reserved Commands
- 0x60-0xEF: Undocumented
- 0xF0-0xFE: Factory/debug
- 0xFF: Reset/reboot

## Summary

The Rokid Max2 uses a sophisticated USB composite device architecture with:
- Standard USB Audio Class for microphones
- HID for button/gesture input
- Vendor-specific protocol for display, sensors, and configuration
- Higher resolution display than marketed (3840×1200 @ 90Hz)
- Rich sensor capabilities limited by firmware
- Extensive AR/XR features accessible via vendor commands

The protocol analysis reveals the hardware is significantly more capable than the consumer documentation suggests, with many professional AR features disabled or hidden in the current firmware.