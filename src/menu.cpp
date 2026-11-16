#include "menu.h"

void menuOpen(Menu& m, int64_t now) {
  m.open = true;
  m.sel = 0;
  m.lastInput = now;
}

void menuClose(Menu& m) { m.open = false; }

void menuNext(Menu& m, int64_t now) {
  m.sel = (m.sel + 1) % MENU_ITEMS;
  m.lastInput = now;
}

MenuAction menuSelect(Menu& m, CarouselCfg& cfg, int64_t now) {
  m.lastInput = now;
  switch ((MenuItem)m.sel) {
    case MenuItem::PhoneSetup: m.open = false; return MenuAction::StartPhoneSetup;
    case MenuItem::RotateStocks: cfg.rotateStocks = !cfg.rotateStocks; return MenuAction::Changed;
    case MenuItem::RotateViews: cfg.rotateViews = !cfg.rotateViews; return MenuAction::Changed;
    default: m.open = false; return MenuAction::Closed;
  }
}

bool menuIdleClose(Menu& m, int64_t now) {
  if (!m.open || now - m.lastInput < MENU_IDLE_MS) return false;
  m.open = false;
  return true;
}

const char* menuLabel(MenuItem i) {
  switch (i) {
    case MenuItem::PhoneSetup: return "Phone setup";
    case MenuItem::RotateStocks: return "Rotate stocks";
    case MenuItem::RotateViews: return "Rotate views";
    default: return "Close";
  }
}
