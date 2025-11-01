# Complete USB Exploration Summary - Rokid Max2

## Device Architecture (Corrected Understanding)
- **Rokid Max2**: AR glasses with built-in displays (micro-OLED or similar)
- **Station 2**: Linux processing box that sends video to glasses
- **Display Control**: Via HDMI/DisplayPort, NOT USB
- **USB Interface**: For IMU sensors and device configuration

## USB Protocol Findings

### Working Commands
| Command | Function | Response |
|---------|----------|----------|
| 0x00-0x02 | Telemetry data | `00 40 bf` + IMU data (currently zeros) |
| 0x04-0x05 | Telemetry variants | Same format |
| 0x10, 0x20 | Configuration | Accept SET commands |
| 0x80 | Status/Info | Returns telemetry |
| 0x81, 0xF0 | Version | Returns "0.17" |
| 0x03 | **AVOID** | Causes USB disconnect/crash |

### SET Command Protocol
- **Two Modes**:
  1. **Config Echo**: Device echoes whatever you send
  2. **Telemetry Mode**: Returns IMU data with header `00 40 bf`
- **Mode Switch**: Send `00 40 bf 00` to return to telemetry

### Extended Data Format
- Standard: 64 bytes
- Extended: Up to 512 bytes
- Contains ARM SRAM addresses (0x20000500 range)
- Incrementing counter at bytes 64-67

### Key Discoveries
1. **IMU Currently Inactive**: All sensor data returns zeros
2. **No Camera Access**: No video endpoints found via USB
3. **Memory Pointers**: Extended data contains firmware memory addresses
4. **Bulk Endpoints Busy**: Claimed by Android system
5. **Display Control**: Not possible via USB (uses HDMI/DP)

## What Works
✅ USB communication established  
✅ Version query (firmware 0.17)  
✅ Telemetry format understood  
✅ SET/GET command protocol mapped  
✅ Extended data format discovered  

## What Doesn't Work
❌ IMU activation (returns zeros)  
❌ Display control (wrong interface)  
❌ Camera access (if cameras exist)  
❌ 6DOF tracking (needs Station 2?)  
❌ Bulk endpoint access (Android claimed)  

## Likely Explanations

### Why IMU Returns Zeros:
1. **Requires Station 2**: Full activation may need handshake with Station 2
2. **Power Management**: Sensors in low-power mode without Station 2
3. **Missing Init Sequence**: Complex initialization we haven't discovered
4. **Hardware Protection**: Sensors disabled for power saving

### Why No Display Control:
- Displays controlled via HDMI/DisplayPort DDC/CI
- USB only handles sensors and configuration
- This is standard for display devices

### Why No Camera Access:
- May not have cameras (just IMU)
- Cameras might be in Station 2, not glasses
- Or require specific unlock sequence

## Implementation Recommendations

### For Windows Driver:
1. Use version check (0x81) to verify connection
2. Implement telemetry mode switching
3. Parse extended format for future features
4. Accept that display control is via HDMI
5. Focus on IMU data once activation is solved

### For Full Functionality:
- Need to reverse engineer Station 2 communication
- Monitor USB traffic when Station 2 connected
- May require signed commands or authentication

## Conclusion

The Rokid Max2 is well-designed AR glasses where:
- USB provides sensor data and configuration
- HDMI/DP handles all display functions
- Full features (6DOF, cameras) likely need Station 2

We've mapped the USB protocol comprehensively, but activating the IMU sensors requires either Station 2 or an undiscovered initialization sequence. The hardware is capable, just protected/power-managed when used standalone.