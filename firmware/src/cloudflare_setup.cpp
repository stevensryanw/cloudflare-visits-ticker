#include <Arduino.h>
#include <WiFi.h>
#include <algorithm>
#include <esp_random.h>
#include <esp_task_wdt.h>
#include "net.h"
#include "power.h"
#include "screen.h"
#include "settings.h"
#include "setup_mode.h"
#include "setup_shared.h"

namespace {

// The "Deploy to Cloudflare" link. Its project must be public for other people to use it.
constexpr char DEPLOY_URL[] = "https://deploy.workers.cloudflare.com/?url=https://github.com/stevensryanw/visits-ticker-template";
constexpr uint32_t WIFI_LIMIT_MS = 12000, STEP_LIMIT_MS = 6000;  // with the answer, stays inside the 30 second watchdog
constexpr uint32_t IDLE_LIMIT_MS = 1800000;  // creating the token and the Worker takes a while

Guide guide;
Choices chosen;
std::vector<SiteChoice> sites;
uint32_t lastUse = 0;
Next leaving = Next::Normal;
const char *leavingTitle = nullptr, *leavingDetail = "";

void showInstructions() {
  const std::string address = WiFi.localIP().toString().c_str();
  const std::string link = "http://" + address + "/?c=" + guide.code;
  const std::string steps = "Scan with a phone or computer\non your home Wi-Fi, or go to\n#FFFFFF " + address + "#\nCode #FFFFFF " + guide.code + "#";
  layoutSetup(guide.saved.hasWorker() ? "Ticker setup" : "Cloudflare setup", link.c_str(), steps.c_str(), "");
}

bool allowed() {
  lastUse = millis();
  if (server.arg("c") == guide.code.c_str()) return true;
  sendPage(codePage(server.hasArg("c")));
  return false;
}

std::string reason;  // from the Worker, when it can't read the numbers

std::string explain(FetchResult result) {
  switch (result) {
    case FetchResult::BadKey: return "The Worker refused the key. Its DEVICE_KEY must match the key in step 2.";
    case FetchResult::NoAnalytics: return "The Worker is connected, but couldn't get your numbers from Cloudflare. If this mentions 401, 403 or access, check its CF_API_TOKEN. " + reason;
    case FetchResult::BadData: return "That address answered, but not as an up-to-date ticker Worker with a DEVICE_KEY.";
    default: return "No ticker Worker answered at that address. A new one can take a minute to start.";
  }
}

FetchResult loadSites(const Settings& settings) {
  layoutMessage("Checking...", "Asking your Worker");
  setupWait(50);
  std::string body;
  FetchResult result = netProve(settings, STEP_LIMIT_MS);  // or a mistyped address would be given the key
  esp_task_wdt_reset();
  if (result == FetchResult::Ok) result = netGet(settings, "/sites", {}, STEP_LIMIT_MS, body);
  esp_task_wdt_reset();
  reason = result == FetchResult::NoAnalytics ? workerReason(body) : "";
  if (result == FetchResult::Ok && !parseSites(body.c_str(), sites)) result = FetchResult::BadData;
  showInstructions();
  return result;
}

void sendGuide(const std::string& problem) {
  guide.problem = problem;
  sendPage(guidePage(guide));
}

void handleConnect() {
  if (!allowed()) return;
  const std::string typedKey = server.arg("key").c_str();
  guide.typedUrl = server.arg("url").c_str();
  Settings next;
  if (const char* wrong = applyWorker(guide.typedUrl, typedKey, guide.ownKey, guide.saved, next)) return sendGuide(wrong);
  FetchResult result = loadSites(next);
  if (result == FetchResult::BadKey && typedKey.empty() && guide.ownKey != next.key) {
    // The same Worker may have been created again with the new key.
    applyWorker(guide.typedUrl, guide.ownKey, guide.ownKey, guide.saved, next);
    result = loadSites(next);
  }
  if (result != FetchResult::Ok) return sendGuide(explain(result));
  if (!settingsSave(next)) return sendGuide("It works, but the display couldn't save it. Try again.");
  guide.saved = next;
  if (const Choices kept{stillChosen(chosen.sites, sites), chosen.zone}; kept.sites != chosen.sites && choicesSave(kept)) chosen = kept;
  guide.typedUrl.clear();
  if (guide.ownKey == next.key) {
    ownKeyForget();
    guide.ownKey = ownKeyLoad();
  }
  showInstructions();
  sendPage(sitesPage(guide.code, sites, chosen.sites, chosen.zone, ""));
}

void handleSites() {
  if (!allowed()) return;
  if (!guide.saved.hasWorker()) return sendGuide("Connect your Worker first.");
  const FetchResult result = loadSites(guide.saved);
  if (result != FetchResult::Ok) return sendGuide(explain(result));
  sendPage(sitesPage(guide.code, sites, chosen.sites, chosen.zone, ""));
}

void leave(Next next, const char* title, const char* detail) {
  leaving = next;
  leavingTitle = title;
  leavingDetail = detail;
  lastUse = millis();
}

void handleSaveSites() {
  if (!allowed()) return;
  std::vector<std::string> names;
  for (int i = 0; i < server.args(); i++)
    if (server.argName(i) == "site") names.push_back(server.arg(i).c_str());
  Choices next = chosen;  // so a mistake in one keeps the other
  const char* wrongSites = applySites(names, next.sites);
  const char* wrong = applyZone(server.arg("zone").c_str(), next.zone);
  if (wrongSites) wrong = wrongSites;
  if (!wrong && !choicesSave(next)) wrong = "The display couldn't save that. Try again.";
  if (wrong) return sendPage(sitesPage(guide.code, sites, next.sites, next.zone, wrong));
  chosen = next;
  sendPage(notePage("All set", "The display is starting with your websites. Hold one button for 10 seconds to change anything later."));
  leave(Next::Normal, "All set", "Starting the ticker");
}

}  // namespace

void cloudflareSetupRun(const Settings& saved, const Choices& choices) {
  setupWatchdog();
  guide.saved = saved;
  guide.deployUrl = DEPLOY_URL;
  chosen = choices;
  layoutMessage("Setup", "Connecting to Wi-Fi...");
  setupWait(50);
  if (!netConnect(saved, WIFI_LIMIT_MS)) restartWith(Next::Wifi, "No Wi-Fi", "Opening Wi-Fi setup", 2000);
  esp_task_wdt_reset();
  uint8_t random[10];
  esp_fill_random(random, sizeof random);
  guide.code = setupPassword(random);
  guide.ownKey = ownKeyLoad();

  server.on("/", HTTP_GET, [] { if (allowed()) sendGuide(""); });
  server.on("/connect", HTTP_POST, handleConnect);
  server.on("/sites", HTTP_GET, handleSites);
  server.on("/sites", HTTP_POST, handleSaveSites);
  server.on("/wifi", HTTP_POST, [] {
    if (!allowed()) return;
    sendPage(notePage("Look at the display", "Scan the new code there to choose another Wi-Fi network."));
    leave(Next::Wifi, "Wi-Fi setup", "One moment");
  });
  server.onNotFound([] { server.send(404, "text/plain", "Not found"); });
  server.begin();
  showInstructions();
  Serial.println("Cloudflare setup is open");
  lastUse = millis();

  for (;;) {
    esp_task_wdt_reset();
    server.handleClient();
    if (setupButtons(guide.saved.hasWorker() ? "Starting the ticker" : "Showing sample numbers")) showInstructions();
    const uint32_t now = millis();
    if (leavingTitle && now - lastUse >= 700) restartWith(leaving, leavingTitle, leavingDetail, 1500);
    if (now - lastUse >= IDLE_LIMIT_MS) sleepNow();
    screenTick();
    delay(2);
  }
}
