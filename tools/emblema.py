#!/usr/bin/env python3
"""Rifà i file dell'icona in engine/piattaforma/emblema dal disegno del gioco (engine/build/foto <file> emblema <lato>).

Le misure fino a 64 sono disegnate una per una; 128 e 256 sono il 64 a multipli interi, così i pixel restano netti.
Serve Pillow (python3-pil). I file prodotti stanno nel repo: si rilancia solo se cambia il disegno."""
import pathlib, subprocess, tempfile
from PIL import Image

radice = pathlib.Path(__file__).resolve().parent.parent
dove = radice / "engine/piattaforma/emblema"; dove.mkdir(parents=True, exist_ok=True)
imm = {}
with tempfile.TemporaryDirectory() as d:
    for n in (16, 24, 32, 48, 64):
        f = pathlib.Path(d) / f"{n}.png"
        subprocess.run([radice / "engine/build/foto", f, "emblema", str(n)], check=True)
        i = Image.open(f); assert i.mode == "P" and i.size == (n, n), (i.mode, i.size)
        alfa = i.point(lambda c: 255 if c else 0, "L"); i = i.convert("RGB").convert("RGBA"); i.putalpha(alfa); imm[n] = i
for n in (128, 256):
    imm[n] = imm[64].resize((n, n), Image.Resampling.NEAREST)
for n, i in imm.items():
    i.save(dove / f"ecotono-{n}.png", optimize=True)
misure = sorted(imm)
imm[256].save(dove / "ecotono.ico", sizes=[(n, n) for n in misure], append_images=[imm[n] for n in misure if n != 256])
con = Image.open(dove / "ecotono.ico"); print("ecotono.ico:", sorted(con.info["sizes"]))
for n in misure:
    con.size = (n, n); con.load(); assert con.convert("RGBA").tobytes() == imm[n].tobytes(), f"la misura {n} non è quella disegnata"
    con = Image.open(dove / "ecotono.ico")
