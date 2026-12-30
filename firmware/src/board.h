#pragma once
#include <cstdint>

// Facts about the LilyGO T-Display S3 AMOLED V1.0 (H619, no touch).
// With USB-C on the left, Pin 0 is the upper button and Pin 21 the lower one.
constexpr uint8_t PIN_PREVIOUS = 0;   // also the BOOT button
constexpr uint8_t PIN_NEXT = 21;
constexpr uint8_t PIN_BATTERY = 4;    // half of the battery's voltage
constexpr uint8_t PIN_LED = 38;       // a light on V1.0; on V2.0 boards it powers the screen
constexpr uint8_t SCREEN_ROTATION = 2;  // upright with USB-C on the left
constexpr int BATTERY_CORRECTION_MV = 0;  // from comparing with a multimeter
