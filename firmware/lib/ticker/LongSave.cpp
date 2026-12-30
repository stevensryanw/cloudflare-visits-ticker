#include "LongSave.h"
#include <cstring>

constexpr uint32_t KIND = 0x54560000u + sizeof(LongModel);
constexpr uint32_t START = 2166136261u;

static uint32_t mix(uint32_t sum, const void* data, size_t size) {  // FNV-1a
  const uint8_t* bytes = static_cast<const uint8_t*>(data);
  for (size_t i = 0; i < size; i++) sum = (sum ^ bytes[i]) * 16777619u;
  return sum;
}

uint32_t setupMark(const char* url, const char* sites) {
  return mix(mix(START, url, strlen(url) + 1), sites, strlen(sites));
}

void sealSave(LongSave& save, uint32_t setup) {
  save.kind = KIND;
  save.setup = setup;
  save.check = mix(START, &save.model, sizeof save.model);
}

bool saveIsGood(const LongSave& save, uint32_t setup, View view) {
  return save.kind == KIND && save.setup == setup && save.model.view == view && save.model.count > 0 &&
         save.check == mix(START, &save.model, sizeof save.model);
}

bool sameNumbers(const LongModel& a, const LongModel& b) {
  const char *x = reinterpret_cast<const char*>(&a), *y = reinterpret_cast<const char*>(&b);
  const size_t hour = reinterpret_cast<const char*>(&a.localHour) - x, after = hour + sizeof a.localHour;
  return memcmp(x, y, hour) == 0 && memcmp(x + after, y + after, sizeof a - after) == 0;
}
