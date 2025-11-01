# USB Vendor Command Scan Discovery

## Key Finding: Interface Matters!

**Issue Discovered:** The complete vendor command scan failed to find working commands 0x01 and 0x02, which we know work.

**Root Cause:** Interface targeting error
- Scanner used: `wIndex = 0x0003` (Interface 3 - vendor-specific)
- Working commands use: `wIndex = 0x0000` (Interface 0 - audio control)

## Corrected Understanding

The vendor commands that work are actually sent to the **audio control interface**, not the vendor-specific interface:

```c
// WRONG (what we tested):
ctrl.wIndex = 0x0003;  // Interface 3 (vendor) - BLOCKED

// CORRECT (what actually works):
ctrl.wIndex = 0x0000;  // Interface 0 (audio control) - ACCESSIBLE
```

## Implications

This explains why commands 0x01/0x02 work without root:
- Audio interfaces are accessible via standard USB Audio Class drivers
- Vendor commands are multiplexed through the audio control interface
- True vendor interface (Interface 3) requires special permissions

## Next Steps

1. Re-run scan targeting Interface 0 (audio control)
2. Test Interface 1 (audio streaming) as well
3. Document which interfaces support vendor commands
4. Update protocol documentation with correct interface mapping