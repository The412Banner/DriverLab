// vpad: virtual Xbox-style gamepad via /dev/uinput (root). Reads commands from stdin, one per line:
//   A B X Y LB RB START SELECT L3 R3 UP DOWN LEFT RIGHT   (press 120 ms + release)
//   hold <name> <ms>    sleep <ms>    quit
#include <linux/uinput.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
static int fd;
static void ev(int type, int code, int val) { struct input_event e; memset(&e, 0, sizeof e); e.type = type; e.code = code; e.value = val; write(fd, &e, sizeof e); }
static void syn(void) { ev(EV_SYN, SYN_REPORT, 0); }
struct { const char *n; int code; } keys[] = {
  {"A", BTN_SOUTH}, {"B", BTN_EAST}, {"X", BTN_NORTH}, {"Y", BTN_WEST}, {"LB", BTN_TL}, {"RB", BTN_TR},
  {"START", BTN_START}, {"SELECT", BTN_SELECT}, {"L3", BTN_THUMBL}, {"R3", BTN_THUMBR}, {"MODE", BTN_MODE}, {0, 0} };
static void absinit(int code, int min, int max) {
  struct uinput_abs_setup a; memset(&a, 0, sizeof a); a.code = code; a.absinfo.minimum = min; a.absinfo.maximum = max;
  ioctl(fd, UI_SET_ABSBIT, code); ioctl(fd, UI_ABS_SETUP, &a);
}
static void press(const char *name, int ms) {
  int hx = 0, hy = 0;
  if (!strcmp(name, "UP")) hy = -1; else if (!strcmp(name, "DOWN")) hy = 1;
  else if (!strcmp(name, "LEFT")) hx = -1; else if (!strcmp(name, "RIGHT")) hx = 1;
  if (hx || hy) {
    if (hx) ev(EV_ABS, ABS_HAT0X, hx); if (hy) ev(EV_ABS, ABS_HAT0Y, hy); syn(); usleep(ms * 1000);
    ev(EV_ABS, ABS_HAT0X, 0); ev(EV_ABS, ABS_HAT0Y, 0); syn(); return;
  }
  for (int i = 0; keys[i].n; i++) if (!strcasecmp(keys[i].n, name)) {
    ev(EV_KEY, keys[i].code, 1); syn(); usleep(ms * 1000); ev(EV_KEY, keys[i].code, 0); syn(); return; }
  fprintf(stderr, "unknown %s\n", name);
}
int main(void) {
  fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
  if (fd < 0) { perror("uinput"); return 1; }
  ioctl(fd, UI_SET_EVBIT, EV_KEY); ioctl(fd, UI_SET_EVBIT, EV_ABS); ioctl(fd, UI_SET_EVBIT, EV_SYN);
  for (int i = 0; keys[i].n; i++) ioctl(fd, UI_SET_KEYBIT, keys[i].code);
  absinit(ABS_X, -32768, 32767); absinit(ABS_Y, -32768, 32767); absinit(ABS_RX, -32768, 32767); absinit(ABS_RY, -32768, 32767);
  absinit(ABS_Z, 0, 255); absinit(ABS_RZ, 0, 255); absinit(ABS_HAT0X, -1, 1); absinit(ABS_HAT0Y, -1, 1);
  struct uinput_setup us; memset(&us, 0, sizeof us); us.id.bustype = BUS_USB; us.id.vendor = 0x045e; us.id.product = 0x028e; us.id.version = 0x110;
  strcpy(us.name, "Microsoft X-Box 360 pad");
  ioctl(fd, UI_DEV_SETUP, &us); ioctl(fd, UI_DEV_CREATE);
  printf("ready\n"); fflush(stdout);
  char line[128];
  while (fgets(line, sizeof line, stdin)) {
    char a[32] = "", b[32] = ""; int n = sscanf(line, "%31s %31s", a, b);
    if (n < 1) continue;
    if (!strcmp(a, "quit")) break;
    if (!strcmp(a, "sleep")) { usleep(atoi(b) * 1000); continue; }
    if (!strcmp(a, "hold")) { char c[16] = ""; sscanf(line, "%*s %31s %15s", b, c); press(b, atoi(c)); continue; }
    press(a, 120); printf("ok %s\n", a); fflush(stdout);
  }
  ioctl(fd, UI_DEV_DESTROY); close(fd); return 0;
}
