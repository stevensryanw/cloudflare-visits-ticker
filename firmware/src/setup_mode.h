#pragma once
#include "Setup.h"

// Setup runs on its own after a restart, so it never meets a background update.
// Wi-Fi first, through a network of the display's own. Then Cloudflare and the websites, over home Wi-Fi.
enum class SetupStep { None, Wifi, Cloudflare };
SetupStep setupWanted(const Settings& saved);
[[noreturn]] void setupRestart();  // restart into setup
// Both end by restarting or sleeping.
[[noreturn]] void wifiSetupRun(const Settings& saved);
[[noreturn]] void cloudflareSetupRun(const Settings& saved, const Choices& choices);
