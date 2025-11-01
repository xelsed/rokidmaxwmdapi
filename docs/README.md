# Rokid Max2 Documentation Index
**Last Updated**: November 2, 2025

This is the complete documentation repository for the Rokid Max2 AR glasses reverse engineering project.

---

## Quick Start

**New to this project?** Start here:
1. Read [`../CLAUDE.md`](../CLAUDE.md) - Project overview and development guide
2. Read [`discoveries/DEEP_HARDWARE_SCAN_RESULTS.md`](discoveries/DEEP_HARDWARE_SCAN_RESULTS.md) - Complete sensor findings
3. Read [`sensors/SENSOR_HARDWARE_LIST.md`](sensors/SENSOR_HARDWARE_LIST.md) - Current sensor inventory
4. Read [`guides/API_QUICK_REFERENCE.md`](guides/API_QUICK_REFERENCE.md) - API usage guide

---

## Documentation Structure

### 📁 `discoveries/` - Major Findings & Breakthroughs

Latest discoveries and experimental results (November 2025):

- **[DEEP_HARDWARE_SCAN_RESULTS.md](discoveries/DEEP_HARDWARE_SCAN_RESULTS.md)** ⭐ **START HERE**
  - Complete hardware scan of all 512 telemetry bytes
  - Camera hardware confirmation (/dev/video32, /dev/video33)
  - IR proximity sensor confirmation
  - 74 thermal zones analyzed
  - HID stream padding analysis
  - USB vs Android sensor comparison table

- **[COMPLETE_SENSOR_COMPARISON.md](discoveries/COMPLETE_SENSOR_COMPARISON.md)**
  - Historical comparison (July 2025 vs November 2025)
  - Analysis of what we gained vs lost over time
  - Confirms no information was lost

- **[MAGNETOMETER_DISCOVERED.md](discoveries/MAGNETOMETER_DISCOVERED.md)**
  - Discovery of 3-axis magnetometer at bytes 480-491
  - Earth's magnetic field validation (~67 μT)
  - Compass heading calculation

- **[MAJOR_DISCOVERIES.md](discoveries/MAJOR_DISCOVERIES.md)**
  - High-speed IMU stream (1000 Hz via endpoint 0x82)
  - Interface 3 now safe after OS update
  - Complete 9-DOF IMU confirmation

- **[POST_UPDATE_FINDINGS.md](discoveries/POST_UPDATE_FINDINGS.md)**
  - OS update results
  - USB stability improvements
  - New features discovered

### 📁 `sensors/` - Sensor Documentation

Hardware sensor specifications and testing:

- **[SENSOR_HARDWARE_LIST.md](sensors/SENSOR_HARDWARE_LIST.md)**
  - Complete inventory of all sensors
  - 9-DOF IMU details (accel + gyro + mag)
  - Stereo microphone specs
  - Camera hardware specs
  - Byte offsets for all USB-accessible sensors

- **[SENSOR_TESTING_GUIDE.md](sensors/SENSOR_TESTING_GUIDE.md)**
  - Physical verification tests
  - Magnetometer rotation test
  - Accelerometer tilt test
  - Gyroscope rotation test
  - Earth's magnetic field magnitude test
  - Interactive testing procedures

### 📁 `guides/` - API Documentation & Tutorials

How to use the Rokid Max2 API:

- **[API_QUICK_REFERENCE.md](guides/API_QUICK_REFERENCE.md)**
  - Quick API usage examples
  - Common code patterns
  - Troubleshooting tips

- **[API_DOCUMENTATION.md](guides/API_DOCUMENTATION.md)**
  - Complete API reference
  - All endpoints documented
  - Request/response formats

- **[API_DOCUMENTATION_INDEX.md](guides/API_DOCUMENTATION_INDEX.md)**
  - Index of all API documentation
  - Links to related resources

### 📁 `protocols/` - USB Protocol Specifications

Low-level USB protocol documentation:

*Files to be organized here from historical/*

- USB command reference
- Packet format specifications
- Control transfer documentation
- Bulk transfer documentation
- Interface specifications

### 📁 `webxr/` - WebXR Application Documentation

Documentation for WebXR/AR applications:

- **[WAVERIDER_BEAMS_ANALYSIS.md](webxr/WAVERIDER_BEAMS_ANALYSIS.md)** - Analysis of Waverider beam visualization system
- **[WAVERIDER_VISUAL_HIERARCHY.md](webxr/WAVERIDER_VISUAL_HIERARCHY.md)** - Visual hierarchy documentation

### 📁 `historical/` - Archive (49 files)

Historical documentation from previous explorations (July 2025 and earlier). These files contain valuable context but may have outdated information. **Always check the latest discoveries first.**

Key historical files:
- `rokid_max2_complete_sensor_inventory.md` (July 2025) - Original sensor findings
- `FINAL_ROKID_HARDWARE_SUMMARY.md` - Original hardware summary
- `USB_PROTOCOL_COMPLETE.md` - Original protocol documentation
- Various exploration logs and findings

---

## Key Findings Summary

### USB-Accessible Sensors (via Vendor Protocol)
✓ **9-DOF IMU** (bytes 456-491 in 512-byte telemetry packet)
  - Accelerometer (bytes 456-467): ±4g, IEEE 754 float
  - Gyroscope (bytes 468-479): ±1000°/s, IEEE 754 float
  - Magnetometer (bytes 480-491): ~67 μT magnitude, IEEE 754 float

✓ **Stereo Microphone** (USB Audio Class)
  - Endpoint 0x83, 16 kHz, 16-bit PCM, 2 channels

✓ **High-Speed IMU Stream** (endpoint 0x82)
  - 1000 Hz sample rate
  - 4096 bytes = 64 samples × 64 bytes each
  - 50x faster than telemetry polling (20 Hz)

### Android System Sensors (NOT USB-Accessible)
✓ **Dual Cameras**
  - /dev/video32 and /dev/video33
  - Hardware paths: `ac15000.qcom,cci0:qcom,cam-sensor0/1`
  - Thermal monitoring: `thermal_zone33: camera-0` at 65°C

✓ **IR Proximity Sensor**
  - Android property: `rokid.glass.psensor = positive`
  - Used for wear detection

✓ **74 Thermal Zones**
  - Camera, CPU, USB, battery thermal monitoring
  - Android kernel-level (/sys/class/thermal)

✓ **Physical Buttons**
  - 8 input devices: /dev/input/event0-7
  - Not exposed via USB HID reports

### Unconfirmed
? **Ambient Light Sensor**
  - Possible at bytes 12-16 (values in lux range)
  - Needs physical testing to confirm

---

## USB Protocol Quick Reference

### Telemetry Commands (512 bytes)
```c
// Control transfer
bRequestType: 0xC1 (device to host, vendor, interface)
bRequest: 0x01, 0x02, 0x04, or 0x05
wValue: 0
wIndex: 0 (interface)
wLength: 512
timeout: 1000 ms
```

### High-Speed IMU Stream (4096 bytes)
```c
// Bulk transfer
endpoint: 0x82 (IN)
length: 4096 (64 samples × 64 bytes)
timeout: 500 ms
// Must claim Interface 2 first
```

### Firmware Version Query
```c
bRequestType: 0xC1
bRequest: 0x81
wLength: 64
// Returns: "0.17" (Interface 0)
```

### DANGEROUS - DO NOT USE
- Command 0x03: Causes USB disconnection
- ~~Interface 3~~: NOW SAFE (after OS update)

---

## Development Tools

### C Programs (`../` - rokidmaxwmdapi root)
- `deep_hardware_scan` - Complete hardware scanner
- `verify_sensors` - Interactive sensor testing suite
- `high_speed_imu_reader` - 1000 Hz IMU streaming
- `read_9dof` - 9-DOF IMU reader with compass
- `rokid_imu_decoder` - Real-time IMU decoder (20 Hz)
- `final_safe_test` - Safe command template

### Shell Scripts
- `check_android_sensors.sh` - Android hardware query
- `rokid_usb_wrapper.sh` - USB permission wrapper
- `quick_mag_test.sh` - Quick magnetometer test

### Build Commands
```bash
# Compile USB tools
gcc -o program_name program_name.c -lusb-1.0

# Run with Termux USB permission
termux-usb -e "./program_name" "/dev/bus/usb/002/002"
```

---

## File Organization

```
rokidmaxwmdapi/
├── CLAUDE.md                    # Main project guide ⭐ START HERE
├── docs/
│   ├── README.md                # This file
│   ├── discoveries/             # Latest findings (Nov 2025) - 5 files
│   │   ├── DEEP_HARDWARE_SCAN_RESULTS.md  ⭐ COMPLETE SENSOR ANALYSIS
│   │   ├── COMPLETE_SENSOR_COMPARISON.md
│   │   ├── MAGNETOMETER_DISCOVERED.md
│   │   ├── MAJOR_DISCOVERIES.md
│   │   └── POST_UPDATE_FINDINGS.md
│   ├── sensors/                 # Sensor specifications - 2 files
│   │   ├── SENSOR_HARDWARE_LIST.md
│   │   └── SENSOR_TESTING_GUIDE.md
│   ├── guides/                  # API usage documentation - 3 files
│   │   ├── API_QUICK_REFERENCE.md
│   │   ├── API_DOCUMENTATION.md
│   │   └── API_DOCUMENTATION_INDEX.md
│   ├── webxr/                   # WebXR application docs - 2 files
│   │   ├── WAVERIDER_BEAMS_ANALYSIS.md
│   │   └── WAVERIDER_VISUAL_HIERARCHY.md
│   ├── protocols/               # USB protocol specs (TBD)
│   └── historical/              # Archive - 49 files (July 2025 & earlier)
│       ├── rokid_max2_complete_sensor_inventory.md
│       ├── FINAL_ROKID_HARDWARE_SUMMARY.md
│       ├── CODE_IMPROVEMENTS_SUMMARY.md
│       ├── TEST_RESULTS.md
│       └── ...
├── *.c                          # C programs (USB tools)
├── *.sh                         # Shell scripts
└── ssl/                         # SSL certificates
```

---

## Contributing & Updates

When adding new findings:
1. Create new documentation in appropriate `docs/` subfolder
2. Update this index (README.md)
3. Add summary to `../CLAUDE.md` if it affects development workflow
4. Move superseded documentation to `historical/`

**Maintain clarity**: Latest findings in organized folders, historical context in archive.

---

## Research Timeline

- **July 2025**: Initial sensor inventory, camera discovery, proximity sensor confirmed
- **November 2, 2025**: OS update, Interface 3 now safe, 1000 Hz IMU stream discovered
- **November 2, 2025**: Magnetometer discovered at bytes 480-491
- **November 2, 2025**: Deep hardware scan confirmed cameras, proximity, thermal sensors

---

## External Resources

- **Termux USB Documentation**: https://wiki.termux.com/wiki/Termux-usb
- **USB Specification**: https://www.usb.org/documents
- **HID Usage Tables**: https://usb.org/sites/default/files/hut1_2.pdf
- **Rokid Official**: https://www.rokid.com/

---

**Total Documentation**: 61 markdown files (no duplicates)
**Total C Programs**: 30+ tools
**Total Sensors Documented**: 15+ hardware systems
**Organization**: 5 categories (discoveries, sensors, guides, webxr, historical)

For questions or clarifications, see `../CLAUDE.md` or check `historical/` for detailed exploration logs.
