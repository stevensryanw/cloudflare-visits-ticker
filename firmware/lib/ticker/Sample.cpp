#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <memory>
#include "Model.h"

void sampleModel(Model& out) {
  static constexpr Site SITES[] = {
      {{1234567, 4.2f, false, {1097000, 1144600, 1093500, 1170100, 1155600, 1184805, 1234567}}, "huge-site.example",
       {301200, 21.9f, false, {120400, 151000, 139800, 198700, 230100, 247100, 301200}}},
      {{4812, 12.4f, false, {2100, 2650, 2400, 3300, 3900, 4281, 4812}}, "rising.example",
       {1310, 38.0f, false, {200, 260, 420, 610, 800, 949, 1310}}},
      {{918, -8.1f, false, {1400, 1320, 1250, 1100, 1040, 999, 918}}, "falling.example",
       {2004, 0, true, {0, 0, 0, 0, 0, 0, 2004}}},
      {{128, 0, false, {120, 140, 131, 126, 133, 128, 128}}, "steady.example",
       {61, -23.8f, false, {90, 70, 85, 60, 88, 80, 61}}},
      {{86, 0, true, {0, 0, 0, 0, 0, 0, 86}}, "brand-new.example",
       {0, 0, false, {0, 0, 0, 0, 0, 0, 0}}},
      {{1, -50, false, {3, 0, 5, 1, 0, 2, 1}}, "a-very-long-website-name-that-does-not-fit-on-screen.example.co",
       {4, 100, false, {0, 1, 0, 3, 2, 2, 4}}},
      {{0, 0, false, {0, 0, 0, 0, 0, 0, 0}}, "quiet.example",
       {0, 0, false, {0, 0, 0, 0, 0, 0, 0}}},
  };
  static constexpr char LABELS[DAYS][4] = {"Wed", "Thu", "Fri", "Sat", "Sun", "Mon", "Tue"};
  out = {};
  out.localHour = 14;
  for (int i = 0; i < DAYS; i++) snprintf(out.labels[i], sizeof out.labels[i], "%s", LABELS[i]);
  Site& total = out.sites[out.count++];
  snprintf(total.name, sizeof total.name, "ALL SITES");
  for (const Site& site : SITES) {
    out.sites[out.count++] = site;
    for (int i = 0; i < DAYS; i++) {
      total.days[i] += site.days[i];
      total.ai.days[i] += site.ai.days[i];
    }
  }
  for (Trend* t : {static_cast<Trend*>(&total), &total.ai}) {
    t->v24 = t->days[DAYS - 1];
    t->changePct = 100.0f * (static_cast<float>(t->v24) - t->days[DAYS - 2]) / t->days[DAYS - 2];
  }
}

void sampleLongModel(LongModel& out, View view) {
  static constexpr const char* LABELS[2][5] = {{"Nov 30", "Dec 7", "Dec 15", "Dec 22", "Dec 29"}, {"Nov 18", "Nov 28", "Dec 9", "Dec 19", "Dec 29"}};
  const std::unique_ptr<Model> day(new Model{});
  sampleModel(*day);
  memset(&out, 0, sizeof out);
  const bool week = view == View::Week;
  const int span = week ? 7 : 30;
  out.view = view;
  out.localHour = day->localHour;
  out.want = week ? 30 : 90;
  out.have = week ? 30 : 42;  // Month shows what it looks like while it fills up
  for (const char* text : LABELS[week ? 0 : 1]) snprintf(out.labels[out.labelCount++], sizeof out.labels[0], "%s", text);

  const auto fill = [&](const Trend& from, LongTrend& to) {
    uint64_t current = 0, previous = 0;
    for (int i = 0; i < out.have; i++) {
      const int ago = out.have - 1 - i;
      // Repeats the week, a little lower the further back it goes.
      to.days[i] = static_cast<uint64_t>(from.days[DAYS - 1 - ago % DAYS]) * (100 - ago) / 100;
      (ago < span ? current : ago < 2 * span ? previous : current) += ago < 2 * span ? to.days[i] : 0;
    }
    to.total = current;
    to.enough = out.have >= 2 * span;
    to.isNew = !to.enough || (previous == 0 && current > 0);
    to.changePct = to.isNew || previous == 0 ? 0 : 100.0f * (static_cast<float>(current) - previous) / previous;
  };
  for (; out.count < day->count; out.count++) {
    const Site& from = day->sites[out.count];
    LongSite& to = out.sites[out.count];
    memcpy(to.name, from.name, sizeof to.name);
    fill(from, to);
    fill(from.ai, to.ai);
  }
}
