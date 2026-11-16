#pragma once
#include <stdint.h>
#include <string>
#include <vector>

// Saved Wi-Fi networks and the choice of which network to join. Pure logic, unit-tested on the PC.

constexpr size_t MAX_NETS = 8;

struct SavedNet {
  std::string ssid, pass;  // pass empty = open network
};

struct NetList {
  std::vector<SavedNet> nets;
  bool allowOpen = false;  // join the strongest open network when no saved one is in range
};

struct ScanEntry {
  std::string ssid;
  int rssi;
  bool open;
};

struct BadNet {  // open network that failed the internet check
  std::string ssid;
  int64_t until;
};

enum class Upsert { Added, Updated, Full, Invalid };

// Corrupt or empty input leaves `out` as an empty list with defaults and returns false.
bool netlistFromJson(const std::string& json, NetList& out);
std::string netlistToJson(const NetList& l);

Upsert netlistUpsert(NetList& l, const std::string& ssid, const std::string& pass);
bool netlistRemove(NetList& l, const std::string& ssid);

// SSID equality that treats curly and straight apostrophes as the same (iPhone hotspot names).
bool ssidMatches(const std::string& a, const std::string& b);

struct Choice {
  int scanIndex = -1;  // -1: nothing to join
  int savedIndex = -1;  // index in NetList, or -1 for an open network
};

// Strongest saved network in range; else, if allowed, the strongest open network that is not bad.
// `tried` holds SSIDs already attempted in this scan round.
Choice chooseNetwork(const NetList& l, const std::vector<ScanEntry>& scan, const std::vector<BadNet>& bad,
                     const std::vector<std::string>& tried, int64_t now);
