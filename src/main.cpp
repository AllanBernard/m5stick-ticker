// M5StickS3 stock ticker. Controls and setup: README.md.
#include <M5Unified.h>
#include <esp_timer.h>
#include <time.h>
#include "carousel.h"
#include "config.h"
#include "fetcher.h"
#include "menu.h"
#include "portal.h"
#include "stocks_nvs.h"
#include "timezones.h"
#include "store.h"
#include "views.h"
#include "wifimgr.h"

static const uint32_t HOLD_MS = 5000, SHORT_MS = 1000;

static LGFX_Sprite canvas(&M5.Display);
static Store store;
static Carousel car;
static Menu menu;
static uint32_t lastDraw = 0;
static bool dirty = true;
static bool setupMode = false;
static bool wasOnline = false;
static bool refreshAsked = false;  // blue in the Pinned view, until the refresh has gone through

// Side button: short press = next view (next row in the menu); hold 5 s = open the menu, or close the menu /
// leave phone setup (once per press).
static uint32_t sideDownAt = 0;
static bool sideFired = false;

static int64_t now() { return (int64_t)time(nullptr); }
// Carousel clock: 64-bit milliseconds since boot (millis() wraps after 49.7 days).
static int64_t ms() { return esp_timer_get_time() / 1000; }

static void present() {
  canvas.pushSprite(0, 0);
  lastDraw = millis();
  dirty = false;
}

// (Re)starts SNTP with the chosen zone; SNTP also gives up while there is no network.
static void startClock() {
  const char* tz = tzPosix(stocks().tz);
  configTzTime(tz ? tz : "UTC0", NTP_SERVER);
}

static void enterSetup() {
  drawMessage(canvas, "Setup", "Starting hotspot...");
  present();
  fetcherWaitIdle(30000);  // the setup page searches Yahoo itself
  portalStart();
  setupMode = true;
  dirty = true;
}

static void leaveSetup() {
  portalStop();
  setupMode = false;
  storePrune(store, stocks());
  startClock();
  car.stepStart = ms();
  dirty = true;
}

// Returns seconds left of a hold in progress (0 when none), and handles the side button.
static int handleSide() {
  if (M5.BtnB.wasPressed()) { sideDownAt = millis(); sideFired = false; }
  if (M5.BtnB.isPressed()) {
    uint32_t held = millis() - sideDownAt;
    if (!sideFired && held >= HOLD_MS) {
      sideFired = true;
      if (setupMode) leaveSetup();
      else if (menu.open) { menuClose(menu); car.stepStart = ms(); }
      else menuOpen(menu, ms());
      dirty = true;
      return 0;
    }
    if (!sideFired && held >= SHORT_MS) return (HOLD_MS - held) / 1000 + 1;
  }
  if (M5.BtnB.wasReleased()) {
    if (!sideFired && millis() - sideDownAt < SHORT_MS && !setupMode) {
      if (menu.open) menuNext(menu, ms());
      else carouselNextView(car, ms());
    }
    dirty = true;  // new view, or clear the countdown banner
  }
  return 0;
}

// What to keep fresh, most urgent first: the stock on screen, the next one, the Pinned view's rows.
static std::vector<Want> wants(const std::vector<int>& rot, const std::vector<int>& pinned) {
  const StockList& l = stocks();
  std::vector<Want> w;
  auto add = [&](int i, uint8_t kinds) {
    for (Want& x : w)
      if (x.symbol == l.items[i].symbol) { x.kinds |= kinds; return; }
    w.push_back({l.items[i].symbol, kinds});
  };
  if (car.view == View::Pinned)
    for (int i : pinned) add(i, WANT_QUOTE | WANT_WEEK);
  if (!rot.empty()) {
    add(rot[car.stock], WANT_ALL);
    add(rot[(car.stock + 1) % rot.size()], WANT_ALL);
  }
  for (int i : pinned) add(i, WANT_QUOTE | WANT_WEEK);
  return w;
}

static Frame frame(const StockList& l, const std::vector<int>& rot, const std::vector<int>& pinned, bool online,
                   int holdLeft, bool busy) {
  Frame f;
  f.view = car.view;
  f.cur = rot.empty() ? nullptr : &l.items[rot[car.stock]];
  f.pos = car.stock;
  f.total = rot.size();
  for (int i : pinned) f.pinned.push_back(&l.items[i]);
  f.now = now();
  f.wifiUp = online;
  f.rotateProgress = carouselProgress(l.carousel, car, ms());
  f.netText = wifiStatusText();
  f.holdLeftS = holdLeft;
  f.fetching = busy;
  f.refreshing = refreshAsked;
  f.tick = millis();
  return f;
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  M5.Display.setRotation(1);
  M5.Display.setBrightness(110);
  canvas.setPsram(true);
  canvas.setColorDepth(16);
  canvas.createSprite(M5.Display.width(), M5.Display.height());

  drawMessage(canvas, "Ticker " FW_VERSION, "Starting Wi-Fi...");
  present();
  Serial.println("m5stick-ticker " FW_VERSION);
  stocksLoad();
  wifiBegin();
  fetcherBegin();
  startClock();
  car.stepStart = ms();
}

void loop() {
  M5.update();
  int holdLeft = handleSide();

  if (setupMode) {
    if (M5.BtnA.wasPressed() || !portalLoop()) {
      leaveSetup();
      return;  // or the same blue press also counts as "next stock"
    }
    static bool joined = false;
    bool j = portalPhoneJoined();
    if (j != joined || holdLeft || dirty || millis() - lastDraw >= 1000) {
      joined = j;
      drawSetup(canvas, portalSsid(), portalPassword(), j, holdLeft);
      present();
    }
    delay(5);
    return;
  }

  wifiLoop();
  bool online = wifiOnline();
  if (online && !wasOnline) startClock();
  if (online != wasOnline) dirty = true;
  wasOnline = online;

  StockList& l = stocks();
  std::vector<int> rot = stockRotation(l);
  std::vector<int> pinned = stockPinnedView(l);
  carouselClamp(car, rot.size());

  if (menu.open) {
    if (M5.BtnA.wasPressed()) {
      switch (menuSelect(menu, l.carousel, ms())) {
        case MenuAction::Changed: stocksSave(); break;
        case MenuAction::StartPhoneSetup: enterSetup(); return;
        case MenuAction::Closed: car.stepStart = ms(); break;
      }
      dirty = true;
    }
    if (menuIdleClose(menu, ms())) { car.stepStart = ms(); dirty = true; }
  } else if (M5.BtnA.wasPressed()) {  // blue: next stock in the same view; refresh in the Pinned view
    if (car.view == View::Pinned) {
      std::vector<std::string> syms;
      for (int i : pinned) syms.push_back(l.items[i].symbol);
      storeForce(store, syms);
      refreshAsked = true;
      car.stepStart = ms();
    } else {
      carouselNextStock(car, rot.size(), ms());
    }
    dirty = true;
  }
  if (!menu.open && carouselTick(car, l.carousel, rot.size(), ms())) dirty = true;

  // Take in a finished fetch, wherever it came from (it may have finished while offline).
  FetchResult r;
  if (fetcherTake(r)) {
    if (r.tag == TAG_SEARCH) {
      if (resolveApply(l, r)) { stocksSave(); dirty = true; }
    } else if (storeApply(store, r, now())) dirty = true;
  }
  if (online && !storeStartNext(store, wants(rot, pinned), now())) resolveStartNext(l);

  // Spinner while something on screen is being fetched; "Refreshing" until a requested refresh is through.
  bool shownBusy = false;
  if (fetcherBusy()) {
    const std::string& k = fetcherKey();
    if (car.view == View::Pinned) {
      for (int i : pinned) shownBusy |= l.items[i].symbol == k;
    } else if (!rot.empty()) {
      shownBusy = l.items[rot[car.stock]].symbol == k;
    }
  }
  if (refreshAsked) {
    std::vector<Want> pw;
    for (int i : pinned) pw.push_back({l.items[i].symbol, WANT_QUOTE | WANT_WEEK});
    if (car.view != View::Pinned || !online || !storePending(store, pw, now())) { refreshAsked = false; dirty = true; }
  }
  uint32_t period = shownBusy || refreshAsked ? 100 : 1000;

  if (dirty || holdLeft || millis() - lastDraw >= period) {
    if (menu.open) drawMenu(canvas, menu, l.carousel, holdLeft);
    else drawView(canvas, store, frame(l, rot, pinned, online, holdLeft, shownBusy));
    present();
  }
  delay(10);
}

