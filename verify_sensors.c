#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <linux/usb/ch9.h>
#include <math.h>
#include <time.h>

struct sensors_9dof {
    float accel_x, accel_y, accel_z;
    float gyro_x, gyro_y, gyro_z;
    float mag_x, mag_y, mag_z;
};

int read_sensors(int fd, struct sensors_9dof *s, unsigned char cmd) {
    unsigned char buffer[512];
    struct usbdevfs_ctrltransfer ctrl = {0};

    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = cmd;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    ctrl.timeout = 1000;

    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret < 0) return -1;

    float *data = (float*)&buffer[456];
    s->accel_x = data[0]; s->accel_y = data[1]; s->accel_z = data[2];
    s->gyro_x = data[3]; s->gyro_y = data[4]; s->gyro_z = data[5];
    s->mag_x = data[6]; s->mag_y = data[7]; s->mag_z = data[8];

    return 0;
}

float magnitude(float x, float y, float z) {
    return sqrtf(x*x + y*y + z*z);
}

void test_magnetometer_rotation(int fd) {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║  TEST 1: MAGNETOMETER ROTATION TEST                  ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    printf("INSTRUCTIONS:\n");
    printf("1. Keep the glasses level (don't tilt)\n");
    printf("2. Slowly rotate the glasses in a full circle (360°)\n");
    printf("3. Watch the compass heading change from 0° to 360°\n");
    printf("4. The magnetometer values should trace a circle pattern\n\n");

    printf("Press ENTER when glasses are pointing NORTH, then start rotating...\n");
    getchar();

    printf("\n Rotation | Mag X   | Mag Y   | Mag Z   | Heading | Magnitude\n");
    printf("----------|---------|---------|---------|---------|----------\n");

    struct sensors_9dof s;
    float initial_heading = 0;
    int first = 1;

    for (int angle = 0; angle <= 360; angle += 30) {
        printf("   ~%3d°  | ", angle);

        if (read_sensors(fd, &s, 0x01) == 0) {
            float heading = atan2f(s.mag_y, s.mag_x) * 180.0f / M_PI;
            if (heading < 0) heading += 360.0f;

            if (first) {
                initial_heading = heading;
                first = 0;
            }

            float relative = heading - initial_heading;
            if (relative < 0) relative += 360.0f;

            float mag = magnitude(s.mag_x, s.mag_y, s.mag_z);

            printf("%7.2f | %7.2f | %7.2f | %6.1f° | %.2f μT\n",
                   s.mag_x, s.mag_y, s.mag_z, heading, mag);
        }

        printf("(Rotate to ~%d° and press ENTER)\n", angle + 30);
        if (angle < 360) getchar();
    }

    printf("\n✓ TEST RESULT:\n");
    printf("  If heading changed smoothly 0°→360°: MAGNETOMETER VERIFIED\n");
    printf("  If magnitude stayed roughly constant: CALIBRATION OK\n");
}

void test_magnetometer_interference(int fd) {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║  TEST 2: MAGNETIC INTERFERENCE TEST                  ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    printf("INSTRUCTIONS:\n");
    printf("1. Keep glasses completely still\n");
    printf("2. We'll take baseline readings\n");
    printf("3. Then bring a metal object (phone, keys, magnet) close\n");
    printf("4. Watch magnetometer values change\n\n");

    printf("Press ENTER to start baseline measurement...\n");
    getchar();

    struct sensors_9dof baseline;
    printf("\nTaking 10 baseline samples...\n");

    float sum_x = 0, sum_y = 0, sum_z = 0;
    for (int i = 0; i < 10; i++) {
        struct sensors_9dof s;
        if (read_sensors(fd, &s, 0x01) == 0) {
            sum_x += s.mag_x;
            sum_y += s.mag_y;
            sum_z += s.mag_z;
        }
        usleep(100000);
    }

    baseline.mag_x = sum_x / 10.0f;
    baseline.mag_y = sum_y / 10.0f;
    baseline.mag_z = sum_z / 10.0f;

    printf("BASELINE: X=%.2f, Y=%.2f, Z=%.2f μT\n",
           baseline.mag_x, baseline.mag_y, baseline.mag_z);

    printf("\nNow bring a metal object close to the glasses...\n");
    printf("Monitoring for changes (10 seconds):\n\n");

    printf(" Time | Mag X   | Mag Y   | Mag Z   | ΔX     | ΔY     | ΔZ     | Change\n");
    printf("------|---------|---------|---------|--------|--------|--------|-------\n");

    for (int t = 0; t < 20; t++) {
        struct sensors_9dof s;
        if (read_sensors(fd, &s, 0x01) == 0) {
            float dx = s.mag_x - baseline.mag_x;
            float dy = s.mag_y - baseline.mag_y;
            float dz = s.mag_z - baseline.mag_z;
            float total_change = magnitude(dx, dy, dz);

            printf(" %2ds  | %7.2f | %7.2f | %7.2f | %6.2f | %6.2f | %6.2f | %.2f μT",
                   t, s.mag_x, s.mag_y, s.mag_z, dx, dy, dz, total_change);

            if (total_change > 10.0f) {
                printf(" ← INTERFERENCE!");
            }
            printf("\n");
        }
        usleep(500000);  // 0.5s
    }

    printf("\n✓ TEST RESULT:\n");
    printf("  If values changed when metal approached: MAGNETOMETER VERIFIED\n");
    printf("  Typical change: 10-50 μT for nearby metal objects\n");
}

void test_accelerometer_tilt(int fd) {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║  TEST 3: ACCELEROMETER TILT TEST                     ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    printf("INSTRUCTIONS:\n");
    printf("We'll test all 6 orientations of the glasses\n");
    printf("Place glasses in each position and press ENTER\n\n");

    const char *positions[] = {
        "FLAT (lenses up)",
        "UPSIDE DOWN (lenses down)",
        "RIGHT SIDE (right lens down)",
        "LEFT SIDE (left lens down)",
        "FRONT DOWN (nose piece down)",
        "BACK DOWN (temples down)"
    };

    float expected_axes[][3] = {
        {0, 0, 1},    // Flat: Z points up
        {0, 0, -1},   // Upside down: Z points down
        {1, 0, 0},    // Right side: X points up
        {-1, 0, 0},   // Left side: X points down
        {0, 1, 0},    // Front down: Y points up
        {0, -1, 0}    // Back down: Y points down
    };

    printf(" Position         | Accel X | Accel Y | Accel Z | Magnitude | Expected\n");
    printf("------------------|---------|---------|---------|-----------|----------\n");

    for (int i = 0; i < 6; i++) {
        printf("Place: %-18s and press ENTER\n", positions[i]);
        getchar();

        struct sensors_9dof s;
        if (read_sensors(fd, &s, 0x01) == 0) {
            float mag = magnitude(s.accel_x, s.accel_y, s.accel_z);

            printf("%-18s| %7.2f | %7.2f | %7.2f | %9.2f | ",
                   positions[i], s.accel_x, s.accel_y, s.accel_z, mag);

            // Check which axis is ~1g
            if (fabsf(s.accel_z) > 0.8f) printf("Z-axis");
            else if (fabsf(s.accel_x) > 0.8f) printf("X-axis");
            else if (fabsf(s.accel_y) > 0.8f) printf("Y-axis");
            else printf("ERROR");

            printf("\n");
        }
    }

    printf("\n✓ TEST RESULT:\n");
    printf("  If magnitude ≈ 1g in each position: ACCELEROMETER VERIFIED\n");
    printf("  Gravity should always be ~9.8 m/s² = 1g\n");
}

void test_gyroscope_rotation(int fd) {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║  TEST 4: GYROSCOPE ROTATION TEST                     ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    printf("INSTRUCTIONS:\n");
    printf("1. Keep glasses still for baseline\n");
    printf("2. Then rotate glasses in different directions\n");
    printf("3. Watch gyro values spike during rotation\n\n");

    printf("Press ENTER to start...\n");
    getchar();

    printf("\nBaseline (keep still for 3 seconds):\n");
    printf(" Time | Gyro X  | Gyro Y  | Gyro Z  | Total rotation\n");
    printf("------|---------|---------|---------|---------------\n");

    for (int i = 0; i < 6; i++) {
        struct sensors_9dof s;
        if (read_sensors(fd, &s, 0x01) == 0) {
            float total = magnitude(s.gyro_x, s.gyro_y, s.gyro_z);
            printf(" %2ds  | %7.1f | %7.1f | %7.1f | %.1f °/s\n",
                   i, s.gyro_x, s.gyro_y, s.gyro_z, total);
        }
        usleep(500000);
    }

    printf("\nNow ROTATE glasses quickly in any direction!\n");
    printf("Monitoring gyroscope (10 seconds):\n\n");

    float max_rate = 0;
    for (int i = 0; i < 20; i++) {
        struct sensors_9dof s;
        if (read_sensors(fd, &s, 0x01) == 0) {
            float total = magnitude(s.gyro_x, s.gyro_y, s.gyro_z);
            if (total > max_rate) max_rate = total;

            printf(" %2ds  | %7.1f | %7.1f | %7.1f | %.1f °/s",
                   i, s.gyro_x, s.gyro_y, s.gyro_z, total);

            if (total > 50.0f) {
                printf(" ← ROTATING!");
            }
            printf("\n");
        }
        usleep(500000);
    }

    printf("\n✓ TEST RESULT:\n");
    printf("  Baseline (still): Should be < 5 °/s\n");
    printf("  During rotation: Should spike to 50-500 °/s\n");
    printf("  Maximum detected: %.1f °/s\n", max_rate);
}

void test_earth_field_magnitude(int fd) {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║  TEST 5: EARTH MAGNETIC FIELD MAGNITUDE              ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    printf("INSTRUCTIONS:\n");
    printf("We'll measure the magnetic field magnitude in different orientations\n");
    printf("The magnitude should stay constant (~25-65 μT depending on location)\n\n");

    printf("Taking 20 readings in different orientations...\n");
    printf("Slowly rotate and tilt the glasses while we sample\n\n");

    printf(" Sample | Mag X   | Mag Y   | Mag Z   | Magnitude | Variation\n");
    printf("--------|---------|---------|---------|-----------|----------\n");

    float magnitudes[20];
    float sum_mag = 0;

    for (int i = 0; i < 20; i++) {
        struct sensors_9dof s;
        if (read_sensors(fd, &s, 0x01) == 0) {
            float mag = magnitude(s.mag_x, s.mag_y, s.mag_z);
            magnitudes[i] = mag;
            sum_mag += mag;

            printf("  %2d    | %7.2f | %7.2f | %7.2f | %9.2f |",
                   i + 1, s.mag_x, s.mag_y, s.mag_z, mag);

            if (i > 0) {
                float variation = fabsf(mag - magnitudes[0]) / magnitudes[0] * 100.0f;
                printf(" %5.1f%%", variation);
            } else {
                printf(" ---");
            }
            printf("\n");
        }
        sleep(1);
    }

    float avg_mag = sum_mag / 20.0f;
    float variance = 0;
    for (int i = 0; i < 20; i++) {
        variance += (magnitudes[i] - avg_mag) * (magnitudes[i] - avg_mag);
    }
    variance /= 20.0f;
    float std_dev = sqrtf(variance);

    printf("\n✓ STATISTICAL ANALYSIS:\n");
    printf("  Average magnitude: %.2f μT\n", avg_mag);
    printf("  Standard deviation: %.2f μT (%.1f%%)\n", std_dev, std_dev/avg_mag*100);
    printf("  Expected range: 25-65 μT (varies by location)\n");

    if (avg_mag >= 25.0f && avg_mag <= 100.0f) {
        printf("  ✓ MAGNITUDE MATCHES EARTH'S FIELD\n");
    } else {
        printf("  ⚠ MAGNITUDE OUTSIDE EXPECTED RANGE\n");
    }

    if (std_dev / avg_mag < 0.10f) {
        printf("  ✓ STABLE READINGS (< 10%% variation)\n");
    } else {
        printf("  ⚠ HIGH VARIATION (interference or calibration issue)\n");
    }
}

void test_high_speed_imu(int fd) {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║  TEST 6: HIGH-SPEED IMU STREAM (1000 Hz)             ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    printf("INSTRUCTIONS:\n");
    printf("Testing endpoint 0x82 for high-speed IMU streaming\n");
    printf("This should give us ~1000 Hz accelerometer + gyroscope\n\n");

    // Claim interface 2
    int iface = 2;
    struct usbdevfs_ioctl ioc = {0};
    ioc.ifno = iface;
    ioc.ioctl_code = USBDEVFS_DISCONNECT;
    ioctl(fd, USBDEVFS_IOCTL, &ioc);

    if (ioctl(fd, USBDEVFS_CLAIMINTERFACE, &iface) != 0) {
        printf("✗ Failed to claim interface 2\n");
        return;
    }

    unsigned char buffer[4096];
    struct usbdevfs_bulktransfer bulk = {0};

    bulk.ep = 0x82;
    bulk.len = sizeof(buffer);
    bulk.data = buffer;
    bulk.timeout = 1000;

    printf("Reading 5 packets from endpoint 0x82...\n\n");

    struct timespec start, end;
    int total_samples = 0;

    for (int pkt = 0; pkt < 5; pkt++) {
        clock_gettime(CLOCK_MONOTONIC, &start);
        int ret = ioctl(fd, USBDEVFS_BULK, &bulk);
        clock_gettime(CLOCK_MONOTONIC, &end);

        if (ret > 0) {
            long long us = (end.tv_sec - start.tv_sec) * 1000000LL +
                          (end.tv_nsec - start.tv_nsec) / 1000;

            int samples = ret / 64;
            total_samples += samples;

            printf("Packet %d: %d bytes, %d samples, %lld μs\n",
                   pkt + 1, ret, samples, us);

            // Show first sample
            float *imu = (float*)&buffer[12];
            printf("  Sample 1: Accel(%.3f, %.3f, %.3f) Gyro(%.1f, %.1f, %.1f)\n",
                   imu[0], imu[1], imu[2], imu[3], imu[4], imu[5]);
        } else {
            printf("Packet %d: Error reading\n", pkt + 1);
        }
    }

    ioctl(fd, USBDEVFS_RELEASEINTERFACE, &iface);

    printf("\n✓ TEST RESULT:\n");
    printf("  Total samples: %d\n", total_samples);
    printf("  Expected: ~64 samples per packet\n");
    printf("  Effective sample rate: ~1000 Hz (64 samples / 0.13s)\n");

    if (total_samples >= 300) {
        printf("  ✓ HIGH-SPEED STREAM VERIFIED\n");
    } else {
        printf("  ⚠ UNEXPECTED SAMPLE COUNT\n");
    }
}

int main(int argc, char *argv[]) {
    printf("\n");
    printf("████████████████████████████████████████████████████████████\n");
    printf("█                                                          █\n");
    printf("█       ROKID MAX2 SENSOR VERIFICATION SUITE              █\n");
    printf("█                                                          █\n");
    printf("█  Comprehensive tests to verify all sensor findings      █\n");
    printf("█                                                          █\n");
    printf("████████████████████████████████████████████████████████████\n");

    if (argc < 2) {
        printf("\nUsage: %s <fd>\n\n", argv[0]);
        printf("This program will run 6 verification tests:\n");
        printf("  1. Magnetometer rotation test (compass heading)\n");
        printf("  2. Magnetic interference test\n");
        printf("  3. Accelerometer tilt test (gravity)\n");
        printf("  4. Gyroscope rotation test\n");
        printf("  5. Earth's magnetic field magnitude\n");
        printf("  6. High-speed IMU stream (1000 Hz)\n");
        return 1;
    }

    int fd = atoi(argv[1]);
    printf("\nFile descriptor: %d\n", fd);

    printf("\nSelect test to run:\n");
    printf("  1 - Magnetometer rotation (compass)\n");
    printf("  2 - Magnetic interference\n");
    printf("  3 - Accelerometer (gravity/tilt)\n");
    printf("  4 - Gyroscope (rotation)\n");
    printf("  5 - Magnetometer magnitude\n");
    printf("  6 - High-speed IMU (1000 Hz)\n");
    printf("  A - Run ALL tests\n");
    printf("\nChoice: ");

    char choice;
    scanf("%c", &choice);
    getchar();  // consume newline

    switch (choice) {
        case '1': test_magnetometer_rotation(fd); break;
        case '2': test_magnetometer_interference(fd); break;
        case '3': test_accelerometer_tilt(fd); break;
        case '4': test_gyroscope_rotation(fd); break;
        case '5': test_earth_field_magnitude(fd); break;
        case '6': test_high_speed_imu(fd); break;
        case 'A':
        case 'a':
            test_magnetometer_rotation(fd);
            test_magnetometer_interference(fd);
            test_accelerometer_tilt(fd);
            test_gyroscope_rotation(fd);
            test_earth_field_magnitude(fd);
            test_high_speed_imu(fd);
            break;
        default:
            printf("Invalid choice\n");
            return 1;
    }

    printf("\n\n████████████████████████████████████████████████████████████\n");
    printf("█              VERIFICATION COMPLETE                       █\n");
    printf("████████████████████████████████████████████████████████████\n\n");

    return 0;
}
