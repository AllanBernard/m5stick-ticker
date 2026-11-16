#pragma once
#include <stdint.h>

// Which stock and view are on screen, and when they move on. Pure, unit-tested on the PC.

enum class View { Quote, Week, Year, Pinned };
constexpr int NUM_VIEWS = 4;

constexpr int64_t STOCK_STEP_MS = 300000;                                   // stocks rotating, views not
constexpr int64_t VIEW_STEP_MS[NUM_VIEWS] = {120000, 60000, 60000, 60000};  // views rotating

struct CarouselCfg {
  bool rotateStocks = true;
  bool rotateViews = false;
};

struct Carousel {
  int stock = 0;
  View view = View::Quote;
  int64_t stepStart = 0;  // ms
};

// Length of the current step; 0 when nothing rotates.
int64_t carouselStepMs(const CarouselCfg& cfg, const Carousel& c);
// 0..1 through the current step (0 when nothing rotates).
float carouselProgress(const CarouselCfg& cfg, const Carousel& c, int64_t now);
// Advances when the step has run out. Returns true when stock or view changed.
bool carouselTick(Carousel& c, const CarouselCfg& cfg, int nStocks, int64_t now);
// Blue button: next stock, same view.
void carouselNextStock(Carousel& c, int nStocks, int64_t now);
// Side button.
void carouselNextView(Carousel& c, int64_t now);
// Keeps the stock index valid after the list changed.
void carouselClamp(Carousel& c, int nStocks);
