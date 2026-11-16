#pragma once
#if defined(ARDUINO)
#include <M5GFX.h>
#else
#include <lgfx/v1/LGFX_Sprite.hpp>  // PC renderer (tools/render)
#endif
#include <vector>
#include "menu.h"
#include "stocklist.h"
#include "store.h"

struct Frame {
  View view = View::Quote;
  const StockEntry* cur = nullptr;          // nullptr: nothing to show (empty list)
  int pos = 0, total = 0;                   // position of cur in the rotation, for the footer
  std::vector<const StockEntry*> pinned;    // the Pinned view's rows
  int64_t now = 0;
  bool wifiUp = false;
  float rotateProgress = 0;  // 0..1 through the current carousel step
  const char* netText = "";  // shown instead of the loading text while offline
  int holdLeftS = 0;         // >0: side button held, seconds until the hold acts
  bool fetching = false;     // a fetch for something on screen is running: spinner bottom right
  bool refreshing = false;   // a blue-button refresh has not gone through yet
  uint32_t tick = 0;         // milliseconds, animates the spinner
};

void drawView(LGFX_Sprite& c, const Store& st, const Frame& f);
// The on-screen menu (side button moves, blue selects).
void drawMenu(LGFX_Sprite& c, const Menu& m, const CarouselCfg& cfg, int holdLeftS);

// Setup mode: QR code that joins the hotspot (or, once a phone is on it, opens the page).
void drawSetup(LGFX_Sprite& c, const char* ssid, const char* password, bool phoneJoined, int holdLeftS);
void drawMessage(LGFX_Sprite& c, const char* title, const char* line);
