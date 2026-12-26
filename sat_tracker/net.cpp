#include "net.h"
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include "config.h"
#include "log.h"

namespace net {
namespace {
constexpr uint32_t JOIN_MS = 15000, LOST_MS = 10000, RETRY_MS = 60000, AP_LINGER_MS = 60000, AP_OPEN_MS = 300000;
constexpr int MAX_FOUND = 20;

enum class State : uint8_t { Idle, Scan, Join, Online };

struct Net { String ssid, pass; };
Net       nets[MAX_NETS];
int       netCount = 0;
String    apPassword;
Found     results[MAX_FOUND];
int       resultCount = 0;
bool      scanRunning = false, ap = false;
State     state = State::Idle;
int       order[MAX_NETS], orderCount = 0, orderPos = 0;
uint32_t  since = 0, apUntil = 0;   // apUntil 0 = Setup-WLAN bleibt offen
DNSServer dns;

void save() {
  Preferences p;
  p.begin("sat-wifi");
  p.clear();
  p.putUChar("n", netCount);
  p.putString("ap", apPassword);
  for (int i = 0; i < netCount; i++) {
    p.putString(("s" + String(i)).c_str(), nets[i].ssid);
    p.putString(("p" + String(i)).c_str(), nets[i].pass);
  }
  p.end();
}

void load() {
  Preferences p;
  p.begin("sat-wifi");
  netCount   = min<int>(p.getUChar("n", 0), MAX_NETS);
  apPassword = p.getString("ap", "");
  for (int i = 0; i < netCount; i++) {
    nets[i].ssid = p.getString(("s" + String(i)).c_str(), "");
    nets[i].pass = p.getString(("p" + String(i)).c_str(), "");
  }
  p.end();
}

int find(const String& ssid) {
  for (int i = 0; i < netCount; i++) if (nets[i].ssid == ssid) return i;
  return -1;
}

void apStart() {
  if (ap) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_NAME, apPassword.length() ? apPassword.c_str() : nullptr);
  dns.start(53, "*", WiFi.softAPIP());
  ap = true;
  LOG("Setup-WLAN „%s“ offen: http://%s", "Setup Wi-Fi “%s” open: http://%s", AP_NAME, WiFi.softAPIP().toString().c_str());
}

void apStop() {
  if (!ap) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  ap = false;
  LOG("Setup-WLAN geschlossen", "Setup Wi-Fi closed");
}

void joinNext(uint32_t now) {
  since = now;
  if (orderPos >= orderCount) {            // keins erreichbar: Setup-WLAN auf, später neu versuchen
    WiFi.disconnect();
    state   = State::Idle;
    apUntil = 0;
    apStart();
    return;
  }
  const Net& n = nets[order[orderPos++]];
  state = State::Join;
  LOG("Verbinde mit „%s“", "Connecting to “%s”", n.ssid.c_str());
  WiFi.begin(n.ssid.c_str(), n.pass.length() ? n.pass.c_str() : nullptr);
}

// Stärkstes Netz zuerst; nicht gefundene (versteckte) zuletzt
void sortNets() {
  int rssi[MAX_NETS];
  orderCount = netCount;
  orderPos   = 0;
  for (int i = 0; i < netCount; i++) {
    rssi[i] = -1000;
    for (int k = 0; k < resultCount; k++)
      if (results[k].ssid == nets[i].ssid) rssi[i] = max(rssi[i], results[k].rssi);
    int j = i;
    for (; j > 0 && rssi[order[j - 1]] < rssi[i]; j--) order[j] = order[j - 1];
    order[j] = i;
  }
}

void pollScan(uint32_t now) {
  if (!scanRunning) return;
  const int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return;
  scanRunning = false;
  resultCount = 0;
  for (int i = 0; i < n; i++) {
    const String s = WiFi.SSID(i);
    if (!s.length()) continue;
    int k = 0;
    while (k < resultCount && results[k].ssid != s) k++;     // Repeater: nur das stärkste Signal
    if (k == MAX_FOUND) continue;
    if (k == resultCount) results[resultCount++] = {s, WiFi.RSSI(i), WiFi.encryptionType(i) == WIFI_AUTH_OPEN};
    else if (WiFi.RSSI(i) > results[k].rssi) results[k].rssi = WiFi.RSSI(i);
  }
  WiFi.scanDelete();
  if (state == State::Scan) { sortNets(); joinNext(now); }
}
}  // namespace

void startScan() {
  if (scanRunning || state == State::Join) return;           // beim Verbinden sucht der Chip nicht
  WiFi.scanDelete();
  WiFi.scanNetworks(true);
  scanRunning = true;
}

void reconnect() {
  const uint32_t now = millis();
  if (!netCount) { WiFi.disconnect(); state = State::Idle; apUntil = 0; apStart(); return; }
  WiFi.disconnect();
  state = State::Scan;
  since = now;
  startScan();
}

void begin() {
  load();
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false);
  WiFi.setHostname(HOSTNAME);
  WiFi.mode(WIFI_STA);
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  reconnect();
}

void loop(uint32_t now) {
  if (ap) dns.processNextRequest();
  pollScan(now);

  const bool connected = WiFi.status() == WL_CONNECTED;
  switch (state) {
    case State::Join:
      if (connected) {
        state = State::Online;
        since = now;
        LOG("Verbunden: http://%s.local oder http://%s", "Connected: http://%s.local or http://%s", HOSTNAME, WiFi.localIP().toString().c_str());
        // Noch kurz offen lassen, damit die Seite im Setup-WLAN die neue Adresse zeigen kann
        if (ap) apUntil = (now + AP_LINGER_MS) | 1;
      } else if (now - since > JOIN_MS) {
        joinNext(now);
      }
      break;
    case State::Online:
      if (connected) since = now;
      else if (now - since > LOST_MS) { LOG("WLAN verloren", "Wi-Fi lost"); reconnect(); }
      break;
    case State::Idle:                     // Setup-WLAN: nicht stören, solange jemand verbunden ist
      if (netCount && now - since > RETRY_MS && !WiFi.softAPgetStationNum()) reconnect();
      break;
    case State::Scan:
      if (!scanRunning) startScan();
      break;
  }
  if (ap && apUntil && int32_t(now - apUntil) >= 0) {
    if (state == State::Online) apStop();
    apUntil = 0;
  }
}

bool online() { return state == State::Online && WiFi.status() == WL_CONNECTED; }
bool apOn()   { return ap; }

String apPass() { return apPassword; }
bool setApPass(const String& pw) {
  if (pw.length() && (pw.length() < 8 || pw.length() > 63)) return false;
  apPassword = pw;                        // gilt ab dem nächsten Öffnen, sonst flöge man jetzt hinaus
  save();
  return true;
}

void openAp(uint32_t now) {
  if (ap) return;
  apStart();
  apUntil = (now + AP_OPEN_MS) | 1;
}

bool anySaved() {
  Preferences p;
  if (!p.begin("sat-wifi", true)) return false;
  const bool any = p.getUChar("n", 0) > 0;
  p.end();
  return any;
}
int    count() { return netCount; }
String ssid(int i) { return nets[i].ssid; }

bool validNet(const String& s, const String& pw) {
  return s.length() >= 1 && s.length() <= 32 && (!pw.length() || (pw.length() >= 8 && pw.length() <= 63));
}

bool add(const String& s, const String& pw) {
  int i = find(s);
  if (i < 0) {
    if (netCount == MAX_NETS) return false;
    i = netCount++;
  }
  nets[i] = {s, pw};
  save();
  return true;
}

bool remove(const String& s) {
  const int i = find(s);
  if (i < 0) return false;
  for (int j = i; j + 1 < netCount; j++) nets[j] = nets[j + 1];
  nets[--netCount] = Net();
  save();
  return true;
}

bool         scanning()   { return scanRunning; }
int          foundCount() { return resultCount; }
const Found& found(int i) { return results[i]; }
}  // namespace net
