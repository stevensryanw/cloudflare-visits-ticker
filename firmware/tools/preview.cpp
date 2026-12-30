// Draws every screen on a computer and saves each as a BMP. See tools/preview.sh.
#include <cstdio>
#include <cstring>
#include <string>
#include "Layout.h"

static uint16_t pixels[SCREEN_W * SCREEN_H];
static uint32_t now = 0;

static void run(uint32_t ms) { for (uint32_t end = now + ms; now < end; now += 5) lv_timer_handler(); }

static void save(const std::string& path) {
  const int row = SCREEN_W * 3, size = row * SCREEN_H;
  uint8_t head[54] = {'B', 'M'};
  auto put = [&](int at, uint32_t v) { memcpy(head + at, &v, 4); };
  put(2, 54 + size); put(10, 54); put(14, 40); put(18, SCREEN_W); put(22, SCREEN_H); put(26, 1 | 24 << 16); put(34, size);
  FILE* f = fopen(path.c_str(), "wb");
  fwrite(head, 1, 54, f);
  for (int y = SCREEN_H - 1; y >= 0; y--)
    for (int x = 0; x < SCREEN_W; x++) {
      const uint16_t p = pixels[y * SCREEN_W + x];
      const uint8_t bgr[] = {uint8_t((p & 31) << 3), uint8_t((p >> 5 & 63) << 2), uint8_t((p >> 11) << 3)};
      fwrite(bgr, 1, 3, f);
    }
  fclose(f);
}

int main(int, char** argv) {
  const std::string out = std::string(argv[1]) + "/";
  lv_init();
  lv_tick_set_cb([] { return now; });
  lv_display_t* d = lv_display_create(SCREEN_W, SCREEN_H);
  lv_display_set_color_format(d, LV_COLOR_FORMAT_RGB565);
  lv_display_set_buffers(d, pixels, nullptr, sizeof pixels, LV_DISPLAY_RENDER_MODE_DIRECT);
  lv_display_set_flush_cb(d, [](lv_display_t* disp, const lv_area_t*, uint8_t*) { lv_display_flush_ready(disp); });
  layoutBuild(lv_screen_active());

  static Model m;
  sampleModel(m);
  const Battery batteries[] = {{0, true}, {100, false}, {82, false}, {50, false}, {20, false}, {6, false}, {5, false}, {0, false}};
  for (int i = 0; i < m.count; i++) {
    layoutShow(pageOf(m, i), i ? 1 : 0, i % 2 ? "No Wi-Fi, 23h ago" : "Sample data", batteries[i % 8]);
    if (i == 1) { run(60); save(out + "moving.bmp"); }
    run(400);
    save(out + "slide" + std::to_string(i) + ".bmp");
  }
  m.sites[2].v24 = 999999999; m.sites[2].changePct = 100.5f;
  layoutShow(pageOf(m, 2), 0, "No server, 59m ago", {100, false}); run(50); save(out + "big.bmp");
  m.count = 32; m.sites[0].v24 = m.sites[0].days[6] = UINT32_MAX;
  m.sites[0].changePct = m.sites[0].ai.changePct = 12345.6f; m.sites[0].ai.v24 = UINT32_MAX;
  layoutShift(MAX_SHIFT, MAX_SHIFT);
  layoutShow(pageOf(m, 31), 0, "", {100, false});
  layoutShow(pageOf(m, 0), 0, "Stay awake on", {82, false});
  run(50); save(out + "biggest.bmp");
  layoutShift(0, 0);
  static LongModel longer;
  for (const View v : {View::Week, View::Month}) {
    sampleLongModel(longer, v);
    for (const int i : {0, 2, 3}) {
      layoutShow(pageOf(longer, i), 0, v == View::Month ? i ? "Awake, 42/90 days" : "42 of 90 days" : "", {82, false});
      run(50); save(out + (v == View::Week ? "week" : "month") + std::to_string(i) + ".bmp");
    }
  }
  layoutMessage("No data yet", "No Wi-Fi"); run(50); save(out + "empty.bmp");
  layoutMessage("Charge me", "Battery empty"); run(50); save(out + "charge.bmp");
  layoutCountdown("Restarting", 7); run(50); save(out + "restart.bmp");
  layoutCountdown("Setup", 4); run(50); save(out + "setup-in.bmp");
  layoutSetup("Wi-Fi setup", "WIFI:T:WPA;S:Ticker-Setup;P:wmwmwmwmwm;;",
              "1. Scan the code, or join\n#FFFFFF Ticker-Setup#\nPassword #FFFFFF wmwmwmwmwm#\n2. Fill in the page that opens,\nor go to #FFFFFF 192.168.4.1#", ""); run(50); save(out + "setup.bmp");
  layoutSetup("Cloudflare setup", "http://192.168.100.200/?c=wmwmwmwmwm",
              "Scan with a phone or computer\non your home Wi-Fi, or go to\n#FFFFFF 192.168.100.200#\nCode #FFFFFF wmwmwmwmwm#", ""); run(50); save(out + "setup-problem.bmp");
}
