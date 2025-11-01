#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>
#include <endian.h>

// IMU packet structure based on analysis
struct imu_packet {
    uint32_t timestamp;      // Microseconds since start
    int16_t accel_x;        // Raw accelerometer X
    int16_t accel_y;        // Raw accelerometer Y
    int16_t accel_z;        // Raw accelerometer Z
    int16_t gyro_x;         // Raw gyroscope X
    int16_t gyro_y;         // Raw gyroscope Y
    int16_t gyro_z;         // Raw gyroscope Z
    int16_t mag_x;          // Raw magnetometer X
    int16_t mag_y;          // Raw magnetometer Y
    int16_t mag_z;          // Raw magnetometer Z
    int16_t temperature;    // Temperature in 0.01°C
    uint8_t status;         // Status flags
    uint8_t sequence;       // Packet sequence number
    uint16_t crc16;         // CRC16 checksum
    uint8_t reserved[32];   // Reserved/padding to 64 bytes
} __attribute__((packed));

// Endianness conversion helpers
static inline int16_t convert_int16(int16_t value) {
#if __BYTE_ORDER == __LITTLE_ENDIAN
    return le16toh(value);
#else
    return be16toh(value);
#endif
}

static inline uint16_t convert_uint16(uint16_t value) {
#if __BYTE_ORDER == __LITTLE_ENDIAN
    return le16toh(value);
#else
    return be16toh(value);
#endif
}

static inline uint32_t convert_uint32(uint32_t value) {
#if __BYTE_ORDER == __LITTLE_ENDIAN
    return le32toh(value);
#else
    return be32toh(value);
#endif
}

// Scaling factors for ICM-42688 (typical values)
#define ACCEL_SCALE_2G  (2.0f / 32768.0f)      // ±2g range
#define ACCEL_SCALE_4G  (4.0f / 32768.0f)      // ±4g range
#define ACCEL_SCALE_8G  (8.0f / 32768.0f)      // ±8g range
#define ACCEL_SCALE_16G (16.0f / 32768.0f)     // ±16g range

#define GYRO_SCALE_250  (250.0f / 32768.0f)    // ±250°/s
#define GYRO_SCALE_500  (500.0f / 32768.0f)    // ±500°/s
#define GYRO_SCALE_1000 (1000.0f / 32768.0f)   // ±1000°/s
#define GYRO_SCALE_2000 (2000.0f / 32768.0f)   // ±2000°/s

#define MAG_SCALE       (4900.0f / 32768.0f)   // ±4900μT for AKM

// CRC16-CCITT
uint16_t calculate_crc16(uint8_t* data, int len) {
    uint16_t crc = 0xFFFF;
    
    for (int i = 0; i < len; i++) {
        crc ^= data[i] << 8;
        for (int j = 0; j < 8; j++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    
    return crc;
}

void decode_imu_packet(uint8_t* data, int len) {
    if (data == NULL) {
        fprintf(stderr, "ERROR: NULL data pointer\n");
        return;
    }

    if (len < (int)sizeof(struct imu_packet)) {
        fprintf(stderr, "ERROR: Packet too small (%d bytes, expected %zu)\n",
                len, sizeof(struct imu_packet));
        return;
    }

    // Validate memory alignment
    if (((uintptr_t)data % 2) != 0) {
        fprintf(stderr, "WARNING: Unaligned data pointer, may cause issues\n");
    }

    struct imu_packet* pkt = (struct imu_packet*)data;

    // Convert values with proper endianness
    uint32_t timestamp = convert_uint32(pkt->timestamp);
    int16_t accel_x = convert_int16(pkt->accel_x);
    int16_t accel_y = convert_int16(pkt->accel_y);
    int16_t accel_z = convert_int16(pkt->accel_z);
    int16_t gyro_x = convert_int16(pkt->gyro_x);
    int16_t gyro_y = convert_int16(pkt->gyro_y);
    int16_t gyro_z = convert_int16(pkt->gyro_z);
    int16_t mag_x = convert_int16(pkt->mag_x);
    int16_t mag_y = convert_int16(pkt->mag_y);
    int16_t mag_z = convert_int16(pkt->mag_z);
    int16_t temperature = convert_int16(pkt->temperature);
    uint16_t crc16 = convert_uint16(pkt->crc16);

    printf("\n=== IMU Packet Decode ===\n");
    printf("Timestamp: %u μs (%.3f s)\n", timestamp, timestamp / 1000000.0);
    printf("Sequence: %u\n", pkt->sequence);
    printf("Status: 0x%02X\n", pkt->status);

    // Decode accelerometer (assuming ±4g range)
    float ax = accel_x * ACCEL_SCALE_4G;
    float ay = accel_y * ACCEL_SCALE_4G;
    float az = accel_z * ACCEL_SCALE_4G;
    
    printf("\nAccelerometer:\n");
    printf("  Raw: X=%6d Y=%6d Z=%6d\n", accel_x, accel_y, accel_z);
    printf("  G:   X=%7.3f Y=%7.3f Z=%7.3f\n", ax, ay, az);
    printf("  Magnitude: %.3f g\n", sqrt(ax*ax + ay*ay + az*az));

    // Decode gyroscope (assuming ±1000°/s range)
    float gx = gyro_x * GYRO_SCALE_1000;
    float gy = gyro_y * GYRO_SCALE_1000;
    float gz = gyro_z * GYRO_SCALE_1000;

    printf("\nGyroscope:\n");
    printf("  Raw: X=%6d Y=%6d Z=%6d\n", gyro_x, gyro_y, gyro_z);
    printf("  °/s: X=%7.1f Y=%7.1f Z=%7.1f\n", gx, gy, gz);
    printf("  Magnitude: %.1f °/s\n", sqrt(gx*gx + gy*gy + gz*gz));

    // Decode magnetometer
    float mx = mag_x * MAG_SCALE;
    float my = mag_y * MAG_SCALE;
    float mz = mag_z * MAG_SCALE;

    printf("\nMagnetometer:\n");
    printf("  Raw: X=%6d Y=%6d Z=%6d\n", mag_x, mag_y, mag_z);
    printf("  μT:  X=%7.1f Y=%7.1f Z=%7.1f\n", mx, my, mz);
    printf("  Magnitude: %.1f μT\n", sqrt(mx*mx + my*my + mz*mz));

    // Temperature
    float temp = temperature / 100.0f;
    printf("\nTemperature: %.2f°C\n", temp);
    
    // Calculate orientation (simple)
    float pitch = atan2(-ax, sqrt(ay*ay + az*az)) * 180.0 / M_PI;
    float roll = atan2(ay, az) * 180.0 / M_PI;
    float yaw = atan2(my, mx) * 180.0 / M_PI;
    
    printf("\nOrientation (estimated):\n");
    printf("  Pitch: %.1f°\n", pitch);
    printf("  Roll:  %.1f°\n", roll);
    printf("  Yaw:   %.1f° (magnetic)\n", yaw);
    
    // Verify CRC
    uint16_t calc_crc = calculate_crc16(data, len - 2);
    printf("\nCRC16: 0x%04X (calculated: 0x%04X) %s\n",
           crc16, calc_crc,
           (crc16 == calc_crc) ? "VALID" : "INVALID");
}

void analyze_imu_stream(uint8_t* data, int len) {
    printf("\n=== IMU Stream Analysis ===\n");
    printf("Total bytes: %d\n", len);
    
    // Look for packet boundaries
    int packet_size = 64;
    int num_packets = len / packet_size;
    
    printf("Potential packets: %d\n", num_packets);
    
    // Analyze each potential packet
    for (int i = 0; i < num_packets; i++) {
        printf("\n--- Packet %d ---\n", i);
        decode_imu_packet(&data[i * packet_size], packet_size);
        
        // Check for data rate
        if (i > 0) {
            struct imu_packet* curr = (struct imu_packet*)&data[i * packet_size];
            struct imu_packet* prev = (struct imu_packet*)&data[(i-1) * packet_size];
            
            uint32_t dt = curr->timestamp - prev->timestamp;
            if (dt > 0) {
                float rate = 1000000.0f / dt;
                printf("Data rate: %.1f Hz (Δt = %u μs)\n", rate, dt);
            }
        }
    }
}

void generate_test_patterns() {
    printf("\n=== Testing Different Scaling Factors ===\n");
    
    int16_t test_accel = 16384;  // Half scale
    printf("\nAccel value %d with different scales:\n", test_accel);
    printf("  ±2g:  %.3f g\n", test_accel * ACCEL_SCALE_2G);
    printf("  ±4g:  %.3f g\n", test_accel * ACCEL_SCALE_4G);
    printf("  ±8g:  %.3f g\n", test_accel * ACCEL_SCALE_8G);
    printf("  ±16g: %.3f g\n", test_accel * ACCEL_SCALE_16G);
    
    int16_t test_gyro = 16384;
    printf("\nGyro value %d with different scales:\n", test_gyro);
    printf("  ±250°/s:  %.1f °/s\n", test_gyro * GYRO_SCALE_250);
    printf("  ±500°/s:  %.1f °/s\n", test_gyro * GYRO_SCALE_500);
    printf("  ±1000°/s: %.1f °/s\n", test_gyro * GYRO_SCALE_1000);
    printf("  ±2000°/s: %.1f °/s\n", test_gyro * GYRO_SCALE_2000);
}

int main() {
    printf("=== Rokid Max2 IMU Data Decoder ===\n");
    printf("ICM-42688 + AKM Magnetometer Analysis\n");
    
    // Test with sample data
    uint8_t sample_data[64] = {
        // Timestamp (4 bytes)
        0x40, 0x42, 0x0F, 0x00,  // 1000000 μs = 1 second
        // Accel X,Y,Z (6 bytes)
        0x00, 0x10,  // 4096
        0x00, 0x08,  // 2048
        0x00, 0x40,  // 16384
        // Gyro X,Y,Z (6 bytes)
        0x00, 0x04,  // 1024
        0x00, 0x02,  // 512
        0x00, 0x01,  // 256
        // Mag X,Y,Z (6 bytes)
        0x00, 0x20,  // 8192
        0x00, 0x10,  // 4096
        0x00, 0x08,  // 2048
        // Temperature (2 bytes)
        0xC4, 0x09,  // 2500 = 25.00°C
        // Status, sequence
        0x01, 0x42,
        // CRC16
        0x00, 0x00,
        // Padding
        0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0
    };
    
    // Calculate and set CRC
    uint16_t crc = calculate_crc16(sample_data, 62);
    sample_data[62] = crc >> 8;
    sample_data[63] = crc & 0xFF;
    
    printf("\n=== Sample Data Analysis ===\n");
    decode_imu_packet(sample_data, sizeof(sample_data));
    
    // Test different scaling factors
    generate_test_patterns();
    
    // Try to read actual IMU data
    printf("\n\n=== Attempting to Read Live IMU Data ===\n");
    
    FILE* f = fopen("/sys/bus/iio/devices/iio:device0/in_accel_x_raw", "r");
    if (f) {
        int value;
        if (fscanf(f, "%d", &value) == 1) {
            printf("Found IIO accelerometer X: %d\n", value);
        }
        fclose(f);
    } else {
        printf("No IIO devices found - need USB access for IMU data\n");
    }
    
    return 0;
}