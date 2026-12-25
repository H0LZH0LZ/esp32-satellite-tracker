#!/usr/bin/env python3
"""Erzeugt sat_tracker/font.h aus der Schrift B612 (SIL Open Font License 1.1).

    pip install pillow
    python3 tools/make_font.py

Die Schrift wird von GitHub (google/fonts) geladen. Nur nötig, wenn Größen oder Zeichen dazukommen.
"""
import io
import urllib.request
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

URL = "https://raw.githubusercontent.com/google/fonts/main/ofl/b612/B612-{}.ttf"
ROOT = Path(__file__).resolve().parent.parent
TEXT = "".join(map(chr, range(32, 127))) + "ÄÖÜäöüßéèáóñç°·–−…"
FONTS = [   # Name, Schnitt, Größe in Pixeln, Zeichen
    ("LABEL", "Bold", 9, TEXT),
    ("SMALL", "Regular", 11, TEXT),
    ("VALUE", "Bold", 16, TEXT),
    ("TITLE", "Bold", 21, TEXT),
    ("BIG", "Bold", 42, "0123456789:"),
]


def main():
    ttf = {w: urllib.request.urlopen(URL.format(w)).read() for w in {f[1] for f in FONTS}}
    out = ["// ERZEUGT von tools/make_font.py aus B612 – nicht von Hand ändern.",
           "// Copyright 2012 The B612 Project Authors, SIL Open Font License 1.1 (LICENSE.B612).",
           "// 4 Bit Deckkraft je Pixel, zeilenweise, linkes Pixel oben. Ziffern sind alle gleich breit.",
           "#pragma once", '#include "gfx.h"', ""]
    total = 0
    for name, weight, size, chars in FONTS:
        font = ImageFont.truetype(io.BytesIO(ttf[weight]), size)
        digit = max(round(font.getlength(c)) for c in "0123456789")
        glyphs, data = [], []
        for c in sorted(set(chars)):
            adv = digit if c.isdigit() else round(font.getlength(c))
            x0, y0, x1, y1 = font.getbbox(c, anchor="ls")
            x0, x1 = x0 - 1, x1 + 1
            w, h = (x1 - x0, y1 - y0) if c != " " else (0, 0)
            left = x0 + (round((digit - font.getlength(c)) / 2) if c.isdigit() else 0)
            glyphs.append(f"  {{0x{ord(c):04X}, {left}, {y0 if h else 0}, {w}, {h}, {adv}, {len(data)}}},")
            if h <= 0:
                continue
            img = Image.new("L", (w, h))
            ImageDraw.Draw(img).text((-x0, -y0), c, font=font, fill=255, anchor="ls")
            px = [round(v / 17) for v in img.tobytes()]
            px += [0] * (len(px) & 1)
            data += [px[i] << 4 | px[i + 1] for i in range(0, len(px), 2)]
        assert len(data) < 65536
        cap = -font.getbbox("0", anchor="ls")[1]
        out.append(f"static const uint8_t FONT_{name}_DATA[] = {{")
        out += ["  " + ",".join(map(str, data[i:i + 40])) + "," for i in range(0, len(data), 40)]
        out += ["};", f"static const Glyph FONT_{name}_GLYPHS[] = {{   // Zeichen, links, oben, Breite, Höhe, Vorschub, Daten"]
        out += glyphs + ["};", f"static const Font FONT_{name} = {{FONT_{name}_GLYPHS, FONT_{name}_DATA, {len(glyphs)}, {cap}}};", ""]
        total += len(data) + len(glyphs) * 10
    (ROOT / "sat_tracker/font.h").write_text("\n".join(out), encoding="utf-8")
    print(f"font.h: {total / 1024:.0f} KB im Flash")


if __name__ == "__main__":
    main()
