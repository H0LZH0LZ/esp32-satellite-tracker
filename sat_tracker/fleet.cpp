#include "fleet.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "presets.h"

void Fleet::loadPresets() {
  clear();
  for (const Preset& p : PRESETS) {
    char csv[512];
    Elements e;
    snprintf(csv, sizeof csv, "%s%s", GP_HEADER, p.data);
    add(p.id, p.name, p.bright);
    if (parseGp(csv, e)) setData(e, true);
  }
}

int Fleet::find(uint32_t id) const {
  for (int i = 0; i < count_; i++) if (entries_[i].id == id) return i;
  return -1;
}

void Fleet::setup(int i) {
  trackers_[i] = Tracker();
  trackers_[i].setSite(site_);
  trackers_[i].setFilter(filter_);
  const Entry& e = entries_[i];
  if (trackOf_ == e.id) trackOf_ = 0;     // neue Bahndaten: Bodenspur neu rechnen
  trackers_[i].load(e.data, e.name, e.bright, e.sample);
}

bool Fleet::add(uint32_t id, const char* name, bool bright) {
  if (!id || count_ == MAX || find(id) >= 0) return false;
  Entry& e = entries_[count_];
  e = Entry();
  e.id = id;
  e.bright = bright;
  if (name && *name) snprintf(e.name, sizeof e.name, "%.24s", name);
  setup(count_++);
  return true;
}

bool Fleet::remove(uint32_t id) {
  const int i = find(id);
  if (i < 0) return false;
  for (int k = i; k + 1 < count_; k++) { entries_[k] = entries_[k + 1]; trackers_[k] = trackers_[k + 1]; }
  count_--;
  if (current_ > i || current_ >= count_) current_ = current_ > 0 ? current_ - 1 : 0;
  return true;
}

void Fleet::setBright(int i, bool on) {
  entries_[i].bright = on;
  setup(i);
}

void Fleet::restorePresets() {
  static Entry old[MAX];                  // zu groß für den Stack einer Task
  const int n = count_;
  for (int i = 0; i < n; i++) old[i] = entries_[i];
  loadPresets();
  for (int i = 0; i < n; i++) if (old[i].data.id && !old[i].sample) setData(old[i].data, false);
}

void Fleet::clear() { count_ = current_ = turn_ = 0; }

bool Fleet::setData(const Elements& data, bool sample) {
  const int i = find(data.id);
  Satellite probe;
  if (i < 0 || !probe.load(data)) return false;
  Entry& e = entries_[i];
  e.data = data;
  e.sample = sample;
  if (!e.name[0]) snprintf(e.name, sizeof e.name, "%s", data.name);   // selbst hinzugefügt: Name von CelesTrak
  setup(i);
  return true;
}

void Fleet::setSite(const Site& s) {
  site_ = s;
  for (int i = 0; i < count_; i++) trackers_[i].setSite(s);
}

void Fleet::setFilter(const PassFilter& f) {
  filter_ = f;
  for (int i = 0; i < count_; i++) trackers_[i].setFilter(f);
}

void Fleet::select(int i) {
  automatic_ = false;
  if (i >= 0 && i < count_) current_ = i;
}

void Fleet::work(double now, int budget) {
  if (!count_) return;
  // Reihum suchen; wer nichts zu tun hat, kostet nichts
  trackers_[current_].search(now, budget);
  turn_ = (turn_ + 1) % count_;
  if (turn_ != current_) trackers_[turn_].search(now, budget);
  if (automatic_) {
    int best = -1;
    for (int i = 0; i < count_; i++) {
      const Snapshot& s = trackers_[i].snapshot();
      if (s.state != PassFinder::Found || now > s.pass.set) continue;
      if (best < 0 || s.pass.rise < trackers_[best].snapshot().pass.rise) best = i;
    }
    if (best >= 0) current_ = best;       // läuft einer, bleibt er bis zum Untergang: Er hat zuerst begonnen
  }
  trackers_[current_].locate(now);

  if (trackOf_ != entries_[current_].id) { trackOf_ = entries_[current_].id; track_ = Track(); }
  if (searching()) { planned_ = false; idle_ = 0; return; }   // erst die Hauptsache, dann Karte und Liste
  trackers_[current_].extend(track_, now, budget);
  listTurn_ = (listTurn_ + 1) % count_;
  idle_ = trackers_[listTurn_].lookAhead(now, budget) ? 0 : idle_ + 1;
  planned_ = idle_ >= count_;
}

void Fleet::overview(Overview& o) const {
  o.track = track_;
  o.lat = float(site_.lat);
  o.lon = float(site_.lon);
  o.complete = planned_;
  o.count = 0;
  int at[MAX] = {};                       // je Satellit der nächste noch nicht übernommene
  while (o.count < Overview::ROWS) {
    int best = -1;
    for (int i = 0; i < count_; i++) {
      if (at[i] >= trackers_[i].ahead()) continue;
      if (best < 0 || trackers_[i].ahead(at[i]).rise < trackers_[best].ahead(at[best]).rise) best = i;
    }
    if (best < 0) break;
    Overview::Row& r = o.rows[o.count++];
    snprintf(r.name, sizeof r.name, "%s", entries_[best].name);
    r.current = best == current_;
    r.pass = trackers_[best].ahead(at[best]++);
  }
}

bool Fleet::searching() const {
  for (int i = 0; i < count_; i++) if (trackers_[i].searching()) return true;
  return false;
}

Snapshot Fleet::view() const {
  Snapshot s;
  if (count_) s = trackers_[current_].snapshot();
  s.index = current_;
  s.count = count_;
  s.automatic = automatic_;
  if (count_ && !s.name[0]) snprintf(s.name, sizeof s.name, "%lu", (unsigned long)entries_[current_].id);
  return s;
}

double Fleet::nextStart(double t, bool visible) const {
  double best = 0;
  for (int i = 0; i < count_; i++) {
    if (!automatic_ && i != current_) continue;
    if (visible && !entries_[i].bright) continue;
    Satellite sat;
    if (!sat.load(entries_[i].data)) continue;
    PassFinder f;
    const double end = t + 10 * 86400;
    double from = t;
    while (from < end) {
      f.start(sat, site_, from, filter_.minEl, end - from);
      while (f.step(1000) == PassFinder::Running) {}
      if (f.state() != PassFinder::Found) break;
      const Pass& p = f.pass();
      const double at = visible ? p.visFrom : p.rise;
      if ((!visible || p.sight == Sight::Visible) && at > t) {
        if (!best || at < best) best = at;
        break;
      }
      from = p.set + 1;
    }
  }
  return best;
}
