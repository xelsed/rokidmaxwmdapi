#!/bin/bash

# Complete Rokid Max2 Investigation Script
# Runs all low-level engineering tests to find real IMU data

echo "╔════════════════════════════════════════════════════════════╗"
echo "║   ROKID MAX2 COMPLETE LOW-LEVEL INVESTIGATION             ║"
echo "║   Finding the real IMU data location                      ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""

# Find device
DEVICE=$(termux-usb -l | grep -o "/dev/bus/usb/[0-9]*/[0-9]*" | head -1)

if [ -z "$DEVICE" ]; then
    echo "❌ No USB device found!"
    echo "   Please connect Rokid Max2 glasses"
    exit 1
fi

echo "✓ Found device: $DEVICE"
echo ""
echo "This will run 3 comprehensive tests:"
echo "  1. Interrupt endpoint test (ar-drivers-rs method)"
echo "  2. Sensor initialization test"
echo "  3. Deep packet analysis (from rokid2tests)"
echo ""
echo "Press Enter to start..."
read

# Create results directory
RESULTS_DIR="investigation_results_$(date +%Y%m%d_%H%M%S)"
mkdir -p "$RESULTS_DIR"

echo ""
echo "═══════════════════════════════════════════════════════════"
echo "TEST 1: Interrupt Endpoint Test"
echo "═══════════════════════════════════════════════════════════"
echo ""

termux-usb -e "./test_interrupt_endpoint" "$DEVICE" 2>&1 | tee "$RESULTS_DIR/01_interrupt_test.log"

echo ""
echo "Press Enter to continue to next test..."
read

echo ""
echo "═══════════════════════════════════════════════════════════"
echo "TEST 2: Sensor Initialization Test"
echo "═══════════════════════════════════════════════════════════"
echo ""

termux-usb -e "./test_sensor_initialization" "$DEVICE" 2>&1 | tee "$RESULTS_DIR/02_initialization_test.log"

echo ""
echo "Press Enter to continue to next test..."
read

echo ""
echo "═══════════════════════════════════════════════════════════"
echo "TEST 3: Deep Packet Analysis"
echo "═══════════════════════════════════════════════════════════"
echo ""
echo "ACTION REQUIRED: You'll need to physically move the glasses"
echo "Follow the on-screen instructions carefully"
echo ""

cd ../rokid2tests/protocol
termux-usb -e "./deep_packet_analyzer" "$DEVICE" 2>&1 | tee "../../rokidmaxwmdapi/$RESULTS_DIR/03_deep_analysis.log"
cd ../../rokidmaxwmdapi

echo ""
echo "╔════════════════════════════════════════════════════════════╗"
echo "║   ALL TESTS COMPLETE                                       ║"
echo "╚════════════════════════════════════════════════════════════╝"
echo ""
echo "Results saved to: $RESULTS_DIR/"
echo ""
echo "Generating summary..."

# Generate summary
cat > "$RESULTS_DIR/SUMMARY.md" << 'EOFSUM'
# Rokid Max2 Complete Investigation Results

## Tests Performed

1. **Interrupt Endpoint Test** - Tested 400Hz interrupt method (ar-drivers-rs)
2. **Sensor Initialization Test** - Checked if sensors need activation
3. **Deep Packet Analysis** - Scanned entire 512-byte packet

## Files Generated

- `01_interrupt_test.log` - Interrupt endpoint results
- `02_initialization_test.log` - Initialization test results
- `03_deep_analysis.log` - Deep packet analysis results
- `SUMMARY.md` - This file

## Analysis Instructions

Review each log file for:

### Interrupt Test (01_interrupt_test.log)
- Look for "GRAVITY FOUND!" markers
- Check which endpoints returned data
- Note any successful int16 or float readings

### Initialization Test (02_initialization_test.log)
- Check if any initialization command activated sensors
- Look for "SUCCESS! This initialization worked!"
- Note baseline readings vs post-init readings

### Deep Analysis (03_deep_analysis.log)
- Check "Motion Detection Test" section for gyroscope
- Look for magnetometer data at offsets 480-492
- Review "Searching for gravity vector" section

## Next Steps

Based on findings:

1. If gravity found → Document exact offset and format
2. If no gravity → Try different USB interface
3. If magnetometer works → Validate compass functionality
4. If gyroscope works → Test rotation detection

## Expected Results

✓ Magnetometer should be at offsets 480-492 (confirmed)
✓ Gyroscope should show changes during rotation
? Accelerometer location unknown - this is what we're finding!

EOFSUM

echo "✓ Summary created: $RESULTS_DIR/SUMMARY.md"
echo ""
echo "Review the logs in $RESULTS_DIR/ for detailed results"
echo ""
