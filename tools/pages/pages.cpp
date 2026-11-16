// Writes the setup pages with sample data as HTML files, for screenshots (tools/pages/build.sh).
#include <stdio.h>
#include <string>
#include "portal_html.h"

static void w(const char* n, const std::string& s) {
  FILE* f = fopen(n, "w");
  fwrite(s.data(), 1, s.size(), f);
  fclose(f);
}

int main() {
  StockList l;
  stockAdd(l, "MSFT", "MSFT", "Microsoft Corporation");
  stockAdd(l, "AAPL", "AAPL", "Apple Inc.");
  stockAdd(l, "NVDA", "NVDA", "NVIDIA Corporation");
  stockAdd(l, "tesla motors", "", "");
  stockPin(l, 0);
  stockPin(l, 1);
  l.tz = "America/New_York";
  NetList n;
  netlistUpsert(n, "Home", "password1");
  netlistUpsert(n, "Phone hotspot", "password2");
  std::vector<ScanEntry> scan = {{"Home", -48, false}, {"Neighbour", -71, false}, {"Cafe guest", -80, true}};
  std::vector<SearchHit> hits = {{"AMZN", "Amazon.com, Inc.", "EQUITY", "NMS"},
                                 {"AMZ.F", "Amazon.com, Inc.", "EQUITY", "FRA"},
                                 {"AMZN.MX", "Amazon.com, Inc.", "EQUITY", "MEX"}};
  w("home.html", renderHomePage(n, l, true, "Home"));
  w("wifi.html", renderWifiPage(n, scan, ""));
  w("stocks.html", renderStocksPage(l, true, "amazon", hits, true, ""));
  w("display.html", renderDisplayPage(l.carousel, l.tz, ""));
}
