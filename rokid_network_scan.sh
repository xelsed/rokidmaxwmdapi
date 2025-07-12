#!/data/data/com.termux/files/usr/bin/bash

echo "=== Scanning for Rokid Network Services ==="

# Check if device creates network interface
echo "1. Network interfaces:"
ip link show | grep -v "lo\|wlan0" | head -10

# Check for any new routes
echo -e "\n2. Routing table:"
ip route | grep -v "wlan0\|default"

# Check for listening ports that might be Rokid
echo -e "\n3. Listening ports:"
netstat -tln 2>/dev/null | grep -v "127.0.0.1" | head -10

# Check mDNS/Bonjour services
echo -e "\n4. mDNS services:"
timeout 2 cat /proc/net/tcp | grep -v "0100007F" | head -10

# Check for any Rokid-related network services
echo -e "\n5. Active connections:"
ss -tan | grep -v "127.0.0.1" | head -10