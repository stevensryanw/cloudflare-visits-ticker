#pragma once
#include "Layout.h"

bool screenBegin();
void screenTick();              // call often
void screenNight(bool night);   // dimmer from 22:00 to 07:00
void screenSleep();
