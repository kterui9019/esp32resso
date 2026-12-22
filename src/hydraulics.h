#pragma once
#include <math.h>

// Gauge pressure (bar), mass flow (g/s) and phase command (%).
// All-zero defaults intentionally disable compensation.
struct Hydraulics {
  float fixed = 0;
  float p1 = 0, q1 = 0, p2 = 0, q2 = 0;
  float pMax = 0, qMax = 0;  // 100% command, group open to atmosphere
  float u1 = 0, u2 = 0;     // measured commands at the two valve points
  float pLoad = 0, qLoad = 0;  // independent 100% point under load

  bool fixedValid() const { return fixed >= 0.1f && fixed <= 10; }

  // Decimal targets can round one float above the measured cap when the
  // offset is added. The controller clamps the actual command to pLoad.
  bool withinLoad(float upstream) const {
    return isfinite(upstream) && upstream <= nextafterf(pLoad, INFINITY);
  }

  bool valveValid() const {
    // Ordered comparisons reject non-finite values before division.
    if (!(q1 >= 0.1f && q2 >= q1 + 0.5f && qMax >= q2 && qMax <= 15 &&
          p1 > 0 && p2 >= p1 + 0.3f && pMax >= p2 && pMax <= 10))
      return false;
    const float slope = (p2 - p1) / (q2 - q1);
    const float intercept = p1 - slope * q1;
    return slope >= 0.05f && slope <= 3 && intercept >= 1 && intercept <= 8;
  }

  bool dynamicValid() const {
    if (!valveValid() || !(0 < u1 && u1 < u2 && u2 < 100 &&
                           pLoad >= pMax + 1 && pLoad <= 13 && qLoad > 0 && qLoad < qMax))
      return false;
    const float r1 = q1 / capacity(p1), r2 = q2 / capacity(p2);
    return r1 > 0 && r1 < r2 && r2 <= 1;
  }

  // Two-point fit and full-output ceiling as in GaggiMate #1080.
  // At q=0 this is a fitted cracking threshold. It cannot tell whether
  // the valve is open, especially during fill, hysteresis or pump-off.
  float offset(float q) const {
    if (!valveValid() || !isfinite(q) || q < 0) return NAN;
    return fminf(pMax, p1 + (q - q1) * ((p2 - p1) / (q2 - q1)));
  }

  // Approximate pump delivery under steady load. The phase command is
  // nonlinear: interpolate calibrated fractions of full delivery. Their
  // pressure independence is an assumption. Bypass flow, compression and
  // the pump dead band can make this differ from actual flow at the puck.
  float flow(float power, float pressure) const {
    if (!dynamicValid() || !(power >= 0 && power <= 100) || !isfinite(pressure) || pressure < 0)
      return NAN;
    const float r1 = q1 / capacity(p1), r2 = q2 / capacity(p2);
    float fraction;
    if (power <= u1)
      fraction = (power / u1) * r1;
    else if (power <= u2)
      fraction = r1 + (power - u1) / (u2 - u1) * (r2 - r1);
    else
      fraction = r2 + (power - u2) / (100 - u2) * (1 - r2);
    return fraction * capacity(pressure);
  }

 private:
  // Full-output line through the two independent 100% observations.
  // Extrapolate only down to p1. Hold the endpoints outside [p1,pLoad].
  float capacity(float pressure) const {
    const float p = fminf(pLoad, fmaxf(p1, pressure));
    return qLoad + (pLoad - p) / (pLoad - pMax) * (qMax - qLoad);
  }
};
