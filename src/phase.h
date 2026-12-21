#pragma once
#include <stdint.h>
// Access under a single critical section. Time differences use unsigned us.
struct Phase {
  uint32_t edge = 0, period = 0, refresh = 0, start = 0, delay = 0;
  static constexpr uint32_t blankUs = 2000;
  uint32_t inputs = 0, ignored = 0, faults = 0, losses = 0, lastSkip = 0;
  unsigned shortRun = 0;
  unsigned good = 0, power = 0;
  bool armed = false, pending = false, high = false, seen = false;
  inline __attribute__((always_inline)) void off() {
    armed = pending = high = false;
    power = 0;
  }
  inline __attribute__((always_inline)) bool ready(uint32_t now) const { return good >= 8 && now - edge < period + 1000; }
  // true means clear DIM now. A rejected duplicate must not split an
  // existing pulse, reschedule a pulse, or move the reference timestamp.
  inline __attribute__((always_inline)) bool crossing(uint32_t now) {
    ++inputs;
    const uint32_t d = now - edge;
    if (seen && d < blankUs && shortRun < 2) {
      ++shortRun;
      ++ignored;
      lastSkip = d;
      return false;
    }
    shortRun = 0;
    const bool hadEdge = seen;
    seen = true;
    edge = now;
    high = pending = false;
    const uint32_t hzPeriod = d >= 7850 && d <= 8800 ? 8333 : d >= 9500 && d <= 10500 ? 10000 : 0;
    if (!hadEdge || !hzPeriod || period != hzPeriod) {
      if (hadEdge && (!hzPeriod || period)) ++faults;
      if (good >= 8) ++losses;
      good = 0;
      period = hadEdge ? hzPeriod : 0;
      off();
      return true;
    }
    if (good < 8) ++good;
    if (armed && power && good >= 8) {
      delay = 250 + ((period - 950) * (100 - power)) / 100;
      pending = true;
    }
    return true;
  }
  inline __attribute__((always_inline)) bool tick(uint32_t now) {
    if (seen && now - edge >= (period ? period + 1000 : 11500)) {
      if (good >= 8) ++losses;
      good = shortRun = period = 0;
      seen = false;
      off();
    }
    if (!armed) return false;
    if (!ready(now) || now - refresh >= 150000 || now - start >= 120000000) {
      off();
      return false;
    }
    uint32_t age = now - edge;
    if (pending && age >= delay) {
      pending = false;
      high = age - delay < 120;
    }
    if (high && age >= delay + 200) high = false;
    return high;
  }
  bool set(uint32_t now, int percent, bool first) {
    if (!ready(now) || percent < 0 || percent > 100 ||
        (!first && (!armed || now - refresh >= 150000 || now - start >= 120000000))) {
      off();
      return false;
    }
    if (first) {
      off();
      start = now;
      armed = true;
    }
    refresh = now;
    power = percent;
    if (!power) high = pending = false;
    return true;
  }
};
