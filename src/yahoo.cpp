#include "yahoo.h"
#include <ctype.h>
#include <stdio.h>
#include <string>
#include <ArduinoJson.h>

static std::string urlEncode(const std::string& s) {
  static const char* hex = "0123456789ABCDEF";
  std::string o;
  for (unsigned char c : s) {
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o += (char)c;
    else { o += '%'; o += hex[c >> 4]; o += hex[c & 15]; }
  }
  return o;
}

std::string chartPath(const std::string& symbol, int kind) {
  static const char* q[] = {
      "range=1d&interval=5m&includePrePost=true",
      "range=5d&interval=30m",
      "range=1y&interval=1d",
  };
  return "/v8/finance/chart/" + urlEncode(symbol) + "?" + q[kind];
}

// Keeps only what the views use; a 1y response shrinks from ~28 KB to timestamps and closes.
static bool parse(const char* json, size_t len, JsonDocument& doc, JsonObject& result) {
  JsonDocument filter;
  JsonObject r = filter["chart"]["result"].add<JsonObject>();
  JsonObject m = r["meta"].to<JsonObject>();
  m["currency"] = true;
  for (const char* k : {"regularMarketPrice", "chartPreviousClose", "previousClose", "fiftyTwoWeekHigh",
                        "fiftyTwoWeekLow"})
    m[k] = true;
  m["currentTradingPeriod"] = true;
  r["timestamp"] = true;
  r["indicators"]["quote"].add<JsonObject>()["close"] = true;

  DeserializationError err = deserializeJson(doc, json, len, DeserializationOption::Filter(filter));
  if (err) return false;
  result = doc["chart"]["result"][0];
  if (result.isNull()) return false;
  return result["timestamp"].is<JsonArray>() && result["indicators"]["quote"][0]["close"].is<JsonArray>();
}

static Period period(JsonObjectConst p) { return Period{p["start"] | (int64_t)0, p["end"] | (int64_t)0}; }

bool parseQuote(const char* json, size_t len, Quote& q) {
  JsonDocument doc;
  JsonObject r;
  if (!parse(json, len, doc, r)) return false;
  JsonObject m = r["meta"];
  if (!m["regularMarketPrice"].is<double>()) return false;

  Quote out;
  out.price = m["regularMarketPrice"];
  out.prevClose = m["previousClose"].is<double>() ? m["previousClose"].as<double>()
                                                    : m["chartPreviousClose"] | 0.0;
  out.hi52 = m["fiftyTwoWeekHigh"] | 0.0;
  out.lo52 = m["fiftyTwoWeekLow"] | 0.0;
  const char* cur = m["currency"] | "USD";
  snprintf(out.currency, sizeof out.currency, "%s", cur);
  JsonObject ctp = m["currentTradingPeriod"];
  out.day.pre = period(ctp["pre"]);
  out.day.regular = period(ctp["regular"]);
  out.day.post = period(ctp["post"]);

  // Latest extended-hours close that is newer than the last regular-session trade.
  JsonArray ts = r["timestamp"];
  JsonArray cl = r["indicators"]["quote"][0]["close"];
  size_t n = ts.size() < cl.size() ? ts.size() : cl.size();
  int64_t lastRegular = 0, lastExtT = 0;
  double lastExt = 0;
  for (size_t i = 0; i < n; i++) {
    if (!cl[i].is<double>()) continue;
    int64_t t = ts[i];
    if (inPeriod(out.day.regular, t)) lastRegular = t;
    else if (inPeriod(out.day.pre, t) || inPeriod(out.day.post, t)) { lastExtT = t; lastExt = cl[i]; }
  }
  if (lastExtT > lastRegular) { out.hasExt = true; out.extPrice = lastExt; }

  q = out;
  return true;
}

bool parseSeries(const char* json, size_t len, Series& s) {
  JsonDocument doc;
  JsonObject r;
  if (!parse(json, len, doc, r)) return false;
  JsonArray ts = r["timestamp"];
  JsonArray cl = r["indicators"]["quote"][0]["close"];
  size_t n = ts.size() < cl.size() ? ts.size() : cl.size();

  size_t valid = 0;
  for (size_t i = 0; i < n; i++) if (cl[i].is<double>()) valid++;
  if (valid == 0) return false;
  size_t skip = valid > MAX_POINTS ? valid - MAX_POINTS : 0;  // keep the most recent points

  size_t k = 0;
  for (size_t i = 0; i < n; i++) {
    if (!cl[i].is<double>()) continue;
    if (skip) { skip--; continue; }
    s.t[k] = ts[i];
    s.v[k] = cl[i];
    k++;
  }
  s.n = k;
  return true;
}

std::string searchPath(const std::string& query) {
  return "/v1/finance/search?q=" + urlEncode(query) + "&quotesCount=6&newsCount=0&listsCount=0";
}

static std::string squeeze(const char* s) {  // Yahoo pads short names with runs of spaces
  std::string o;
  for (; *s; s++) {
    if (*s == ' ' && (o.empty() || o.back() == ' ')) continue;
    o += *s;
  }
  while (!o.empty() && o.back() == ' ') o.pop_back();
  return o;
}

bool parseSearch(const char* json, size_t len, std::vector<SearchHit>& hits) {
  JsonDocument filter;
  JsonObject q = filter["quotes"].add<JsonObject>();
  for (const char* k : {"symbol", "shortname", "longname", "quoteType", "exchange"}) q[k] = true;
  JsonDocument doc;
  if (deserializeJson(doc, json, len, DeserializationOption::Filter(filter))) return false;
  if (!doc.is<JsonObject>()) return false;
  std::vector<SearchHit> out;
  for (JsonObject o : doc["quotes"].as<JsonArray>()) {
    const char* sym = o["symbol"] | "";
    if (!*sym) continue;
    const char* ln = o["longname"] | "";
    std::string name = squeeze(*ln ? ln : (o["shortname"] | sym));
    out.push_back({sym, name, o["quoteType"] | "", o["exchange"] | ""});
  }
  hits = out;
  return true;
}

static bool sameIgnoreCase(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); i++)
    if (toupper((unsigned char)a[i]) != toupper((unsigned char)b[i])) return false;
  return true;
}

int pickHit(const std::string& query, const std::vector<SearchHit>& hits) {
  for (size_t i = 0; i < hits.size(); i++)
    if (sameIgnoreCase(hits[i].symbol, query)) return (int)i;
  for (size_t i = 0; i < hits.size(); i++)
    if (hits[i].type == "EQUITY" || hits[i].type == "ETF") return (int)i;
  return -1;
}
