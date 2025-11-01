# Rokid Station 2 System Capabilities & Development Environment

## Hardware Specifications

### CPU Architecture
- **Architecture**: ARM64 (aarch64)
- **CPU Cores**: 8 cores total
  - 4x Cortex-A55 (efficiency cores) @ 1.8 GHz
  - 4x Cortex-A78 (performance cores) @ 2.2 GHz
- **Processor**: Qualcomm Snapdragon XR2 (optimized)
- **Features**: NEON, AES, SHA1/SHA2, CRC32, Atomic operations

### Memory
- **RAM**: 8GB (7.6GB available)
- **Storage**: 128GB ROM

### Connected Device: Rokid Max AR Glasses
- **Resolution**: 1920×1080 per eye (Full HD)
- **Field of View**: 50°
- **Refresh Rate**: 120Hz
- **Brightness**: Up to 600 nits perceived
- **Weight**: 75g
- **Features**: Voice control, gesture recognition, 3D display

## Operating System
- **OS**: YodaOS-Master (Android 13 based)
- **Kernel**: Linux 5.10.209-android12-9
- **Build**: Rokid/station2/station2:13/TKQ1.231110.001/3.42.001-20250702-130201

## Development Tools Installed

### Compilers
- **Clang/LLVM**: Version 20.1.7
  - Target: aarch64-unknown-linux-android29
  - Full C/C++ compilation support
  - OpenMP support available

### Build Tools
- **CMake**: Version 4.0.3
- **Ninja**: Version 1.13.1
- **Make**: Version 4.4.1
- **Git**: Version 2.50.1
- **Binutils**: Version 2.44-3

### Android Development
- **AAPT/AAPT2**: Android resource packaging
- **Android-tools**: ADB, fastboot utilities
- **NDK Sysroot**: Version 27c

### Languages Available
- **Python**: Version 3.12.11
- **Node.js**: Version 24.4.0
- **Go**: Version 1.24.5
- **Rust**: Version 1.88.0 (with std library)

## Rokid SDK Components

### Framework Libraries
- `/system/framework/com.rokid.sdk.stp.jar` - Station Platform SDK
- `/system/framework/com.rokid.sdk.st2.gesture.jar` - Gesture Recognition SDK

### Native Libraries
- `libopenxr_rokid.so` - OpenXR runtime implementation
- `librokid_xr_jni.so` - XR JNI bindings
- `libyyss_xrruntime_rokid.so` - XR runtime support

### System Services
- RokidXRService - Core XR functionality
- RokidProjector - Display projection
- RokidVoiceCommand - Voice control
- RokidOpenxrRuntime - OpenXR support

## Development Capabilities

### Binary Compilation
- **Native ARM64**: Direct compilation for the device
- **Android Apps**: Full APK development support
- **OpenXR Apps**: AR/VR application development
- **Cross-platform**: Support for multiple architectures

### AR/XR Development
- **Unity Support**: Via UXR SDK
- **OpenXR Standard**: Full compliance
- **Gesture Recognition**: Built-in SDK support
- **Voice Commands**: Integrated voice control
- **Spatial Computing**: 3D interface development

### Graphics Support
- **GPU**: Adreno (Qualcomm)
- **OpenGL ES**: Full support
- **Vulkan**: Hardware accelerated
- **Display**: Multi-screen and spatial projection

## Usage Examples

### Compile Native Binary
```bash
# C/C++ program
clang -o myapp myapp.c
clang++ -std=c++17 -o myapp myapp.cpp

# With optimization
clang -O3 -march=native -o myapp myapp.c
```

### Build Android App
```bash
# Use aapt2 for resources
aapt2 compile --dir res/ -o compiled_res.zip
aapt2 link -o app.apk -I $PREFIX/share/android.jar compiled_res.zip --manifest AndroidManifest.xml
```

### Create AR Application
```bash
# Link against Rokid XR libraries
clang++ -o xrapp xrapp.cpp -lopenxr_rokid -lrokid_xr_jni
```

## System Properties
- Glass Serial: 1701082448002245
- GMS Support: Enabled
- OpenXR Runtime: Rokid implementation
- Multi-client IME: Supported
- Watermark: Enabled

## Notes for Development
1. The system runs in a Termux environment within Android
2. Full access to Android system libraries
3. Native ARM64 compilation is preferred
4. OpenXR is the recommended framework for AR apps
5. Voice and gesture SDKs are pre-installed
6. The device supports both 2D and 3D display modes
EOF < /dev/null
