#!/usr/bin/env python3
"""Erzeugt die Bilder und das GIF der README (docs/img/) aus dem Zeichencode der Firmware.

    pip install pillow        (dazu g++ oder clang++)
    python3 tools/make_preview.py
"""
import os
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
W, H = 320, 170
RISE = 1798263456                        # sichtbarer Überflug am 26.12.2026 über Berlin
RADAR, PASS, MAP, LIST = range(4)
SCENES = {                               # Name: (Zeit, Animation in ms, Ansicht[, Satellit, -1 = Auto-Modus])
    "radar": (RISE + 300, 500, RADAR),
    "radar-warten": (RISE - 1500, 500, RADAR),
    "ueberflug": (RISE - 1500, 500, PASS),
    "weltkarte": (RISE + 330, 500, MAP),
    "liste": (RISE - 1500, 500, LIST),
    "auto": (RISE + 1500, 500, RADAR, -1),
}


def render(exe, jobs):
    lines = "\n".join(" ".join(map(str, j)) for j in jobs).encode()
    raw = subprocess.run([exe], input=lines, capture_output=True, check=True).stdout
    size = W * H * 2
    for i in range(len(jobs)):
        px = memoryview(raw[i * size:(i + 1) * size]).cast("H")
        rgb = bytearray()
        for p in px:
            r, g, b = p >> 11, p >> 5 & 63, p & 31
            rgb += bytes((r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2))
        yield Image.frombytes("RGB", (W, H), bytes(rgb))


def gif(exe, lang, path):
    jobs = [(RISE + 215 - 12 + i / 10, i * 100, PASS, lang, 0) for i in range(0, 30)]
    jobs += [(RISE - 10 + i * 5, i * 100, RADAR, lang, 0) for i in range(0, 134)]
    seq = [f.resize((W * 2, H * 2), Image.NEAREST) for f in render(exe, jobs)]
    sample = Image.new("RGB", (W * 2, H * 2 * 6))
    for k in range(6):
        sample.paste(seq[k * len(seq) // 6], (0, k * H * 2))
    pal = sample.quantize(64, method=Image.Quantize.MEDIANCUT)
    seq = [f.quantize(palette=pal, dither=Image.Dither.NONE) for f in seq]
    seq[0].save(path, save_all=True, append_images=seq[1:], duration=100, loop=0, optimize=True)


def main():
    out = ROOT / "docs/img"
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        exe = str(Path(tmp, "render"))
        code = [ROOT / "sat_tracker" / f"{n}.cpp" for n in ("gp", "orbit", "tracker", "fleet", "settings", "gfx", "view")]
        subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-O2", "-w", "-o", exe, ROOT / "tools/render.cpp",
                        *code, *sorted((ROOT / "sat_tracker/sgp4").glob("*.cpp"))], check=True)
        jobs = [(*s[:3], lang, *(s[3:] or (0,))) for s in SCENES.values() for lang in (0, 1)]
        names = [n + suffix for n in SCENES for suffix in ("", "-en")]
        for name, img in zip(names, render(exe, jobs)):
            img.resize((W * 3, H * 3), Image.NEAREST).save(out / f"{name}.png", optimize=True)
        # GIF je Sprache: Vorwarnung, dann der ganze Überflug im Zeitraffer
        for lang, suffix in ((0, ""), (1, "-en")):
            gif(exe, lang, out / f"ueberflug{suffix}.gif")
    for f in sorted(out.iterdir()):
        print(f"{f.name}: {f.stat().st_size / 1024:.0f} KB")


if __name__ == "__main__":
    main()
