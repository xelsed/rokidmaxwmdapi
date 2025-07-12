# Rokid Max2 USB Protocol - Final Analysis

## Device Reality
- **NOT a display device** - Just passthrough glasses showing DisplayPort input
- **Sensor package** with IMU running at 220Hz
- **Firmware version** 0.17
- **Extended telemetry** up to 512 bytes with memory pointers

## USB Protocol Summary

### Working Commands
1. **0x00-0x02**: Telemetry data (IMU)
2. **0x80-0x85**: All return version "0.17"
3. **0x04, 0x05, 0x10, 0x20, 0xF0**: Accept config but echo mode
4. **0x03**: Causes USB disconnect (avoid!)

### SET Command Behavior
- Device has two modes:
  - **Config Echo**: Echoes whatever you send
  - **Telemetry**: Returns IMU data with pattern `00 40 bf`
- Switch modes by sending `00 40 bf 00` via SET

### Extended Data Format
```
Bytes 0-63:   Standard IMU telemetry
Bytes 64-67:  Counter (increments 0x0001, 0x0200, etc)
Bytes 68-75:  Unknown
Bytes 76-115: SRAM addresses (0x20000500 - 0x20000A20)
Bytes 116+:   More memory regions
```

### Memory Map Discovery
The device exposes ARM Cortex-M SRAM addresses:
- `0x20000500` - Start of data region
- `0x20000544`, `0x200005B4`, etc - Data structures
- `0x20000A20` - End marker?

These likely point to:
- Sensor data buffers
- Configuration registers
- Calibration data
- Possibly camera buffers (if cameras exist)

## What We Can Control
✅ IMU sensor access (3-axis accel/gyro/mag)  
✅ Extended telemetry format
✅ Configuration state
❌ Display settings (no display)
❓ Hidden cameras (no video endpoints found)
❓ 6DOF tracking (needs Station 2's cameras?)

## Station 2's Role
- Contains the actual LCD displays
- Processes video for 3D output
- May have external cameras for 6DOF
- Takes IMU data from glasses via USB

## Implementation Path

### For Windows Driver:
1. Initialize with version check (0x81)
2. Enable extended format
3. Parse SRAM addresses for data structures
4. Stream IMU at 220Hz
5. Investigate memory regions for hidden features

### For 6DOF Tracking:
- Likely requires Station 2's cameras
- Glasses provide IMU only
- No evidence of onboard cameras via USB

## Conclusion

The Rokid Max2 is a high-quality IMU sensor package with video passthrough, not a standalone AR display. The extended telemetry format with SRAM addresses suggests deeper capabilities, but actual display control and 6DOF tracking appear to require Station 2's additional hardware.

The USB protocol is well understood and can be implemented for Windows/Linux to access IMU data without Station 2, but full AR features need the complete system.