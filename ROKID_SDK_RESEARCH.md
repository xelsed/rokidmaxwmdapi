# Rokid SDK Research Summary

## Official SDK Status

### What Exists (Official Documentation)

**Rokid Glass SDK** (https://github.com/Rokid/glass-docs)
- Android-based application development framework
- Focus on high-level app development (Java/Kotlin)
- UI adaptation for AR glasses (touch pad vs touch screen)
- Camera2.0 API integration for AR features
- UI SDK for Glass-specific design patterns

**Documentation Language**: Primarily Chinese

**Target Audience**: Android app developers building on top of Rokid OS

### What Does NOT Exist (Publicly)

**Low-Level Hardware APIs** - No public documentation found for:
- USB protocol specification
- Direct IMU sensor access via USB
- Raw telemetry packet format (512-byte packets)
- Hardware control commands (0x01, 0x02, 0x04, 0x05, 0x81, etc.)
- Interface-level USB communication
- Station 2 API details

**Critical Finding**: The lack of public USB protocol documentation confirms this project's reverse engineering approach is necessary for:
1. Direct hardware access without proprietary drivers
2. Station 2 independence
3. Cross-platform compatibility (Termux on Android)
4. Low-level IMU data access

## Comparison: Official SDK vs This Project

### Official Rokid Glass SDK
```
Android App Layer (Java/Kotlin)
    ↓
Rokid Glass OS/Services
    ↓
Proprietary Drivers
    ↓
Hardware (USB/IMU)
```

**Limitations**:
- Requires Rokid OS environment
- Black-box hardware access
- Tied to Android ecosystem
- Station 2 dependency unclear
- No direct USB control

### This Project (rokidmaxwmdapi)
```
C Programs (libusb-1.0)
    ↓
Direct USB Communication (file descriptors)
    ↓
Hardware (USB/IMU)
```

**Advantages**:
- Direct hardware control
- Platform-independent (runs in Termux)
- No proprietary dependencies
- Custom telemetry parsing
- Full protocol understanding

## Key Insights for Integration

### 1. Official SDK Uses Android Camera2.0
The official documentation recommends Camera2.0 API for AR features. This project could potentially:
- Add camera integration examples using Android Camera2.0
- Create bridge between IMU data and camera positioning
- Align with official best practices for AR development

### 2. Touch Pad Interaction Model
Official SDK emphasizes touch pad adaptation. Consider:
- Adding gesture recognition layer on top of IMU data
- Head gesture controls as alternative to touch pad
- IMU-based cursor control for UI navigation

### 3. Official UI SDK Exists
For WebXR applications in this project:
- Could study official UI patterns for consistency
- Adapt official design guidelines to WebXR context
- Create hybrid apps that bridge both approaches

## Recommendations for Project Enhancement

### 1. Hybrid Development Model
```python
# Potential new component: hybrid_bridge.py
"""
Bridge between low-level USB API and Android SDK
- Expose IMU data via Android LocalSocket
- Allow official SDK apps to access raw telemetry
- Best of both worlds: official UI + raw hardware control
"""
```

### 2. Android Camera2.0 Integration
```c
// New component: rokid_camera_bridge.c
// Synchronize IMU timestamps with Camera2.0 frames
// Enable SLAM/6DOF tracking by combining:
// - This project's IMU data (accelerometer + gyroscope)
// - Android Camera2.0 visual input
```

### 3. Documentation Alignment
Update CLAUDE.md to reference:
- Official SDK for high-level app development
- This project for low-level hardware control
- Clear use cases for each approach

### 4. Protocol Documentation
This project has discovered what official docs don't provide:
- 512-byte extended telemetry format (not 64-byte)
- IMU data at bytes 456-479
- Working command set (0x01, 0x02, 0x04, 0x05, 0x81)
- Dangerous commands (0x03, Interface 3)
- 20ms timing requirements

**Consider**: Publishing this as community documentation to help other developers

## Potential Collaborations

### With Official Rokid Ecosystem
1. **Sensor Fusion**: Combine official Android sensors with USB IMU
2. **App Launcher**: Use official UI to launch WebXR apps
3. **Input Methods**: Official touch pad + IMU gesture control

### With Community Projects
1. Search for other reverse engineering efforts
2. Share protocol findings (USB command set)
3. Create open-source alternative to Station 2

## Next Steps

### Immediate (Can Do Now)
- [ ] Add Camera2.0 integration example
- [ ] Document USB protocol findings for community
- [ ] Create comparison guide (official SDK vs this approach)
- [ ] Add Android LocalSocket bridge for SDK integration

### Research Needed
- [ ] Test official SDK apps alongside this project
- [ ] Verify if official SDK can coexist with direct USB access
- [ ] Investigate Station 2 alternatives using official SDK

### Long-term
- [ ] Contribute findings to Rokid community
- [ ] Create unified development framework (official SDK + USB API)
- [ ] Build SLAM system (Camera2.0 + IMU fusion)

## Conclusion

**Finding**: No official low-level hardware API exists publicly. This project fills a critical gap.

**Value Proposition**:
- This project enables Station 2-independent development
- Provides direct hardware control not available in official SDK
- Runs on Android via Termux without requiring Rokid OS
- Reverse-engineered protocol is more comprehensive than expected (512-byte packets)

**Recommendation**: Continue current approach while exploring hybrid integration with official SDK for enhanced capabilities.

## References

- Rokid Glass Docs: https://github.com/Rokid/glass-docs
- Rokid Organization: https://github.com/Rokid (73 repositories)
- Official Developer Portal: https://ar.rokid.com/
- Community Forum: developer.rokid.com/docs

---

*Research conducted: 2025-11-03*
*No official USB protocol documentation found - reverse engineering approach validated*
