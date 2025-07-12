#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <linux/serial.h>
#include <time.h>

// Try to communicate with vendor-specific interface
// Android might expose it as a serial device

void print_hex(const char* label, unsigned char* data, int len) {
    printf("%s: ", label);
    for (int i = 0; i < len; i++) {
        printf("%02X ", data[i]);
    }
    printf("\n");
}

int try_serial_device(const char* device) {
    printf("\nTrying device: %s\n", device);
    
    int fd = open(device, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        printf("  Failed to open: %s\n", strerror(errno));
        return -1;
    }
    
    // Configure as raw serial
    struct termios tty;
    tcgetattr(fd, &tty);
    
    // Raw mode
    cfmakeraw(&tty);
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 5; // 0.5 second timeout
    
    // Try different baud rates
    int baud_rates[] = {115200, 9600, 19200, 38400, 57600, 230400, 460800, 921600};
    
    for (int i = 0; i < sizeof(baud_rates)/sizeof(int); i++) {
        printf("  Testing baud rate: %d\n", baud_rates[i]);
        
        cfsetispeed(&tty, baud_rates[i]);
        cfsetospeed(&tty, baud_rates[i]);
        tcsetattr(fd, TCSANOW, &tty);
        
        // Try some probe commands
        unsigned char probes[][8] = {
            {0x52, 0x49, 0x4D, 0x55, 0x00, 0x00, 0x00, 0x00}, // "RIMU" - IMU data request
            {0x52, 0x44, 0x53, 0x50, 0x01, 0x00, 0x00, 0x00}, // "RDSP" - Display control
            {0x52, 0x43, 0x46, 0x47, 0x00, 0x00, 0x00, 0x00}, // "RCFG" - Config
            {0x52, 0x50, 0x57, 0x52, 0x02, 0x00, 0x00, 0x00}, // "RPWR" - Power status
            {0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Simple query
            {0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Vendor probe
        };
        
        for (int j = 0; j < sizeof(probes)/sizeof(probes[0]); j++) {
            // Send probe
            int written = write(fd, probes[j], 8);
            if (written > 0) {
                print_hex("    Sent", probes[j], written);
                
                // Try to read response
                unsigned char response[256];
                usleep(50000); // 50ms delay
                
                int n = read(fd, response, sizeof(response));
                if (n > 0) {
                    print_hex("    Got response", response, n > 32 ? 32 : n);
                    
                    // Check for known headers
                    if (n >= 4) {
                        if (memcmp(response, "RIMU", 4) == 0) {
                            printf("    *** Found IMU data stream! ***\n");
                        } else if (memcmp(response, "RDSP", 4) == 0) {
                            printf("    *** Found display response! ***\n");
                        }
                    }
                }
            }
        }
    }
    
    close(fd);
    return 0;
}

int main() {
    printf("=== Rokid Protocol Discovery ===\n");
    
    // Check for serial devices that might be the glasses
    const char* devices[] = {
        "/dev/ttyUSB0", "/dev/ttyUSB1", "/dev/ttyUSB2",
        "/dev/ttyACM0", "/dev/ttyACM1", "/dev/ttyACM2",
        "/dev/hidraw0", "/dev/hidraw1", "/dev/hidraw2",
        "/dev/usb/tty0", "/dev/usb/tty1"
    };
    
    for (int i = 0; i < sizeof(devices)/sizeof(char*); i++) {
        if (access(devices[i], F_OK) == 0) {
            try_serial_device(devices[i]);
        }
    }
    
    // Also check if there are any custom Rokid devices
    printf("\nChecking /dev for rokid devices:\n");
    system("ls /dev | grep -i rokid");
    
    // Check for any USB serial converters
    printf("\nChecking for USB serial devices:\n");
    system("ls -la /dev/tty* | grep -E 'USB|ACM'");
    
    return 0;
}