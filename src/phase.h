#pragma once
#include <stdint.h>
// Access under a single critical section. Time differences use unsigned us.
struct Phase {
  struct Trip {
    enum class Reason : uint8_t { None, Extra, Interval, Frequency, Missing, Refresh, Duration, Invalid };
    Reason reason = Reason::None;
    uint32_t elapsedUs = 0, intervalUs = 0, periodUs = 0, shortCount = 0, power = 0;
    uint32_t filteredBursts = 0;  // isolated third edges ignored since arming
    // Only translate to strings outside interrupt context.
    const char* label() const {
      switch (reason) {
        case Reason::Extra: return "extra";
        case Reason::Interval: return "interval";
        case Reason::Frequency: return "frequency";
        case Reason::Missing: return "missing";
        case Reason::Refresh: return "refresh";
        case Reason::Duration: return "duration";
        case Reason::Invalid: return "invalid";
        default: return nullptr;
      }
    }
  } trip;
  uint32_t edge = 0, period = 0, refresh = 0, start = 0, delay = 0;
  static constexpr uint32_t blankUs = 2000;
  static constexpr uint32_t burstUs = 1000;
  uint32_t inputs = 0, ignored = 0, faults = 0, losses = 0, lastSkip = 0;
  unsigned shortRun = 0;
  bool previousBurst = false;
  unsigned good = 0, power = 0;
  bool armed = false, pending = false, high = false, seen = false;
  // Capture before changing the reference period, resetting shortRun, or
  // clearing the output. Only scalar writes on the interrupt path.
  inline __attribute__((always_inline)) void latch(Trip::Reason reason, uint32_t now, uint32_t interval, unsigned shorts) {
    if (!armed || trip.reason != Trip::Reason::None) return;
    trip.reason = reason;
    trip.elapsedUs = now - start;
    trip.intervalUs = interval;
    trip.periodUs = period;
    trip.shortCount = shorts;
    trip.power = power;
  }
  inline __attribute__((always_inline)) void off() {
    armed = pending = high = false;
    power = 0;
  }
  inline __attribute__((always_inline)) bool ready(uint32_t now) const { return good >= 8 && now - edge < period + 1000; }
  void offAt(uint32_t now) {
    // hz() can notice a missing edge before the next 50 us timer tick.
    if (!ready(now)) latch(Trip::Reason::Missing, now, now - edge, shortRun);
    off();
  }
  inline __attribute__((always_inline)) void latchFailure(uint32_t now) {
    latch(!ready(now) ? Trip::Reason::Missing :
          now - refresh >= 150000 ? Trip::Reason::Refresh :
          now - start >= 120000000 ? Trip::Reason::Duration : Trip::Reason::Invalid,
          now, now - edge, shortRun);
  }
  // true means clear DIM now. A rejected duplicate must not split an
  // existing pulse, reschedule a pulse, or move the reference timestamp.
  inline __attribute__((always_inline)) bool crossing(uint32_t now) {
    ++inputs;
    const uint32_t d = now - edge;
    // After lock, tolerate one isolated burst of three duplicates inside
    // the first millisecond. Never slide the window or extend the deadline.
    const bool burst = shortRun == 2 && d < burstUs && armed && good >= 8 && !previousBurst;
    if (seen && d < blankUs && (shortRun < 2 || burst)) {
      if (burst) ++trip.filteredBursts;
      ++shortRun;
      ++ignored;
      lastSkip = d;
      return false;
    }
    const unsigned shorts = shortRun;
    previousBurst = shorts == 3;
    shortRun = 0;
    const bool hadEdge = seen;
    seen = true;
    edge = now;
    high = pending = false;
    const uint32_t hzPeriod = d >= 7850 && d <= 8800 ? 8333 : d >= 9500 && d <= 10500 ? 10000 : 0;
    if (!hadEdge || !hzPeriod || period != hzPeriod) {
      const bool extra = hadEdge && d < blankUs;
      latch(extra ? Trip::Reason::Extra : hzPeriod ? Trip::Reason::Frequency : Trip::Reason::Interval,
            now, d, shorts + (extra ? 1 : 0));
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
      latch(Trip::Reason::Missing, now, now - edge, shortRun);
      if (good >= 8) ++losses;
      good = shortRun = period = 0;
      seen = false;
      off();
    }
    if (!armed) return false;
    if (!ready(now) || now - refresh >= 150000 || now - start >= 120000000) {
      latchFailure(now);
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
      latchFailure(now);
      off();
      return false;
    }
    if (first) {
      off();
      trip = Trip{};
      start = now;
      armed = true;
    }
    refresh = now;
    power = percent;
    if (!power) high = pending = false;
    return true;
  }
};
