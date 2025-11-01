/**
 * USB Cleanup Handler for Rokid Max2 USB Programs
 * Include this header and call setup_cleanup_handlers() in your main()
 */

#ifndef USB_CLEANUP_H
#define USB_CLEANUP_H

#include <signal.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/usbdevice_fs.h>
#include <stdio.h>
#include <stdlib.h>

// Global USB file descriptor (set this in your main program)
static volatile int g_usb_fd = -1;
static volatile sig_atomic_t g_running = 1;

/**
 * Signal handler for graceful shutdown
 */
static void signal_handler(int signum) {
    fprintf(stderr, "\nReceived signal %d, cleaning up...\n", signum);
    g_running = 0;

    // Close USB file descriptor
    if (g_usb_fd >= 0) {
        // Release all claimed interfaces (0, 1, 2)
        for (int iface = 0; iface <= 2; iface++) {
            struct usbdevfs_ioctl command = {0};
            command.ifno = iface;
            command.ioctl_code = USBDEVFS_DISCONNECT;
            ioctl(g_usb_fd, USBDEVFS_IOCTL, &command);
        }

        close(g_usb_fd);
        fprintf(stderr, "USB device closed\n");
        g_usb_fd = -1;
    }

    // Exit gracefully
    exit(signum == SIGINT ? 0 : signum);
}

/**
 * Setup signal handlers for cleanup
 * Call this early in main() after setting g_usb_fd
 */
static inline void setup_cleanup_handlers(int usb_fd) {
    g_usb_fd = usb_fd;

    // Register signal handlers
    struct sigaction sa = {0};
    sa.sa_handler = signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("Failed to register SIGINT handler");
    }

    if (sigaction(SIGTERM, &sa, NULL) == -1) {
        perror("Failed to register SIGTERM handler");
    }

    fprintf(stderr, "Cleanup handlers registered (Ctrl+C to exit safely)\n");
}

/**
 * Manual cleanup function
 * Call this before normal program exit
 */
static inline void cleanup_usb(void) {
    if (g_usb_fd >= 0) {
        // Release interfaces
        for (int iface = 0; iface <= 2; iface++) {
            struct usbdevfs_ioctl command = {0};
            command.ifno = iface;
            command.ioctl_code = USBDEVFS_DISCONNECT;
            ioctl(g_usb_fd, USBDEVFS_IOCTL, &command);
        }

        close(g_usb_fd);
        g_usb_fd = -1;
    }
}

/**
 * Check if program should continue running
 * Use this in your main loop: while (is_running()) { ... }
 */
static inline int is_running(void) {
    return g_running;
}

#endif /* USB_CLEANUP_H */
