#pragma once

// Setup mode: WPA2 hotspot with a fresh password, captive DNS, and the setup page.
void portalStart();
bool portalLoop();  // false once setup is finished (Done, or 10 minutes without a request)
void portalStop();

const char* portalSsid();
const char* portalPassword();
bool portalPhoneJoined();
