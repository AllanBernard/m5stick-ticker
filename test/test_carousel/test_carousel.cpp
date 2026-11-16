#include <unity.h>
#include "carousel.h"

void setUp() {}
void tearDown() {}

static CarouselCfg cfg(bool t, bool v) { CarouselCfg c; c.rotateStocks = t; c.rotateViews = v; return c; }

void test_nothing_rotates() {
  Carousel c;
  CarouselCfg k = cfg(false, false);
  TEST_ASSERT_EQUAL_INT64(0, carouselStepMs(k, c));
  TEST_ASSERT_FALSE(carouselTick(c, k, 3, 10000000));
  TEST_ASSERT_EQUAL(0, c.stock);
  TEST_ASSERT_EQUAL(View::Quote, c.view);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, carouselProgress(k, c, 10000000));
}

void test_stocks_only_keeps_view() {
  Carousel c;
  c.view = View::Year;
  CarouselCfg k = cfg(true, false);
  TEST_ASSERT_FALSE(carouselTick(c, k, 3, 299999));
  TEST_ASSERT_TRUE(carouselTick(c, k, 3, 300000));
  TEST_ASSERT_EQUAL(1, c.stock);
  TEST_ASSERT_EQUAL(View::Year, c.view);
  TEST_ASSERT_EQUAL_INT64(300000, c.stepStart);
  carouselTick(c, k, 3, 600000);
  carouselTick(c, k, 3, 900000);
  TEST_ASSERT_EQUAL(0, c.stock);  // wraps
}

void test_views_only_stays_on_stock() {
  Carousel c;
  c.stock = 1;
  CarouselCfg k = cfg(false, true);
  TEST_ASSERT_FALSE(carouselTick(c, k, 3, 119999));
  TEST_ASSERT_TRUE(carouselTick(c, k, 3, 120000));
  TEST_ASSERT_EQUAL(View::Week, c.view);
  carouselTick(c, k, 3, 180000);
  carouselTick(c, k, 3, 240000);
  TEST_ASSERT_EQUAL(View::Pinned, c.view);
  carouselTick(c, k, 3, 300000);
  TEST_ASSERT_EQUAL(View::Quote, c.view);
  TEST_ASSERT_EQUAL(1, c.stock);
}

void test_both_round_then_next_stock() {
  Carousel c;
  CarouselCfg k = cfg(true, true);
  int64_t t = 0;
  for (int i = 0; i < 4; i++) { t += VIEW_STEP_MS[(int)c.view]; carouselTick(c, k, 3, t); }
  TEST_ASSERT_EQUAL_INT64(300000, t);
  TEST_ASSERT_EQUAL(1, c.stock);
  TEST_ASSERT_EQUAL(View::Quote, c.view);
}

void test_blue_keeps_view_and_restarts() {
  Carousel c;
  c.view = View::Year;
  carouselNextStock(c, 3, 5000);
  TEST_ASSERT_EQUAL(1, c.stock);
  TEST_ASSERT_EQUAL(View::Year, c.view);
  TEST_ASSERT_EQUAL_INT64(5000, c.stepStart);
}

void test_side_jumps_and_restarts() {
  Carousel c;
  c.view = View::Pinned;
  carouselNextView(c, 7000);
  TEST_ASSERT_EQUAL(View::Quote, c.view);
  TEST_ASSERT_EQUAL_INT64(7000, c.stepStart);
}

void test_progress() {
  Carousel c;
  CarouselCfg k = cfg(false, true);
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 0.5f, carouselProgress(k, c, 60000));
  c.view = View::Week;
  TEST_ASSERT_FLOAT_WITHIN(1e-4, 1.0f, carouselProgress(k, c, 90000));  // clamped
}

void test_clamp_and_empty() {
  Carousel c;
  c.stock = 4;
  carouselClamp(c, 3);
  TEST_ASSERT_EQUAL(0, c.stock);
  c.stock = 2;
  carouselClamp(c, 0);
  TEST_ASSERT_EQUAL(0, c.stock);
  CarouselCfg k = cfg(true, false);
  TEST_ASSERT_FALSE(carouselTick(c, k, 0, 9999999));
  carouselNextStock(c, 0, 1);
  TEST_ASSERT_EQUAL(0, c.stock);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_nothing_rotates);
  RUN_TEST(test_stocks_only_keeps_view);
  RUN_TEST(test_views_only_stays_on_stock);
  RUN_TEST(test_both_round_then_next_stock);
  RUN_TEST(test_blue_keeps_view_and_restarts);
  RUN_TEST(test_side_jumps_and_restarts);
  RUN_TEST(test_progress);
  RUN_TEST(test_clamp_and_empty);
  return UNITY_END();
}
