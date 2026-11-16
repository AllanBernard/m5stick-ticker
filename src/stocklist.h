#pragma once
#include <stdint.h>
#include <string>
#include <vector>
#include "carousel.h"

// The watched stocks and the display settings. Pure, unit-tested on the PC.

constexpr size_t MAX_STOCKS = 50;
constexpr size_t MAX_PINS = 3;
constexpr size_t MAX_NAME = 40;  // typed query and display name

enum class Resolve { Pending, Ok, NotFound };

struct StockEntry {
  std::string query;   // what was typed
  std::string symbol;  // Yahoo symbol, empty while pending
  std::string name;    // display name
  bool pinned = false;
  Resolve state = Resolve::Pending;
};

struct StockList {
  std::vector<StockEntry> items;  // pinned entries first, in pin order
  CarouselCfg carousel;
  std::string tz = "UTC";  // IANA name from timezones.h
};

enum class StockOp { Ok, Full, PinFull, Invalid, Duplicate };

bool stocklistFromJson(const std::string& json, StockList& out);  // false: empty or corrupt (out = empty list)
std::string stocklistToJson(const StockList& l);

// symbol empty: saved as pending (resolved later from the query).
StockOp stockAdd(StockList& l, const std::string& query, const std::string& symbol, const std::string& name);
bool stockRemove(StockList& l, size_t i);
StockOp stockPin(StockList& l, size_t i);
bool stockUnpin(StockList& l, size_t i);
bool stockMove(StockList& l, size_t i, int dir);  // -1 up, +1 down, within its pinned/unpinned block
StockOp stockRename(StockList& l, size_t i, const std::string& name);
// Result of a lookup for a pending entry; a symbol already in the list makes it NotFound.
void stockResolved(StockList& l, size_t i, const std::string& symbol, const std::string& name);
void stockNotFound(StockList& l, size_t i);

std::vector<int> stockRotation(const StockList& l);   // resolved entries, list order
std::vector<int> stockPinnedView(const StockList& l); // up to 3: pins, then top resolved unpinned
int stockPinCount(const StockList& l);
// Identifies an entry in a page form, so a stale page cannot act on a different row.
std::string stockKey(const StockEntry& e);
