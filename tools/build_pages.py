#!/usr/bin/env python3
"""Baut aus web/ alles, was der Browser bekommt:

  sat_tracker/webpage.h     Webseite des Geräts (gzip) und Schrift, gehört ins Repository
  build/demo/index.html     dieselbe Seite als Demo mit simuliertem Gerät, eine einzige Datei

    pip install -r requirements.txt
    python3 tools/build_pages.py            beides
    python3 tools/build_pages.py --device   nur die Seite des Geräts, ohne WebAssembly
    python3 tools/build_pages.py --check    prüft nur, ob webpage.h zu web/ passt
"""
import base64
import gzip
import json
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VERSION = subprocess.run([sys.executable, str(ROOT / "tools/version.py")], capture_output=True, text=True, check=True).stdout.strip()   # für die Demo
CODE = ["gp", "orbit", "tracker", "fleet", "planner", "settings", "api", "gfx", "view"]
REGIONS = ("Africa/", "America/", "Antarctica/", "Asia/", "Atlantic/", "Australia/", "Europe/", "Indian/", "Pacific/")


def read(p):
    return (ROOT / p).read_text(encoding="utf-8")


def zones():
    """{POSIX-Regel: "Zone Zone …"} aus der Zeitzonen-Datenbank. Die Regel steht am Ende jeder Datei."""
    import tzdata
    base = Path(tzdata.__file__).parent / "zoneinfo"
    out = {}
    for name in sorted((base.parent / "zones").read_text().split()):
        if not name.startswith(REGIONS) and name != "UTC":
            continue
        rule = (base / name).read_bytes().rstrip(b"\n").rsplit(b"\n", 1)[-1].decode()
        # Namen wie <+03> versteht die C-Bibliothek des ESP32 noch nicht, angezeigt werden sie nirgends
        rule = re.sub(r"<[^>]*>", "XXX", rule)
        out.setdefault(rule, []).append(name)
    return {k: " ".join(v) for k, v in out.items()}


def c_array(name, data):
    rows = (",".join(map(str, data[i:i + 32])) for i in range(0, len(data), 32))
    return f"static const uint8_t {name}[] PROGMEM = {{\n" + ",\n".join(rows) + f"\n}};\nstatic const size_t {name}_LEN = {len(data)};\n"


def strip(s):
    return re.sub(r"<!--.*?-->\n?", "", s, flags=re.S)


def device(page):
    html = strip(page.replace("<script>/*DEMOJS*/</script>\n", ""))
    gz = gzip.compress(html.encode(), 9, mtime=0)
    head = ("// ERZEUGT von tools/build_pages.py aus web/index.html – nicht von Hand ändern.\n"
            "// Schrift Raleway, SIL Open Font License (web/font-OFL.txt)\n#pragma once\n#include <Arduino.h>\n\n")
    return html, head + c_array("PAGE_GZ", gz) + c_array("FONT_WOFF2", (ROOT / "web/font.woff2").read_bytes()), len(gz)


def demo(page):
    out = ROOT / "build/demo"
    out.mkdir(parents=True, exist_ok=True)
    zig = os.environ.get("ZIG", f"{sys.executable} -m ziglang").split()
    wasm = ROOT / "build/sat.wasm"
    subprocess.run([*zig, "c++", "-target", "wasm32-wasi", "-O2", f"-DBUILD_VERSION={VERSION}", "-std=c++17", "-fno-exceptions", "-fno-rtti", "-mexec-model=reactor",
                    "-w", "-Wl,--strip-all", "-o", wasm, ROOT / "emu/emu.cpp", *(ROOT / "sat_tracker" / f"{n}.cpp" for n in CODE),
                    *sorted((ROOT / "sat_tracker/sgp4").glob("*.cpp"))], check=True)
    b64 = lambda p: base64.b64encode(p.read_bytes()).decode()
    meta = ('<meta name="claude:search" content="Demo eines Satelliten-Trackers für das LILYGO T-Display-S3: Einstellungsseite des Geräts mit simuliertem '
            'Display, Himmelsradar, Countdown bis zum nächsten Überflug von ISS und anderen Satelliten, Zeitraffer und Tasten. Deutsch und Englisch.">')
    html = strip(page.replace("<!--META-->", meta).replace("<!--DEMO-->", read("web/demo.html").strip()))
    html = html.replace("<title>Satelliten-Tracker</title>", "<title>Satelliten-Tracker Demo</title>")
    html = re.sub(r'<small class="cap".*?</small>\n', "", html)
    html = html.replace("url(font.woff2)", f"url(data:font/woff2;base64,{b64(ROOT / 'web/font.woff2')})")
    html = html.replace("</head>", "<style>\n" + read("web/board.css") + "</style></head>", 1)
    html = html.replace("/*DEMOJS*/", f"window.SAT_WASM='{b64(wasm)}';\n" + read("web/demo.js"))
    html = html.replace("</body>", "<script src=\"tasten.js\"></script>\n<script>boardKeys.demo('#lcd','#boot','#key')</script>\n</body>", 1)
    (out / "index.html").write_text(html, encoding="utf-8")
    (out / "tasten.js").write_text(read("web/tasten.js"), encoding="utf-8")   # Tasten am gezeichneten Board, auch für die Projektseite
    print(f"Demo: {len(html) / 1024:.0f} KB")


def main():
    page = read("web/index.html")
    for mark in ("/*ZONES*/", "/*DEMOJS*/", "<!--DEMO-->", "<!--META-->"):
        assert page.count(mark) == 1, mark
    page = page.replace("/*ZONES*/", "window.ZONES=" + json.dumps(zones(), separators=(",", ":")))
    html, header, size = device(page)
    target = ROOT / "sat_tracker/webpage.h"
    if "--check" in sys.argv:
        # Entpackt vergleichen: Je nach zlib-Version sieht dasselbe gepackt anders aus
        nums = re.search(r"PAGE_GZ\[\] PROGMEM = \{\n(.*?)\n\}", target.read_text(encoding="utf-8"), re.S)[1]
        if gzip.decompress(bytes(map(int, nums.replace("\n", "").split(",")))) != html.encode():
            sys.exit("sat_tracker/webpage.h ist veraltet: python3 tools/build_pages.py")
        return
    if not target.exists() or target.read_text(encoding="utf-8") != header:
        target.write_text(header, encoding="utf-8")
    print(f"Seite des Geräts: {len(html.encode()) / 1024:.0f} KB, gepackt {size / 1024:.0f} KB")
    if "--device" not in sys.argv:
        demo(page)


if __name__ == "__main__":
    main()
