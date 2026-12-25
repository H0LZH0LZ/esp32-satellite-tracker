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
"$cxx" "${flags[@]}" "${own[@]}" -o "$out/orbit" tests/test_orbit.cpp sat_tracker/orbit.cpp "$out"/*.o
"$out/orbit"
if [ -f tests/test_view.cpp ]; then
  "$cxx" "${flags[@]}" "${own[@]}" -o "$out/view" tests/test_view.cpp sat_tracker/{orbit,tracker,gfx,view}.cpp "$out"/*.o
  "$out/view"
fi
