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
  restart_ = true;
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
bool Tracker::accept() {
  snap_.pass = finder_.pass();
  if (snap_.pass.sight == Sight::Visible && !snap_.bright) snap_.pass.sight = Sight::Faint;
  return !filter_.onlyVisible || snap_.pass.sight == Sight::Visible;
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
  if (snap_.state == PassFinder::Found && !accept()) {      // passt nicht zum Filter: dahinter weitersuchen
    const double next = snap_.pass.set + 1, left = searchedFrom_ + filter_.horizon() - next;
    if (left > 0) finder_.start(sat_, site_, next, filter_.minEl, left);
    snap_.state = left > 0 ? finder_.state() : PassFinder::None;
  }
}
