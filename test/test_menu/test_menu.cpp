#include <unity.h>
#include "menu.h"

void setUp() {}
void tearDown() {}

void test_open_starts_on_first_row() {
  Menu m;
  m.sel = 3;
  menuOpen(m, 100);
  TEST_ASSERT_TRUE(m.open);
  TEST_ASSERT_EQUAL(0, m.sel);
  TEST_ASSERT_EQUAL_INT64(100, m.lastInput);
}

void test_next_wraps() {
  Menu m;
  menuOpen(m, 0);
  for (int i = 0; i < 3; i++) menuNext(m, 10 + i);
  TEST_ASSERT_EQUAL((int)MenuItem::Close, m.sel);
  menuNext(m, 20);
  TEST_ASSERT_EQUAL(0, m.sel);
  TEST_ASSERT_EQUAL_INT64(20, m.lastInput);
}

void test_toggles_flip_and_stay_open() {
  Menu m;
  CarouselCfg c;  // stocks on, views off
  menuOpen(m, 0);
  menuNext(m, 1);
  TEST_ASSERT_EQUAL(MenuAction::Changed, menuSelect(m, c, 2));
  TEST_ASSERT_FALSE(c.rotateStocks);
  TEST_ASSERT_TRUE(m.open);
  menuNext(m, 3);
  TEST_ASSERT_EQUAL(MenuAction::Changed, menuSelect(m, c, 4));
  TEST_ASSERT_TRUE(c.rotateViews);
  TEST_ASSERT_EQUAL(MenuAction::Changed, menuSelect(m, c, 5));
  TEST_ASSERT_FALSE(c.rotateViews);
  TEST_ASSERT_EQUAL_INT64(5, m.lastInput);
}

void test_phone_setup_and_close_close_the_menu() {
  Menu m;
  CarouselCfg c;
  menuOpen(m, 0);
  TEST_ASSERT_EQUAL(MenuAction::StartPhoneSetup, menuSelect(m, c, 1));
  TEST_ASSERT_FALSE(m.open);
  menuOpen(m, 2);
  for (int i = 0; i < 3; i++) menuNext(m, 3);
  TEST_ASSERT_EQUAL(MenuAction::Closed, menuSelect(m, c, 4));
  TEST_ASSERT_FALSE(m.open);
  TEST_ASSERT_TRUE(c.rotateStocks);  // Close changes nothing
  TEST_ASSERT_FALSE(c.rotateViews);
}

void test_idle_close() {
  Menu m;
  menuOpen(m, 1000);
  TEST_ASSERT_FALSE(menuIdleClose(m, 1000 + MENU_IDLE_MS - 1));
  TEST_ASSERT_TRUE(menuIdleClose(m, 1000 + MENU_IDLE_MS));
  TEST_ASSERT_FALSE(m.open);
  TEST_ASSERT_FALSE(menuIdleClose(m, 999999));  // already closed
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_open_starts_on_first_row);
  RUN_TEST(test_next_wraps);
  RUN_TEST(test_toggles_flip_and_stay_open);
  RUN_TEST(test_phone_setup_and_close_close_the_menu);
  RUN_TEST(test_idle_close);
  return UNITY_END();
}
