#!/usr/bin/env python3
"""Erzeugt tests/data/referenz.txt: Positionen und Überflüge aus Skyfield als Vergleichswerte.

    pip install skyfield skyfield-data numpy
    python3 tools/make_reference.py

Skyfield rechnet unabhängig von der Firmware (eigene Koordinaten, Sonnenstand aus der Ephemeride DE421).
Nur nötig, wenn sich die Prüffälle ändern sollen.
"""
import warnings
from pathlib import Path

import numpy as np
warnings.filterwarnings("ignore")
from skyfield.api import EarthSatellite, Loader, wgs84
from skyfield_data import get_skyfield_data_path

ROOT = Path(__file__).resolve().parent.parent
TLES = [   # echte, ältere Bahndaten
    ("1 25544U 98067A   14020.93268519  .00009878  00000-0  18200-3 0  5082",
     "2 25544  51.6498 109.4756 0003572  55.9686 274.8005 15.49815350868473"),
    ("1 25544U 98067A   08264.51782528 -.00002182  00000-0 -11606-4 0  2927",
     "2 25544  51.6416 247.4627 0006703 130.5360 325.0288 15.72125391563537"),
    ("1 28057U 03049A   06177.78615833  .00000060  00000-0  35940-4 0  1836",
     "2 28057  98.4283 247.6961 0000884  88.1964 271.9322 14.35478080140550"),
]
SITES = [(52.52, 13.405, 40), (-33.87, 151.21, 20), (-0.18, -78.47, 2850)]
DAYS, MIN_EL, DARK = 3, 10, -6

load = Loader(get_skyfield_data_path(), verbose=False)
ts = load.timescale(builtin=True)
eph = load("de421.bsp")
earth, sun = eph["earth"], eph["sun"]
unix = lambda t: (t.utc_datetime().timestamp())


def at(sec):
    """Unix-Zeit als Skyfield-Zeit. Tage und Sekunden getrennt, sonst zählen die Schaltsekunden seit 1970 mit."""
    sec = np.asarray(sec, dtype=float)
    return ts.utc(1970, 1, 1 + np.floor(sec / 86400), 0, 0, sec % 86400)


def main():
    out = ["# ERZEUGT von tools/make_reference.py mit Skyfield – nicht von Hand ändern.",
           "# T Zeile1 / Zeile2      Bahndaten",
           "# S Breite Länge Höhe    Standort",
           "# L t az el km lat lon alt sonnenhoehe beschienen",
           "# P aufgang hoechststand untergang maxEl az az az sichtbar_von sichtbar_bis (0 0 = nicht sichtbar)"]
    for l1, l2 in TLES:
        sat = EarthSatellite(l1, l2, "", ts)
        out += ["T", l1, l2]
        t0 = np.ceil(unix(sat.epoch) / 3600) * 3600
        for lat, lon, alt in SITES:
            pos = wgs84.latlon(lat, lon, alt)
            rel = sat - pos
            sunrel = earth + pos
            out.append(f"S {lat} {lon} {alt}")
            t = at(t0 + np.arange(0, DAYS * 86400, 7919))
            el, az, d = rel.at(t).altaz()
            sub = wgs84.geographic_position_of(sat.at(t))
            sel = sunrel.at(t).observe(sun).apparent().altaz()[0].degrees
            lit = sat.at(t).is_sunlit(eph)
            for i in range(len(t)):
                out.append(f"L {t0 + 7919 * i:.0f} {az.degrees[i]:.4f} {el.degrees[i]:.4f} {d.km[i]:.3f} "
                           f"{sub.latitude.degrees[i]:.4f} {sub.longitude.degrees[i]:.4f} {sub.elevation.km[i]:.3f} "
                           f"{sel[i]:.3f} {int(lit[i])}")
            tt, ev = sat.find_events(pos, at(t0), at(t0 + DAYS * 86400), altitude_degrees=0.0)
            tt, ev = [unix(x) for x in tt], list(ev)
            for i in range(len(ev) - 2):
                if ev[i:i + 3] != [0, 1, 2]:
                    continue
                a, m, b = tt[i:i + 3]
                e, z, _ = rel.at(at(np.array([a, m, b]))).altaz()
                s = at(np.arange(a, b, 0.5))
                ok = (rel.at(s).altaz()[0].degrees >= MIN_EL) & sat.at(s).is_sunlit(eph) \
                    & (sunrel.at(s).observe(sun).apparent().altaz()[0].degrees <= DARK)
                k = np.flatnonzero(ok)
                v = (a + k[0] / 2, a + k[-1] / 2) if len(k) else (0, 0)
                out.append(f"P {a:.1f} {m:.1f} {b:.1f} {e.degrees[1]:.3f} "
                           + " ".join(f"{x:.2f}" for x in z.degrees) + f" {v[0]:.1f} {v[1]:.1f}")
    path = ROOT / "tests/data/referenz.txt"
    path.write_text("\n".join(out) + "\n", encoding="utf-8")
    print(path, sum(x[0] == "P" for x in out), "Überflüge", sum(x[0] == "P" and not x.endswith(" 0.0 0.0") for x in out), "sichtbar")


if __name__ == "__main__":
    main()
