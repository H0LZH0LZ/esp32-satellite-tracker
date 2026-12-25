#include "gp.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace {
// Nächstes Feld bis Komma oder Zeilenende, auch in Anführungszeichen. false am Ende der Zeile.
bool field(const char*& p, char* out, size_t size) {
  if (!*p || *p == '\n' || *p == '\r') return false;
  size_t n = 0;
  bool quoted = false;
  for (; *p && *p != '\n' && *p != '\r'; p++) {
    if (*p == '"') { quoted = !quoted; continue; }
    if (*p == ',' && !quoted) { p++; break; }
    if (n + 1 < size) out[n++] = *p;
  }
  out[n] = 0;
  return true;
}

bool number(const char* s, double min, double max, double& out) {
  char* end;
  const double v = strtod(s, &end);
  if (end == s || *end || !(v >= min && v <= max)) return false;
  out = v;
  return true;
}

bool isoTime(const char* s, double& out) {      // 2026-12-25T16:51:43.133184
  int y, mo, d, h, mi, used = 0;
  double sec;
  if (sscanf(s, "%4d-%2d-%2dT%2d:%2d:%n", &y, &mo, &d, &h, &mi, &used) != 5 || !used) return false;
  if (!number(s + used, 0, 61, sec) || y < 1957 || y > 2200 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59) return false;
  y -= mo <= 2;
  const int era = y / 400, yoe = y - era * 400, doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const int32_t days = era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
  out = days * 86400.0 + h * 3600 + mi * 60 + sec;
  return true;
}
}  // namespace

bool parseGp(const char* csv, Elements& out) {
  if (!csv) return false;
  const char* row = strchr(csv, '\n');
  if (!row) return false;
  row++;
  Elements e;
  unsigned seen = 0;
  double id = 0;
  char key[24], val[48];
  while (field(csv, key, sizeof key)) {
    if (!field(row, val, sizeof val)) return false;   // Zeile abgeschnitten
    const auto is = [&](const char* k) { return !strcmp(key, k); };
    bool ok = true;
    int bit = -1;
    if (is("OBJECT_NAME"))            { snprintf(e.name, sizeof e.name, "%.24s", val); bit = 0; }
    else if (is("EPOCH"))             { ok = isoTime(val, e.epoch); bit = 1; }
    else if (is("MEAN_MOTION"))       { ok = number(val, 0.05, 18, e.meanMotion); bit = 2; }
    else if (is("ECCENTRICITY"))      { ok = number(val, 0, 0.999, e.ecc); bit = 3; }
    else if (is("INCLINATION"))       { ok = number(val, 0, 180, e.incl); bit = 4; }
    else if (is("RA_OF_ASC_NODE"))    { ok = number(val, 0, 360, e.raan); bit = 5; }
    else if (is("ARG_OF_PERICENTER")) { ok = number(val, 0, 360, e.argp); bit = 6; }
    else if (is("MEAN_ANOMALY"))      { ok = number(val, 0, 360, e.ma); bit = 7; }
    else if (is("NORAD_CAT_ID"))      { ok = number(val, 1, 999999999, id); bit = 8; }
    else if (is("BSTAR"))             { ok = number(val, -10, 10, e.bstar); bit = 9; }
    if (!ok) return false;
    if (bit >= 0) seen |= 1u << bit;
  }
  if (seen != 0x3FF) return false;
  e.id = uint32_t(id);
  out = e;
  return true;
}
