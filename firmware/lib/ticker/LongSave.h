#pragma once
#include "Model.h"

// A longer view as kept in the board's storage, so that it can be shown right after waking.
struct LongSave {
  uint32_t kind;   // changes with the layout below
  uint32_t setup;  // which Worker and websites it is for
  uint32_t check;
  LongModel model;
};

uint32_t setupMark(const char* url, const char* sites);
void sealSave(LongSave& save, uint32_t setup);
bool saveIsGood(const LongSave& save, uint32_t setup, View view);
bool sameNumbers(const LongModel& a, const LongModel& b);  // ignores the hour
