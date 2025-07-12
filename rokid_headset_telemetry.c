#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>

void check_display_capabilities() {
    printf("\n=== Headset Display Capabilities ===\n");
    
    // Check display properties
    FILE* p = popen("getprop | grep -E 'display|screen|resolution|refresh|fps'", "r");
    if (p) {
        char line[256];
        while (fgets(line, sizeof(line), p)) {
            if (strstr(line, "rokid") || strstr(line, "display")) {
                printf("%s", line);
            }
        }
        pclose(p);
    }
    
    // Check window manager display info
    printf("\nDisplay modes:\n");
    system("wm size 2>/dev/null | head -5");
    system("wm density 2>/dev/null | head -5");
}

void check_button_controls() {
    printf("\n=== Headset Button Controls ===\n");
    
    // Check for volume and brightness controls
    FILE* p = popen("getprop | grep -E 'button|key|brightness|volume'", "r");
    if (p) {
        char line[256];
        while (fgets(line, sizeof(line), p)) {
            printf("%s", line);
        }
        pclose(p);
    }
    
    // Check input events
    printf("\nInput capabilities:\n");
    system("getprop persist.rokid.input 2>/dev/null");
}

void check_sensor_data() {
    printf("\n=== Headset Sensor Data ===\n");
    
    // Check IMU and tracking
    FILE* p = popen("getprop | grep -E 'imu|gyro|accel|track|slam|3dof|6dof'", "r");
    if (p) {
        char line[256];
        while (fgets(line, sizeof(line), p)) {
            printf("%s", line);
        }
        pclose(p);
    }
    
    // Check sensor service status
    printf("\nSensor services:\n");
    system("getprop | grep sensor | grep rokid");
}

void check_audio_routing() {
    printf("\n=== Headset Audio Routing ===\n");
    
    // Check audio paths
    system("cat /proc/asound/card1/pcm*/sub*/hw_params 2>/dev/null | head -20");
    
    // Check audio properties
    FILE* p = popen("getprop | grep -E 'audio|sound|speaker|mic' | grep rokid", "r");
    if (p) {
        char line[256];
        while (fgets(line, sizeof(line), p)) {
            printf("%s", line);
        }
        pclose(p);
    }
}

void check_power_management() {
    printf("\n=== Headset Power Management ===\n");
    
    // USB power info
    FILE* f = fopen("/sys/bus/usb/devices/2-1/power/level", "r");
    if (f) {
        char level[32];
        if (fgets(level, sizeof(level), f)) {
            printf("Power level: %s", level);
        }
        fclose(f);
    }
    
    // Check suspend/resume
    system("cat /sys/bus/usb/devices/2-1/power/runtime_status 2>/dev/null");
    system("cat /sys/bus/usb/devices/2-1/power/control 2>/dev/null");
}

void check_vendor_extensions() {
    printf("\n=== Vendor-Specific Extensions ===\n");
    
    // Check for Rokid-specific features
    FILE* p = popen("getprop | grep -E 'naboo|uxr|glass|ar|mr|xr' | grep rokid", "r");
    if (p) {
        char line[256];
        while (fgets(line, sizeof(line), p)) {
            printf("%s", line);
        }
        pclose(p);
    }
}

int main() {
    printf("=== Rokid Max2 Headset-Specific Telemetry ===\n");
    printf("Focusing on glasses hardware, not Station 2\n");
    
    check_display_capabilities();
    check_button_controls();
    check_sensor_data();
    check_audio_routing();
    check_power_management();
    check_vendor_extensions();
    
    printf("\n=== USB Interface Summary ===\n");
    printf("Interface 0-1: Audio (speakers/microphones)\n");
    printf("Interface 2: HID (buttons/controls)\n");
    printf("Interface 3: Vendor-specific (sensors/DisplayPort)\n");
    
    return 0;
}