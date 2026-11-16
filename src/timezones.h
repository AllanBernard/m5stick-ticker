#pragma once
#include <stddef.h>
#include <string>

// The time zones offered on the setup page. Stored by IANA name; the device clock needs the POSIX rule.
struct TimeZone {
  const char* name;
  const char* posix;
};

extern const TimeZone TIME_ZONES[];
extern const size_t NUM_TIME_ZONES;

const char* tzPosix(const std::string& name);  // nullptr when not in the table
