# Rokid Max AR Glasses Telemetry Access Guide

## Overview

The Rokid Station 2 and Max AR glasses provide comprehensive telemetry data through multiple interfaces:

1. **Android Sensor Framework** - Standard IMU and motion sensors
2. **OpenXR Extensions** - Head tracking and spatial pose data
3. **Rokid SDK** - Gesture recognition and advanced features
4. **XRBIS Service** - SLAM and marker tracking

## Available Sensors

The system has **34 sensors** available, including:

### Core IMU Sensors
- **Accelerometer** (ICM4x6xx) - 3-axis acceleration data at up to 200Hz
- **Gyroscope** (ICM4x6xx) - 3-axis rotation rate at up to 200Hz
- **Magnetometer** (AK0991x) - 3-axis magnetic field at up to 100Hz

### Derived Motion Sensors
- **Gravity** - Gravity vector (filtered from accelerometer)
- **Linear Acceleration** - Acceleration without gravity
- **Rotation Vector** - Device orientation as quaternion
- **Game Rotation Vector** - Rotation without magnetometer

### Motion Detection
- **Step Detector/Counter** - Pedometer functionality
- **Significant Motion** - Large movement detection
- **Stationary/Motion Detect** - Movement state detection
- **Device Orientation** - Portrait/landscape detection
- **Tilt Detector** - Device tilt events

## Accessing Telemetry Data

### Method 1: Android Sensor API (C/C++)

```c
#include <android/sensor.h>
#include <android/looper.h>

// Get sensor manager
ASensorManager* manager = ASensorManager_getInstanceForPackage("com.termux");

// Get sensor
const ASensor* accel = ASensorManager_getDefaultSensor(
    manager, ASENSOR_TYPE_ACCELEROMETER);

// Create event queue
ALooper* looper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
ASensorEventQueue* queue = ASensorManager_createEventQueue(
    manager, looper, 0, NULL, NULL);

// Enable and read
ASensorEventQueue_enableSensor(queue, accel);
ASensorEventQueue_setEventRate(queue, accel, 50000); // 20Hz

ASensorEvent event;
while (ASensorEventQueue_getEvents(queue, &event, 1) > 0) {
    printf("Accel: X=%.2f, Y=%.2f, Z=%.2f\n",
        event.acceleration.x,
        event.acceleration.y,
        event.acceleration.z);
}
```

### Method 2: OpenXR Extensions (for head tracking)

The Rokid OpenXR runtime provides additional pose tracking functions:

```c
// Rokid-specific OpenXR extensions
xrGetHeadPoseRHS()          // Head pose in right-hand system
xrGetPhonePose()            // Phone/Station2 pose
xrGetCameraPhysicsPose()    // Camera pose data
xrGetHistoryPose()          // Historical pose data

// Hand tracking
xrCreateHandTrackerEXT()    // Create hand tracker
xrOpenGestureTracker()      // Gesture recognition
```

### Method 3: Java/Android (using Rokid SDK)

```java
// Access via Rokid SDK JARs
// /system/framework/com.rokid.sdk.stp.jar
// /system/framework/com.rokid.sdk.st2.gesture.jar

// These provide gesture recognition and spatial tracking APIs
```

### Method 4: XRBIS Service

Configuration at `/system/etc/xrbis-config.json` enables:
- SLAM (Simultaneous Localization and Mapping)
- Marker tracking
- Gesture tracking with 21/26 skeleton points
- Mapping capabilities

## Sensor Data Format

### Accelerometer/Gyroscope/Magnetometer
- 3-axis vector data (X, Y, Z)
- Accelerometer: m/s²
- Gyroscope: rad/s
- Magnetometer: μT (microtesla)

### Rotation Vectors
- Quaternion format (X, Y, Z, W)
- Unit quaternion representing device orientation

### Uncalibrated Sensors
- 6 values: X, Y, Z (raw) + X_bias, Y_bias, Z_bias
- Provides both raw and calibrated data

## Compilation

To compile telemetry applications:

```bash
# For C/C++ with Android sensor API
clang -o app app.c -landroid

# For OpenXR applications
clang++ -o xrapp xrapp.cpp -lopenxr_rokid -lrokid_xr_jni

# With optimization
clang -O3 -march=native -o app app.c -landroid
```

## Performance Considerations

1. **Sensor Rates**: 
   - IMU sensors support up to 200Hz
   - Higher rates increase power consumption
   - Use appropriate rate for your application

2. **Multiple Sensors**:
   - Can enable multiple sensors simultaneously
   - Events arrive asynchronously
   - Use event timestamps for synchronization

3. **Power Management**:
   - Wakeup vs Non-wakeup sensor variants
   - Choose based on background operation needs

## Example Programs

1. `sensor_test.c` - Basic accelerometer reading
2. `rokid_telemetry.c` - Comprehensive sensor monitoring

Both programs demonstrate proper sensor initialization, event handling, and data reading patterns.

## Troubleshooting

1. **Permission Issues**: Some system services require elevated permissions
2. **Sensor Availability**: Not all standard Android sensors may be physically present
3. **Rate Limits**: Actual sensor rates may be limited by hardware capabilities

## Summary

The Rokid Station 2 provides rich telemetry data through standard Android sensors and Rokid-specific extensions. The combination of IMU data, head tracking, gesture recognition, and SLAM capabilities enables sophisticated AR applications with full spatial awareness.