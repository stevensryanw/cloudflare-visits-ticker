#pragma once
#include <lvgl.h>
#include "Model.h"

// Draws the ticker with LVGL. Knows nothing about the board, so tools/preview can draw it on a computer.

constexpr int SCREEN_W = 536;
constexpr int SCREEN_H = 240;
constexpr int MAX_SHIFT = 4;  // how far the picture moves to limit burn-in

struct Battery {
  uint8_t percent;
  bool usb;
};

void layoutBuild(lv_obj_t* screen);
// direction: 1 slides in from the right, -1 from the left, 0 changes the numbers in place.
void layoutShow(const Page& page, int direction, const char* status, Battery battery);
void layoutMessage(const char* title, const char* detail);
void layoutCountdown(const char* what, int seconds);
// `code` becomes a QR code. `steps` may use LVGL's colour marks.
void layoutSetup(const char* title, const char* code, const char* steps, const char* problem);
void layoutShift(int x, int y);
