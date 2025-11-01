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
#include <signal.h>
#include <time.h>

volatile int running = 1;

void signal_handler(int sig) {
    running = 0;
}

struct sensors_9dof {
    float accel_x, accel_y, accel_z;   // g
    float gyro_x, gyro_y, gyro_z;      // °/s
    float mag_x, mag_y, mag_z;         // μT
};

int read_9dof_sensors(int fd, struct sensors_9dof *sensors) {
    unsigned char buffer[512];
    struct usbdevfs_ctrltransfer ctrl = {0};

    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = 0x01;
    ctrl.wValue = 0;
    ctrl.wIndex = 0;
    ctrl.wLength = 512;
    ctrl.data = buffer;
    ctrl.timeout = 1000;

    int ret = ioctl(fd, USBDEVFS_CONTROL, &ctrl);
    if (ret < 0) {
        return -1;
    }

    // Parse all 9 axes from bytes 456-491
    float *data = (float*)&buffer[456];

    sensors->accel_x = data[0];
    sensors->accel_y = data[1];
    sensors->accel_z = data[2];
    sensors->gyro_x = data[3];
    sensors->gyro_y = data[4];
    sensors->gyro_z = data[5];
    sensors->mag_x = data[6];
    sensors->mag_y = data[7];
    sensors->mag_z = data[8];

    return 0;
}

float calculate_heading(struct sensors_9dof *s) {
    // Simple 2D heading (assumes level orientation)
    float heading = atan2f(s->mag_y, s->mag_x);
    heading = heading * 180.0f / M_PI;

    if (heading < 0) heading += 360.0f;

    return heading;
}

float calculate_magnitude(float x, float y, float z) {
    return sqrtf(x*x + y*y + z*z);
}

int main(int argc, char *argv[]) {
    printf("╔═══════════════════════════════════════════════════════╗\n");
    printf("║        ROKID MAX2 - 9-DOF SENSOR READER              ║\n");
    printf("║   Accelerometer + Gyroscope + Magnetometer           ║\n");
    printf("╚═══════════════════════════════════════════════════════╝\n\n");

    if (argc < 2) {
        printf("Usage: %s <fd> [duration_seconds]\n", argv[0]);
        printf("\nReads all 9 axes: 3-axis accel + 3-axis gyro + 3-axis mag\n");
        return 1;
    }

    int fd = atoi(argv[1]);
    int duration = argc > 2 ? atoi(argv[2]) : 10;

    signal(SIGINT, signal_handler);

    printf("File descriptor: %d\n", fd);
    printf("Duration: %d seconds\n", duration);
    printf("Sample rate: ~20 Hz\n\n");

    printf("═══════════════════════════════════════════════════════\n");
    printf(" ACCELEROMETER | GYROSCOPE     | MAGNETOMETER  | HEADING\n");
    printf(" (g)           | (°/s)         | (μT)          | (°)    \n");
    printf("═══════════════════════════════════════════════════════\n");

    struct sensors_9dof sensors;
    int sample_count = 0;
    time_t start_time = time(NULL);

    while (running && (time(NULL) - start_time) < duration) {
        if (read_9dof_sensors(fd, &sensors) == 0) {
            sample_count++;

            // Calculate magnitudes
            float accel_mag = calculate_magnitude(sensors.accel_x,
                                                   sensors.accel_y,
                                                   sensors.accel_z);
            float gyro_mag = calculate_magnitude(sensors.gyro_x,
                                                  sensors.gyro_y,
                                                  sensors.gyro_z);
            float mag_mag = calculate_magnitude(sensors.mag_x,
                                                 sensors.mag_y,
                                                 sensors.mag_z);

            float heading = calculate_heading(&sensors);

            // Print compact format
            if (sample_count % 5 == 0) {  // Every 5th sample for readability
                printf("%5.2f,%5.2f,%5.2f | ",
                       sensors.accel_x, sensors.accel_y, sensors.accel_z);
                printf("%6.1f,%6.1f,%6.1f | ",
                       sensors.gyro_x, sensors.gyro_y, sensors.gyro_z);
                printf("%6.1f,%6.1f,%6.1f | ",
                       sensors.mag_x, sensors.mag_y, sensors.mag_z);
                printf("%6.1f°\n", heading);
            }
        } else {
            printf("Read error: %s\n", strerror(errno));
        }

        usleep(50000);  // 50ms = 20 Hz
    }

    printf("\n═══════════════════════════════════════════════════════\n");
    printf("STATISTICS\n");
    printf("═══════════════════════════════════════════════════════\n");

    // Final reading for stats
    read_9dof_sensors(fd, &sensors);

    float accel_total = calculate_magnitude(sensors.accel_x,
                                             sensors.accel_y,
                                             sensors.accel_z);
    float mag_total = calculate_magnitude(sensors.mag_x,
                                           sensors.mag_y,
                                           sensors.mag_z);
    float heading = calculate_heading(&sensors);

    printf("Total samples: %d\n", sample_count);
    printf("Average rate: %.1f Hz\n", (float)sample_count / duration);
    printf("\nFinal readings:\n");
    printf("  Accelerometer: %.3f g (magnitude)\n", accel_total);
    printf("  Magnetometer:  %.2f μT (magnitude)\n", mag_total);
    printf("  Compass heading: %.1f°\n", heading);

    // Orientation hints
    printf("\nOrientation:\n");
    if (heading >= 337.5 || heading < 22.5) printf("  Facing: NORTH\n");
    else if (heading >= 22.5 && heading < 67.5) printf("  Facing: NORTHEAST\n");
    else if (heading >= 67.5 && heading < 112.5) printf("  Facing: EAST\n");
    else if (heading >= 112.5 && heading < 157.5) printf("  Facing: SOUTHEAST\n");
    else if (heading >= 157.5 && heading < 202.5) printf("  Facing: SOUTH\n");
    else if (heading >= 202.5 && heading < 247.5) printf("  Facing: SOUTHWEST\n");
    else if (heading >= 247.5 && heading < 292.5) printf("  Facing: WEST\n");
    else printf("  Facing: NORTHWEST\n");

    // Tilt detection
    float pitch = atan2f(sensors.accel_y, sqrtf(sensors.accel_x * sensors.accel_x +
                                                  sensors.accel_z * sensors.accel_z));
    float roll = atan2f(sensors.accel_x, sqrtf(sensors.accel_y * sensors.accel_y +
                                                 sensors.accel_z * sensors.accel_z));

    printf("  Pitch: %.1f°\n", pitch * 180.0f / M_PI);
    printf("  Roll:  %.1f°\n", roll * 180.0f / M_PI);

    printf("\n╔═══════════════════════════════════════════════════════╗\n");
    printf("║              9-DOF READING COMPLETE                   ║\n");
    printf("╚═══════════════════════════════════════════════════════╝\n");

    return 0;
}
