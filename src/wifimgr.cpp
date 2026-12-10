#include "wifimgr.h"
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_timer.h>
#include <string.h>
#include <algorithm>
#include <array>

enum class St { Idle, Scanning, Joining, Online, Offline, Suspended };

static const uint32_t JOIN_MS = 15000, RESCAN_MS = 20000, BAD_S = 1800;

static NetList list;
static St st = St::Idle;
static std::vector<ScanEntry> scan;
static std::vector<std::array<uint8_t, 6>> bssids;
static std::vector<int> channels;
static std::vector<BadNet> bad;
static std::vector<std::string> tried;
static Choice cur;
static std::string curSsid;
static uint32_t deadline = 0, nextScan = 0, rescanMs = 0;
static const uint32_t RESCAN_MAX_MS = 300000;  // with nothing usable in range the gap doubles up to 5 min
static char status[48] = "Starting Wi-Fi...";

static int64_t secs() { return esp_timer_get_time() / 1000000; }

NetList& wifiList() { return list; }

bool wifiSaveList() {
  std::string json = netlistToJson(list);
  Preferences p;
  bool ok = p.begin("ticker", false) && p.putString("nets", json.c_str()) == json.size();
  p.end();
  return ok;
}

static void startScan() {
  WiFi.disconnect();
  WiFi.scanDelete();
  WiFi.scanNetworks(true, false);
  st = St::Scanning;
  snprintf(status, sizeof status, "Looking for Wi-Fi...");
}

static void goOffline() {
  WiFi.disconnect();
  st = St::Offline;
  rescanMs = rescanMs ? std::min(rescanMs * 2, RESCAN_MAX_MS) : RESCAN_MS;
  nextScan = millis() + rescanMs;
  snprintf(status, sizeof status, list.nets.empty() && !list.allowOpen ? "No networks saved"
                                                                       : "No usable Wi-Fi in range");
}

static void joinNext() {
  cur = chooseNetwork(list, scan, bad, tried, secs());
  if (cur.scanIndex < 0) return goOffline();
  const ScanEntry& e = scan[cur.scanIndex];
  tried.push_back(e.ssid);
  curSsid = e.ssid;
  const char* pass = cur.savedIndex >= 0 && !list.nets[cur.savedIndex].pass.empty()
                         ? list.nets[cur.savedIndex].pass.c_str() : nullptr;
  WiFi.begin(e.ssid.c_str(), pass, channels[cur.scanIndex], bssids[cur.scanIndex].data());
  deadline = millis() + JOIN_MS;
  st = St::Joining;
  snprintf(status, sizeof status, "Joining %.30s", e.ssid.c_str());
}

static bool reachesInternet() {
  HTTPClient http;
  http.setTimeout(5000);
  http.setConnectTimeout(5000);
  if (!http.begin("http://connectivitycheck.gstatic.com/generate_204")) return false;
  int code = http.GET();
  http.end();
  return code == 204;  // a sign-in page answers 200 or a redirect
}

void wifiBegin() {
  Preferences p;
  p.begin("ticker", true);
  String json = p.isKey("nets") ? p.getString("nets", "") : String();
  p.end();
  netlistFromJson(json.c_str(), list);
  WiFi.persistent(false);  // before the first mode(): keeps the driver from storing credentials in flash too
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);  // roaming is decided here
  startScan();
}

void wifiLoop() {
  switch (st) {
    case St::Scanning: {
      int n = WiFi.scanComplete();
      if (n == WIFI_SCAN_RUNNING) return;
      scan.clear(); bssids.clear(); channels.clear(); tried.clear();
      for (int i = 0; i < n; i++) {
        scan.push_back({WiFi.SSID(i).c_str(), (int)WiFi.RSSI(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN});
        std::array<uint8_t, 6> b;
        memcpy(b.data(), WiFi.BSSID(i), 6);
        bssids.push_back(b);
        channels.push_back(WiFi.channel(i));
      }
      WiFi.scanDelete();
      joinNext();
      return;
    }
    case St::Joining: {
      wl_status_t w = WiFi.status();
      if (w == WL_CONNECTED) {
        if (cur.savedIndex < 0 && !reachesInternet()) {
          Serial.printf("open network %s has no internet, skipping for 30 min\n", curSsid.c_str());
          int64_t now = secs();
          bad.erase(std::remove_if(bad.begin(), bad.end(),
                                   [&](const BadNet& b) { return b.until <= now || b.ssid == curSsid; }),
                    bad.end());
          bad.push_back({curSsid, now + BAD_S});
          WiFi.disconnect();
          return joinNext();
        }
        st = St::Online;
        rescanMs = 0;
        Serial.printf("online on %s (%s)\n", curSsid.c_str(), WiFi.localIP().toString().c_str());
        return;
      }
      if ((int32_t)(millis() - deadline) > 0 || w == WL_CONNECT_FAILED || w == WL_NO_SSID_AVAIL) {
        Serial.printf("join %s failed (%d)\n", curSsid.c_str(), (int)w);
        WiFi.disconnect();
        joinNext();
      }
      return;
    }
    case St::Online:
      if (WiFi.status() != WL_CONNECTED) {
        Serial.printf("lost %s\n", curSsid.c_str());
        curSsid.clear();
        startScan();
      }
      return;
    case St::Offline:
      if ((int32_t)(millis() - nextScan) >= 0) startScan();
      return;
    default:
      return;
  }
}

bool wifiOnline() { return st == St::Online && WiFi.status() == WL_CONNECTED; }
const char* wifiStatusText() { return status; }

void wifiSuspend() {
  bool keep = st == St::Online && WiFi.status() == WL_CONNECTED;
  st = St::Suspended;
  if (!keep) {
    curSsid.clear();
    WiFi.disconnect();
  }
}

bool wifiLinkUp() { return WiFi.status() == WL_CONNECTED && !curSsid.empty(); }
const char* wifiLinkSsid() { return wifiLinkUp() ? curSsid.c_str() : ""; }

void wifiResume() {
  WiFi.mode(WIFI_STA);
  bad.clear();
  rescanMs = 0;
  if (wifiLinkUp()) {
    st = St::Online;
    return;
  }
  curSsid.clear();
  startScan();
}
