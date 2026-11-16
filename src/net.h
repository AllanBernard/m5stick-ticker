#pragma once
#include <Arduino.h>

// HTTPS GET with certificate verification against the core's root bundle.
// Returns false on any transport error or non-200 status.
bool httpsGet(const char* host, const char* path, String& body);
