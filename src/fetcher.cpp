#include "fetcher.h"
#include <atomic>
#include "net.h"

// The main loop owns everything below while the state is IDLE or DONE, the worker while it is RUNNING.
enum : int { IDLE, RUNNING, DONE };
static std::atomic<int> state{IDLE};
static TaskHandle_t task = nullptr;
static std::string host, path;
static FetchResult result;

static void worker(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    result.body = String();
    result.ok = httpsGet(host.c_str(), path.c_str(), result.body);
    state.store(DONE, std::memory_order_release);
  }
}

void fetcherBegin() {
  if (!task) xTaskCreatePinnedToCore(worker, "fetch", 12288, nullptr, 1, &task, 0);
}

bool fetcherBusy() { return state.load(std::memory_order_acquire) == RUNNING; }
const std::string& fetcherKey() { return result.key; }

bool fetcherStart(const char* h, const std::string& p, int tag, const std::string& key) {
  if (state.load(std::memory_order_acquire) != IDLE) return false;
  host = h;
  path = p;
  result.tag = tag;
  result.key = key;
  state.store(RUNNING, std::memory_order_release);
  xTaskNotifyGive(task);
  return true;
}

bool fetcherTake(FetchResult& r) {
  if (state.load(std::memory_order_acquire) != DONE) return false;
  r.tag = result.tag;
  r.key = result.key;
  r.ok = result.ok;
  r.body = std::move(result.body);
  state.store(IDLE, std::memory_order_release);
  return true;
}

bool fetcherWaitIdle(uint32_t timeoutMs) {
  uint32_t t0 = millis();
  while (fetcherBusy()) {
    if (millis() - t0 > timeoutMs) return false;
    delay(20);
  }
  FetchResult drop;
  fetcherTake(drop);
  return true;
}
