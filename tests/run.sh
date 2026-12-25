#!/usr/bin/env bash
# Prüft Bahnrechnung und Zeichencode auf dem PC (braucht nur g++ oder clang++).
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
flags=(-std=c++17 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover)
own=(-Wall -Wextra)
cxx="${CXX:-g++}"
for f in sgp4unit sgp4io sgp4ext sgp4coord; do   # fremder Code: ohne Warnungen
  "$cxx" "${flags[@]}" -w -c -o "$out/$f.o" "sat_tracker/sgp4/$f.cpp"
done
pids=()
build() {   # Test und Quellen, alle gleichzeitig
  local t=$1; shift
  { "$cxx" "${flags[@]}" "${own[@]}" -o "$out/$t" "tests/test_$t.cpp" "${@/#/sat_tracker/}" "$out"/sgp4*.o && "$out/$t" > "$out/$t.log" 2>&1; } &
  pids+=($!)
}
build orbit orbit.cpp
build data gp.cpp orbit.cpp tracker.cpp fleet.cpp planner.cpp
build view gp.cpp orbit.cpp tracker.cpp fleet.cpp gfx.cpp view.cpp
bad=0
for p in "${pids[@]}"; do wait "$p" || bad=1; done
cat "$out"/*.log
exit $bad
