#include "settings.h"
#include <Preferences.h>
#include <esp_random.h>

constexpr char SPACE[] = "ticker", NAME[] = "settings1", SITES[] = "sites", ZONE[] = "zone", OWN_KEY[] = "ownkey";

void settingsLoad(Settings& out) {
  Preferences store;
  out = {};
  if (!store.begin(SPACE, true)) return;
  if (store.getBytesLength(NAME) == sizeof out) store.getBytes(NAME, &out, sizeof out);
  store.end();
}

// One value, so losing power while saving leaves either the old settings or the new ones.
bool settingsSave(const Settings& settings) {
  Preferences store;
  if (!store.begin(SPACE, false)) return false;
  const bool ok = store.putBytes(NAME, &settings, sizeof settings) == sizeof settings;
  store.end();
  return ok;
}

static std::string loadText(const char* name) {
  Preferences store;
  if (!store.begin(SPACE, true)) return "";
  const String text = store.isKey(name) ? store.getString(name) : String();
  store.end();
  return text.c_str();
}

static bool saveText(const char* name, const std::string& text) {
  Preferences store;
  if (!store.begin(SPACE, false)) return false;
  const bool ok = store.putString(name, text.c_str()) == text.size();
  store.end();
  return ok;
}

Choices choicesLoad() { return {loadText(SITES), loadText(ZONE)}; }
bool choicesSave(const Choices& choices) { return saveText(SITES, choices.sites) && saveText(ZONE, choices.zone); }

std::string ownKeyLoad() {
  std::string key = loadText(OWN_KEY);
  if (key.empty()) {
    uint8_t random[32];
    esp_fill_random(random, sizeof random);  // truly random, because Wi-Fi is on
    key = newKey(random);
    saveText(OWN_KEY, key);
  }
  return key;
}

void ownKeyForget() {
  Preferences store;
  if (!store.begin(SPACE, false)) return;
  store.remove(OWN_KEY);
  store.end();
}
