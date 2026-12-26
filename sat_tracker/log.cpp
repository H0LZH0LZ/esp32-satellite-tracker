#include "log.h"
#include <stdarg.h>
#include <time.h>
#include "settings.h"

namespace {
constexpr int LINES = 80, WIDTH = 120;
struct Line { int32_t at; char text[WIDTH]; };   // at < 0: Sekunden seit dem Start, Uhrzeit war noch unbekannt
Line     lines[LINES];
uint32_t seq = 0;
bool     en = false;
SemaphoreHandle_t lock;
}  // namespace

void logbuf::begin() { lock = xSemaphoreCreateMutex(); }
void logbuf::english(bool on) { en = on; }

void logbuf::add(const char* deText, const char* enText, ...) {
  char text[WIDTH];
  va_list a;
  va_start(a, enText);
  vsnprintf(text, sizeof text, en ? enText : deText, a);
  va_end(a);
  // Am Ende abgeschnittene Umlaute würden das JSON ungültig machen
  for (int n = strlen(text); n > 0 && n == WIDTH - 1 && (text[n - 1] & 0x80); ) text[--n] = 0;
  const time_t t = time(nullptr);
  xSemaphoreTake(lock, portMAX_DELAY);
  Line& l = lines[seq++ % LINES];
  l.at = t > 1750000000 ? int32_t(t) : -int32_t(millis() / 1000) - 1;
  strcpy(l.text, text);
  xSemaphoreGive(lock);
  Serial.println(text);
}

String logbuf::json(uint32_t since) {
  String j;
  j.reserve(4096);
  char text[WIDTH * 2 + 8];
  xSemaphoreTake(lock, portMAX_DELAY);
  if (since > seq) since = 0;             // das Board wurde neu gestartet
  if (seq - since > uint32_t(LINES)) since = seq - LINES;
  j = "{\"seq\":" + String(seq) + ",\"l\":[";
  for (uint32_t i = since; i < seq; i++) {
    const Line& l = lines[i % LINES];
    jsonString(text, sizeof text, 0, l.text);
    j += String(i > since ? ",[" : "[") + l.at + "," + text + "]";
  }
  xSemaphoreGive(lock);
  return j + "]}";
}
