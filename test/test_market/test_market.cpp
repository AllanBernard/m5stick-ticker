#include <unity.h>
#include "config.h"
#include "market.h"

void setUp() {}
void tearDown() {}

// MSFT fixture, Fri 2026-11-13
static TradingDay day() {
  TradingDay d;
  d.pre = {1794560400, 1794580200};
  d.regular = {1794580200, 1794603600};
  d.post = {1794603600, 1794618000};
  return d;
}

void test_session_boundaries() {
  TradingDay d = day();
  TEST_ASSERT_EQUAL(Session::Closed, sessionAt(d, 1794560399));
  TEST_ASSERT_EQUAL(Session::Pre, sessionAt(d, 1794560400));
  TEST_ASSERT_EQUAL(Session::Open, sessionAt(d, 1794580200));
  TEST_ASSERT_EQUAL(Session::Open, sessionAt(d, 1794603599));
  TEST_ASSERT_EQUAL(Session::Post, sessionAt(d, 1794603600));
  TEST_ASSERT_EQUAL(Session::Closed, sessionAt(d, 1794618000));
  // weekend: two days later, periods still Friday's
  TEST_ASSERT_EQUAL(Session::Closed, sessionAt(d, 1794780000));
}

void test_session_unknown_without_clock_or_data() {
  TEST_ASSERT_EQUAL(Session::Unknown, sessionAt(day(), 100));
  TEST_ASSERT_EQUAL(Session::Unknown, sessionAt(TradingDay{}, 1794600000));
}

void test_change() {
  TEST_ASSERT_EQUAL(1, changeSign(523.88, 523.0));
  TEST_ASSERT_EQUAL(-1, changeSign(522.0, 523.0));
  TEST_ASSERT_EQUAL(0, changeSign(523.001, 523.0));
  TEST_ASSERT_DOUBLE_WITHIN(1e-6, 0.168260, changePct(523.88, 523.0));
  TEST_ASSERT_EQUAL_DOUBLE(0.0, changePct(10.0, 0.0));
}

void test_stale() {
  TEST_ASSERT_FALSE(isStale(1794600000, 1794600000 + 599, 600));
  TEST_ASSERT_TRUE(isStale(1794600000, 1794600000 + 601, 600));
  TEST_ASSERT_TRUE(isStale(0, 1794600000, 600));       // never updated
  TEST_ASSERT_FALSE(isStale(1794600000, 500, 600));    // clock not set
}

void test_range() {
  float v[] = {3, 1, 4, 1.5f, 9, 2};
  Range r = rangeOf(v, 6);
  TEST_ASSERT_EQUAL_DOUBLE(1.0, r.lo);
  TEST_ASSERT_EQUAL_DOUBLE(9.0, r.hi);
  Range e = rangeOf(v, 0);
  TEST_ASSERT_EQUAL_DOUBLE(0.0, e.lo);
  TEST_ASSERT_EQUAL_DOUBLE(0.0, e.hi);
}

void test_scale_y() {
  Range r{10, 20};
  TEST_ASSERT_EQUAL(30, scaleY(20, r, 30, 50));        // hi -> top
  TEST_ASSERT_EQUAL(79, scaleY(10, r, 30, 50));        // lo -> bottom row
  TEST_ASSERT_EQUAL(30, scaleY(25, r, 30, 50));        // clamp above
  TEST_ASSERT_EQUAL(79, scaleY(5, r, 30, 50));         // clamp below
  Range flat{15, 15};
  TEST_ASSERT_EQUAL(54, scaleY(15, flat, 30, 50));     // middle, no div by zero
}

void test_position() {
  Range r{100, 200};
  TEST_ASSERT_EQUAL_DOUBLE(0.25, positionInRange(125, r));
  TEST_ASSERT_EQUAL_DOUBLE(0.0, positionInRange(50, r));
  TEST_ASSERT_EQUAL_DOUBLE(1.0, positionInRange(250, r));
  TEST_ASSERT_EQUAL_DOUBLE(0.5, positionInRange(7, Range{7, 7}));
}

void test_next_fetch_intervals() {
  TradingDay d = day();
  int fails = 2;
  TEST_ASSERT_EQUAL_INT64(1794590000 + QUOTE_OPEN_S, nextFetch(CHART_DAY, true, fails, d, 1794590000));
  TEST_ASSERT_EQUAL(0, fails);  // a success resets the backoff
  TEST_ASSERT_EQUAL_INT64(1794780000 + QUOTE_CLOSED_S, nextFetch(CHART_DAY, true, fails, d, 1794780000));
  TEST_ASSERT_EQUAL_INT64(1794780000 + YEAR_S, nextFetch(CHART_YEAR, true, fails, d, 1794780000));
  // closed, 5 min before the pre-market opens: the next fetch is at the bell, not 15 min later
  TEST_ASSERT_EQUAL_INT64(1794560400, nextFetch(CHART_DAY, true, fails, d, 1794560100));
}

void test_next_fetch_backoff() {
  TradingDay d = day();
  int fails = 0;
  int64_t waits[] = {30, 60, 120, 300, 300};
  for (int64_t w : waits) TEST_ASSERT_EQUAL_INT64(1000 + w, nextFetch(CHART_WEEK, false, fails, d, 1000));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_session_boundaries);
  RUN_TEST(test_session_unknown_without_clock_or_data);
  RUN_TEST(test_change);
  RUN_TEST(test_stale);
  RUN_TEST(test_range);
  RUN_TEST(test_scale_y);
  RUN_TEST(test_position);
  RUN_TEST(test_next_fetch_intervals);
  RUN_TEST(test_next_fetch_backoff);
  return UNITY_END();
}
