#!/data/data/com.termux/files/usr/bin/bash

echo "=== Rokid USB Telemetry Wrapper ==="
echo "Requesting USB permission..."

# Get the USB device path
USB_PATH="/dev/bus/usb/002/002"

# Use termux-usb to execute our program with the file descriptor
termux-usb -e "./rokid_telemetry_fd" "$USB_PATH"