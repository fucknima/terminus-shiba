#!/usr/bin/env python3
"""tools/akamugi_bubble.py — Akamugi v7.8 二狗 tap speech bubbles (84 PNGs, 216x78 RGBA).

Replaces the v7.2 reaction stickers (dog action cards).  A tap pops a speech
bubble above the dog's head with a short quip.  6 phrases in fixed order:

    hello  你好啊      mad    莫挨老子
    pet    摸摸我嘛    bark   汪！汪！
    hungry 饿啦        sleepy 困困

Each phrase renders 14 frames @ 12 fps into demo/app/akamugi_bubble_<name>_<f>.png
(216x78 px = 72x26 pt @3x; the tail tip sits at the bottom centre so the view
can ride the container at frame (-4, -21, 72, 26):

    f0     pop-in   scale 0.55  alpha 0.70
    f1     pop-in   scale 0.80  alpha 0.92
    f2-f9  hold     scale 1.00  alpha 1.00
    f10    pop-out  scale 0.82  alpha 0.75
    f11    pop-out  scale 0.60  alpha 0.35
    f12,13 fully transparent (alpha 0)

The bubble is a cream rounded rectangle + downward tail (fill #FFF8EA, ink
#522610, 1.4 pt stroke) with the text centred in the rounded part, rendered
with the bundled OFL font tools/fonts/ZCOOLKuaiLe-Regular.ttf (12 px/pt
master, 4x supersampled, LANCZOS down to the 3x output).

Writes tools/akamugi_bubble.json with every output file's sha256/bytes and
supports `--check` to verify existing outputs (idempotent).
"""
import hashlib
import json
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = Path(__file__).resolve().parent.parent
APP_DIR = ROOT / "demo" / "app"
JSON_PATH = ROOT / "tools" / "akamugi_bubble.json"
FONT_PATH = ROOT / "tools" / "fonts" / "ZCOOLKuaiLe-Regular.ttf"

W_PT, H_PT = 72.0, 26.0
SCALE = 3
W_PX, H_PX = int(W_PT * SCALE), int(H_PT * SCALE)   # 216 x 78
SUPER = 4
M = SCALE * SUPER                                    # 12 px per pt (master)
MW, MH = int(W_PT * M), int(H_PT * M)               # 864 x 312

FRAMES = 14
FPS = 12

PHRASES = [
    ("hello", "你好啊"),
    ("mad", "莫挨老子"),
    ("pet", "摸摸我嘛"),
    ("bark", "汪！汪！"),
    ("hungry", "饿啦"),
    ("sleepy", "困困"),
]

FILL = (0xFF, 0xF8, 0xEA, 255)
INK = (0x52, 0x26, 0x10, 255)
STROKE_PT = 1.4
RECT_PT = (0.7, 0.7, 71.3, 19.5)     # x0, y0, x1, y1
RADIUS_PT = 6.0
TAIL_PT = [(29.6, 19.2), (42.4, 19.2), (36.0, 25.2)]
TEXT_PT = 11.5

# (scale, alpha) for the 14 frames
SEQ = [
    (0.55, 0.70), (0.80, 0.92),
    (1.0, 1.0), (1.0, 1.0), (1.0, 1.0), (1.0, 1.0),
    (1.0, 1.0), (1.0, 1.0), (1.0, 1.0), (1.0, 1.0),
    (0.82, 0.75), (0.60, 0.35),
    (0.0, 0.0), (0.0, 0.0),
]
assert len(SEQ) == FRAMES


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def build_master(text: str) -> Image.Image:
    mask = Image.new("L", (MW, MH), 0)
    draw = ImageDraw.Draw(mask)
    x0, y0, x1, y1 = (v * M for v in RECT_PT)
    draw.rounded_rectangle([x0, y0, x1, y1], radius=RADIUS_PT * M, fill=255)
    draw.polygon([(x * M, y * M) for x, y in TAIL_PT], fill=255)

    stroke = max(1, int(round(STROKE_PT * M)))
    dilated = mask.filter(ImageFilter.MaxFilter(stroke * 2 + 1))

    master = Image.new("RGBA", (MW, MH), (0, 0, 0, 0))
    stroke_layer = Image.new("RGBA", (MW, MH), INK)
    stroke_layer.putalpha(dilated)
    master = Image.alpha_composite(master, stroke_layer)
    fill_layer = Image.new("RGBA", (MW, MH), FILL)
    fill_layer.putalpha(mask)
    master = Image.alpha_composite(master, fill_layer)

    font = ImageFont.truetype(str(FONT_PATH), int(round(TEXT_PT * M)))
    probe = ImageDraw.Draw(Image.new("RGBA", (8, 8)))
    bbox = probe.textbbox((0, 0), text, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    cx = MW / 2.0
    cy = (RECT_PT[1] + RECT_PT[3]) / 2.0 * M
    tx = cx - tw / 2.0 - bbox[0]
    ty = cy - th / 2.0 - bbox[1]
    text_layer = Image.new("RGBA", (MW, MH), (0, 0, 0, 0))
    ImageDraw.Draw(text_layer).text((tx, ty), text, font=font, fill=INK)
    master = Image.alpha_composite(master, text_layer)
    return master


def build_frame(master: Image.Image, scale: float, alpha: float) -> Image.Image:
    if alpha <= 0.0 or scale <= 0.0:
        return Image.new("RGBA", (W_PX, H_PX), (0, 0, 0, 0))
    sw, sh = max(1, int(round(MW * scale))), max(1, int(round(MH * scale)))
    scaled = master.resize((sw, sh), Image.LANCZOS)
    canvas = Image.new("RGBA", (MW, MH), (0, 0, 0, 0))
    ax, ay = 36.0 * M, 25.2 * M
    ox = int(round(ax - ax * scale))
    oy = int(round(ay - ay * scale))
    canvas.alpha_composite(scaled, (max(0, ox), max(0, oy)))
    if alpha < 0.999:
        r, g, b, a = canvas.split()
        a = a.point(lambda v: int(v * alpha))
        canvas = Image.merge("RGBA", (r, g, b, a))
    return canvas.resize((W_PX, H_PX), Image.LANCZOS)


def build():
    outputs = {}
    for name, text in PHRASES:
        master = build_master(text)
        files = []
        for f, (scale, alpha) in enumerate(SEQ):
            img = build_frame(master, scale, alpha)
            out = APP_DIR / f"akamugi_bubble_{name}_{f}.png"
            img.save(out, optimize=True)
            data = out.read_bytes()
            files.append({"file": out.name, "bytes": len(data),
                          "sha256": sha256_bytes(data)})
        outputs[name] = {"phrase": text, "frames": files}
        print(f"{name} ({text}): {len(files)} frames")
    report = {
        "schema": 1,
        "cell": [W_PX, H_PX],
        "frames": FRAMES,
        "fps": FPS,
        "phrases": outputs,
    }
    JSON_PATH.write_text(json.dumps(report, ensure_ascii=False, indent=1) + "\n")
    print(f"wrote {JSON_PATH}")


def check():
    report = json.loads(JSON_PATH.read_text())
    bad = 0
    for name, info in report["phrases"].items():
        for f in info["frames"]:
            p = APP_DIR / f["file"]
            if not p.is_file():
                print("missing", p.name)
                bad += 1
                continue
            data = p.read_bytes()
            if len(data) != f["bytes"] or sha256_bytes(data) != f["sha256"]:
                print("mismatch", p.name)
                bad += 1
    if bad:
        raise SystemExit(f"{bad} files do not match {JSON_PATH.name}")
    print("PASS")


def main(argv):
    if "--check" in argv:
        check()
    else:
        build()


if __name__ == "__main__":
    main(sys.argv[1:])
