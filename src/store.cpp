#include "store.h"
#include "fetcher.h"
#include "net.h"

static const char* HOST = "query1.finance.yahoo.com";

static StockData& storeGet(Store& st, const std::string& symbol) {
  StockData*& p = st.m[symbol];
  if (!p) p = new StockData();
  return *p;
}

void storeForce(Store& st, const std::vector<std::string>& symbols) {
  for (const std::string& s : symbols) {
    StockData& d = storeGet(st, s);
    for (int k = 0; k < 3; k++) d.due[k] = 0;
  }
}

void storePrune(Store& st, const StockList& l) {
  for (auto it = st.m.begin(); it != st.m.end();) {
    bool keep = false;
    for (const StockEntry& e : l.items) keep |= e.symbol == it->first;
    if (keep) { ++it; continue; }
    delete it->second;
    it = st.m.erase(it);
  }
}

bool storeStartNext(Store& st, const std::vector<Want>& wants, int64_t now) {
  if (fetcherBusy()) return false;
  for (const Want& w : wants) {
    StockData& d = storeGet(st, w.symbol);
    for (int k = 0; k < 3; k++)
      if ((w.kinds & (1 << k)) && d.due[k] <= now) return fetcherStart(HOST, chartPath(w.symbol, k), k, w.symbol);
  }
  return false;
}

static bool parse(StockData& d, int kind, const String& body, int64_t now) {
  const char* j = body.c_str();
  size_t n = body.length();
  switch (kind) {
    case CHART_DAY:
      if (!parseQuote(j, n, d.q)) return false;
      d.qAt = now;
      return d.qOk = true;
    case CHART_WEEK:
      if (!parseSeries(j, n, d.week)) return false;
      return d.wOk = true;
    default:
      if (!parseSeries(j, n, d.year)) return false;
      return d.yOk = true;
  }
}

bool storeApply(Store& st, const FetchResult& r, int64_t now) {
  auto it = st.m.find(r.key);
  if (it == st.m.end() || r.tag < CHART_DAY || r.tag > CHART_YEAR) return false;  // removed meanwhile
  StockData& d = *it->second;
  bool ok = r.ok && parse(d, r.tag, r.body, now);
  if (!ok) Serial.printf("fetch %s kind %d failed (%d)\n", r.key.c_str(), r.tag, d.fails[r.tag] + 1);
  d.due[r.tag] = nextFetch(r.tag, ok, d.fails[r.tag], d.q.day, now);
  return ok;
}

bool storePending(const Store& st, const std::vector<Want>& wants, int64_t now) {
  for (const Want& w : wants) {
    const StockData* d = storeFind(st, w.symbol);
    if (!d) return true;
    for (int k = 0; k < 3; k++)
      if ((w.kinds & (1 << k)) && d->due[k] <= now) return true;
  }
  return false;
}

bool yahooSearch(const std::string& query, std::vector<SearchHit>& hits) {
  String body;
  if (!httpsGet(HOST, searchPath(query).c_str(), body)) return false;
  return parseSearch(body.c_str(), body.length(), hits);
}

void resolveWithHits(StockList& l, size_t i, const std::vector<SearchHit>& hits) {
  int k = pickHit(l.items[i].query, hits);
  if (k < 0) stockNotFound(l, i);
  else stockResolved(l, i, hits[k].symbol, hits[k].name);
}

bool resolveStartNext(const StockList& l) {
  static uint32_t last = 0;
  if ((last && millis() - last < 10000) || fetcherBusy()) return false;
  for (const StockEntry& e : l.items) {
    if (e.state != Resolve::Pending) continue;
    last = millis();
    return fetcherStart(HOST, searchPath(e.query), TAG_SEARCH, e.query);
  }
  return false;
}

bool resolveApply(StockList& l, const FetchResult& r) {
  std::vector<SearchHit> hits;
  if (r.tag != TAG_SEARCH || !r.ok || !parseSearch(r.body.c_str(), r.body.length(), hits)) return false;
  for (size_t i = 0; i < l.items.size(); i++) {
    if (l.items[i].state != Resolve::Pending || l.items[i].query != r.key) continue;
    resolveWithHits(l, i, hits);
    Serial.printf("lookup '%s' -> %s\n", r.key.c_str(),
                  l.items[i].state == Resolve::Ok ? l.items[i].symbol.c_str() : "not found");
    return true;
  }
  return false;  // edited or removed meanwhile; a failed lookup stays pending
}
