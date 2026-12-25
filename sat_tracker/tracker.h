// Verfolgt einen Satelliten: aktuelle Position und nächster Überflug, in kleinen Schritten gerechnet.
// Das Ergebnis steht im Snapshot. Die Firmware kopiert ihn unter einer Sperre von der Rechen-Task
// zur Anzeige, die Browser-Demo gibt ihn direkt weiter.
#pragma once
#include "orbit.h"

struct Snapshot {
  double now = 0;                         // Zeitpunkt der Position
  char   name[24] = "";
  bool   sample = false;                  // mitgelieferte Beispieldaten statt frischer Bahndaten
  double epoch = 0;                       // Stand der Bahndaten
  bool   ok = false;                      // look ist gültig
  Look   look;
  bool   rising = false;                  // steigt gerade
  float  sunEl = 0;
  PassFinder::State state = PassFinder::Idle;
  Pass   pass;                            // laufender oder nächster Überflug, gültig bei state == Found
};

class Tracker {
public:
  bool load(const char* name, const char* line1, const char* line2, bool sample);
  void setSite(const Site& site) { site_ = site; restart_ = true; }
  void setMinElevation(float deg) { minEl_ = deg; restart_ = true; }   // Überflüge mit niedrigerem Höchststand auslassen
  // Bringt den Snapshot auf den Stand von now und sucht mit höchstens etwa budget Positionen weiter
  void work(double now, int budget);
  const Snapshot& snapshot() const { return snap_; }

private:
  Satellite  sat_;
  Site       site_;
  PassFinder finder_;
  Snapshot   snap_;
  float  minEl_ = 10;
  double searchedFrom_ = 0;
  bool   restart_ = true;
};
