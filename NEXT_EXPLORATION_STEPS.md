# Next Steps for Rokid Max2 Exploration

## Corrected Understanding
- Rokid Max2 **HAS built-in displays** (I was wrong!)
- Station 2 is a Linux box that processes and sends video
- Display control should be possible, we just haven't found how

## Why Display Control Failed - Hypotheses:

### 1. **DisplayPort DDC/CI Control**
The displays might be controlled via the DisplayPort connection, not USB:
- DDC/CI (Display Data Channel Command Interface) 
- Uses I2C over DisplayPort pins
- Would explain why USB commands don't affect display

### 2. **Protected/Locked Commands**
- May need authentication handshake with Station 2
- Could require specific initialization sequence
- Might use encryption or signed commands

### 3. **Different Protocol Layer**
- Could use HID reports instead of vendor commands
- Might need specific report descriptors
- May require endpoint transfers, not control transfers

### 4. **Hardware Design**
- Display controller might be separate from USB controller
- Could be hardwired to DisplayPort only
- USB might only handle sensors, not displays

## Suggested Next Explorations:

### 1. **Monitor USB During Station 2 Use**
- Use USB packet capture while Station 2 is connected
- See what commands Station 2 sends
- Identify initialization sequence

### 2. **Explore DisplayPort Connection**
- Check if DDC/CI commands work over DisplayPort
- Use tools like `ddcutil` on Linux
- Monitor DisplayPort AUX channel

### 3. **Reverse Engineer Firmware**
- The SRAM addresses (0x20000500) might contain display code
- Extended telemetry might include display status
- Memory dump could reveal command structures

### 4. **Check Other Endpoints**
- We focused on control transfers
- Try bulk or interrupt endpoints
- Check if there are hidden interfaces

### 5. **Physical Testing**
- Try commands while watching for ANY change:
  - LED indicators
  - Power consumption
  - Heat generation
  - Any subtle display effects

## The Big Picture:

The Rokid Max2 is clearly more capable than standard usage shows:
- Built-in displays that should be controllable
- High-rate IMU for tracking
- Possible hidden cameras
- Extended telemetry with memory access

We just need to find the right protocol to unlock these features!