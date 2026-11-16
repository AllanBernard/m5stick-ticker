#pragma once
#include <string>
#include <vector>
#include "netlist.h"
#include "stocklist.h"
#include "yahoo.h"

// The setup page. Pure, unit-tested on the PC. Never renders a password.
std::string htmlEscape(const std::string& s);
std::string renderHomePage(const NetList& nets, const StockList& stocks, bool online, const std::string& via);
std::string renderWifiPage(const NetList& l, const std::vector<ScanEntry>& scan, const std::string& message);
// hits/searched: results of a search for `query` (searched false: no search was made).
std::string renderStocksPage(const StockList& l, bool online, const std::string& query,
                             const std::vector<SearchHit>& hits, bool searched, const std::string& message);
std::string renderDisplayPage(const CarouselCfg& c, const std::string& tz, const std::string& message);
std::string renderDonePage();
