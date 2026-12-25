// Verfolgt einen Satelliten: aktuelle Position und nächster Überflug, in kleinen Schritten gerechnet.
// Das Ergebnis steht im Snapshot. Die Firmware kopiert ihn unter einer Sperre von der Rechen-Task
// zur Anzeige, die Browser-Demo gibt ihn direkt weiter.
#pragma once
#include "orbit.h"

struct Snapshot {
  double now = 0;                         // Zeitpunkt der Position
  char   name[25] = "";
  bool   sample = false;                  // mitgelieferte Beispieldaten statt geladener Bahndaten
  bool   bright = true;                   // hell genug für das bloße Auge
  bool   onlyVisible = false;             // gesucht werden nur sichtbare Überflüge
  int    index = 0, count = 0;            // Platz in der Liste
  bool   automatic = false;               // Auto-Modus: zeigt immer den nächsten Überflug
  double epoch = 0;                       // Stand der Bahndaten
  bool   ok = false;                      // look ist gültig
  Look   look;
  bool   rising = false;                  // steigt gerade
  float  sunEl = 0;
  PassFinder::State state = PassFinder::Idle;
  Pass   pass;                            // laufender oder nächster Überflug, gültig bei state == Found
};

struct PassFilter {
  float minEl = 10;                       // Überflüge mit niedrigerem Höchststand auslassen
  bool  onlyVisible = false;
  double horizon() const { return (onlyVisible ? 10 : 3) * 86400.0; }   // so weit wird gesucht
};

class Tracker {
public:
  bool load(const Elements& e, const char* name, bool bright, bool sample);
  void setSite(const Site& site) { site_ = site; restart_ = true; }
  void setFilter(const PassFilter& f) { filter_ = f; restart_ = true; }
  void locate(double now);                // Position im Snapshot auf den Stand von now bringen
  void search(double now, int budget);    // Überflug: mit höchstens etwa budget Positionen weitersuchen
  bool searching() const { return restart_ || snap_.state == PassFinder::Running || snap_.state == PassFinder::Idle; }
  const Snapshot& snapshot() const { return snap_; }

private:
  bool accept();
  Satellite  sat_;
  Site       site_;
  PassFilter filter_;
  PassFinder finder_;
  Snapshot   snap_;
  double searchedFrom_ = 0;
  bool   restart_ = true;
};
