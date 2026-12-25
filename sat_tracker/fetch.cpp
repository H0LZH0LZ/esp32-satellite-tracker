#include "fetch.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "ca_certs.h"
#include "config.h"

Fetch fetchGp(uint32_t id, Elements& out, int& status) {
  WiFiClientSecure tls;
  tls.setCACert(CA_CERTS);
  tls.setHandshakeTimeout(12);
  HTTPClient http;
  http.setConnectTimeout(8000);
  http.setTimeout(8000);
  http.setReuse(false);
  http.setUserAgent("esp32-satellite-tracker/" FIRMWARE_VERSION);
  http.setFollowRedirects(HTTPC_DISABLE_FOLLOW_REDIRECTS);   // zählt bei CelesTrak als Fehler, also melden statt folgen
  char url[96];
  snprintf(url, sizeof url, "https://celestrak.org/NORAD/elements/gp.php?CATNR=%lu&FORMAT=CSV", (unsigned long)id);
  if (!http.begin(tls, url)) { status = 0; return Fetch::NoLink; }
  status = http.GET();
  Fetch result = Fetch::Failed;
  if (status < 0) {
    result = Fetch::NoLink;
  } else if (status == 403) {
    result = Fetch::Blocked;
  } else if (status == 404) {
    result = Fetch::NotFound;
  } else if (status == 200 && http.getSize() < 4096) {       // -1: Länge unbekannt, normal sind rund 400 Bytes
    const String body = http.getString();
    Elements e;
    if (parseGp(body.c_str(), e) && e.id == id) { out = e; result = Fetch::Ok; }
    else if (body.startsWith("No GP data found")) result = Fetch::NotFound;
  }
  http.end();
  return result;
}
