#pragma once
#include <stdint.h>
#include <math.h>
#include "hydraulics.h"
#include "dot.h"

enum class Basis : uint8_t { Sensor, Fixed, Dynamic, Trial };
inline const char* modeName(Basis m) {
  if (m == Basis::Trial) return "trial";
  return m == Basis::Dynamic ? "dynamic" : m == Basis::Fixed ? "fixed" : "sensor";
}
inline bool flowCorrected(Basis m) { return m == Basis::Dynamic || m == Basis::Trial; }

constexpr int MaxStages = 8, MaxProfiles = 8;
constexpr float MaxExtendedPuck = 9.f;
// The installed 0–1.6 MPa transducer must be able to observe the request.
// Check compatibility before arming, independently of the pump command.
constexpr float SensorSpanBar = 16.f;
struct Stage {
  char name[49];
  bool pressure, ramp;
  float target;
  uint32_t duration;
  float weight;
  float until;  // >0: advance on rising threshold, stop on timeout (always upstream bar)
  Basis mode;
  bool extended;  // Request beyond the calibrated range.
  float ratio;    // 1:x, only on the final stage. Zero for time or fixed grams.
};
struct Profile {
  char name[65];
  int count;
  Stage steps[MaxStages];
  bool calibration;
  // Only the immutable built-in load run is a measurement. A normal recipe
  // with the same name or command remains an ordinary recipe.
  static const Profile& loadProfile() {
    static const Profile load = {
      "負荷測定", 1, {{"負荷測定", false, false, 100, 20000, 0, 0, Basis::Sensor, false, 0}}, false};
    return load;
  }
  bool measurement() const { return calibration || this == &loadProfile(); }
  float ratio() const {
    return count >= 1 && count <= MaxStages ? steps[count - 1].ratio : 0;
  }
  static bool validRatio(float x) {
    return x >= .1f && x <= 10 && roundf(x * 100) / 100 == x;
  }
  // Resolve once before starting. Scale units are 0.1 g, including ties.
  float goalFor(float dose) const {
    if (count < 1 || count > MaxStages) return NAN;
    const auto& last = steps[count - 1];
    if (!last.ratio) return last.weight;
    if (last.weight || !validRatio(last.ratio) ||
        !(dose >= 1 && dose <= 100 && roundf(dose * 10) / 10 == dose)) return NAN;
    const long tenths = (lroundf(dose * 10) * lroundf(last.ratio * 100) + 50) / 100;
    return tenths >= 10 && tenths <= 5000 ? tenths / 10.f : NAN;
  }
  bool corrected() const {
    for(int i=0; i<count; ++i) if(steps[i].mode!=Basis::Sensor) return true;
    return false;
  }
  bool usesTrial() const {
    for(int i=0; i<count; ++i) if(steps[i].mode==Basis::Trial) return true;
    return false;
  }
  bool allowed(const Hydraulics& h, const Hydraulics* trial=nullptr) const {
    if(count<1 || count>MaxStages || (calibration && count!=7)) return false;
    for(int i=0; i<count; ++i) {
      const Stage& s=steps[i];
      if(s.ratio && (measurement() || i != count-1 || s.weight || s.until || !validRatio(s.ratio))) return false;
      if(s.weight && (i != count-1 || !(s.weight >= 1 && s.weight <= 500))) return false;
      if(s.extended && s.mode==Basis::Sensor) return false;
      if(calibration && (s.mode!=Basis::Sensor || s.pressure!=(i!=6) || s.ramp ||
          s.duration!=8000 || s.weight!=0 || s.until!=0 ||
          s.target!=(i==6 ? 100.f : 4.f+.5f*i))) return false;
      if(s.mode==Basis::Sensor) continue;
      if(!s.pressure || !(s.target>=.1f && s.target<=MaxExtendedPuck)) return false;
      if(s.mode==Basis::Fixed) {
        if(!h.fixedValid() || s.target+h.fixed>SensorSpanBar) return false;
      } else if(flowCorrected(s.mode)) {
        const auto* model = s.mode==Basis::Trial ? trial : &h;
        if(!model || !model->dynamicValid() ||
           s.target+model->pMax>SensorSpanBar ||
           (!s.extended && !model->withinLoad(s.target+model->pMax))) return false;
      } else return false;
    }
    return true;
  }
};
inline float limit(float n, float lo, float hi) { return n < lo ? lo : n > hi ? hi : n; }
struct Controller {
  static constexpr float deliveryGrams = 2.f;
  static constexpr uint32_t deliveryMs = 350, smallDipMs = 150;
  const Profile* profile = nullptr;
  int index = 0;
  uint32_t owner = 0, started = 0, since = 0, last = 0, heartbeat = 0, elapsed = 0;
  bool needsScale = false;
  float goalGrams = 0;
  float correction = 1.5f, peak = 0, previousGrams = 0, flowFloor = 0;
  uint32_t weightSequence = 0, lowSince = 0, flowSince = 0;
  bool weightSuspect = false;
  float kp = 8, ki = 3, manual = 0, integral = 0, from = 0, target = 0;
  int output = 0;
  Hydraulics hydraulics, trialHydraulics;
  // PI and safety always operate on upstream bar. Only the setpoint is translated.
  float puck = NAN, flow = NAN, drop = NAN, puckTarget = NAN;
  float filteredFlow = 0, trialFlow = 0;
  const Hydraulics& model(Basis mode) const {
    return mode == Basis::Trial ? trialHydraulics : hydraulics;
  }
  float offsetFor(Basis mode) const {
    if (mode == Basis::Fixed) return hydraulics.fixed;
    if (mode == Basis::Dynamic) return hydraulics.offset(filteredFlow);
    if (mode == Basis::Trial) return trialHydraulics.offset(trialFlow);
    return 0;
  }
  const char* reason = "idle";
  bool running() const { return owner != 0; }
  void stop(const char* why, uint32_t now) {
    if (running()) elapsed = now - started;
    output = 0;
    owner = 0;
    profile = nullptr;
    reason = why;
  }
  void begin(uint32_t client, uint32_t now, const Profile* p, int power, float bar,
             const Hydraulics* trial=nullptr, float dose=NAN) {
    puck = flow = drop = puckTarget = NAN;
    filteredFlow = trialFlow = 0;
    goalGrams = 0;
    needsScale = false;
    if (p && !p->allowed(hydraulics, trial)) return stop("model", now);
    const float goal = p ? p->goalFor(dose) : 0;
    if (!isfinite(goal) || (goal > 0 && !(goal > correction + .5f))) return stop("dose", now);
    goalGrams = goal;
    trialHydraulics = trial && p && p->usesTrial() ? *trial : Hydraulics{};
    needsScale = goalGrams > 0 || (p && p->measurement());
    peak = previousGrams = flowFloor = 0;
    weightSequence = lowSince = flowSince = 0;
    weightSuspect = false;
    owner = client;
    profile = p;
    index = 0;
    manual = power;
    target = 0;
    output = 0;
    integral = 0;
    elapsed = 0;
    started = since = last = heartbeat = now;
    from = p && p->steps[0].pressure ? fmaxf(0, bar - offsetFor(p->steps[0].mode)) : 0;
    reason = "run";
  }
  const char* checkWeight(uint32_t now, const dot::Reading& reading) {
    const float grams = reading.grams;
    if (!isfinite(grams)) {
      // Do not count across a data gap to establish or raise a peak.
      flowFloor = previousGrams = 0;
      return nullptr;
    }
    if (weightSequence == reading.sequence) return nullptr;
    weightSequence = reading.sequence;
    const bool low = grams < -1.f || grams < peak - 2.f;
    if (low && !weightSuspect) lowSince = now;
    // Allow a brief, small negative excursion only before delivery.
    const bool allowDip = peak < deliveryGrams && grams > -3.f &&
                          previousGrams > -3.f && now - lowSince < smallDipMs;
    if (low && weightSuspect && !allowDip)
      return grams < -1.f ? "scaleNegative" : "scaleDrop";
    weightSuspect = low;

    if (peak >= deliveryGrams) {
      peak = fmaxf(peak, fminf(previousGrams, grams));
    } else if (grams < deliveryGrams) {
      flowFloor = 0;
    } else if (flowFloor == 0) {
      flowFloor = grams;
      flowSince = now;
    } else {
      // A brief upward bump followed by zero must not look like cup removal.
      flowFloor = fminf(flowFloor, grams);
      if (now - flowSince >= deliveryMs) peak = flowFloor;
    }
    previousGrams = grams;
    return nullptr;
  }
  void update(uint32_t now, float raw, float bar, bool synced, float grams = NAN) {
    update(now, raw, bar, synced, dot::Reading{grams, grams, now, isfinite(grams) ? nullptr : "scale"});
  }
  void update(uint32_t now, float raw, float bar, bool synced, const dot::Reading& reading) {
    if (!running()) return;
    elapsed = now - started;
    if (!isfinite(raw) || !isfinite(bar)) return stop("sensor", now);
    const float grams = reading.grams;
    const bool measuring = profile && profile->measurement();
    // Dedicated measurements have their own abort criteria. During brewing
    // pressure still drives PI, but a crossing alone is not an end condition.
    if (measuring && (raw >= 14 || bar >= 14)) return stop("pressure", now);
    if (measuring && (reading.stopGrams >= 450 || (profile->calibration && (raw >= 10 || bar >= 10))))
      return stop("calibration", now);
    if (needsScale && reading.fault) return stop(reading.fault, now);
    // Both full-output measurements require an uninterrupted scale signal.
    if (measuring && (!profile->calibration || index == 6) && !isfinite(grams)) return stop("scaleData", now);
    if (goalGrams > 0 && reading.stopGrams >= goalGrams - correction - .0001f)
      return stop("weight", now);
    if (needsScale) {
      if (const char* fault = checkWeight(now, reading)) return stop(fault, now);
    }
    if (!synced) return stop("sync", now);
    if (elapsed >= 120000) return stop("time", now);
    if (now - heartbeat >= 10000) return stop("offline", now);
    if (now - last >= 150) return stop("stale", now);
    const float dt = (now - last) * .001f;
    last = now;
    if (!profile) {
      output = (int)manual;
      return;
    }
    // Estimate delivery from the preceding actuator command. Do not feed
    // instantaneous positive flow feedback into the PI loop at the same tick.
    // Warm each model separately, so entering a ramp never uses a flow
    // estimate calculated from a different calibration.
    const auto sampleFlow = [&](const Hydraulics& h, float& filtered) {
      if (!h.dynamicValid()) return true;
      const float q = h.flow(output, bar);
      if (!isfinite(q)) return false;
      filtered += (q - filtered) * dt / (.30f + dt);
      return true;
    };
    if (!measuring && (!sampleFlow(hydraulics, filteredFlow) ||
                       !sampleFlow(trialHydraulics, trialFlow))) return stop("model", now);
    const Stage* s = profile->steps + index;
    if (goalGrams > 0 && index == profile->count - 1 && now - since >= s->duration)
      return stop("threshold", now);
    if (s->until > 0 && bar < s->until && now - since >= s->duration) return stop("threshold", now);
    if (now - since >= s->duration || (s->until > 0 && bar >= s->until)) {
      if (++index >= profile->count) return stop("done", now);
      // Do not enter the unrestricted final command if the preceding 48 s
      // produced no credible water mass at the group.
      if (profile->calibration && index == 6) {
        if (!isfinite(grams) || weightSuspect) return stop("scaleData", now);
        if (grams < deliveryGrams || peak < deliveryGrams) return stop("dry", now);
      }
      const Stage* next = profile->steps + index;
      // Stay in the next stage's units, even when changing reference.
      if (!next->pressure) from = output;
      else if (s->pressure && next->mode == s->mode && (s->mode == Basis::Sensor || isfinite(puckTarget)))
        from = s->mode == Basis::Sensor ? target : puckTarget;
      else from = fmaxf(0, bar - offsetFor(next->mode));
      // A power-to-pressure transition can start at a measured value higher
      // than either recipe endpoint. Keep its starting estimate in range.
      if (next->mode != Basis::Sensor) {
        const auto& h = model(next->mode);
        const float span = next->mode == Basis::Fixed ? SensorSpanBar - h.fixed :
            (next->extended ? SensorSpanBar : h.pLoad) - h.pMax;
        from = fminf(from, fminf(MaxExtendedPuck, span));
      }
      if (!s->pressure) integral = 0;
      s = next;
      since = now;
    }
    const auto& h = model(s->mode);
    flow = !measuring && output>0 && h.dynamicValid()
           ? (s->mode == Basis::Trial ? trialFlow : filteredFlow) : NAN;
    drop = puck = puckTarget = NAN;
    target = s->ramp ? from + (s->target - from) * ((now - since) / (float)s->duration) : s->target;
    if (!s->pressure) {
      output = lroundf(target);
      return;
    }
    if (s->mode != Basis::Sensor) {
      drop = offsetFor(s->mode);
      puckTarget = target;
      target += drop;
      // PI follows the full compensated request. Only output saturates.
      if (!isfinite(target)) return stop("model", now);
      if (!s->extended && flowCorrected(s->mode)) {
        if (!h.withinLoad(target)) return stop("model", now);
      }
      // With no commanded delivery or before cracking, pressure downstream is unknown.
      if (output > 0 && bar > drop) puck = bar - drop;
    }
    const float err = target - bar;
    const float sum = limit(integral + err * ki * dt, 0, 100);
    if (kp * err + sum <= 100 || err < 0) integral = sum;
    output = lroundf(limit(kp * err + integral, 0, 100));
  }
};
