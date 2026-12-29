#!/usr/bin/env python3
"""Build demo/app/mugi_film_atlas.png from the 48 Mugi sprite PNGs.

The v5.2 film layer shows the atlas through `contentsRect` keyframes, so one
1024-class texture replaces 30 per-pose image loads.  Grid: 8 columns x 6 rows
of 192x192 cells (192 px = 64 pt at @3x, the pet's on-screen size).

Cell order (index = row * 8 + column):
  0..23   kRCDuoPoseName       (stand .. walk5)
  24..29  kRCDuoWalkRightName  (mugi_walk0_r .. mugi_walk5_r)
  30..47  kRCDuoFxName         (rx_a_1 .. rx_c_6)
"""
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "demo" / "app"

COLS, ROWS, CELL = 8, 6, 192

POSES = (
    "stand sit smile wave bow jump beg tilt fetch cuddle belly relax "
    "scratch yawn drowsy sleep snack butterfly walk0 walk1 walk2 walk3 "
    "walk4 walk5"
).split()
WALK_RIGHT = [f"walk{i}_r" for i in range(6)]
FX = [f"rx_{c}_{k}" for c in "abc" for k in range(1, 7)]

NAMES = ["mugi_" + n for n in POSES + WALK_RIGHT + FX]
assert len(NAMES) == 48 and len(NAMES) == COLS * ROWS


def main() -> None:
    atlas = Image.new("RGBA", (COLS * CELL, ROWS * CELL), (0, 0, 0, 0))
    for index, name in enumerate(NAMES):
        sprite = Image.open(APP / f"{name}.png").convert("RGBA")
        want = (136, 136) if "_rx_" in name else (256, 256)
        if sprite.size != want:
            raise SystemExit(f"{name}.png is {sprite.size}, expected {want}")
        sprite = sprite.resize((CELL, CELL), Image.LANCZOS)
        col, row = index % COLS, index // COLS
        atlas.paste(sprite, (col * CELL, row * CELL), sprite)
    out = APP / "mugi_film_atlas.png"
    atlas.save(out, optimize=True)
    print(f"wrote {out} {atlas.size[0]}x{atlas.size[1]} ({out.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
