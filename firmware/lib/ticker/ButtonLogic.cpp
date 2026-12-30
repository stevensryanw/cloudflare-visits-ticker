#include "ButtonLogic.h"

constexpr uint32_t COUNTDOWN_FROM_MS = 3000;
constexpr uint32_t SETUP_COUNTDOWN_FROM_MS = 6000;

Input ButtonLogic::update(bool leftDown, bool rightDown, uint32_t now) {
  const bool shortBoth = both_ && !done_ && now - since_ < COUNTDOWN_FROM_MS;
  if (!leftDown && !rightDown) {
    const bool shortPress = down_ && !both_ && !toggled_ && !done_;
    down_ = both_ = toggled_ = done_ = false;
    if (shortBoth) return Input::NextView;
    return shortPress ? (left_ ? Input::Left : Input::Right) : Input::None;
  }
  const bool both = leftDown && rightDown;
  if ((both_ && !both) || (toggled_ && both)) done_ = true;  // a changed hold is cancelled
  if (!down_ || (both && !both_)) since_ = now;
  if (!both) left_ = leftDown;
  down_ = true;
  both_ = both;
  if (shortBoth && !both) return Input::NextView;  // the first of the two to come up
  if (done_) return Input::None;
  const uint32_t held = now - since_;
  if (held >= (both ? RESTART_MS : SETUP_MS)) {
    done_ = true;
    return both ? Input::Restart : Input::Setup;
  }
  if (!both && !toggled_ && held >= HOLD_MS) {
    toggled_ = true;
    return Input::ToggleStayAwake;
  }
  return Input::None;
}

uint8_t ButtonLogic::restartCountdown(uint32_t now) const {
  const uint32_t held = now - since_;
  if (!both_ || done_ || held < COUNTDOWN_FROM_MS || held >= RESTART_MS) return 0;
  return (RESTART_MS - held + 999) / 1000;
}

uint8_t ButtonLogic::setupCountdown(uint32_t now) const {
  const uint32_t held = now - since_;
  if (!down_ || both_ || done_ || held < SETUP_COUNTDOWN_FROM_MS || held >= SETUP_MS) return 0;
  return (SETUP_MS - held + 999) / 1000;
}
