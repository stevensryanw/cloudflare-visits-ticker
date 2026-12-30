#include <Arduino.h>
#include <esp_task_wdt.h>
#include <cstring>
#include "Feeds.h"
#include "Format.h"
#include "Ui.h"
#include "net.h"
#include "power.h"
#include "saved.h"
#include "screen.h"
#include "settings.h"
#include "setup_mode.h"

#ifndef TICKER_BATTERY
#define TICKER_BATTERY 0
#endif

SET_LOOP_TASK_STACK_SIZE(16 * 1024);  // setup makes secure connections from the main loop

namespace {

constexpr uint32_t WATCHDOG_MS = 15000;

RTC_DATA_ATTR Model savedModel;  // survives sleep, not a restart or power loss

Ui ui;
Battery battery{0, true};
bool sample = false, fetching = false;
RTC_DATA_ATTR View view = View::Day;  // a wake returns to the last one used
LongModel *week, *month;
Feed feeds[3];  // one for each view
FetchResult results[3] = {FetchResult::Ok, FetchResult::Ok, FetchResult::Ok};
char keptSite[sizeof(Site::name)] = "";  // to stay on the same site in the next view
uint8_t shownIndex = 0;
bool countingDown = false;

const char* reason(FetchResult r) {
  switch (r) {
    case FetchResult::NoWifi: return "No Wi-Fi";
    case FetchResult::BadKey: return "Bad key";
    case FetchResult::NoAnalytics: return "No data";
    case FetchResult::BadData: return "Bad data";
    default: return "No server";
  }
}

FetchResult lastResult() { return results[static_cast<int>(view)]; }
LongModel* longModel() { return view == View::Week ? week : month; }
uint8_t siteCount() { return view == View::Day ? savedModel.count : longModel() ? longModel()->count : 0; }
Page page(uint8_t index) { return view == View::Day ? pageOf(savedModel, index) : pageOf(*longModel(), index); }

void showKeptSite(uint32_t now) {
  const uint8_t count = siteCount();
  ui.setSiteCount(count);
  uint8_t index = 0;
  for (uint8_t i = 0; i < count; i++)
    if (strcmp(page(i).name, keptSite) == 0) index = i;
  ui.showSite(index, now);
}

void show(int direction) {
  if (countingDown) return;  // it shows the slides again when it ends
  const bool failed = lastResult() != FetchResult::Ok, day = view == View::Day;
  shownIndex = ui.index();
  if (siteCount() == 0) {
    if (day) layoutMessage("No data yet", failed ? reason(lastResult()) : "Connecting...");
    else layoutMessage(view == View::Week ? "Last 7 days" : "Last 30 days",
                       !failed ? "Loading..." : lastResult() == FetchResult::NoAnalytics ? "Still collecting" : reason(lastResult()));
    return;
  }
  char status[40];
  const Status now{ui.stayAwake(), sample, day ? savedModel.stale : longModel()->stale, failed ? reason(lastResult()) : nullptr, savedModel.fetchedAt, clockSeconds()};
  if (day) formatStatus(now, status, sizeof status);
  else formatHistory(now, longModel()->have, longModel()->want, status, sizeof status);
  layoutShow(page(shownIndex), direction, status, battery);
  const uint8_t hour = day ? savedModel.localHour : longModel()->localHour;
  screenNight(hour >= 22 || hour < 7);
}

void checkBattery() {
#if TICKER_BATTERY
  battery = {batteryPercent(readBatteryMv()), usbConnected()};
  if (battery.usb || battery.percent > 0) return;
  layoutMessage("Charge me", "Battery empty");
  for (const uint32_t start = millis(); millis() - start < 3000; delay(5)) {
    esp_task_wdt_reset();
    screenTick();
  }
  sleepNow();
#endif
}

void refresh(uint32_t now) {
  feeds[0].filled = savedModel.count > 0;
  feeds[1].filled = week && week->count > 0;
  feeds[2].filled = month && month->count > 0;
  View next;
  if (fetching || !nextFetch(feeds, view, now, next)) return;
  Feed& feed = feeds[static_cast<int>(next)];
  const bool again = feed.asked;
  feed.asked = true;
  feed.at = now;
  if (again && next == view) {
    checkBattery();
    show(0);
  }
  if (sample) return;
  fetching = true;
  fetchStart(next);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);  // never wait for a computer that isn't listening
  const esp_task_wdt_config_t watchdog = {.timeout_ms = WATCHDOG_MS, .idle_core_mask = 0, .trigger_panic = true};
  esp_task_wdt_reconfigure(&watchdog);
  esp_task_wdt_add(nullptr);

  powerBegin();
  if (!screenBegin()) {
    Serial.println("Screen did not start");
    delay(1000);
    restartNow();
  }
  checkBattery();  // before Wi-Fi, which pulls the voltage down
  Settings settings;
  settingsLoad(settings);
  const Choices chosen = choicesLoad();
  switch (setupWanted(settings)) {
    case SetupStep::Wifi: wifiSetupRun(settings);
    case SetupStep::Cloudflare: cloudflareSetupRun(settings, chosen);
    case SetupStep::None: break;
  }
  netBegin(settings, chosen);
  sample = !settings.hasWorker();
  week = newLongModel();
  month = newLongModel();
  if (sample) {
    sampleModel(savedModel);
    if (week) sampleLongModel(*week, View::Week);
    if (month) sampleLongModel(*month, View::Month);
  } else {
    savedBegin(settings, chosen);
    if (week) savedLoad(View::Week, *week);
    if (month) savedLoad(View::Month, *month);
    for (LongModel* m : {week, month})
      if (m && savedModel.count) m->localHour = savedModel.localHour;  // newer than the saved one
  }
  const uint32_t now = millis();
  ui.wake(now, siteCount());
  show(0);
  Serial.printf("%s, first screen at %lu ms, saved views %d %d\n", sample ? "Ticker started with sample data" : "Ticker started",
                static_cast<unsigned long>(millis()), week && week->count > 0, month && month->count > 0);
}

void loop() {
  esp_task_wdt_reset();
  const uint32_t now = millis();

  switch (pollButtons(now)) {
    case Input::Left: ui.press(Button::Left, now); break;
    case Input::Right: ui.press(Button::Right, now); break;
    case Input::NextView:
      if (siteCount()) snprintf(keptSite, sizeof keptSite, "%s", page(ui.index()).name);
      view = nextView(view);
      showKeptSite(now);
      show(0);
      break;
    case Input::ToggleStayAwake: ui.toggleStayAwake(now); show(0); break;
    case Input::Restart:
      layoutMessage("Restarting", "Let go of the buttons");
      screenTick();
      restartNow();
    case Input::Setup: setupRestart();
    case Input::None: break;
  }

  const bool wasEmpty = siteCount() == 0;
  FetchResult result;
  View fetched;
  if (fetching && fetchDone(result, fetched, savedModel, week, month)) {
    fetching = false;
    results[static_cast<int>(fetched)] = result;
    feeds[static_cast<int>(fetched)].failed = result != FetchResult::Ok;
    feeds[static_cast<int>(fetched)].at = now;
    Serial.printf("View %d: result %d at %lu ms\n", static_cast<int>(fetched), static_cast<int>(result), static_cast<unsigned long>(now));
    if (fetched == view) {
      if (wasEmpty && siteCount() && keptSite[0]) showKeptSite(now);
      else ui.setSiteCount(siteCount());
      show(0);
    }
    const LongModel* longer = fetched == View::Week ? week : fetched == View::Month ? month : nullptr;
    if (longer && result == FetchResult::Ok) savedKeep(fetched, *longer);
  }

  static uint8_t shownSeconds = 0;
  const uint8_t toRestart = restartCountdown(now), toSetup = setupCountdown(now);
  const uint8_t seconds = toRestart ? toRestart : toSetup;
  if (seconds != shownSeconds) {
    shownSeconds = seconds;
    countingDown = seconds > 0;
    if (seconds) {
      layoutCountdown(toRestart ? "Restarting" : "Setup", seconds);
    } else {
      show(0);
    }
  }

  if (buttonHeld()) ui.keepAwake(now);
  if (!countingDown) {
    ui.tick(now);
    if (ui.index() != shownIndex) show(ui.direction());
  }
  refresh(now);
  if (ui.shouldSleep(now)) sleepNow();

  screenTick();
  delay(2);
}
