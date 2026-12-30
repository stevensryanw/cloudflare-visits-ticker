#pragma once
#include "Model.h"
#include "Setup.h"

enum class FetchResult { Ok, NoWifi, BadKey, NoAnalytics, ServerError, BadData };

void netBegin(const Settings& settings, const Choices& choices);
bool netConnect(const Settings& settings, uint32_t limitMs);  // waits for Wi-Fi
// Checks that the Worker already knows the key, without sending it. BadKey if it doesn't.
FetchResult netProve(const Settings& settings, uint32_t limitMs);
// Allows `limitMs` for each of the two steps of connecting, then up to 15 seconds for the answer.
FetchResult netGet(const Settings& settings, const char* path, const Choices& choices, uint32_t limitMs, std::string& body);
LongModel* newLongModel();        // empty, in the large memory; nullptr if there is no room
void fetchStart(View view);       // runs in the background; does nothing if already running
// True once per fetch. Only the numbers for `view` change, and only when Ok.
bool fetchDone(FetchResult& result, View& view, Model& day, LongModel* week, LongModel* month);
uint32_t clockSeconds();          // Unix time, or 0 if not known yet
