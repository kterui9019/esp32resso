#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

// TIMEMORE Black Mirror BLE v1.0.3, TES017. This decoder is used only after
// the model number and both TIMEMORE characteristics have been checked.
namespace dot {
inline uint16_t crc(const uint8_t* p, size_t len) {
  uint16_t c = 0xffff;
  while (len--) {
    c ^= *p++;
    for (int i = 0; i < 8; ++i) c = (c >> 1) ^ ((c & 1) ? 0xa001 : 0);
  }
  return c;
}
inline void command(uint8_t* buf, bool tare) {
  buf[0] = 0xa5;
  buf[1] = 0x5a;
  buf[2] = tare ? 3 : 2;
  buf[3] = tare ? 13 : 6;
  buf[4] = buf[5] = 0;
  uint16_t c = crc(buf, 6);
  buf[6] = c >> 8;
  buf[7] = c;
}
inline void setGrams(uint8_t* buf) {
  const uint8_t request[] = {0xa5, 0x5a, 3, 6, 0, 1, 0};
  memcpy(buf, request, sizeof request);
  uint16_t c = crc(buf, 7);
  buf[7] = c >> 8;
  buf[8] = c;
}
enum Error { OK, Checksum, Overload, Tare, Length, Range, Unit, Header };
struct Reading {
  float grams;
  float stopGrams; // May cause a stop, never used to enable a stage or fill a gap.
  uint32_t sequence;
  const char* fault; // NAN without a fault means a short gap, never a measured zero.
};
struct State {
  bool connected = false, grams = false, known = false, valid = false, taring = false;
  bool zeroTail = false, unitPending = false;
  int32_t decigrams = 0;
  uint32_t last = 0, tareAt = 0, received = 0, packets = 0, weights = 0, errors = 0, unitAt = 0;
  uint8_t error = 0, lastError = 0, run = 0;
  uint8_t lastBad[20] = {};
  size_t badSize = 0;
  uint32_t confirmedAt = 0;
  bool recovering = false;
  float weight(uint32_t now) const {
    return connected && known && grams && valid && !taring && now - last < 600 ? decigrams * .1f : NAN;
  }
  Reading reading(uint32_t now) const {
    const float g = weight(now);
    const char* fault = nullptr;
    if (!connected) fault = "scaleLost";
    else if (!known || !grams) fault = "scaleUnit";
    else if (error == Overload) fault = "scaleOver";
    else if (error == Range) fault = "scaleRange";
    else if (taring || error == Tare) fault = "scaleData";
    else if (now - confirmedAt >= 600) fault = "scaleTimeout";
    else if (!isfinite(g) && !recovering) fault = "scaleData";
    // An otherwise valid zero-tail frame can stop delivery during recovery,
    // even before three consecutive frames qualify it for measurement.
    const float stopGrams = !fault && recovering && run ? decigrams * .1f : g;
    return {g, stopGrams, weights, fault};
  }
  void invalidate() {
    valid = false;
    recovering = false;
    run = 0;
  }
  void reject(uint8_t code, const uint8_t* b, size_t n) {
    // A malformed frame is a missing observation. Only an established stream
    // may recover, and rejected/unconfirmed frames never extend its deadline.
    const bool retry = (valid || recovering) && connected && known && grams && !taring &&
                       (code == Checksum || code == Header || code == Length);
    invalidate();
    recovering = retry;
    ++errors;
    error = lastError = code;
    badSize = n > sizeof lastBad ? sizeof lastBad : n;
    if (badSize) memcpy(lastBad, b, badSize);
  }
  void frame(const uint8_t* b, size_t n, uint32_t now) {
    if (n < 8 || b[0] != 0xa5 || b[1] != 0x5a || n != 8u + b[4] * 256u + b[5]) {
      reject(Length, b, n);
      return;
    }
    const uint16_t trailer = (uint16_t(b[n - 2]) << 8) | b[n - 1];
    const bool unit = (b[2] == 1 || b[2] == 2) && b[3] == 6;
    const bool reading = b[2] == 1 && b[3] == 1;
    const bool response = b[2] == 3 && (b[3] == 6 || b[3] == 13);
    // Some DOT firmware sends a reserved 00 00 trailer on notifications.
    // Keep nonzero CRC validation and reject unknown zero-tail payload layouts.
    if (trailer != crc(b, n - 2)) {
      const bool knownLayout = (reading && n == 17) || (unit && n == 9) || (response && n == 9) ||
                               (b[2] == 1 && ((b[3] == 5 && n == 10) || (b[3] == 2 && n == 9)));
      if (trailer || !knownLayout) {
        if (unit) known = grams = false;
        reject(Checksum, b, n);
        return;
      }
    }
    if (unit) {
      if (n != 9 || b[6] > 1) {
        known = grams = false;
        reject(Unit, b, n);
        return;
      }
      if (!known || grams != (b[6] == 0)) invalidate();
      known = true;
      grams = b[6] == 0;
      unitPending = false;
      return;
    }
    if (response) {
      if (n != 9 || b[6] > 1) {
        reject(Length, b, n);
        return;
      }
      if (b[3] == 6 && unitPending) {
        unitPending = false;
        if (!b[6]) {
          known = grams = false;
          reject(Unit, b, n);
        }
        // A write acknowledgement alone cannot determine the active unit.
      } else if (b[3] == 13 && !b[6] && taring) {
        taring = false;
        reject(Tare, b, n);
      }
      return;
    }
    if (!reading) return;
    if (n != 17) {
      reject(Length, b, n);
      return;
    }
    if (b[14]) {
      reject(Overload, b, n);
      return;
    }
    int32_t w = (uint32_t(b[6]) << 24) | (uint32_t(b[7]) << 16) | (uint32_t(b[8]) << 8) | b[9];
    if (w < -30000 || w > 30000) {
      reject(Range, b, n);
      return;
    }
    if (taring && now - tareAt >= 200 && abs(w) <= 2) taring = false;
    if (taring && now - tareAt > 2500) {
      taring = false;
      error = Tare;
    }
    if (error != Tare) error = OK;
    if (now - last >= 600) invalidate();
    zeroTail = trailer == 0;
    decigrams = w;
    last = now;
    ++weights;
    if (run < 3) ++run;
    valid = !zeroTail || run >= 3;
    if (valid) {
      confirmedAt = now;
      recovering = false;
    }
  }
};
// BLE notifications may split frames or contain more than one frame. Never
// carry a partial frame across a long pause, a disconnect or a parser error.
struct Decoder {
  uint8_t data[64] = {};
  size_t used = 0;
  void push(State& s, const uint8_t* p, size_t len, uint32_t now) {
    if (!len) return;
    if (used && now - s.received > 300) {
      s.reject(Length, data, used);
      used = 0;
    }
    s.received = now;
    ++s.packets;
    while (len) {
      if (!used && *p != 0xa5) {
        size_t count = 1;
        while (count < len && p[count] != 0xa5) ++count;
        s.reject(Header, p, count);
        p += count;
        len -= count;
        continue;
      }
      uint8_t byte = *p++;
      --len;
      if (used == 1 && byte != 0x5a) {
        s.reject(Header, data, 1);
        used = byte == 0xa5 ? 1 : 0;
        continue;
      }
      data[used++] = byte;
      if (used < 6) continue;
      size_t size = 8u + 256u * data[4] + data[5];
      if (size > sizeof data) {
        s.reject(Length, data, used);
        used = 0;
        continue;
      }
      if (used == size) {
        s.frame(data, size, now);
        used = 0;
      }
    }
  }
};
}  // namespace dot
