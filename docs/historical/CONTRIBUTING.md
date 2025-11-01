# Contributing to 3dsynth2

Thank you for your interest in contributing to the 3dsynth2 project! This document provides guidelines for safe and effective contributions.

## Table of Contents

- [Code of Conduct](#code-of-conduct)
- [Getting Started](#getting-started)
- [Hardware Safety Guidelines](#hardware-safety-guidelines)
- [Development Workflow](#development-workflow)
- [Testing Requirements](#testing-requirements)
- [Code Style](#code-style)
- [Submitting Changes](#submitting-changes)

---

## Code of Conduct

Be respectful, constructive, and collaborative. This is a community project focused on learning and exploration.

---

## Getting Started

### Prerequisites

**For USB Protocol Development:**
- Rokid Max or Max2 AR glasses
- Android device with Termux installed
- USB-C cable with data support
- `libusb-1.0` development libraries

**For Application Development:**
- Any modern web browser (for WebXR apps)
- Python 3.8+ (for API server)
- GCC/Clang (for C/C++ compilation)

### Clone and Setup

```bash
git clone https://github.com/xelsed/3dsynth2.git
cd 3dsynth2

# Initialize submodules
git submodule update --init --recursive

# Install dependencies (Termux)
pkg install libusb clang python flask-python

# Run tests
./run_tests.sh
```

---

## Hardware Safety Guidelines

### 🚨 CRITICAL: Device Safety Rules

**NEVER use these commands/interfaces:**
- ❌ **Command 0x03** - Causes immediate USB disconnection
- ❌ **Interface 3** - Causes device instability
- ❌ **Polling > 200Hz** - Causes device heating

**ALWAYS follow these practices:**
- ✅ Add 20ms delays between USB operations
- ✅ Set 500ms timeout on all control transfers
- ✅ Validate command safety with `safe_command_tester` first
- ✅ Use only Interfaces 0, 1, or 2
- ✅ Include error handling for USB disconnections

### Testing New USB Commands

```bash
# ALWAYS test commands with the safety tester first
./rokidapijd/examples/safe_command_tester 0x81  # Known safe command

# Monitor for device stability
# If glasses disconnect or become unresponsive, DO NOT submit the code
```

### Safe Command Template

Use `rokidapijd/examples/final_safe_test.c` as your starting point:

```c
// Example safe command structure
struct usbdevfs_ctrltransfer ctrl = {
    .bRequestType = 0xC1,  // Device to host, vendor, interface
    .bRequest = 0x01,      // Your command
    .wValue = 0x0000,
    .wIndex = 0x0000,      // Interface 0, 1, or 2 ONLY
    .wLength = 512,        // Use 512 for extended telemetry
    .timeout = 500,        // Always set timeout
    .data = buffer
};

// Always validate return value
int result = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
if (result < 0) {
    perror("USB control transfer failed");
    return -1;
}
```

---

## Development Workflow

### Branching Strategy

```
main          - Stable, tested code
develop       - Integration branch
feature/*     - New features
bugfix/*      - Bug fixes
docs/*        - Documentation updates
```

### Creating a Feature Branch

```bash
git checkout -b feature/brightness-control
# Make changes
git add .
git commit -m "Add display brightness control API"
git push origin feature/brightness-control
# Create pull request
```

---

## Testing Requirements

### Before Submitting Code

All contributions must pass:

1. **Compilation Test** (zero warnings)
   ```bash
   gcc -Wall -Wextra -Werror -o program program.c
   ```

2. **Unit Tests** (100% pass rate)
   ```bash
   ./run_tests.sh
   ```

3. **Security Audit**
   - No buffer overflows
   - Input validation on all entry points
   - Bounds checking on array access

4. **Documentation**
   - Update relevant markdown files
   - Add inline comments for complex logic
   - Include usage examples

### Test Coverage

Contributions should include tests:

**C Code:**
```c
// Add tests to rokidapijd/tests/test_suite.c
void test_your_feature() {
    assert(your_function(valid_input) == expected);
    assert(your_function(invalid_input) == error_code);
}
```

**Python Code:**
```python
# Add tests to test_imu_api_server.py
def test_your_feature(self):
    result = your_function(valid_input)
    self.assertEqual(result, expected)
```

---

## Code Style

### C/C++

- **Indentation:** 4 spaces (no tabs)
- **Braces:** K&R style (opening brace on same line)
- **Naming:** `snake_case` for functions/variables
- **Comments:** Explain *why*, not *what*

```c
// Good
int parse_imu_packet(uint8_t *buffer, size_t length) {
    // Validate packet length before accessing IMU data at offset 456
    if (length < 480) {
        return -1;
    }
    // ...
}

// Bad
int parseIMUPacket(uint8_t* buffer,size_t length){
    if(length<480)return -1;  // check length
    // ...
}
```

### Python

- **Style:** PEP 8 compliant
- **Indentation:** 4 spaces
- **Naming:** `snake_case` for functions, `PascalCase` for classes
- **Type Hints:** Use where appropriate

```python
def read_imu_data(poll_interval: float = 0.05) -> Dict[str, float]:
    """Read IMU data from subprocess.

    Args:
        poll_interval: Polling interval in seconds (default 50ms)

    Returns:
        Dictionary with accel_x, accel_y, accel_z, gyro_x, gyro_y, gyro_z
    """
    # Implementation
```

### JavaScript

- **Style:** Airbnb JavaScript style
- **Indentation:** 2 spaces
- **Naming:** `camelCase` for functions/variables, `PascalCase` for classes
- **Modern:** Use ES6+ features

```javascript
// Good
function parseIMUData(data) {
  const { accel_x, accel_y, accel_z } = data;
  return { x: accel_x, y: accel_y, z: accel_z };
}

// Bad
function parse_imu_data(data) {
  var x = data.accel_x;
  var y = data.accel_y;
  var z = data.accel_z;
  return {x: x, y: y, z: z};
}
```

---

## Submitting Changes

### Pull Request Process

1. **Test Thoroughly**
   ```bash
   ./run_tests.sh
   # Verify all tests pass
   ```

2. **Update Documentation**
   - Update CLAUDE.md if architecture changes
   - Update API_DOCUMENTATION.md for API changes
   - Add entries to CHANGELOG.md (if exists)

3. **Create Pull Request**
   - Use descriptive title: "Add brightness control API"
   - Reference issues: "Closes #123"
   - Include test results
   - Describe changes in detail

### Pull Request Template

```markdown
## Description
Brief description of changes

## Type of Change
- [ ] Bug fix
- [ ] New feature
- [ ] Documentation update
- [ ] Performance improvement

## Testing
- [ ] All tests pass (./run_tests.sh)
- [ ] Added new tests for new functionality
- [ ] Tested on hardware (if applicable)

## Safety Checklist
- [ ] No dangerous USB commands (0x03, Interface 3)
- [ ] 20ms delays between USB operations
- [ ] Proper error handling
- [ ] No buffer overflows

## Documentation
- [ ] Updated CLAUDE.md
- [ ] Updated API documentation
- [ ] Added inline comments
```

---

## Areas for Contribution

### High Priority

1. **Display Control**
   - Brightness control API
   - 2D/3D mode switching
   - Display mode queries

2. **Sensor Enhancements**
   - Magnetometer integration
   - Button/proximity sensors
   - Temperature monitoring

3. **Cross-Platform Support**
   - Linux desktop (direct libusb)
   - Windows compatibility
   - udev rules for auto-permission

### Medium Priority

4. **Performance**
   - Increase IMU polling to 100-400Hz
   - Interrupt transfer mode
   - Packet loss detection

5. **Documentation**
   - More code examples
   - Video tutorials
   - Protocol comparison with ar-drivers-rs

### Advanced

6. **Voice Integration**
   - Vosk ASR integration
   - Voice command mapping
   - TTS feedback

7. **OpenXR Backend**
   - Replace custom VR pipeline
   - Standards compliance
   - Station2 compatibility

---

## Getting Help

- **Issues:** https://github.com/xelsed/3dsynth2/issues
- **Documentation:** See CLAUDE.md and API_DOCUMENTATION.md
- **Protocol Reference:** rokidapijd/docs/USB_PROTOCOL.md

---

## License

By contributing, you agree that your contributions will be licensed under the MIT License.

See LICENSE file for details.

---

## Reverse Engineering Ethics

This project involves reverse engineering for interoperability purposes. Contributors must:

- ✅ Respect intellectual property rights
- ✅ Only reverse engineer for personal use, education, and interoperability
- ✅ Not circumvent technical protection measures
- ✅ Comply with applicable laws in their jurisdiction
- ✅ Document findings for community benefit

Thank you for contributing to 3dsynth2! 🚀
