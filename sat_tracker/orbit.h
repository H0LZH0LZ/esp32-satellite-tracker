// Bahnrechnung: Position eines Satelliten am Himmel, Sonnenstand und Suche nach Überflügen.
// Ohne Arduino. Zeiten sind Unix-Sekunden (UTC) als double, Winkel in Grad.
#pragma once
#include <stdint.h>
#include "gp.h"
#include "sgp4/sgp4unit.h"
#undef pi                                 // das Makro der Bibliothek stört sonst überall

struct Site { double lat = 0, lon = 0, alt = 0; };   // Grad, Grad (Ost positiv), Meter

struct Look {
  float az = 0, el = 0;                   // Richtung (0 = Nord, 90 = Ost), Höhe über dem Horizont
  float range = 0;                        // Entfernung in km
  float lat = 0, lon = 0, alt = 0;        // Punkt unter dem Satelliten, Bahnhöhe in km
  float speed = 0;                        // Bahngeschwindigkeit in km/s
  bool  sunlit = false;                   // von der Sonne beschienen
};

class Satellite {
public:
  // Prüft Aufbau, Prüfsummen und Bahn. Bei false bleibt der Satellit unbrauchbar.
  bool load(const Elements& e);
  bool load(const char* line1, const char* line2);    // TLE, für die Vergleichswerte in den Tests
  bool look(double t, const Site& site, Look& out);   // false, wenn die Bahn nicht berechenbar ist
  bool elevation(double t, const Site& site, double& el);
  bool valid() const { return valid_; }
  double epoch() const { return epoch_; }             // Stand der Bahndaten
  double period() const { return period_; }           // Umlaufzeit in s

private:
  bool ready();
  elsetrec rec_;
  double epoch_ = 0, period_ = 0;
  bool valid_ = false;
};

float sunElevation(double t, const Site& site);
void  sunPoint(double t, float& lat, float& lon);     // hier steht die Sonne gerade im Zenit

// Ab hier ist der Himmel dunkel genug (bürgerliche Dämmerung) und der Satellit hoch genug
static constexpr float DARK_SUN_EL = -6, VISIBLE_MIN_EL = 10;

enum class Sight : uint8_t { Visible, Low, Bright, Shadow, Faint };   // warum (nicht) zu sehen

struct Pass {
  static constexpr int POINTS = 49;
  double rise = 0, top = 0, set = 0;      // Horizont, Höchststand, Horizont
  float  riseAz = 0, topAz = 0, setAz = 0, maxEl = 0;
  double visFrom = 0, visTo = 0;          // sichtbarer Teil, nur bei sight == Visible
  Sight  sight = Sight::Low;
  float  az[POINTS], el[POINTS];          // Weg über den Himmel in gleichen Zeitabständen
  bool   sunlit[POINTS];
};

// Sucht den nächsten Überflug, dessen Ende nach dem Startzeitpunkt liegt (auch einen schon laufenden).
// step() rechnet höchstens etwa n Positionen, so hält die Suche nichts auf.
class PassFinder {
public:
  enum State : uint8_t { Idle, Running, Found, None };
  void  start(Satellite& sat, const Site& site, double from, float minEl, double horizon = 3 * 86400);
  State step(int n);
  State state() const { return state_; }
  const Pass& pass() const { return pass_; }

private:
  double el(double t);
  double crossing(double below, double above);
  bool   finish(double top);
  bool   seen(double t);

  Satellite* sat_ = nullptr;
  Site   site_;
  double from_ = 0, end_ = 0, t_ = 0, dt_ = 0, e0_ = 0, e1_ = 0;
  float  minEl_ = 0;
  int    used_ = 0;
  bool   failed_ = false;
  State  state_ = Idle;
  Pass   pass_;
};
