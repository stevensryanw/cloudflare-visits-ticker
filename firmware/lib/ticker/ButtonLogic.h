#pragma once
#include <cstdint>

constexpr uint32_t HOLD_MS = 3000;
constexpr uint32_t RESTART_MS = 10000;  // both held
constexpr uint32_t SETUP_MS = 10000;    // one held

enum class Input { None, Left, Right, NextView, ToggleStayAwake, Restart, Setup };

// Turns two debounced buttons into actions. Times are millis() and may wrap.
class ButtonLogic {
 public:
  Input update(bool leftDown, bool rightDown, uint32_t now);
  uint8_t restartCountdown(uint32_t now) const;  // seconds left, 0 when not counting
  uint8_t setupCountdown(uint32_t now) const;
  void ignoreUntilReleased() { done_ = true; }   // for the press that woke the board

 private:
  bool down_ = false;
  bool left_ = false;
  bool both_ = false;
  bool toggled_ = false;  // stay awake already changed during this hold
  bool done_ = false;  // nothing more fires until both are up
  uint32_t since_ = 0;
};
