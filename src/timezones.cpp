#include "timezones.h"

#define US_DST ",M3.2.0,M11.1.0"
#define EU_DST ",M3.5.0,M10.5.0/3"

// West to east.
const TimeZone TIME_ZONES[] = {
    {"Pacific/Honolulu", "HST10"},
    {"America/Anchorage", "AKST9AKDT" US_DST},
    {"America/Los_Angeles", "PST8PDT" US_DST},
    {"America/Vancouver", "PST8PDT" US_DST},
    {"America/Phoenix", "MST7"},
    {"America/Denver", "MST7MDT" US_DST},
    {"America/Chicago", "CST6CDT" US_DST},
    {"America/Mexico_City", "CST6"},
    {"America/New_York", "EST5EDT" US_DST},
    {"America/Toronto", "EST5EDT" US_DST},
    {"America/Sao_Paulo", "<-03>3"},
    {"UTC", "UTC0"},
    {"Europe/London", "GMT0BST,M3.5.0/1,M10.5.0"},
    {"Europe/Dublin", "GMT0IST,M3.5.0/1,M10.5.0"},
    {"Europe/Lisbon", "WET0WEST,M3.5.0/1,M10.5.0"},
    {"Europe/Amsterdam", "CET-1CEST" EU_DST},
    {"Europe/Berlin", "CET-1CEST" EU_DST},
    {"Europe/Copenhagen", "CET-1CEST" EU_DST},
    {"Europe/Madrid", "CET-1CEST" EU_DST},
    {"Europe/Oslo", "CET-1CEST" EU_DST},
    {"Europe/Paris", "CET-1CEST" EU_DST},
    {"Europe/Prague", "CET-1CEST" EU_DST},
    {"Europe/Rome", "CET-1CEST" EU_DST},
    {"Europe/Stockholm", "CET-1CEST" EU_DST},
    {"Europe/Vienna", "CET-1CEST" EU_DST},
    {"Europe/Warsaw", "CET-1CEST" EU_DST},
    {"Europe/Zurich", "CET-1CEST" EU_DST},
    {"Africa/Johannesburg", "SAST-2"},
    {"Europe/Athens", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Europe/Helsinki", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Europe/Kyiv", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Europe/Riga", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Europe/Tallinn", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Europe/Vilnius", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Europe/Istanbul", "<+03>-3"},
    {"Europe/Moscow", "MSK-3"},
    {"Asia/Dubai", "<+04>-4"},
    {"Asia/Kolkata", "IST-5:30"},
    {"Asia/Singapore", "<+08>-8"},
    {"Asia/Hong_Kong", "HKT-8"},
    {"Asia/Shanghai", "CST-8"},
    {"Asia/Tokyo", "JST-9"},
    {"Asia/Seoul", "KST-9"},
    {"Australia/Brisbane", "AEST-10"},
    {"Australia/Melbourne", "AEST-10AEDT,M10.1.0,M4.1.0/3"},
    {"Australia/Sydney", "AEST-10AEDT,M10.1.0,M4.1.0/3"},
    {"Pacific/Auckland", "NZST-12NZDT,M9.5.0,M4.1.0/3"},
};
const size_t NUM_TIME_ZONES = sizeof(TIME_ZONES) / sizeof(TIME_ZONES[0]);

const char* tzPosix(const std::string& name) {
  for (const TimeZone& z : TIME_ZONES)
    if (name == z.name) return z.posix;
  return nullptr;
}
