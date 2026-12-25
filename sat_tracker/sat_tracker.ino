// Satelliten-Tracker für das LILYGO T-Display-S3 (ESP32-S3, 1,9"-Display 170x320).
//
//   orbit.*     Bahnrechnung, Überflüge     view.*      Ansichten
//   tracker.*   ein Satellit                gfx.*       Zeichnen, font.h Schrift
//   fleet.*     alle Satelliten             texts.h     Texte deutsch und englisch
//   gp.*        Bahndaten lesen             fetch.*     Bahndaten laden
//   planner.*   wann geladen wird           store.*     Bahndaten im Flash
//   presets.h   Vorauswahl
//
// Vorläufiger Stand ohne WLAN-Einrichtung: Ohne Netz läuft die Uhr kurz vor einem Überflug aus den Beispieldaten los.
// BOOT kurz: nächster Satellit
// KEY  kurz: nächste Ansicht · lang: Auto-Modus, zeigt immer den nächsten Überflug
#include <WiFi.h>
#include <atomic>
#include <time.h>
#include "lgfx_config.h"
#include "button.h"
#include "config.h"
#include "fetch.h"
#include "fleet.h"
#include "planner.h"
#include "presets.h"
#include "store.h"
#include "view.h"

static LGFX      lcd;
static View      view;
static Button    bootButton(board::BTN_BOOT);
static Button    keyButton(board::BTN_KEY);
static uint16_t* frame = nullptr;

// Die Rechen-Task hält fleetLock, solange sie rechnet, das kann dauern. Die Anzeige wartet nie darauf:
// Sie liest nur die Kopie shared (viewLock, stets kurz) und meldet Tastendrücke über die Zähler.
static Fleet             fleet;
static Snapshot          shared;
static Planner           planner;         // gehört der Lade-Task
static SemaphoreHandle_t fleetLock, viewLock;
static std::atomic<int>  wantNext{0}, wantAuto{0};

struct Locked {
  explicit Locked(SemaphoreHandle_t l) : lock(l) { xSemaphoreTake(lock, portMAX_DELAY); }
  ~Locked() { xSemaphoreGive(lock); }
  SemaphoreHandle_t lock;
};

static bool clockSet() { return time(nullptr) > 1750000000; }

static double nowUtc() {
  if (!clockSet()) return SAMPLE_START + millis() / 1000.0;
  timeval tv;
  gettimeofday(&tv, nullptr);
  return tv.tv_sec + tv.tv_usec / 1e6;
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

// Bahnrechnung, damit die Anzeige nie warten muss
static void computeTask(void*) {
  for (;;) {
    bool busy;
    Snapshot s;
    {
      Locked l(fleetLock);
      for (int n = wantNext.exchange(0); n > 0; n--) fleet.next();
      if (wantAuto.exchange(0) & 1) fleet.setAutomatic(!fleet.automatic());
      fleet.work(nowUtc(), 40);
      busy = fleet.searching();
      s = fleet.view();
    }
    {
      Locked l(viewLock);
      shared = s;
    }
    vTaskDelay(pdMS_TO_TICKS(busy ? 2 : 100));
  }
}

static void loadTask(void*) {
  static Fleet::Entry copy[Fleet::MAX];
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
    const Fetch result = fetchGp(id, e, status);
    Serial.printf("Bahndaten %lu: %s (%d)\n", (unsigned long)id, result == Fetch::Ok ? "geladen" : "Fehler", status);
    planner.done(id, result, nowUtc());
    store::save(planner);
    if (result != Fetch::Ok) continue;
    int n;
    {
      Locked l(fleetLock);
      fleet.setData(e, false);
      n = fleet.count();
      for (int i = 0; i < n; i++) copy[i] = fleet.entry(i);
    }
    store::save(copy, n);                 // Schreiben in den Flash dauert, darum ohne Sperre
  }
}

// Rechenzeit auf dem Board, für die serielle Konsole
static void benchmark() {
  Satellite s;
  Site site;
  s.load(fleet.entry(0).data);
  double e = 0;
  uint32_t t = micros();
  for (int i = 0; i < 200; i++) s.elevation(s.epoch() + i * 60, site, e);
  Serial.printf("Position: %.0f us\n", (micros() - t) / 200.0);
  PassFinder f;
  site.lat = 52.52, site.lon = 13.405;
  t = micros();
  f.start(s, site, s.epoch(), 10);
  while (f.step(100) == PassFinder::Running) {}
  Serial.printf("Ueberflugsuche: %.0f ms\n", (micros() - t) / 1000.0);
}

void setup() {
  Serial.begin(115200);
  pinMode(board::LCD_POWER, OUTPUT);      // Display-Versorgung einschalten
  digitalWrite(board::LCD_POWER, HIGH);
  setenv("TZ", TIMEZONE, 1);
  tzset();

  lcd.init();
  lcd.setRotation(1);
  lcd.fillScreen(TFT_BLACK);
  lcd.setBrightness(200);
  frame = static_cast<uint16_t*>(heap_caps_malloc(View::W * View::H * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!frame) Serial.println("FEHLER: kein Speicher fuer das Bild");
  bootButton.begin();
  keyButton.begin();
  Serial.println("Satelliten-Tracker " FIRMWARE_VERSION);

  fleetLock = xSemaphoreCreateMutex();
  viewLock = xSemaphoreCreateMutex();
  if (!store::load(fleet, planner)) fleet.loadPresets();
  if (fleet.count()) benchmark();
  Site site;
  site.lat = 52.52, site.lon = 13.405, site.alt = 40;   // Berlin, bis man den Standort einstellen kann
  fleet.setSite(site);
  view.utcOffset = utcOffset;
  // Gezeichnet wird auf Kern 1, gerechnet und geladen auf Kern 0
  xTaskCreatePinnedToCore(computeTask, "bahn", 8192, nullptr, 1, nullptr, 0);
  xTaskCreatePinnedToCore(loadTask, "laden", 12288, nullptr, 1, nullptr, 0);
}

void loop() {
  const uint32_t now = millis();
  switch (keyButton.poll(now)) {
    case ButtonEvent::Short: view.screen = Screen((view.screen + 1) % SCREEN_COUNT); break;
    case ButtonEvent::Long:
    case ButtonEvent::VeryLong: wantAuto++; break;
    default: break;
  }
  if (bootButton.poll(now) == ButtonEvent::Short) wantNext++;

  static uint32_t last = 0;
  if (!frame || now - last < FRAME_MS) { delay(1); return; }
  last = now;
  static Snapshot s;
  {
    Locked l(viewLock);
    s = shared;
  }
  view.render(s, now, frame);
  lcd.pushImage(0, 0, View::W, View::H, reinterpret_cast<const lgfx::rgb565_t*>(frame));

  static uint32_t frames = 0, since = 0;
  frames++;
  if (now - since >= 10000) {
    Serial.printf("%.1f Bilder/s, frei %u KB\n", frames * 1000.0f / (now - since), unsigned(ESP.getFreeHeap() / 1024));
    frames = 0;
    since = now;
  }
}
