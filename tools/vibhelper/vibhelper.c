// Native haptics helper for TWRP on lake (leds-class vibrator, no timed_output).
// TWRP (libminuitwrp vibrate()) writes /sys/class/leds/vibrator/duration then activate=1.
// Those files only exist with the "transient" trigger, whose kernel timer never turns the motor off here.
// This helper sets the trigger, waits for writes to "activate" via inotify (no polling) and
// drives brightness for exactly the requested duration.
#include <sys/inotify.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <poll.h>

#define D "/sys/class/leds/vibrator/"

static int wr(const char *f, const char *v) {
    int fd = open(f, O_WRONLY);
    if (fd < 0) return -1;
    int r = write(fd, v, strlen(v));
    close(fd);
    return r;
}
static int rd(const char *f, char *b, int n) {
    int fd = open(f, O_RDONLY);
    if (fd < 0) return -1;
    int r = read(fd, b, n - 1);
    close(fd);
    if (r >= 0) b[r] = 0;
    return r;
}
static void ms(long m) {
    struct timespec t = { m / 1000, (m % 1000) * 1000000L };
    nanosleep(&t, NULL);
}
static void pulse(void) {
    char b[32];
    if (rd(D "duration", b, sizeof b) < 0) return;
    long d = atol(b);
    if (d < 1) d = 1;
    if (d > 10000) d = 10000;
    wr(D "brightness", "255");
    ms(d);
    wr(D "brightness", "0");
}

static int in = -1, w = -1;

// brightness=0 makes the LED core drop the trigger (and its activate/duration files), so re-arm after every pulse.
static void arm(void) {
    for (int i = 0; i < 100 && access(D "trigger", W_OK); i++) ms(100);
    wr(D "trigger", "transient");
    for (int i = 0; i < 50 && (access(D "activate", W_OK) || access(D "duration", W_OK)); i++) ms(100);
    if (in < 0) in = inotify_init1(IN_CLOEXEC);
    w = in >= 0 ? inotify_add_watch(in, D "activate", IN_MODIFY | IN_CLOSE_WRITE) : -1;
}

int main(void) {
    char ev[4096], b[8];
    arm();
    for (;;) {
        if (w >= 0) {
            struct pollfd p = { in, POLLIN, 0 };
            if (poll(&p, 1, -1) > 0) read(in, ev, sizeof ev);
        } else {
            ms(20);
        }
        if (rd(D "activate", b, sizeof b) > 0 && b[0] == '1') {
            pulse();
            arm();
            if (w >= 0) { struct pollfd p = { in, POLLIN, 0 }; while (poll(&p, 1, 0) > 0) read(in, ev, sizeof ev); }
        }
    }
}
