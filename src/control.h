#pragma once
#include <stdint.h>
#include <math.h>

constexpr int MaxStages = 8, MaxProfiles = 8;
struct Stage {
  char name[49];
  bool pressure, ramp;
  float target;
  uint32_t duration;
  float weight;
  float until;  // >0: advance on rising threshold, stop on timeout
};
struct Profile {
  char name[65];
  int count;
  Stage steps[MaxStages];
};
inline float limit(float n, float lo, float hi) { return n < lo ? lo : n > hi ? hi : n; }
struct Controller {
  const Profile* profile = nullptr;
  int index = 0;
  uint32_t owner = 0, started = 0, since = 0, last = 0, heartbeat = 0, elapsed = 0;
  bool needsScale = false;
  float correction = 1.5f, peak = 0;
  float kp = 8, ki = 3, manual = 0, integral = 0, from = 0, target = 0;
  int output = 0;
  const char* reason = "idle";
  bool running() const { return owner != 0; }
  void stop(const char* why, uint32_t now) {
    if (running()) elapsed = now - started;
    output = 0;
    owner = 0;
    profile = nullptr;
    reason = why;
  }
  void begin(uint32_t client, uint32_t now, const Profile* p, int power, float bar) {
    needsScale = false;
    peak = 0;
    if (p)
      for (int i = 0; i < p->count; i++)
        if (p->steps[i].weight > 0) needsScale = true;
    owner = client;
    profile = p;
    index = 0;
    manual = power;
    target = 0;
    output = 0;
    integral = 0;
    elapsed = 0;
    started = since = last = heartbeat = now;
    from = p && p->steps[0].pressure ? bar : 0;
    reason = "run";
  }
  void update(uint32_t now, float raw, float bar, bool synced, float grams = NAN) {
    if (!running()) return;
    elapsed = now - started;
    if (!isfinite(raw) || !isfinite(bar)) return stop("sensor", now);
    if (raw >= 14 || bar >= 14) return stop("pressure", now);
    if (needsScale && (!isfinite(grams) || grams < -1 || grams < peak - 2.f)) return stop("scale", now);
    if (needsScale && grams > peak) peak = grams;
    if (needsScale && grams >= profile->steps[profile->count - 1].weight - correction - .0001f)
      return stop("weight", now);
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
    const Stage* s = profile->steps + index;
    if (s->weight > 0) {
      if (now - since >= s->duration) return stop("threshold", now);
    }
    if (s->until > 0 && bar < s->until && now - since >= s->duration) return stop("threshold", now);
    if (now - since >= s->duration || (s->until > 0 && bar >= s->until)) {
      if (++index >= profile->count) return stop("done", now);
      const Stage* next = profile->steps + index;
      from = next->pressure ? (s->pressure ? target : bar) : output;
      if (!s->pressure) integral = 0;
      s = next;
      since = now;
    }
    target = s->ramp ? from + (s->target - from) * ((now - since) / (float)s->duration) : s->target;
    if (!s->pressure) {
      output = lroundf(target);
      return;
    }
    const float err = target - bar;
    const float sum = limit(integral + err * ki * dt, 0, 100);
    if (kp * err + sum <= 100 || err < 0) integral = sum;
    output = lroundf(limit(kp * err + integral, 0, 100));
  }
};
