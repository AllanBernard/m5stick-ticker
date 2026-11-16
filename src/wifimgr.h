#pragma once
#include <stdint.h>
#include "netlist.h"

// Joins the strongest saved network in range, else (if allowed) the strongest open network that reaches
// the internet. Non-blocking except the internet check after joining an open network (up to 10 s).

void wifiBegin();
void wifiLoop();
bool wifiOnline();             // joined and, for an open network, verified
const char* wifiStatusText();  // what the loading screen shows while offline

NetList& wifiList();
bool wifiSaveList();

// Setup mode: roaming stops; an existing connection is kept (the hotspot shares its channel).
void wifiSuspend();
void wifiResume();         // back from setup: carry on if still connected, else scan and join
bool wifiLinkUp();         // connected right now (also during setup)
const char* wifiLinkSsid();
