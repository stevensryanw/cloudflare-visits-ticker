#pragma once
#include "Setup.h"

// Wi-Fi details, Worker address and device key, kept in the board's own storage.
void settingsLoad(Settings& out);  // empty when nothing is saved
bool settingsSave(const Settings& settings);
Choices choicesLoad();
bool choicesSave(const Choices& choices);
std::string ownKeyLoad();  // the key made for the next Worker; made now if there is none
void ownKeyForget();       // once a Worker uses it
