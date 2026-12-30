#include "screen.h"
#include <Arduino.h>
#include <LilyGo_AMOLED.h>
#include "board.h"

namespace {
LilyGo_Class amoled;
constexpr uint8_t DAY_BRIGHTNESS = 175, NIGHT_BRIGHTNESS = 60;
constexpr uint32_t SHIFT_MS = 60000;

// LilyGO's own LVGL helper is built with other LVGL settings, so it isn't used.
bool connectLvgl() {
  constexpr size_t SIZE = SCREEN_W * SCREEN_H * sizeof(uint16_t);
  void *a = ps_malloc(SIZE), *b = ps_malloc(SIZE);
  if (!a || !b) return false;
  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });
  lv_display_t* display = lv_display_create(SCREEN_W, SCREEN_H);
  if (!display) return false;
  lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
  lv_display_set_buffers(display, a, b, SIZE, LV_DISPLAY_RENDER_MODE_PARTIAL);
  // The panel only accepts areas that start on even pixels and have even sizes.
  lv_display_add_event_cb(display, [](lv_event_t* e) {
    auto* area = static_cast<lv_area_t*>(lv_event_get_param(e));
    area->x1 &= ~1;
    area->y1 &= ~1;
    area->x2 |= 1;
    area->y2 |= 1;
  }, LV_EVENT_INVALIDATE_AREA, nullptr);
  lv_display_set_flush_cb(display, [](lv_display_t* d, const lv_area_t* area, uint8_t* pixels) {
    const uint32_t w = lv_area_get_width(area), h = lv_area_get_height(area);
    lv_draw_sw_rgb565_swap(pixels, w * h);
    amoled.pushColors(area->x1, area->y1, w, h, reinterpret_cast<uint16_t*>(pixels));
    lv_display_flush_ready(d);
  });
  return true;
}
}  // namespace

bool screenBegin() {
  // false: the touch version uses GPIO 21, which is a button on this one.
  if (!amoled.beginAMOLED_191(false)) return false;
  digitalWrite(PIN_LED, LOW);  // LilyGO's library turns it on
  amoled.setRotation(SCREEN_ROTATION);
  if (!connectLvgl()) return false;
  layoutBuild(lv_screen_active());
  amoled.setBrightness(DAY_BRIGHTNESS);
  return true;
}

void screenTick() {
  static constexpr int8_t SHIFTS[][2] = {{0, 0}, {4, 0}, {4, 4}, {0, 4}, {-4, 4}, {-4, 0}, {-4, -4}, {0, -4}, {4, -4}};
  static uint32_t last = 0;
  static uint8_t at = 0;
  if (millis() - last >= SHIFT_MS) {
    last = millis();
    at = (at + 1) % (sizeof SHIFTS / sizeof SHIFTS[0]);
    layoutShift(SHIFTS[at][0], SHIFTS[at][1]);
  }
  lv_timer_handler();
}

void screenNight(bool night) {
  static bool was = false;
  if (night == was) return;
  was = night;
  amoled.setBrightness(night ? NIGHT_BRIGHTNESS : DAY_BRIGHTNESS);
}

void screenSleep() { amoled.sleep(false); }
