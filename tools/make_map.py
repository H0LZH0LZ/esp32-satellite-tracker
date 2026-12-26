#!/usr/bin/env python3
"""Erzeugt sat_tracker/worldmap.h: Landflächen der Weltkarte aus Natural Earth (gemeinfrei).

    pip install -r requirements.txt
    python3 tools/make_map.py

320 x 142 Pixel, 1,125 Grad je Pixel, von 82,1 Grad Nord bis 77,6 Grad Süd. Nur nötig, wenn sich die Größe ändert.
"""
import json
import urllib.request
from pathlib import Path

from PIL import Image, ImageDraw

URL = "https://raw.githubusercontent.com/nvkelso/natural-earth-vector/v5.1.2/geojson/ne_110m_land.geojson"
ROOT = Path(__file__).resolve().parent.parent
W, H, TOP, STEP, FINE = 320, 142, 82.125, 1.125, 8   # FINE: so viel feiner zeichnen, dann verkleinern


def main():
    land = json.load(urllib.request.urlopen(URL))
    img = Image.new("L", (W * FINE, H * FINE))
    draw = ImageDraw.Draw(img)
    for f in land["features"]:
        g = f["geometry"]
        for poly in [g["coordinates"]] if g["type"] == "Polygon" else g["coordinates"]:
            for i, ring in enumerate(poly):   # der erste Ring ist Land, weitere sind Binnenmeere
                draw.polygon([((x + 180) / STEP * FINE, (TOP - y) / STEP * FINE) for x, y in ring], fill=0 if i else 255)
    px = [round(v / 17) for v in img.resize((W, H), Image.BOX).tobytes()]
    data = [px[i] << 4 | px[i + 1] for i in range(0, len(px), 2)]
    out = ["// ERZEUGT von tools/make_map.py aus Natural Earth 1:110 Mio. (gemeinfrei) – nicht von Hand ändern.",
           "// Anteil Land je Pixel, 4 Bit, zeilenweise, linkes Pixel oben.", "#pragma once", "#include <stdint.h>", "",
           f"static constexpr int MAP_W = {W}, MAP_H = {H};",
           f"static constexpr float MAP_TOP = {TOP}f, MAP_STEP = {STEP}f;   // Breite am oberen Rand, Grad je Pixel",
           "static const uint8_t MAP_LAND[] = {"]
    out += ["  " + ",".join(map(str, data[i:i + 40])) + "," for i in range(0, len(data), 40)]
    (ROOT / "sat_tracker/worldmap.h").write_text("\n".join(out + ["};", ""]), encoding="utf-8")
    print(f"worldmap.h: {len(data) / 1024:.0f} KB im Flash")


if __name__ == "__main__":
    main()
