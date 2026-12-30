#include <unity.h>
#include <cstring>
#include <string>
#include "ButtonLogic.h"
#include "Feeds.h"
#include "Format.h"
#include "LongSave.h"
#include "Model.h"
#include "Setup.h"
#include "Ui.h"

void setUp() {}
void tearDown() {}

static Ui awake(uint8_t sites, uint32_t now = 0) { Ui ui; ui.wake(now, sites); return ui; }

void slides_every_three_seconds() {
  Ui ui = awake(3);
  ui.tick(2999); TEST_ASSERT_EQUAL(0, ui.index());
  ui.tick(3000); TEST_ASSERT_EQUAL(1, ui.index());
  ui.tick(9000); TEST_ASSERT_EQUAL(0, ui.index());
}
void presses_wrap_at_both_ends() {
  Ui ui = awake(3);
  ui.press(Button::Left, 10); TEST_ASSERT_EQUAL(2, ui.index()); TEST_ASSERT_EQUAL(-1, ui.direction());
  ui.press(Button::Right, 20); TEST_ASSERT_EQUAL(0, ui.index()); TEST_ASSERT_EQUAL(1, ui.direction());
}
void press_stops_sliding() {
  Ui ui = awake(3);
  ui.press(Button::Right, 100); ui.tick(10100);
  TEST_ASSERT_EQUAL(1, ui.index());
}
void press_restarts_the_thirty_seconds() {
  Ui ui = awake(3);
  TEST_ASSERT_FALSE(ui.shouldSleep(29999)); TEST_ASSERT_TRUE(ui.shouldSleep(30000));
  ui.press(Button::Right, 20000);
  TEST_ASSERT_FALSE(ui.shouldSleep(49999)); TEST_ASSERT_TRUE(ui.shouldSleep(50000));
}
void stay_awake_never_sleeps_and_resumes_sliding() {
  Ui ui = awake(3);
  ui.toggleStayAwake(1000); TEST_ASSERT_TRUE(ui.stayAwake());
  ui.press(Button::Right, 2000);
  ui.tick(31999); TEST_ASSERT_EQUAL(1, ui.index());
  ui.tick(32000); TEST_ASSERT_EQUAL(1, ui.index());
  ui.tick(35000); TEST_ASSERT_EQUAL(2, ui.index());
  TEST_ASSERT_FALSE(ui.shouldSleep(9000000));
}
void stay_awake_off_sleeps_thirty_seconds_later() {
  Ui ui = awake(3);
  ui.toggleStayAwake(0); ui.toggleStayAwake(100000);
  TEST_ASSERT_FALSE(ui.shouldSleep(129999)); TEST_ASSERT_TRUE(ui.shouldSleep(130000));
}
void timing_survives_the_clock_wrapping() {
  const uint32_t start = UINT32_MAX - 1000;
  Ui ui = awake(3, start);
  ui.tick(start + 3000); TEST_ASSERT_EQUAL(1, ui.index());
  TEST_ASSERT_FALSE(ui.shouldSleep(start + 29999)); TEST_ASSERT_TRUE(ui.shouldSleep(start + 30000));
}
void none_or_one_site_stays_put() {
  for (uint8_t n : {0, 1}) {
    Ui ui = awake(n);
    ui.tick(9000); TEST_ASSERT_EQUAL(0, ui.index());
    ui.press(Button::Left, 9001); TEST_ASSERT_EQUAL(0, ui.index());
  }
}
void fewer_sites_returns_to_the_total() {
  Ui ui = awake(5);
  ui.press(Button::Left, 1); ui.setSiteCount(3); TEST_ASSERT_EQUAL(0, ui.index());
  ui.press(Button::Right, 2); ui.setSiteCount(4); TEST_ASSERT_EQUAL(1, ui.index());
}

void holding_a_button_keeps_it_awake() {
  Ui ui = awake(3);
  ui.keepAwake(32000);  // both held from 24 s, let go at 32 s
  TEST_ASSERT_FALSE(ui.shouldSleep(61999)); TEST_ASSERT_TRUE(ui.shouldSleep(62000));
  ui.tick(3000); TEST_ASSERT_EQUAL(1, ui.index());
}
void first_data_starts_on_the_total() {
  Ui ui = awake(0);
  ui.tick(4000); ui.setSiteCount(5);
  ui.tick(4001); TEST_ASSERT_EQUAL(0, ui.index());
  ui.tick(7000); TEST_ASSERT_EQUAL(1, ui.index());
}

static std::string status(Status s) { char b[40]; formatStatus(s, b, sizeof b); return b; }
#define SAYS(want, ...) TEST_ASSERT_EQUAL_STRING(want, status(Status __VA_ARGS__).c_str())
void status_never_hides_old_numbers() {
  const uint32_t at = 1798000000;
  SAYS("", {false, false, false, nullptr, at, at + 599});
  SAYS("10m ago", {false, false, false, nullptr, at, at + 600});
  SAYS("Stay awake on", {true, false, false, nullptr, at, at + 60});
  SAYS("5m ago", {true, false, true, nullptr, at, at + 300});
  SAYS("10m ago", {true, false, false, nullptr, at, at + 600});
  SAYS("No Wi-Fi, 2h ago", {true, false, false, "No Wi-Fi", at, at + 7200});
  SAYS("No Wi-Fi", {false, false, false, "No Wi-Fi", at, 0});
  SAYS("Old data", {true, false, true, nullptr, at, 0});
  SAYS("just now", {false, false, true, nullptr, at, at - 5});
  SAYS("Sample data", {false, true, false, nullptr, 0, at});
  SAYS("Stay awake on", {true, true, false, nullptr, 0, at});
}

static std::string count(uint32_t v) { char b[16]; formatCount(v, b, sizeof b); return b; }
static std::string age(uint32_t v) { char b[16]; formatAge(v, b, sizeof b); return b; }
static std::string change(float pct, bool isNew = false) {
  char b[24]; formatChange({0, pct, isNew, false, nullptr}, b, sizeof b); return b;
}
#define SAME(want, got) TEST_ASSERT_EQUAL_STRING(want, (got).c_str())
void formats_counts() { SAME("0", count(0)); SAME("999", count(999)); SAME("1,000", count(1000)); SAME("1,234,567", count(1234567)); SAME("4,294,967,295", count(UINT32_MAX)); }
void formats_changes() { SAME("+12.4%", change(12.4f)); SAME("-8.1%", change(-8.1f)); SAME("0.0%", change(0)); SAME("new", change(0, true));
  char b[24]; formatChange({0, 5, true, true, nullptr}, b, sizeof b); SAME("not enough data yet", std::string(b)); }
void formats_ages() { SAME("just now", age(59)); SAME("5m ago", age(300)); SAME("2h ago", age(7200)); SAME("3d ago", age(3 * 86400)); }
void estimates_battery() {
  const uint16_t mv[] = {4300, 4200, 4000, 3925, 3850, 3770, 3700, 3600, 3500, 3000};
  const uint8_t pct[] = {100, 100, 80, 70, 60, 40, 20, 5, 0, 0};
  for (int i = 0; i < 10; i++) TEST_ASSERT_EQUAL_MESSAGE(pct[i], batteryPercent(mv[i]), std::to_string(mv[i]).c_str());
}

static std::string json(const std::string& sites, const char* labels = R"(["Wed","Thu","Fri","Sat","Sun","Mon","Tue"])") {
  return std::string(R"({"fetchedAt":1798000000,"stale":true,"localHour":14,"labels":)") + labels + R"(,"sites":[)" + sites + "]}";
}
static const char* GOOD = R"({"name":"ALL SITES","v24":4812,"changePct":12.4,"days":[1,2,3,4,5,4281,4812],"ai":{"v24":312,"changePct":-4.5,"days":[7,2,3,4,5,327,312]}})";
void reads_the_worker_reply() {
  Model m{};
  TEST_ASSERT_TRUE(parseModel(json(std::string(GOOD) + R"(,{"name":"a.com","v24":5,"changePct":null,"days":[0,0,0,0,0,0,5],"ai":{"v24":3,"changePct":null,"days":[0,0,0,0,0,0,3]}})").c_str(), m));
  TEST_ASSERT_EQUAL_UINT32(1798000000, m.fetchedAt); TEST_ASSERT_TRUE(m.stale); TEST_ASSERT_EQUAL(14, m.localHour);
  TEST_ASSERT_EQUAL_STRING("Tue", m.labels[6]); TEST_ASSERT_EQUAL(2, m.count);
  TEST_ASSERT_EQUAL_STRING("ALL SITES", m.sites[0].name); TEST_ASSERT_EQUAL_UINT32(4812, m.sites[0].v24);
  TEST_ASSERT_EQUAL_FLOAT(12.4f, m.sites[0].changePct); TEST_ASSERT_FALSE(m.sites[0].isNew);
  TEST_ASSERT_EQUAL_UINT32(4281, m.sites[0].days[5]); TEST_ASSERT_TRUE(m.sites[1].isNew);
  TEST_ASSERT_EQUAL_UINT32(312, m.sites[0].ai.v24); TEST_ASSERT_EQUAL_FLOAT(-4.5f, m.sites[0].ai.changePct);
  TEST_ASSERT_EQUAL_UINT32(7, m.sites[0].ai.days[0]); TEST_ASSERT_TRUE(m.sites[1].ai.isNew); TEST_ASSERT_FALSE(m.sites[0].ai.isNew);
}
void shortens_very_long_names_safely() {
  Model m{};
  TEST_ASSERT_TRUE(parseModel(json(R"({"name":")" + std::string(200, 'a') + R"(","v24":1,"changePct":0,"days":[0,0,0,0,0,1,1],"ai":{"v24":3,"changePct":null,"days":[0,0,0,0,0,0,3]}})").c_str(), m));
  TEST_ASSERT_EQUAL(63, strlen(m.sites[0].name));
}
void keeps_old_numbers_when_the_reply_is_bad() {
  Model m{}; m.fetchedAt = 42; m.count = 1;
  std::string many = GOOD; for (int i = 0; i < 32; i++) many += std::string(",") + GOOD;
  const std::string bad[] = {"", "{", "null", "{}", R"({"error":"Wrong key"})", json(""),
    json(R"({"name":"a","v24":1,"changePct":0,"days":[1,2],"ai":{"v24":3,"changePct":null,"days":[0,0,0,0,0,0,3]}})"), json(R"({"name":"a","changePct":0,"days":[0,0,0,0,0,0,0],"ai":{"v24":3,"changePct":null,"days":[0,0,0,0,0,0,3]}})"),
    json(R"({"name":"a","v24":1,"changePct":0,"days":[0,0,0,0,0,"x",0],"ai":{"v24":3,"changePct":null,"days":[0,0,0,0,0,0,3]}})"), json(R"({"name":"a","v24":1,"changePct":0,"days":[0,0,0,0,0,0,1]})"),
    json(R"({"name":"a","v24":1,"changePct":0,"days":[0,0,0,0,0,0,1],"ai":{"v24":1,"changePct":0,"days":[1]}})"), json(GOOD, R"(["Wed"])"), json(many)};
  for (const auto& b : bad) {
    TEST_ASSERT_FALSE_MESSAGE(parseModel(b.c_str(), m), b.substr(0, 90).c_str());
    TEST_ASSERT_EQUAL_UINT32(42, m.fetchedAt); TEST_ASSERT_EQUAL(1, m.count);
  }
}
void sample_covers_the_awkward_cases() {
  Model m{}; sampleModel(m);
  bool up = false, down = false, flat = false, fresh = false, quiet = false, huge = false, longName = false;
  for (int i = 0; i < m.count; i++) {
    const Site& s = m.sites[i];
    TEST_ASSERT_EQUAL_UINT32(s.v24, s.days[6]); TEST_ASSERT_EQUAL_UINT32(s.ai.v24, s.ai.days[6]);
    up |= s.changePct > 0; down |= s.changePct < 0; fresh |= s.isNew; quiet |= s.v24 == 0;
    flat |= s.changePct == 0 && !s.isNew && s.v24 > 0; huge |= s.v24 == 1234567; longName |= strlen(s.name) >= 60;
  }
  TEST_ASSERT_TRUE(up && down && flat && fresh && quiet && huge && longName);
}

using I = Input;
#define FIRES(want, got) TEST_ASSERT_EQUAL(static_cast<int>(want), static_cast<int>(got))
void short_press_fires_on_release() {
  ButtonLogic b;
  FIRES(I::None, b.update(true, false, 0)); FIRES(I::None, b.update(true, false, 199));
  FIRES(I::Left, b.update(false, false, 200)); FIRES(I::None, b.update(false, false, 201));
  b.update(false, true, 300); FIRES(I::Right, b.update(false, false, 500));
}
void one_held_toggles_once() {
  ButtonLogic b; b.update(true, false, 0);
  FIRES(I::None, b.update(true, false, 2999)); FIRES(I::ToggleStayAwake, b.update(true, false, 3000));
  FIRES(I::None, b.update(true, false, 9000)); FIRES(I::None, b.update(false, false, 9001));
}
void both_pressed_briefly_changes_the_view_once() {
  ButtonLogic b; b.update(true, false, 0); b.update(true, true, 60);
  FIRES(I::None, b.update(true, true, 300)); FIRES(I::NextView, b.update(false, true, 400));
  FIRES(I::None, b.update(false, true, 5000)); FIRES(I::None, b.update(false, false, 5001));
  b.update(true, true, 6000); FIRES(I::NextView, b.update(false, false, 6200));
  b.update(true, true, 7000); FIRES(I::NextView, b.update(true, false, 9999)); b.update(false, false, 10000);
  b.update(true, true, 20000); FIRES(I::None, b.update(false, true, 23000));  // the countdown was showing
}
void both_pressed_to_wake_changes_nothing() {
  ButtonLogic b; b.ignoreUntilReleased(); b.update(true, true, 0);
  FIRES(I::None, b.update(false, false, 200));
}
void changing_the_view_keeps_the_site_and_restarts_the_time() {
  Ui ui = awake(4);
  ui.press(Button::Right, 100); ui.showSite(3, 20000);
  TEST_ASSERT_EQUAL(3, ui.index()); ui.tick(29000); TEST_ASSERT_EQUAL(3, ui.index());
  TEST_ASSERT_FALSE(ui.shouldSleep(49999)); TEST_ASSERT_TRUE(ui.shouldSleep(50000));
  ui.showSite(9, 20001); TEST_ASSERT_EQUAL(0, ui.index());
}

static std::string longJson(const std::string& sites, const char* labels = R"(["Dec 27","Dec 28","Dec 29"])", const char* view = "month", int have = 3) {
  return std::string(R"({"view":")") + view + R"(","fetchedAt":1798000000,"stale":true,"localHour":4,"have":)" + std::to_string(have) +
         R"(,"want":90,"labels":)" + labels + R"(,"sites":[)" + sites + "]}";
}
static const char* LONG_SITE = R"({"name":"ALL SITES","total":60,"changePct":null,"enough":false,"days":[10,20,30],"ai":{"total":6,"changePct":-4.5,"enough":true,"days":[1,2,3]}})";
void reads_a_longer_view() {
  static LongModel m{};
  TEST_ASSERT_TRUE(parseLongModel(longJson(LONG_SITE).c_str(), View::Month, m));
  TEST_ASSERT_EQUAL(1, m.count); TEST_ASSERT_EQUAL(3, m.have); TEST_ASSERT_EQUAL(90, m.want); TEST_ASSERT_TRUE(m.stale); TEST_ASSERT_EQUAL(4, m.localHour);
  TEST_ASSERT_EQUAL(3, m.labelCount); TEST_ASSERT_EQUAL_STRING("Dec 29", m.labels[2]);
  const Page p = pageOf(m, 0);
  TEST_ASSERT_EQUAL_STRING("ALL SITES", p.name); TEST_ASSERT_EQUAL(3, p.points);
  TEST_ASSERT_EQUAL_UINT32(60, p.visits.total); TEST_ASSERT_TRUE(p.visits.waiting); TEST_ASSERT_EQUAL_UINT32(30, p.visits.days[2]);
  TEST_ASSERT_FALSE(p.ai.waiting); TEST_ASSERT_EQUAL_FLOAT(-4.5f, p.ai.changePct); TEST_ASSERT_EQUAL_UINT32(1, p.ai.days[0]);
}
void refuses_a_wrong_longer_view() {
  static LongModel m{}; m.count = 7;
  std::string many = LONG_SITE; for (int i = 0; i < 32; i++) many += std::string(",") + LONG_SITE;
  const std::string bad[] = {"", "{}", json(GOOD), longJson(""), longJson(many), longJson(LONG_SITE, "[]"),
    longJson(LONG_SITE, R"(["Dec 27"])", "week"), longJson(LONG_SITE, R"(["Dec 27"])", "month", 2),
    longJson(LONG_SITE, R"(["Dec 27"])", "month", 91), longJson(LONG_SITE, R"(["1","2","3","4","5","6","7","8"])")};
  for (const auto& b : bad) {
    TEST_ASSERT_FALSE_MESSAGE(parseLongModel(b.c_str(), View::Month, m), b.substr(0, 90).c_str());
    TEST_ASSERT_EQUAL(7, m.count);
  }
}
void day_pages_match_the_model() {
  static Model m{}; sampleModel(m);
  const Page p = pageOf(m, 1);
  TEST_ASSERT_EQUAL_STRING(m.sites[1].name, p.name); TEST_ASSERT_EQUAL(DAYS, p.points); TEST_ASSERT_EQUAL(DAYS, p.labelCount);
  TEST_ASSERT_EQUAL_UINT32(m.sites[1].v24, p.visits.total); TEST_ASSERT_EQUAL_UINT32(m.sites[1].ai.days[6], p.ai.days[6]);
  TEST_ASSERT_FALSE(p.visits.waiting); TEST_ASSERT_EQUAL(1, p.index); TEST_ASSERT_EQUAL(m.count, p.count);
}
void longer_samples_match_the_day() {
  static Model day{}; sampleModel(day);
  static LongModel m{}; sampleLongModel(m, View::Month);
  TEST_ASSERT_EQUAL(day.count, m.count); TEST_ASSERT_EQUAL(90, m.want); TEST_ASSERT_TRUE(m.have < 60);
  TEST_ASSERT_EQUAL_STRING(day.sites[3].name, pageOf(m, 3).name); TEST_ASSERT_TRUE(pageOf(m, 1).visits.waiting);
  sampleLongModel(m, View::Week);
  TEST_ASSERT_EQUAL(30, m.have); TEST_ASSERT_EQUAL(30, m.want); TEST_ASSERT_FALSE(pageOf(m, 1).visits.waiting);
}
void views_go_round() {
  TEST_ASSERT_TRUE(nextView(View::Day) == View::Week); TEST_ASSERT_TRUE(nextView(View::Week) == View::Month); TEST_ASSERT_TRUE(nextView(View::Month) == View::Day);
}
static int following(const Feed (&f)[3], View showing, uint32_t now) { View v; return nextFetch(f, showing, now, v) ? static_cast<int>(v) : -1; }
void loads_every_view_after_waking() {
  Feed f[3]{}; f[0].filled = true;  // the day's numbers survive sleep
  TEST_ASSERT_EQUAL(1, following(f, View::Day, 0)); f[1] = {true, true, 0};
  TEST_ASSERT_EQUAL(2, following(f, View::Day, 0)); f[2] = {true, true, 0};
  TEST_ASSERT_EQUAL(0, following(f, View::Day, 0)); f[0] = {true, true, 0};
  TEST_ASSERT_EQUAL(-1, following(f, View::Day, REFRESH_MS - 1));
  TEST_ASSERT_EQUAL(0, following(f, View::Day, REFRESH_MS));
}
void tries_again_soon_after_a_failure() {
  Feed f[3]; for (Feed& x : f) x = {true, true, 0};
  f[0].failed = true;
  TEST_ASSERT_EQUAL(-1, following(f, View::Week, RETRY_MS - 1)); TEST_ASSERT_EQUAL(0, following(f, View::Week, RETRY_MS));
}
void loads_the_view_on_screen_first() {
  Feed f[3]{};
  TEST_ASSERT_EQUAL(2, following(f, View::Month, 0)); f[2].asked = true;  // failed: not again until five minutes later
  TEST_ASSERT_EQUAL(0, following(f, View::Month, 0));
  for (Feed& x : f) x = {true, true, 0};
  TEST_ASSERT_EQUAL(1, following(f, View::Week, REFRESH_MS));
}
void saved_views_are_used_only_when_whole_and_for_the_same_setup() {
  static LongSave s;
  sampleLongModel(s.model, View::Week);
  const uint32_t mine = setupMark("https://a.dev", "a.com");
  sealSave(s, mine);
  TEST_ASSERT_TRUE(saveIsGood(s, mine, View::Week));
  TEST_ASSERT_FALSE(saveIsGood(s, mine, View::Month));
  TEST_ASSERT_FALSE(saveIsGood(s, setupMark("https://a.dev", "a.com,b.com"), View::Week));
  TEST_ASSERT_FALSE(saveIsGood(s, setupMark("https://b.dev", "a.com"), View::Week));
  s.model.sites[1].days[3] ^= 1;  // power lost while saving
  TEST_ASSERT_FALSE(saveIsGood(s, mine, View::Week));
  memset(&s, 0xFF, sizeof s);  // never written
  TEST_ASSERT_FALSE(saveIsGood(s, mine, View::Week));
}
void saves_again_only_when_the_numbers_change() {
  static LongModel a, b;
  sampleLongModel(a, View::Week); sampleLongModel(b, View::Week);
  b.localHour = a.localHour + 1; TEST_ASSERT_TRUE(sameNumbers(a, b));
  b.sites[2].ai.total++; TEST_ASSERT_FALSE(sameNumbers(a, b));
  sampleLongModel(b, View::Week); b.have--; TEST_ASSERT_FALSE(sameNumbers(a, b));
}
void says_how_much_history_there_is() {
  char b[40];
  const auto says = [&](bool awake, bool sample, bool stale, const char* failure, int have) { formatHistory({awake, sample, stale, failure, 0, 0}, have, 90, b, sizeof b); return std::string(b); };
  SAME("30 of 90 days", says(false, false, false, nullptr, 30)); SAME("Awake, 30/90 days", says(true, false, false, nullptr, 30)); SAME("", says(false, false, false, nullptr, 90));
  SAME("Stay awake on", says(true, false, false, nullptr, 90)); SAME("Old data", says(true, false, true, nullptr, 30));
  SAME("No Wi-Fi", says(true, false, true, "No Wi-Fi", 30)); SAME("Sample data", says(false, true, false, nullptr, 30));
}

void both_let_go_early_does_nothing() {
  ButtonLogic b; b.update(true, true, 0);
  FIRES(I::None, b.update(true, true, 9999)); FIRES(I::None, b.update(false, false, 10000));
}
void both_held_restarts_once() {
  ButtonLogic b; b.update(true, true, 0);
  FIRES(I::Restart, b.update(true, true, 10000)); FIRES(I::None, b.update(true, true, 20000));
}
void second_button_later_starts_its_own_timing() {
  ButtonLogic b; b.update(true, false, 0); b.update(true, true, 2000);
  FIRES(I::None, b.update(true, true, 3000)); FIRES(I::None, b.update(true, true, 11999));
  FIRES(I::Restart, b.update(true, true, 12000));
}
void countdown_shows_from_three_seconds() {
  ButtonLogic b; b.update(true, true, 0);
  TEST_ASSERT_EQUAL(0, b.restartCountdown(2999)); TEST_ASSERT_EQUAL(7, b.restartCountdown(3000));
  TEST_ASSERT_EQUAL(1, b.restartCountdown(9500));
  b.update(true, true, 10000); TEST_ASSERT_EQUAL(0, b.restartCountdown(10001));
}
void letting_one_go_cancels_until_both_are_up() {
  ButtonLogic b; b.update(true, true, 0); b.update(true, false, 5000);
  TEST_ASSERT_EQUAL(0, b.restartCountdown(5000));
  FIRES(I::None, b.update(true, false, 9000)); b.update(true, true, 9001);
  FIRES(I::None, b.update(true, true, 30000)); FIRES(I::None, b.update(false, false, 30001));
  b.update(true, false, 30002); FIRES(I::Left, b.update(false, false, 30100));
}
void holds_survive_the_clock_wrapping() {
  const uint32_t t = UINT32_MAX - 1000;
  ButtonLogic one; one.update(true, false, t); FIRES(I::ToggleStayAwake, one.update(true, false, t + 3000));
  ButtonLogic two; two.update(true, true, t); TEST_ASSERT_EQUAL(7, two.restartCountdown(t + 3000));
  FIRES(I::Restart, two.update(true, true, t + 10000));
}
void waking_press_is_ignored() {
  ButtonLogic b; b.ignoreUntilReleased();
  FIRES(I::None, b.update(true, false, 0)); FIRES(I::None, b.update(true, false, 5000)); FIRES(I::None, b.update(false, false, 5001));
  b.update(true, false, 6000); FIRES(I::Left, b.update(false, false, 6100));
}

void one_held_on_opens_setup() {
  ButtonLogic b; b.update(true, false, 0); b.update(true, false, 3000);
  TEST_ASSERT_EQUAL(0, b.setupCountdown(5999)); TEST_ASSERT_EQUAL(4, b.setupCountdown(6000));
  FIRES(I::None, b.update(true, false, 9999)); FIRES(I::Setup, b.update(true, false, 10000));
  TEST_ASSERT_EQUAL(0, b.setupCountdown(10001));
  FIRES(I::None, b.update(true, false, 20000)); FIRES(I::None, b.update(false, false, 20001));
}
void setup_hold_is_cancelled_by_letting_go_or_the_other_button() {
  ButtonLogic b; b.update(true, false, 0); b.update(true, false, 3000);
  FIRES(I::None, b.update(false, false, 7000)); TEST_ASSERT_EQUAL(0, b.setupCountdown(7001));
  ButtonLogic c; c.update(true, false, 0); c.update(true, false, 3000); c.update(true, true, 7000);
  TEST_ASSERT_EQUAL(0, c.setupCountdown(7001)); TEST_ASSERT_EQUAL(0, c.restartCountdown(11000));
  FIRES(I::None, c.update(true, true, 30000)); FIRES(I::None, c.update(true, false, 30001));
  ButtonLogic d; d.update(true, true, 0); TEST_ASSERT_EQUAL(0, d.setupCountdown(7000));
  ButtonLogic e; e.ignoreUntilReleased(); e.update(true, false, 0); TEST_ASSERT_EQUAL(0, e.setupCountdown(7000));
}

static const Settings SAVED = {"Home", "old-password", "https://a.example", "old-key"};
static const Settings UNTOUCHED = {"untouched", "", "", ""};
static bool kept(const char* problem, const Settings& s) { return problem && *problem && !strcmp(s.ssid, "untouched"); }
static bool badWifi(const std::string& ssid, const std::string& password) {
  Settings s = UNTOUCHED; return kept(applyWifi(ssid, password, SAVED, s), s);
}
static bool badWorker(const std::string& url, const std::string& key = "", const std::string& own = "own") {
  Settings s = UNTOUCHED; return kept(applyWorker(url, key, own, SAVED, s), s);
}
void wifi_is_saved_without_losing_the_worker() {
  Settings s{};
  TEST_ASSERT_NULL(applyWifi("Caf\xc3\xa9 ", "pass word 1", SAVED, s));
  TEST_ASSERT_EQUAL_STRING("Caf\xc3\xa9 ", s.ssid); TEST_ASSERT_EQUAL_STRING("pass word 1", s.password);
  TEST_ASSERT_EQUAL_STRING("https://a.example", s.url); TEST_ASSERT_EQUAL_STRING("old-key", s.key);
  TEST_ASSERT_NULL(applyWifi("Home", "", SAVED, s)); TEST_ASSERT_EQUAL_STRING("old-password", s.password);
  TEST_ASSERT_NULL(applyWifi("Open", "", SAVED, s)); TEST_ASSERT_EQUAL_STRING("", s.password);
}
void wifi_refuses_bad_answers() {
  TEST_ASSERT_TRUE(badWifi("", "12345678")); TEST_ASSERT_TRUE(badWifi(std::string(33, 'a'), ""));
  TEST_ASSERT_TRUE(badWifi("New", "1234567")); TEST_ASSERT_TRUE(badWifi("New", std::string(65, 'a')));
}
void wifi_keeps_the_network_after_a_mistake() {
  Settings d = wifiDraft("New", "wrong-password", SAVED);
  TEST_ASSERT_EQUAL_STRING("New", d.ssid); TEST_ASSERT_EQUAL_STRING("", d.password); TEST_ASSERT_EQUAL_STRING("old-key", d.key);
  d = wifiDraft("Other", "", SAVED); TEST_ASSERT_EQUAL_STRING("", d.password);
  d = wifiDraft("Home", "", SAVED); TEST_ASSERT_EQUAL_STRING("old-password", d.password);
  d = wifiDraft("Home", "typo-password", SAVED); TEST_ASSERT_EQUAL_STRING("", d.password);
  d = wifiDraft(std::string(40, 'a'), "", SAVED); TEST_ASSERT_EQUAL_STRING("Home", d.ssid);
}
void worker_address_is_tidied() {
  for (const char* typed : {"https://v.example.dev", " https://v.example.dev/ ", "v.example.dev", "HTTPS://v.example.dev//"}) {
    Settings s{};
    TEST_ASSERT_NULL_MESSAGE(applyWorker(typed, "", "own", SAVED, s), typed);
    TEST_ASSERT_EQUAL_STRING("https://v.example.dev", s.url); TEST_ASSERT_EQUAL_STRING("own", s.key);
    TEST_ASSERT_EQUAL_STRING("Home", s.ssid); TEST_ASSERT_EQUAL_STRING("old-password", s.password);
  }
}
void worker_key_never_goes_to_another_address() {
  Settings s{};
  TEST_ASSERT_NULL(applyWorker("https://a.example/", "", "own", SAVED, s)); TEST_ASSERT_EQUAL_STRING("old-key", s.key);
  TEST_ASSERT_NULL(applyWorker("https://b.example", "", "own", SAVED, s)); TEST_ASSERT_EQUAL_STRING("own", s.key);
  TEST_ASSERT_NULL(applyWorker("https://a.example", " typed ", "own", SAVED, s)); TEST_ASSERT_EQUAL_STRING("typed", s.key);
}
void worker_refuses_bad_answers() {
  for (const char* url : {"", "http://v.example", "https://", "https://v.example/a b", "ftp://v.example", "https://v.example/?a=1", "localhost",
                          "https://dash.cloudflare.com/abc/workers", "https://me@v.example"})
    TEST_ASSERT_TRUE_MESSAGE(badWorker(url), url);
  TEST_ASSERT_TRUE(badWorker("https://" + std::string(130, 'a') + ".dev"));
  TEST_ASSERT_TRUE(badWorker("https://v.example", "a\r\nX: b")); TEST_ASSERT_TRUE(badWorker("https://v.example", std::string(129, 'k')));
}
void sites_are_encoded_and_remembered() {
  std::string list = "before";
  TEST_ASSERT_NOT_NULL(applySites({}, list)); TEST_ASSERT_NOT_NULL(applySites(std::vector<std::string>(200, std::string(60, 'a')), list));
  SAME("before", list);
  TEST_ASSERT_NULL(applySites({"a.com", "caf\xc3\xa9.com", "x,y%\r\n"}, list));
  SAME("a.com,caf%C3%A9.com,x%2Cy%25%0D%0A", list);
  TEST_ASSERT_TRUE(isChosen(list, {"a.com", 0})); TEST_ASSERT_TRUE(isChosen(list, {"caf\xc3\xa9.com", 0}));
  TEST_ASSERT_FALSE(isChosen(list, {"com", 9})); TEST_ASSERT_FALSE(isChosen(list, {"a.co", 9})); TEST_ASSERT_FALSE(isChosen(list, {"new.com", 9}));
  SAME("a.com", stillChosen("a.com", {{"a.com", 0}, {"b.com", 1}})); SAME("", stillChosen("a.com", {{"b.com", 1}}));
  TEST_ASSERT_TRUE(isChosen("", {"any.com", 1})); TEST_ASSERT_FALSE(isChosen("", {"unused.com", 0}));
}
void reads_the_workers_reason() {
  SAME("Listing sites failed: 403", workerReason(R"({"error":"Listing sites failed: 403"})"));
  for (const char* none : {"", "<html>", "{}", R"({"error":5})"}) SAME("", workerReason(none));
}
void time_zone_is_checked() {
  std::string zone = "before";
  for (const char* bad : {"", "Europe/Paris\r\nX: y", "a b", "<b>"}) TEST_ASSERT_NOT_NULL_MESSAGE(applyZone(bad, zone), bad);
  TEST_ASSERT_NOT_NULL(applyZone(std::string(65, 'a'), zone)); SAME("before", zone);
  for (const char* good : {"America/Argentina/Buenos_Aires", "Etc/GMT+5", "UTC"}) { TEST_ASSERT_NULL(applyZone(good, zone)); SAME(good, zone); }
}
void reads_the_site_list() {
  std::vector<SiteChoice> sites;
  TEST_ASSERT_TRUE(parseSites(R"({"sites":[{"name":"a.com","v24":7},{"name":"b.com","v24":0}]})", sites));
  TEST_ASSERT_EQUAL(2, sites.size()); SAME("a.com", sites[0].name); TEST_ASSERT_EQUAL_UINT32(7, sites[0].v24);
  for (const char* bad : {"", "[]", "{}", R"({"sites":[{"name":"a.com"}]})", R"({"sites":[{"v24":1}]})"}) TEST_ASSERT_FALSE(parseSites(bad, sites));
  TEST_ASSERT_EQUAL(2, sites.size());
  TEST_ASSERT_TRUE(parseSites(R"({"sites":[]})", sites)); TEST_ASSERT_EQUAL(0, sites.size());
}
static bool has(const std::string& page, const char* text) { return page.find(text) != std::string::npos; }
void pages_are_safe() {
  SAME("&lt;b&gt;&amp;&quot;&#39;", escapeHtml("<b>&\"'"));
  const std::string wifi = wifiPage(SAVED, {"Strongest", "<script>x</script>"}, "Bad <thing>");
  TEST_ASSERT_FALSE(has(wifi, "old-password")); TEST_ASSERT_FALSE(has(wifi, "old-key")); TEST_ASSERT_FALSE(has(wifi, "<script>x"));
  TEST_ASSERT_TRUE(has(wifi, "Bad &lt;thing&gt;")); TEST_ASSERT_TRUE(has(wifi, "value=\"Home\" selected"));
  Guide g; g.saved = SAVED; g.code = "thecode"; g.ownKey = "own-key"; g.typedUrl = "\"><b>"; g.problem = "<i>";
  const std::string guide = guidePage(g);
  TEST_ASSERT_FALSE(has(guide, "old-password")); TEST_ASSERT_FALSE(has(guide, "old-key"));
  TEST_ASSERT_FALSE(has(guide, "\"><b>")); TEST_ASSERT_FALSE(has(guide, "<i>")); TEST_ASSERT_TRUE(has(guide, "own-key"));
  TEST_ASSERT_FALSE(has(codePage(true), "thecode")); TEST_ASSERT_TRUE(has(codePage(true), "<form action=\"/\">"));
  const std::string sites = sitesPage("thecode", {{"<b>.com", 1234}, {"off.com", 0}}, "%3Cb%3E.com", "Europe/Paris", "");
  TEST_ASSERT_TRUE(has(sites, "<option selected>Europe/Paris</option>")); TEST_ASSERT_TRUE(has(sites, "supportedValuesOf"));
  TEST_ASSERT_FALSE(has(sites, "<b>.com")); TEST_ASSERT_TRUE(has(sites, "value=\"&lt;b&gt;.com\" checked")); TEST_ASSERT_TRUE(has(sites, "1,234"));
  TEST_ASSERT_TRUE(has(sites, "value=\"off.com\"")); TEST_ASSERT_FALSE(has(sites, "value=\"off.com\" checked"));
}
void guide_offers_the_button_only_when_published() {
  Guide g{}; g.ownKey = "k";
  TEST_ASSERT_FALSE(has(guidePage(g), "deploy.workers.cloudflare.com"));
  g.deployUrl = "https://deploy.workers.cloudflare.com/?url=x";
  TEST_ASSERT_TRUE(has(guidePage(g), "https://deploy.workers.cloudflare.com/?url=x"));
  TEST_ASSERT_TRUE(has(guidePage(g), "dash.cloudflare.com/profile/api-tokens?permissionGroupKeys=%5B%7B%22key%22%3A%22zone%22"));
}
void proof_is_tied_to_the_address() {
  SAME("visits-ticker:v.example.dev:00ff", proofMessage("https://v.example.dev", "00ff"));
}
void makes_a_long_key() {
  uint8_t r[32] = {0, 1, 0xAB}; r[31] = 0xFF;
  const std::string key = newKey(r);
  TEST_ASSERT_EQUAL(64, key.size()); SAME("0001ab", key.substr(0, 6)); SAME("ff", key.substr(62));
}
void setup_password_is_easy_to_type() {
  const uint8_t low[10] = {}, high[10] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255};
  SAME("aaaaaaaaaa", setupPassword(low)); SAME("9999999999", setupPassword(high));
  for (int i = 0; i < 256; i++) {
    uint8_t r[10] = {}; r[0] = i;
    TEST_ASSERT_TRUE(strchr("abcdefghijkmnpqrstuvwxyz23456789", setupPassword(r)[0]) && setupPassword(r).size() == 10);
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(slides_every_three_seconds); RUN_TEST(presses_wrap_at_both_ends); RUN_TEST(press_stops_sliding);
  RUN_TEST(press_restarts_the_thirty_seconds); RUN_TEST(stay_awake_never_sleeps_and_resumes_sliding);
  RUN_TEST(stay_awake_off_sleeps_thirty_seconds_later); RUN_TEST(timing_survives_the_clock_wrapping);
  RUN_TEST(none_or_one_site_stays_put); RUN_TEST(fewer_sites_returns_to_the_total);
  RUN_TEST(holding_a_button_keeps_it_awake); RUN_TEST(first_data_starts_on_the_total); RUN_TEST(status_never_hides_old_numbers);
  RUN_TEST(formats_counts); RUN_TEST(formats_changes); RUN_TEST(formats_ages); RUN_TEST(estimates_battery);
  RUN_TEST(reads_the_worker_reply); RUN_TEST(shortens_very_long_names_safely);
  RUN_TEST(keeps_old_numbers_when_the_reply_is_bad); RUN_TEST(sample_covers_the_awkward_cases);
  RUN_TEST(short_press_fires_on_release); RUN_TEST(one_held_toggles_once); RUN_TEST(both_let_go_early_does_nothing);
  RUN_TEST(both_pressed_briefly_changes_the_view_once);
  RUN_TEST(both_pressed_to_wake_changes_nothing);
  RUN_TEST(changing_the_view_keeps_the_site_and_restarts_the_time);
  RUN_TEST(reads_a_longer_view);
  RUN_TEST(refuses_a_wrong_longer_view);
  RUN_TEST(day_pages_match_the_model);
  RUN_TEST(longer_samples_match_the_day);
  RUN_TEST(views_go_round);
  RUN_TEST(saved_views_are_used_only_when_whole_and_for_the_same_setup);
  RUN_TEST(saves_again_only_when_the_numbers_change);
  RUN_TEST(loads_every_view_after_waking);
  RUN_TEST(tries_again_soon_after_a_failure);
  RUN_TEST(loads_the_view_on_screen_first);
  RUN_TEST(says_how_much_history_there_is);
  RUN_TEST(both_held_restarts_once); RUN_TEST(second_button_later_starts_its_own_timing);
  RUN_TEST(countdown_shows_from_three_seconds); RUN_TEST(letting_one_go_cancels_until_both_are_up);
  RUN_TEST(holds_survive_the_clock_wrapping); RUN_TEST(waking_press_is_ignored);
  RUN_TEST(one_held_on_opens_setup); RUN_TEST(setup_hold_is_cancelled_by_letting_go_or_the_other_button);
  RUN_TEST(wifi_is_saved_without_losing_the_worker); RUN_TEST(wifi_refuses_bad_answers); RUN_TEST(wifi_keeps_the_network_after_a_mistake);
  RUN_TEST(worker_address_is_tidied); RUN_TEST(worker_key_never_goes_to_another_address); RUN_TEST(worker_refuses_bad_answers);
  RUN_TEST(sites_are_encoded_and_remembered); RUN_TEST(reads_the_site_list); RUN_TEST(time_zone_is_checked); RUN_TEST(reads_the_workers_reason); RUN_TEST(pages_are_safe);
  RUN_TEST(guide_offers_the_button_only_when_published); RUN_TEST(makes_a_long_key); RUN_TEST(proof_is_tied_to_the_address); RUN_TEST(setup_password_is_easy_to_type);
  return UNITY_END();
}
