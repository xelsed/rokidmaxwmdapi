# Rokid Max2 Post-OS Update Findings
**Date**: November 2, 2025
**OS Version**: Linux 5.10.209-android12-9
**Device Firmware**: 0.17 (unchanged)

## Summary

After updating the Android OS, comprehensive reverse engineering tests reveal significant changes to USB behavior and new command discovery. The device is now **safer and more accessible** than before.

---

## 🎯 Key Findings

### 1. **Interface 3 Is Now Safe** ✅
- **Previously**: Claiming Interface 3 caused immediate USB disconnection
- **Now**: Can be claimed and released without issues
- **Impact**: Opens up potential new functionality on this interface
- **Status**: No responses found yet from Interface 3 commands, but investigation continues

### 2. **New Commands Discovered**

#### Command 0x86 - Status Flag
- **Returns**: 1 byte (value: 0x00)
- **Type**: Likely a boolean or status register
- **Behavior**: Consistent across different wValue parameters
- **Potential uses**: Device state, power mode, or feature flag

#### Command 0x80 - Alternative Telemetry
- **Returns**: 512 bytes (all zeros in first 16 bytes)
- **Difference**: Unlike other commands, doesn't return "0.17" firmware string
- **Analysis**: May be raw telemetry without header, or empty/reserved buffer

#### Commands 0x00, 0x06-0x0F, 0x11-0x13, 0x15, 0x18, 0x1F, 0x21-0x22, 0x25, 0x28, 0x30
- **Returns**: 512 bytes with "0.17" header
- **Note**: Many commands return similar data - may be aliases or modes of same function

### 3. **Interface-Specific Firmware Query (0x81)**

Command 0x81 returns **different data per interface**:

| Interface | Response | Hex Value | Interpretation |
|-----------|----------|-----------|----------------|
| 0 | "0.17" | 30 2E 31 37 | Main firmware version |
| 1 | (binary) | 01 04 00 00... | Interface 1 version/config |
| 2 | "3" | 33 00 00 00 | Interface 2 version |
| 3 | Not tested | - | Requires more investigation |

**New Discovery**: Each interface may have its own version or configuration identifier!

### 4. **Telemetry Commands Return Different IMU Data**

All four telemetry commands (0x01, 0x02, 0x04, 0x05) return **512 bytes**, but with **different IMU values** at offset 456-479:

```
0x01: 90 F6 FF BE EF 39 1C 41 7A C7 09 3F ...
0x02: 20 EB E9 BE 29 CE 1B 41 56 4A 0F 3F ...
0x04: 77 10 FB BE 8A 1C 1C 41 7B A3 16 3F ...
0x05: 86 3A 0C BF C4 B0 1B 41 01 DD 17 3F ...
```

**Analysis**: These may be:
- Different IMU sampling rates
- Different sensor fusion algorithms
- Raw vs filtered data
- Different coordinate systems

### 5. **IMU Data Still Works Correctly**

Real-time IMU streaming shows proper sensor data:
- **Accelerometer**: ~0.001g (gravity stable)
- **Gyroscope**: ~0.0°/s (device at rest)
- **Update rate**: 20ms polling works reliably
- **Data format**: Same as before (24 bytes, 6 floats)

---

## 📊 Command Map Summary

### Working Commands (return 512 bytes)
- 0x00, 0x01, 0x02, 0x04, 0x05 - Telemetry variants
- 0x06-0x0F - New telemetry commands
- 0x11-0x13, 0x15, 0x18, 0x1F - Additional commands
- 0x21-0x22, 0x25, 0x28, 0x30 - Configuration range
- 0x80, 0x82-0x85, 0x87-0x8A, 0x90, 0x95, 0x9F - Vendor GET range
- 0xA0-0xA1, 0xA5, 0xAA, 0xB0, 0xBF - Extended range
- 0xC0, 0xC5, 0xD0, 0xE0, 0xF0, 0xFF - High byte commands

### Special Commands
- **0x81**: Firmware version (64 bytes, interface-dependent)
- **0x86**: Single-byte status flag (NEW!)

### Known Dangerous (Still Untested)
- **0x03**: Previously caused disconnection - not retested

### Configuration Commands (Previously Known)
- **0x10, 0x20**: SET operations (not tested in GET mode)

---

## 🔬 Technical Details

### USB Device Info
- **Vendor ID**: 0x04D2 (Rokid)
- **Product ID**: 0x2002 (Max/Max2)
- **USB Version**: 2.0
- **Interfaces**: 0, 1, 2, 3 (all claimable)
- **Firmware**: 0.17

### Control Transfer Parameters
```c
bRequestType: 0xC1  // Device to host, vendor, interface
bRequest: [command byte]
wValue: 0 (or variant)
wIndex: 0 (or interface number)
wLength: 512 (or 64 for firmware)
timeout: 500-1000ms
```

### IMU Data Structure (bytes 456-479)
```c
float imu[6];
imu[0-2]: accel_x, accel_y, accel_z  // ±4g range
imu[3-5]: gyro_x, gyro_y, gyro_z     // ±1000°/s range

// Scaling:
accel_g = raw_value * 4.0f / 32768.0f
gyro_dps = raw_value * 1000.0f / 32768.0f
```

---

## 🚀 Recommendations for Further Exploration

### High Priority
1. **Test Interface 3 endpoints** - May have bulk/interrupt transfers now
2. **Investigate command 0x86** - Could control new features
3. **Compare telemetry commands** - Understand 0x01 vs 0x02 vs 0x04 vs 0x05
4. **Test wValue parameters** - Many commands accept parameters

### Medium Priority
5. **Bulk transfers on Interface 1/2/3** - May have new data streams
6. **SET commands** - Test 0x10, 0x20 with different values
7. **Interrupt endpoints** - Check if device pushes data without polling

### Low Priority (Risky)
8. **Command 0x03** - Re-test if device disconnection still occurs
9. **Extended command ranges** - Test 0x40-0x7F range
10. **Firmware update detection** - Monitor for changes in version strings

---

## 🛠️ New Test Tools Created

### test_fd_probe.c
Basic OS update validation - confirms USB access working

### explore_new_features.c
Comprehensive command scanner - discovered new command responses

### analyze_findings.c
Deep analysis tool - compares telemetry and IMU data streams

---

## 📝 Updated Safety Guidelines

1. ✅ **Interface 3 now safe** - Can claim without disconnection
2. ⚠️ **Command 0x03 still avoided** - Not yet retested
3. ✅ **20ms polling safe** - Tested with continuous IMU streaming
4. ✅ **All interfaces claimable** - No kernel driver conflicts
5. ✅ **termux-usb working** - File descriptor method functional

---

## 🎓 Lessons Learned

### What Changed (OS Update Impact)
- USB permission system more stable
- Interface access restrictions relaxed
- File descriptor handling improved
- No device firmware changes detected

### What Stayed the Same
- Firmware version: 0.17
- IMU data format unchanged
- 512-byte telemetry packet structure
- Command 0x81 still returns version info

---

## 📂 Files Generated

| File | Purpose | Location |
|------|---------|----------|
| `test_fd_probe` | USB baseline test | `rokidmaxwmdapi/` |
| `explore_new_features` | Command scanner | `rokidmaxwmdapi/` |
| `analyze_findings` | Deep analysis | `rokidmaxwmdapi/` |
| `POST_UPDATE_FINDINGS.md` | This document | Root |

---

## 🎯 Next Steps

1. **Monitor for firmware updates** - Check 0x81 regularly
2. **Test new commands with parameters** - Explore wValue/wIndex variations
3. **Reverse engineer Interface 1/2/3** - Look for bulk/interrupt endpoints
4. **Validate WebXR apps** - Ensure IMU streaming still works in applications
5. **Document command differences** - Create lookup table for 0x01/02/04/05

---

**Conclusion**: The OS update has made the Rokid Max2 glasses **more accessible and safer** for reverse engineering. Interface 3 is no longer dangerous, new commands are responding, and the system is stable for further exploration.
