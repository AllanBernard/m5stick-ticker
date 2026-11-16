#include <unity.h>
#include "stocklist.h"

void setUp() {}
void tearDown() {}

static std::string syms(const StockList& l) {
  std::string s;
  for (auto& e : l.items) s += (s.empty() ? "" : ",") + (e.symbol.empty() ? "?" + e.query : e.symbol) + (e.pinned ? "*" : "");
  return s;
}

static StockList three() {  // HAS* MSFT* NVDA*
  StockList l;
  for (const char* s : {"HAS", "MSFT", "NVDA"}) {
    stockAdd(l, s, s, "");
    stockPin(l, l.items.size() - 1);
  }
  return l;
}

static StockList five() {  // HAS* MSFT* NVDA* AAPL TSLA
  StockList l = three();
  stockAdd(l, "AAPL", "AAPL", "Apple Inc.");
  stockAdd(l, "TSLA", "TSLA", "Tesla, Inc.");
  return l;
}

void test_json_roundtrip_and_corrupt() {
  StockList l = five();
  stockAdd(l, "tesla motors x", "", "");
  stockNotFound(l, 5);
  l.carousel.rotateViews = true;
  l.tz = "Europe/Berlin";
  StockList r;
  TEST_ASSERT_TRUE(stocklistFromJson(stocklistToJson(l), r));
  TEST_ASSERT_EQUAL_STRING(syms(l).c_str(), syms(r).c_str());
  TEST_ASSERT_EQUAL(Resolve::NotFound, r.items[5].state);
  TEST_ASSERT_EQUAL_STRING("Apple Inc.", r.items[3].name.c_str());
  TEST_ASSERT_TRUE(r.carousel.rotateViews);
  TEST_ASSERT_EQUAL_STRING("Europe/Berlin", r.tz.c_str());
  TEST_ASSERT_FALSE(stocklistFromJson("{\"i\":[{", r));
  TEST_ASSERT_EQUAL(0, r.items.size());  // no preset stocks
  TEST_ASSERT_EQUAL_STRING("UTC", r.tz.c_str());
}

void test_add_rules() {
  StockList l = three();
  TEST_ASSERT_EQUAL(StockOp::Duplicate, stockAdd(l, "msft", "MSFT", "Microsoft"));
  TEST_ASSERT_EQUAL(StockOp::Invalid, stockAdd(l, "  ", "", ""));
  TEST_ASSERT_EQUAL(StockOp::Ok, stockAdd(l, " hasbro frankfurt ", "", ""));
  TEST_ASSERT_EQUAL_STRING("hasbro frankfurt", l.items[3].query.c_str());  // trimmed
  TEST_ASSERT_EQUAL(Resolve::Pending, l.items[3].state);
  TEST_ASSERT_EQUAL(StockOp::Ok, stockAdd(l, "AAPL", "AAPL", ""));
  TEST_ASSERT_EQUAL_STRING("AAPL", l.items[4].name.c_str());  // name falls back to the symbol
  while (l.items.size() < MAX_STOCKS) stockAdd(l, "S" + std::to_string(l.items.size()), "", "");
  TEST_ASSERT_EQUAL(StockOp::Full, stockAdd(l, "X", "X", "X"));
}

void test_pin_moves_to_end_of_pins_and_refuses_fourth() {
  StockList l = five();
  TEST_ASSERT_EQUAL(StockOp::PinFull, stockPin(l, 4));
  TEST_ASSERT_TRUE(stockUnpin(l, 0));  // HAS -> first of the rest
  TEST_ASSERT_EQUAL_STRING("MSFT*,NVDA*,HAS,AAPL,TSLA", syms(l).c_str());
  TEST_ASSERT_EQUAL(StockOp::Ok, stockPin(l, 4));  // TSLA -> after the pins
  TEST_ASSERT_EQUAL_STRING("MSFT*,NVDA*,TSLA*,HAS,AAPL", syms(l).c_str());
  TEST_ASSERT_EQUAL(StockOp::Ok, stockPin(l, 0));  // already pinned: no change
  TEST_ASSERT_EQUAL_STRING("MSFT*,NVDA*,TSLA*,HAS,AAPL", syms(l).c_str());
}

void test_move_within_block() {
  StockList l = five();
  TEST_ASSERT_TRUE(stockMove(l, 4, -1));
  TEST_ASSERT_EQUAL_STRING("HAS*,MSFT*,NVDA*,TSLA,AAPL", syms(l).c_str());
  TEST_ASSERT_FALSE(stockMove(l, 3, -1));  // would cross into the pins
  TEST_ASSERT_FALSE(stockMove(l, 2, +1));  // would leave the pins
  TEST_ASSERT_TRUE(stockMove(l, 0, +1));
  TEST_ASSERT_EQUAL_STRING("MSFT*,HAS*,NVDA*,TSLA,AAPL", syms(l).c_str());
  TEST_ASSERT_FALSE(stockMove(l, 4, +1));
  TEST_ASSERT_FALSE(stockMove(l, 9, -1));
}

void test_remove_and_rename() {
  StockList l = five();
  TEST_ASSERT_TRUE(stockRemove(l, 1));
  TEST_ASSERT_FALSE(stockRemove(l, 9));
  TEST_ASSERT_EQUAL_STRING("HAS*,NVDA*,AAPL,TSLA", syms(l).c_str());
  TEST_ASSERT_EQUAL(StockOp::Ok, stockRename(l, 2, "  Apple  "));
  TEST_ASSERT_EQUAL_STRING("Apple", l.items[2].name.c_str());
  TEST_ASSERT_EQUAL(StockOp::Invalid, stockRename(l, 2, " "));
  TEST_ASSERT_EQUAL(StockOp::Invalid, stockRename(l, 2, std::string(41, 'n')));
}

void test_resolve_and_duplicate_resolution() {
  StockList l = three();
  stockAdd(l, "apple", "", "");
  stockAdd(l, "hasbro", "", "");
  stockResolved(l, 3, "AAPL", "Apple Inc.");
  TEST_ASSERT_EQUAL(Resolve::Ok, l.items[3].state);
  TEST_ASSERT_EQUAL_STRING("AAPL", l.items[3].symbol.c_str());
  stockResolved(l, 4, "HAS", "Hasbro, Inc.");  // already in the list
  TEST_ASSERT_EQUAL(Resolve::NotFound, l.items[4].state);
}

void test_rotation_skips_unresolved() {
  StockList l = five();
  stockAdd(l, "pending thing", "", "");
  stockAdd(l, "gone", "", "");
  stockNotFound(l, 6);
  std::vector<int> r = stockRotation(l);
  TEST_ASSERT_EQUAL(5, r.size());
  TEST_ASSERT_EQUAL(4, r[4]);
}

void test_pinned_view_fills_to_three() {
  StockList l = five();
  std::vector<int> v = stockPinnedView(l);
  TEST_ASSERT_EQUAL(3, v.size());
  TEST_ASSERT_EQUAL(0, v[0]);
  stockUnpin(l, 0);  // MSFT* NVDA* HAS AAPL TSLA
  stockUnpin(l, 0);  // NVDA* MSFT HAS AAPL TSLA
  v = stockPinnedView(l);
  TEST_ASSERT_EQUAL(3, v.size());
  TEST_ASSERT_EQUAL_STRING("NVDA", l.items[v[0]].symbol.c_str());
  TEST_ASSERT_EQUAL_STRING("MSFT", l.items[v[1]].symbol.c_str());
  TEST_ASSERT_EQUAL_STRING("HAS", l.items[v[2]].symbol.c_str());
  StockList one;
  stockAdd(one, "x", "", "");  // pending only
  TEST_ASSERT_EQUAL(0, stockPinnedView(one).size());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_json_roundtrip_and_corrupt);
  RUN_TEST(test_add_rules);
  RUN_TEST(test_pin_moves_to_end_of_pins_and_refuses_fourth);
  RUN_TEST(test_move_within_block);
  RUN_TEST(test_remove_and_rename);
  RUN_TEST(test_resolve_and_duplicate_resolution);
  RUN_TEST(test_rotation_skips_unresolved);
  RUN_TEST(test_pinned_view_fills_to_three);
  return UNITY_END();
}
