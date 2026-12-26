#include "settings.h"
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {
bool number(const char* s, double min, double max, double& out) {
  char* end;
  const double v = strtod(s, &end);
  if (end == s || *end || !(v >= min && v <= max)) return false;
  out = v;
  return true;
}
bool integer(const char* s, int min, int max, int& out) {
  double v;
  if (!number(s, min, max, v)) return false;
  out = int(lround(v));
  return true;
}
bool flag(const char* s, bool& out) {
  if (strcmp(s, "0") && strcmp(s, "1")) return false;
  out = *s == '1';
  return true;
}
template <size_t N> bool text(const char* s, char (&out)[N]) {
  if (strlen(s) >= N) return false;
  for (const char* p = s; *p; p++) if (uint8_t(*p) < 0x20) return false;
  strcpy(out, s);
  return true;
}
bool tzRule(const char* s) {              // nur Zeichen, die in POSIX-Regeln vorkommen
  if (!isalpha((unsigned char)*s)) return false;
  for (; *s; s++) if (!isalnum((unsigned char)*s) && !strchr("+-,./:", *s)) return false;
  return true;
}
size_t add(char* out, size_t size, size_t n, const char* format, ...) {
  if (n >= size) return n;
  va_list a;
  va_start(a, format);
  const int k = vsnprintf(out + n, size - n, format, a);
  va_end(a);
  return n + size_t(k) < size ? n + k : size - 1;
}
}  // namespace

bool Settings::set(const char* k, const char* v) {
  const auto is = [k](const char* name) { return !strcmp(k, name); };
  int i;
  if (is("lang"))   { if (strcmp(v, "de") && strcmp(v, "en")) return false; lang = *v == 'e' ? EN : DE; return true; }
  if (is("lat"))    return number(v, -90, 90, lat);
  if (is("lon"))    return number(v, -180, 180, lon);
  if (is("alt"))    return integer(v, -500, 9000, alt);
  if (is("place"))  return text(v, place);
  if (is("zone"))   return text(v, zone);
  if (is("tz"))     return tzRule(v) && text(v, tz);
  if (is("minel"))  return integer(v, 0, 80, minEl);
  if (is("only"))   return flag(v, onlyVisible);
  if (is("warn"))   return integer(v, 0, 30, warn);
  if (is("miles"))  return flag(v, miles);
  if (is("theme"))  { if (!integer(v, 0, THEME_COUNT - 1, i)) return false; theme = uint8_t(i); return true; }
  if (is("red"))    return flag(v, red);
  if (is("light"))  return integer(v, 5, 100, backlight);
  if (is("flip"))   return flag(v, flip);
  if (is("auto"))   return flag(v, automatic);
  if (is("sat"))    { double d; if (!number(v, 0, 999999999, d)) return false; sat = uint32_t(d); return true; }
  return false;
}

size_t Settings::save(char* out, size_t size) const {
  return add(out, size, 0,
    "lang=%s\nlat=%.5f\nlon=%.5f\nalt=%d\nplace=%s\nzone=%s\ntz=%s\nminel=%d\nonly=%d\nwarn=%d\nmiles=%d\ntheme=%d\nred=%d\n"
    "light=%d\nflip=%d\nauto=%d\nsat=%lu\n",
    lang == EN ? "en" : "de", lat, lon, alt, place, zone, tz, minEl, onlyVisible, warn, miles, theme, red, backlight, flip, automatic,
    (unsigned long)sat);
}

void Settings::load(const char* s) {
  char line[80];
  while (*s) {
    const size_t n = strcspn(s, "\n");
    if (n < sizeof line) {
      memcpy(line, s, n);
      line[n] = 0;
      if (char* eq = strchr(line, '=')) { *eq = 0; set(line, eq + 1); }   // Unbekanntes und Ungültiges überspringen
    }
    s += n + (s[n] == '\n');
  }
}

size_t jsonString(char* out, size_t size, size_t n, const char* s) {
  n = add(out, size, n, "\"");
  for (; *s; s++) {
    const uint8_t c = uint8_t(*s);
    if (c == '"' || c == '\\') n = add(out, size, n, "\\%c", c);
    else if (c < 0x20) n = add(out, size, n, "\\u%04x", c);
    else n = add(out, size, n, "%c", c);
  }
  return add(out, size, n, "\"");
}

size_t Settings::json(char* out, size_t size) const {
  size_t n = add(out, size, 0, "{\"lang\":\"%s\",\"lat\":%.5f,\"lon\":%.5f,\"alt\":%d,\"place\":", lang == EN ? "en" : "de", lat, lon, alt);
  n = jsonString(out, size, n, place);
  n = add(out, size, n, ",\"zone\":");
  n = jsonString(out, size, n, zone);
  n = add(out, size, n, ",\"tz\":");
  n = jsonString(out, size, n, tz);
  return add(out, size, n,
    ",\"minel\":%d,\"only\":%d,\"warn\":%d,\"miles\":%d,\"theme\":%d,\"red\":%d,\"light\":%d,\"flip\":%d,\"auto\":%d,\"sat\":%lu}",
    minEl, onlyVisible, warn, miles, theme, red, backlight, flip, automatic, (unsigned long)sat);
}

bool Settings::operator==(const Settings& o) const {
  char a[512], b[512];
  save(a, sizeof a);
  o.save(b, sizeof b);
  return !strcmp(a, b);
}
