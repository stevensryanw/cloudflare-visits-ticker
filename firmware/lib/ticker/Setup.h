#pragma once
#include <cstdint>
#include <string>
#include <vector>

// The rules and pages for setting the ticker up from a phone. Knows nothing about the board, so it can be tested
// on a computer.

// Saved on the board as it is: changing its layout would forget what people have entered.
struct Settings {
  char ssid[33];
  char password[65];
  char url[129];  // the Worker's, without a slash at the end
  char key[129];
  bool hasWifi() const { return ssid[0]; }
  bool hasWorker() const { return ssid[0] && url[0] && key[0]; }
};

// What to show. Both are empty until chosen.
struct Choices {
  std::string sites;  // as made by applySites
  std::string zone;
};

struct SiteChoice {
  std::string name;
  uint32_t v24;
};

// These fill `out` and return nullptr, or return what is wrong and leave `out` alone.
// A blank password keeps the saved one, but only for the same network.
const char* applyWifi(const std::string& ssid, const std::string& password, const Settings& saved, Settings& out);
// Without a typed key: the saved one for the same address, otherwise the one this display made.
const char* applyWorker(const std::string& url, const std::string& typedKey, const std::string& ownKey, const Settings& saved,
                        Settings& out);
// `out` becomes comma-separated, percent-encoded names, as the Worker expects them.
const char* applySites(const std::vector<std::string>& names, std::string& out);

// `out` becomes a time zone name such as Europe/Paris, safe inside a web request.
const char* applyZone(const std::string& zone, std::string& out);

// What to show again when Wi-Fi fails, so only the wrong part needs retyping. Never the new password.
Settings wifiDraft(const std::string& ssid, const std::string& password, const Settings& before);
bool isChosen(const std::string& chosen, const SiteChoice& site);  // before any choice: sites with visits
// The choice, or nothing if it fits none of these sites, as after changing accounts.
std::string stillChosen(const std::string& chosen, const std::vector<SiteChoice>& sites);
std::string workerReason(const std::string& json);  // the Worker's own error, or nothing
bool parseSites(const char* json, std::vector<SiteChoice>& out);

std::string escapeHtml(const std::string& text);
std::string setupPassword(const uint8_t (&random)[10]);
// What the Worker signs with its key, so the display knows it before sending the key.
std::string proofMessage(const std::string& url, const std::string& nonce);
std::string newKey(const uint8_t (&random)[32]);

struct Guide {
  Settings saved;
  std::string code;       // proves that the visitor can see the display
  std::string ownKey;     // for the new Worker's DEVICE_KEY
  std::string deployUrl;  // empty until the project is published
  std::string typedUrl, problem;
};
std::string wifiPage(const Settings& draft, const std::vector<std::string>& networks, const std::string& problem);
std::string codePage(bool wrong);
std::string guidePage(const Guide& guide);
std::string sitesPage(const std::string& code, const std::vector<SiteChoice>& sites, const std::string& chosen,
                      const std::string& zone, const std::string& problem);
std::string notePage(const std::string& title, const std::string& text);
