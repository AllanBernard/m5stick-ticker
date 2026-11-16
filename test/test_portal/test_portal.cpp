#include <unity.h>
#include "portal_html.h"

void setUp() {}
void tearDown() {}

static bool has(const std::string& h, const std::string& s) { return h.find(s) != std::string::npos; }
static int count(const std::string& h, const std::string& s) {
  int n = 0;
  for (size_t p = h.find(s); p != std::string::npos; p = h.find(s, p + 1)) n++;
  return n;
}
static bool on(const std::string& h, const char* name) {
  return has(h, std::string("name=\"") + name + "\" value=\"1\" checked");
}

static StockList three() {  // HAS* MSFT* NVDA*
  StockList l;
  stockAdd(l, "HAS", "HAS", "Hasbro Inc");
  stockAdd(l, "MSFT", "MSFT", "Microsoft Corporation");
  stockAdd(l, "NVDA", "NVDA", "NVIDIA Corp");
  for (size_t i = 0; i < 3; i++) stockPin(l, i);
  return l;
}

void test_escape() {
  TEST_ASSERT_EQUAL_STRING("&lt;b&gt;&amp;&quot;&#39;x", htmlEscape("<b>&\"'x").c_str());
  TEST_ASSERT_EQUAL_STRING("Caf\xc3\xa9", htmlEscape("Caf\xc3\xa9").c_str());
}

void test_home_status() {
  NetList n;
  StockList s = three();
  std::string h = renderHomePage(n, s, true, "Home<x>");
  TEST_ASSERT_TRUE(has(h, "Home&lt;x&gt;"));
  TEST_ASSERT_TRUE(has(h, "3 stocks, 3 pinned"));
  TEST_ASSERT_TRUE(has(renderHomePage(n, s, false, ""), "Offline"));
}

void test_wifi_lists_networks_without_passwords() {
  NetList l;
  netlistUpsert(l, "Home", "supersecret1");
  netlistUpsert(l, "<script>x</script>", "supersecret2");
  std::string h = renderWifiPage(l, {{"\"><img src=x onerror=alert(1)>", -40, true}}, "<i>msg</i>");
  TEST_ASSERT_TRUE(has(h, ">Home<"));
  TEST_ASSERT_FALSE(has(h, "supersecret"));
  TEST_ASSERT_FALSE(has(h, "<script>x"));
  TEST_ASSERT_FALSE(has(h, "<img src=x"));
  TEST_ASSERT_FALSE(has(h, "<i>msg"));
}

void test_wifi_scan_sorted_deduped() {
  std::vector<ScanEntry> scan = {{"Weak", -80, false}, {"Strong", -40, true}, {"Weak", -60, false}, {"", -20, true}};
  std::string h = renderWifiPage(NetList(), scan, "");
  size_t s = h.find(">Strong ("), w = h.find(">Weak (");
  TEST_ASSERT_TRUE(s != std::string::npos && w != std::string::npos && s < w);
  TEST_ASSERT_TRUE(has(h, "Weak (-60 dBm)"));
  TEST_ASSERT_FALSE(has(h, "Weak (-80"));
  TEST_ASSERT_EQUAL(1, count(h, "<option value=\"\""));  // the placeholder only; the hidden network is dropped
}

void test_wifi_open_switch() {
  NetList l;
  TEST_ASSERT_FALSE(on(renderWifiPage(l, {}, ""), "open"));
  l.allowOpen = true;
  TEST_ASSERT_TRUE(on(renderWifiPage(l, {}, ""), "open"));
}

void test_stocks_rows() {
  StockList l = three();
  stockAdd(l, "AAPL", "AAPL", "Apple Inc.");
  stockAdd(l, "tesla", "", "");
  stockAdd(l, "nonsense", "", "");
  stockNotFound(l, 5);
  std::string h = renderStocksPage(l, true, "", {}, false, "");
  TEST_ASSERT_TRUE(has(h, "Pinned 3 of 3"));
  TEST_ASSERT_TRUE(has(h, "Looking up"));
  TEST_ASSERT_TRUE(has(h, "Not found"));
  TEST_ASSERT_EQUAL(0, count(h, "action=\"/stocks/pin\""));  // all pins taken
  TEST_ASSERT_TRUE(has(h, "name=\"k\" value=\"AAPL\""));     // row keys guard against a stale page
  TEST_ASSERT_TRUE(has(h, "name=\"k\" value=\"q:tesla\""));
  stockUnpin(l, 0);
  h = renderStocksPage(l, true, "", {}, false, "");
  TEST_ASSERT_EQUAL(2, count(h, "action=\"/stocks/pin\""));  // HAS, AAPL: resolved and unpinned
}

void test_stocks_search_results() {
  StockList l = three();
  std::vector<SearchHit> hits = {{"HAS", "Hasbro, Inc.", "EQUITY", "NMS"}, {"X<y>", "<b>Evil</b>", "EQUITY", "FRA"}};
  std::string h = renderStocksPage(l, true, "has<bro>", hits, true, "");
  TEST_ASSERT_TRUE(has(h, "has&lt;bro&gt;"));
  TEST_ASSERT_FALSE(has(h, "<b>Evil"));
  TEST_ASSERT_TRUE(has(h, "In the list"));  // HAS is already there
  TEST_ASSERT_EQUAL(1, count(h, "name=\"s\" value=\"X&lt;y&gt;\""));
  TEST_ASSERT_TRUE(has(renderStocksPage(l, true, "zzqq", {}, true, ""), "No matches"));
}

void test_stocks_offline_adds_without_search() {
  std::string h = renderStocksPage(three(), false, "", {}, false, "");
  TEST_ASSERT_TRUE(has(h, "action=\"/stocks/add\""));
  TEST_ASSERT_FALSE(has(h, "action=\"/stocks\" method=\"get\""));
}

void test_display_settings() {
  CarouselCfg c;
  std::string h = renderDisplayPage(c, "Europe/Berlin", "");
  TEST_ASSERT_TRUE(on(h, "rt"));
  TEST_ASSERT_FALSE(on(h, "rv"));
  TEST_ASSERT_TRUE(has(h, "<option selected>Europe/Berlin</option>"));
  c.rotateStocks = false;
  c.rotateViews = true;
  h = renderDisplayPage(c, "UTC", "");
  TEST_ASSERT_FALSE(on(h, "rt"));
  TEST_ASSERT_TRUE(on(h, "rv"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_escape);
  RUN_TEST(test_home_status);
  RUN_TEST(test_wifi_lists_networks_without_passwords);
  RUN_TEST(test_wifi_scan_sorted_deduped);
  RUN_TEST(test_wifi_open_switch);
  RUN_TEST(test_stocks_rows);
  RUN_TEST(test_stocks_search_results);
  RUN_TEST(test_stocks_offline_adds_without_search);
  RUN_TEST(test_display_settings);
  return UNITY_END();
}
