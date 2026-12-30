#include "Model.h"
#include <ArduinoJson.h>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

static bool parseTrend(JsonObjectConst from, Trend& to) {
  JsonArrayConst days = from["days"];
  if (!from["v24"].is<uint32_t>() || days.size() != DAYS) return false;
  to.v24 = from["v24"];
  to.isNew = from["changePct"].isNull();
  to.changePct = from["changePct"] | 0.0f;
  for (int i = 0; i < DAYS; i++) {
    if (!days[i].is<uint32_t>()) return false;
    to.days[i] = days[i];
  }
  return true;
}

static bool parseSite(JsonObjectConst from, Site& to) {
  const char* name = from["name"];
  if (!name) return false;
  snprintf(to.name, sizeof to.name, "%s", name);
  return parseTrend(from, to) && parseTrend(from["ai"], to.ai);
}

bool parseModel(const char* json, Model& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  JsonArrayConst labels = doc["labels"], sites = doc["sites"];
  if (!doc["fetchedAt"].is<uint32_t>() || labels.size() != DAYS || sites.size() < 1 || sites.size() > MAX_SITES) return false;

  // Built separately, so that a bad reply can't half-replace good numbers. Too big for the stack.
  std::unique_ptr<Model> next(new (std::nothrow) Model{});
  if (!next) return false;
  next->fetchedAt = doc["fetchedAt"];
  next->stale = doc["stale"] | false;
  next->localHour = doc["localHour"] | 12;
  for (int i = 0; i < DAYS; i++) snprintf(next->labels[i], sizeof next->labels[i], "%s", labels[i] | "");
  for (JsonObjectConst site : sites)
    if (!parseSite(site, next->sites[next->count++])) return false;
  out = *next;
  return true;
}

static bool parseLongTrend(JsonObjectConst from, int have, LongTrend& to) {
  JsonArrayConst days = from["days"];
  if (!from["total"].is<uint32_t>() || !from["enough"].is<bool>() || static_cast<int>(days.size()) != have) return false;
  to.total = from["total"];
  to.enough = from["enough"];
  to.isNew = from["changePct"].isNull();
  to.changePct = from["changePct"] | 0.0f;
  int i = 0;
  for (JsonVariantConst day : days) {
    if (!day.is<uint32_t>()) return false;
    to.days[i++] = day;
  }
  return true;
}

bool parseLongModel(const char* json, View view, LongModel& out) {
  JsonDocument doc;
  if (deserializeJson(doc, json)) return false;
  JsonArrayConst labels = doc["labels"], sites = doc["sites"];
  const char* name = doc["view"] | "";
  const int have = doc["have"] | 0, want = doc["want"] | 0;
  if (strcmp(name, view == View::Week ? "week" : "month") != 0 || have < 1 || have > want || want > LONG_DAYS) return false;
  if (labels.size() < 1 || labels.size() > MAX_LABELS || sites.size() < 1 || sites.size() > MAX_SITES) return false;

  std::unique_ptr<LongModel> next(new (std::nothrow) LongModel{});
  if (!next) return false;
  next->view = view;
  next->stale = doc["stale"] | false;
  next->localHour = doc["localHour"] | 12;
  next->have = have;
  next->want = want;
  for (JsonVariantConst text : labels) snprintf(next->labels[next->labelCount++], sizeof next->labels[0], "%s", text | "");
  for (JsonObjectConst from : sites) {
    LongSite& to = next->sites[next->count++];
    const char* site = from["name"];
    if (!site || !parseLongTrend(from, have, to) || !parseLongTrend(from["ai"], have, to.ai)) return false;
    snprintf(to.name, sizeof to.name, "%s", site);
  }
  out = *next;
  return true;
}
