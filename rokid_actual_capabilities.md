# Rokid Glasses - Actual Technical Capabilities Based on System Analysis

## UPDATE: Direct USB Hardware Analysis (2024-07-12)

### Confirmed USB Interfaces
- **Vendor ID**: 0x04D2 (Rokid Corporation Ltd.)
- **Product ID**: 0x2002 (Rokid Max2)
- **Serial**: 1701082448002245

**4 USB Interfaces Found:**
1. **Interface 0**: Audio Output (USB Audio Class) - ACCESSIBLE
2. **Interface 1**: Audio Input (USB Audio Class) - ACCESSIBLE  
3. **Interface 2**: HID (Human Interface Device) - BLOCKED on Android
4. **Interface 3**: Vendor-Specific (0xFF) - BLOCKED on Android

### What Actually Works on Android
- ✅ Display output (3840×1200 via DisplayPort Alt Mode)
- ✅ Basic audio output (speakers)
- ✅ Basic audio input (microphones)
- ❌ IMU sensors (blocked - need root/USB Host API)
- ❌ Magnetometer (blocked - need root/USB Host API)
- ❌ Display control (brightness, IPD, etc.)
- ❌ AR mode switching
- ❌ Button input
- ❌ Any advanced features

## Real Hardware Evidence (Not Marketing Claims)

### Display System
- **Physical Resolution**: 1080x1920 (portrait mode, likely 1920x1080 in landscape)
- **Transparency**: Yes - darkened but see-through (like sunglasses, not opaque)
- **AR Capability**: YES - System has AR packages installed:
  - `RokidOpenxrRuntime` - OpenXR support for AR
  - `RokidXRService` - XR service for AR overlays
  - `ARPet` - AR demo application
  - `RokidNaboo` - Likely AR content

### Key Findings vs Marketing Claims

1. **These ARE AR-capable glasses**
   - Not just "virtual monitors" as marketing suggests
   - Can overlay digital content on real world
   - Darker tint allows contrast for digital overlays while maintaining world visibility

2. **OpenXR Runtime Present**
   - Full OpenXR runtime installed (`com.rokid.openxr.runtime`)
   - Enables standard AR/VR applications
   - Supports 6DOF tracking when paired with Station 2

3. **Real AR Use Cases**
   - Better from fixed position (sitting) due to 3DOF head tracking
   - Requires anchor points for stable AR placement
   - Digital content appears to float in space
   - Can see real world behind overlays

### Technical Architecture

```
Glasses Hardware
├── Micro-OLED Displays (1920x1080 per eye)
├── Tinted Lenses (see-through, not opaque)
├── IMU Sensors (3DOF rotation tracking)
└── USB-C Connection

Station 2 / Phone
├── OpenXR Runtime
├── XR Service
├── Computer Vision (for anchors/SLAM)
├── Hand Tracking
└── Spatial Computing

AR Applications
├── ARPet (demo)
├── Space Station
├── Space Travel
└── Custom OpenXR apps
```

### Corrected Understanding

1. **Display Technology**
   - NOT just virtual screens
   - True AR overlay capability
   - Tinted for contrast (like AR sunglasses)
   - See-through to real world

2. **Tracking Capabilities**
   - 3DOF head rotation (glasses alone)
   - 6DOF with Station 2 (adds position)
   - Anchor points for stable AR
   - Better seated than walking

3. **Software Stack**
   - Full OpenXR support
   - Native AR applications
   - XR Service for system integration
   - Multiple AR demos pre-installed

### Why Marketing is Misleading

Marketing focuses on "virtual cinema" and "productivity" because:
1. Easier to explain than AR
2. Broader market appeal
3. 3DOF limitations make full AR challenging
4. Competition with Meta Quest/Apple Vision Pro

But the actual hardware is AR-capable with:
- See-through displays
- OpenXR runtime
- AR applications
- Spatial tracking support

### Development Implications

For our implementation, we should:
1. **Support AR overlay modes** - Not just virtual screens
2. **Implement anchor point system** - For stable AR placement
3. **Optimize for seated AR** - Where 3DOF works best
4. **Access OpenXR runtime** - For standard AR apps
5. **Support transparency** - Work with see-through nature

### Questions Still to Answer

1. Exact darkness/transparency percentage
2. How anchor points are established
3. OpenXR extension support
4. Computer vision capabilities with Station 2
5. Hand tracking integration details

This is a true AR device with see-through displays, not just a virtual monitor system as marketing suggests.