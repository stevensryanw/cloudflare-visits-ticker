#pragma once
#include "Model.h"

constexpr uint32_t REFRESH_MS = 300000;
constexpr uint32_t RETRY_MS = 15000;  // after a failure

struct Feed {
  bool asked;     // since waking
  bool filled;    // has numbers to show
  uint32_t at;    // millis() when last asked, may wrap
  bool failed = false;
};

// Which view to load now, if any. All three load after waking, so that changing between them is instant.
bool nextFetch(const Feed (&feeds)[3], View showing, uint32_t now, View& next);
