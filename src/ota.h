#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#if defined(ESP_PLATFORM) || defined(ARDUINO_ARCH_ESP32)
#include <esp_ota_ops.h>
#include <mbedtls/sha256.h>
#endif

// The HTTP handler owns admission, request identity and the pump interlock.
// Serialize all calls, including disconnects and inactivity checks.
class FirmwareUpdate {
 public:
  static constexpr size_t HeaderSize = 52, SlotSize = 0x330000;
  bool active() const { return total != 0; }
  bool pending() const { return committed; }
  bool expired(uint32_t now) const { return active() && now - last >= 30000; }

  bool feed(size_t index, const uint8_t* bytes, size_t len, size_t size, uint32_t now) {
    if (pending()) return false;
    if (!bytes || !len || index != received || size < HeaderSize + 288 ||
        size > HeaderSize + SlotSize || (active() && size != total) ||
        expired(now) || len > size - index)
      return fail();
    total = size;
    last = now;
    if (received < sizeof prefix) {
      size_t count = sizeof prefix - received;
      if (count > len) count = len;
      memcpy(prefix + received, bytes, count);
      received += count;
      bytes += count;
      len -= count;
      if (received < sizeof prefix) return true;
      if (!begin() || !write(prefix + HeaderSize, sizeof prefix - HeaderSize)) return fail();
    }
    if (len && !write(bytes, len)) return fail();
    received += len;
    return true;
  }

  // SHA-256 detects damage, not the identity of the publisher. Only change
  // the boot slot after the full request and the IDF image checks succeed.
  bool finish() {
    uint8_t digest[32];
    if (!opened || received != total || mbedtls_sha256_finish_ret(&sha, digest) != 0 ||
        memcmp(digest, prefix + 20, sizeof digest) != 0)
      return fail();
    // esp_ota_end consumes the handle even on validation failure.
    opened = false;
    if (esp_ota_end(handle) != ESP_OK || esp_ota_set_boot_partition(target) != ESP_OK)
      return fail();
    committed = true;
    clear();
    return true;
  }

  void abort() {
    if (opened) esp_ota_abort(handle);
    clear();
  }

 private:
  // ESP32-S3 image header + first segment header + app descriptor through
  // project_name. These 112 bytes are replayed into the inactive slot once.
  uint8_t prefix[HeaderSize + 112];
  size_t received = 0, total = 0;
  uint32_t last = 0;
  bool opened = false, committed = false;
  const esp_partition_t* target = nullptr;
  esp_ota_handle_t handle = 0;
  mbedtls_sha256_context sha{};

  static uint32_t le32(const uint8_t* p) {
    return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
  }
  static bool slot(const esp_partition_t* p) {
    return p && p->type == ESP_PARTITION_TYPE_APP && p->size == SlotSize &&
           ((p->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_0 && p->address == 0x10000) ||
            (p->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_1 && p->address == 0x340000));
  }
  bool begin() {
    const uint8_t* image = prefix + HeaderSize;
    const size_t appSize = total - HeaderSize;
    // Public image contract: ESP32-S3, DIO / 8 MB / 80 MHz, appended hash.
    if (memcmp(prefix, "ECP3220J-DOT-OTA", 16) || le32(prefix + 16) != appSize ||
        image[0] != 0xe9 || !image[1] || image[1] > 16 || image[2] != 2 || image[3] != 0x3f ||
        image[12] != 9 || image[13] != 0 || image[23] != 1 ||
        le32(image + 28) < 256 || le32(image + 28) > appSize - 32 ||
        le32(image + 32) != 0xabcd5432u)
      return false;
    const auto* app = esp_ota_get_app_description();
    if (!app || !app->project_name[0] || memcmp(app->project_name, image + 80, 32)) return false;
    const auto* running = esp_ota_get_running_partition();
    const auto* boot = esp_ota_get_boot_partition();
    if (!slot(running) || !boot || boot->address != running->address) return false;
    target = esp_ota_get_next_update_partition(running);
    if (!slot(target) || target->address == running->address || appSize > target->size) return false;
    mbedtls_sha256_init(&sha);
    if (mbedtls_sha256_starts_ret(&sha, 0) ||
        esp_ota_begin(target, OTA_WITH_SEQUENTIAL_WRITES, &handle) != ESP_OK)
      return false;
    opened = true;
    return true;
  }
  bool write(const uint8_t* bytes, size_t n) {
    return !mbedtls_sha256_update_ret(&sha, bytes, n) && esp_ota_write(handle, bytes, n) == ESP_OK;
  }
  void clear() {
    mbedtls_sha256_free(&sha);
    opened = false;
    target = nullptr;
    received = total = 0;
  }
  bool fail() {
    abort();
    return false;
  }
};
