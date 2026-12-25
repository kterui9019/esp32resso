#pragma once
#include <driver/gpio.h>
#include <driver/timer.h>
#include <esp_timer.h>
#include <soc/gpio_struct.h>
#include "replay.h"

namespace dimmer {
constexpr gpio_num_t ZC = GPIO_NUM_4, DIM = GPIO_NUM_5;
constexpr uint32_t mask = 1u << DIM;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static Phase phase;
static bool initialized = false, replayOK = false;
static void IRAM_ATTR edge(void*) {
  portENTER_CRITICAL_ISR(&mux);
  if (phase.crossing((uint32_t)esp_timer_get_time())) GPIO.out_w1tc = mask;
  portEXIT_CRITICAL_ISR(&mux);
}
static bool IRAM_ATTR pulse(void*) {
  portENTER_CRITICAL_ISR(&mux);
  if (phase.tick((uint32_t)esp_timer_get_time()))
    GPIO.out_w1ts = mask;
  else
    GPIO.out_w1tc = mask;
  portEXIT_CRITICAL_ISR(&mux);
  return false;
}
bool init() {
  if (gpio_set_level(DIM, 0) != ESP_OK) return false;
  if (gpio_set_direction(DIM, GPIO_MODE_OUTPUT) != ESP_OK) return false;
  replayOK = replay::check();
  if (!replayOK) return false;
  gpio_config_t input = {};
  input.pin_bit_mask = 1ULL << ZC;
  input.mode = GPIO_MODE_INPUT;
  input.pull_up_en = GPIO_PULLUP_ENABLE;
  input.intr_type = GPIO_INTR_POSEDGE;
  timer_config_t t = {};
  t.alarm_en = TIMER_ALARM_EN;
  t.counter_en = TIMER_PAUSE;
  t.intr_type = TIMER_INTR_LEVEL;
  t.counter_dir = TIMER_COUNT_UP;
  t.auto_reload = TIMER_AUTORELOAD_EN;
  t.divider = 80;
  initialized =
      gpio_config(&input) == ESP_OK && gpio_install_isr_service(ESP_INTR_FLAG_IRAM) == ESP_OK &&
      gpio_isr_handler_add(ZC, edge, nullptr) == ESP_OK &&
      timer_init(TIMER_GROUP_0, TIMER_0, &t) == ESP_OK &&
      timer_set_counter_value(TIMER_GROUP_0, TIMER_0, 0) == ESP_OK &&
      timer_set_alarm_value(TIMER_GROUP_0, TIMER_0, 50) == ESP_OK &&
      timer_enable_intr(TIMER_GROUP_0, TIMER_0) == ESP_OK &&
      timer_isr_callback_add(TIMER_GROUP_0, TIMER_0, pulse, nullptr, ESP_INTR_FLAG_IRAM) == ESP_OK &&
      timer_start(TIMER_GROUP_0, TIMER_0) == ESP_OK;
  return initialized;
}
Phase::Trip off() {
  portENTER_CRITICAL(&mux);
  GPIO.out_w1tc = mask;
  phase.offAt((uint32_t)esp_timer_get_time());
  const auto trip = phase.trip;
  portEXIT_CRITICAL(&mux);
  return trip;
}
struct Status {
  uint32_t raw, ignored, faults, losses, lastSkip;
};
int hz(Status* out = nullptr) {
  portENTER_CRITICAL(&mux);
  if (out) *out = {phase.inputs, phase.ignored, phase.faults, phase.losses, phase.lastSkip};
  int f =
      initialized && phase.ready((uint32_t)esp_timer_get_time()) ? (phase.period == 8333 ? 60 : 50) : 0;
  portEXIT_CRITICAL(&mux);
  return f;
}
bool set(int power, bool first = false) {
  portENTER_CRITICAL(&mux);
  bool ok = initialized && phase.set((uint32_t)esp_timer_get_time(), power, first);
  if (!ok || !power) GPIO.out_w1tc = mask;
  portEXIT_CRITICAL(&mux);
  return ok;
}
}  // namespace dimmer
