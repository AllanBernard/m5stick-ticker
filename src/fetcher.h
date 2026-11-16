#pragma once
#include <Arduino.h>
#include <string>

// One HTTPS GET at a time on a background task, so the screen and buttons never wait for Yahoo.
struct FetchResult {
  int tag = 0;      // caller's label: ChartKind or TAG_SEARCH
  std::string key;  // caller's label: symbol or search text
  bool ok = false;
  String body;
};

void fetcherBegin();
bool fetcherBusy();
const std::string& fetcherKey();  // key of the request in flight (valid while busy)
// Starts a GET; false when one is already running or its result has not been taken.
bool fetcherStart(const char* host, const std::string& path, int tag, const std::string& key);
// True once per finished request, with its result.
bool fetcherTake(FetchResult& r);
// Waits until no request is running and drops its result; false on timeout.
bool fetcherWaitIdle(uint32_t timeoutMs);
