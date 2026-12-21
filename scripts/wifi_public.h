// Public release configuration for include/wifi_local.h. No shared AP password.
// Arduino-ESP32 2.x calls initVariant before setup, after global construction.
// setup() then loads any saved SPIFFS settings, which take precedence.
#pragma once
#include <bootloader_random.h>
#include <esp_random.h>

static char setupKey[25] = {};
#define ESPRESSO_AP_PASSWORD setupKey
extern String password;

void initVariant() {
  uint8_t bytes[12];
  bootloader_random_enable();
  esp_fill_random(bytes, sizeof(bytes));
  bootloader_random_disable();
  const char hex[] = "0123456789abcdef";
  for (unsigned i = 0; i < sizeof(bytes); ++i) {
    setupKey[i * 2] = hex[bytes[i] >> 4];
    setupKey[i * 2 + 1] = hex[bytes[i] & 15];
  }
  password = setupKey;
  if (password.length() != sizeof(setupKey)-1) abort();
}

// Only the fresh bootstrap key, never an existing or user-selected password.
// UART0 is local to the USB-UART port. Do not block an active extraction.
void serialEvent() {
  if (Serial.read() != '?') return;
  Lock lock;
  if (pump.running() || shot.active || Serial.availableForWrite() < 64) return;
  if (password == setupKey) Serial.printf("espresso setup key: %s\n", setupKey);
  else Serial.println("espresso: saved Wi-Fi settings active");
}
