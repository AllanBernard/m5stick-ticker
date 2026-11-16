// PC renderer: draws the views from saved Yahoo responses into PPM files (tools/render/build.sh).
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "timezones.h"
#include "views.h"

static Store st;
static LGFX_Sprite c;

static bool load(const std::string& p, std::string& s) {
  FILE* f = fopen(p.c_str(), "rb");
  if (!f) return false;
  char b[4096];
  size_t n;
  s.clear();
  while ((n = fread(b, 1, sizeof b, f)) > 0) s.append(b, n);
  fclose(f);
  return true;
}

static void dump(const char* name) {
  FILE* o = fopen((std::string(name) + ".ppm").c_str(), "wb");
  fprintf(o, "P6\n240 135\n255\n");
  for (int y = 0; y < 135; y++)
    for (int x = 0; x < 240; x++) {
      auto px = c.readPixelRGB(x, y);
      unsigned char rgb[3] = {px.R8(), px.G8(), px.B8()};
      fwrite(rgb, 1, 3, o);
    }
  fclose(o);
}

// Reads <prefix>_1d.json (quote), _5d.json (week) and _1y.json (year), each if present.
static void fill(const std::string& sym, const std::string& prefix, int64_t now) {
  StockData* d = new StockData();
  std::string j;
  if (load(prefix + "_1d.json", j)) { d->qOk = parseQuote(j.data(), j.size(), d->q); d->qAt = now - 30; }
  if (load(prefix + "_5d.json", j)) d->wOk = parseSeries(j.data(), j.size(), d->week);
  if (load(prefix + "_1y.json", j)) d->yOk = parseSeries(j.data(), j.size(), d->year);
  st.m[sym] = d;
}

int main(int argc, char** argv) {
  setenv("TZ", tzPosix("America/New_York"), 1);
  tzset();
  std::string fx = argv[1], data = argv[2];
  int64_t now = argc > 3 ? atoll(argv[3]) : 1794780000;

  StockList l;
  stockAdd(l, "MSFT", "MSFT", "Microsoft Corporation");
  stockAdd(l, "AAPL", "AAPL", "Apple Inc.");
  stockAdd(l, "NVDA", "NVDA", "NVIDIA Corporation");
  stockAdd(l, "HAS.F", "HAS.F", "Hasbro, Inc. (Frankfurt)");
  for (size_t i = 0; i < 3; i++) stockPin(l, i);
  fill("MSFT", fx + "/msft", now);
  fill("AAPL", data + "/aapl", now);
  fill("NVDA", data + "/nvda", now);
  fill("HAS.F", fx + "/hasf", now);
  c.setColorDepth(24);
  c.createSprite(240, 135);

  Frame f;
  f.cur = &l.items[0];
  f.total = 4;
  for (int i : stockPinnedView(l)) f.pinned.push_back(&l.items[i]);
  f.now = now;
  f.wifiUp = true;
  f.rotateProgress = 0.4f;
  const char* names[] = {"quote", "week", "year", "pinned"};
  for (int v = 0; v < NUM_VIEWS; v++) { f.view = (View)v; drawView(c, st, f); dump(names[v]); }

  f.view = View::Pinned; f.refreshing = true; f.tick = 300;
  drawView(c, st, f); dump("pinned_refreshing");
  f.view = View::Week; f.refreshing = false; f.fetching = true;
  drawView(c, st, f); dump("week_fetching");
  f.fetching = false;

  f.view = View::Quote;
  f.cur = &l.items[3];
  f.pos = 3;
  drawView(c, st, f); dump("quote_eur");

  f.pos = 6; f.total = 14; f.cur = &l.items[2];
  drawView(c, st, f); dump("quote_many");

  Frame e;
  e.netText = "Joining Phone hotspot";
  drawView(c, st, e); dump("empty");

  StockEntry pend; pend.symbol = "TSLA"; pend.name = "Tesla, Inc."; pend.state = Resolve::Ok;
  Frame o; o.cur = &pend; o.total = 3; o.now = now; o.netText = "Looking for Wi-Fi..."; o.holdLeftS = 2;
  drawView(c, st, o); dump("offline_hold");

  Menu m; menuOpen(m, 0); CarouselCfg cc;
  drawMenu(c, m, cc, 0); dump("menu");
  menuNext(m, 0); menuNext(m, 0); cc.rotateViews = true;
  drawMenu(c, m, cc, 0); dump("menu_views");
  drawSetup(c, "Ticker-Setup", "k7mq2xwp", false, 0); dump("setup");
  drawSetup(c, "Ticker-Setup", "k7mq2xwp", true, 0); dump("setup_joined");
}
