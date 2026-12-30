#include "Layout.h"
#include <cstdio>
#include <cstring>
#include "Format.h"

namespace {

constexpr int W = SCREEN_W - 2 * MAX_SHIFT - 8;
constexpr int H = SCREEN_H - 2 * MAX_SHIFT;
constexpr int SIDE_W = 140;  // the corner that stays still while the rest slides
constexpr int DOT = 5;       // room for the graph's end dots
constexpr int CHART_X = 20, CHART_Y = 116, CHART_W = W - 2 * CHART_X, CHART_H = 80;
constexpr int LABEL_W = 60;
constexpr uint32_t SLIDE_ANIM_MS = 250;

const lv_color_t WHITE = lv_color_hex(0xFFFFFF), GREY = lv_color_hex(0x9AA0A8), DIM = lv_color_hex(0x30343A);
const lv_color_t GREEN = lv_color_hex(0x3DDC84), RED = lv_color_hex(0xFF6B5E), AMBER = lv_color_hex(0xFFB547);
const lv_color_t LINE = lv_color_hex(0x5AA9FF), AI = lv_color_hex(0xFFD24A);

struct Slide {
  lv_obj_t *box, *name, *count, *change, *aiCount, *aiChange, *chart, *labels[MAX_LABELS];
  lv_chart_series_t *series, *aiSeries;
};

lv_obj_t *root, *view, *position, *caption, *battery_, *status_, *message, *messageTitle, *messageDetail, *setupBox, *setupCode, *setupTitle, *setupText, *setupProblem;
Slide slides[2];
int front = 0;

lv_obj_t* box(lv_obj_t* parent, int x, int y, int w, int h) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_scrollable(o, false);
  return o;
}

lv_obj_t* label(lv_obj_t* parent, const lv_font_t* font, lv_color_t color) {
  lv_obj_t* o = lv_label_create(parent);
  lv_obj_set_style_text_font(o, font, 0);
  lv_obj_set_style_text_color(o, color, 0);
  lv_label_set_text(o, "");
  return o;
}

void buildSlide(Slide& s) {
  s.box = box(view, 0, 0, W, H);
  s.name = label(s.box, &lv_font_montserrat_20, WHITE);
  lv_obj_set_width(s.name, 330);
  lv_label_set_long_mode(s.name, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_height(s.name, lv_font_get_line_height(&lv_font_montserrat_20));
  s.count = label(s.box, &lv_font_montserrat_48, WHITE);
  s.change = label(s.box, &lv_font_montserrat_24, GREY);
  s.aiCount = label(s.box, &lv_font_montserrat_20, AI);
  lv_obj_set_pos(s.aiCount, 0, 82);
  s.aiChange = label(s.box, &lv_font_montserrat_16, GREY);

  lv_obj_t* baseline = box(s.box, CHART_X, CHART_Y + CHART_H, CHART_W, 1);
  lv_obj_set_style_bg_color(baseline, DIM, 0);
  lv_obj_set_style_bg_opa(baseline, LV_OPA_COVER, 0);

  s.chart = lv_chart_create(s.box);
  lv_obj_remove_style_all(s.chart);
  lv_obj_set_pos(s.chart, CHART_X - DOT, CHART_Y - DOT);
  lv_obj_set_size(s.chart, CHART_W + 2 * DOT, CHART_H + 2 * DOT);
  lv_obj_set_style_pad_all(s.chart, DOT, 0);
  lv_chart_set_type(s.chart, LV_CHART_TYPE_LINE);
  lv_chart_set_div_line_count(s.chart, 0, 0);
  lv_obj_set_style_line_width(s.chart, 3, LV_PART_ITEMS);
  lv_obj_set_style_line_rounded(s.chart, true, LV_PART_ITEMS);
  lv_obj_set_style_radius(s.chart, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(s.chart, LV_OPA_COVER, LV_PART_INDICATOR);
  s.aiSeries = lv_chart_add_series(s.chart, AI, LV_CHART_AXIS_PRIMARY_Y);
  s.series = lv_chart_add_series(s.chart, LINE, LV_CHART_AXIS_PRIMARY_Y);

  for (lv_obj_t*& day : s.labels) {
    day = label(s.box, &lv_font_montserrat_16, GREY);
    lv_obj_set_width(day, LABEL_W);
    lv_obj_set_style_text_align(day, LV_TEXT_ALIGN_CENTER, 0);
  }
}

int textWidth(const char* text, const lv_font_t* font) {
  lv_point_t size;
  lv_text_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  return size.x;
}

// Writes for example an arrow and "+12.4%", in the colour for up or down.
void showChange(lv_obj_t* to, const Line& line) {
  char change[24];
  formatChange(line, change, sizeof change);
  const bool up = !line.waiting && (line.isNew || line.changePct > 0), down = !line.waiting && !line.isNew && line.changePct < 0;
  lv_label_set_text_fmt(to, "%s%s", up ? LV_SYMBOL_UP " " : down ? LV_SYMBOL_DOWN " " : "", change);
  lv_obj_set_style_text_color(to, up ? GREEN : down ? RED : GREY, 0);
}

void fillSlide(Slide& s, const Page& page) {
  lv_label_set_text(s.name, page.name);

  char count[16], aiCount[16];
  formatCount(page.visits.total, count, sizeof count);
  formatCount(page.ai.total, aiCount, sizeof aiCount);
  lv_label_set_text(s.count, count);
  lv_label_set_text_fmt(s.aiCount, "AI bots %s", aiCount);
  showChange(s.change, page.visits);
  showChange(s.aiChange, page.ai);

  // Very big numbers use smaller type, so that they are never cut off.
  const lv_font_t* changeFont = page.visits.waiting ? &lv_font_montserrat_16 : &lv_font_montserrat_24;
  lv_obj_set_style_text_font(s.change, changeFont, 0);
  const int needed = textWidth(count, &lv_font_montserrat_48) + 16 + textWidth(lv_label_get_text(s.change), changeFont);
  const bool big = needed <= W - SIDE_W;
  lv_obj_set_style_text_font(s.count, big ? &lv_font_montserrat_48 : &lv_font_montserrat_28, 0);
  lv_obj_set_pos(s.count, 0, big ? 28 : 40);
  lv_obj_align_to(s.change, s.count, LV_ALIGN_OUT_RIGHT_MID, 16, 0);
  lv_obj_align_to(s.aiChange, s.aiCount, LV_ALIGN_OUT_RIGHT_MID, 12, 0);

  uint32_t highest = 1;
  // One scale for both lines, so that their heights can be compared.
  for (int i = 0; i < page.points; i++) highest = LV_MAX(highest, LV_MAX(page.visits.days[i], page.ai.days[i]));
  // Scaled to 0-1000 here, because the chart's own numbers are signed.
  lv_chart_set_axis_range(s.chart, LV_CHART_AXIS_PRIMARY_Y, 0, 1000);
  lv_chart_set_point_count(s.chart, page.points);
  const int dot = page.points > DAYS ? 0 : 9;  // a dot for each day only while there is room
  lv_obj_set_style_size(s.chart, dot, dot, LV_PART_INDICATOR);
  for (int i = 0; i < page.points; i++) {
    const auto height = [&](uint32_t value) { return static_cast<int32_t>(uint64_t{value} * 1000 / highest); };
    lv_chart_set_series_value_by_id(s.chart, s.series, i, height(page.visits.days[i]));
    lv_chart_set_series_value_by_id(s.chart, s.aiSeries, i, height(page.ai.days[i]));
  }

  for (int i = 0; i < MAX_LABELS; i++) {
    lv_label_set_text(s.labels[i], i < page.labelCount ? page.labels[i] : "");
    const int middle = CHART_X + CHART_W * i / LV_MAX(1, page.labelCount - 1);
    lv_obj_set_pos(s.labels[i], LV_CLAMP(0, middle - LABEL_W / 2, W - LABEL_W), CHART_Y + CHART_H + 10);
    lv_obj_set_style_text_color(s.labels[i], i == page.labelCount - 1 ? WHITE : GREY, 0);
  }
}

void setX(void* o, int32_t x) { lv_obj_set_x(static_cast<lv_obj_t*>(o), x); }

void slideTo(lv_obj_t* o, int from, int to) {
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, o);
  lv_anim_set_exec_cb(&a, setX);
  lv_anim_set_values(&a, from, to);
  lv_anim_set_duration(&a, SLIDE_ANIM_MS);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_start(&a);
}

void showBattery(Battery b) {
  if (b.usb) {
    lv_label_set_text(battery_, LV_SYMBOL_USB " USB");
  } else {
    const char* icon = b.percent > 85   ? LV_SYMBOL_BATTERY_FULL
                       : b.percent > 60 ? LV_SYMBOL_BATTERY_3
                       : b.percent > 35 ? LV_SYMBOL_BATTERY_2
                       : b.percent > 5  ? LV_SYMBOL_BATTERY_1
                                        : LV_SYMBOL_BATTERY_EMPTY;
    lv_label_set_text_fmt(battery_, "%s %d%%", icon, b.percent);
  }
  lv_obj_set_style_text_color(battery_, b.usb || b.percent > 20 ? GREY : b.percent > 5 ? AMBER : RED, 0);
  lv_obj_align(battery_, LV_ALIGN_TOP_RIGHT, 0, 3);
}

}  // namespace

void layoutBuild(lv_obj_t* screen) {
  lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  lv_obj_set_scrollable(screen, false);
  root = box(screen, 0, 0, W, H);
  view = box(root, 0, 0, W, H);
  for (Slide& s : slides) buildSlide(s);
  lv_obj_set_x(slides[1].box, W);

  lv_obj_t* corner = box(root, W - SIDE_W, 0, SIDE_W, 84);
  lv_obj_set_style_bg_color(corner, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(corner, LV_OPA_COVER, 0);
  position = label(corner, &lv_font_montserrat_16, GREY);
  caption = label(corner, &lv_font_montserrat_16, GREY);
  lv_label_set_recolor(caption, true);
  battery_ = label(corner, &lv_font_montserrat_16, GREY);
  status_ = label(corner, &lv_font_montserrat_14, GREY);

  message = box(root, 0, 0, W, H);
  lv_obj_set_style_bg_color(message, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(message, LV_OPA_COVER, 0);
  messageTitle = label(message, &lv_font_montserrat_48, WHITE);
  messageDetail = label(message, &lv_font_montserrat_20, GREY);

  setupBox = box(root, 0, 0, W, H);
  lv_obj_set_style_bg_color(setupBox, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(setupBox, LV_OPA_COVER, 0);
  lv_obj_t* paper = box(setupBox, 0, 10, 212, 212);  // the white edge that cameras need
  lv_obj_set_style_bg_color(paper, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(paper, LV_OPA_COVER, 0);
  setupCode = lv_qrcode_create(paper);
  lv_qrcode_set_size(setupCode, 180);
  lv_obj_center(setupCode);
  setupTitle = label(setupBox, &lv_font_montserrat_28, WHITE);
  lv_obj_set_pos(setupTitle, 236, 8);
  setupText = label(setupBox, &lv_font_montserrat_16, GREY);
  lv_label_set_recolor(setupText, true);
  lv_obj_set_pos(setupText, 236, 50);
  setupProblem = label(setupBox, &lv_font_montserrat_16, AMBER);
  lv_obj_set_width(setupProblem, W - 236);
  lv_obj_set_pos(setupProblem, 236, 182);
  lv_obj_set_hidden(setupBox, true);
  layoutShift(0, 0);
}

void layoutShow(const Page& page, int direction, const char* status, Battery battery) {
  lv_obj_set_hidden(message, true);
  if (direction != 0) {
    const int old = front;
    front = 1 - front;
    slideTo(slides[old].box, 0, -direction * W);
    slideTo(slides[front].box, direction * W, 0);
  }
  fillSlide(slides[front], page);
  lv_label_set_text_fmt(caption, "#5AA9FF visits# " LV_SYMBOL_BULLET " last %s", page.view == View::Day ? "24h" : page.view == View::Week ? "7d" : "30d");
  lv_obj_align(caption, LV_ALIGN_TOP_RIGHT, 0, 36);
  lv_label_set_text_fmt(position, "%d / %d", page.index + 1, page.count);
  lv_obj_align(position, LV_ALIGN_TOP_RIGHT, -80, 3);
  lv_label_set_text(status_, status);
  lv_obj_align(status_, LV_ALIGN_TOP_RIGHT, 0, 60);
  showBattery(battery);
}

void layoutMessage(const char* title, const char* detail) {
  lv_label_set_text(messageTitle, title);
  lv_label_set_text(messageDetail, detail);
  lv_obj_align(messageTitle, LV_ALIGN_CENTER, 0, -18);
  lv_obj_align(messageDetail, LV_ALIGN_CENTER, 0, 34);
  lv_obj_set_hidden(message, false);
  lv_obj_set_hidden(setupBox, true);
}

void layoutCountdown(const char* what, int seconds) {
  char title[32];
  snprintf(title, sizeof title, "%s in %d", what, seconds);
  layoutMessage(title, "Let go to cancel");
}

void layoutSetup(const char* title, const char* code, const char* steps, const char* problem) {
  lv_qrcode_update(setupCode, code, strlen(code));
  lv_label_set_text(setupTitle, title);
  lv_label_set_text(setupText, steps);
  lv_label_set_text(setupProblem, problem[0] ? problem : "Press a button to close");
  lv_obj_set_style_text_color(setupProblem, problem[0] ? AMBER : GREY, 0);
  lv_obj_set_hidden(message, true);
  lv_obj_set_hidden(setupBox, false);
}

void layoutShift(int x, int y) { lv_obj_set_pos(root, MAX_SHIFT + 4 + x, MAX_SHIFT + y); }
