#!/usr/bin/env python3
"""Baut die Browser-Demo als eine einzige Datei: build/demo/index.html.

    pip install ziglang==0.17.1
    python3 tools/build_demo.py

Der Zeichencode der Firmware wird unverändert zu WebAssembly übersetzt und in web/demo.html eingesetzt.
"""
import base64
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main():
    out = ROOT / "build/demo"
    out.mkdir(parents=True, exist_ok=True)
    zig = os.environ.get("ZIG", f"{sys.executable} -m ziglang").split()
    code = [ROOT / "sat_tracker" / f"{n}.cpp" for n in ("gp", "orbit", "tracker", "fleet", "gfx", "view")]
    wasm = ROOT / "build/sat.wasm"
    subprocess.run([*zig, "c++", "-target", "wasm32-wasi", "-O2", "-std=c++17", "-fno-exceptions", "-fno-rtti", "-mexec-model=reactor",
                    "-w", "-Wl,--strip-all", "-o", wasm, ROOT / "emu/emu.cpp", *code, *sorted((ROOT / "sat_tracker/sgp4").glob("*.cpp"))], check=True)
    page = (ROOT / "web/demo.html").read_text(encoding="utf-8")
    assert page.count("/*WASM*/") == 1
    (out / "index.html").write_text(page.replace("/*WASM*/", base64.b64encode(wasm.read_bytes()).decode()), encoding="utf-8")
    print(f"{out / 'index.html'}: {(out / 'index.html').stat().st_size / 1024:.0f} KB")


if __name__ == "__main__":
    main()
