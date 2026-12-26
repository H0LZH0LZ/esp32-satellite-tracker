#include "web.h"
#include <WebServer.h>
#include <WiFi.h>
#include <sys/time.h>
#include "config.h"
#include "log.h"
#include "names.h"
#include "net.h"
#include "webpage.h"

namespace web {
namespace {
WebServer server(80);
Host      host;
bool      reconnectPending = false;
uint32_t  reconnectAt = 0;

String quote(const String& s) {
  char b[256];
  jsonString(b, sizeof b, 0, s.c_str());
  return b;
}

void json(const String& s) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", s);
}
void result(const char* code) { json(String("{\"r\":\"") + code + "\"}"); }   // den Text dazu hat die Seite

// Fremde Webseiten sollen das Gerät nicht über den Browser verstellen können
bool foreign() {
  const String origin = server.header("Origin");
  if (!origin.length() || origin == "http://" + server.hostHeader()) return false;
  server.send(403, "text/plain", "origin");
  return true;
}
void post(const char* path, void (*handler)()) {
  server.on(path, HTTP_POST, [handler] { if (!foreign()) handler(); });
}

void sendConfig(const String& bad = "") {
  char b[640];
  host.settings().json(b, sizeof b);
  String j = b;
  if (bad.length()) j = j.substring(0, j.length() - 1) + ",\"bad\":" + quote(bad) + "}";
  json(j);
}

void postConfig() {
  Settings s = host.settings();
  String bad;
  for (int i = 0; i < server.args(); i++) {
    if (server.argName(i) == "plain") continue;
    if (!s.set(server.argName(i).c_str(), server.arg(i).c_str())) bad += (bad.length() ? "," : "") + server.argName(i);
  }
  host.change(s);
  sendConfig(bad);
}

void sendSats() {
  static char b[7168];
  host.satsJson(b, sizeof b);
  json(b);
}

void sendFrame() {
  const uint8_t* data = nullptr;
  const size_t n = host.frame(data);
  if (!n) { server.send(503, "text/plain", ""); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.send_P(200, "application/octet-stream", reinterpret_cast<const char*>(data), n);
}

void postKey() {
  for (uint8_t k = 0; k < KEY_COUNT; k++)
    if (server.arg("k") == KEYS[k]) { host.key(k); result("ok"); return; }
  server.send(400, "text/plain", "k");
}

void postTime() {
  const double ms = server.arg("t").toDouble();
  if (ms > 1.75e12 && ms < 4e12 && time(nullptr) < 1750000000) {   // Zeit aus dem Internet hat Vorrang
    timeval tv = {time_t(ms / 1000), 0};
    settimeofday(&tv, nullptr);
    LOG("Uhrzeit vom Browser übernommen", "Time taken from the browser");
  }
  result("ok");
}

void postReset() {
  if (server.arg("what") == "settings") {
    Settings s;
    s.lang = host.settings().lang;
    host.change(s);
    LOG("Einstellungen zurückgesetzt", "Settings reset");
  } else if (server.arg("what") == "sats") {
    host.resetSats();
    LOG("Satellitenliste zurückgesetzt", "Satellite list reset");
  } else {
    server.send(400, "text/plain", "what");
    return;
  }
  result("ok");
}

void sendStatus() {
  const bool on = net::online();
  const time_t t = time(nullptr);
  String j = "{" + names::json() + ",\"online\":" + (on ? 1 : 0) + ",\"ssid\":" + quote(on ? WiFi.SSID() : String()) +
             ",\"ip\":\"" + (on ? WiFi.localIP().toString() : String()) + "\",\"rssi\":" + (on ? WiFi.RSSI() : 0) +
             ",\"ap\":" + (net::apOn() ? 1 : 0) + ",\"appass\":" + (net::apPass().length() ? 1 : 0) +
             ",\"fps\":" + String(host.fps(), 1) + ",\"heap\":" + ESP.getFreeHeap() / 1024 + ",\"up\":" + millis() / 1000 +
             ",\"v\":\"" FIRMWARE_VERSION "\",\"time\":" + (t > 1750000000 ? long(t) : 0L) + ",\"nets\":[";
  for (int i = 0; i < net::count(); i++) j += (i ? "," : "") + quote(net::ssid(i));
  json(j + "]}");
}

// Erster Aufruf startet die Suche, weitere (mit ?poll) holen das Ergebnis ab
void sendScan() {
  if (!server.hasArg("poll")) net::startScan();
  if (net::scanning()) { json("{\"running\":1}"); return; }
  String j = "{\"running\":0,\"networks\":[";
  for (int i = 0; i < net::foundCount(); i++) {
    const net::Found& f = net::found(i);
    j += String(i ? "," : "") + "{\"ssid\":" + quote(f.ssid) + ",\"rssi\":" + f.rssi + ",\"open\":" + (f.open ? 1 : 0) + "}";
  }
  json(j + "]}");
}

void reconnectSoon() { reconnectPending = true; reconnectAt = millis() + 500; }   // erst antworten

void postWifi() {
  String ssid = server.arg("ssid");
  ssid.trim();
  if (!net::validNet(ssid, server.arg("pw"))) { result("invalid"); return; }
  if (!net::add(ssid, server.arg("pw"))) { result("full"); return; }
  result("ok");
  reconnectSoon();
}

void postWifiDelete() {
  const String ssid = server.arg("ssid");
  const bool current = net::online() && WiFi.SSID() == ssid;
  if (!net::remove(ssid)) { result("notfound"); return; }
  result("ok");
  if (current) reconnectSoon();
}
}  // namespace

void begin(const Host& h) {
  host = h;
  static const char* HEADERS[] = {"Origin"};
  server.collectHeaders(HEADERS, 1);
  server.on("/", HTTP_GET, [] {
    server.sendHeader("Content-Encoding", "gzip");
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char*>(PAGE_GZ), PAGE_GZ_LEN);
  });
  server.on("/font.woff2", HTTP_GET, [] {
    server.sendHeader("Cache-Control", "max-age=31536000");
    server.send_P(200, "font/woff2", reinterpret_cast<const char*>(FONT_WOFF2), FONT_WOFF2_LEN);
  });
  server.on("/api/config", HTTP_GET, [] { sendConfig(); });
  server.on("/api/sats", HTTP_GET, sendSats);
  server.on("/api/frame", HTTP_GET, sendFrame);
  server.on("/api/log", HTTP_GET, [] { json(logbuf::json(strtoul(server.arg("since").c_str(), nullptr, 10))); });
  server.on("/api/status", HTTP_GET, sendStatus);
  server.on("/api/scan", HTTP_GET, sendScan);
  post("/api/config", postConfig);
  post("/api/sats", [] { result(host.command(server.arg("cmd").c_str(), server.arg("id").c_str(), server.arg("on").c_str())); });
  post("/api/key", postKey);
  post("/api/time", postTime);
  post("/api/reset", postReset);
  post("/api/wifi", postWifi);
  post("/api/wifi/delete", postWifiDelete);
  post("/api/appass", [] { result(net::setApPass(server.arg("pw")) ? "ok" : "invalid"); });
  post("/api/host", [] { result(names::set(server.arg("name")) ? "ok" : "badname"); });
  server.onNotFound([] {
    if (!net::apOn()) { server.send(404, "text/plain", "404"); return; }
    // Setup-WLAN: das Handy fragt fremde Adressen ab und öffnet dann von selbst diese Seite
    server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
    server.send(302, "text/plain", "");
  });
  server.begin();
}

void loop() {
  server.handleClient();
  if (reconnectPending && int32_t(millis() - reconnectAt) >= 0) {
    reconnectPending = false;
    net::reconnect();
  }
}
}  // namespace web
