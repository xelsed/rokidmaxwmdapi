#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdint.h>
#include <time.h>
#include <limits.h>

// Dangerous commands that should never be used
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

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <command_hex>\n", argv[0]);
        fprintf(stderr, "Example: %s 0x81\n", argv[0]);
        fprintf(stderr, "\nSafe commands: 0x01, 0x02, 0x04, 0x05, 0x81\n");
        fprintf(stderr, "WARNING: Command 0x03 will disconnect USB!\n");
        return 1;
    }

    // Validate USB file descriptor
    int usb_fd = -1;
    char *fd_str = getenv("TERMUX_USB_FD");
    if (fd_str) {
        char *endptr;
        long fd_long = strtol(fd_str, &endptr, 10);
        if (*endptr == '\0' && fd_long >= 0 && fd_long <= INT_MAX) {
            usb_fd = (int)fd_long;
        }
    }

    if (usb_fd < 0) {
        fprintf(stderr, "ERROR: No valid USB file descriptor found\n");
        fprintf(stderr, "Run via: termux-usb -r /dev/bus/usb/XXX/YYY ./safe_command_tester 0xNN\n");
        return 1;
    }

    // Validate command argument
    char *endptr;
    errno = 0;
    long cmd_long = strtol(argv[1], &endptr, 0);

    // Check for conversion errors
    if (errno != 0) {
        fprintf(stderr, "ERROR: Invalid command format: %s\n", strerror(errno));
        return 1;
    }

    if (endptr == argv[1]) {
        fprintf(stderr, "ERROR: No digits found in command argument\n");
        return 1;
    }

    if (*endptr != '\0') {
        fprintf(stderr, "ERROR: Invalid characters in command: '%s'\n", endptr);
        return 1;
    }

    // Validate command range
    if (cmd_long < 0 || cmd_long > 0xFF) {
        fprintf(stderr, "ERROR: Command must be in range 0x00-0xFF (got 0x%lX)\n", cmd_long);
        return 1;
    }

    int cmd = (int)cmd_long;

    // Check if command is safe
    if (!is_command_safe(cmd)) {
        fprintf(stderr, "ERROR: Command 0x%02X is FORBIDDEN (causes USB disconnect)\n", cmd);
        fprintf(stderr, "Refusing to execute dangerous command.\n");
        return 1;
    }

    printf("Testing command 0x%02X on interface 0...\n", cmd);
    
    struct usbdevfs_ctrltransfer ctrl = {0};
    uint8_t buffer[64];
    
    ctrl.bRequestType = 0xC1;
    ctrl.bRequest = cmd;
    ctrl.wValue = 0x0000;
    ctrl.wIndex = 0x0000;  // Interface 0 only
    ctrl.wLength = 64;
    ctrl.data = buffer;
    ctrl.timeout = 500;    // 500ms timeout
    
    memset(buffer, 0, sizeof(buffer));
    
    // Add delay before command
    usleep(100000);  // 100ms delay
    
    int ret = ioctl(usb_fd, USBDEVFS_CONTROL, &ctrl);

    if (ret > 0) {
        // Validate return value doesn't exceed buffer size
        if (ret > (int)sizeof(buffer)) {
            fprintf(stderr, "WARNING: Received more bytes than buffer size (%d > %zu)\n",
                    ret, sizeof(buffer));
            ret = sizeof(buffer);
        }

        printf("✅ SUCCESS: %d bytes received\n", ret);
        printf("Data: ");
        // Safe iteration with bounds check
        int display_count = (ret < 32) ? ret : 32;
        for (int i = 0; i < display_count; i++) {
            printf("%02x ", buffer[i]);
            if ((i + 1) % 16 == 0) printf("\n      ");
        }
        printf("\n");

        // Check for known patterns (only if we have enough data)
        if (ret >= 2 && buffer[0] == 0x00 && buffer[1] == 0x40) {
            printf("Pattern: Standard telemetry format (like 0x01/0x02)\n");
        } else if (ret >= 4) {
            uint32_t magic;
            memcpy(&magic, buffer, sizeof(magic));  // Safe aligned copy

            if (magic == 0x52494D55) {
                printf("Pattern: RIMU - IMU data packet\n");
            } else if (magic == 0x52445350) {
                printf("Pattern: RDSP - Display control packet\n");
            } else if (magic == 0x52434647) {
                printf("Pattern: RCFG - Configuration packet\n");
            }
        }
        
        // Save to log
        FILE *log = fopen("command_discoveries.txt", "a");
        if (log) {
            time_t now = time(NULL);
            char *time_str = ctime(&now);
            // Remove newline from ctime output
            if (time_str) {
                size_t len = strlen(time_str);
                if (len > 0 && time_str[len-1] == '\n') {
                    time_str[len-1] = '\0';
                }
            }

            // Write to log with error checking
            if (fprintf(log, "[%s] Command 0x%02X: SUCCESS (%d bytes) - ",
                       time_str ? time_str : "unknown", cmd, ret) < 0) {
                fprintf(stderr, "WARNING: Failed to write to log file\n");
            } else {
                // Safe iteration with bounds check
                int log_count = (ret < 32) ? ret : 32;
                for (int i = 0; i < log_count; i++) {
                    fprintf(log, "%02x ", buffer[i]);
                }
                fprintf(log, "\n");
            }

            if (fclose(log) != 0) {
                fprintf(stderr, "WARNING: Failed to close log file\n");
            }
        } else {
            fprintf(stderr, "WARNING: Could not open log file: %s\n", strerror(errno));
        }
    } else {
        printf("❌ FAILED: %s (errno=%d)\n", strerror(errno), errno);
    }
    
    // Add delay after command
    usleep(100000);  // 100ms delay
    
    return ret > 0 ? 0 : 1;
}