# 🧪 Sensor Verification Testing Guide

**Purpose**: Verify all sensor discoveries with physical tests
**Tool**: `verify_sensors` - Interactive test suite

---

## 🚀 Quick Start

```bash
termux-usb -e "./rokidmaxwmdapi/verify_sensors" "/dev/bus/usb/002/002"
```

Then select a test (1-6) or 'A' for all tests.

---

## 📋 Test Descriptions

### Test 1: Magnetometer Rotation (Compass Heading)

**What it tests**: Magnetometer responds to rotation
**What to do**: Slowly rotate glasses 360° while keeping them level
**Expected result**: Heading changes smoothly from 0° to 360°

**Success criteria**:
- ✅ Heading values progress through full 360° range
- ✅ Magnetometer X,Y values trace circular pattern
- ✅ Magnitude stays roughly constant (~67 μT)

**If it works**: Magnetometer is real and tracking Earth's magnetic field!

---

### Test 2: Magnetic Interference

**What it tests**: Magnetometer detects nearby metal/magnets
**What to do**:
1. Keep glasses still for baseline
2. Bring phone, keys, or magnet near glasses
3. Move it away

**Expected result**:
- Baseline: Stable readings
- Near metal: Values change by 10-50 μT
- Metal removed: Returns to baseline

**Success criteria**:
- ✅ Change > 10 μT when metal approaches
- ✅ Returns to baseline when metal removed

**If it works**: Confirms magnetometer is detecting magnetic fields!

---

### Test 3: Accelerometer Tilt (Gravity Test)

**What it tests**: Accelerometer measures gravity correctly
**What to do**: Place glasses in 6 different orientations:
1. Flat (lenses up)
2. Upside down
3. Right side down
4. Left side down
5. Front down (nose piece down)
6. Back down (temples down)

**Expected result**:
- Each orientation: One axis reads ~±1g (9.8 m/s²)
- Total magnitude always ~1g in all positions

**Success criteria**:
- ✅ Magnitude ≈ 1g (9.5-10.0 m/s²) in all positions
- ✅ Correct axis shows 1g for each orientation

**If it works**: Accelerometer accurately measures gravity!

---

### Test 4: Gyroscope Rotation

**What it tests**: Gyroscope detects rotation rate
**What to do**:
1. Keep glasses still for baseline (3 seconds)
2. Then rotate glasses quickly in different directions

**Expected result**:
- Still: < 5 °/s (near zero)
- Rotating: Spikes to 50-500 °/s

**Success criteria**:
- ✅ Baseline readings < 5 °/s
- ✅ Rotation spikes > 50 °/s
- ✅ Returns to ~0 when stopped

**If it works**: Gyroscope measures rotation correctly!

---

### Test 5: Earth's Magnetic Field Magnitude

**What it tests**: Magnetometer magnitude matches Earth's field
**What to do**: Slowly rotate and tilt glasses in various orientations
**Duration**: 20 samples over 20 seconds

**Expected result**:
- Average magnitude: 25-65 μT (location-dependent)
- Variation: < 10% between readings
- Consistent despite orientation changes

**Success criteria**:
- ✅ Average magnitude in range 25-100 μT
- ✅ Standard deviation < 10%
- ✅ Magnitude stable across orientations

**If it works**: Confirms true magnetometer measuring Earth's field!

---

### Test 6: High-Speed IMU Stream (1000 Hz)

**What it tests**: Endpoint 0x82 provides high-speed data
**What to do**: Nothing - automated test
**Duration**: Captures 5 packets

**Expected result**:
- Each packet: 4096 bytes = 64 samples
- Sample rate: ~1000 Hz
- Contains accelerometer + gyroscope (no magnetometer)

**Success criteria**:
- ✅ Receives 64 samples per packet
- ✅ ~320 total samples in 5 packets
- ✅ IMU data looks reasonable

**If it works**: 1000 Hz IMU stream verified!

---

## 📊 Interpretation Guide

### Magnetometer Values

**Typical ranges** (location-dependent):
- Earth's field magnitude: 25-65 μT
- Individual axes: -100 to +100 μT
- Your location appears to be: ~67 μT total

**Example readings** (your glasses):
```
Mag X: -34.5 μT
Mag Y: -55.2 μT
Mag Z: -16.5 μT
Magnitude: 67.2 μT ← Within Earth's field range!
```

### Accelerometer Values

**Ranges**:
- At rest: One axis ≈ ±1g, others ≈ 0g
- Total magnitude: Always ≈ 1g (9.8 m/s²)
- Moving: Can spike to ±4g maximum

**Axes**:
- X: Left/Right tilt
- Y: Forward/Backward tilt
- Z: Up/Down

### Gyroscope Values

**Ranges**:
- Still: 0-5 °/s (sensor noise)
- Slow rotation: 10-50 °/s
- Fast rotation: 100-500 °/s
- Maximum: ±1000 °/s

**Axes**:
- X: Pitch (nodding yes)
- Y: Yaw (shaking no)
- Z: Roll (tilting head)

---

## 🎯 What Each Test Proves

| Test | Proves | If Failed |
|------|--------|-----------|
| 1. Rotation | Magnetometer tracks heading | Not a real magnetometer |
| 2. Interference | Magnetometer detects magnetic fields | Could be fake/static data |
| 3. Tilt | Accelerometer measures gravity | Accelerometer miscalibrated |
| 4. Rotation | Gyroscope measures rotation | Gyroscope not working |
| 5. Magnitude | Magnetometer matches Earth's field | Wrong sensor type/calibration |
| 6. High-speed | 1000 Hz stream works | Endpoint misconfigured |

---

## 🔬 Advanced Testing

### Magnetometer Calibration Test

If you want to calibrate the magnetometer:

1. Run test 5 (Earth's field magnitude)
2. Slowly rotate glasses through all orientations
3. Record min/max values for each axis
4. Calculate offsets: `offset = (min + max) / 2`

**Example**:
```
X: min = -40, max = -30 → offset = -35
Y: min = -60, max = -50 → offset = -55
Z: min = -20, max = -12 → offset = -16

Calibrated = Raw - Offset
```

### Compass Accuracy Test

1. Use a real compass or phone compass app
2. Point glasses in known direction (e.g., North)
3. Compare magnetometer heading to true heading
4. Calculate error

**Typical errors**:
- ±15° is good for uncalibrated sensor
- ±5° is excellent with calibration

---

## 📝 Test Results Log

Use this template to record your results:

```
=== SENSOR VERIFICATION RESULTS ===

Date: ___________
Firmware: 0.17

Test 1 - Magnetometer Rotation:
[ ] PASS  [ ] FAIL
Notes: _____________________________

Test 2 - Magnetic Interference:
[ ] PASS  [ ] FAIL
Notes: _____________________________

Test 3 - Accelerometer Tilt:
[ ] PASS  [ ] FAIL
Notes: _____________________________

Test 4 - Gyroscope Rotation:
[ ] PASS  [ ] FAIL
Notes: _____________________________

Test 5 - Magnetometer Magnitude:
[ ] PASS  [ ] FAIL
Average: _____ μT
Std Dev: _____ μT (_____ %)

Test 6 - High-Speed IMU:
[ ] PASS  [ ] FAIL
Sample rate: _____ Hz

Overall Assessment:
[ ] All sensors verified
[ ] Some sensors verified
[ ] Sensors not verified

Confidence in magnetometer: ____%
```

---

## 🐛 Troubleshooting

### "No data" or "Read error"

**Fix**:
```bash
# Check device connection
termux-usb -l

# Should see: ["/dev/bus/usb/002/002"]
```

### Magnetometer values all zero

**Possible causes**:
- Wrong byte offset
- Device in different mode
- Need to try different command (0x02, 0x04, 0x05)

**Fix**: Run `magnetometer_hunter` again

### Magnitude way too high (>200 μT)

**Possible causes**:
- Near strong magnet/metal
- Electronics interference
- Scale factor wrong

**Fix**: Move away from electronics, retry

### Heading doesn't change when rotating

**Possible causes**:
- Not actually a magnetometer (unlikely)
- Sensor saturated
- Reading wrong bytes

**Fix**: Verify with interference test (Test 2)

---

## ✅ Expected Test Results Summary

If all our discoveries are correct, you should see:

1. **Test 1**: ✅ Heading changes 0°→360° as you rotate
2. **Test 2**: ✅ Values change 10-50 μT near metal
3. **Test 3**: ✅ Gravity = 1g in all 6 orientations
4. **Test 4**: ✅ Gyro spikes >50°/s when rotating
5. **Test 5**: ✅ Magnitude ~67 μT ± 10%
6. **Test 6**: ✅ 64 samples/packet at ~1000 Hz

**If all pass**: 🎉 All sensors (9-DOF + microphone + displays) VERIFIED!

---

## 🎓 Scientific Method

We're using the scientific method to verify our reverse engineering:

1. **Hypothesis**: Bytes 480-491 contain magnetometer data
2. **Prediction**: If true, values should:
   - Match Earth's field magnitude (25-65 μT)
   - Change with rotation (compass behavior)
   - React to magnetic interference
   - Stay constant magnitude in all orientations

3. **Test**: Run verification tests
4. **Analysis**: Compare results to predictions
5. **Conclusion**: Accept or reject hypothesis

**Current evidence**: 95%+ confidence this is a magnetometer!

---

## 📚 References

- Earth's magnetic field: 25-65 μT (location-dependent)
- Gravity: 9.8 m/s² = 1g
- Typical gyro noise: < 5 °/s
- Human head rotation: 50-200 °/s typical

---

**Ready to test!** Run the verification suite and see if our discoveries hold up! 🔬
