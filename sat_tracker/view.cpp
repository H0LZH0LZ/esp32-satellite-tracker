#include "view.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "font.h"
#include "worldmap.h"

namespace {
//                      bg             panel          disc           grid           rim            text           dim
constexpr Palette DARK  = {rgb(0x000000), rgb(0x020A08), rgb(0x000B03), rgb(0x1C6B38), rgb(0x2E9A52), rgb(0xF4F7F5), rgb(0x7D9488),
                           rgb(0x3DF07A), rgb(0xFFC93C), rgb(0x6FA8FF), rgb(0xFF6B5E),   // green yellow blue red
                           rgb(0x0B2E4A), rgb(0x2F7A3F), rgb(0x040D18), rgb(0x123420)};  // seaDay landDay seaNight landNight
constexpr Palette LIGHT = {rgb(0xE4EBE6), rgb(0xFFFFFF), rgb(0xFFFFFF), rgb(0x8CB79A), rgb(0x2C7D47), rgb(0x0B1510), rgb(0x55675C),
                           rgb(0x0A7D35), rgb(0xB25E00), rgb(0x2B5FD0), rgb(0xC62828),
                           rgb(0xD3E6F3), rgb(0x8FC79A), rgb(0x8FA5B5), rgb(0x5C8A6A)};
// Rotlicht: nur der rote Kanal, damit die Augen an die Dunkelheit gewöhnt bleiben
constexpr Palette NIGHT = {rgb(0x000000), rgb(0x080000), rgb(0x080000), rgb(0x500000), rgb(0x800000), rgb(0xE00000), rgb(0x880000),
                           rgb(0xB00000), rgb(0xFF0000), rgb(0x780000), rgb(0xFF0000),
                           rgb(0x200000), rgb(0x580000), rgb(0x080000), rgb(0x280000)};
constexpr float CX = 87, CY = 85, R = 80;
constexpr float RAD = 0.017453293f;
constexpr size_t LINE = 64;

// n-ter Eintrag einer mit ; getrennten Liste
void item(char* out, const char* list, int n) {
  while (n && *list) if (*list++ == ';') n--;
  size_t i = 0;
  while (*list && *list != ';' && i < 15) out[i++] = *list++;
  out[i] = 0;
}

void sky(float az, float el, float& x, float& y) {   // Norden oben, Osten rechts, Zenit in der Mitte
  const float r = R * (90 - el) / 90;
  x = CX + r * sinf(az * RAD);
  y = CY - r * cosf(az * RAD);
}

void duration(char* out, double sec, const char* dayUnit) {   // 4:05, 1:02:03 oder 2 T 03:04:05
  const long s = long(sec < 0 ? 0 : sec);
  const long d = s / 86400;
  const int h = int(s / 3600 % 24), m = int(s / 60 % 60), r = int(s % 60);
  if (d) snprintf(out, LINE, "%ld %s %02d:%02d:%02d", d, dayUnit, h, m, r);
  else if (h) snprintf(out, LINE, "%d:%02d:%02d", h, m, r);
  else snprintf(out, LINE, "%d:%02d", m, r);
}

void number(char* out, long v, Lang lang) {          // 27.600 oder 27,600
  if (v < 1000) snprintf(out, LINE, "%ld", v);
  else snprintf(out, LINE, "%ld%c%03ld", v / 1000, lang == DE ? '.' : ',', v % 1000);
}

bool up(const Snapshot& s) { return s.ok && s.look.el > 0; }
bool visibleNow(const Snapshot& s) {
  return s.ok && s.bright && s.look.sunlit && s.look.el >= VISIBLE_MIN_EL && s.sunEl <= DARK_SUN_EL;
}
}  // namespace

void View::clock(char* out, double t, bool seconds) const {
  const long s = long(fmod(local(t), 86400));
  if (seconds) snprintf(out, LINE, "%02ld:%02ld:%02ld", s / 3600, s / 60 % 60, s % 60);
  else snprintf(out, LINE, "%02ld:%02ld", s / 3600, s / 60 % 60);
}

void View::compass(char* out, float az) const {
  static const int ORDER[8] = {0, 4, 1, 5, 2, 6, 3, 7};   // N NO O SO S SW W NW
  item(out, tr(T_COMPASS), ORDER[int(floorf(az / 45 + 0.5f)) & 7]);
}

int View::ageDays(const Snapshot& s) {
  return s.now > s.epoch ? int((s.now - s.epoch) / 86400) : 0;
}

uint16_t View::ageColor(const Snapshot& s) const {
  const int d = ageDays(s);
  return d >= STALE_DAYS ? pal->red : d >= OLD_DAYS ? pal->yellow : pal->dim;
}

bool View::warning(const Snapshot& s) const {
  if (s.state != PassFinder::Found || s.pass.sight != Sight::Visible) return false;
  const double d = s.pass.visFrom - s.now;
  return d > 0 && d <= warnSeconds;
}

const char* View::none(const Snapshot& s) const {
  return tr(s.state != PassFinder::None ? T_SEARCHING : s.onlyVisible ? T_NONE_VISIBLE : T_NO_PASS);
}

// Kurz vor einem sichtbaren Überflug zählt, ab wann man ihn sieht, sonst Auf- oder Untergang
double View::countdown(const Snapshot& s) const {
  return (warning(s) ? s.pass.visFrom : s.now >= s.pass.rise ? s.pass.set : s.pass.rise) - s.now;
}

void View::pick(const Snapshot& s) {
  const bool light = theme == THEME_LIGHT || (theme == THEME_AUTO && s.now > 0 && s.sunEl > 0);
  pal = red ? &NIGHT : light ? &LIGHT : &DARK;
}

void View::render(const Snapshot& s, const Overview& o, uint32_t ms, uint16_t* px) {
  Canvas c(px, W, H);
  pick(s);
  c.fill(pal->bg);
  if (screen == SCREEN_PASS) {
    pass(c, s, ms);
  } else if (screen == SCREEN_MAP) {
    land(s, px);
    map(c, s, o, ms);
  } else if (screen == SCREEN_LIST) {
    list(c, s, o);
  } else {
    radar(c, s, ms);
    details(c, s, ms);
  }
}

// ---------------------------------------------------------------- Himmelsradar

void View::radar(Canvas& c, const Snapshot& s, uint32_t ms) {
  c.disc(CX, CY, R, pal->disc);
  c.ring(CX, CY, R / 3, 1, pal->grid, 0.55f);     // 60 Grad
  c.ring(CX, CY, R * 2 / 3, 1, pal->grid, 0.55f); // 30 Grad
  c.line(CX - R, CY, CX + R, CY, 1, pal->grid, 0.4f);
  c.line(CX, CY - R, CX, CY + R, 1, pal->grid, 0.4f);
  for (int a = 0; a < 360; a += 30) {
    const float sx = sinf(a * RAD), sy = cosf(a * RAD);
    c.line(CX + sx * (R - 4), CY - sy * (R - 4), CX + sx * R, CY - sy * R, 1, pal->rim);
  }
  c.ring(CX, CY, R, 2, pal->rim);
  char t[LINE];
  for (int i = 0; i < 4; i++) {
    static const int DX[4] = {0, 1, 0, -1}, DY[4] = {-1, 0, 1, 0};
    item(t, tr(T_COMPASS), i);
    c.text(FONT_LABEL, int(CX) + DX[i] * 68, int(CY) + DY[i] * 68 + 4, t, i ? pal->dim : pal->text, Align::Center);
  }
  clock(t, s.now, false);
  c.text(FONT_SMALL, 3, 12, t, pal->dim);
  if (s.sample) {
    c.text(FONT_LABEL, 2, 167, tr(T_SAMPLE), pal->yellow);
  } else if (s.ok) {                                 // Alter der Bahndaten, mit ! wenn sie zu alt sind
    snprintf(t, sizeof t, "%d %s%s", ageDays(s), tr(T_DAY_UNIT), ageDays(s) >= OLD_DAYS ? " !" : "");
    c.text(FONT_LABEL, 3, 167, t, ageColor(s));
  }

  // Weg des Überflugs: sichtbarer Teil gelb, Vergangenes kräftig, Kommendes gestrichelt
  if (s.state == PassFinder::Found) {
    const Pass& p = s.pass;
    const double d = (p.set - p.rise) / (Pass::POINTS - 1);
    float x0, y0, x1, y1;
    sky(p.az[0], p.el[0], x0, y0);
    for (int i = 1; i < Pass::POINTS; i++, x0 = x1, y0 = y1) {
      sky(p.az[i], p.el[i], x1, y1);
      const double t0 = p.rise + d * (i - 1);
      const bool past = t0 + d <= s.now, vis = p.sight == Sight::Visible && t0 + d > p.visFrom && t0 < p.visTo;
      const uint16_t col = vis ? pal->yellow : p.sunlit[i] ? pal->green : pal->blue;
      if (past) c.line(x0, y0, x1, y1, 2, col);
      else if (t0 < s.now) {                         // Abschnitt, in dem er gerade steht
        const float f = float((s.now - t0) / d);
        c.line(x0, y0, x0 + (x1 - x0) * f, y0 + (y1 - y0) * f, 2, col);
      } else if (i & 1) c.line(x0, y0, x1, y1, 1.4f, col, 0.75f);
    }
    // Pfeilspitze am Ende zeigt die Flugrichtung
    float bx, by;
    sky(p.az[Pass::POINTS - 3], p.el[Pass::POINTS - 3], bx, by);
    const float l = hypotf(x0 - bx, y0 - by), ux = l > 0 ? (x0 - bx) / l : 0, uy = l > 0 ? (y0 - by) / l : 0;
    c.triangle(x0, y0, x0 - ux * 7 - uy * 3.5f, y0 - uy * 7 + ux * 3.5f, x0 - ux * 7 + uy * 3.5f, y0 - uy * 7 - ux * 3.5f,
               p.sight == Sight::Visible ? pal->yellow : pal->green);
  }

  if (!s.ok) return;
  float x, y;
  if (up(s)) {
    const uint16_t col = visibleNow(s) ? pal->yellow : s.look.sunlit ? pal->green : pal->blue;
    const float pulse = (ms % 1600) / 1600.0f;
    sky(s.look.az, s.look.el, x, y);
    c.ring(x, y, 4 + pulse * 9, 1.2f, col, 1 - pulse);
    c.disc(x, y, 5.2f, pal->bg);
    c.disc(x, y, 3.8f, pal->text);
    c.disc(x, y, 2.2f, col);
  } else {                                           // unter dem Horizont: nur die Richtung am Rand
    sky(s.look.az, 0, x, y);
    c.disc(x, y, 3.5f, pal->bg);
    c.ring(x, y, 3, 1.2f, pal->dim);
  }
}

void View::details(Canvas& c, const Snapshot& s, uint32_t ms) {
  constexpr int X = 181, X2 = 252, XR = 315;
  c.rect(174, 0, W - 174, H, pal->panel);
  c.rect(174, 0, 1, H, pal->grid, 0.6f);
  char n[LINE];                                      // rechts oben: Platz in der Liste oder AUTO
  snprintf(n, sizeof n, "%d/%d", s.index + 1, s.count);
  const int right = s.count > 1 ? c.text(FONT_LABEL, XR, 11, s.automatic ? tr(T_AUTO) : n, s.automatic ? pal->green : pal->dim, Align::Right) + 4 : 0;
  const auto fits = [&](const Font& f) { return Canvas::width(f, s.name) <= XR - X - right; };
  c.text(fits(FONT_TITLE) ? FONT_TITLE : fits(FONT_VALUE) ? FONT_VALUE : FONT_SMALL, X, 21, s.name, pal->text);
  if (!s.ok) {
    c.text(FONT_SMALL, X, 38, tr(T_NO_DATA), pal->yellow);
    return;
  }

  const bool vis = visibleNow(s);
  const Text state = !up(s) ? T_BELOW : vis ? T_VISIBLE : s.look.el < VISIBLE_MIN_EL ? T_TOO_LOW
                   : s.sunEl > DARK_SUN_EL ? T_TOO_BRIGHT : !s.look.sunlit ? T_IN_SHADOW : T_FAINT;
  int x = X;
  if (vis) { c.star(X + 6, 34, 6, pal->yellow); x += 17; }
  c.text(FONT_SMALL, x, 38, tr(state), vis ? pal->yellow : pal->dim);
  c.rect(X, 45, XR - X, 1, pal->grid, 0.6f);

  char t[LINE], u[16];
  const auto cell = [&](int cx, int cy, Text label, const char* value, const char* unit) {
    c.text(FONT_LABEL, cx, cy, tr(label), pal->dim);
    const int w = c.text(FONT_VALUE, cx, cy + 16, value, pal->text);
    if (unit[0]) c.text(FONT_SMALL, cx + w + 3, cy + 16, unit, pal->dim);
  };
  snprintf(t, sizeof t, "%.0f°", s.look.el);
  cell(X, 57, T_ALTITUDE, strcmp(t, "-0°") ? t : "0°", "");
  const float ax = X + Canvas::width(FONT_VALUE, t) + 8, ay = 67;
  if (s.rising) c.triangle(ax - 4, ay + 3, ax + 4, ay + 3, ax, ay - 4, pal->green);
  else          c.triangle(ax - 4, ay - 3, ax + 4, ay - 3, ax, ay + 4, pal->dim);
  snprintf(t, sizeof t, "%d°", int(s.look.az + 0.5f) % 360);
  compass(u, s.look.az);
  cell(X2, 57, T_DIRECTION, t, u);
  const float unit = miles ? 0.621371f : 1;
  const long range = lroundf(s.look.range * unit);
  number(t, range, lang);
  cell(X, 88, T_DISTANCE, t, "");
  c.text(FONT_SMALL, X + Canvas::width(FONT_VALUE, t) + 3, 104, range < 10000 ? miles ? "mi" : "km" : "", pal->dim);
  number(t, lroundf(s.look.speed * 36 * unit) * 100, lang);   // auf Hunderter gerundet
  cell(X2, 88, T_SPEED, t, "");
  c.text(FONT_LABEL, XR, 88, miles ? "mph" : "km/h", pal->dim, Align::Right);
  c.rect(X, 113, XR - X, 1, pal->grid, 0.6f);

  if (s.state == PassFinder::None || s.state == PassFinder::Running || s.state == PassFinder::Idle) {
    c.text(FONT_SMALL, X, 134, none(s), pal->dim);
    return;
  }
  const Pass& p = s.pass;
  const bool running = s.now >= p.rise, seen = p.sight == Sight::Visible;
  const bool warn = warning(s), blink = warn && ms % 1000 < 500;
  c.text(FONT_LABEL, X, 126, tr(warn ? T_VISIBLE_IN : running ? T_SETS_IN : T_NEXT_PASS), pal->dim);
  duration(t, countdown(s), tr(T_DAY_UNIT));
  if (blink) c.rect(175, 130, W - 175, 21, pal->yellow);
  c.text(FONT_TITLE, X, 148, t, blink ? pal->bg : seen ? pal->yellow : pal->text);
  // Letzte Zeile: Beginn und größte Höhe, Stern bei sichtbarem Überflug
  char a[LINE], line[LINE + 32];
  clock(a, p.rise, false);
  snprintf(line, sizeof line, "%s · max. %.0f°", a, p.maxEl);
  c.text(FONT_SMALL, X, 164, line, pal->dim);
  if (seen) c.star(XR - 13, 159, 7, pal->yellow);
}

// ---------------------------------------------------------------- Nächster Überflug

void View::pass(Canvas& c, const Snapshot& s, uint32_t ms) {
  c.rect(0, 0, W, H, pal->panel);
  char t[LINE], a[LINE], b[LINE], line[LINE * 3 + 8];
  clock(t, s.now, true);
  c.text(FONT_SMALL, 310, 18, t, pal->dim, Align::Right);
  int nx = 10 + c.text(Canvas::width(FONT_VALUE, s.name) <= 130 ? FONT_VALUE : FONT_SMALL, 10, 20, s.name, pal->text) + 8;
  if (s.automatic) nx += c.text(FONT_LABEL, nx, 19, tr(T_AUTO), pal->green) + 8;
  if (s.sample) {
    c.text(FONT_LABEL, nx, 19, tr(T_SAMPLE), pal->yellow);
  } else if (s.ok) {
    snprintf(line, sizeof line, "%s %d %s", tr(T_AGE), ageDays(s), tr(T_DAY_UNIT));
    c.text(FONT_LABEL, nx, 19, line, ageColor(s));
  }
  c.rect(10, 27, 300, 1, pal->grid, 0.6f);
  if (!s.ok || s.state != PassFinder::Found) {
    c.text(FONT_VALUE, 160, 92, !s.ok ? tr(T_NO_DATA) : none(s), pal->dim, Align::Center);
    return;
  }

  const Pass& p = s.pass;
  const bool running = s.now >= p.rise, seen = p.sight == Sight::Visible;
  const bool warn = warning(s), blink = warn && ms % 1000 < 500;
  // Überschrift, an einem anderen Tag mit Datum
  const long day = long(floor(local(p.rise) / 86400)), today = long(floor(local(s.now) / 86400));
  if (warn || running || day == today) {
    snprintf(line, sizeof line, "%s", tr(warn ? T_VISIBLE_IN : running ? T_PASS_NOW : T_NEXT_PASS));
  } else {
    item(a, tr(T_DAYS), int((day + 4) % 7));         // 1.1.1970 war ein Donnerstag
    long z = day + 719468, era = z / 146097, doe = z - era * 146097;   // Tageszahl in Datum
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const int mp = int((5 * doy + 2) / 153), dd = int(doy - (153 * mp + 2) / 5 + 1), mm = mp < 10 ? mp + 3 : mp - 9;
    if (lang == DE) snprintf(line, sizeof line, "%s · %s %d.%d.", tr(T_NEXT_PASS), a, dd, mm);
    else snprintf(line, sizeof line, "%s · %s %d/%d", tr(T_NEXT_PASS), a, mm, dd);
  }
  c.text(FONT_LABEL, 160, 40, line, pal->dim, Align::Center);

  if (blink) c.rect(0, 45, W, 40, pal->yellow);
  const double left = countdown(s);
  duration(t, left, tr(T_DAY_UNIT));
  c.text(left < 86400 ? FONT_BIG : FONT_TITLE, 160, left < 86400 ? 80 : 73, t, blink ? pal->bg : seen ? pal->yellow : pal->text, Align::Center);

  const auto column = [&](int x, Text label, double when, float az, float el) {
    c.text(FONT_LABEL, x, 98, tr(label), pal->dim, Align::Center);
    clock(a, when, true);
    c.text(FONT_VALUE, x, 114, a, pal->text, Align::Center);
    compass(b, az);
    if (el > 0) snprintf(t, sizeof t, "%.0f° · %s", el, b);
    else snprintf(t, sizeof t, "%.0f° %s", az, b);
    c.text(FONT_SMALL, x, 128, t, el > 0 ? pal->green : pal->dim, Align::Center);
  };
  column(58, T_START, p.rise, p.riseAz, 0);
  column(160, T_PEAK, p.top, p.topAz, p.maxEl);
  column(262, T_END, p.set, p.setAz, 0);

  // Fußzeile: Sichtbarkeit und Dauer
  c.rect(10, 137, 300, 24, seen ? pal->yellow : pal->grid, seen ? 0.16f : 0.22f);
  int x = 18;
  if (seen) {
    c.star(23, 149, 8, pal->yellow);
    x = 36;
    clock(a, p.visFrom, true);
    clock(b, p.visTo, true);
    snprintf(line, sizeof line, "%s %s–%s", tr(T_SEEN), a, b);
  } else {
    snprintf(line, sizeof line, "%s", tr(p.sight == Sight::Low ? T_NOT_LOW : p.sight == Sight::Faint ? T_NOT_FAINT : p.sight == Sight::Shadow ? T_NOT_SHADOW : T_NOT_BRIGHT));
  }
  c.text(FONT_SMALL, x, 153, line, seen ? pal->yellow : pal->dim);
  duration(a, p.set - p.rise, tr(T_DAY_UNIT));
  snprintf(line, sizeof line, "%s %s", tr(T_DURATION), a);
  c.text(FONT_SMALL, 304, 153, line, pal->dim, Align::Right);
}

// ---------------------------------------------------------------- Weltkarte

namespace {
constexpr int MAP_Y = View::H - MAP_H;    // darüber die Kopfzeile

void onMap(float lat, float lon, float& x, float& y) {
  x = (lon + 180) / MAP_STEP;
  y = MAP_Y + (MAP_TOP - lat) / MAP_STEP;
}

// Linie zwischen zwei Orten; über den Kartenrand hinweg wird sie geteilt
void mapLine(Canvas& c, float lat0, float lon0, float lat1, float lon1, float width, uint16_t col, float alpha) {
  float x0, y0, x1, y1;
  onMap(lat0, lon0, x0, y0);
  onMap(lat1, lon1, x1, y1);
  if (y0 < MAP_Y || y1 < MAP_Y) return;   // nicht in die Kopfzeile zeichnen
  const float w = MAP_W;
  if (x1 - x0 > w / 2) {
    c.line(x0, y0, x1 - w, y1, width, col, alpha);
    c.line(x0 + w, y0, x1, y1, width, col, alpha);
  } else if (x0 - x1 > w / 2) {
    c.line(x0, y0, x1 + w, y1, width, col, alpha);
    c.line(x0 - w, y0, x1, y1, width, col, alpha);
  } else {
    c.line(x0, y0, x1, y1, width, col, alpha);
  }
}

uint16_t mix(uint16_t a, uint16_t b, float t) {
  const auto part = [&](int shift, int mask) {
    const float x = a >> shift & mask, y = b >> shift & mask;
    return int(x + (y - x) * t + 0.5f) << shift;
  };
  return uint16_t(part(11, 31) | part(5, 63) | part(0, 31));
}
}  // namespace

void View::land(const Snapshot& s, uint16_t* px) {
  constexpr int SHADES = 13;              // von Nacht über die Dämmerung (Sonne 0 bis 12 Grad unter dem Horizont) bis Tag
  uint16_t lut[SHADES][16];
  for (int d = 0; d < SHADES; d++) {
    const float t = d / float(SHADES - 1);
    const uint16_t sea = mix(pal->seaNight, pal->seaDay, t), ground = mix(pal->landNight, pal->landDay, t);
    for (int l = 0; l < 16; l++) lut[d][l] = mix(sea, ground, l / 15.0f);
  }
  float sunLat, sunLon;
  sunPoint(s.now, sunLat, sunLon);
  float cosHour[MAP_W];
  for (int x = 0; x < MAP_W; x++) cosHour[x] = cosf(((x + 0.5f) * MAP_STEP - 180 - sunLon) * RAD);
  const float sd = sinf(sunLat * RAD), cd = cosf(sunLat * RAD), scale = (SHADES - 1) / sinf(12 * RAD);
  const uint8_t* land = MAP_LAND;
  uint16_t* p = px + MAP_Y * W;
  for (int y = 0; y < MAP_H; y++) {
    const float lat = (MAP_TOP - (y + 0.5f) * MAP_STEP) * RAD, a = sinf(lat) * sd * scale + SHADES - 1, b = cosf(lat) * cd * scale;
    for (int x = 0; x < MAP_W; x++) {     // a + b cos(h): Sinus der Sonnenhöhe, auf die Stufen gestreckt
      const float v = a + b * cosHour[x];
      const int d = v <= 0 ? 0 : v >= SHADES - 1 ? SHADES - 1 : int(v);
      *p++ = lut[d][x & 1 ? *land++ & 15 : *land >> 4];
    }
  }
}

void View::map(Canvas& c, const Snapshot& s, const Overview& o, uint32_t ms) {
  char t[LINE], line[LINE * 2];
  c.rect(0, 0, W, MAP_Y, pal->panel);
  float x, y, sunLat, sunLon;
  sunPoint(s.now, sunLat, sunLon);
  onMap(sunLat, sunLon, x, y);
  c.disc(x, y, 6, pal->yellow, 0.3f);
  c.disc(x, y, 3.5f, pal->yellow);

  if (s.ok) {
    // Bodenspur: Vergangenes blass, Kommendes kräftig
    const Track& k = o.track;
    for (int i = 1; i < k.count; i++) {
      const bool past = k.start + k.step * i <= s.now;
      if (!past && !(i & 1)) continue;    // gestrichelt wie auf dem Radar
      mapLine(c, k.lat[i - 1] / 100.0f, k.lon[i - 1] / 100.0f, k.lat[i] / 100.0f, k.lon[i] / 100.0f, past ? 1.2f : 1.6f,
              past ? pal->text : pal->green, past ? 0.45f : 0.95f);
    }
    // Rand des Gebiets, aus dem man ihn über dem Horizont sieht
    const float r = acosf(6371 / (6371 + fmaxf(s.look.alt, 1))), sl = sinf(s.look.lat * RAD), cl = cosf(s.look.lat * RAD);
    float la0 = 0, lo0 = 0;
    for (int i = 0; i <= 48; i++) {
      const float b = i * 7.5f * RAD, sa = sl * cosf(r) + cl * sinf(r) * cosf(b);
      const float la = asinf(sa) / RAD;
      float lo = s.look.lon + atan2f(sinf(b) * sinf(r) * cl, cosf(r) - sl * sa) / RAD;
      lo += lo > 180 ? -360 : lo < -180 ? 360 : 0;
      if (i) mapLine(c, la0, lo0, la, lo, 1, pal->yellow, 0.75f);
      la0 = la, lo0 = lo;
    }
  }
  onMap(o.lat, o.lon, x, y);              // eigener Standort
  if (y > MAP_Y) {
    c.disc(x, y, 3.6f, pal->bg);
    c.disc(x, y, 2.4f, pal->red);
  }
  if (s.ok) {
    const float pulse = (ms % 1600) / 1600.0f;
    onMap(s.look.lat, s.look.lon, x, y);
    if (y > MAP_Y + 4) {
      c.ring(x, y, 4 + pulse * 7, 1.2f, pal->text, 1 - pulse);
      c.disc(x, y, 5, pal->bg);
      c.disc(x, y, 3.6f, pal->text);
      c.disc(x, y, 2, pal->green);
    }
  }

  // Kopfzeile: Name, Ort unter dem Satelliten, Countdown
  c.rect(0, MAP_Y - 1, W, 1, pal->grid, 0.8f);
  const int w = c.text(Canvas::width(FONT_VALUE, s.name) <= 110 ? FONT_VALUE : FONT_SMALL, 8, 20, s.name, pal->text);
  if (!s.ok) {
    c.text(FONT_SMALL, 312, 19, tr(T_NO_DATA), pal->yellow, Align::Right);
    return;
  }
  char ns[16], ew[16];
  item(ns, tr(T_COMPASS), s.look.lat >= 0 ? 0 : 2);
  item(ew, tr(T_COMPASS), s.look.lon >= 0 ? 1 : 3);
  snprintf(line, sizeof line, "%.0f° %s  %.0f° %s", fabsf(s.look.lat), ns, fabsf(s.look.lon), ew);
  const int left = 18 + w + c.text(FONT_SMALL, 18 + w, 19, line, pal->dim) + 8;
  if (s.state == PassFinder::Found) {
    const bool warn = warning(s), blink = warn && ms % 1000 < 500, seen = s.pass.sight == Sight::Visible;
    duration(t, countdown(s), tr(T_DAY_UNIT));
    const int cw = Canvas::width(FONT_VALUE, t);
    const char* label = tr(warn ? T_VISIBLE_IN : s.now >= s.pass.rise ? T_SETS_IN : T_NEXT_PASS);
    if (left + Canvas::width(FONT_LABEL, label) <= 304 - cw) c.text(FONT_LABEL, 304 - cw, 19, label, pal->dim, Align::Right);
    if (blink) c.rect(312 - cw - 5, 1, cw + 10, MAP_Y - 3, pal->yellow);
    c.text(FONT_VALUE, 312, 20, t, blink ? pal->bg : seen ? pal->yellow : s.now >= s.pass.rise ? pal->green : pal->text, Align::Right);
  } else if (s.sample) {
    c.text(FONT_LABEL, 312, 19, tr(T_SAMPLE), pal->yellow, Align::Right);
  }
  if (s.sample) c.text(FONT_LABEL, 4, 166, tr(T_SAMPLE), pal->yellow);
}

// ---------------------------------------------------------------- Liste

void View::list(Canvas& c, const Snapshot& s, const Overview& o) {
  constexpr int TOP = 28, ROW = 20;
  c.rect(0, 0, W, H, pal->panel);
  char t[LINE], line[LINE * 2];
  int x = 10 + c.text(FONT_LABEL, 10, 18, tr(T_PASSES), pal->text) + 8;
  if (s.sample) c.text(FONT_LABEL, x, 18, tr(T_SAMPLE), pal->yellow);
  clock(t, s.now, true);
  c.text(FONT_SMALL, 310, 18, t, pal->dim, Align::Right);
  c.rect(10, TOP - 3, 300, 1, pal->grid, 0.6f);
  if (!o.count) {
    c.text(FONT_VALUE, 160, 98, tr(o.complete ? T_NONE_LISTED : T_SEARCHING), pal->dim, Align::Center);
    return;
  }
  const long today = long(floor(local(s.now) / 86400));
  for (int i = 0; i < o.count; i++) {
    const Upcoming& p = o.rows[i].pass;
    const int y = TOP + i * ROW + 15;
    const bool running = s.now >= p.rise && s.now <= p.set, seen = p.sight == Sight::Visible;
    if (running) c.rect(4, TOP + i * ROW, 312, ROW - 1, pal->green, 0.18f);
    const long day = long(floor(local(p.rise) / 86400));
    if (day != today) {
      item(t, tr(T_DAYS), int((day + 4) % 7));
      c.text(FONT_SMALL, 10, y, t, pal->dim);
    }
    clock(t, p.rise, false);
    c.text(FONT_VALUE, 40, y, t, seen ? pal->yellow : pal->text);
    const char* name = o.rows[i].name;
    c.text(Canvas::width(FONT_VALUE, name) <= 118 ? FONT_VALUE : Canvas::width(FONT_SMALL, name) <= 118 ? FONT_SMALL : FONT_LABEL, 100, y, name,
           o.rows[i].current ? pal->green : pal->text);
    char dir[16];
    compass(dir, p.topAz);
    snprintf(line, sizeof line, "%.0f° %s", p.maxEl, dir);
    c.text(FONT_SMALL, 282, y, running ? tr(T_NOW) : line, running ? pal->green : pal->dim, Align::Right);
    if (seen) c.star(301, y - 6, 7, pal->yellow);
  }
}

// ---------------------------------------------------------------- WLAN-Info

void View::renderInfo(const Snapshot& s, const NetInfo& n, uint16_t* px) {
  Canvas c(px, W, H);
  pick(s);
  c.rect(0, 0, W, H, pal->panel);
  c.text(FONT_VALUE, 10, 20, tr(T_TITLE), pal->text);
  c.text(FONT_SMALL, 310, 20, "v" FIRMWARE_VERSION, pal->dim, Align::Right);
  c.rect(10, 27, 300, 1, pal->grid, 0.6f);
  int y = 45;
  const auto row = [&](Text label, const char* value, uint16_t col) {
    c.text(FONT_SMALL, 10, y, tr(label), pal->dim);
    c.text(Canvas::width(FONT_VALUE, value) <= 205 ? FONT_VALUE : FONT_SMALL, 105, y, value, col);
    y += n.online && n.ap ? 18 : 21;
  };
  if (n.online) {
    row(T_HOME_NET, n.ssid, pal->green);
    row(T_OPEN, n.host, pal->text);
    row(T_OR, n.ip, pal->text);
    y += 4;
  }
  if (n.ap) {
    row(T_SETUP_NET, n.apName, pal->yellow);
    row(T_PASSWORD, n.apPass[0] ? n.apPass : tr(T_NONE), pal->text);
    row(T_OPEN, "192.168.4.1", pal->text);
  }
  if (!n.online && !n.ap) c.text(FONT_VALUE, 160, 92, tr(T_CONNECTING), pal->dim, Align::Center);
  c.text(FONT_SMALL, 10, 162, tr(!n.online && n.ap ? T_HINT_SETUP : T_HINT_BACK), pal->dim);
}
