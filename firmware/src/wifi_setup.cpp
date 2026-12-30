#include "setup_mode.h"
#include <Arduino.h>
#include <algorithm>
#include <DNSServer.h>
#include <WiFi.h>
#include <esp_random.h>
#include <esp_task_wdt.h>
#include "power.h"
#include "screen.h"
#include "settings.h"
#include "setup_shared.h"

namespace {

constexpr char NETWORK[] = "Ticker-Setup";
constexpr uint32_t CONNECT_LIMIT_MS = 20000, REPLY_MS = 700, IDLE_LIMIT_MS = 600000;

DNSServer dns;
Settings saved;    // what the display uses now
Settings draft;    // what the page shows: `saved`, then whatever was typed last
Settings pending;  // being tried
std::vector<std::string> networks;
std::string password, problem;
bool testing = false, begun = false;
uint32_t testStart = 0, lastUse = 0;

void scan() {
  esp_task_wdt_reset();
  const int found = WiFi.scanNetworks();
  esp_task_wdt_reset();
  if (found < 0) return;
  networks.clear();
  for (int i = 0; i < found; i++) {  // strongest first
    const std::string name = WiFi.SSID(i).c_str();
    if (!name.empty() && std::find(networks.begin(), networks.end(), name) == networks.end()) networks.push_back(name);
  }
  WiFi.scanDelete();
}

void showInstructions() {
  const std::string code = std::string("WIFI:T:WPA;S:") + NETWORK + ";P:" + password + ";;";
  const std::string steps = std::string("1. Scan the code, or join\n#FFFFFF ") + NETWORK + "#\nPassword #FFFFFF " + password +
                            "#\n2. Fill in the page that opens,\nor go to #FFFFFF 192.168.4.1#";
  layoutSetup("Wi-Fi setup", code.c_str(), steps.c_str(), problem.c_str());
}

void handlePage() {
  lastUse = millis();
  if (server.hasArg("scan") && !testing) scan();
  sendPage(wifiPage(draft, networks, problem));
}

void handleSave() {
  lastUse = millis();
  if (!testing) {
    const String other = server.arg("other");
    const std::string ssid = (other.length() ? other : server.arg("ssid")).c_str(), typed = server.arg("password").c_str();
    const char* wrong = applyWifi(ssid, typed, draft, pending);
    draft = wifiDraft(ssid, typed, draft);
    if (wrong) {
      sendPage(wifiPage(draft, networks, wrong));
      return;
    }
    testing = true;
    begun = false;
    testStart = millis();
    layoutMessage("Connecting...", pending.ssid);
  }
  // Joining the home network can drop the phone, so the display has the final word.
  sendPage(notePage("Look at the display", "If it connected, scan the next code there with your phone back on your home Wi-Fi. "
                                           "If it didn't, join Ticker-Setup again to retry."));
}

void testConnection(uint32_t now) {
  if (!begun) {
    if (now - testStart < REPLY_MS) return;  // lets the reply reach the phone first
    begun = true;
    testStart = now;
    WiFi.setAutoReconnect(true);
    WiFi.begin(pending.ssid, pending.password);
    return;
  }
  const wl_status_t status = WiFi.status();
  if (status == WL_CONNECTED) {
    if (settingsSave(pending))
      restartWith(pending.hasWorker() ? Next::Normal : Next::Cloudflare, "Connected", pending.hasWorker() ? "Starting the ticker" : "Next: Cloudflare", 2000);
    problem = "Connected, but the details couldn't be saved. Try again.";
  } else if (now - testStart < CONNECT_LIMIT_MS) {
    return;
  } else {
    problem = status == WL_NO_SSID_AVAIL ? "Network not found. It must be 2.4 GHz."
              : status == WL_IDLE_STATUS ? "Joined, but the router gave no address."
                                         : "Couldn't connect. Check the password.";
  }
  WiFi.setAutoReconnect(false);  // or a late retry could spoil the next attempt
  WiFi.disconnect();
  testing = false;
  lastUse = now;
  showInstructions();
}

}  // namespace

void wifiSetupRun(const Settings& current) {
  setupWatchdog();
  saved = draft = current;
  layoutMessage("Wi-Fi setup", "Looking for networks...");
  setupWait(50);

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);  // scan first, so no unprotected default network appears meanwhile
  scan();
  uint8_t random[10];
  esp_fill_random(random, sizeof random);  // after Wi-Fi starts, which makes it truly random
  password = setupPassword(random);
  if (!WiFi.softAP(NETWORK, password.c_str(), 1, 0, 2)) restartWith(Next::Skip, "Setup failed", "Hold one button to try again", 3000);
  dns.start(53, "*", WiFi.softAPIP());
  server.on("/", HTTP_GET, handlePage);
  server.on("/save", HTTP_POST, handleSave);
  // Phones open the page by themselves when their own check is sent here.
  server.onNotFound([] {
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
  });
  server.begin();
  showInstructions();
  Serial.println("Wi-Fi setup is open");
  lastUse = millis();

  for (;;) {
    esp_task_wdt_reset();
    server.handleClient();
    if (setupButtons(saved.hasWifi() ? "Nothing changed" : "Showing sample numbers")) {
      if (testing) layoutMessage("Connecting...", pending.ssid);
      else showInstructions();
    }
    const uint32_t now = millis();
    if (testing) testConnection(now);
    else if (now - lastUse >= IDLE_LIMIT_MS) sleepNow();
    screenTick();
    delay(2);
  }
}
