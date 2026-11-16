#include "portal_html.h"
#include <algorithm>
#include <stdio.h>
#include "config.h"
#include "timezones.h"

std::string htmlEscape(const std::string& s) {
  std::string o;
  o.reserve(s.size());
  for (char c : s) {
    switch (c) {
      case '&': o += "&amp;"; break;
      case '<': o += "&lt;"; break;
      case '>': o += "&gt;"; break;
      case '"': o += "&quot;"; break;
      case '\'': o += "&#39;"; break;
      default: o += c;
    }
  }
  return o;
}

// Follows the phone's light or dark mode.
static const char* CSS =
    ":root{--bg:#fafafb;--card:#fff;--fg:#1e1e20;--dim:#6e6e73;--line:#e4e4e7;--btn:#e8e8ea;--acc:#3584e4;"
    "--red:#c01c28;--sh:0 0 0 1px rgba(0,0,0,.04),0 1px 3px rgba(0,0,0,.08)}"
    "@media(prefers-color-scheme:dark){:root{--bg:#222226;--card:#2e2e32;--fg:#f4f4f5;--dim:#a1a1a6;"
    "--line:#3a3a3e;--btn:#3a3a3e;--red:#ff7b63;--sh:none}}"
    "*{box-sizing:border-box}"
    "body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.4 Cantarell,Ubuntu,system-ui,sans-serif}"
    "header{position:sticky;top:0;z-index:1;display:flex;align-items:center;justify-content:center;height:48px;"
    "background:var(--bg);border-bottom:1px solid var(--line)}"
    "header h1{font-size:15px;margin:0}"
    "header a{position:absolute;left:8px;padding:6px 12px;border-radius:6px;color:var(--fg);text-decoration:none;"
    "font-size:20px;line-height:1}"
    "header a:active{background:var(--btn)}"
    "main{max-width:600px;margin:0 auto;padding:8px 12px 40px}"
    "h2{font-size:14px;margin:24px 6px 8px}"
    ".list{background:var(--card);border-radius:12px;box-shadow:var(--sh);overflow:hidden}"
    ".row{display:flex;align-items:center;gap:10px;min-height:52px;margin:0;padding:6px 8px 6px 14px;"
    "border-top:1px solid var(--line);color:inherit;text-decoration:none}"
    ".list>.row:first-child,.list>:first-child>.row{border-top:0}"
    "a.row{padding-right:14px}a.row:active{background:var(--btn)}"
    "a.row::after{content:'\\203A';font-size:22px;color:var(--dim)}"
    ".t{flex:1;min-width:0;overflow-wrap:anywhere}.t small,.sub{display:block;color:var(--dim);font-size:13px}"
    ".sym{font-weight:700}.warn{color:#c64600}"
    ".acts{display:flex;align-items:center;flex:none}.acts form{margin:0}"
    "button{font:inherit;font-weight:700;border:0;border-radius:6px;padding:7px 14px;background:var(--btn);"
    "color:var(--fg)}"
    "button:active{filter:brightness(.92)}"
    ".sug{background:var(--acc);color:#fff}"
    ".flat{background:none;font-weight:400;padding:7px 9px}.red{color:var(--red)}"
    ".end{display:flex;justify-content:flex-end;margin-top:10px}"
    ".pill{border-radius:99px;padding:11px 40px}.ctr{display:flex;justify-content:center;margin-top:28px}"
    "select,input[type=text],input[type=password],input[type=search]{flex:1;min-width:0;font:inherit;"
    "color:var(--fg);background:transparent;border:0;padding:8px 0;outline:none}"
    "select{padding-right:4px}select.pick{flex:none;max-width:55%;text-align:right;color:var(--dim)}"
    "label.row{cursor:pointer}"
    "input[type=checkbox]{appearance:none;-webkit-appearance:none;flex:none;width:44px;height:26px;margin:0 6px 0 0;"
    "border-radius:13px;background:var(--btn);position:relative;transition:background .15s}"
    "input[type=checkbox]::before{content:'';position:absolute;top:3px;left:3px;width:20px;height:20px;"
    "border-radius:50%;background:#fff;box-shadow:0 1px 2px rgba(0,0,0,.3);transition:left .15s}"
    "input[type=checkbox]:checked{background:var(--acc)}input[type=checkbox]:checked::before{left:21px}"
    ".msg{background:var(--card);box-shadow:var(--sh);border-radius:12px;padding:12px 14px;margin:12px 0}"
    ".note{color:var(--dim);font-size:13px;margin:8px 6px}.note a{color:var(--acc)}"
    "details summary{color:var(--acc);font-size:13px;cursor:pointer;list-style:none}"
    "details form{display:flex;gap:8px;align-items:center;margin-top:4px}"
    "details input[type=text]{border-bottom:1px solid var(--line)}";
static const char* TAIL = "</main></body></html>";

// Page start: header bar with the title, and a back arrow to the setup menu on sub-pages.
static std::string head(const char* title, bool back) {
  std::string h = "<!doctype html><html><head><meta charset=\"utf-8\">"
                  "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\"><title>";
  h += title;
  h += "</title><style>";
  h += CSS;
  h += "</style></head><body><header>";
  if (back) h += "<a href=\"/\" aria-label=\"Back\">&#8249;</a>";
  h += std::string("<h1>") + title + "</h1></header><main>";
  return h;
}

static std::string msgBlock(const std::string& m) {
  return m.empty() ? "" : "<p class=\"msg\">" + htmlEscape(m) + "</p>";
}

static std::string linkRow(const char* href, const char* title, const std::string& sub) {
  return std::string("<a class=\"row\" href=\"") + href + "\"><span class=\"t\">" + title + "<small>" + sub +
         "</small></span></a>";
}

// A switch row; changing it submits its form (the Save button covers browsers without JavaScript).
static std::string switchRow(const char* name, bool on, const char* title, const char* sub) {
  return std::string("<label class=\"row\"><span class=\"t\">") + title + "<small>" + sub +
         "</small></span><input type=\"checkbox\" onchange=\"this.form.submit()\" name=\"" + name +
         "\" value=\"1\"" + (on ? " checked" : "") + "></label>";
}

// ---------------------------------------------------------------- home

std::string renderHomePage(const NetList& nets, const StockList& stocks, bool online, const std::string& via) {
  std::string h = head("Ticker setup", false);
  if (online) h += "<p class=\"note\">Online via " + htmlEscape(via) + ": stock search works.</p>";
  else h += "<p class=\"note\">Offline: stocks you add are looked up once the ticker is online.</p>";
  char b[96];
  h += "<div class=\"list\">";
  snprintf(b, sizeof b, "%d saved network%s", (int)nets.nets.size(), nets.nets.size() == 1 ? "" : "s");
  h += linkRow("/wifi", "Wi-Fi", std::string(b) + (nets.allowOpen ? ", open networks used" : ""));
  snprintf(b, sizeof b, "%d stock%s, %d pinned", (int)stocks.items.size(), stocks.items.size() == 1 ? "" : "s",
           stockPinCount(stocks));
  h += linkRow("/stocks", "Stocks", b);
  const CarouselCfg& c = stocks.carousel;
  const char* mode = c.rotateStocks && c.rotateViews ? "Rotating stocks and views"
                     : c.rotateStocks                ? "Rotating stocks"
                     : c.rotateViews                  ? "Rotating views"
                                                      : "Manual (buttons only)";
  h += linkRow("/display", "Display", std::string(mode) + ", " + htmlEscape(stocks.tz)) + "</div>";
  h += "<form class=\"ctr\" method=\"post\" action=\"/done\"><button class=\"sug pill\">Done</button></form>"
       "<p class=\"note\" style=\"text-align:center\">Ticker " FW_VERSION "</p>";
  return h + TAIL;
}

// ---------------------------------------------------------------- wi-fi

std::string renderWifiPage(const NetList& l, const std::vector<ScanEntry>& scan, const std::string& message) {
  std::string h = head("Wi-Fi", true);
  h += msgBlock(message);

  h += "<h2>Saved networks</h2>";
  if (l.nets.empty()) h += "<p class=\"note\">No saved networks.</p>";
  else {
    h += "<div class=\"list\">";
    for (const SavedNet& n : l.nets) {
      std::string s = htmlEscape(n.ssid);
      h += "<form class=\"row\" method=\"post\" action=\"/wifi/del\"><span class=\"t\">" + s +
           "</span><input type=\"hidden\" name=\"ssid\" value=\"" + s +
           "\"><button class=\"flat red\">Delete</button></form>";
    }
    h += "</div>";
  }

  // Strongest entry per SSID, strongest first, hidden networks dropped.
  std::vector<ScanEntry> uniq;
  for (const ScanEntry& e : scan) {
    if (e.ssid.empty()) continue;
    auto it = std::find_if(uniq.begin(), uniq.end(), [&](const ScanEntry& u) { return u.ssid == e.ssid; });
    if (it == uniq.end()) uniq.push_back(e);
    else if (e.rssi > it->rssi) *it = e;
  }
  std::sort(uniq.begin(), uniq.end(), [](const ScanEntry& a, const ScanEntry& b) { return a.rssi > b.rssi; });

  h += "<h2>Add a network</h2><form method=\"post\" action=\"/wifi/add\"><div class=\"list\">"
       "<div class=\"row\"><select name=\"ssid\"><option value=\"\">Choose a network in range</option>";
  for (const ScanEntry& e : uniq) {
    char sig[32];
    snprintf(sig, sizeof sig, " (%d dBm%s)", e.rssi, e.open ? ", open" : "");
    std::string s = htmlEscape(e.ssid);
    h += "<option value=\"" + s + "\">" + s + sig + "</option>";
  }
  h += "</select></div><div class=\"row\"><input type=\"text\" name=\"other\" placeholder=\"Or type a name\" "
       "autocapitalize=\"none\" autocorrect=\"off\" spellcheck=\"false\"></div>"
       "<div class=\"row\"><input type=\"password\" name=\"pass\" placeholder=\"Password (empty for an open "
       "network)\"></div></div><div class=\"end\"><button class=\"sug\">Save network</button></div></form>"
       "<p class=\"note\">Phone hotspot: type its name exactly as the phone shows it, and its password; it does "
       "not need to be on now. The ticker uses 2.4 GHz only: on an iPhone turn on <b>Maximize Compatibility</b> "
       "under Personal Hotspot, on Android choose the 2.4 GHz band.</p>"
       "<p class=\"note\">Saving a name that is already in the list replaces its password. "
       "<a href=\"/wifi/rescan\">Scan again</a></p>";

  h += "<h2>Fallback</h2><form method=\"post\" action=\"/wifi/open\"><div class=\"list\">" +
       switchRow("open", l.allowOpen, "Open networks",
                 "When no saved network is in range, join the strongest open one") +
       "</div><noscript><div class=\"end\"><button>Save</button></div></noscript></form>";
  return h + TAIL;
}

// ---------------------------------------------------------------- stocks

static std::string rowButton(const char* action, const std::string& key, size_t i, const char* label,
                             const char* cls, const char* title) {
  char idx[16];
  snprintf(idx, sizeof idx, "%u", (unsigned)i);
  return std::string("<form method=\"post\" action=\"") + action + "\"><input type=\"hidden\" name=\"i\" value=\"" +
         idx + "\"><input type=\"hidden\" name=\"k\" value=\"" + htmlEscape(key) + "\"><button class=\"flat " + cls +
         "\" title=\"" + title + "\">" + label + "</button></form>";
}

std::string renderStocksPage(const StockList& l, bool online, const std::string& query,
                             const std::vector<SearchHit>& hits, bool searched, const std::string& message) {
  std::string h = head("Stocks", true);
  h += msgBlock(message);

  // Add
  std::string q = htmlEscape(query);
  if (online) {
    h += "<form action=\"/stocks\" method=\"get\"><div class=\"list\"><div class=\"row\"><input type=\"search\" "
         "name=\"q\" value=\"" + q + "\" placeholder=\"Name, ticker or ISIN\" autocapitalize=\"none\" "
         "autocorrect=\"off\" spellcheck=\"false\"><button class=\"sug\">Search</button></div></div></form>";
  } else {
    h += "<form method=\"post\" action=\"/stocks/add\"><div class=\"list\"><div class=\"row\"><input type=\"text\" "
         "name=\"q\" placeholder=\"Name, ticker or ISIN\" autocapitalize=\"none\" autocorrect=\"off\" "
         "spellcheck=\"false\"><button class=\"sug\">Add</button></div></div></form>"
         "<p class=\"note\">The ticker is offline, so it cannot search now. What you type is looked up "
         "automatically once the ticker is online.</p>";
  }
  if (searched) {
    h += "<h2>Matches for \"" + q + "\"</h2>";
    if (hits.empty()) h += "<p class=\"note\">No matches.</p>";
    else h += "<div class=\"list\">";
    for (const SearchHit& s : hits) {
      bool have = false;
      for (const StockEntry& e : l.items) have |= e.symbol == s.symbol;
      std::string sym = htmlEscape(s.symbol), nm = htmlEscape(s.name);
      h += "<div class=\"row\"><span class=\"t\"><span class=\"sym\">" + sym + "</span> " + nm + "<small>" +
           htmlEscape(s.exchange) + " " + htmlEscape(s.type) + "</small></span>";
      if (have) h += "<span class=\"sub\">In the list</span>";
      else
        h += "<form method=\"post\" action=\"/stocks/add\"><input type=\"hidden\" name=\"q\" value=\"" + q +
             "\"><input type=\"hidden\" name=\"s\" value=\"" + sym + "\"><input type=\"hidden\" name=\"n\" value=\"" +
             nm + "\"><button>Add</button></form>";
      h += "</div>";
    }
    if (!hits.empty()) h += "</div>";
    h += "<form method=\"post\" action=\"/stocks/add\"><input type=\"hidden\" name=\"q\" value=\"" + q +
         "\"><p class=\"note\">Or save the text and let the ticker pick the best match later. "
         "<button class=\"flat\" style=\"color:var(--acc)\">Add as typed</button></p></form>";
  }

  // List
  char b[64];
  snprintf(b, sizeof b, "Your list (%d) &middot; Pinned %d of %d", (int)l.items.size(), stockPinCount(l),
           (int)MAX_PINS);
  h += std::string("<h2>") + b + "</h2>";
  if (l.items.empty()) h += "<p class=\"note\">No stocks yet.</p>";
  else h += "<div class=\"list\">";
  bool pinRoom = stockPinCount(l) < (int)MAX_PINS;
  for (size_t i = 0; i < l.items.size(); i++) {
    const StockEntry& e = l.items[i];
    std::string key = stockKey(e);
    h += "<div><div class=\"row\"><span class=\"t\">";
    if (e.state == Resolve::Ok)
      h += "<span class=\"sym\">" + htmlEscape(e.symbol) + "</span> " + htmlEscape(e.name);
    else
      h += "<span class=\"sym\">" + htmlEscape(e.query) + "</span><small class=\"warn\">" +
           (e.state == Resolve::Pending ? "Looking up when online" : "Not found") + "</small>";
    if (e.state == Resolve::Ok) {
      snprintf(b, sizeof b, "%u", (unsigned)i);
      h += "<details><summary>Rename</summary><form method=\"post\" action=\"/stocks/rename\">"
           "<input type=\"hidden\" name=\"i\" value=\"" + std::string(b) + "\"><input type=\"hidden\" name=\"k\" "
           "value=\"" + htmlEscape(key) + "\"><input type=\"text\" name=\"n\" value=\"" + htmlEscape(e.name) +
           "\" maxlength=\"" + std::to_string(MAX_NAME) + "\"><button>Save</button></form></details>";
    }
    h += "</span><span class=\"acts\">";
    if (e.pinned) h += rowButton("/stocks/unpin", key, i, "&#9733;", "", "Unpin");
    else if (pinRoom && e.state == Resolve::Ok) h += rowButton("/stocks/pin", key, i, "&#9734;", "", "Pin");
    h += rowButton("/stocks/up", key, i, "&uarr;", "", "Move up");
    h += rowButton("/stocks/down", key, i, "&darr;", "", "Move down");
    h += rowButton("/stocks/del", key, i, "&#10005;", "red", "Delete");
    h += "</span></div></div>";
  }
  if (!l.items.empty()) h += "</div>";
  h += "<p class=\"note\">&#9733; pinned: these sit at the top and fill the Pinned view, topped up from the "
       "list. The carousel goes through the list in this order.</p>";
  return h + TAIL;
}

// ---------------------------------------------------------------- display

std::string renderDisplayPage(const CarouselCfg& c, const std::string& tz, const std::string& message) {
  std::string h = head("Display", true);
  h += msgBlock(message);
  h += "<form method=\"post\" action=\"/display\"><div class=\"list\">";
  h += switchRow("rt", c.rotateStocks, "Rotate stocks", "The next stock every 5 minutes.");
  h += switchRow("rv", c.rotateViews, "Rotate views", "Main view 2 min, then week, year and pinned 1 min each.");
  h += "<label class=\"row\"><span class=\"t\">Time zone<small>For the update time on the stick</small></span>"
       "<select class=\"pick\" name=\"tz\" onchange=\"this.form.submit()\">";
  for (size_t i = 0; i < NUM_TIME_ZONES; i++) {
    std::string n = TIME_ZONES[i].name;
    h += "<option" + std::string(n == tz ? " selected" : "") + ">" + n + "</option>";
  }
  h += "</select></label></div><noscript><div class=\"end\"><button>Save</button></div></noscript></form>"
       "<p class=\"note\">Both on: each stock goes through all its views, then the next stock begins. "
       "The buttons work either way; a press jumps and restarts the timer.</p>";
  return h + TAIL;
}

std::string renderDonePage() {
  return head("Done", false) +
         "<p class=\"msg\">The ticker carries on. You can close this page and rejoin your usual Wi-Fi.</p>" + TAIL;
}
