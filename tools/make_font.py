#!/usr/bin/env python3
"""Erzeugt sat_tracker/font.h aus der Schrift Raleway (SIL Open Font License 1.1).

    pip install -r requirements.txt fonttools
    python3 tools/make_font.py

Die Schrift wird von GitHub (google/fonts) geladen. Nur nötig, wenn Größen oder Zeichen dazukommen.
"""
import io
import urllib.request
from pathlib import Path

from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from PIL import Image, ImageDraw, ImageFont

URL = "https://raw.githubusercontent.com/google/fonts/main/ofl/raleway/Raleway%5Bwght%5D.ttf"
ROOT = Path(__file__).resolve().parent.parent
TEXT = "".join(map(chr, range(32, 127))) + "ÄÖÜäöüßéèáóñç°·–−…"
FONTS = [   # Name, Strichstärke, Größe in Pixeln, Zeichen
    ("LABEL", 700, 9, TEXT),
    ("SMALL", 600, 11, TEXT),
    ("VALUE", 700, 16, TEXT),
    ("TITLE", 700, 21, TEXT),
    ("BIG", 700, 42, "0123456789:"),
]
# In 11 px verschwimmt das Gradzeichen zu einem Punkt, darum von Hand: Deckkraft 0 bis 15
OVERRIDES = {("SMALL", "°"): (1, -8, ["2CC2", "C22C", "C22C", "2CC2"])}   # links, oben, Zeilen


def lining(font):
    """Versalziffern statt der tanzenden Mediävalziffern, die Raleway von sich aus benutzt (OpenType: lnum)"""
    gsub, swap = font["GSUB"].table, {}
    for rec in gsub.FeatureList.FeatureRecord:
        if rec.FeatureTag == "lnum":
            for i in rec.Feature.LookupListIndex:
                for table in gsub.LookupList.Lookup[i].SubTable:
                    swap.update(getattr(table, "ExtSubTable", table).mapping)
    for table in font["cmap"].tables:
        for c in map(ord, "0123456789"):
            if table.isUnicode() and c in table.cmap:
                table.cmap[c] = swap.get(table.cmap[c], table.cmap[c])   # Tabellen teilen sich manchmal die Daten


def cut(raw, weight):
    font = instantiateVariableFont(TTFont(io.BytesIO(raw)), {"wght": weight})
    lining(font)
    out = io.BytesIO()
    font.save(out)
    return out.getvalue()


def main():
    raw = urllib.request.urlopen(URL).read()
    ttf = {w: cut(raw, w) for w in {f[1] for f in FONTS}}
    out = ["// ERZEUGT von tools/make_font.py aus Raleway – nicht von Hand ändern.",
           "// Copyright 2010 The Raleway Project Authors, SIL Open Font License 1.1 (LICENSE.Raleway).",
           "// 4 Bit Deckkraft je Pixel, zeilenweise, linkes Pixel oben. Ziffern sind alle gleich breit.",
           "#pragma once", '#include "gfx.h"', ""]
    total = 0
    for name, weight, size, chars in FONTS:
        font = ImageFont.truetype(io.BytesIO(ttf[weight]), size)
        digit = max(round(font.getlength(c)) for c in "0123456789")
        glyphs, data = [], []
        for c in sorted(set(chars)):
            adv = digit if c.isdigit() else round(font.getlength(c))
            if c == " ":
                adv = max(adv, round(size * 0.32))   # sonst kleben kleine Wörter zusammen
            x0, y0, x1, y1 = font.getbbox(c, anchor="ls")
            x0, x1 = x0 - 1, x1 + 1
            w, h = (x1 - x0, y1 - y0) if c != " " else (0, 0)
            if (name, c) in OVERRIDES:
                left, y0, rows = OVERRIDES[name, c]
                glyphs.append(f"  {{0x{ord(c):04X}, {left}, {y0}, {len(rows[0])}, {len(rows)}, {len(rows[0]) + 2}, {len(data)}}},")
                data += bytes.fromhex("".join(rows))
                continue
            # Ziffern nach dem sichtbaren Strich in ihrem Feld zentrieren, sonst klaffen Lücken neben der 1
            left = (digit - w + 1) // 2 if c.isdigit() else x0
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
