// Satelliten-Tracker für das LILYGO T-Display-S3 (ESP32-S3, 1,9"-Display 170x320).
//
//   orbit.*     Bahnrechnung, Überflüge     view.*      Ansichten
//   tracker.*   ein Satellit im Blick       gfx.*       Zeichnen, font.h Schrift
//   sample.h    Beispieldaten               texts.h     Texte deutsch und englisch
//
// Vorläufiger Stand ohne WLAN: Die Uhr beginnt kurz vor einem Überflug aus den Beispieldaten.
// KEY kurz: nächste Ansicht · BOOT kurz: zum nächsten Überflug springen (nur solange es Beispieldaten sind)
#include <time.h>
#include "lgfx_config.h"
#include "button.h"
#include "config.h"
#include "sample.h"
#include "view.h"

static LGFX      lcd;
static View      view;
static Button    bootButton(board::BTN_BOOT);
static Button    keyButton(board::BTN_KEY);
static uint16_t* frame = nullptr;

// Die Rechen-Task gehört dem Tracker, die Anzeige bekommt nur Kopien des Ergebnisses
static Tracker           tracker;
static Snapshot          shared;
static SemaphoreHandle_t lock;
static double            clockBase = 0;   // Uhrzeit bei millis() == clockAt
static uint32_t          clockAt = 0;

static double nowUtc() {                  // nur mit gehaltener Sperre aufrufen
  return clockBase + (millis() - clockAt) / 1000.0;
}

static void setClock(double t) {
  xSemaphoreTake(lock, portMAX_DELAY);
  clockBase = t;
  clockAt = millis();
  xSemaphoreGive(lock);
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

static void compute(void*) {
  for (;;) {
    xSemaphoreTake(lock, portMAX_DELAY);
    const double now = nowUtc();
    xSemaphoreGive(lock);
    tracker.work(now, 40);
    xSemaphoreTake(lock, portMAX_DELAY);
    shared = tracker.snapshot();
    xSemaphoreGive(lock);
    vTaskDelay(pdMS_TO_TICKS(tracker.snapshot().state == PassFinder::Running ? 2 : 100));
  }
}

// Rechenzeit auf dem Board, für die serielle Konsole
static void benchmark() {
  Satellite s;
  Site site;
  s.load(SAMPLE_LINE1, SAMPLE_LINE2);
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
  benchmark();

  lock = xSemaphoreCreateMutex();
  Site site;
  site.lat = 52.52, site.lon = 13.405, site.alt = 40;   // Berlin
  tracker.load(SAMPLE_NAME, SAMPLE_LINE1, SAMPLE_LINE2, true);
  tracker.setSite(site);
  view.utcOffset = utcOffset;
  setClock(SAMPLE_START);
  xTaskCreatePinnedToCore(compute, "bahn", 8192, nullptr, 1, nullptr, 0);   // gezeichnet wird auf Kern 1
}

void loop() {
  const uint32_t now = millis();
  static Snapshot s;
  if (keyButton.poll(now) == ButtonEvent::Short) view.screen = Screen((view.screen + 1) % SCREEN_COUNT);
  if (bootButton.poll(now) == ButtonEvent::Short && s.state == PassFinder::Found) {
    if (s.now < s.pass.rise - 15) setClock(s.pass.rise - 10);
    else setClock(s.pass.set + 1);        // läuft schon: weiter zum nächsten
  }

  static uint32_t last = 0;
  if (!frame || now - last < FRAME_MS) { delay(1); return; }
  last = now;
  xSemaphoreTake(lock, portMAX_DELAY);
  s = shared;
  xSemaphoreGive(lock);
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
