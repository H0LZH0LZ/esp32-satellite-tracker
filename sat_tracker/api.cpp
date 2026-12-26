#include "api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "presets.h"
#include "settings.h"

size_t api::fleetJson(const Fleet& f, const Planner* planner, double now, char* out, size_t size) {
  size_t n = size_t(snprintf(out, size, "{\"now\":%.0f,\"auto\":%d,\"cur\":%d,\"max\":%d,\"sats\":[", now, f.automatic(), f.current(), Fleet::MAX));
  for (int i = 0; i < f.count(); i++) {
    const Fleet::Entry& e = f.entry(i);
    const Snapshot& s = f.snapshot(i);
    char name[80], id[12];
    snprintf(id, sizeof id, "%lu", (unsigned long)e.id);
    jsonString(name, sizeof name, 0, e.name[0] ? e.name : id);
    char pass[160] = "";
    if (s.state == PassFinder::Found)
      snprintf(pass, sizeof pass, ",\"rise\":%.0f,\"top\":%.0f,\"set\":%.0f,\"max\":%.0f,\"sight\":%d,\"from\":%.0f,\"to\":%.0f",
               s.pass.rise, s.pass.top, s.pass.set, s.pass.maxEl, int(s.pass.sight), s.pass.visFrom, s.pass.visTo);
    const int k = snprintf(out + n, size - n, "%s{\"id\":%s,\"name\":%s,\"bright\":%d,\"data\":%d,\"epoch\":%.0f,\"err\":%d,\"state\":%d%s}",
                           i ? "," : "", id, name, e.bright, !e.data.id ? 0 : e.sample ? 1 : 2, e.data.epoch,
                           planner ? int(planner->last(e.id)) : 0, int(s.state), pass);
    if (n + size_t(k) + 3 > size) break;  // kann bei ausreichendem Puffer nicht vorkommen
    n += size_t(k);
  }
  return n + size_t(snprintf(out + n, size - n, "]}"));
}

const char* api::command(Fleet& f, const char* cmd, const char* value, const char* on) {
  if (!strcmp(cmd, "auto")) { f.setAutomatic(*on == '1'); return "ok"; }
  char* end;
  const unsigned long id = strtoul(value, &end, 10);
  if (*value < '0' || *value > '9' || *end || !id || id > 999999999) return "badid";
  if (!strcmp(cmd, "add")) {
    if (f.find(uint32_t(id)) >= 0) return "exists";
    for (const Preset& p : PRESETS) if (p.id == id) return f.add(p.id, p.name, p.bright) ? "ok" : "fullsat";
    return f.add(uint32_t(id), "", *on == '1') ? "ok" : "fullsat";
  }
  const int i = f.find(uint32_t(id));
  if (i < 0) return "notfound";
  if (!strcmp(cmd, "remove")) { if (f.count() == 1) return "lastsat"; f.remove(uint32_t(id)); return "ok"; }
  if (!strcmp(cmd, "select")) { f.select(i); return "ok"; }
  if (!strcmp(cmd, "bright")) { f.setBright(i, *on == '1'); return "ok"; }
  return "notfound";
}

size_t api::packFrame(const uint16_t* px, int count, uint8_t* out) {
  size_t n = 0;
  for (int i = 0; i < count;) {
    int k = 1;
    while (k < 255 && i + k < count && px[i + k] == px[i]) k++;
    out[n++] = uint8_t(k);
    out[n++] = uint8_t(px[i]);
    out[n++] = uint8_t(px[i] >> 8);
    i += k;
  }
  return n;
}
