#!/data/data/com.termux/files/usr/bin/bash

# Alternative approach using Android system commands
echo "=== Rokid Telemetry via Android System ==="

# Check if we can access sensor data through Android's sensor service
echo -e "\n1. Checking Android sensor service:"
dumpsys sensorservice 2>&1 | grep -A5 -B5 "rokid\|04d2\|2002" || echo "No Rokid entries in sensorservice"

# Check input devices
echo -e "\n2. Checking input devices:"
getevent -l 2>&1 | grep -i "rokid\|hid" | head -10

# Check for any Rokid system properties
echo -e "\n3. Checking system properties:"
getprop | grep -i "rokid\|04d2" || echo "No Rokid properties found"

# Try to access through input event devices
echo -e "\n4. Scanning input event devices:"
for i in /dev/input/event*; do
    if [ -r "$i" ]; then
        echo -n "Checking $i: "
        timeout 0.1 cat "$i" 2>/dev/null | wc -c | xargs -I {} echo "{} bytes readable"
    fi
done

# Check for any virtual sensor devices
echo -e "\n5. Virtual sensors:"
ls -la /sys/class/input/*/device/name 2>/dev/null | while read f; do
    if [ -f "$f" ]; then
        name=$(cat "$f" 2>/dev/null)
        if [[ "$name" == *"rokid"* ]] || [[ "$name" == *"HID"* ]]; then
            echo "Found: $name at $f"
        fi
    fi
done

# Try Android's UsbManager via command line
echo -e "\n6. USB devices via service call:"
service call usb 8 2>&1 | head -20