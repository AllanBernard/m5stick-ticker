#pragma once
#include <stddef.h>
#include <stdint.h>

// Pure logic, no Arduino dependencies: unit-tested on the PC.

enum class Session { Unknown, Closed, Pre, Open, Post };

struct Period {
  int64_t start = 0, end = 0;  // epoch seconds, start inclusive, end exclusive
};

struct TradingDay {
  Period pre, regular, post;
};

enum ChartKind { CHART_DAY = 0, CHART_WEEK = 1, CHART_YEAR = 2 };

struct Range {
  double lo, hi;
};

bool timeValid(int64_t now);
bool inPeriod(const Period& p, int64_t t);
Session sessionAt(const TradingDay& d, int64_t now);
int changeSign(double price, double ref);
double changePct(double price, double ref);
bool isStale(int64_t updated, int64_t now, int64_t maxAge);
Range rangeOf(const float* v, size_t n);
int scaleY(double v, Range r, int top, int height);
double positionInRange(double v, Range r);
const char* sessionLabel(Session s);
// When to fetch a series again. Success: its refresh interval, for the quote no later than the next session
// start. Failure: the backoff for `fails` failures in a row. Updates `fails`.
int64_t nextFetch(int kind, bool ok, int& fails, const TradingDay& d, int64_t now);
