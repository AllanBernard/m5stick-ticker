#pragma once
#include <stdint.h>

#define FW_VERSION "1.0.1"

// Refresh intervals, in seconds.
constexpr int64_t QUOTE_OPEN_S = 60;  // while a pre, regular or post session is open
constexpr int64_t QUOTE_CLOSED_S = 15 * 60;
constexpr int64_t WEEK_S = 30 * 60;
constexpr int64_t YEAR_S = 6 * 3600;
constexpr int64_t STALE_S = 10 * 60;
constexpr int64_t BACKOFF_S[] = {30, 60, 120, 300};  // after 1, 2, 3, 4+ failures in a row
constexpr int MAX_FAILS = sizeof BACKOFF_S / sizeof BACKOFF_S[0] - 1;

constexpr const char* NTP_SERVER = "pool.ntp.org";
constexpr const char* SETUP_AP = "Ticker-Setup";
