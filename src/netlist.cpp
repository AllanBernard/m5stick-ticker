#include "netlist.h"
#include <ArduinoJson.h>

bool netlistFromJson(const std::string& json, NetList& out) {
  out = NetList();
  JsonDocument doc;
  if (json.empty() || deserializeJson(doc, json)) return false;
  if (!doc["nets"].is<JsonArrayConst>()) return false;
  out.allowOpen = doc["open"] | out.allowOpen;
  for (JsonObjectConst n : doc["nets"].as<JsonArrayConst>()) {
    if (out.nets.size() >= MAX_NETS) break;
    const char* s = n["s"] | "";
    if (!*s) continue;
    out.nets.push_back({s, n["p"] | ""});
  }
  return true;
}

std::string netlistToJson(const NetList& l) {
  JsonDocument doc;
  doc["open"] = l.allowOpen;
  JsonArray a = doc["nets"].to<JsonArray>();
  for (const SavedNet& n : l.nets) {
    JsonObject o = a.add<JsonObject>();
    o["s"] = n.ssid;
    o["p"] = n.pass;
  }
  std::string out;
  serializeJson(doc, out);
  return out;
}

Upsert netlistUpsert(NetList& l, const std::string& ssid, const std::string& pass) {
  if (ssid.empty() || ssid.size() > 32) return Upsert::Invalid;
  if (!pass.empty() && (pass.size() < 8 || pass.size() > 63)) return Upsert::Invalid;
  for (SavedNet& n : l.nets)
    if (n.ssid == ssid) { n.pass = pass; return Upsert::Updated; }
  if (l.nets.size() >= MAX_NETS) return Upsert::Full;
  l.nets.push_back({ssid, pass});
  return Upsert::Added;
}

bool netlistRemove(NetList& l, const std::string& ssid) {
  for (size_t i = 0; i < l.nets.size(); i++)
    if (l.nets[i].ssid == ssid) { l.nets.erase(l.nets.begin() + i); return true; }
  return false;
}

static std::string foldApostrophes(const std::string& s) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    // U+2018 / U+2019 are E2 80 98 / E2 80 99 in UTF-8
    if ((unsigned char)s[i] == 0xE2 && i + 2 < s.size() && (unsigned char)s[i + 1] == 0x80 &&
        ((unsigned char)s[i + 2] == 0x98 || (unsigned char)s[i + 2] == 0x99)) {
      o += '\'';
      i += 2;
    } else {
      o += s[i];
    }
  }
  return o;
}

bool ssidMatches(const std::string& a, const std::string& b) { return a == b || foldApostrophes(a) == foldApostrophes(b); }

static bool contains(const std::vector<std::string>& v, const std::string& s) {
  for (const std::string& x : v) if (x == s) return true;
  return false;
}

static bool isBad(const std::vector<BadNet>& bad, const std::string& s, int64_t now) {
  for (const BadNet& b : bad) if (b.ssid == s && now < b.until) return true;
  return false;
}

Choice chooseNetwork(const NetList& l, const std::vector<ScanEntry>& scan, const std::vector<BadNet>& bad,
                     const std::vector<std::string>& tried, int64_t now) {
  Choice best;
  int bestRssi = -1000;
  for (size_t i = 0; i < scan.size(); i++) {
    const ScanEntry& e = scan[i];
    if (e.ssid.empty() || e.rssi <= bestRssi || contains(tried, e.ssid)) continue;
    for (size_t k = 0; k < l.nets.size(); k++)
      if (ssidMatches(l.nets[k].ssid, e.ssid)) { best = {(int)i, (int)k}; bestRssi = e.rssi; break; }
  }
  if (best.scanIndex >= 0 || !l.allowOpen) return best;
  for (size_t i = 0; i < scan.size(); i++) {
    const ScanEntry& e = scan[i];
    if (!e.open || e.ssid.empty() || e.rssi <= bestRssi || contains(tried, e.ssid) || isBad(bad, e.ssid, now)) continue;
    best = {(int)i, -1};
    bestRssi = e.rssi;
  }
  return best;
}
