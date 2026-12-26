#include "tracker.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static constexpr double RETRY = 6 * 3600;   // nichts gefunden: so viel später erneut suchen

bool Tracker::load(const Elements& e, const char* name, bool bright, bool sample) {
  const bool ok = sat_.load(e);
  snprintf(snap_.name, sizeof snap_.name, "%.24s", name);
  snap_.bright = bright;
  snap_.sample = sample;
  snap_.epoch = ok ? sat_.epoch() : 0;
  restart_ = aheadRestart_ = true;
  return ok;
}

void Tracker::locate(double now) {
  snap_.now = now;
  snap_.ok = sat_.look(now, site_, snap_.look);
  double later = 0;
  snap_.rising = snap_.ok && sat_.elevation(now + 1, site_, later) && later > snap_.look.el;
  snap_.sunEl = sunElevation(now, site_);
}

// Gefundenen Überflug übernehmen. Lichtschwache Satelliten sieht man auch bei bester Lage nicht.
bool Tracker::accept(Pass& p) const {
  if (p.sight == Sight::Visible && !snap_.bright) p.sight = Sight::Faint;
  return !filter_.onlyVisible || p.sight == Sight::Visible;
}

void Tracker::search(double now, int budget) {
  const bool over = snap_.state == PassFinder::Found && now > snap_.pass.set;
  const bool back = now < searchedFrom_ - 1;                // Uhr zurückgestellt
  const bool retry = snap_.state == PassFinder::None && now > searchedFrom_ + RETRY;
  // Die Uhr ist während der Suche weit vorgesprungen
  const bool ahead = snap_.state == PassFinder::Running && now > searchedFrom_ + 3600;
  if (restart_ || over || back || retry || ahead) {
    restart_ = false;
    searchedFrom_ = now;
    snap_.onlyVisible = filter_.onlyVisible;
    finder_.start(sat_, site_, now, filter_.minEl, filter_.horizon());
    snap_.state = finder_.state();
    if (filter_.onlyVisible && !snap_.bright) snap_.state = PassFinder::None;
  }
  if (snap_.state != PassFinder::Running) return;
  snap_.state = finder_.step(budget);
  if (snap_.state != PassFinder::Found) return;
  snap_.pass = finder_.pass();
  if (!accept(snap_.pass)) {                                // passt nicht zum Filter: dahinter weitersuchen
    const double next = snap_.pass.set + 1, left = searchedFrom_ + filter_.horizon() - next;
    if (left > 0) finder_.start(sat_, site_, next, filter_.minEl, left);
    snap_.state = left > 0 ? finder_.state() : PassFinder::None;
  }
}

bool Tracker::lookAhead(double now, int budget) {
  if (!sat_.valid() || (filter_.onlyVisible && !snap_.bright)) { ahead_ = 0; return false; }
  if (aheadRestart_ || now < aheadNow_ - 1 || now > aheadNow_ + 3600) {   // neu eingestellt oder Uhr verstellt
    aheadRestart_ = false;
    ahead_ = 0;
    aheadDone_ = 0;
    aheadFinder_ = PassFinder();
  }
  aheadNow_ = now;
  while (ahead_ && now > list_[0].set) {                    // vorbei: nachrücken
    for (int i = 1; i < ahead_; i++) list_[i - 1] = list_[i];
    ahead_--;
  }
  const double end = now + filter_.horizon();
  if (aheadFinder_.state() != PassFinder::Running) {
    if (ahead_ == AHEAD || end < aheadDone_ + RETRY) return false;
    double from = ahead_ ? list_[ahead_ - 1].set + 1 : now;
    if (aheadDone_ - 3600 > from) from = aheadDone_ - 3600; // dort weitermachen, wo zuletzt Schluss war
    aheadFinder_.start(sat_, site_, from, filter_.minEl, end - from);
  }
  const PassFinder::State s = aheadFinder_.step(budget);
  if (s == PassFinder::Found) {
    Pass p = aheadFinder_.pass();
    const bool take = accept(p);
    if (take) {
      Upcoming& u = list_[ahead_++];
      u.rise = p.rise, u.set = p.set, u.maxEl = p.maxEl, u.topAz = p.topAz, u.sight = p.sight;
    }
    const double left = end - p.set - 1;
    if (left <= 0) aheadDone_ = end;
    else if (ahead_ < AHEAD) aheadFinder_.start(sat_, site_, p.set + 1, filter_.minEl, left);
  } else if (s == PassFinder::None) {
    aheadDone_ = end;
  }
  return true;
}

bool Tracker::extend(Track& t, double now, int budget) {
  if (!sat_.valid()) { t.step = 0; t.count = 0; return true; }
  const double step = sat_.period() / 60, start = (floor(now / step) - Track::BACK) * step;
  const double moved = t.step == step ? (start - t.start) / step : -1;
  const int shift = moved >= 0 && moved < t.count ? int(moved + 0.5) : -1;
  if (shift < 0) {                                          // anderer Satellit oder Zeitsprung: von vorn
    t.count = 0;
  } else if (shift > 0) {
    for (int i = shift; i < t.count; i++) { t.lat[i - shift] = t.lat[i]; t.lon[i - shift] = t.lon[i]; }
    t.count -= shift;
  }
  t.start = start;
  t.step = step;
  for (; budget > 0 && t.count < Track::POINTS; budget--, t.count++) {
    Look l;
    if (!sat_.look(start + t.count * step, site_, l)) break;
    t.lat[t.count] = int16_t(lroundf(l.lat * 100));
    t.lon[t.count] = int16_t(lroundf(l.lon * 100));
  }
  return t.count == Track::POINTS;
}
