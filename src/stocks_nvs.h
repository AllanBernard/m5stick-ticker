#pragma once
#include "stocklist.h"

// The stock list and display settings, kept in NVS (namespace "ticker", blob "stocks").
StockList& stocks();
void stocksLoad();  // first start: an empty list
bool stocksSave();
