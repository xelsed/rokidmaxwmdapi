# IMU API Server - Quick Reference Card

**Version 2.0** | **Port: 5000** | **Update Rate: 20Hz** | **Protocol: HTTP/REST**

---

## Endpoints Summary

| Endpoint | Method | Description | Response |
|----------|--------|-------------|----------|
| `/api/imu-data` | GET | Current IMU sensor data | JSON (200) |
| `/` | GET | Main HTML application | HTML (200) |
| `/<filename>` | GET | Static files (whitelisted) | File (200/404) |

---

## GET /api/imu-data

**Returns**: Real-time IMU sensor readings

```bash
curl http://localhost:5000/api/imu-data
```

**Response**:
```json
{
  "accel_x": 0.023,    // g (-4.0 to 4.0)
  "accel_y": -0.015,   // g
  "accel_z": 0.998,    // g (includes gravity)
  "gyro_x": -0.52,     // °/s (-1000 to 1000)
  "gyro_y": 0.31,      // °/s
  "gyro_z": -0.08,     // °/s
  "timestamp": 1730534412345,  // Unix ms
  "status": "running"  // "initializing" | "running" | "simulated"
}
```

---

## JavaScript Client

```javascript
// Async fetch
const response = await fetch('http://localhost:5000/api/imu-data');
const imu = await response.json();

// Poll at 20Hz
setInterval(async () => {
    const imu = await fetch('http://localhost:5000/api/imu-data')
        .then(r => r.json());
    console.log(`Accel: [${imu.accel_x}, ${imu.accel_y}, ${imu.accel_z}]`);
}, 50);  // 50ms = 20Hz
```

---

## Python Client

```python
import requests

# Single request
response = requests.get('http://localhost:5000/api/imu-data')
data = response.json()
print(f"Gyro: [{data['gyro_x']}, {data['gyro_y']}, {data['gyro_z']}]")

# Continuous polling
import time
while True:
    data = requests.get('http://localhost:5000/api/imu-data').json()
    print(f"Status: {data['status']}")
    time.sleep(0.05)  # 20Hz
```

---

## Status Field

| Value | Meaning |
|-------|---------|
| `"initializing"` | Server starting up |
| `"running"` | Real hardware data |
| `"simulated"` | Fallback mode (no hardware) |

---

## Data Ranges

| Field | Unit | Min | Max | Description |
|-------|------|-----|-----|-------------|
| `accel_*` | g | -4.0 | 4.0 | Acceleration (±4g range) |
| `gyro_*` | °/s | -1000 | 1000 | Angular velocity |
| `timestamp` | ms | 0 | ∞ | Unix timestamp |

---

## Coordinate System

```
     +Y (Up)
      |
      |
      +---- +X (Right)
     /
    /
  +Z (Forward)
```

**When wearing AR glasses**:
- Gravity: `accel_z ≈ -1.0g` or `accel_y ≈ -1.0g`
- Looking left: `gyro_y < 0`
- Tilting head: `gyro_x ≠ 0`

---

## Static Files

**Allowed files only** (whitelist):
- `waverider95.html`
- `waverider95-imu.js`
- `waverider95-audio.js`
- `waverider95-shaders.js`
- `buchla-252e-final.html`
- `quantum-vr-synth.html`
- `ar-music-fixed.html`

```bash
# Allowed
curl http://localhost:5000/waverider95.html  # ✅ 200

# Blocked
curl http://localhost:5000/../../../etc/passwd  # ❌ 404
```

---

## Security

- ✅ **File Whitelist**: Only specific files accessible
- ✅ **Path Validation**: Directory traversal blocked
- ✅ **CORS Enabled**: Cross-origin requests allowed
- ✅ **Logging**: Unauthorized attempts logged

---

## Performance

| Metric | Value |
|--------|-------|
| **CPU Usage** | ~13% (87% reduction) |
| **Memory** | ~50MB |
| **Latency** | <5ms |
| **Poll Rate** | 20Hz (50ms) |
| **Startup** | <1 second |

---

## Error Codes

| Code | Meaning |
|------|---------|
| `200` | Success |
| `400` | Invalid path |
| `404` | File not found |
| `500` | Server error |

---

## Deployment

```bash
# Start server
python3 imu_api_server.py

# Test endpoint
curl http://localhost:5000/api/imu-data | jq

# Watch continuously
watch -n 0.05 'curl -s http://localhost:5000/api/imu-data | jq .status'
```

---

## Health Check

```bash
# Check if server is responding
curl -I http://localhost:5000/api/imu-data

# Expected output:
# HTTP/1.1 200 OK
# Content-Type: application/json
```

---

## Logging

**Location**: `imu_server.log`

```bash
# View logs
tail -f imu_server.log

# Filter errors
grep ERROR imu_server.log

# Filter security events
grep "unauthorized" imu_server.log
```

---

## OpenAPI Spec

**File**: `openapi.yaml`

View in Swagger UI:
```bash
# Install swagger-ui
npm install -g swagger-ui

# Serve spec
swagger-ui serve openapi.yaml
```

---

## Examples Repository

| Example | File |
|---------|------|
| Full documentation | `API_DOCUMENTATION.md` |
| OpenAPI spec | `openapi.yaml` |
| Python tests | `test_imu_api_server.py` |
| C tests | `test_suite.c` |

---

## Support

- **Full Docs**: `API_DOCUMENTATION.md`
- **Tests**: Run `python3 test_imu_api_server.py`
- **Logs**: Check `imu_server.log`
- **Issues**: Review test results

---

**Quick Copy-Paste Commands**:

```bash
# Start server
python3 imu_api_server.py

# Test API
curl http://localhost:5000/api/imu-data

# Pretty print
curl -s http://localhost:5000/api/imu-data | jq

# Monitor status
watch -n 1 'curl -s http://localhost:5000/api/imu-data | jq .status'

# Check logs
tail -f imu_server.log
```
