#pragma once
#include <map>
#include <string>
#include <vector>
#include "stocklist.h"
#include "yahoo.h"

struct FetchResult;  // fetcher.h (device only)

struct StockData {
  Quote q;
  Series week, year;
  int64_t qAt = 0;  // epoch of the last successful quote fetch
  bool qOk = false, wOk = false, yOk = false;
  int64_t due[3] = {};  // per ChartKind; 0 = fetch now
  int fails[3] = {};
};

// Price data per Yahoo symbol, created on first use (each entry is ~6 KB, so it lands in PSRAM).
struct Store {
  std::map<std::string, StockData*> m;
};

enum : uint8_t { WANT_QUOTE = 1, WANT_WEEK = 2, WANT_YEAR = 4, WANT_ALL = 7 };
struct Want {
  std::string symbol;
  uint8_t kinds;
};

inline const StockData* storeFind(const Store& st, const std::string& symbol) {
  auto it = st.m.find(symbol);
  return it == st.m.end() ? nullptr : it->second;
}
void storeForce(Store& st, const std::vector<std::string>& symbols);
// Starts the most urgent due fetch (in the order of `wants`) on the background task. True when one started.
bool storeStartNext(Store& st, const std::vector<Want>& wants, int64_t now);
// Takes in a finished chart fetch. True when stored data changed.
bool storeApply(Store& st, const FetchResult& r, int64_t now);
// True while any wanted series is due, i.e. a requested refresh has not gone through yet.
bool storePending(const Store& st, const std::vector<Want>& wants, int64_t now);
// Drops data for symbols no longer in the list.
void storePrune(Store& st, const StockList& l);

// Yahoo symbol search, blocking up to ~25 s (setup page only, with the background task idle).
bool yahooSearch(const std::string& query, std::vector<SearchHit>& hits);
// Resolves a pending entry from search hits: the best hit, or NotFound.
void resolveWithHits(StockList& l, size_t i, const std::vector<SearchHit>& hits);
constexpr int TAG_SEARCH = 9;  // fetch tag of a background lookup (chart fetches use the ChartKind)
// Starts a background lookup of one pending entry, at most every 10 s. True when one started.
bool resolveStartNext(const StockList& l);
// Takes in a finished lookup. True when the list changed (caller saves).
bool resolveApply(StockList& l, const FetchResult& r);
