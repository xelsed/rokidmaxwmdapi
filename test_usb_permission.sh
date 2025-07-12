#\!/bin/bash
echo "Testing Rokid telemetry with USB permission..."
termux-usb -l  < /dev/null |  grep -q "/dev/bus/usb" && {
    DEV=$(termux-usb -l | jq -r ".[0]")
    echo "Found device: $DEV"
    echo "Requesting permission for rokid_telemetry_nonroot..."
    termux-usb -r "$DEV" "./rokid_telemetry_nonroot"
} || echo "No USB devices found"
