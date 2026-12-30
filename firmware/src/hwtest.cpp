// Checks the board itself: screen direction, both buttons, battery reading and waking up.
#include <Arduino.h>
#include "board.h"
#include "power.h"
#include "screen.h"

constexpr uint32_t SLEEP_AFTER_MS = 20000;
static RTC_DATA_ATTR uint32_t wakes = 0;

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  powerBegin();
  if (!screenBegin()) { Serial.println("Screen did not start"); return; }
  wakes++;
}

void loop() {
  static uint32_t lastPress = millis(), lastText = 0;
  const bool zero = digitalRead(PIN_PREVIOUS) == LOW, other = digitalRead(PIN_NEXT) == LOW;
  if (zero || other) lastPress = millis();
  if (millis() - lastText >= 100) {
    lastText = millis();
    char detail[64];
    snprintf(detail, sizeof detail, "Battery pin %u mV, USB %s, start %lu", readBatteryMv(), usbConnected() ? "yes" : "no",
             static_cast<unsigned long>(wakes));
    layoutMessage(zero && other ? "Both" : zero ? "Pin 0" : other ? "Pin 21" : "Press a button", detail);
  }
  screenTick();
  if (millis() - lastPress >= SLEEP_AFTER_MS) sleepNow();
  delay(2);
}
