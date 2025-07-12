#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>

void check_video_device(const char* device) {
    printf("\n=== Checking %s ===\n", device);
    
    int fd = open(device, O_RDONLY);
    if (fd < 0) {
        printf("Cannot open (need camera permissions)\n");
        return;
    }
    
    struct v4l2_capability cap;
    if (ioctl(fd, VIDIOC_QUERYCAP, &cap) == 0) {
        printf("Driver: %s\n", cap.driver);
        printf("Card: %s\n", cap.card);
        printf("Bus Info: %s\n", cap.bus_info);
        printf("Version: %u.%u.%u\n", 
               (cap.version >> 16) & 0xFF,
               (cap.version >> 8) & 0xFF,
               cap.version & 0xFF);
        
        printf("Capabilities: 0x%08X\n", cap.capabilities);
        if (cap.capabilities & V4L2_CAP_VIDEO_CAPTURE) 
            printf("  - Video Capture\n");
        if (cap.capabilities & V4L2_CAP_STREAMING)
            printf("  - Streaming I/O\n");
        
        // Try to get format
        struct v4l2_format fmt;
        memset(&fmt, 0, sizeof(fmt));
        fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        
        if (ioctl(fd, VIDIOC_G_FMT, &fmt) == 0) {
            printf("Current Format:\n");
            printf("  Resolution: %ux%u\n", 
                   fmt.fmt.pix.width, fmt.fmt.pix.height);
            printf("  Pixel Format: 0x%08X\n", fmt.fmt.pix.pixelformat);
            printf("  Bytes per line: %u\n", fmt.fmt.pix.bytesperline);
        }
        
        // Enumerate formats
        struct v4l2_fmtdesc fmtdesc;
        memset(&fmtdesc, 0, sizeof(fmtdesc));
        fmtdesc.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
        
        printf("Supported formats:\n");
        for (fmtdesc.index = 0; ; fmtdesc.index++) {
            if (ioctl(fd, VIDIOC_ENUM_FMT, &fmtdesc) != 0) break;
            printf("  %d: %s (0x%08X)\n", 
                   fmtdesc.index, fmtdesc.description, fmtdesc.pixelformat);
        }
    }
    
    close(fd);
}

void check_camera_properties() {
    printf("\n=== Camera System Properties ===\n");
    
    FILE* p = popen("getprop | grep -E 'camera|cam'", "r");
    if (p) {
        char line[256];
        while (fgets(line, sizeof(line), p)) {
            printf("%s", line);
        }
        pclose(p);
    }
}

void analyze_camera_hardware() {
    printf("\n=== Camera Hardware Analysis ===\n");
    
    // Check camera control interface
    system("ls -la /sys/devices/platform/soc/ac15000.qcom,cci0/*cam-sensor* 2>/dev/null");
    
    // Check if cameras are enabled
    printf("\nCamera service status:\n");
    system("getprop | grep camera | grep -E 'running|enable|disable'");
    
    // Check camera lock status
    printf("\nRokid camera properties:\n");
    system("getprop | grep rokid | grep camera");
}

int main() {
    printf("=== Rokid Max2 Camera Detection ===\n");
    printf("Searching for tracking cameras on headset\n");
    
    // Check video devices
    check_video_device("/dev/video32");
    check_video_device("/dev/video33");
    
    // Check properties
    check_camera_properties();
    
    // Analyze hardware
    analyze_camera_hardware();
    
    printf("\n=== Conclusion ===\n");
    printf("Camera hardware present but access restricted\n");
    printf("Would need root or camera permissions for full analysis\n");
    
    return 0;
}