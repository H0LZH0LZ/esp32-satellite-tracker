#include "tracker.h"
#include <math.h>
#include <string.h>

static constexpr double RETRY = 6 * 3600;   // nichts gefunden: so viel später erneut suchen

bool Tracker::load(const char* name, const char* line1, const char* line2, bool sample) {
  const bool ok = sat_.load(line1, line2);
  strncpy(snap_.name, name, sizeof snap_.name - 1);
  snap_.sample = sample;
  snap_.epoch = ok ? sat_.epoch() : 0;
  restart_ = true;
  return ok;
}

void Tracker::work(double now, int budget) {
  if (restart_ || fabs(now - snap_.now) >= 0.2) {
    snap_.now = now;
    snap_.ok = sat_.look(now, site_, snap_.look);
    double later = 0;
    snap_.rising = snap_.ok && sat_.elevation(now + 1, site_, later) && later > snap_.look.el;
    snap_.sunEl = sunElevation(now, site_);
  }

  const bool over = snap_.state == PassFinder::Found && now > snap_.pass.set;
  const bool back = now < searchedFrom_ - 1;                // Uhr zurückgestellt
  const bool retry = snap_.state == PassFinder::None && now > searchedFrom_ + RETRY;
  // Die Uhr ist während der Suche weit vorgesprungen
  const bool ahead = snap_.state == PassFinder::Running && now > searchedFrom_ + 3600;
  if (restart_ || over || back || retry || ahead) {
    restart_ = false;
    searchedFrom_ = now;
    finder_.start(sat_, site_, now, minEl_);
    snap_.state = finder_.state();
  }
  if (snap_.state == PassFinder::Running) {
    snap_.state = finder_.step(budget);
    if (snap_.state == PassFinder::Found) snap_.pass = finder_.pass();
  }
}
