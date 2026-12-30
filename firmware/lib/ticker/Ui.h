#pragma once
#include <cstdint>

constexpr uint32_t SLIDE_MS = 3000;
constexpr uint32_t AWAKE_MS = 30000;

enum class Button { Left, Right };

// Which site is showing, and when to sleep. Times are millis() and may wrap.
class Ui {
 public:
  void wake(uint32_t now, uint8_t siteCount);
  void setSiteCount(uint8_t siteCount);
  void press(Button b, uint32_t now);
  void toggleStayAwake(uint32_t now);
  void showSite(uint8_t index, uint32_t now);  // stays there, like a press
  void keepAwake(uint32_t now);  // while a button is held
  void tick(uint32_t now);
  uint8_t index() const { return index_; }
  int direction() const { return direction_; }  // of the last move: 1 or -1
  bool stayAwake() const { return stayAwake_; }
  bool shouldSleep(uint32_t now) const;

 private:
  uint8_t count_ = 0;
  uint8_t index_ = 0;
  int direction_ = 1;
  bool sliding_ = true;
  bool stayAwake_ = false;
  uint32_t lastSlide_ = 0;
  uint32_t lastPress_ = 0;
};
