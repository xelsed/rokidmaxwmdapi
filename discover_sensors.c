#include <stdio.h>
#include <android/sensor.h>
#include <unistd.h>
#include <string.h>

const char* getSensorTypeName(int type) {
    switch(type) {
        case ASENSOR_TYPE_ACCELEROMETER: return "Accelerometer";
        case ASENSOR_TYPE_MAGNETIC_FIELD: return "Magnetometer";
        case ASENSOR_TYPE_GYROSCOPE: return "Gyroscope";
        case ASENSOR_TYPE_LIGHT: return "Light Sensor";
        case ASENSOR_TYPE_PROXIMITY: return "Proximity";
        case ASENSOR_TYPE_GRAVITY: return "Gravity";
        case ASENSOR_TYPE_LINEAR_ACCELERATION: return "Linear Acceleration";
        case ASENSOR_TYPE_ROTATION_VECTOR: return "Rotation Vector";
        case ASENSOR_TYPE_MAGNETIC_FIELD_UNCALIBRATED: return "Magnetometer (Uncalibrated)";
        case ASENSOR_TYPE_GYROSCOPE_UNCALIBRATED: return "Gyroscope (Uncalibrated)";
        case ASENSOR_TYPE_SIGNIFICANT_MOTION: return "Significant Motion";
        case ASENSOR_TYPE_STEP_DETECTOR: return "Step Detector";
        case ASENSOR_TYPE_STEP_COUNTER: return "Step Counter";
        case ASENSOR_TYPE_GEOMAGNETIC_ROTATION_VECTOR: return "Geomagnetic Rotation";
        case ASENSOR_TYPE_HEART_RATE: return "Heart Rate";
        case ASENSOR_TYPE_ACCELEROMETER_UNCALIBRATED: return "Accelerometer (Uncalibrated)";
        case 27: return "Device Orientation";
        case 65536: return "AMD";  // Vendor specific
        case 65537: return "RMD";  // Vendor specific
        default: return "Unknown/Custom";
    }
}

int main() {
    printf("=== Rokid Hardware Discovery ===\n\n");
    
    ASensorManager* manager = ASensorManager_getInstanceForPackage("com.termux");
    if (!manager) {
        printf("Failed to get sensor manager\n");
        return 1;
    }
    
    ASensorList list;
    int count = ASensorManager_getSensorList(manager, &list);
    
    printf("Total sensors found: %d\n\n", count);
    
    // Group sensors by type
    printf("MOTION SENSORS:\n");
    for (int i = 0; i < count; i++) {
        const ASensor* sensor = list[i];
        int type = ASensor_getType(sensor);
        if (type == ASENSOR_TYPE_ACCELEROMETER || 
            type == ASENSOR_TYPE_GYROSCOPE ||
            type == ASENSOR_TYPE_ACCELEROMETER_UNCALIBRATED ||
            type == ASENSOR_TYPE_GYROSCOPE_UNCALIBRATED ||
            type == ASENSOR_TYPE_LINEAR_ACCELERATION ||
            type == ASENSOR_TYPE_GRAVITY) {
            printf("  - %s (%s)\n", ASensor_getName(sensor), getSensorTypeName(type));
            printf("    Vendor: %s, Max Rate: %d Hz\n", 
                   ASensor_getVendor(sensor), 
                   ASensor_getMinDelay(sensor) > 0 ? 1000000/ASensor_getMinDelay(sensor) : 0);
        }
    }
    
    printf("\nMAGNETIC SENSORS:\n");
    for (int i = 0; i < count; i++) {
        const ASensor* sensor = list[i];
        int type = ASensor_getType(sensor);
        if (type == ASENSOR_TYPE_MAGNETIC_FIELD || 
            type == ASENSOR_TYPE_MAGNETIC_FIELD_UNCALIBRATED ||
            type == ASENSOR_TYPE_GEOMAGNETIC_ROTATION_VECTOR) {
            printf("  - %s (%s)\n", ASensor_getName(sensor), getSensorTypeName(type));
            printf("    Vendor: %s, Range: %.1f μT\n", 
                   ASensor_getVendor(sensor), 
                   ASensor_getResolution(sensor));
        }
    }
    
    printf("\nENVIRONMENT SENSORS:\n");
    for (int i = 0; i < count; i++) {
        const ASensor* sensor = list[i];
        int type = ASensor_getType(sensor);
        if (type == ASENSOR_TYPE_LIGHT || 
            type == ASENSOR_TYPE_PROXIMITY ||
            type == ASENSOR_TYPE_PRESSURE ||
            type == ASENSOR_TYPE_RELATIVE_HUMIDITY ||
            type == ASENSOR_TYPE_AMBIENT_TEMPERATURE) {
            printf("  - %s (%s)\n", ASensor_getName(sensor), getSensorTypeName(type));
            printf("    Vendor: %s\n", ASensor_getVendor(sensor));
        }
    }
    
    printf("\nROTATION/ORIENTATION SENSORS:\n");
    for (int i = 0; i < count; i++) {
        const ASensor* sensor = list[i];
        int type = ASensor_getType(sensor);
        if (type == ASENSOR_TYPE_ROTATION_VECTOR ||
            type == ASENSOR_TYPE_GAME_ROTATION_VECTOR ||
            type == ASENSOR_TYPE_GEOMAGNETIC_ROTATION_VECTOR ||
            type == 27) {  // Device orientation
            printf("  - %s (%s)\n", ASensor_getName(sensor), getSensorTypeName(type));
        }
    }
    
    printf("\nCUSTOM/VENDOR SENSORS:\n");
    for (int i = 0; i < count; i++) {
        const ASensor* sensor = list[i];
        int type = ASensor_getType(sensor);
        const char* name = ASensor_getName(sensor);
        
        // Check for Rokid-specific or unusual sensors
        if (strstr(name, "rokid") || strstr(name, "Rokid") ||
            strstr(name, "AMD") || strstr(name, "RMD") ||
            type > 100) {
            printf("  - %s (Type: %d)\n", name, type);
            printf("    Vendor: %s\n", ASensor_getVendor(sensor));
        }
    }
    
    return 0;
}