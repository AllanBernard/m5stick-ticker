#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>
#include "market.h"

// Yahoo Finance chart (v8) and search (v1): request paths and response parsing. No Arduino dependencies.

constexpr size_t MAX_POINTS = 260;

struct Series {
  int64_t t[MAX_POINTS];
  float v[MAX_POINTS];
  size_t n = 0;
};

struct Quote {
  double price = 0, prevClose = 0;
  double extPrice = 0;  // latest pre/post-market price after the last regular trade
  bool hasExt = false;
  double hi52 = 0, lo52 = 0;
  char currency[8] = "USD";
  TradingDay day;
};

std::string chartPath(const std::string& symbol, int kind);  // kind: ChartKind

bool parseQuote(const char* json, size_t len, Quote& q);    // CHART_DAY response
bool parseSeries(const char* json, size_t len, Series& s);  // CHART_WEEK or CHART_YEAR, nulls skipped

struct SearchHit {
  std::string symbol, name, type, exchange;
};

std::string searchPath(const std::string& query);
bool parseSearch(const char* json, size_t len, std::vector<SearchHit>& hits);
// Best hit for a typed query: exact symbol match (case-insensitive), else the first EQUITY or ETF; -1: none.
int pickHit(const std::string& query, const std::vector<SearchHit>& hits);
