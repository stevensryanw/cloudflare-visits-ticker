#include "Format.h"
#include <cstdio>

void formatCount(uint32_t value, char* out, size_t size) {
  char digits[12];
  const int length = snprintf(digits, sizeof digits, "%lu", static_cast<unsigned long>(value));
  size_t used = 0;
  for (int i = 0; i < length && used + 1 < size; i++) {
    if (i > 0 && (length - i) % 3 == 0) out[used++] = ',';
    if (used + 1 < size) out[used++] = digits[i];
  }
  out[used] = '\0';
}

void formatChange(const Line& line, char* out, size_t size) {
  if (line.waiting) snprintf(out, size, "not enough data yet");
  else if (line.isNew) snprintf(out, size, "new");
  else if (line.changePct == 0) snprintf(out, size, "0.0%%");
  else snprintf(out, size, "%+.1f%%", static_cast<double>(line.changePct));
}

void formatAge(uint32_t seconds, char* out, size_t size) {
  const unsigned long s = seconds;
  if (s < 60) snprintf(out, size, "just now");
  else if (s < 3600) snprintf(out, size, "%lum ago", s / 60);
  else if (s < 86400) snprintf(out, size, "%luh ago", s / 3600);
  else snprintf(out, size, "%lud ago", s / 86400);
}

void formatStatus(const Status& s, char* out, size_t size) {
  constexpr uint32_t OLD_SECONDS = 600;
  const uint32_t seconds = s.now > s.fetchedAt ? s.now - s.fetchedAt : 0;
  char age[16] = "";
  if (s.now) formatAge(seconds, age, sizeof age);
  if (s.sample) snprintf(out, size, s.stayAwake ? "Stay awake on" : "Sample data");
  else if (s.failure) snprintf(out, size, "%s%s%s", s.failure, age[0] ? ", " : "", age);
  else if (s.stale || (s.now && seconds >= OLD_SECONDS)) snprintf(out, size, "%s", age[0] ? age : "Old data");
  else snprintf(out, size, s.stayAwake ? "Stay awake on" : "");
}

void formatHistory(const Status& s, int have, int want, char* out, size_t size) {
  if (s.sample) formatStatus(s, out, size);
  else if (s.failure) snprintf(out, size, "%s", s.failure);
  else if (s.stale) snprintf(out, size, "Old data");
  else if (have < want) snprintf(out, size, s.stayAwake ? "Awake, %d/%d days" : "%d of %d days", have, want);
  else snprintf(out, size, s.stayAwake ? "Stay awake on" : "");
}

uint8_t batteryPercent(uint16_t millivolts) {
  static constexpr struct { uint16_t mv; uint8_t percent; } CURVE[] = {
      {3500, 0}, {3600, 5}, {3700, 20}, {3770, 40}, {3850, 60}, {4000, 80}, {4200, 100}};
  if (millivolts <= CURVE[0].mv) return 0;
  for (size_t i = 1; i < sizeof CURVE / sizeof CURVE[0]; i++) {
    const auto &low = CURVE[i - 1], &high = CURVE[i];
    if (millivolts <= high.mv)
      return low.percent + (millivolts - low.mv) * (high.percent - low.percent) / (high.mv - low.mv);
  }
  return 100;
}
