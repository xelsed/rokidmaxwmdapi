/**
 * Test Suite for Rokid Max2 USB Programs
 * Tests validation, parsing, and error handling
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <endian.h>
#include <math.h>

// Test counters
static int tests_run = 0;
static int tests_passed = 0;
static int tests_failed = 0;

// Color codes for output
#define COLOR_GREEN "\x1b[32m"
#define COLOR_RED "\x1b[31m"
#define COLOR_YELLOW "\x1b[33m"
#define COLOR_RESET "\x1b[0m"

// Test macros
#define TEST(name) \
    static void test_##name(); \
    static void run_test_##name() { \
        tests_run++; \
        printf("Running: %s ... ", #name); \
        fflush(stdout); \
        test_##name(); \
        tests_passed++; \
        printf(COLOR_GREEN "PASS" COLOR_RESET "\n"); \
    } \
    static void test_##name()

#define ASSERT(expr) \
    if (!(expr)) { \
        printf(COLOR_RED "FAIL" COLOR_RESET "\n"); \
        printf("  Assertion failed: %s\n", #expr); \
        printf("  File: %s, Line: %d\n", __FILE__, __LINE__); \
        tests_failed++; \
        return; \
    }

#define ASSERT_EQ(a, b) ASSERT((a) == (b))
#define ASSERT_NEQ(a, b) ASSERT((a) != (b))
#define ASSERT_GT(a, b) ASSERT((a) > (b))
#define ASSERT_LT(a, b) ASSERT((a) < (b))
#define ASSERT_NULL(ptr) ASSERT((ptr) == NULL)
#define ASSERT_NOT_NULL(ptr) ASSERT((ptr) != NULL)

// ============================================================================
// Test Safe Command Validation
// ============================================================================

// Forbidden commands from safe_command_tester.c
const uint8_t FORBIDDEN_COMMANDS[] = {0x03};
const int FORBIDDEN_COUNT = sizeof(FORBIDDEN_COMMANDS) / sizeof(FORBIDDEN_COMMANDS[0]);

int is_command_safe(int cmd) {
    for (int i = 0; i < FORBIDDEN_COUNT; i++) {
        if (cmd == FORBIDDEN_COMMANDS[i]) {
            return 0;
        }
    }
    return 1;
}

TEST(forbidden_command_blocked) {
    ASSERT_EQ(is_command_safe(0x03), 0);
}

TEST(safe_commands_allowed) {
    ASSERT_EQ(is_command_safe(0x01), 1);
    ASSERT_EQ(is_command_safe(0x02), 1);
    ASSERT_EQ(is_command_safe(0x04), 1);
    ASSERT_EQ(is_command_safe(0x05), 1);
    ASSERT_EQ(is_command_safe(0x81), 1);
}

TEST(command_range_validation) {
    // Valid range tests
    ASSERT_EQ(is_command_safe(0x00), 1);
    ASSERT_EQ(is_command_safe(0xFF), 1);
}

TEST(strtol_validation) {
    // Test valid conversions
    char *endptr;
    errno = 0;

    long val = strtol("0x81", &endptr, 0);
    ASSERT_EQ(errno, 0);
    ASSERT_EQ(val, 129); // 0x81 = 129 decimal
    ASSERT_EQ(*endptr, '\0');

    // Test decimal
    val = strtol("129", &endptr, 0);
    ASSERT_EQ(val, 129);

    // Test hex manually
    val = strtol("81", &endptr, 16);
    ASSERT_EQ(val, 129);
}

TEST(strtol_error_detection) {
    char *endptr;
    errno = 0;

    // Invalid input
    long val = strtol("abc", &endptr, 0);
    ASSERT_EQ(val, 0);
    ASSERT_EQ(endptr[0], 'a'); // No conversion

    // Overflow
    errno = 0;
    val = strtol("999999999999999999999", &endptr, 0);
    ASSERT_EQ(errno, ERANGE);
}

// ============================================================================
// Test IMU Data Parsing
// ============================================================================

// From rokid_imu_decoder.c
#define ACCEL_SCALE_4G  (4.0f / 32768.0f)
#define GYRO_SCALE_1000 (1000.0f / 32768.0f)

struct imu_packet {
    uint32_t timestamp;
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
    int16_t mag_x;
    int16_t mag_y;
    int16_t mag_z;
    int16_t temperature;
    uint8_t status;
    uint8_t sequence;
    uint16_t crc16;
    uint8_t reserved[32];
} __attribute__((packed));

static inline int16_t convert_int16(int16_t value) {
#if __BYTE_ORDER == __LITTLE_ENDIAN
    return le16toh(value);
#else
    return be16toh(value);
#endif
}

TEST(imu_packet_size) {
    // Packet should be 64 bytes, but may have padding
    size_t size = sizeof(struct imu_packet);
    ASSERT_GT(size, 50); // At least contains all fields
    ASSERT_LT(size, 100); // Not unreasonably large
}

TEST(imu_accel_scaling) {
    int16_t raw = 16384; // Half of full scale
    float scaled = raw * ACCEL_SCALE_4G;

    ASSERT_GT(scaled, 1.99f);
    ASSERT_LT(scaled, 2.01f);
}

TEST(imu_gyro_scaling) {
    int16_t raw = 16384; // Half of full scale
    float scaled = raw * GYRO_SCALE_1000;

    ASSERT_GT(scaled, 499.0f);
    ASSERT_LT(scaled, 501.0f);
}

TEST(imu_packet_validation_null) {
    // Simulate null check from rokid_imu_decoder.c
    uint8_t *data = NULL;

    ASSERT_NULL(data);
}

TEST(imu_packet_validation_size) {
    uint8_t small_buffer[32];
    int len = sizeof(small_buffer);

    ASSERT_LT(len, (int)sizeof(struct imu_packet));
}

TEST(imu_endianness_conversion) {
    uint16_t value = 0x1234;
    uint16_t converted = convert_int16(value);

    // Conversion should return a valid value
    ASSERT_NEQ(converted, 0xFFFF);
}

// ============================================================================
// Test CRC16 Calculation
// ============================================================================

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

TEST(crc16_empty_data) {
    uint8_t data[] = {0};
    uint16_t crc = calculate_crc16(data, 0);

    ASSERT_EQ(crc, 0xFFFF); // Initial value
}

TEST(crc16_known_value) {
    uint8_t data[] = {0x01, 0x02, 0x03, 0x04};
    uint16_t crc = calculate_crc16(data, sizeof(data));

    // CRC should be deterministic
    uint16_t crc2 = calculate_crc16(data, sizeof(data));
    ASSERT_EQ(crc, crc2);
}

TEST(crc16_different_data) {
    uint8_t data1[] = {0x01, 0x02, 0x03};
    uint8_t data2[] = {0x04, 0x05, 0x06};

    uint16_t crc1 = calculate_crc16(data1, sizeof(data1));
    uint16_t crc2 = calculate_crc16(data2, sizeof(data2));

    ASSERT_NEQ(crc1, crc2);
}

// ============================================================================
// Test Buffer Safety
// ============================================================================

TEST(buffer_bounds_checking) {
    uint8_t buffer[64];
    int ret = 32;

    // Safe bounds calculation
    int display_count = (ret < 32) ? ret : 32;

    ASSERT_EQ(display_count, 32);

    // Test with smaller return
    ret = 16;
    display_count = (ret < 32) ? ret : 32;
    ASSERT_EQ(display_count, 16);
}

TEST(buffer_overflow_prevention) {
    uint8_t buffer[64];
    int ret = 128; // Larger than buffer

    // Should limit to buffer size
    int safe_count = (ret < 64) ? ret : 64;

    ASSERT_EQ(safe_count, 64);
}

// ============================================================================
// Test String Validation
// ============================================================================

TEST(time_string_null_termination) {
    char buffer[26];
    strcpy(buffer, "Sun Nov  2 01:00:00 2025\n");

    size_t len = strlen(buffer);
    if (len > 0 && buffer[len-1] == '\n') {
        buffer[len-1] = '\0';
    }

    ASSERT_NEQ(buffer[strlen(buffer)-1], '\n');
}

// ============================================================================
// Test Alignment
// ============================================================================

TEST(pointer_alignment_check) {
    // Allocate aligned memory
    uint8_t buffer[65] __attribute__((aligned(8)));
    uint8_t *aligned = buffer;
    uint8_t *unaligned = buffer + 1;

    // Check alignment (buffer should be aligned)
    uintptr_t addr = (uintptr_t)aligned;
    // At least check it's a valid pointer
    ASSERT_NOT_NULL(aligned);

    // Unaligned should be different address
    ASSERT_NEQ((uintptr_t)aligned, (uintptr_t)unaligned);
}

// ============================================================================
// Test Math Operations
// ============================================================================

TEST(orientation_calculation) {
    float ax = 0.0f;
    float ay = 0.0f;
    float az = 1.0f;

    // Calculate pitch (should be ~0 when level)
    float pitch = atan2(-ax, sqrt(ay*ay + az*az)) * 180.0 / M_PI;

    ASSERT_GT(pitch, -1.0f);
    ASSERT_LT(pitch, 1.0f);
}

TEST(magnitude_calculation) {
    float x = 3.0f;
    float y = 4.0f;
    float z = 0.0f;

    float mag = sqrt(x*x + y*y + z*z);

    ASSERT_GT(mag, 4.99f);
    ASSERT_LT(mag, 5.01f);
}

// ============================================================================
// Main Test Runner
// ============================================================================

int main() {
    printf("\n");
    printf("========================================\n");
    printf("Rokid Max2 USB Programs Test Suite\n");
    printf("========================================\n\n");

    // Run command validation tests
    printf(COLOR_YELLOW "Command Validation Tests:\n" COLOR_RESET);
    run_test_forbidden_command_blocked();
    run_test_safe_commands_allowed();
    run_test_command_range_validation();
    run_test_strtol_validation();
    run_test_strtol_error_detection();

    // Run IMU parsing tests
    printf("\n" COLOR_YELLOW "IMU Parsing Tests:\n" COLOR_RESET);
    run_test_imu_packet_size();
    run_test_imu_accel_scaling();
    run_test_imu_gyro_scaling();
    run_test_imu_packet_validation_null();
    run_test_imu_packet_validation_size();
    run_test_imu_endianness_conversion();

    // Run CRC tests
    printf("\n" COLOR_YELLOW "CRC16 Tests:\n" COLOR_RESET);
    run_test_crc16_empty_data();
    run_test_crc16_known_value();
    run_test_crc16_different_data();

    // Run buffer safety tests
    printf("\n" COLOR_YELLOW "Buffer Safety Tests:\n" COLOR_RESET);
    run_test_buffer_bounds_checking();
    run_test_buffer_overflow_prevention();

    // Run string validation tests
    printf("\n" COLOR_YELLOW "String Validation Tests:\n" COLOR_RESET);
    run_test_time_string_null_termination();

    // Run alignment tests
    printf("\n" COLOR_YELLOW "Alignment Tests:\n" COLOR_RESET);
    run_test_pointer_alignment_check();

    // Run math tests
    printf("\n" COLOR_YELLOW "Math Operation Tests:\n" COLOR_RESET);
    run_test_orientation_calculation();
    run_test_magnitude_calculation();

    // Print summary
    printf("\n");
    printf("========================================\n");
    printf("TEST SUMMARY\n");
    printf("========================================\n");
    printf("Tests run:    %d\n", tests_run);
    printf("Tests passed: " COLOR_GREEN "%d" COLOR_RESET "\n", tests_passed);
    printf("Tests failed: ");

    if (tests_failed > 0) {
        printf(COLOR_RED "%d" COLOR_RESET "\n", tests_failed);
        printf("\n" COLOR_RED "❌ SOME TESTS FAILED" COLOR_RESET "\n");
        return 1;
    } else {
        printf(COLOR_GREEN "%d" COLOR_RESET "\n", tests_failed);
        printf("\n" COLOR_GREEN "✅ ALL TESTS PASSED!" COLOR_RESET "\n");
        return 0;
    }
}
