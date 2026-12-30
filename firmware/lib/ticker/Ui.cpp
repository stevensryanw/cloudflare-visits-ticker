#include "Ui.h"

// Elapsed times use unsigned subtraction, so they stay right when millis() wraps.

void Ui::wake(uint32_t now, uint8_t siteCount) {
  count_ = siteCount;
  index_ = 0;
  direction_ = 1;
  sliding_ = true;
  lastSlide_ = lastPress_ = now;
}

void Ui::setSiteCount(uint8_t siteCount) {
  count_ = siteCount;
  if (index_ >= count_) index_ = 0;
}

void Ui::press(Button b, uint32_t now) {
  direction_ = b == Button::Right ? 1 : -1;
  if (count_ > 1) index_ = (index_ + count_ + direction_) % count_;
  sliding_ = false;
  lastPress_ = now;
}

void Ui::toggleStayAwake(uint32_t now) {
  stayAwake_ = !stayAwake_;
  lastPress_ = now;
}

void Ui::showSite(uint8_t index, uint32_t now) {
  index_ = index < count_ ? index : 0;
  sliding_ = false;
  lastPress_ = now;
}

void Ui::keepAwake(uint32_t now) { lastPress_ = now; }

void Ui::tick(uint32_t now) {
  if (stayAwake_ && !sliding_ && now - lastPress_ >= AWAKE_MS) {
    sliding_ = true;
    lastSlide_ = now;
  }
  if (count_ < 2) lastSlide_ = now;  // the first data gets its full three seconds
  const uint32_t steps = (now - lastSlide_) / SLIDE_MS;
  if (!sliding_ || steps == 0) return;
  index_ = (index_ + steps) % count_;
  lastSlide_ += steps * SLIDE_MS;
  direction_ = 1;
}

bool Ui::shouldSleep(uint32_t now) const { return !stayAwake_ && now - lastPress_ >= AWAKE_MS; }
