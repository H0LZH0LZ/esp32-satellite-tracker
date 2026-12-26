// Satelliten-Tracker für das LILYGO T-Display-S3 (ESP32-S3, 1,9"-Display 170x320).
//
//   orbit.*     Bahnrechnung, Überflüge     view.*      Ansichten
//   tracker.*   ein Satellit                gfx.*       Zeichnen, font.h Schrift
//   fleet.*     alle Satelliten             texts.h     Texte deutsch und englisch
//   gp.*        Bahndaten lesen             fetch.*     Bahndaten laden
//   planner.*   wann geladen wird           store.*     alles Gespeicherte
//   settings.*  Einstellungen               presets.h   Vorauswahl
//   net.*       WLAN                        web.*       Webseite, webpage.h erzeugt aus web/index.html
//   api.*       Schnittstelle für Webseite und Demo     log.*  Protokoll
//
// BOOT kurz: nächster Satellit · lang: WLAN-Info anzeigen, Setup-WLAN öffnen
// KEY  kurz: nächste Ansicht   · lang: Auto-Modus · 2 s halten: Rotlicht
//
// Aufgaben: loop() zeichnet auf Kern 1. Auf Kern 0 laufen "bahn" (rechnet), "laden" (CelesTrak) und "web" (WLAN, Webserver).
#include <WiFi.h>
#include <atomic>
#include <time.h>
#include "lgfx_config.h"
#include "api.h"
#include "button.h"
#include "config.h"
#include "fetch.h"
#include "fleet.h"
#include "log.h"
#include "names.h"
#include "net.h"
#include "planner.h"
#include "presets.h"
#include "store.h"
#include "view.h"
#include "web.h"

static LGFX      lcd;
static View      view;
static Button    bootButton(board::BTN_BOOT);
static Button    keyButton(board::BTN_KEY);
static uint16_t* frame = nullptr;

struct Locked {
  explicit Locked(SemaphoreHandle_t l) : lock(l) { xSemaphoreTake(lock, portMAX_DELAY); }
  ~Locked() { xSemaphoreGive(lock); }
  SemaphoreHandle_t lock;
};

// fleetLock: Die Rechen-Task hält es, solange sie rechnet, das kann dauern. Die Anzeige nimmt es nie.
static SemaphoreHandle_t fleetLock;
static Fleet             fleet;
static Planner           planner;

// stateLock: stets nur für eine kurze Kopie. Wer beide braucht, nimmt fleetLock zuerst.
static SemaphoreHandle_t stateLock;
static Snapshot          shared;
static Overview          sharedOverview;
static Settings          settings;
static NetInfo           netInfo;
static bool              settingsDirty = false;
static uint32_t          settingsAt = 0;

static std::atomic<bool> satsDirty{false};           // Liste im Flash ist veraltet
static std::atomic<int>  wantNext{0}, wantAuto{0};   // Tastendrücke für die Rechen-Task
static QueueHandle_t     keys;                       // Tasten von der Webseite
static std::atomic<float> fpsNow{0};

// Live-Bild: Die Webseite bestellt es, loop() packt das nächste Bild in packed
static uint8_t*          packed = nullptr;
static size_t            packedSize = 0;
static std::atomic<bool> wantFrame{false};
static SemaphoreHandle_t frameReady;

static bool clockSet() { return time(nullptr) > 1750000000; }

static double nowUtc() {
  if (!clockSet()) return SAMPLE_START + millis() / 1000.0;   // ohne Uhrzeit: Vorführung mit den Beispieldaten
  timeval tv;
  gettimeofday(&tv, nullptr);
  return tv.tv_sec + tv.tv_usec / 1e6;
}

static Settings getSettings() {
  Locked l(stateLock);
  return settings;
}

static void changeSettings(const Settings& s) {
  Locked l(stateLock);
  settings = s;
  settingsDirty = true;
  settingsAt = millis();
}

static int utcOffset(double t) {
  const time_t u = time_t(t);
  tm a, b;
  localtime_r(&u, &a);
  gmtime_r(&u, &b);
  int days = a.tm_yday - b.tm_yday;
  if (days > 1) days = -1;                // Jahreswechsel
  if (days < -1) days = 1;
  return days * 86400 + (a.tm_hour - b.tm_hour) * 3600 + (a.tm_min - b.tm_min) * 60;
}

static PassFilter filterOf(const Settings& s) {
  PassFilter f;
  f.minEl = s.minEl;
  f.onlyVisible = s.onlyVisible;
  return f;
}

static Site siteOf(const Settings& s) {
  Site p;
  p.lat = s.lat, p.lon = s.lon, p.alt = s.alt;
  return p;
}

// Bahnrechnung, damit die Anzeige nie warten muss
static void computeTask(void*) {
  Settings used = getSettings();
  {
    Locked l(fleetLock);
    fleet.setSite(siteOf(used));
    fleet.setFilter(filterOf(used));
    const int i = fleet.find(used.sat);
    if (i >= 0) fleet.select(i);
    fleet.setAutomatic(used.automatic);
  }
  for (;;) {
    const Settings s = getSettings();
    bool busy, automatic;
    uint32_t sat;
    static Snapshot snap;
    static Overview over;
    {
      Locked l(fleetLock);
      if (s.lat != used.lat || s.lon != used.lon || s.alt != used.alt) fleet.setSite(siteOf(s));
      if (s.minEl != used.minEl || s.onlyVisible != used.onlyVisible) fleet.setFilter(filterOf(s));
      if (s.automatic != used.automatic) fleet.setAutomatic(s.automatic);
      for (int n = wantNext.exchange(0); n > 0; n--) fleet.next();
      if (wantAuto.exchange(0) & 1) fleet.setAutomatic(!fleet.automatic());
      fleet.work(nowUtc(), 40);
      busy = fleet.searching() || fleet.planning();
      snap = fleet.view();
      fleet.overview(over);
      automatic = fleet.automatic();
      sat = fleet.count() ? fleet.entry(fleet.current()).id : 0;
    }
    used = s;
    {
      Locked l(stateLock);
      shared = snap;
      sharedOverview = over;
      // Auswahl merken. Im Auto-Modus wechselt sie von selbst, das nutzt den Flash nur ab.
      if (settings.automatic == s.automatic && (settings.automatic != automatic || (!automatic && settings.sat != sat))) {
        settings.automatic = automatic;
        if (!automatic) settings.sat = sat;
        settingsDirty = true;
        settingsAt = millis();
      }
      used.automatic = automatic;
    }
    vTaskDelay(pdMS_TO_TICKS(busy ? 2 : 100));
  }
}

static void loadTask(void*) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1000));
    if (WiFi.status() != WL_CONNECTED || !clockSet()) continue;
    uint32_t id;
    {
      Locked l(fleetLock);
      id = planner.due(fleet, nowUtc());
    }
    if (!id) continue;
    Elements e;
    int status = 0;
    Fetch result = fetchGp(id, e, status);
    static Planner copy;
    {
      Locked l(fleetLock);
      if (result == Fetch::Ok) {
        if (fleet.setData(e, false)) satsDirty = true;
        else if (fleet.find(id) >= 0) result = Fetch::Failed;   // gelesen, aber die Bahn ist nicht berechenbar
      }
      planner.done(id, result, nowUtc());
      copy = planner;
    }
    store::save(copy);                    // Schreiben in den Flash dauert, darum ohne Sperre
    if (result == Fetch::Ok)            LOG("Bahndaten geladen: %s", "Orbit data loaded: %s", e.name);
    else if (result == Fetch::NotFound) LOG("CelesTrak kennt die Nummer %lu nicht", "CelesTrak does not know number %lu", (unsigned long)id);
    else if (result == Fetch::Blocked)  LOG("CelesTrak lehnt ab (403), Pause von 6 Stunden", "CelesTrak refused (403), pausing for 6 hours");
    else                                LOG("Bahndaten %lu: Fehler %d, später erneut", "Orbit data %lu: error %d, trying again later", (unsigned long)id, status);
  }
}

// ---------------------------------------------------------------- WLAN und Webseite

static void satsJson(char* out, size_t size) {
  Locked l(fleetLock);
  api::fleetJson(fleet, &planner, nowUtc(), out, size);
}

static const char* satCommand(const char* cmd, const char* id, const char* on) {
  Locked l(fleetLock);
  const char* r = api::command(fleet, cmd, id, on);
  if (!strcmp(r, "ok")) satsDirty = true;
  return r;
}

static void resetSats() {
  Locked l(fleetLock);
  fleet.restorePresets();
  satsDirty = true;
}

static size_t liveFrame(const uint8_t*& data) {
  if (!packed) return 0;
  xSemaphoreTake(frameReady, 0);          // Rest einer verpassten Bestellung verwerfen
  wantFrame = true;
  if (xSemaphoreTake(frameReady, pdMS_TO_TICKS(300)) != pdTRUE) { wantFrame = false; return 0; }
  data = packed;                          // loop() schreibt erst nach der nächsten Bestellung wieder hinein
  return packedSize;
}

static void updateNetInfo() {
  NetInfo n;
  n.online = net::online();
  n.ap = net::apOn();
  if (n.online) {
    strlcpy(n.ssid, WiFi.SSID().c_str(), sizeof n.ssid);
    strlcpy(n.ip, WiFi.localIP().toString().c_str(), sizeof n.ip);
  }
  snprintf(n.host, sizeof n.host, "%s.local", names::host().c_str());
  strlcpy(n.apName, AP_NAME, sizeof n.apName);
  strlcpy(n.apPass, net::apPass().c_str(), sizeof n.apPass);
  Locked l(stateLock);
  netInfo = n;
}

static void saveChanges(uint32_t now) {
  Settings s;
  bool save = false;
  {
    Locked l(stateLock);                  // erst nach 1,5 s Ruhe, beim Schieben eines Reglers kommen viele Werte
    if (settingsDirty && now - settingsAt > 1500) { s = settings; save = true; settingsDirty = false; }
  }
  if (save) store::save(s);
  if (!satsDirty.exchange(false)) return;
  static Fleet::Entry copy[Fleet::MAX];
  int n;
  {
    Locked l(fleetLock);
    n = fleet.count();
    for (int i = 0; i < n; i++) copy[i] = fleet.entry(i);
  }
  store::save(copy, n);
}

static std::atomic<bool> wantAp{false};

static void webTask(void*) {
  net::begin();
  web::Host h;
  h.settings = getSettings;
  h.change = changeSettings;
  h.satsJson = satsJson;
  h.command = satCommand;
  h.resetSats = resetSats;
  h.key = [](uint8_t k) { xQueueSend(keys, &k, 0); };
  h.frame = liveFrame;
  h.fps = [] { return fpsNow.load(); };
  web::begin(h);
  uint32_t infoAt = 0;
  bool hadTime = clockSet();
  for (;;) {
    const uint32_t now = millis();
    if (wantAp.exchange(false)) net::openAp(now);
    net::loop(now);
    web::loop();
    if (now - infoAt > 500) {
      infoAt = now;
      updateNetInfo();
      saveChanges(now);
      if (!hadTime && clockSet()) { hadTime = true; LOG("Uhrzeit ist da", "Time is set"); }
    }
    vTaskDelay(pdMS_TO_TICKS(4));
  }
}

// ---------------------------------------------------------------- Start, Tasten, Zeichnen

// Rechenzeit auf dem Board, für die serielle Konsole
static void benchmark() {
  Satellite s;
  Site site;
  s.load(fleet.entry(0).data);
  double e = 0;
  uint32_t t = micros();
  for (int i = 0; i < 200; i++) s.elevation(s.epoch() + i * 60, site, e);
  const float each = (micros() - t) / 200.0f;
  PassFinder f;
  site.lat = 52.52, site.lon = 13.405;
  t = micros();
  f.start(s, site, s.epoch(), 10);
  while (f.step(100) == PassFinder::Running) {}
  LOG("Rechenzeit: %.0f µs je Position, %.0f ms je Überflugsuche", "Speed: %.0f µs per position, %.0f ms per pass search", each, (micros() - t) / 1000.0f);
}

static bool     infoOn = false, infoStay = false;   // infoStay: noch kein Netz eingerichtet, also stehen lassen
static uint32_t infoSince = 0;

static void press(uint8_t k) {
  switch (k) {
    case web::KEY_BOOT:
      if (infoOn) infoOn = infoStay = false;         // erst die Info schließen
      else wantNext++;
      break;
    case web::KEY_BOOT_LONG:
      wantAp = true;
      infoOn = true;
      infoSince = millis();
      break;
    case web::KEY_KEY:
      if (infoOn) infoOn = infoStay = false;
      else view.screen = Screen((view.screen + 1) % SCREEN_COUNT);
      break;
    case web::KEY_KEY_LONG: wantAuto++; break;
    case web::KEY_RED: {
      Settings s = getSettings();
      s.red = !s.red;
      changeSettings(s);
      break;
    }
    default: break;
  }
}

static void applyDisplay(const Settings& s, bool first) {
  static int light = -1;
  static bool flip = false;
  static char tz[sizeof s.tz] = "";
  if (light != s.backlight) lcd.setBrightness(255 * (light = s.backlight) / 100);
  if (first || flip != s.flip) lcd.setRotation((flip = s.flip) ? 3 : 1);
  if (strcmp(tz, s.tz)) {
    strcpy(tz, s.tz);
    setenv("TZ", tz, 1);
    tzset();
  }
  logbuf::english(s.lang == EN);
  view.lang = Lang(s.lang);
  view.theme = s.theme;
  view.red = s.red;
  view.miles = s.miles;
  view.warnSeconds = s.warn * 60;
}

void setup() {
  Serial.begin(115200);
  pinMode(board::LCD_POWER, OUTPUT);      // Display-Versorgung einschalten
  digitalWrite(board::LCD_POWER, HIGH);
  logbuf::begin();
  fleetLock = xSemaphoreCreateMutex();
  stateLock = xSemaphoreCreateMutex();
  frameReady = xSemaphoreCreateBinary();
  keys = xQueueCreate(8, 1);

  store::load(settings);
  lcd.init();
  lcd.fillScreen(TFT_BLACK);
  applyDisplay(settings, true);
  // Beide Bilder ins PSRAM: Den internen Speicher brauchen WLAN und Verschlüsselung
  frame = static_cast<uint16_t*>(ps_malloc(View::W * View::H * 2));
  if (!frame) frame = static_cast<uint16_t*>(malloc(View::W * View::H * 2));
  packed = static_cast<uint8_t*>(ps_malloc(View::W * View::H * 3));
  bootButton.begin();
  keyButton.begin();
  LOG("Satelliten-Tracker " FIRMWARE_VERSION, "Satellite tracker " FIRMWARE_VERSION);
  if (!frame) LOG("FEHLER: kein Speicher für das Bild", "ERROR: no memory for the picture");
  if (!packed) LOG("Kein PSRAM, Live-Bild nicht möglich", "No PSRAM, live picture not available");

  if (!store::load(fleet, planner)) fleet.loadPresets();
  if (fleet.count()) benchmark();
  view.utcOffset = utcOffset;
  configTzTime(settings.tz, "pool.ntp.org", "time.google.com");
  xTaskCreatePinnedToCore(computeTask, "bahn", 8192, nullptr, 1, nullptr, 0);
  xTaskCreatePinnedToCore(loadTask, "laden", 12288, nullptr, 1, nullptr, 0);
  xTaskCreatePinnedToCore(webTask, "web", 12288, nullptr, 2, nullptr, 0);
  infoOn = infoStay = !net::anySaved();   // neu eingerichtet: zeigen, wie man das Board erreicht
}

void loop() {
  const uint32_t now = millis();
  switch (bootButton.poll(now)) {
    case ButtonEvent::Short:    press(web::KEY_BOOT); break;
    case ButtonEvent::Long:
    case ButtonEvent::VeryLong: press(web::KEY_BOOT_LONG); break;
    default: break;
  }
  switch (keyButton.poll(now)) {
    case ButtonEvent::Short:    press(web::KEY_KEY); break;
    case ButtonEvent::Long:     press(web::KEY_KEY_LONG); break;
    case ButtonEvent::VeryLong: press(web::KEY_RED); break;
    default: break;
  }
  uint8_t k;
  while (xQueueReceive(keys, &k, 0) == pdTRUE) press(k);

  static uint32_t last = 0;
  if (!frame || now - last < FRAME_MS) { delay(1); return; }
  last = now;
  static Snapshot s;
  static Overview o;
  static NetInfo n;
  {
    Locked l(stateLock);
    s = shared;
    o = sharedOverview;
    n = netInfo;
  }
  applyDisplay(getSettings(), false);
  if (infoStay && n.online) { infoStay = false; infoSince = now; }   // eingerichtet: Adresse noch kurz zeigen
  if (infoOn && !infoStay && now - infoSince > INFO_MS) infoOn = false;
  if (infoOn) view.renderInfo(s, n, frame);
  else        view.render(s, o, now, frame);
  lcd.pushImage(0, 0, View::W, View::H, reinterpret_cast<const lgfx::rgb565_t*>(frame));
  if (packed && wantFrame.exchange(false)) {
    packedSize = api::packFrame(frame, View::W * View::H, packed);
    xSemaphoreGive(frameReady);
  }

  static uint32_t frames = 0, since = 0;
  frames++;
  if (now - since >= 5000) {
    fpsNow = frames * 1000.0f / (now - since);
    frames = 0;
    since = now;
  }
}
