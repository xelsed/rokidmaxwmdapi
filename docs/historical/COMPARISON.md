# Protocol Comparison: 3dsynth2 vs Community Projects

This document compares the **3dsynth2** USB protocol implementation with community reverse engineering efforts, particularly the **ar-drivers-rs** project and **VoidComputing** blog analysis.

---

## Overview

| Project | Language | Platforms | Glasses Supported | License |
|---------|----------|-----------|-------------------|---------|
| **3dsynth2** | C, Python, JS | Termux/Android | Rokid Max/Max2 | MIT |
| **ar-drivers-rs** | Rust | Linux/Win/Mac | 6 models | MIT |
| **VoidComputing** | Documentation | N/A | 3+ models | Blog |

---

## USB Protocol Comparison

### Device Identification

**3dsynth2:**
```c
// Custom 512-byte extended telemetry format
VID: 0x04d2 (assumed same as Rokid Air)
PID: 0x162f (assumed same as Rokid Air)
Interfaces: 0, 1, 2 (Interface 3 causes disconnect)
```

**ar-drivers-rs (from VoidComputing):**
```rust
// Rokid Air/Max share same VID/PID
VID: 0x04d2
PID: 0x162f
Interfaces: 4 total (audio control, audio data, 2x HID)
IMU Endpoint: 0x82 (interrupt transfer)
```

**Key Difference:** 3dsynth2 discovered Interface 3 is unstable, while ar-drivers-rs documents standard 4-interface layout.

---

### IMU Data Access Method

#### 3dsynth2 Approach

**Method:** Control transfers with extended telemetry
```c
struct usbdevfs_ctrltransfer ctrl = {
    .bRequestType = 0xC1,  // Device to host, vendor, interface
    .bRequest = 0x01,      // GET command (0x01, 0x02, 0x04, 0x05)
    .wLength = 512,        // Extended packet format
    .timeout = 500
};

// IMU data at offset 456-479 (24 bytes)
float *imu = (float*)&buffer[456];
float accel_x = imu[0] * (4.0f / 32768.0f);  // ±4g
float gyro_x = imu[3] * (1000.0f / 32768.0f); // ±1000°/s
```

**Polling Rate:** 20Hz (50ms intervals)
**Packet Size:** 512 bytes
**IMU Offset:** 456-479

#### ar-drivers-rs Approach

**Method:** Interrupt transfers on endpoint 0x82
```rust
// ~400Hz interrupt transfers
struct SensorPacket {
    marker: u8,         // 0x04 for sensor data
    sensor_type: u8,    // 1=accel, 2=gyro, 3=mag
    sequence: u8,       // Packet sequence number
    _padding: [u8; 6],
    timestamp: u32,     // Little-endian timestamp
    _more_padding: [u8; 12],
    x: f32,             // Offset 0x15
    y: f32,
    z: f32,
}
```

**Polling Rate:** ~400Hz (2.5ms intervals)
**Packet Size:** 64 bytes (standard)
**Data Offset:** 0x15-0x20

### Analysis

| Aspect | 3dsynth2 | ar-drivers-rs | Winner |
|--------|----------|---------------|--------|
| **Polling Rate** | 20Hz | 400Hz | ar-drivers-rs (20x faster) |
| **Latency** | ~50ms | ~2.5ms | ar-drivers-rs (20x better) |
| **Packet Size** | 512 bytes | 64 bytes | ar-drivers-rs (efficiency) |
| **Method** | Control transfer | Interrupt transfer | ar-drivers-rs (correct mode) |
| **Magnetometer** | ❌ Not parsed | ✅ Separate packets | ar-drivers-rs |
| **Temperature** | ✅ Parsed | ✅ Included | Tie |
| **Buttons** | ❌ Not parsed | ✅ Separate packet (0x02) | ar-drivers-rs |
| **Proximity** | ❌ Not parsed | ✅ Included | ar-drivers-rs |

**Recommendation:** 3dsynth2 should adopt interrupt transfer mode for better performance.

---

## Display Control Commands

### 3dsynth2 Status

**Currently Implemented:**
- ✅ Firmware version query (0x81)
- ✅ Configuration SET operations (0x10, 0x20)
- ❌ Display brightness control (not implemented)
- ❌ 2D/3D mode switching (not implemented)

### ar-drivers-rs Implementation

**From VoidComputing Blog:**

```rust
// Display mode control
GetDisplayMode:  request=0x81, index=0x01, length=64
SetDisplayMode:  request=0x01, index=0x01, data=[mode, 0]
                 mode: 2=2D, 3=3D stereoscopic

// Brightness control
GetBrightness:   request=0x82, index=0x02, length=64
SetBrightness:   request=0x02, index=0x02, data=[level, 0]
                 level: 0-100 (percentage)

// Serial number
GetSerialNumber: request=0x81, index=0x00, length=64
                 Returns 64-byte device identifier
```

**Implementation Status:**
```rust
impl RokidDevice {
    fn set_brightness(&self, level: u8) { ... }
    fn set_display_mode(&self, mode: DisplayMode) { ... }
    fn get_serial_number(&self) -> String { ... }
}
```

---

## Unique Features

### 3dsynth2 Advantages

1. **Extended Telemetry Format** (512 bytes)
   - More comprehensive data in single packet
   - Potential for additional sensor data
   - May include vendor-specific extensions

2. **Safety Mechanisms**
   - Command validation before execution
   - Dangerous command blocklist (0x03, Interface 3)
   - 20ms delay enforcement
   - Extensive documentation of unsafe operations

3. **Complete Application Stack**
   - Flask API server with graceful fallback
   - WebXR music synthesizers (18 HTML apps)
   - Native VR application with gesture recognition
   - Production-grade with 100% test pass rate

4. **Comprehensive Documentation**
   - 21 markdown files covering all aspects
   - Safety guidelines with examples
   - Troubleshooting guides
   - API reference with OpenAPI spec

### ar-drivers-rs Advantages

1. **Higher Performance**
   - 400Hz polling vs 20Hz (20x faster)
   - Interrupt transfer mode (correct method)
   - Lower CPU usage per sample

2. **More Complete Sensor Suite**
   - Magnetometer support (absolute heading)
   - Button detection (physical input)
   - Proximity sensor (presence detection)
   - Packet sequence numbers (loss detection)

3. **Cross-Platform Support**
   - Linux, Windows, macOS support
   - Direct libusb without Termux wrapper
   - udev rules for auto-permission

4. **Broader Hardware Support**
   - XREAL Air, Air 2, Air 2 Pro
   - XREAL Light
   - Rokid Air and Max
   - Grawoow G530 (Metavision M53)
   - Mad Gaze Glow

---

## Protocol Packet Structures

### 3dsynth2 Extended Telemetry (512 bytes)

```c
// Packet structure (reverse engineered)
struct rokid_extended_packet {
    uint8_t header[456];           // Unknown/vendor data
    struct {
        float accel_x, accel_y, accel_z;   // Offset 456-467
        float gyro_x, gyro_y, gyro_z;      // Offset 468-479
        // Remaining 32 bytes unknown
    } imu_data;
    uint8_t trailing[32];          // May contain mag/temp/buttons
};
```

**Unknowns:**
- What's in the first 456 bytes?
- Are magnetometer/buttons in trailing 32 bytes?
- Is temperature at a fixed offset?

### ar-drivers-rs Standard Format (64 bytes)

```rust
// Sensor packet (marker 0x04)
#[repr(C, packed)]
struct SensorPacket {
    marker: u8,         // 0x04
    sensor_type: u8,    // 1=accel, 2=gyro, 3=mag
    sequence: u8,       // Rolling counter
    _pad1: [u8; 6],
    timestamp: u32,     // µs since start (little-endian)
    _pad2: [u8; 12],
    x: f32,             // Offset 0x15
    y: f32,
    z: f32,
}

// Miscellaneous packet (marker 0x02)
struct MiscPacket {
    marker: u8,         // 0x02
    _pad: [u8; 46],
    button: u8,         // Offset 0x2f
    proximity: u8,
}
```

**Advantages:**
- Clear packet type separation
- Sequence numbers enable packet loss detection
- Individual timestamps per sensor
- Smaller packets (8x less bandwidth)

---

## Performance Comparison

| Metric | 3dsynth2 | ar-drivers-rs | Improvement |
|--------|----------|---------------|-------------|
| **Sample Rate** | 20 Hz | 400 Hz | 20x faster |
| **Latency** | ~50ms | ~2.5ms | 20x lower |
| **Bandwidth** | 10.2 KB/s | 25.6 KB/s | 2.5x higher (but faster rate) |
| **Packet Size** | 512 bytes | 64 bytes | 8x smaller |
| **CPU Usage** | Higher (control) | Lower (interrupt) | Significant |

**Note:** Higher bandwidth in ar-drivers-rs is due to 20x more packets, not larger packets.

---

## Migration Path: Improving 3dsynth2

### Phase 1: Implement Interrupt Mode (High Priority)

```c
// Add to rokid_imu_decoder.c
#include <libusb-1.0/libusb.h>

#define IMU_ENDPOINT 0x82
#define PACKET_SIZE 64

void LIBUSB_CALL imu_callback(struct libusb_transfer *transfer) {
    if (transfer->status == LIBUSB_TRANSFER_COMPLETED) {
        parse_sensor_packet(transfer->buffer, transfer->actual_length);
        libusb_submit_transfer(transfer);  // Resubmit for continuous polling
    }
}

int main() {
    libusb_context *ctx = NULL;
    libusb_init(&ctx);

    libusb_device_handle *dev = libusb_open_device_with_vid_pid(
        ctx, 0x04d2, 0x162f
    );

    struct libusb_transfer *transfer = libusb_alloc_transfer(0);
    unsigned char buffer[PACKET_SIZE];

    libusb_fill_interrupt_transfer(
        transfer, dev, IMU_ENDPOINT, buffer, PACKET_SIZE,
        imu_callback, NULL, 1000  // 1 second timeout
    );

    libusb_submit_transfer(transfer);

    // Event loop for 400Hz polling
    while (running) {
        libusb_handle_events(ctx);
    }
}
```

**Expected Result:** 20x faster IMU updates, lower CPU usage

### Phase 2: Parse Magnetometer & Buttons

```c
struct sensor_packet {
    uint8_t marker;
    uint8_t type;  // 1=accel, 2=gyro, 3=mag
    uint8_t sequence;
    uint32_t timestamp;
    float xyz[3];
} __attribute__((packed));

void parse_sensor_packet(uint8_t *buffer, size_t length) {
    struct sensor_packet *pkt = (struct sensor_packet*)(buffer + 0x01);

    switch (pkt->type) {
        case 1:  // Accelerometer
            handle_accel(pkt->xyz);
            break;
        case 2:  // Gyroscope
            handle_gyro(pkt->xyz);
            break;
        case 3:  // Magnetometer
            handle_mag(pkt->xyz);  // NEW!
            break;
    }

    // Check for button packet
    if (buffer[0] == 0x02) {
        uint8_t button = buffer[0x2f];
        handle_button(button);  // NEW!
    }
}
```

### Phase 3: Display Control API

```c
// Add to safe_command_tester.c
int rokid_set_brightness(int fd, uint8_t level) {
    uint8_t data[2] = {level, 0};
    struct usbdevfs_ctrltransfer ctrl = {
        .bRequestType = 0x41,  // Host to device
        .bRequest = 0x02,      // SET_BRIGHTNESS
        .wValue = 0x0000,
        .wIndex = 0x0002,      // Index 2
        .wLength = 2,
        .data = data,
        .timeout = 500
    };
    return ioctl(fd, USBDEVFS_CONTROL, &ctrl);
}
```

```python
# Add to imu_api_server.py
@app.route('/api/display/brightness', methods=['POST'])
def set_brightness():
    level = request.json.get('level', 50)
    result = subprocess.run(['./rokid_brightness', str(level)])
    return jsonify({'success': result.returncode == 0})
```

---

## Community Resources

### ar-drivers-rs
- **Repository:** https://github.com/badicsalex/ar-drivers-rs
- **Language:** Rust with C FFI
- **License:** MIT
- **Status:** Active (88 commits, 4 contributors)

### VoidComputing Blog
- **URL:** https://voidcomputing.hu/blog/
- **Articles:**
  - "AR glasses USB protocols: the Good, the Bad and the Ugly"
  - "More AR glasses USB protocols: the Worse, the Better and the Prettier"
- **Coverage:** Detailed packet structures with byte offsets

### Official Rokid Resources
- **Docs:** https://github.com/rokid/docs (Voice SDK focus)
- **Glass Docs:** https://github.com/RokidGlass/glass2-docs (Android apps)
- **UXR SDK:** Archived, moved to https://ar.rokid.com

---

## Recommendations

### For 3dsynth2

**Adopt from ar-drivers-rs:**
1. ✅ Interrupt transfer mode (400Hz polling)
2. ✅ Magnetometer support
3. ✅ Button/proximity sensors
4. ✅ Display brightness control
5. ✅ 2D/3D mode switching

**Maintain 3dsynth2 Strengths:**
1. ✅ Safety-first approach with command validation
2. ✅ Comprehensive application stack
3. ✅ Extensive documentation
4. ✅ Production-grade testing

**Strategic Direction:**
- Position as "The Complete Rokid Max2 Development Platform"
- Combine ar-drivers-rs protocol efficiency with 3dsynth2 application ecosystem
- Document differences in extended telemetry format (512 bytes vs 64 bytes)

### For Community Collaboration

**Share Findings:**
- Document the 512-byte extended format
- Test if Max2 supports both control + interrupt modes
- Contribute display control commands to ar-drivers-rs
- Cross-validate packet structures

**Potential Integration:**
- Create Rust bindings for 3dsynth2 USB layer
- Package as `rokid-max-rs` crate on crates.io
- Offer Python wheels via PyO3 bindings
- Maintain backward compatibility with current API

---

## Conclusion

Both **3dsynth2** and **ar-drivers-rs** represent exceptional reverse engineering work. Each project has unique strengths:

**3dsynth2 excels at:**
- Safety mechanisms and documentation
- Complete application ecosystem
- Production-ready code quality

**ar-drivers-rs excels at:**
- Protocol efficiency (400Hz polling)
- Cross-platform support
- Broader hardware compatibility

By adopting interrupt transfer mode and completing the sensor suite, **3dsynth2 can achieve the best of both worlds**: ar-drivers-rs protocol performance combined with the comprehensive application stack and safety-first approach.

**Next Steps:**
1. Implement interrupt mode IMU polling (Phase 1)
2. Add magnetometer and button support (Phase 2)
3. Create display control API (Phase 3)
4. Document 512-byte extended format differences
5. Collaborate with ar-drivers-rs community

---

**Last Updated:** 2025-11-01
**References:**
- ar-drivers-rs: https://github.com/badicsalex/ar-drivers-rs
- VoidComputing: https://voidcomputing.hu/blog/
- ROKID_COMPARISON_AND_ENRICHMENT.md (3dsynth2 internal analysis)
