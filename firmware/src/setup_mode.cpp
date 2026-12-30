#include "setup_mode.h"
#include <Arduino.h>
#include <esp_task_wdt.h>
#include "power.h"
#include "screen.h"
#include "setup_shared.h"

WebServer server(80);

// Survives a restart and sleep. After a power loss it holds a random value, which matches nothing.
static RTC_NOINIT_ATTR uint32_t request;

SetupStep setupWanted(const Settings& saved) {
  const auto next = static_cast<Next>(request);
  if (next != Next::Skip) request = 0;
  if (next == Next::Wifi) return SetupStep::Wifi;
  if (next == Next::Open || next == Next::Cloudflare) return saved.hasWifi() ? SetupStep::Cloudflare : SetupStep::Wifi;
  return saved.hasWifi() || next == Next::Skip ? SetupStep::None : SetupStep::Wifi;
}

void setupWait(uint32_t ms) {
  for (const uint32_t start = millis(); millis() - start < ms; delay(5)) {
    esp_task_wdt_reset();
    screenTick();
  }
}

void restartWith(Next next, const char* title, const char* detail, uint32_t ms) {
  layoutMessage(title, detail);
  setupWait(ms);
  request = static_cast<uint32_t>(next);
  restartNow();
}

void setupRestart() { restartWith(Next::Open, "Setup", "Let go of the button", 300); }

void setupWatchdog() {
  // A phone that vanishes mid-request can hold up the web server for about 20 seconds.
  const esp_task_wdt_config_t watchdog = {.timeout_ms = 30000, .idle_core_mask = 0, .trigger_panic = true};
  esp_task_wdt_reconfigure(&watchdog);
}

bool setupButtons(const char* closedDetail) {
  static uint8_t shown = 0;
  const uint32_t now = millis();
  switch (pollButtons(now)) {
    case Input::Left:
    case Input::Right: restartWith(Next::Skip, "Setup closed", closedDetail, 1000);
    case Input::Restart: restartWith(Next::Normal, "Restarting", "Let go of the buttons", 300);
    default: break;
  }
  const uint8_t seconds = restartCountdown(now);
  if (seconds == shown) return false;
  shown = seconds;
  if (seconds) layoutCountdown("Restarting", seconds);
  return !seconds;
}

void sendPage(const std::string& page) {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("Referrer-Policy", "no-referrer");  // the address holds the code
  server.send(200, "text/html; charset=utf-8", page.c_str());
}
