#include "saved.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_partition.h>
#include "LongSave.h"

namespace {

constexpr size_t SLOT = 0x10000, SECTOR = 0x1000;  // one slot for each view
static_assert(sizeof(LongSave) <= SLOT);

const esp_partition_t* store = nullptr;  // the file area, which nothing else uses
LongSave* copy = nullptr;
uint32_t setup_ = 0;

size_t slotOf(View view) { return view == View::Week ? 0 : SLOT; }

bool readSlot(View view) {
  return store && copy && esp_partition_read(store, slotOf(view), copy, sizeof *copy) == ESP_OK && saveIsGood(*copy, setup_, view);
}

}  // namespace

void savedBegin(const Settings& settings, const Choices& choices) {
  setup_ = setupMark(settings.url, choices.sites.c_str());
  store = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
  copy = static_cast<LongSave*>(heap_caps_calloc(1, sizeof(LongSave), MALLOC_CAP_SPIRAM));
}

bool savedLoad(View view, LongModel& out) {
  if (!readSlot(view)) return false;
  out = copy->model;
  return true;
}

void savedKeep(View view, const LongModel& model) {
  if (!store || !copy || (readSlot(view) && sameNumbers(copy->model, model))) return;
  copy->model = model;
  sealSave(*copy, setup_);
  const size_t space = (sizeof *copy + SECTOR - 1) / SECTOR * SECTOR;
  const bool ok = esp_partition_erase_range(store, slotOf(view), space) == ESP_OK && esp_partition_write(store, slotOf(view), copy, sizeof *copy) == ESP_OK;
  Serial.println(ok ? "Saved a longer view" : "Could not save a longer view");
}
