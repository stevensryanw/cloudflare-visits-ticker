#pragma once
#include "Model.h"
#include "Setup.h"

// Keeps the longer views through sleep, which clears the large memory.
void savedBegin(const Settings& settings, const Choices& choices);
bool savedLoad(View view, LongModel& out);         // `out` changes only when there is a good copy
void savedKeep(View view, const LongModel& model);  // writes only when the numbers changed, about once a day
