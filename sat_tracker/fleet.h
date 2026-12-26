// Die gewählten Satelliten: Auswahl, Auto-Modus und Rechenzeit für alle. Ohne Arduino.
#pragma once
#include "tracker.h"

// Was Weltkarte und Liste zusätzlich zum Snapshot brauchen
struct Overview {
  static constexpr int ROWS = 7;
  struct Row { char name[25] = ""; bool current = false; Upcoming pass; };
  Track track;                            // Bodenspur des gewählten Satelliten
  Row   rows[ROWS];                       // nächste Überflüge aller Satelliten, der früheste zuerst
  int   count = 0;
  bool  complete = false;                 // Liste ist fertig gerechnet
  float lat = 0, lon = 0;                 // eigener Standort
};

class Fleet {
public:
  static constexpr int MAX = 12;

  struct Entry {
    Elements data;                        // data.id == 0: noch keine Bahndaten
    uint32_t id = 0;
    char     name[25] = "";
    bool     bright = false;
    bool     sample = false;
  };

  void loadPresets();                     // Vorauswahl mit Beispieldaten
  // Neu aufnehmen (ohne Bahndaten, die kommen mit setData). false: Liste voll oder schon enthalten.
  bool add(uint32_t id, const char* name, bool bright);
  bool remove(uint32_t id);
  bool setData(const Elements& e, bool sample);   // false: unbekannte Nummer oder unbrauchbare Bahn
  void setBright(int i, bool on);
  void restorePresets();                  // zurück zur Vorauswahl, schon geladene Bahndaten bleiben
  void clear();

  int  count() const { return count_; }
  int  find(uint32_t id) const;
  const Entry& entry(int i) const { return entries_[i]; }
  const Snapshot& snapshot(int i) const { return trackers_[i].snapshot(); }

  void setSite(const Site& s);
  void setFilter(const PassFilter& f);

  void select(int i);                     // beendet den Auto-Modus
  void next() { if (count_) select((current_ + 1) % count_); }
  void setAutomatic(bool on) { automatic_ = on; }
  bool automatic() const { return automatic_; }
  int  current() const { return current_; }

  void work(double now, int budget);      // Position des gewählten, Überflüge der Reihe nach für alle
  bool searching() const;
  Snapshot view() const;                  // was die Anzeige braucht
  bool planning() const { return !planned_ || track_.count < Track::POINTS; }   // Liste oder Bodenspur noch in Arbeit
  void overview(Overview& out) const;
  // Beginn des nächsten Überflugs nach t (beim gewählten Satelliten, im Auto-Modus bei allen), 0 = keiner.
  // Rechnet am Stück, nur für die Demo.
  double nextStart(double t, bool visible) const;

private:
  void setup(int i);
  Entry   entries_[MAX];
  Tracker trackers_[MAX];
  Site    site_;
  PassFilter filter_;
  int  count_ = 0, current_ = 0, turn_ = 0;
  bool automatic_ = false;
  Track track_;
  uint32_t trackOf_ = 0;                  // Satellit, zu dem track_ gehört
  int  listTurn_ = 0, idle_ = 0;          // idle_: so viele hintereinander hatten nichts zu tun
  bool planned_ = false;
};
