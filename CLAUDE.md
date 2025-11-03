# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Rokid Max2 AR glasses hardware exploration project. Reverse engineers USB protocol to access IMU sensor data and build AR applications without proprietary drivers or Station 2 dependency. Runs in **Termux on Android**.

**Why This Project Exists**: Official Rokid SDK provides high-level Android app development but lacks public documentation for low-level USB hardware access. This project fills that gap with direct USB/IMU control. See `ROKID_SDK_RESEARCH.md` for detailed comparison.

## High-Level Architecture

### Data Flow Pipeline
```
C Programs (rokidmaxwmdapi/*.c)
    ↓ USB protocol (libusb-1.0)
    ↓ Parse 512-byte telemetry packets
Python API Server (imu_api_server.py)
    ↓ Flask/WebSocket bridge
    ↓ JSON API endpoint
WebXR Applications (*.html)
    ↓ Three.js/WebXR
    ↓ AR/VR rendering
USB Permission Layer (termux-usb wrappers)
```

### Key Components

**USB Protocol Layer** (`rokidmaxwmdapi/`): Direct USB communication via file descriptors
- Targets Interface 0/1/2 (Interface 3 causes disconnection)
- Extended telemetry format: 512 bytes (not 64)
- IMU data at bytes 456-479
- 20ms delays between operations mandatory

**API Bridge** (`imu_api_server.py`): Flask server exposing `/api/imu-data` endpoint
- Polls `rokid_imu_decoder` at 20Hz
- Thread-safe data access
- Falls back to simulated data if hardware unavailable

**WebXR Applications**: Three.js-based AR experiences
- `buchla-252e-final.html`: Music synthesizer (11 rings, 176 steps)
- `waverider95.html`: Audio-reactive visuals with IMU control
- `quantum-vr-synth.html`: Quantum-themed synthesizer

**Station2 Integration** (`2/`): C++ OpenGL VR applications
- Native stereoscopic rendering
- OpenAL spatial audio
- Gesture controls via `gesture_controller.h`

## Build Commands

```bash
# USB exploration programs (libusb)
gcc -o program_name rokidmaxwmdapi/program_name.c -lusb-1.0

# Android sensor programs
gcc -o rokid_telemetry rokidmaxwmdapi/rokid_telemetry.c -landroid

# Debug builds
gcc -DDEBUG -o test_program rokidmaxwmdapi/test_program.c -lusb-1.0

# Station2 C++ applications
cd 2 && ./build.sh
# Manual: g++ -std=c++17 -O3 rokid_sound_vr.cpp -o rokid_sound_vr -lGL -lglfw -lGLEW -lopenal -lpthread -lm
```

## Running Applications

```bash
# Start IMU API server (port 5000)
python3 imu_api_server.py

# Launch WebXR apps (port 8000)
python3 -m http.server 8000
# Or: ./start-waverider95.sh

# Run Station2 native app
cd 2/build && ./rokid_sound_vr
```

## USB Protocol (Critical)

### Working Commands
- `0x01, 0x02, 0x04, 0x05`: Telemetry variants (512 bytes)
- `0x81`: Firmware version query (returns "0.17")
- `0x10, 0x20`: Configuration SET operations

### DANGEROUS - NEVER USE
- `0x03`: Causes immediate USB disconnection
- Interface 3: Vendor interface causes instability

### USB Access in Termux

```bash
# List devices
termux-usb -l

# Request permission (returns file descriptor)
termux-usb -r "/dev/bus/usb/002/002" ./rokidmaxwmdapi/rokid_telemetry_fd

# Wrapper scripts (auto-detect device)
./rokidmaxwmdapi/rokid_usb_wrapper.sh
./rokidmaxwmdapi/test_usb_permission.sh
```

## Testing Commands

```bash
# USB enumeration
./rokidmaxwmdapi/usb_probe

# Safe command template (use for new commands)
./rokidmaxwmdapi/final_safe_test

# Real-time IMU monitoring
./rokidmaxwmdapi/rokid_imu_decoder

# Test specific command
./rokidmaxwmdapi/safe_command_tester 0x81

# Android sensor service check
dumpsys sensorservice | grep -i rokid
```

## Development Workflow

### Adding New USB Commands
1. Use `final_safe_test.c` as template
2. Target Interface 0/1/2 only
3. Add 20ms delays between USB operations
4. **Always** read 512 bytes for telemetry
5. Test with `safe_command_tester` first

### IMU Data Processing
```c
// Control transfer setup
struct usbdevfs_ctrltransfer ctrl = {0};
ctrl.bRequestType = 0xC1;  // Device to host, vendor, interface
ctrl.bRequest = 0x01;      // GET command
ctrl.wLength = 512;        // MUST be 512 for extended format

// Parse IMU at offset 456
float *imu = (float*)&buffer[456];
float accel_x = imu[0] * 4.0f / 32768.0f;    // ±4g range
float gyro_x = imu[3] * 1000.0f / 32768.0f;  // ±1000°/s range
```

### WebXR Application Structure

**Camera Hierarchy** (buchla-252e-final.html):
```
cameraRig (WASD movement)
├── camera (mouse/head look)
├── rightController (VR hand tracking)
│   └── rightLaser
└── dynamicController (WebXR input, green sphere)
    └── dynamicLaser
```

**Key Functions**:
- `setupScene()` (line 861): Creates rings and step indicators
- `setupStation2Controller()` (line 1773): Dynamic VR controller
- Ring click handlers (line 917): Interaction feedback

**Troubleshooting**:
- Green sphere near core = Dynamic controller from WebXR
- Display: 90Hz (not 120Hz)
- Requires HTTPS or localhost

## Core File Reference

### USB Protocol (`rokidmaxwmdapi/`)
- `final_safe_test.c`: Safe command template
- `rokid_telemetry_fd.c`: Termux file descriptor access
- `rokid_imu_decoder.c`: Real-time IMU decoder (20Hz output)
- `safe_command_tester.c`: Individual command testing
- `rokid_usb_wrapper.sh`: USB permission automation

### WebXR Applications
- `buchla-252e-final.html`: Primary music synthesizer
- `waverider95.html`: Audio-reactive AR
- `waverider95-imu.js`: IMU gesture mapping
- `waverider95-audio.js`: Web Audio API synth
- `waverider95-shaders.js`: Custom GLSL shaders

### Station2 Native (`2/`)
- `rokid_sound_vr.cpp`: Basic VR audio visualizer
- `rokid_sound_vr_with_gestures.cpp`: Gesture-enabled version
- `gesture_controller.h`: Hand tracking logic
- `station2_controller.h`: Station2 hardware integration
- `build.sh`: Automated build with dependency checks

### API Bridge
- `imu_api_server.py`: Flask server (port 5000)
- `start-waverider95.sh`: Launch script with IMU check
- `start-quantum-synth.sh`: Quantum synth launcher

## Safety Guidelines

1. **Test new USB commands with `safe_command_tester` first**
2. **Never exceed 200Hz polling** - causes device heating
3. **Add error handling for USB disconnections** - device may reset
4. **Use timeouts on all USB operations** - prevent infinite blocking
5. **Never use command 0x03 or Interface 3** - causes disconnect

## Environment

- **Platform**: Termux on Android
- **Dependencies**: `pkg install libusb clang python flask-python openal-soft glfw glew`
- **USB Access**: Requires `termux-usb` for device permissions
- **WebXR**: HTTPS or localhost required for WebXR API
- **Display**: Rokid Max2 - 90Hz, 1920x1080 per eye, 50° FOV

## Official SDK vs This Project

**Official Rokid Glass SDK** (https://github.com/Rokid/glass-docs):
- High-level Android app development (Java/Kotlin)
- Camera2.0 API for AR features
- UI SDK for Glass-specific design
- Requires Rokid OS environment
- **Limitation**: No public low-level hardware API

**This Project**:
- Direct USB hardware control (libusb-1.0)
- Raw IMU sensor access
- Platform-independent (Termux/Linux)
- Station 2 independence
- Reverse-engineered 512-byte telemetry protocol

**Recommendation**: Use official SDK for high-level Android apps, this project for hardware control and cross-platform development. See `ROKID_SDK_RESEARCH.md` for hybrid integration strategies.

## Additional Documentation

- `ROKID_SDK_RESEARCH.md`: Official SDK research and comparison
- `README.md`: Project setup and getting started
- `rokidmaxwmdapi/*.c`: Individual C program documentation
