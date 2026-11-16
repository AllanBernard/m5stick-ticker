#include "views.h"
#include "config.h"
#include <string.h>
#include <time.h>
#include <math.h>

static const int W = 240, H = 135;
static const uint16_t C_UP = lgfx::color565(0x22, 0xC5, 0x5E);
static const uint16_t C_DOWN = lgfx::color565(0xEF, 0x44, 0x44);
static const uint16_t C_FLAT = TFT_WHITE;
static const uint16_t C_DIM = lgfx::color565(0x80, 0x80, 0x80);
static const uint16_t C_FAINT = lgfx::color565(0x30, 0x30, 0x30);
static const uint16_t C_AMBER = lgfx::color565(0xF5, 0x9E, 0x0B);
static const uint16_t C_UP_FILL = lgfx::color565(0x08, 0x3A, 0x1C);
static const uint16_t C_DOWN_FILL = lgfx::color565(0x45, 0x10, 0x10);

static uint16_t signColor(int s) { return s > 0 ? C_UP : (s < 0 ? C_DOWN : C_FLAT); }
static uint16_t fillColor(int s) { return s < 0 ? C_DOWN_FILL : C_UP_FILL; }

static void arrow(LGFX_Sprite& c, int x, int y, int sign, uint16_t col) {  // 9 px tall, y = top
  if (sign > 0) c.fillTriangle(x, y + 8, x + 9, y + 8, x + 4, y, col);
  else if (sign < 0) c.fillTriangle(x, y, x + 9, y, x + 4, y + 8, col);
  else c.fillRect(x, y + 3, 9, 3, col);
}

static void hhmm(int64_t t, char* out, size_t n) {
  time_t tt = (time_t)t;
  struct tm lt;
  localtime_r(&tt, &lt);
  strftime(out, n, "%H:%M", &lt);
}

static void badge(LGFX_Sprite& c, Session s, int xRight, int y) {
  const char* label = sessionLabel(s);
  uint16_t col = s == Session::Open ? C_UP : (s == Session::Pre || s == Session::Post) ? C_AMBER : C_DIM;
  auto datum = c.getTextDatum();
  c.setFont(&fonts::Font2);
  int w = c.textWidth(label) + 10;
  c.drawRoundRect(xRight - w, y, w, 18, 4, col);
  c.setTextColor(col);
  c.setTextDatum(middle_center);
  c.drawString(label, xRight - w / 2, y + 9);
  c.setTextDatum(datum);
}

// Shared footer: stock dots, rotation progress, Wi-Fi state.
static void footer(LGFX_Sprite& c, const Frame& f, bool showDots) {
  if (showDots && f.total > 0 && f.total <= 9) {
    for (int i = 0; i < f.total; i++) {
      int x = W / 2 + (i - (f.total - 1) / 2.0f) * 10;
      if (i == f.pos) c.fillCircle(x, H - 7, 2, TFT_WHITE);
      else c.drawCircle(x, H - 7, 2, C_DIM);
    }
  } else if (showDots && f.total > 9) {
    char b[16];
    snprintf(b, sizeof b, "%d/%d", f.pos + 1, f.total);
    c.setFont(&fonts::Font0);
    c.setTextColor(C_DIM);
    c.setTextDatum(bottom_center);
    c.drawString(b, W / 2, H - 3);
  }
  c.drawFastHLine(0, H - 1, (int)(W * f.rotateProgress), C_FAINT);
  if (f.fetching || f.refreshing) {  // eight dots in a ring, the bright one going round with a fading tail
    int lit = (f.tick / 100) % 8;
    for (int i = 0; i < 8; i++) {
      float a = i * 0.785398f;
      int x = W - 9 + (int)lroundf(5 * sinf(a)), y = H - 9 - (int)lroundf(5 * cosf(a));
      int age = (lit - i + 8) % 8;
      c.fillCircle(x, y, 1, age == 0 ? TFT_WHITE : age < 3 ? C_DIM : C_FAINT);
    }
  }
  if (f.refreshing) {
    c.setFont(&fonts::Font0);
    c.setTextColor(C_DIM);
    c.setTextDatum(bottom_center);
    c.drawString("Refreshing", W / 2, H - 1);
  }
  if (!f.wifiUp) {
    c.setFont(&fonts::Font0);
    c.setTextColor(C_DOWN);
    c.setTextDatum(bottom_left);
    c.drawString("NO WIFI", 2, H - 3);
  }
}

static void header(LGFX_Sprite& c, const char* ticker, const char* tag, double pct, int sign, bool hasPct) {
  c.setFont(&fonts::FreeSansBold9pt7b);
  c.setTextDatum(top_left);
  c.setTextColor(TFT_WHITE);
  c.drawString(ticker, 4, 3);
  int x = 8 + c.textWidth(ticker);
  c.setFont(&fonts::Font2);
  c.setTextColor(C_DIM);
  c.drawString(tag, x, 5);
  if (hasPct) {
    char b[16];
    snprintf(b, sizeof b, "%+.2f%%", pct);
    c.setTextColor(signColor(sign));
    c.setTextDatum(top_right);
    c.drawString(b, W - 4, 5);
  }
}

// "$523.88" for USD, "110.75" otherwise (the code is shown next to it).
static void priceText(const Quote& q, double v, char* b, size_t n) {
  if (strcmp(q.currency, "USD") == 0) snprintf(b, n, "$%.2f", v);
  else snprintf(b, n, "%.2f", v);
}

// Before a view's first data: what it is waiting for.
static void waiting(LGFX_Sprite& c, const Frame& f) {
  c.setFont(&fonts::FreeSans9pt7b);
  c.setTextColor(C_DIM);
  c.setTextDatum(top_left);
  c.drawString(f.wifiUp ? "Fetching prices..." : f.netText, 4, 60);
}

static std::string fit(LGFX_Sprite& c, const std::string& s, int maxW) {
  if (c.textWidth(s.c_str()) <= maxW) return s;
  std::string t = s;
  while (!t.empty() && c.textWidth((t + "...").c_str()) > maxW) t.pop_back();
  return t + "...";
}

static void drawQuote(LGFX_Sprite& c, const StockData& d, const StockEntry& def, const Frame& f) {
  c.setTextDatum(top_left);
  c.setFont(&fonts::FreeSansBold12pt7b);
  c.setTextColor(TFT_WHITE);
  c.drawString(fit(c, def.symbol, 160).c_str(), 4, 2);
  c.setFont(&fonts::Font0);
  c.setTextColor(C_DIM);
  c.drawString(fit(c, def.name, W - 10).c_str(), 5, 26);

  if (!d.qOk) {
    badge(c, Session::Unknown, W - 4, 4);
    waiting(c, f);
    return;
  }
  const Quote& q = d.q;
  Session s = sessionAt(q.day, f.now);
  badge(c, s, W - 4, 4);
  bool stale = isStale(d.qAt, f.now, STALE_S);
  int sign = changeSign(q.price, q.prevClose);

  char b[32];
  priceText(q, q.price, b, sizeof b);
  c.setFont(&fonts::FreeSansBold24pt7b);
  if (c.textWidth(b) > 196) c.setFont(&fonts::FreeSansBold18pt7b);
  if (c.textWidth(b) > 196) c.setFont(&fonts::FreeSansBold12pt7b);
  c.setTextColor(stale ? C_DIM : TFT_WHITE);
  c.drawString(b, 2, 38);
  int px = 6 + c.textWidth(b);
  c.setFont(&fonts::Font2);
  c.setTextColor(C_DIM);
  c.drawString(q.currency, px, 62);

  uint16_t col = stale ? C_DIM : signColor(sign);
  arrow(c, 6, 85, sign, col);
  snprintf(b, sizeof b, "%+.2f  %+.2f%%", q.price - q.prevClose, changePct(q.price, q.prevClose));
  c.setFont(&fonts::FreeSans9pt7b);
  c.setTextColor(col);
  c.drawString(b, 20, 81);

  c.setFont(&fonts::Font2);
  if (q.hasExt && s != Session::Open) {
    int es = changeSign(q.extPrice, q.price);
    char p[20];
    priceText(q, q.extPrice, p, sizeof p);
    snprintf(b, sizeof b, "%s %s %+.2f%%", s == Session::Pre ? "Pre" : "After", p, changePct(q.extPrice, q.price));
    c.setTextColor(stale ? C_DIM : signColor(es));
    c.drawString(b, 4, 102);
  }
  char t[8] = "";
  if (timeValid(d.qAt)) hhmm(d.qAt, t, sizeof t);  // data fetched before the clock was set has no time
  c.setTextDatum(top_right);
  c.setTextColor(stale ? C_AMBER : C_DIM);
  snprintf(b, sizeof b, stale ? "stale %s" : "%s", t);
  c.drawString(b, W - 4, 102);
}

// Line chart with fill; returns the range used.
static Range chart(LGFX_Sprite& c, const Series& s, int x0, int y0, int w, int h, int sign, bool daySeps) {
  Range r = rangeOf(s.v, s.n);
  if (s.n < 2) return r;
  uint16_t line = signColor(sign == 0 ? 1 : sign), fill = fillColor(sign);
  int prevX = x0, prevY = scaleY(s.v[0], r, y0, h);
  for (size_t i = 1; i < s.n; i++) {
    int x = x0 + (int)((int64_t)i * (w - 1) / (int64_t)(s.n - 1));
    int y = scaleY(s.v[i], r, y0, h);
    for (int xx = prevX + 1; xx <= x; xx++) {
      int yy = prevY + (y - prevY) * (xx - prevX) / (x - prevX ? x - prevX : 1);
      c.drawFastVLine(xx, yy, y0 + h - yy, fill);
    }
    if (daySeps && s.t[i] - s.t[i - 1] > 3 * 3600) c.drawFastVLine(x, y0, h, C_FAINT);  // overnight gap
    c.drawLine(prevX, prevY, x, y, line);
    prevX = x;
    prevY = y;
  }
  return r;
}

static void drawWeek(LGFX_Sprite& c, const StockData& d, const StockEntry& def, const Frame& f) {
  const Series& s = d.week;
  if (!d.wOk || s.n < 2) {
    header(c, def.symbol.c_str(), "1 WEEK", 0, 0, false);
    waiting(c, f);
    return;
  }
  double last = d.qOk ? d.q.price : s.v[s.n - 1];
  int sign = changeSign(last, s.v[0]);
  header(c, def.symbol.c_str(), "1 WEEK", changePct(last, s.v[0]), sign, true);
  Range r = chart(c, s, 2, 26, 196, 92, sign, true);
  char b[16];
  c.setFont(&fonts::Font0);
  c.setTextColor(C_DIM);
  c.setTextDatum(top_left);
  snprintf(b, sizeof b, "%.2f", r.hi);
  c.drawString(b, 202, 26);
  c.setTextDatum(bottom_left);
  snprintf(b, sizeof b, "%.2f", r.lo);
  c.drawString(b, 202, 117);
}

static void drawYear(LGFX_Sprite& c, const StockData& d, const StockEntry& def, const Frame& f) {
  const Series& s = d.year;
  if (!d.yOk || s.n < 2) {
    header(c, def.symbol.c_str(), "1 YEAR", 0, 0, false);
    waiting(c, f);
    return;
  }
  double last = d.qOk ? d.q.price : s.v[s.n - 1];
  int sign = changeSign(last, s.v[0]);
  header(c, def.symbol.c_str(), "1 YEAR", changePct(last, s.v[0]), sign, true);
  const int x0 = 2, y0 = 30, w = 236, h = 62;
  Range r = chart(c, s, x0, y0, w, h, sign, false);

  // Mark the highest and lowest close on the chart.
  size_t iHi = 0, iLo = 0;
  for (size_t i = 1; i < s.n; i++) {
    if (s.v[i] > s.v[iHi]) iHi = i;
    if (s.v[i] < s.v[iLo]) iLo = i;
  }
  char b[24];
  c.setFont(&fonts::Font0);
  c.setTextColor(TFT_WHITE);
  for (int k = 0; k < 2; k++) {
    size_t i = k == 0 ? iHi : iLo;
    int x = x0 + (int)((int64_t)i * (w - 1) / (int64_t)(s.n - 1));
    int y = scaleY(s.v[i], r, y0, h);
    c.fillCircle(x, y, 2, TFT_WHITE);
    snprintf(b, sizeof b, "%.2f", s.v[i]);
    bool right = x < W / 2;
    c.setTextDatum(k == 0 ? (right ? bottom_left : bottom_right) : (right ? top_left : top_right));
    c.drawString(b, right ? x + 4 : x - 4, k == 0 ? y - 2 : y + 3);
  }

  // 52-week range bar with today's position.
  double hi = d.qOk && d.q.hi52 > 0 ? d.q.hi52 : r.hi;
  double lo = d.qOk && d.q.lo52 > 0 ? d.q.lo52 : r.lo;
  const int by = 109, bx0 = 44, bw = 152;
  c.drawFastHLine(bx0, by, bw, C_DIM);
  int mx = bx0 + (int)(positionInRange(last, Range{lo, hi}) * (bw - 1));
  c.fillTriangle(mx - 3, by - 6, mx + 3, by - 6, mx, by - 1, TFT_WHITE);
  c.setFont(&fonts::Font0);
  c.setTextColor(C_DIM);
  c.setTextDatum(middle_right);
  snprintf(b, sizeof b, "%.2f", lo);
  c.drawString(b, bx0 - 3, by);
  c.setTextDatum(middle_left);
  snprintf(b, sizeof b, "%.2f", hi);
  c.drawString(b, bx0 + bw + 3, by);
  c.setTextDatum(top_center);
  c.drawString("52-WEEK RANGE", W / 2, by + 4);
}

static void sparkline(LGFX_Sprite& c, const Series& s, int x0, int y0, int w, int h, uint16_t col) {
  if (s.n < 2) return;
  Range r = rangeOf(s.v, s.n);
  int px = x0, py = scaleY(s.v[0], r, y0, h);
  for (size_t i = 1; i < s.n; i++) {
    int x = x0 + (int)((int64_t)i * (w - 1) / (int64_t)(s.n - 1));
    int y = scaleY(s.v[i], r, y0, h);
    c.drawLine(px, py, x, y, col);
    px = x;
    py = y;
  }
}

static const StockData none{};  // no data yet: every view shows its loading state

static void drawPinned(LGFX_Sprite& c, const Store& st, const Frame& f) {
  const int rowH = 39;  // leaves the bottom line for "Refreshing"
  if (f.pinned.empty()) {
    c.setTextDatum(top_left);
    c.setFont(&fonts::FreeSans9pt7b);
    c.setTextColor(C_DIM);
    c.drawString("No stocks to show yet", 6, 50);
    return;
  }
  for (int i = 0; i < (int)f.pinned.size(); i++) {
    const StockData* dp = storeFind(st, f.pinned[i]->symbol);
    const StockData& d = dp ? *dp : none;
    int y = 4 + i * (rowH + 2);
    if (i) c.drawFastHLine(4, y - 2, W - 8, C_FAINT);
    c.setTextDatum(middle_left);
    c.setFont(&fonts::FreeSansBold9pt7b);
    c.setTextColor(TFT_WHITE);
    c.drawString(fit(c, f.pinned[i]->symbol, 76).c_str(), 4, y + rowH / 2);
    if (!d.qOk) {
      c.setFont(&fonts::Font2);
      c.setTextColor(C_DIM);
      c.drawString("...", 70, y + rowH / 2);
      continue;
    }
    bool stale = isStale(d.qAt, f.now, STALE_S);
    int sign = changeSign(d.q.price, d.q.prevClose);
    uint16_t col = stale ? C_DIM : signColor(sign);
    char b[24];
    priceText(d.q, d.q.price, b, sizeof b);
    c.setFont(&fonts::FreeSansBold9pt7b);
    c.setTextColor(stale ? C_DIM : TFT_WHITE);
    c.setTextDatum(middle_right);
    c.drawString(b, 140, y + rowH / 2 - 7);
    snprintf(b, sizeof b, "%+.2f%%", changePct(d.q.price, d.q.prevClose));
    c.setFont(&fonts::Font2);
    c.setTextColor(col);
    c.drawString(b, 140, y + rowH / 2 + 9);
    if (d.wOk && d.week.n > 1) {
      int ws = changeSign(d.week.v[d.week.n - 1], d.week.v[0]);
      sparkline(c, d.week, 152, y + 6, 84, rowH - 12, stale ? C_DIM : signColor(ws));
    }
  }
}

static void holdBanner(LGFX_Sprite& c, const char* what, int secs) {
  char b[32];
  snprintf(b, sizeof b, "%s %d s", what, secs);
  c.fillRoundRect(40, 46, 160, 42, 8, C_AMBER);
  c.setFont(&fonts::FreeSansBold12pt7b);
  c.setTextColor(TFT_BLACK);
  c.setTextDatum(middle_center);
  c.drawString(b, W / 2, 67);
}

void drawMenu(LGFX_Sprite& c, const Menu& m, const CarouselCfg& cfg, int holdLeftS) {
  static const uint16_t C_SEL = lgfx::color565(0x25, 0x63, 0xEB);
  c.fillScreen(TFT_BLACK);
  c.setTextDatum(top_left);
  c.setFont(&fonts::FreeSansBold9pt7b);
  c.setTextColor(TFT_WHITE);
  c.drawString("Menu", 6, 3);
  c.setFont(&fonts::Font0);
  c.setTextColor(C_DIM);
  c.setTextDatum(top_right);
  c.drawString("Side: move  Blue: select", W - 4, 8);
  for (int i = 0; i < MENU_ITEMS; i++) {
    int y = 25 + i * 27;
    bool sel = i == m.sel;
    if (sel) c.fillRoundRect(2, y, W - 4, 25, 5, C_SEL);
    c.setFont(&fonts::FreeSans9pt7b);
    c.setTextDatum(middle_left);
    c.setTextColor(TFT_WHITE);
    c.drawString(menuLabel((MenuItem)i), 10, y + 13);
    c.setTextDatum(middle_right);
    c.setFont(&fonts::Font2);
    if (i == (int)MenuItem::PhoneSetup) {
      c.setTextColor(sel ? TFT_WHITE : C_DIM);
      c.drawString("Wi-Fi, stocks", W - 10, y + 13);
    } else if (i == (int)MenuItem::RotateStocks || i == (int)MenuItem::RotateViews) {
      bool on = i == (int)MenuItem::RotateStocks ? cfg.rotateStocks : cfg.rotateViews;
      c.setFont(&fonts::FreeSansBold9pt7b);
      c.setTextColor(sel ? TFT_WHITE : on ? C_UP : C_DIM);
      c.drawString(on ? "ON" : "OFF", W - 10, y + 13);
    }
  }
  if (holdLeftS > 0) holdBanner(c, "Close in", holdLeftS);
}

void drawSetup(LGFX_Sprite& c, const char* ssid, const char* password, bool phoneJoined, int holdLeftS) {
  c.fillScreen(TFT_BLACK);
  char qr[96];
  if (phoneJoined) snprintf(qr, sizeof qr, "http://192.168.4.1/");
  else snprintf(qr, sizeof qr, "WIFI:T:WPA;S:%s;P:%s;;", ssid, password);
  c.fillRect(0, 0, 135, 135, TFT_WHITE);  // quiet zone for the camera
  c.qrcode(qr, 4, 4, 127);
  const int x = 141;
  c.setTextDatum(top_left);
  c.setFont(&fonts::FreeSansBold9pt7b);
  c.setTextColor(TFT_WHITE);
  c.drawString("Setup", x, 2);
  c.setFont(&fonts::Font2);
  if (!phoneJoined) {
    c.setTextColor(C_DIM);
    c.drawString("Scan to join", x, 24);
    c.drawString("Wi-Fi", x, 44);
    c.setTextColor(TFT_WHITE);
    c.drawString(ssid, x, 60);
    c.setTextColor(C_DIM);
    c.drawString("Password", x, 80);
    c.setTextColor(TFT_WHITE);
    c.setFont(&fonts::FreeSansBold9pt7b);
    c.drawString(password, x, 96);
  } else {
    c.setTextColor(C_UP);
    c.drawString("Phone joined", x, 24);
    c.setTextColor(C_DIM);
    c.drawString("Scan or open", x, 48);
    c.setTextColor(TFT_WHITE);
    c.drawString("192.168.4.1", x, 66);
    c.setTextColor(C_DIM);
    c.drawString("in the browser", x, 84);
  }
  c.setFont(&fonts::Font0);
  c.setTextColor(C_DIM);
  c.setTextDatum(bottom_left);
  c.drawString("Blue: exit", x, H - 2);
  if (holdLeftS > 0) holdBanner(c, "Exit in", holdLeftS);
}

void drawView(LGFX_Sprite& c, const Store& st, const Frame& f) {
  c.fillScreen(TFT_BLACK);
  if (f.view == View::Pinned) {
    drawPinned(c, st, f);
  } else if (!f.cur) {
    c.setTextDatum(top_left);
    c.setFont(&fonts::FreeSansBold12pt7b);
    c.setTextColor(TFT_WHITE);
    c.drawString("No stocks yet", 6, 20);
    c.setFont(&fonts::FreeSans9pt7b);
    c.setTextColor(C_DIM);
    c.drawString("Hold the side button 5 s,", 6, 60);
    c.drawString("then Phone setup.", 6, 84);
  } else {
    const StockData* dp = storeFind(st, f.cur->symbol);
    const StockData& d = dp ? *dp : none;
    if (f.view == View::Quote) drawQuote(c, d, *f.cur, f);
    else if (f.view == View::Week) drawWeek(c, d, *f.cur, f);
    else drawYear(c, d, *f.cur, f);
  }
  footer(c, f, f.view != View::Pinned && f.cur);
  if (f.holdLeftS > 0) holdBanner(c, "Menu in", f.holdLeftS);
}

void drawMessage(LGFX_Sprite& c, const char* title, const char* line) {
  c.fillScreen(TFT_BLACK);
  c.setTextDatum(top_left);
  c.setFont(&fonts::FreeSansBold12pt7b);
  c.setTextColor(TFT_WHITE);
  c.drawString(title, 6, 10);
  c.setFont(&fonts::FreeSans9pt7b);
  c.setTextColor(C_DIM);
  c.drawString(line, 6, 50);
}
