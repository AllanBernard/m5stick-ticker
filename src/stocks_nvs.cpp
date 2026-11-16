#include "stocks_nvs.h"
#include <Preferences.h>

static StockList list;

StockList& stocks() { return list; }

void stocksLoad() {
  Preferences p;
  p.begin("ticker", true);
  size_t n = p.isKey("stocks") ? p.getBytesLength("stocks") : 0;
  std::string json(n, '\0');
  if (n) p.getBytes("stocks", &json[0], n);
  p.end();
  if (!stocklistFromJson(json, list) && n) Serial.println("stored stock list unreadable, starting empty");
}

bool stocksSave() {
  std::string json = stocklistToJson(list);
  Preferences p;
  // A blob, not a string: 50 entries can exceed the 4000-byte string limit.
  bool ok = p.begin("ticker", false) && p.putBytes("stocks", json.data(), json.size()) == json.size();
  p.end();
  return ok;
}
