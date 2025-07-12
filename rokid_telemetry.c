#include <stdio.h>
#include <stdlib.h>
#include <android/sensor.h>
#include <android/looper.h>
#include <unistd.h>
#include <string.h>
#include <time.h>

// Sensor type names for better readability
const char* getSensorTypeName(int type) {
    switch(type) {
        case ASENSOR_TYPE_ACCELEROMETER: return "Accelerometer";
        case ASENSOR_TYPE_MAGNETIC_FIELD: return "Magnetometer";
        case ASENSOR_TYPE_GYROSCOPE: return "Gyroscope";
        case ASENSOR_TYPE_LIGHT: return "Light";
        case ASENSOR_TYPE_PRESSURE: return "Pressure";
        case ASENSOR_TYPE_PROXIMITY: return "Proximity";
        case ASENSOR_TYPE_GRAVITY: return "Gravity";
        case ASENSOR_TYPE_LINEAR_ACCELERATION: return "Linear Acceleration";
        case ASENSOR_TYPE_ROTATION_VECTOR: return "Rotation Vector";
        case ASENSOR_TYPE_RELATIVE_HUMIDITY: return "Humidity";
        case ASENSOR_TYPE_AMBIENT_TEMPERATURE: return "Ambient Temperature";
        case ASENSOR_TYPE_MAGNETIC_FIELD_UNCALIBRATED: return "Magnetometer Uncalibrated";
        case ASENSOR_TYPE_GAME_ROTATION_VECTOR: return "Game Rotation Vector";
        case ASENSOR_TYPE_GYROSCOPE_UNCALIBRATED: return "Gyroscope Uncalibrated";
        case ASENSOR_TYPE_SIGNIFICANT_MOTION: return "Significant Motion";
        case ASENSOR_TYPE_STEP_DETECTOR: return "Step Detector";
        case ASENSOR_TYPE_STEP_COUNTER: return "Step Counter";
        case ASENSOR_TYPE_GEOMAGNETIC_ROTATION_VECTOR: return "Geomagnetic Rotation Vector";
        case ASENSOR_TYPE_HEART_RATE: return "Heart Rate";
        case ASENSOR_TYPE_POSE_6DOF: return "6DOF Pose";
        case ASENSOR_TYPE_STATIONARY_DETECT: return "Stationary Detect";
        case ASENSOR_TYPE_MOTION_DETECT: return "Motion Detect";
        case ASENSOR_TYPE_HEART_BEAT: return "Heart Beat";
        case ASENSOR_TYPE_DYNAMIC_SENSOR_META: return "Dynamic Sensor Meta";
        case ASENSOR_TYPE_LOW_LATENCY_OFFBODY_DETECT: return "Low Latency Offbody Detect";
        case ASENSOR_TYPE_ACCELEROMETER_UNCALIBRATED: return "Accelerometer Uncalibrated";
        case 22: return "Tilt Detector";  // Custom sensor type
        case 27: return "Device Orientation";  // Custom sensor type
        default: return "Unknown";
    }
}

void printSensorEvent(ASensorEvent* event) {
    printf("[%.3f] ", event->timestamp / 1000000000.0);
    
    switch(event->type) {
        case ASENSOR_TYPE_ACCELEROMETER:
        case ASENSOR_TYPE_GRAVITY:
        case ASENSOR_TYPE_LINEAR_ACCELERATION:
            printf("X=%.3f, Y=%.3f, Z=%.3f m/s²", 
                event->acceleration.x, event->acceleration.y, event->acceleration.z);
            break;
            
        case ASENSOR_TYPE_GYROSCOPE:
            printf("X=%.3f, Y=%.3f, Z=%.3f rad/s", 
                event->vector.x, event->vector.y, event->vector.z);
            break;
            
        case ASENSOR_TYPE_MAGNETIC_FIELD:
            printf("X=%.3f, Y=%.3f, Z=%.3f μT", 
                event->magnetic.x, event->magnetic.y, event->magnetic.z);
            break;
            
        case ASENSOR_TYPE_ROTATION_VECTOR:
        case ASENSOR_TYPE_GAME_ROTATION_VECTOR:
        case ASENSOR_TYPE_GEOMAGNETIC_ROTATION_VECTOR:
            printf("X=%.3f, Y=%.3f, Z=%.3f, W=%.3f", 
                event->data[0], event->data[1], event->data[2], event->data[3]);
            break;
            
        case ASENSOR_TYPE_GYROSCOPE_UNCALIBRATED:
        case ASENSOR_TYPE_MAGNETIC_FIELD_UNCALIBRATED:
        case ASENSOR_TYPE_ACCELEROMETER_UNCALIBRATED:
            printf("X=%.3f, Y=%.3f, Z=%.3f, Bias: X=%.3f, Y=%.3f, Z=%.3f", 
                event->uncalibrated_gyro.x_uncalib, 
                event->uncalibrated_gyro.y_uncalib,
                event->uncalibrated_gyro.z_uncalib,
                event->uncalibrated_gyro.x_bias,
                event->uncalibrated_gyro.y_bias,
                event->uncalibrated_gyro.z_bias);
            break;
            
        case ASENSOR_TYPE_STEP_COUNTER:
            printf("Steps: %lld", (long long)event->u64.step_counter);
            break;
            
        case ASENSOR_TYPE_STEP_DETECTOR:
        case ASENSOR_TYPE_SIGNIFICANT_MOTION:
        case ASENSOR_TYPE_MOTION_DETECT:
        case ASENSOR_TYPE_STATIONARY_DETECT:
            printf("Detected: %d", (int)event->data[0]);
            break;
            
        case 27:  // Device Orientation
            printf("Orientation: %d", (int)event->data[0]);
            break;
            
        default:
            printf("Data: ");
            for (int i = 0; i < 4; i++) {
                printf("%.3f ", event->data[i]);
            }
    }
    printf("\n");
}

int main() {
    printf("Rokid Station 2 Comprehensive Telemetry Monitor\n");
    printf("==============================================\n\n");
    
    // Get sensor manager
    ASensorManager* sensorManager = ASensorManager_getInstanceForPackage("com.termux");
    if (!sensorManager) {
        printf("Failed to get sensor manager\n");
        return 1;
    }
    
    // Get sensor list
    ASensorList sensorList;
    int sensorCount = ASensorManager_getSensorList(sensorManager, &sensorList);
    
    printf("Found %d sensors in the system\n\n", sensorCount);
    
    // Create looper and event queue
    ALooper* looper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
    ASensorEventQueue* eventQueue = ASensorManager_createEventQueue(
        sensorManager, looper, 0, NULL, NULL);
    
    if (!eventQueue) {
        printf("Failed to create sensor event queue\n");
        return 1;
    }
    
    // Enable key sensors
    printf("Enabling primary sensors:\n");
    
    // Core IMU sensors
    const int primarySensorTypes[] = {
        ASENSOR_TYPE_ACCELEROMETER,
        ASENSOR_TYPE_GYROSCOPE,
        ASENSOR_TYPE_MAGNETIC_FIELD,
        ASENSOR_TYPE_ROTATION_VECTOR,
        ASENSOR_TYPE_GRAVITY,
        ASENSOR_TYPE_LINEAR_ACCELERATION,
        ASENSOR_TYPE_GAME_ROTATION_VECTOR
    };
    
    for (int i = 0; i < sizeof(primarySensorTypes)/sizeof(int); i++) {
        const ASensor* sensor = ASensorManager_getDefaultSensor(
            sensorManager, primarySensorTypes[i]);
        
        if (sensor) {
            if (ASensorEventQueue_enableSensor(eventQueue, sensor) >= 0) {
                ASensorEventQueue_setEventRate(eventQueue, sensor, 50000); // 20Hz
                printf("  ✓ %s enabled\n", getSensorTypeName(primarySensorTypes[i]));
            } else {
                printf("  ✗ %s failed to enable\n", getSensorTypeName(primarySensorTypes[i]));
            }
        } else {
            printf("  - %s not found\n", getSensorTypeName(primarySensorTypes[i]));
        }
    }
    
    printf("\nMonitoring sensor data (Press Ctrl+C to stop)...\n");
    printf("------------------------------------------------\n");
    
    // Monitor sensor data
    while (1) {
        ASensorEvent events[16];
        int eventCount = ASensorEventQueue_getEvents(eventQueue, events, 16);
        
        for (int i = 0; i < eventCount; i++) {
            printf("%-20s: ", getSensorTypeName(events[i].type));
            printSensorEvent(&events[i]);
        }
        
        usleep(50000); // 50ms delay
    }
    
    // Cleanup (unreachable in this example)
    ASensorManager_destroyEventQueue(sensorManager, eventQueue);
    
    return 0;
}