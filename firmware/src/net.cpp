#include "net.h"
#include <Arduino.h>
#include <HTTPClient.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <initializer_list>
#include <mbedtls/md.h>
#include <utility>
#include <NetworkClientSecure.h>
#include <WiFi.h>
#include <atomic>
#include <ctime>

// The certificate authorities that come with the ESP32 framework.
extern const uint8_t caBundleStart[] asm("_binary_x509_crt_bundle_start");
extern const uint8_t caBundleEnd[] asm("_binary_x509_crt_bundle_end");

namespace {

constexpr uint32_t CONNECT_LIMIT_MS = 4000, WIFI_LIMIT_MS = 12000;
constexpr uint32_t REPLY_LIMIT_MS = 15000;  // collecting new numbers took the Worker over 7 seconds
constexpr uint32_t CLOCK_IS_SET = 1700000000;

enum class State { Idle, Running, Done };
std::atomic<State> state{State::Idle};
Settings settings;  // set once, before the first update
Choices chosen;
Model incoming;
LongModel* incomingLong = nullptr;
View wanted = View::Day;
FetchResult lastResult;

FetchResult fetchModel() {
  if (!netConnect(settings, WIFI_LIMIT_MS)) return FetchResult::NoWifi;
  configTime(0, 0, "pool.ntp.org", "time.cloudflare.com");
  std::string body;
  const FetchResult result = netGet(settings, wanted == View::Day ? "/" : wanted == View::Week ? "/?view=week" : "/?view=month", chosen, CONNECT_LIMIT_MS, body);
  if (result != FetchResult::Ok) return result;
  const bool good = wanted == View::Day ? parseModel(body.c_str(), incoming) : incomingLong && parseLongModel(body.c_str(), wanted, *incomingLong);
  return good ? FetchResult::Ok : FetchResult::BadData;
}

void fetchTask(void*) {
  lastResult = fetchModel();
  state = State::Done;
  vTaskDelete(nullptr);
}

}  // namespace

void netBegin(const Settings& s, const Choices& choices) {
  settings = s;
  chosen = choices;
  incomingLong = newLongModel();
}

LongModel* newLongModel() {
  return static_cast<LongModel*>(heap_caps_calloc(1, sizeof(LongModel), MALLOC_CAP_SPIRAM));
}

bool netConnect(const Settings& s, uint32_t limitMs) {
  if (WiFi.status() == WL_CONNECTED) return true;
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(s.ssid, s.password);
  for (const uint32_t start = millis(); WiFi.status() != WL_CONNECTED; delay(20))
    if (millis() - start >= limitMs) return false;
  return true;
}

// Each header is a name and a value.
static FetchResult get(const Settings& s, const char* path, std::initializer_list<std::pair<const char*, std::string>> headers,
                       uint32_t limitMs, std::string& body) {
  NetworkClientSecure client;
  client.setCACertBundle(caBundleStart, caBundleEnd - caBundleStart);
  client.setHandshakeTimeout(max<uint32_t>(1, limitMs / 1000));
  HTTPClient http;
  http.setConnectTimeout(limitMs);
  http.setTimeout(REPLY_LIMIT_MS);
  if (strncmp(s.url, "https://", 8) != 0 || !http.begin(client, String(s.url) + path)) return FetchResult::ServerError;
  for (const auto& [name, value] : headers)
    if (!value.empty()) http.addHeader(name, value.c_str());
  const int code = http.GET();
  if (code == HTTP_CODE_UNAUTHORIZED) return FetchResult::BadKey;
  if (code == HTTP_CODE_SERVICE_UNAVAILABLE) {
    body = http.getString().c_str();  // the reason
    return FetchResult::NoAnalytics;
  }
  if (code != HTTP_CODE_OK) return FetchResult::ServerError;
  body = http.getString().c_str();
  return FetchResult::Ok;
}

FetchResult netGet(const Settings& s, const char* path, const Choices& choices, uint32_t limitMs, std::string& body) {
  return get(s, path, {{"Authorization", std::string("Bearer ") + s.key}, {"X-Sites", choices.sites}, {"X-Time-Zone", choices.zone}}, limitMs, body);
}

FetchResult netProve(const Settings& s, uint32_t limitMs) {
  const auto hex = [](const uint8_t* bytes, size_t count) {
    std::string out;
    char two[3];
    for (size_t i = 0; i < count; i++) {
      snprintf(two, sizeof two, "%02x", bytes[i]);
      out += two;
    }
    return out;
  };
  uint8_t random[16], mac[32];
  esp_fill_random(random, sizeof random);
  const std::string nonce = hex(random, sizeof random), message = proofMessage(s.url, nonce);
  if (mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), reinterpret_cast<const uint8_t*>(s.key), strlen(s.key),
                      reinterpret_cast<const uint8_t*>(message.data()), message.size(), mac) != 0)
    return FetchResult::ServerError;
  std::string answer;
  const FetchResult result = get(s, "/hello", {{"X-Nonce", nonce}}, limitMs, answer);
  if (result == FetchResult::BadKey) return FetchResult::BadData;  // no key was sent, so it doesn't know this question
  if (result != FetchResult::Ok) return result;
  if (answer.size() != 2 * sizeof mac) return FetchResult::BadData;
  return answer == hex(mac, sizeof mac) ? FetchResult::Ok : FetchResult::BadKey;
}

void fetchStart(View view) {
  State idle = State::Idle;
  if (!state.compare_exchange_strong(idle, State::Running)) return;
  wanted = view;
  if (xTaskCreatePinnedToCore(fetchTask, "fetch", 12288, nullptr, 1, nullptr, 0) != pdPASS) {
    lastResult = FetchResult::ServerError;
    state = State::Done;
  }
}

bool fetchDone(FetchResult& result, View& view, Model& day, LongModel* week, LongModel* month) {
  if (state != State::Done) return false;
  result = lastResult;
  view = wanted;
  LongModel* longer = view == View::Week ? week : month;
  if (result == FetchResult::Ok) {
    if (view == View::Day) day = incoming;
    else if (longer) *longer = *incomingLong;
  }
  state = State::Idle;
  return true;
}

uint32_t clockSeconds() {
  const time_t now = time(nullptr);
  return now > CLOCK_IS_SET ? now : 0;
}
