#pragma once
#include <cstdint>
#include "ButtonLogic.h"

void powerBegin();
Input pollButtons(uint32_t now);
bool buttonHeld();
uint8_t restartCountdown(uint32_t now);
uint8_t setupCountdown(uint32_t now);
uint16_t readBatteryMv();
bool usbConnected();         // to a computer; a plain charger is not detected
[[noreturn]] void sleepNow();    // a press of either button starts the program again
[[noreturn]] void restartNow();
