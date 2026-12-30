#pragma once
#include <cstddef>
#include <cstdint>
#include "Model.h"

void formatCount(uint32_t value, char* out, size_t size);
void formatChange(const Line& line, char* out, size_t size);
void formatAge(uint32_t seconds, char* out, size_t size);
struct Status {
  bool stayAwake, sample, stale;
  const char* failure;  // why the last update failed, or nullptr
  uint32_t fetchedAt, now;  // Unix seconds; now is 0 if not known
};
void formatStatus(const Status& s, char* out, size_t size);
// For the longer views, which change once a day.
void formatHistory(const Status& s, int have, int want, char* out, size_t size);
uint8_t batteryPercent(uint16_t millivolts);
