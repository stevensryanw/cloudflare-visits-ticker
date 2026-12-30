#include "power.h"
#include <Arduino.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <esp_task_wdt.h>
#include <esp_wifi.h>
#include "board.h"
#include "screen.h"

namespace {

constexpr uint32_t DEBOUNCE_MS = 30;
constexpr uint32_t RELEASE_WAIT_MS = 5000;

struct Debounced {
  uint8_t pin;
  bool down = false;
  uint32_t changing = 0;
  bool poll(uint32_t now) {
    if ((digitalRead(pin) == LOW) == down) changing = now;
    else if (now - changing >= DEBOUNCE_MS) { down = !down; changing = now; }
    return down;
  }
};

Debounced previous{PIN_PREVIOUS}, next{PIN_NEXT};
ButtonLogic logic;

bool anyPressed() { return digitalRead(PIN_PREVIOUS) == LOW || digitalRead(PIN_NEXT) == LOW; }

}  // namespace

void powerBegin() {
  for (Debounced* b : {&previous, &next}) {
    rtc_gpio_deinit(static_cast<gpio_num_t>(b->pin));
    pinMode(b->pin, INPUT_PULLUP);
  }
  delay(2);
  // The press that woke or restarted the board shouldn't also do something.
  for (Debounced* b : {&previous, &next}) b->down = digitalRead(b->pin) == LOW;
  if (anyPressed()) logic.ignoreUntilReleased();
}

Input pollButtons(uint32_t now) {
  const bool left = previous.poll(now), right = next.poll(now);
  return logic.update(left, right, now);
}

bool buttonHeld() { return previous.down || next.down; }

uint8_t restartCountdown(uint32_t now) { return logic.restartCountdown(now); }

uint8_t setupCountdown(uint32_t now) { return logic.setupCountdown(now); }

uint16_t readBatteryMv() {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogReadMilliVolts(PIN_BATTERY);
  return constrain(static_cast<int>(sum * 2 / 16) + BATTERY_CORRECTION_MV, 0, 65535);
}

bool usbConnected() { return HWCDC::isPlugged(); }

void sleepNow() {
  esp_wifi_stop();
  screenSleep();
  // Going to sleep with a button down would wake it straight away.
  for (uint32_t up = millis(); millis() - up < 100;) {
    if (anyPressed()) up = millis();
    esp_task_wdt_reset();
    delay(5);
  }
  uint64_t pins = 0;
  for (uint8_t pin : {PIN_PREVIOUS, PIN_NEXT}) {
    const auto gpio = static_cast<gpio_num_t>(pin);
    rtc_gpio_init(gpio);
    rtc_gpio_set_direction(gpio, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pullup_en(gpio);
    rtc_gpio_pulldown_dis(gpio);
    pins |= 1ULL << pin;
  }
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);  // keeps the pull-ups working
  esp_sleep_enable_ext1_wakeup_io(pins, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_deep_sleep_start();
}

void restartNow() {
  // GPIO 0 also selects the update mode at start-up, so wait until it is let go.
  const uint32_t start = millis();
  while (anyPressed() && millis() - start < RELEASE_WAIT_MS) {
    esp_task_wdt_reset();
    delay(5);
  }
  esp_restart();
}
