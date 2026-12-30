#include "Model.h"

View nextView(View v) { return v == View::Day ? View::Week : v == View::Week ? View::Month : View::Day; }

Page pageOf(const Model& m, uint8_t index) {
  const auto line = [](const Trend& t) { return Line{t.v24, t.changePct, t.isNew, false, t.days}; };
  const Site& site = m.sites[index];
  Page page{View::Day, site.name, index, m.count, line(site), line(site.ai), DAYS, DAYS, {}};
  for (int i = 0; i < DAYS; i++) page.labels[i] = m.labels[i];
  return page;
}

Page pageOf(const LongModel& m, uint8_t index) {
  const auto line = [](const LongTrend& t) { return Line{t.total, t.changePct, t.isNew, !t.enough, t.days}; };
  const LongSite& site = m.sites[index];
  Page page{m.view, site.name, index, m.count, line(site), line(site.ai), m.have, m.labelCount, {}};
  for (int i = 0; i < m.labelCount; i++) page.labels[i] = m.labels[i];
  return page;
}
