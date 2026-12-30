#pragma once
#include <cstdint>

constexpr int MAX_SITES = 32;
constexpr int DAYS = 7;
constexpr int LONG_DAYS = 90;
constexpr int MAX_LABELS = 7;

enum class View : uint8_t { Day, Week, Month };  // the last 24 hours, 7 days or 30 days
View nextView(View v);

struct Trend {
  uint32_t v24;
  float changePct;
  bool isNew;  // none in the previous 24 hours
  uint32_t days[DAYS];  // oldest first
};

struct Site : Trend {  // visits
  char name[64];
  Trend ai;  // requests from AI crawlers
};

struct Model {
  uint32_t fetchedAt;  // Unix seconds
  bool stale;
  uint8_t localHour;
  char labels[DAYS][4];
  uint8_t count;  // sites[0] is the total
  Site sites[MAX_SITES];
};

// The longer views count whole days.
struct LongTrend {
  uint32_t total;
  float changePct;
  bool isNew;
  bool enough;  // days to compare with
  uint32_t days[LONG_DAYS];
};

struct LongSite : LongTrend {
  char name[64];
  LongTrend ai;
};

struct LongModel {  // about 26 KB, so never on the stack
  View view;
  bool stale;
  uint8_t localHour;
  uint8_t have, want;  // days in the graph so far, and once there is enough history
  uint8_t labelCount;
  char labels[MAX_LABELS][8];
  uint8_t count;
  LongSite sites[MAX_SITES];
};

// One screen, from either model. Points into the model.
struct Line {
  uint32_t total;
  float changePct;
  bool isNew;
  bool waiting;  // not enough history for the change yet
  const uint32_t* days;
};

struct Page {
  View view;
  const char* name;
  uint8_t index, count;
  Line visits, ai;
  int points, labelCount;
  const char* labels[MAX_LABELS];
};

Page pageOf(const Model& m, uint8_t index);
Page pageOf(const LongModel& m, uint8_t index);

// Leaves `out` unchanged and returns false if anything is missing or wrong.
bool parseModel(const char* json, Model& out);
bool parseLongModel(const char* json, View view, LongModel& out);

// Made-up numbers that cover the awkward cases.
void sampleModel(Model& out);
void sampleLongModel(LongModel& out, View view);
