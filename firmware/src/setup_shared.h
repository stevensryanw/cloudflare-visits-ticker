#pragma once
#include <WebServer.h>
#include <string>

// Shared by the two setup steps.
enum class Next : uint32_t { Normal = 0, Open = 0x5E70A11E, Wifi = 0x5E703F1F, Cloudflare = 0x5E70C10D, Skip = 0x5E705C1B };

extern WebServer server;
void setupWait(uint32_t ms);
[[noreturn]] void restartWith(Next next, const char* title, const char* detail, uint32_t ms);
void setupWatchdog();
// Buttons and the restart countdown. Returns true when the countdown ended and the screen needs drawing again.
bool setupButtons(const char* closedDetail);
void sendPage(const std::string& page);
