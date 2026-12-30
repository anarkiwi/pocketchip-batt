#define _DEFAULT_SOURCE
#include "../src/alerts.h"
#include <assert.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static int64_t elapsed = INT32_MAX;
static int ticks;

int fake_clock_gettime(clockid_t clock, struct timespec *ts) {
  assert(clock == CLOCK_MONOTONIC);
  ts->tv_sec = elapsed / 1000;
  ts->tv_nsec = (elapsed % 1000) * 1000000;
  return 0;
}

int fake_poll(struct pollfd *fds, nfds_t count, int timeout) {
  (void)fds;
  assert(count == 1 && timeout == 10000);
  elapsed += timeout;
  if (++ticks == 4)
    raise(SIGTERM);
  return 0;
}

int fake_execl(const char *path, const char *arg, ...) {
  va_list args;
  va_start(args, arg);
  assert(!strcmp(path, "/usr/bin/systemctl"));
  assert(!strcmp(arg, "systemctl"));
  const char *word;
  while ((word = va_arg(args, const char *)))
    dprintf(STDOUT_FILENO, " %s", word);
  va_end(args);
  dprintf(STDOUT_FILENO, "\n");
  exit(0);
}

static void policy(void) {
  struct alerts s = {0};
  assert(evaluate(&s, 0, 3500, 3500, true) == NONE);
  assert(evaluate(&s, 0, 3450, 3450, true) == NONE);
  assert(evaluate(&s, 0, 3375, 3375, true) == NONE);
  for (int i = 0; i < 2; i++) {
    long mv = i ? 3475 : 3374;
    long reset = i ? 3550 : 3400;
    enum action alert = i ? LOW : VERY_LOW;
    assert(evaluate(&s, 0, mv, mv, false) == NONE);
    assert(evaluate(&s, 0, mv, mv, true) == alert);
    s.low = i;
    s.very_low = !i;
    assert(evaluate(&s, 0, reset, reset, true) == NONE);
    assert(evaluate(&s, 0, mv, mv, true) == NONE);
    assert(evaluate(&s, 0, reset + 1, reset + 1, false) == NONE);
    assert(evaluate(&s, 0, mv, mv, true) == alert);
  }
  const struct {
    long avg, sample;
    bool discharging;
  } recovery[] = {{3300, 3299, true},
                  {3299, 3300, true},
                  {3299, 0, true},
                  {3299, 3299, false}};
  for (size_t i = 0; i < sizeof recovery / sizeof *recovery; i++) {
    assert(evaluate(&s, 0, 3299, 3299, true) == CRITICAL);
    assert(evaluate(&s, 29999, 3299, 3299, true) == NONE);
    assert(evaluate(&s, 30000, recovery[i].avg, recovery[i].sample,
                    recovery[i].discharging) != POWER_OFF);
    assert(!s.deadline);
  }
}

#define execl fake_execl
#define poll fake_poll
#define clock_gettime fake_clock_gettime
#define main daemon_main
#include "../src/pocketchip-batt.c"
#undef main

int main(int argc, char **argv) {
  int sockets[2];
  const char event[] = "change@/test\0SUBSYSTEM=power_supply";
  assert(socketpair(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK, 0, sockets) == 0);
  assert(write(sockets[0], event, sizeof event) == sizeof event);
  assert(uevent_power_supply(sockets[1]));
  close(sockets[0]);
  close(sockets[1]);
  policy();
  return daemon_main(argc, argv);
}
