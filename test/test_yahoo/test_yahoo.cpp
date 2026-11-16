#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unity.h>
#include "yahoo.h"

void setUp() {}
void tearDown() {}

static std::string load(const char* name) {
  std::string path = __FILE__;  // .../test/test_yahoo/test_yahoo.cpp
  size_t dir = path.find_last_of("/\\");
  path = path.substr(0, path.find_last_of("/\\", dir - 1)) + "/fixtures/" + name;
  FILE* f = fopen(path.c_str(), "rb");
  TEST_ASSERT_NOT_NULL_MESSAGE(f, path.c_str());
  std::string s;
  char buf[4096];
  size_t n;
  while ((n = fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
  fclose(f);
  return s;
}

static Series series;  // large; keep off the stack

void test_chart_path() {
  TEST_ASSERT_EQUAL_STRING("/v8/finance/chart/MSFT?range=1d&interval=5m&includePrePost=true",
                           chartPath("MSFT", CHART_DAY).c_str());
  TEST_ASSERT_EQUAL_STRING("/v8/finance/chart/%5EGSPC?range=1y&interval=1d", chartPath("^GSPC", CHART_YEAR).c_str());
}

void test_quote() {
  std::string j = load("msft_1d.json");
  Quote q;
  TEST_ASSERT_TRUE(parseQuote(j.data(), j.size(), q));
  TEST_ASSERT_DOUBLE_WITHIN(1e-3, 523.88, q.price);
  TEST_ASSERT_DOUBLE_WITHIN(1e-3, 523.0, q.prevClose);
  TEST_ASSERT_DOUBLE_WITHIN(1e-3, 559.15, q.hi52);
  TEST_ASSERT_DOUBLE_WITHIN(1e-3, 349.2, q.lo52);
  TEST_ASSERT_EQUAL_INT64(1794560400, q.day.pre.start);
  TEST_ASSERT_EQUAL_INT64(1794580200, q.day.regular.start);
  TEST_ASSERT_EQUAL_INT64(1794603600, q.day.regular.end);
  TEST_ASSERT_EQUAL_INT64(1794618000, q.day.post.end);
  TEST_ASSERT_TRUE(q.hasExt);  // after-hours price
  TEST_ASSERT_DOUBLE_WITHIN(1e-3, 522.06, q.extPrice);
  TEST_ASSERT_EQUAL_STRING("USD", q.currency);
}

void test_week_series() {
  std::string j = load("msft_5d.json");
  TEST_ASSERT_TRUE(parseSeries(j.data(), j.size(), series));
  TEST_ASSERT_EQUAL(66, series.n);
  TEST_ASSERT_EQUAL_INT64(1794234600, series.t[0]);
  TEST_ASSERT_FLOAT_WITHIN(1e-3, 540.45f, series.v[0]);
  TEST_ASSERT_FLOAT_WITHIN(1e-3, 523.88f, series.v[65]);
}

void test_year_series() {
  std::string j = load("msft_1y.json");
  TEST_ASSERT_TRUE(parseSeries(j.data(), j.size(), series));
  TEST_ASSERT_EQUAL(251, series.n);
  TEST_ASSERT_FLOAT_WITHIN(1e-3, 510.18f, series.v[0]);
  TEST_ASSERT_FLOAT_WITHIN(1e-3, 523.88f, series.v[250]);
}

void test_series_skips_nulls() {
  std::string j = load("msft_5d_nulls.json");
  TEST_ASSERT_TRUE(parseSeries(j.data(), j.size(), series));
  TEST_ASSERT_EQUAL(64, series.n);
  for (size_t i = 0; i < series.n; i++) TEST_ASSERT_TRUE(series.v[i] > 500.0f);
}

void test_error_body_rejected() {
  std::string j = load("error.json");
  Quote q;
  q.price = 1.23;
  TEST_ASSERT_FALSE(parseQuote(j.data(), j.size(), q));
  TEST_ASSERT_EQUAL_DOUBLE(1.23, q.price);  // untouched
  series.n = 7;
  TEST_ASSERT_FALSE(parseSeries(j.data(), j.size(), series));
  TEST_ASSERT_EQUAL(7, series.n);
}

void test_truncated_rejected() {
  std::string j = load("msft_1y.json").substr(0, 500);
  series.n = 7;
  TEST_ASSERT_FALSE(parseSeries(j.data(), j.size(), series));
  TEST_ASSERT_EQUAL(7, series.n);
  Quote q;
  std::string d = load("msft_1d.json").substr(0, 500);
  TEST_ASSERT_FALSE(parseQuote(d.data(), d.size(), q));
}

void test_series_keeps_latest_when_over_capacity() {
  std::string ts = "[", cl = "[";
  for (int i = 0; i < 300; i++) {
    if (i) { ts += ","; cl += ","; }
    ts += std::to_string(1000000000 + i);
    cl += std::to_string(i);
  }
  std::string j = "{\"chart\":{\"result\":[{\"meta\":{},\"timestamp\":" + ts + "]," +
                  "\"indicators\":{\"quote\":[{\"close\":" + cl + "]}]}}],\"error\":null}}";
  TEST_ASSERT_TRUE(parseSeries(j.data(), j.size(), series));
  TEST_ASSERT_EQUAL(MAX_POINTS, series.n);
  TEST_ASSERT_EQUAL_FLOAT(299.0f, series.v[MAX_POINTS - 1]);
  TEST_ASSERT_EQUAL_FLOAT((float)(300 - MAX_POINTS), series.v[0]);
}

void test_currency() {
  std::string j = load("hasf_1d.json");
  Quote e;
  TEST_ASSERT_TRUE(parseQuote(j.data(), j.size(), e));
  TEST_ASSERT_EQUAL_STRING("EUR", e.currency);
  TEST_ASSERT_DOUBLE_WITHIN(1e-3, 110.75, e.price);
}

void test_search_path_encodes() {
  TEST_ASSERT_EQUAL_STRING("/v1/finance/search?q=microsoft%20corp%26x&quotesCount=6&newsCount=0&listsCount=0",
                           searchPath("microsoft corp&x").c_str());
}

void test_search_parse_and_pick() {
  std::vector<SearchHit> h;
  std::string j = load("search_hasbro.json");
  TEST_ASSERT_TRUE(parseSearch(j.data(), j.size(), h));
  TEST_ASSERT_EQUAL(5, h.size());
  TEST_ASSERT_EQUAL_STRING("HAS", h[0].symbol.c_str());
  TEST_ASSERT_EQUAL_STRING("Hasbro, Inc.", h[1].name.c_str());  // long name, not the padded short name
  TEST_ASSERT_EQUAL_STRING("FRA", h[1].exchange.c_str());
  TEST_ASSERT_EQUAL(0, pickHit("hasbro", h));
  TEST_ASSERT_EQUAL(1, pickHit("has.f", h));  // exact symbol wins, case-insensitive
  j = load("search_none.json");
  TEST_ASSERT_TRUE(parseSearch(j.data(), j.size(), h));
  TEST_ASSERT_EQUAL(0, h.size());
  TEST_ASSERT_EQUAL(-1, pickHit("zzqqxxnotreal", h));
  TEST_ASSERT_FALSE(parseSearch("{\"quotes\":[", 11, h));
}

void test_pick_skips_futures() {
  std::vector<SearchHit> h = {{"SNVDA=F", "fut", "FUTURE", "CME"}, {"NVDA", "NVIDIA", "EQUITY", "NMS"}};
  TEST_ASSERT_EQUAL(1, pickHit("nvidia", h));
  std::vector<SearchHit> f = {{"SNVDA=F", "fut", "FUTURE", "CME"}};
  TEST_ASSERT_EQUAL(-1, pickHit("nvidia", f));
  TEST_ASSERT_EQUAL(0, pickHit("snvda=f", f));  // typed exactly: honoured
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_chart_path);
  RUN_TEST(test_quote);
  RUN_TEST(test_week_series);
  RUN_TEST(test_year_series);
  RUN_TEST(test_series_skips_nulls);
  RUN_TEST(test_error_body_rejected);
  RUN_TEST(test_truncated_rejected);
  RUN_TEST(test_series_keeps_latest_when_over_capacity);
  RUN_TEST(test_currency);
  RUN_TEST(test_search_path_encodes);
  RUN_TEST(test_search_parse_and_pick);
  RUN_TEST(test_pick_skips_futures);
  return UNITY_END();
}
