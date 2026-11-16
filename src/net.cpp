#include "net.h"
#include <HTTPClient.h>
#include <NetworkClientSecure.h>
#include "config.h"

bool httpsGet(const char* host, const char* path, String& body) {
  NetworkClientSecure client;
  client.useBuiltinCACertBundle();
  client.setHandshakeTimeout(8);  // seconds; the default is 120
  HTTPClient http;
  http.setTimeout(8000);
  http.setConnectTimeout(8000);
  http.setUserAgent("m5stick-ticker/" FW_VERSION);
  String url = String("https://") + host + path;
  if (!http.begin(client, url)) return false;
  int code = http.GET();
  bool ok = code == HTTP_CODE_OK;
  if (ok) body = http.getString();
  else Serial.printf("GET %s -> %d\n", path, code);
  http.end();
  return ok && body.length() > 0;
}
