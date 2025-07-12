#include <stdio.h>
#include <stdlib.h>
#include <android/sensor.h>
#include <android/looper.h>
#include <unistd.h>

int main() {
    printf("Rokid Station 2 Sensor Telemetry Test\n");
    printf("=====================================\n\n");
    
    // Get sensor manager
    ASensorManager* sensorManager = ASensorManager_getInstanceForPackage("com.termux");
    if (!sensorManager) {
        printf("Failed to get sensor manager\n");
        return 1;
    }
    
    // List all available sensors
    ASensorList sensorList;
    int sensorCount = ASensorManager_getSensorList(sensorManager, &sensorList);
    
    printf("Found %d sensors:\n\n", sensorCount);
    
    for (int i = 0; i < sensorCount; i++) {
        const ASensor* sensor = sensorList[i];
        printf("Sensor %d:\n", i + 1);
        printf("  Name: %s\n", ASensor_getName(sensor));
        printf("  Vendor: %s\n", ASensor_getVendor(sensor));
        printf("  Type: %d\n", ASensor_getType(sensor));
        printf("  Resolution: %f\n", ASensor_getResolution(sensor));
        printf("  Min Delay: %d us\n", ASensor_getMinDelay(sensor));
        printf("\n");
    }
    
    // Try to access accelerometer
    const ASensor* accelerometer = ASensorManager_getDefaultSensor(
        sensorManager, ASENSOR_TYPE_ACCELEROMETER);
    
    if (accelerometer) {
        printf("Accelerometer found: %s\n", ASensor_getName(accelerometer));
        
        // Create event queue
        ALooper* looper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
        ASensorEventQueue* eventQueue = ASensorManager_createEventQueue(
            sensorManager, looper, 0, NULL, NULL);
        
        if (eventQueue) {
            // Enable sensor
            if (ASensorEventQueue_enableSensor(eventQueue, accelerometer) >= 0) {
                ASensorEventQueue_setEventRate(eventQueue, accelerometer, 100000); // 10Hz
                
                printf("\nReading accelerometer data for 5 seconds...\n");
                
                // Read sensor data
                for (int i = 0; i < 50; i++) {
                    ASensorEvent event;
                    if (ASensorEventQueue_getEvents(eventQueue, &event, 1) > 0) {
                        if (event.type == ASENSOR_TYPE_ACCELEROMETER) {
                            printf("Accel: X=%.2f, Y=%.2f, Z=%.2f\n",
                                event.acceleration.x,
                                event.acceleration.y,
                                event.acceleration.z);
                        }
                    }
                    usleep(100000); // 100ms
                }
                
                ASensorEventQueue_disableSensor(eventQueue, accelerometer);
            }
            ASensorManager_destroyEventQueue(sensorManager, eventQueue);
        }
    }
    
    return 0;
}