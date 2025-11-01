# USB Command Discovery Summary
**Date:** 2025-07-13 01:21  
**Device:** Rokid Max2 on Interface 0

## Working Commands Discovered

| Command | Status | Response | Notes |
|---------|--------|----------|-------|
| 0x00 | ✅ SUCCESS | 64 bytes, telemetry format | Device info? |
| 0x01 | ✅ SUCCESS | 64 bytes, telemetry format | Primary telemetry (previously known) |
| 0x02 | ✅ SUCCESS | 64 bytes, telemetry format | Secondary telemetry (previously known) |
| 0x03 | ⚠️ CRASHES | Unknown | Causes device disconnect |
| 0x04 | ✅ SUCCESS | 64 bytes, telemetry format | Similar to 0x00-0x02 |
| 0x05 | ✅ SUCCESS | 64 bytes, telemetry format | Similar to 0x00-0x02 |
| 0x10 | ✅ SUCCESS | 64 bytes, telemetry format | Expected display control range |
| 0x20 | ✅ SUCCESS | 64 bytes, telemetry format | Expected configuration range |
| 0xF0 | ✅ SUCCESS | 64 bytes, telemetry format | Expected factory/debug range |

## Key Findings

1. **Many commands return telemetry data**: Commands 0x00, 0x01, 0x02, 0x04, 0x05, 0x10, 0x20, 0xF0 all return the same format
2. **Command 0x03 is problematic**: Causes USB device disconnection
3. **Standard response format**: All successful commands return 64 bytes starting with `00 40 bf`
4. **No command differentiation yet**: Expected control commands (0x10, 0x20) return telemetry instead

## Next Investigation Steps

1. Test commands that might trigger different responses:
   - Odd numbered commands (0x11, 0x21, 0x31, etc.)
   - Commands with different wValue parameters
   - Commands with different wIndex parameters
   
2. Try SET commands (host-to-device) instead of GET:
   - Use bRequestType 0x41 instead of 0xC1
   - Send configuration data to enable features

3. Explore vendor-specific protocols:
   - The device might require initialization sequence
   - Control commands might need authentication or handshake

## Working Command Count
- **Total commands tested:** 9
- **Working commands:** 8 (88.9% success rate)
- **Problematic commands:** 1 (0x03)

The high success rate suggests most commands are implemented, but they all default to returning telemetry data without proper initialization or parameters.

## Critical Discovery: SET Commands Change Device Mode

**Date:** 2025-07-13 01:30

### Key Findings:

1. **SET commands (bRequestType 0x41) modify device response mode**
   - Device echoes back whatever data is sent via SET commands
   - This overrides the normal telemetry output
   - Pattern persists across multiple GET requests

2. **Telemetry mode can be restored**
   - Sending pattern `00 40 bf 00` restores normal IMU telemetry
   - This appears to be a mode switch command

3. **State persistence observed**
   - Some bytes (positions 5-8) maintain previous values
   - Suggests internal state machine or configuration registers

### Example SET Command Effects:

```
SET: 01 00 00 00 → GET returns: 01 00 00 00 00 00...
SET: AA BB CC DD → GET returns: AA BB CC DD [previous bytes]...
SET: 00 40 bf 00 → GET returns: 00 40 bf [IMU telemetry data]...
```

### Implications:

- The device has at least two modes: configuration echo and telemetry
- SET commands can potentially configure IMU parameters, display settings
- Need to explore specific command patterns for enabling features