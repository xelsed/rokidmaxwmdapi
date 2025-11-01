# Rokid Max2 Protocol Discovery Findings

## USB Device Information
- **Vendor ID**: 0x04D2 (Rokid Corporation Ltd.)
- **Product ID**: 0x2002 (Rokid Max2)
- **Serial**: 1701082448002245
- **Device Version**: 0200

## USB Interfaces Found

### Interface 0 & 1: Audio (Class 0x01)
- Standard USB Audio Class
- Claimed by `snd-usb-audio` driver
- Provides speakers and microphone access

### Interface 2: HID (Class 0x03)
- Human Interface Device class
- Should contain sensor data (IMU, buttons)
- Claimed by `usbfs` (userspace driver)
- NOT creating a /dev/hidraw device on Android

### Interface 3: Vendor-Specific (Class 0xFF)
- Custom Rokid protocol
- Likely for display control, configuration
- Also claimed by `usbfs`

## Why Sensors Aren't Accessible

1. **Android's usbfs driver** claims the HID interface but doesn't expose it as hidraw
2. **No permissions** - Would need root or special Android permissions
3. **Station 2 has custom software** that knows how to talk to these interfaces

## Protocol Hypothesis

Based on the API documentation, the protocol likely uses:

### HID Interface (Interface 2):
- Sensor data packets (IMU, magnetometer)
- Button events
- Proximity/ambient light data

### Vendor Interface (Interface 3):
- Display control commands ("RDSP" header)
- Configuration commands ("RCFG" header)
- Power management ("RPWR" header)

## To Access the Hardware

From Android, you would need:

1. **Root access** or special USB permissions
2. **Direct USB communication** using Android's USB Host API:
   ```java
   UsbManager usbManager = (UsbManager) getSystemService(Context.USB_SERVICE);
   UsbDevice device = // find device with VID 0x04D2, PID 0x2002
   UsbInterface hidInterface = device.getInterface(2);
   UsbInterface vendorInterface = device.getInterface(3);
   ```

3. **Implement the protocol**:
   - Send control commands to vendor interface
   - Read sensor data from HID interface
   - Parse according to packet structures in API docs

## Conclusion

The hardware IS there and accessible via USB, but:
- Android doesn't provide easy access without root
- The protocol is proprietary (though we've documented likely format)
- Station 2 has the necessary drivers/permissions pre-configured

This is why regular Android phones can only use the glasses as a display - they lack the software to communicate with the sensor and control interfaces.