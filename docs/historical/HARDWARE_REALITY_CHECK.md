# Rokid Max2 Hardware Reality Check

## Important Clarification

The Rokid Max2 glasses are **NOT** a display device themselves. They are:

1. **DisplayPort passthrough glasses** - They receive video from Station 2 or PC
2. **IMU sensor package** - Provides head tracking data
3. **Possible hidden cameras** - For 6DOF tracking (unconfirmed)

## What the USB Interface Actually Controls

### Confirmed Components:
- **IMU sensors** (accelerometer, gyroscope, magnetometer) - Working at 220Hz
- **Firmware** - Version 0.17 confirmed via command 0x82
- **Memory/pointers** - Extended data shows ARM memory addresses

### What Commands CANNOT Control:
- ❌ Display brightness - No display to control
- ❌ 3D mode switching - Handled by video source
- ❌ IPD adjustment - Physical/mechanical, not electronic
- ❌ Screen content - Just shows DisplayPort input

### Actual Control Possibilities:
1. **Sensor calibration** - Command 0xA0 changed status bytes
2. **Power modes** - May affect sensor sampling
3. **LED indicators** - If present
4. **Camera enable** - If hidden cameras exist
5. **Tracking modes** - 3DOF vs 6DOF switching

## The Station 2 Role

Station 2 provides:
- The actual displays/screens
- Video processing for 3D
- Takes IMU data from glasses
- Potentially processes camera data for 6DOF

## Corrected Understanding

The USB commands we've been testing affect:
- ✅ Sensor configuration
- ✅ Data streaming formats  
- ✅ Internal state/modes
- ❌ Visual display (no display in glasses)

## Next Focus

Should explore:
1. What the memory addresses in extended data point to
2. Whether cameras can be activated
3. How Station 2 achieves 6DOF (external cameras?)
4. Sensor calibration sequences

The glasses are primarily a sensor package with video passthrough, not a display device.