#include "orbit.h"
#include <ctype.h>
#include <math.h>
#include <string.h>
#include "sgp4/sgp4coord.h"
#include "sgp4/sgp4ext.h"
#include "sgp4/sgp4io.h"
#undef pi

static constexpr double PI_ = 3.14159265358979323846, DEG = PI_ / 180;
static constexpr double EARTH_R = 6378.137, AU = 149597870.7;

static double julian(double t) { return t / 86400.0 + 2440587.5; }
static double wrap360(double a) { a = fmod(a, 360.0); return a < 0 ? a + 360 : a; }

bool Satellite::load(const char* line1, const char* line2) {
  valid_ = false;
  if (!line1 || !line2 || strlen(line1) < 69 || strlen(line2) < 69) return false;
  if (line1[0] != '1' || line2[0] != '2' || line1[1] != ' ' || line2[1] != ' ') return false;
  if (memcmp(line1 + 2, line2 + 2, 5) || !twolineChecksum(line1) || !twolineChecksum(line2)) return false;
  for (int i = 2; i < 7; i++)             // "Alpha-5" (A0000) versteht die Bibliothek nicht
    if (!isdigit((unsigned char)line1[i]) && line1[i] != ' ') return false;

  char a[130] = {}, b[130] = {};          // twoline2rv verändert die Zeilen
  memcpy(a, line1, 69);
  memcpy(b, line2, 69);
  memset(&rec_, 0, sizeof rec_);
  twoline2rv(a, b, 'i', wgs72, rec_);     // TLE sind für WGS72 gerechnet
  if (rec_.error || !(rec_.no > 0)) return false;
  epoch_ = (rec_.jdsatepoch - 2440587.5) * 86400.0;
  return ready();
}

bool Satellite::load(const Elements& e) {
  valid_ = false;
  if (!e.id) return false;
  memset(&rec_, 0, sizeof rec_);
  rec_.satnum     = long(e.id);
  rec_.jdsatepoch = julian(e.epoch);
  rec_.bstar      = e.bstar;
  rec_.ecco       = e.ecc;
  rec_.inclo      = e.incl * DEG;
  rec_.nodeo      = e.raan * DEG;
  rec_.argpo      = e.argp * DEG;
  rec_.mo         = e.ma * DEG;
  rec_.no         = e.meanMotion * 2 * PI_ / 1440;
  sgp4init(wgs72, 'i', rec_.satnum, rec_.jdsatepoch - 2433281.5, rec_.bstar, rec_.ecco, rec_.argpo, rec_.inclo, rec_.mo,
           rec_.no, rec_.nodeo, rec_);
  epoch_ = e.epoch;
  return !rec_.error && rec_.no > 0 && ready();
}

// Bahn ist eingerichtet: Umlaufzeit bestimmen und einmal probeweise rechnen
bool Satellite::ready() {
  period_ = 2 * PI_ / rec_.no * 60;
  double r[3], v[3];
  valid_ = sgp4(wgs72, rec_, 0, r, v) && !rec_.error;
  return valid_;
}

bool Satellite::elevation(double t, const Site& s, double& el) {
  double r[3], v[3], razel[3];
  if (!valid_ || !sgp4(wgs72, rec_, (t - epoch_) / 60, r, v)) return false;
  rv2azel(r, s.lat * DEG, s.lon * DEG, s.alt / 1000, julian(t), razel);
  el = razel[2] / DEG;
  return true;
}

// Vektor zur Sonne in km, auf etwa 0,01° genau (Astronomical Almanac, Näherungsformel)
static void sunVector(double t, double out[3]) {
  const double n = julian(t) - 2451545.0;
  const double g = (357.528 + 0.9856003 * n) * DEG;
  const double l = (280.460 + 0.9856474 * n + 1.915 * sin(g) + 0.020 * sin(2 * g)) * DEG;
  const double e = (23.439 - 0.0000004 * n) * DEG;
  const double r = (1.00014 - 0.01671 * cos(g) - 0.00014 * cos(2 * g)) * AU;
  out[0] = r * cos(l);
  out[1] = r * cos(e) * sin(l);
  out[2] = r * sin(e) * sin(l);
}

// Beschienen, solange die Erde die Sonnenmitte nicht verdeckt
static bool isSunlit(double t, const double r[3]) {
  double sun[3], d = 0, m = 0, q = 0;
  sunVector(t, sun);
  for (int i = 0; i < 3; i++) {
    const double s = sun[i] - r[i];
    d -= r[i] * s;
    m += r[i] * r[i];
    q += s * s;
  }
  const double dist = sqrt(m);
  return acos(d / dist / sqrt(q)) > asin(fmin(1.0, EARTH_R / dist));
}

bool Satellite::look(double t, const Site& s, Look& out) {
  double r[3], v[3], razel[3], ecef[3], llh[3];
  if (!valid_ || !sgp4(wgs72, rec_, (t - epoch_) / 60, r, v)) return false;
  const double jd = julian(t);
  rv2azel(r, s.lat * DEG, s.lon * DEG, s.alt / 1000, jd, razel);
  teme2ecef(r, jd, ecef);
  ijk2ll(ecef, llh);
  out.range  = float(razel[0]);
  out.az     = isnan(razel[1]) ? 0 : float(wrap360(razel[1] / DEG));   // genau im Zenit
  out.el     = float(razel[2] / DEG);
  out.lat    = float(llh[0] / DEG);
  out.lon    = float(llh[1] / DEG);
  out.alt    = float(llh[2]);
  out.speed  = float(sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]));
  out.sunlit = isSunlit(t, r);
  return true;
}

float sunElevation(double t, const Site& s) {
  double sun[3], razel[3];
  sunVector(t, sun);
  rv2azel(sun, s.lat * DEG, s.lon * DEG, s.alt / 1000, julian(t), razel);
  return float(razel[2] / DEG);
}

void sunPoint(double t, float& lat, float& lon) {
  double sun[3], ecef[3];
  sunVector(t, sun);
  teme2ecef(sun, julian(t), ecef);
  lat = float(atan2(ecef[2], hypot(ecef[0], ecef[1])) / DEG);   // bei dieser Entfernung zählt die Abplattung nicht
  lon = float(atan2(ecef[1], ecef[0]) / DEG);
}

// ---------------------------------------------------------------- Überflugsuche

double PassFinder::el(double t) {
  double e = -90;
  used_++;
  if (!sat_->elevation(t, site_, e)) failed_ = true;
  return e;
}

void PassFinder::start(Satellite& sat, const Site& site, double from, float minEl, double horizon) {
  sat_ = &sat;
  site_ = site;
  from_ = from;
  end_ = from + horizon;
  minEl_ = minEl;
  used_ = 0;
  failed_ = !sat.valid();
  state_ = failed_ ? None : Running;
  if (failed_) return;
  // Etwas früher beginnen, damit ein laufender Überflug mit seinem Höchststand gefunden wird
  dt_ = sat.period() / 60;
  t_  = from - sat.period() / 2;
  e0_ = el(t_ - dt_);
  e1_ = el(t_);
}

// Horizontdurchgang zwischen einem Zeitpunkt darunter und einem darüber, auf 0,05 s
double PassFinder::crossing(double below, double above) {
  while (fabs(above - below) > 0.05) {
    const double m = (below + above) / 2;
    (el(m) > 0 ? above : below) = m;
  }
  return above;
}

bool PassFinder::seen(double t) {
  Look l;
  used_++;
  return sat_->look(t, site_, l) && l.sunlit && l.el >= VISIBLE_MIN_EL && sunElevation(t, site_) <= DARK_SUN_EL;
}

// Aus dem ungefähren Höchststand den ganzen Überflug bestimmen
bool PassFinder::finish(double top) {
  double a = top - dt_, b = top + dt_;
  while (b - a > 0.2) {                   // Dreiteilung
    const double m1 = a + (b - a) / 3, m2 = b - (b - a) / 3;
    if (el(m1) < el(m2)) a = m1; else b = m2;
  }
  top = (a + b) / 2;
  const double maxEl = el(top);
  if (maxEl <= 0 || maxEl < minEl_) return false;

  // Vom Höchststand aus so weit gehen, bis der Satellit unter dem Horizont ist
  double lo = top, hi = top;
  const double limit = sat_->period() * 2;
  do { lo -= dt_; if (top - lo > limit) return false; } while (el(lo) > 0);
  do { hi += dt_; if (hi - top > limit) return false; } while (el(hi) > 0);
  Pass& p = pass_;
  p.rise = crossing(lo, lo + dt_);
  p.set  = crossing(hi, hi - dt_);
  if (p.set <= from_) return false;
  p.top = top;
  p.maxEl = float(maxEl);

  Look l;
  bool anyHigh = false, anyLit = false;   // in ausreichender Höhe überhaupt, und beschienen
  int first = -1, last = -1;
  const double d = (p.set - p.rise) / (Pass::POINTS - 1);
  for (int i = 0; i < Pass::POINTS; i++) {
    const double t = p.rise + d * i;
    used_++;
    if (!sat_->look(t, site_, l)) return false;
    p.az[i] = l.az;
    p.el[i] = fmaxf(0, l.el);
    p.sunlit[i] = l.sunlit;
    if (l.el < VISIBLE_MIN_EL) continue;
    anyHigh = true;
    if (!l.sunlit) continue;
    anyLit = true;
    if (sunElevation(t, site_) > DARK_SUN_EL) continue;
    if (first < 0) first = i;
    last = i;
  }
  p.riseAz = p.az[0];
  p.setAz  = p.az[Pass::POINTS - 1];
  if (sat_->look(top, site_, l)) p.topAz = l.az;

  p.visFrom = p.visTo = 0;
  if (first >= 0) {
    p.sight = Sight::Visible;
    auto edge = [&](double out, double in) {   // Rand des Fensters auf 0,2 s
      while (fabs(in - out) > 0.2) { const double m = (in + out) / 2; (seen(m) ? in : out) = m; }
      return in;
    };
    p.visFrom = edge(p.rise + d * (first - 1), p.rise + d * first);
    p.visTo   = edge(p.rise + d * (last + 1), p.rise + d * last);
  } else {
    p.sight = !anyHigh ? Sight::Low : sunElevation(top, site_) > DARK_SUN_EL ? Sight::Bright
            : !anyLit ? Sight::Shadow : Sight::Bright;
  }
  return !failed_;
}

PassFinder::State PassFinder::step(int n) {
  used_ = 0;
  while (state_ == Running && used_ < n) {
    const double e2 = el(t_ + dt_);
    // Höchststand zwischen den Stützstellen; weit unter dem Horizont lohnt das Nachrechnen nicht
    if (e1_ >= e0_ && e1_ > e2 && e1_ > -15 && finish(t_)) { state_ = Found; break; }
    e0_ = e1_;
    e1_ = e2;
    t_ += dt_;
    if (failed_ || t_ > end_) state_ = None;
  }
  return state_;
}
