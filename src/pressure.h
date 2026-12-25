#pragma once
#include <stdint.h>
#include <math.h>

struct Pressure {
  float values[5] = {};
  unsigned count = 0, next = 0;
  float average = 0;

  void reset() { count = next = 0; }
  float sample(float volts, float zero) {
    values[next] = volts;
    next = (next + 1) % 5;
    if (count < 5) ++count;
    average = 0;
    for (unsigned i = 0; i < count; ++i) average += values[i];
    average /= count;
    float bar = (average - zero) * 4.0f;
    return bar < 0 ? 0 : bar;
  }
};

// Use full precision in the controller, independent of the rounded LCD/web display.
// Pre-start software limit only. Calibration and run-time cutoffs are independent.
constexpr float StartPressureLimitBar = 2.0f;
enum class StartState { Ready, History, Busy, Sensor, Samples, Pressure, Sync };
inline const char* startLabel(StartState state) {
  switch(state) {
    case StartState::Ready: return "ready";
    case StartState::History: return "history";
    case StartState::Busy: return "busy";
    case StartState::Sensor: return "sensor";
    case StartState::Samples: return "samples";
    case StartState::Pressure: return "pressure";
    case StartState::Sync: return "sync";
  }
  return "unknown";
}
inline StartState checkStart(bool held, bool running, bool recording, unsigned count,
                             uint32_t ageMs, float raw, float avg, unsigned hz) {
  if (held) return StartState::History;
  if (running || recording) return StartState::Busy;
  if (!isfinite(raw) || !isfinite(avg)) return StartState::Sensor;
  if (count != 5 || ageMs >= 100) return StartState::Samples;
  if (raw >= StartPressureLimitBar || avg >= StartPressureLimitBar) return StartState::Pressure;
  if (!hz) return StartState::Sync;
  return StartState::Ready;
}

// Standby measurements feed the chart, never the flash recorder.
struct Shot {
  bool active = false;
  uint32_t start = 0;
  void begin(uint32_t now) {
    start = now;
    active = true;
  }
  bool due(uint32_t now, bool running, uint32_t stoppedAt, float pressure) const {
    return active && !running && (now - stoppedAt >= 3000 || !isfinite(pressure));
  }
};
