#!/usr/bin/env python3
"""Stellt die Projektseite im Ordner site/ zusammen: Seite, Demo, Installer und Firmware.

    pip install -r requirements.txt
    pio run && python3 tools/build_pages.py && python3 tools/build_site.py

Bootloader, Partitionen, boot_app0 und Firmware bleiben einzelne Dateien. So überschreibt ein Update
die gespeicherten Einstellungen nicht, sie liegen dazwischen im Bereich nvs (0x9000).
"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

from version import version as firmware_version

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "site"
BUILD = ROOT / ".pio/build/t-display-s3"


def commit():
    if os.environ.get("GITHUB_SHA"):
        return os.environ["GITHUB_SHA"][:7]
    return subprocess.run(["git", "rev-parse", "--short=7", "HEAD"], cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()


def main():
    version = firmware_version()
    core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
    shutil.rmtree(OUT, ignore_errors=True)
    (OUT / "firmware").mkdir(parents=True)
    for name in ("bootloader", "partitions", "firmware"):
        shutil.copy(BUILD / f"{name}.bin", OUT / "firmware")
    shutil.copy(core / "packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin", OUT / "firmware")
    for src, dst, text in (("web/site.html", "index.html", version), ("web/manifest.json", "manifest.json", f"{version} ({commit()})")):
        (OUT / dst).write_text((ROOT / src).read_text(encoding="utf-8").replace("__VERSION__", text), encoding="utf-8")
    shutil.copytree(ROOT / "web/ewt", OUT / "ewt")
    shutil.copytree(ROOT / "docs/img", OUT / "img")
    shutil.copytree(ROOT / "build/demo", OUT / "demo")
    for name in ("font.woff2", "font-OFL.txt"):
        shutil.copy(ROOT / "web" / name, OUT)
    for name in ("Schnellstart.pdf", "Quick-start.pdf"):
        shutil.copy(ROOT / "docs" / name, OUT)
    subprocess.run([sys.executable, str(ROOT / "tools/make_arduino.py"), str(OUT / "arduino")], check=True)
    (OUT / ".nojekyll").touch()
    size = sum(f.stat().st_size for f in OUT.rglob("*") if f.is_file())
    print(f"site/: Version {version} ({commit()}), {size / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
