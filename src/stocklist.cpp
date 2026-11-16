#include "stocklist.h"
#include <ArduinoJson.h>

static std::string trim(const std::string& s) {
  size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
  return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

bool stocklistFromJson(const std::string& json, StockList& out) {
  out = StockList();
  JsonDocument doc;
  if (json.empty() || deserializeJson(doc, json) || !doc["i"].is<JsonArrayConst>()) return false;
  StockList l;
  l.carousel.rotateStocks = doc["rt"] | l.carousel.rotateStocks;
  l.carousel.rotateViews = doc["rv"] | l.carousel.rotateViews;
  l.tz = doc["tz"] | l.tz.c_str();
  for (JsonObjectConst o : doc["i"].as<JsonArrayConst>()) {
    if (l.items.size() >= MAX_STOCKS) break;
    StockEntry e;
    e.symbol = o["s"] | "";
    e.query = o["q"] | e.symbol.c_str();
    e.name = o["n"] | e.symbol.c_str();
    e.pinned = o["p"] | false;
    int st = o["st"] | 0;
    e.state = st == 1 ? Resolve::Ok : st == 2 ? Resolve::NotFound : Resolve::Pending;
    if (e.query.empty()) continue;
    l.items.push_back(e);
  }
  out = l;
  return true;
}

std::string stocklistToJson(const StockList& l) {
  JsonDocument doc;
  doc["rt"] = l.carousel.rotateStocks;
  doc["rv"] = l.carousel.rotateViews;
  doc["tz"] = l.tz;
  JsonArray a = doc["i"].to<JsonArray>();
  for (const StockEntry& e : l.items) {
    JsonObject o = a.add<JsonObject>();
    if (!e.symbol.empty()) o["s"] = e.symbol;
    if (e.query != e.symbol) o["q"] = e.query;
    if (e.name != e.symbol) o["n"] = e.name;
    if (e.pinned) o["p"] = true;
    o["st"] = e.state == Resolve::Ok ? 1 : e.state == Resolve::NotFound ? 2 : 0;
  }
  std::string out;
  serializeJson(doc, out);
  return out;
}

static bool hasSymbol(const StockList& l, const std::string& sym, size_t except = (size_t)-1) {
  for (size_t i = 0; i < l.items.size(); i++)
    if (i != except && !sym.empty() && l.items[i].symbol == sym) return true;
  return false;
}

int stockPinCount(const StockList& l) {
  int n = 0;
  for (const StockEntry& e : l.items) n += e.pinned;
  return n;
}

StockOp stockAdd(StockList& l, const std::string& query, const std::string& symbol, const std::string& name) {
  std::string q = trim(query), s = trim(symbol), n = trim(name);
  if (q.empty() && s.empty()) return StockOp::Invalid;
  if (q.size() > MAX_NAME || s.size() > 20) return StockOp::Invalid;
  if (l.items.size() >= MAX_STOCKS) return StockOp::Full;
  if (hasSymbol(l, s)) return StockOp::Duplicate;
  StockEntry e;
  e.query = q.empty() ? s : q;
  e.symbol = s;
  e.name = n.empty() ? (s.empty() ? e.query : s) : n.substr(0, MAX_NAME);
  e.state = s.empty() ? Resolve::Pending : Resolve::Ok;
  l.items.push_back(e);
  return StockOp::Ok;
}

bool stockRemove(StockList& l, size_t i) {
  if (i >= l.items.size()) return false;
  l.items.erase(l.items.begin() + i);
  return true;
}

StockOp stockPin(StockList& l, size_t i) {
  if (i >= l.items.size()) return StockOp::Invalid;
  if (l.items[i].pinned) return StockOp::Ok;
  int pins = stockPinCount(l);
  if (pins >= (int)MAX_PINS) return StockOp::PinFull;
  StockEntry e = l.items[i];
  e.pinned = true;
  l.items.erase(l.items.begin() + i);
  l.items.insert(l.items.begin() + pins, e);  // pins sit at the top, so the block ends at index `pins`
  return StockOp::Ok;
}

bool stockUnpin(StockList& l, size_t i) {
  if (i >= l.items.size() || !l.items[i].pinned) return false;
  StockEntry e = l.items[i];
  e.pinned = false;
  l.items.erase(l.items.begin() + i);
  l.items.insert(l.items.begin() + stockPinCount(l), e);  // first of the rest
  return true;
}

bool stockMove(StockList& l, size_t i, int dir) {
  if (i >= l.items.size() || (dir != -1 && dir != 1)) return false;
  long j = (long)i + dir;
  if (j < 0 || j >= (long)l.items.size() || l.items[j].pinned != l.items[i].pinned) return false;
  std::swap(l.items[i], l.items[j]);
  return true;
}

StockOp stockRename(StockList& l, size_t i, const std::string& name) {
  std::string n = trim(name);
  if (i >= l.items.size() || n.empty() || n.size() > MAX_NAME) return StockOp::Invalid;
  l.items[i].name = n;
  return StockOp::Ok;
}

void stockResolved(StockList& l, size_t i, const std::string& symbol, const std::string& name) {
  if (i >= l.items.size()) return;
  StockEntry& e = l.items[i];
  if (hasSymbol(l, symbol, i)) { e.state = Resolve::NotFound; return; }
  e.symbol = symbol;
  if (e.name == e.query || e.name.empty()) e.name = name.empty() ? symbol : name.substr(0, MAX_NAME);
  e.state = Resolve::Ok;
}

void stockNotFound(StockList& l, size_t i) {
  if (i < l.items.size()) l.items[i].state = Resolve::NotFound;
}

std::vector<int> stockRotation(const StockList& l) {
  std::vector<int> r;
  for (size_t i = 0; i < l.items.size(); i++)
    if (l.items[i].state == Resolve::Ok) r.push_back((int)i);
  return r;
}

std::vector<int> stockPinnedView(const StockList& l) {
  std::vector<int> v;
  for (size_t i = 0; i < l.items.size() && v.size() < MAX_PINS; i++)
    if (l.items[i].pinned && l.items[i].state == Resolve::Ok) v.push_back((int)i);
  for (size_t i = 0; i < l.items.size() && v.size() < MAX_PINS; i++)
    if (!l.items[i].pinned && l.items[i].state == Resolve::Ok) v.push_back((int)i);
  return v;
}

std::string stockKey(const StockEntry& e) { return e.symbol.empty() ? "q:" + e.query : e.symbol; }
