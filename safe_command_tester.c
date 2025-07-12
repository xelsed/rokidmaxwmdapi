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

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: ./safe_command_tester <command_hex>\n");
        printf("Example: ./safe_command_tester 0x03\n");
        return 1;
    }
    
    int usb_fd = -1;
    char *fd_str = getenv("TERMUX_USB_FD");
    if (fd_str) usb_fd = atoi(fd_str);
    
    if (usb_fd < 0) {
        printf("No USB file descriptor\n");
        return 1;
    }
    
    int cmd = strtol(argv[1], NULL, 0);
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
        printf("✅ SUCCESS: %d bytes received\n", ret);
        printf("Data: ");
        for (int i = 0; i < ret && i < 32; i++) {
            printf("%02x ", buffer[i]);
            if ((i + 1) % 16 == 0) printf("\n      ");
        }
        printf("\n");
        
        // Check for known patterns
        if (buffer[0] == 0x00 && buffer[1] == 0x40) {
            printf("Pattern: Standard telemetry format (like 0x01/0x02)\n");
        } else if (*(uint32_t*)buffer == 0x52494D55) {
            printf("Pattern: RIMU - IMU data packet\n");
        } else if (*(uint32_t*)buffer == 0x52445350) {
            printf("Pattern: RDSP - Display control packet\n");
        } else if (*(uint32_t*)buffer == 0x52434647) {
            printf("Pattern: RCFG - Configuration packet\n");
        }
        
        // Save to log
        FILE *log = fopen("command_discoveries.txt", "a");
        if (log) {
            time_t now = time(NULL);
            fprintf(log, "[%s] Command 0x%02X: SUCCESS (%d bytes) - ", 
                    ctime(&now), cmd, ret);
            for (int i = 0; i < ret && i < 32; i++) {
                fprintf(log, "%02x ", buffer[i]);
            }
            fprintf(log, "\n");
            fclose(log);
        }
    } else {
        printf("❌ FAILED: %s (errno=%d)\n", strerror(errno), errno);
    }
    
    // Add delay after command
    usleep(100000);  // 100ms delay
    
    return ret > 0 ? 0 : 1;
}