#include "portal.h"
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_random.h>
#include "config.h"
#include "portal_html.h"
#include "stocks_nvs.h"
#include "store.h"
#include "timezones.h"
#include "wifimgr.h"

static const uint32_t IDLE_MS = 10 * 60 * 1000;
static const IPAddress AP_IP(192, 168, 4, 1);

static WebServer* server = nullptr;
static DNSServer dns;
static char password[9];
static std::vector<ScanEntry> scan;
static std::string message;
static uint32_t lastRequest = 0, finishAt = 0;
static bool running = false;
static bool saveFailed = false;

const char* portalSsid() { return SETUP_AP; }
const char* portalPassword() { return password; }
bool portalPhoneJoined() { return running && WiFi.softAPgetStationNum() > 0; }

static void doScan() {
  scan.clear();
  int n = WiFi.scanNetworks(false, false);
  for (int i = 0; i < n; i++)
    scan.push_back({WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN});
  WiFi.scanDelete();
}

static void save(bool ok) { saveFailed |= !ok; }

static void redirect(const char* path) {
  if (saveFailed) message = "Could not save: the stick's settings memory is full.";
  saveFailed = false;
  server->sendHeader("Location", String("http://192.168.4.1") + path, true);
  server->send(303, "text/plain", "");
}

static void touch() { lastRequest = millis(); }
static std::string arg(const char* name) { return server->arg(name).c_str(); }
static void page(const std::string& html) { server->send(200, "text/html; charset=utf-8", html.c_str()); }

// The row a stock form refers to, or -1 when the page was stale (the key no longer matches that row).
static int row() {
  long i = server->arg("i").toInt();
  StockList& l = stocks();
  if (i < 0 || i >= (long)l.items.size() || stockKey(l.items[i]) != arg("k")) {
    message = "The list changed in the meantime; nothing was done. Try again.";
    return -1;
  }
  return (int)i;
}

static void stockRoutes() {
  server->on("/stocks", HTTP_GET, [] {
    touch();
    std::string q = arg("q");
    std::vector<SearchHit> hits;
    bool searched = false;
    if (!q.empty() && wifiLinkUp()) {
      searched = yahooSearch(q, hits);
      if (!searched) message = "Search failed (no answer from Yahoo). You can still add it as typed.";
    }
    page(renderStocksPage(stocks(), wifiLinkUp(), q, hits, !q.empty(), message));
    message.clear();
  });
  server->on("/stocks/add", HTTP_POST, [] {
    touch();
    StockList& l = stocks();
    std::string q = arg("q"), s = arg("s"), n = arg("n");
    switch (stockAdd(l, q, s, n)) {
      case StockOp::Ok: {
        StockEntry& e = l.items.back();
        std::vector<SearchHit> hits;
        if (e.state == Resolve::Pending && wifiLinkUp() && yahooSearch(e.query, hits))
          resolveWithHits(l, l.items.size() - 1, hits);
        const StockEntry& r = l.items.back();
        message = r.state == Resolve::Ok        ? "Added " + r.symbol + " (" + r.name + ")."
                  : r.state == Resolve::Pending ? "Added \"" + r.query + "\"; it is looked up once the ticker is online."
                                                : "Added \"" + r.query + "\", but Yahoo has no match for it (or it is already in the list).";
        save(stocksSave());
        break;
      }
      case StockOp::Duplicate: message = "That stock is already in the list."; break;
      case StockOp::Full: message = "The list is full (" + std::to_string(MAX_STOCKS) + "). Delete one first."; break;
      default: message = "Type a name, ticker or ISIN (up to " + std::to_string(MAX_NAME) + " characters)."; break;
    }
    redirect("/stocks");
  });
  server->on("/stocks/del", HTTP_POST, [] {
    touch();
    int i = row();
    if (i >= 0) {
      std::string what = stocks().items[i].symbol.empty() ? stocks().items[i].query : stocks().items[i].symbol;
      stockRemove(stocks(), i);
      save(stocksSave());
      message = "Deleted " + what + ".";
    }
    redirect("/stocks");
  });
  server->on("/stocks/pin", HTTP_POST, [] {
    touch();
    int i = row();
    if (i >= 0) {
      if (stockPin(stocks(), i) == StockOp::PinFull) message = std::to_string(MAX_PINS) + " stocks are pinned already. Unpin one first.";
      else save(stocksSave());
    }
    redirect("/stocks");
  });
  server->on("/stocks/unpin", HTTP_POST, [] {
    touch();
    int i = row();
    if (i >= 0 && stockUnpin(stocks(), i)) save(stocksSave());
    redirect("/stocks");
  });
  server->on("/stocks/up", HTTP_POST, [] {
    touch();
    int i = row();
    if (i >= 0 && stockMove(stocks(), i, -1)) save(stocksSave());
    redirect("/stocks");
  });
  server->on("/stocks/down", HTTP_POST, [] {
    touch();
    int i = row();
    if (i >= 0 && stockMove(stocks(), i, +1)) save(stocksSave());
    redirect("/stocks");
  });
  server->on("/stocks/rename", HTTP_POST, [] {
    touch();
    int i = row();
    if (i >= 0) {
      if (stockRename(stocks(), i, arg("n")) == StockOp::Ok) { save(stocksSave()); message = "Renamed."; }
      else message = "A name needs 1 to " + std::to_string(MAX_NAME) + " characters.";
    }
    redirect("/stocks");
  });
}

static void wifiRoutes() {
  server->on("/wifi", HTTP_GET, [] {
    touch();
    page(renderWifiPage(wifiList(), scan, message));
    message.clear();
  });
  server->on("/wifi/add", HTTP_POST, [] {
    touch();
    std::string ssid = arg("other");
    if (ssid.empty()) ssid = arg("ssid");
    switch (netlistUpsert(wifiList(), ssid, arg("pass"))) {
      case Upsert::Added: message = "Saved " + ssid + "."; save(wifiSaveList()); break;
      case Upsert::Updated: message = "Updated the password for " + ssid + "."; save(wifiSaveList()); break;
      case Upsert::Full: message = "The list is full (" + std::to_string(MAX_NETS) + "). Delete a network first."; break;
      default: message = "Not saved: choose a network, and use a password of 8 to 63 characters (or none)."; break;
    }
    redirect("/wifi");
  });
  server->on("/wifi/del", HTTP_POST, [] {
    touch();
    std::string ssid = arg("ssid");
    if (netlistRemove(wifiList(), ssid)) { save(wifiSaveList()); message = "Deleted " + ssid + "."; }
    redirect("/wifi");
  });
  server->on("/wifi/open", HTTP_POST, [] {
    touch();
    wifiList().allowOpen = server->hasArg("open");
    save(wifiSaveList());
    message = wifiList().allowOpen ? "Open networks will be used." : "Open networks will not be used.";
    redirect("/wifi");
  });
  server->on("/wifi/rescan", HTTP_GET, [] {
    touch();
    doScan();
    redirect("/wifi");
  });
}

void portalStart() {
  wifiSuspend();
  int channel = wifiLinkUp() ? WiFi.channel() : 1;  // one radio: the hotspot must share the station's channel
  WiFi.mode(WIFI_AP_STA);
  static const char alphabet[] = "abcdefghjkmnpqrstuvwxyz23456789";  // no 0/o, 1/l/i
  for (int i = 0; i < 8; i++) password[i] = alphabet[esp_random() % (sizeof alphabet - 1)];
  password[8] = 0;
  doScan();
  WiFi.softAPConfig(AP_IP, AP_IP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(SETUP_AP, password, channel);
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", AP_IP);

  // The station link stays up during setup, so refuse anyone not on the hotspot (e.g. the joined network).
  server = new WebServer(AP_IP, 80);
  server->addMiddleware([](WebServer& s, Middleware::Callback next) {
    IPAddress r = s.client().remoteIP();
    if (r[0] == AP_IP[0] && r[1] == AP_IP[1] && r[2] == AP_IP[2]) return next();
    s.send(403, "text/plain", "");
    return true;
  });
  server->on("/", HTTP_GET, [] {
    touch();
    page(renderHomePage(wifiList(), stocks(), wifiLinkUp(), wifiLinkSsid()));
  });
  wifiRoutes();
  stockRoutes();
  server->on("/display", HTTP_GET, [] {
    touch();
    page(renderDisplayPage(stocks().carousel, stocks().tz, message));
    message.clear();
  });
  server->on("/display", HTTP_POST, [] {
    touch();
    StockList& l = stocks();
    l.carousel.rotateStocks = server->hasArg("rt");
    l.carousel.rotateViews = server->hasArg("rv");
    if (tzPosix(arg("tz"))) l.tz = arg("tz");
    message = "Saved.";
    save(stocksSave());
    redirect("/display");
  });
  server->on("/done", HTTP_POST, [] {
    touch();
    page(renderDonePage());
    finishAt = millis() + 1500;  // let the page reach the phone first
  });
  // Every other path, including the phones' connectivity probes, lands on the menu: that is what makes
  // the phone open it by itself.
  server->onNotFound([] {
    touch();
    redirect("/");
  });
  server->begin();
  lastRequest = millis();
  finishAt = 0;
  message.clear();
  running = true;
}

bool portalLoop() {
  if (!running) return false;
  dns.processNextRequest();
  server->handleClient();
  if (finishAt && (int32_t)(millis() - finishAt) >= 0) return false;
  return millis() - lastRequest < IDLE_MS;
}

void portalStop() {
  if (!running) return;
  running = false;
  server->stop();
  delete server;
  server = nullptr;
  dns.stop();
  WiFi.softAPdisconnect(true);
  wifiResume();
}
