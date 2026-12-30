#ifndef ALERTS_H
#define ALERTS_H
#include <stdbool.h>
#include <stdint.h>

enum action { NONE, LOW, VERY_LOW, CRITICAL, POWER_OFF };

struct alerts {
  bool low, very_low;
  int64_t deadline;
};

static inline enum action evaluate(struct alerts *state, int64_t now, long avg,
                                   long sample, bool discharging) {
  if (avg > 3550)
    state->low = false;
  if (avg > 3400)
    state->very_low = false;
  if (!discharging || sample <= 0 || avg >= 3300 || sample >= 3300)
    state->deadline = 0;
  if (!discharging || sample <= 0)
    return NONE;
  if (avg < 3300 && sample < 3300) {
    if (!state->deadline) {
      state->deadline = now + 30000;
      return CRITICAL;
    }
    return now >= state->deadline ? POWER_OFF : NONE;
  }
  if (!state->very_low && avg < 3375)
    return VERY_LOW;
  if (!state->low && avg > 3450 && avg < 3500)
    return LOW;
  return NONE;
}
#endif
