#include "market.h"
#include "config.h"
#include <initializer_list>

static const int64_t VALID_AFTER = 1704067200;  // 2024-01-01: anything earlier means NTP has not run

bool inPeriod(const Period& p, int64_t t) { return p.end > p.start && t >= p.start && t < p.end; }

bool timeValid(int64_t now) { return now > VALID_AFTER; }

Session sessionAt(const TradingDay& d, int64_t now) {
  if (!timeValid(now) || d.regular.end <= d.regular.start) return Session::Unknown;
  if (inPeriod(d.regular, now)) return Session::Open;
  if (inPeriod(d.pre, now)) return Session::Pre;
  if (inPeriod(d.post, now)) return Session::Post;
  return Session::Closed;
}

int changeSign(double price, double ref) {
  double diff = price - ref;
  if (diff > -0.005 && diff < 0.005) return 0;
  return diff > 0 ? 1 : -1;
}

double changePct(double price, double ref) { return ref > 0 ? (price - ref) / ref * 100.0 : 0.0; }

bool isStale(int64_t updated, int64_t now, int64_t maxAge) {
  if (!timeValid(now)) return false;
  return updated <= 0 || now - updated > maxAge;
}

Range rangeOf(const float* v, size_t n) {
  if (n == 0) return {0, 0};
  Range r{v[0], v[0]};
  for (size_t i = 1; i < n; i++) {
    if (v[i] < r.lo) r.lo = v[i];
    if (v[i] > r.hi) r.hi = v[i];
  }
  return r;
}

int scaleY(double v, Range r, int top, int height) {
  int bottom = top + height - 1;
  double span = r.hi - r.lo;
  if (span <= 0) return top + height / 2 - 1;
  double f = (v - r.lo) / span;
  if (f < 0) f = 0;
  if (f > 1) f = 1;
  return bottom - (int)(f * (height - 1) + 0.5);
}

double positionInRange(double v, Range r) {
  double span = r.hi - r.lo;
  if (span <= 0) return 0.5;
  double f = (v - r.lo) / span;
  return f < 0 ? 0 : (f > 1 ? 1 : f);
}

const char* sessionLabel(Session s) {
  switch (s) {
    case Session::Open: return "OPEN";
    case Session::Pre: return "PRE";
    case Session::Post: return "AFTER";
    case Session::Closed: return "CLOSED";
    default: return "--";
  }
}

int64_t nextFetch(int kind, bool ok, int& fails, const TradingDay& d, int64_t now) {
  if (!ok) {
    int64_t wait = BACKOFF_S[fails];
    if (fails < MAX_FAILS) fails++;
    return now + wait;
  }
  fails = 0;
  if (kind == CHART_WEEK) return now + WEEK_S;
  if (kind == CHART_YEAR) return now + YEAR_S;
  Session s = sessionAt(d, now);
  int64_t next = now + (s == Session::Pre || s == Session::Open || s == Session::Post ? QUOTE_OPEN_S : QUOTE_CLOSED_S);
  for (const Period* p : {&d.pre, &d.regular, &d.post})
    if (p->start > now && p->start < next) next = p->start;
  return next;
}
