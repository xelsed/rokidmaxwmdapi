#!/data/data/com.termux/files/usr/bin/bash
echo "USB FD test - Arguments: $@"
echo "Environment:"
env | grep -i usb
echo "File descriptor 3:"
ls -la /proc/$$/fd/3 2>&1