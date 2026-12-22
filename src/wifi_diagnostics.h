#pragma once
#include <atomic>
#include <stdint.h>

namespace home {
// Only the Wi-Fi event task writes asynchronously. Never wait on the
// controller mutex from that task, or keep any SSID, key or BSSID here.
class StationDiagnostics {
  std::atomic<uint32_t> lastReason{0};
  uint32_t started=0;
  bool startFailed=false;
 public:
  uint32_t attempts=0;
  void gotIp() { lastReason.store(0); }
  void disconnected(uint8_t reason) {
    // ASSOC_LEAVE is emitted when we deliberately change networks.
    if (reason && reason!=8) lastReason.store(reason);
  }
  void reset() {
    attempts=started=0;
    startFailed=false;
    lastReason.store(0);
  }
  void trying(uint32_t now) {
    ++attempts;
    started=now;
    startFailed=false;
  }
  void failedToStart() { startFailed=true; }
  // Once associated, leave the DHCP client running. Reapplying the station
  // config while it waits for a lease can interrupt address acquisition.
  bool retry(uint32_t now, bool associated) const {
    return !associated && now-started>=30000;
  }
  struct Report { const char* state; uint32_t reason; };
  Report report(bool configured, bool applying, bool online, bool conflict,
                bool associated, uint32_t now) const {
    if (applying) return {"applying",0};
    if (!configured) return {"unset",0};
    if (conflict) return {"ip_conflict",0};
    if (online) return {"online",0};
    if (associated) return {"waiting_ip",0};
    // Keep the most recent real failure visible during automatic retries.
    uint32_t reason=lastReason.load();
    if (reason) return {"failed",reason};
    if (startFailed) return {"start_failed",0};
    return {now-started>=20000?"failed":"connecting",0};
  }
};
} // namespace home
