#include "carousel.h"

int64_t carouselStepMs(const CarouselCfg& cfg, const Carousel& c) {
  if (cfg.rotateViews) return VIEW_STEP_MS[(int)c.view];
  if (cfg.rotateStocks) return STOCK_STEP_MS;
  return 0;
}

float carouselProgress(const CarouselCfg& cfg, const Carousel& c, int64_t now) {
  int64_t step = carouselStepMs(cfg, c);
  if (step <= 0) return 0.0f;
  float f = (float)(now - c.stepStart) / (float)step;
  return f < 0 ? 0 : (f > 1 ? 1 : f);
}

void carouselClamp(Carousel& c, int nStocks) {
  if (nStocks <= 0 || c.stock < 0 || c.stock >= nStocks) c.stock = 0;
}

bool carouselTick(Carousel& c, const CarouselCfg& cfg, int nStocks, int64_t now) {
  int64_t step = carouselStepMs(cfg, c);
  if (step <= 0 || now - c.stepStart < step) return false;
  c.stepStart = now;
  if (cfg.rotateViews) {
    if (c.view == View::Pinned) {
      c.view = View::Quote;
      if (cfg.rotateStocks && nStocks > 0) c.stock = (c.stock + 1) % nStocks;
    } else {
      c.view = (View)((int)c.view + 1);
    }
    return true;
  }
  if (nStocks <= 0) return false;
  c.stock = (c.stock + 1) % nStocks;
  return true;
}

void carouselNextStock(Carousel& c, int nStocks, int64_t now) {
  c.stock = nStocks > 0 ? (c.stock + 1) % nStocks : 0;
  c.stepStart = now;
}

void carouselNextView(Carousel& c, int64_t now) {
  c.view = (View)(((int)c.view + 1) % NUM_VIEWS);
  c.stepStart = now;
}
