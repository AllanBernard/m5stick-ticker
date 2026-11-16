#pragma once
#include <stdint.h>
#include "carousel.h"

// The on-screen menu opened by holding the side button. Pure, unit-tested on the PC.
// Side button: next row (wraps). Blue: select.

enum class MenuItem { PhoneSetup, RotateStocks, RotateViews, Close };
constexpr int MENU_ITEMS = 4;
constexpr int64_t MENU_IDLE_MS = 30000;

struct Menu {
  bool open = false;
  int sel = 0;
  int64_t lastInput = 0;  // ms
};

enum class MenuAction { StartPhoneSetup, Changed, Closed };

void menuOpen(Menu& m, int64_t now);
void menuClose(Menu& m);
void menuNext(Menu& m, int64_t now);
// Toggles flip and keep the menu open (Changed: caller saves); Phone setup and Close close it.
MenuAction menuSelect(Menu& m, CarouselCfg& cfg, int64_t now);
// Closes the menu after MENU_IDLE_MS without a press; returns true when it just did.
bool menuIdleClose(Menu& m, int64_t now);
const char* menuLabel(MenuItem i);
