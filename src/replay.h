#pragma once
#include "phase.h"
// Only inter-arrival times, in microseconds. No GPIO or shared Phase access.
namespace replay {
static constexpr uint16_t intervals[] = {
  10006, 10002, 10000, 647, 9360, 10003, 10005, 632, 9371, 10002, 10002, 10009,
  628, 9375, 10001, 10006, 10003, 632, 9368, 10006, 631, 9375, 10005, 630,
  9372, 650, 9353, 10001, 649, 9360, 10005, 10000, 631, 9373, 10005, 9997,
  649, 9359, 628, 9375, 10006, 630, 9370, 10002, 10002, 649, 9359, 630,
  9375, 650, 9353, 10003, 10005, 631, 9368, 10009, 10003, 10007, 632, 9370,
  10003, 636, 9364, 10011, 10003, 10003, 635, 9363, 654, 9359, 631, 9372,
  10000, 637, 9364, 10011, 633, 9370, 10004, 9998, 10009, 632, 9369, 9999,
  9998, 10009, 10004, 10003, 10001, 717, 9295, 692, 9310, 712, 9290, 1789,
};
inline bool check() {
  Phase test;
  uint32_t now = 100;
  test.crossing(now);
  for (uint16_t dt : intervals) {
    now += dt;
    test.crossing(now);
    if (test.armed || test.pending || test.high || test.tick(now)) return false;
  }
  if (!test.ready(now) || test.period != 10000 || test.ignored != 28 ||
      test.inputs != 97 || test.faults != 0 || test.losses != 0) return false;
  if (test.tick(now + 66000) || test.ready(now + 66000) || test.losses != 1) return false;
  // Exercise the isolated-burst path without touching DIM or any live state.
  Phase burst;
  for (uint32_t t = 0; t <= 90000; t += 10000) burst.crossing(t);
  if (!burst.set(90000, 67, true) || !burst.crossing(100000) ||
      burst.crossing(100630) || burst.crossing(100665) || burst.crossing(100708) ||
      burst.edge != 100000 || !burst.pending || burst.trip.filteredBursts != 1) return false;
  return !burst.tick(111000) && !burst.armed && !burst.pending &&
         burst.trip.reason == Phase::Trip::Reason::Missing;
}
}
