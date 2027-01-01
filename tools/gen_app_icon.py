#!/usr/bin/env python3
"""Render the Mugi app icon and in-app badge from the current Akamugi art.

v7.6: the icon is the *current* Akamugi dog (the `sit` clip, frame 120,
sampled from the same PR-head vector data as the film atlas), not the old
mugi_stand.png sprite (that PNG was removed in v5.9).  The script renders
the vector shapes with tools/akamugi_frames.c + tools/akamugi_render.py,
then composes:

  * demo/app/Assets.xcassets/AppIcon.appiconset/
      appicon-1024.png          light appearance (cream -> apricot)
      appicon-dark-1024.png     dark appearance  (warm deep brown)
      appicon-tinted-1024.png   tinted appearance (grey tile + light dog)
      Contents.json             three appearance entries (iOS 18+ format)
  * demo/app/Assets.xcassets/ErGouBadge.imageset/
      ErGouBadge.png (1x), ErGouBadge@2x.png (2x), ErGouBadge@3x.png (3x)
      Contents.json             transparent dog for the in-app badge

Idempotent: re-running rewrites the same bytes.  Needs gcc + cairosvg +
Pillow (the same toolchain tools/akamugi_render.py uses on the Linux box).
"""
import json
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import akamugi_render as R  # noqa: E402

APP = ROOT / "demo" / "app"
ASSETS = APP / "Assets.xcassets"
ICON_DIR = ASSETS / "AppIcon.appiconset"
BADGE_DIR = ASSETS / "ErGouBadge.imageset"

ICON_SIZE = 1024
POSE = ("sit", 120)          # the smiling "look up" sit frame from the film

LIGHT_TOP = (0xFF, 0xF6, 0xE6)
LIGHT_BOTTOM = (0xFF, 0xDD, 0xAB)
DARK_TOP = (0x3B, 0x2A, 0x1B)
DARK_BOTTOM = (0x1B, 0x12, 0x0B)
TINT_TOP = (0x4A, 0x4A, 0x4A)
TINT_BOTTOM = (0x2C, 0x2C, 0x2C)


def dog_rgba():
    """Render the chosen vector pose to a tightly cropped RGBA dog."""
    wd = R.work_dir()
    exe = R.build_dumper(wd)
    frames = R.dump_frames(exe, [POSE])
    svg = R.shapes_to_svg(frames[POSE])
    img = R.render_svg_png(svg, 1600)
    bbox = img.getchannel("A").getbbox()
    return img.crop(bbox)


def gradient(top, bottom, size=ICON_SIZE):
    img = Image.new("RGB", (size, size), top)
    px = img.load()
    for y in range(size):
        t = y / (size - 1)
        t = t * t * (3 - 2 * t)
        color = tuple(round(top[i] + (bottom[i] - top[i]) * t) for i in range(3))
        for x in range(size):
            px[x, y] = color
    return img


def scaled_dog(dog, target_h):
    scale = target_h / dog.height
    return dog.resize((round(dog.width * scale), target_h), Image.LANCZOS)


def shadow_layer(width, bottom_y, strength=90):
    layer = Image.new("RGBA", (ICON_SIZE, ICON_SIZE), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    half = width // 2
    d.ellipse((ICON_SIZE // 2 - half, bottom_y - 58,
               ICON_SIZE // 2 + half, bottom_y + 58),
              fill=(60, 30, 8, strength))
    return layer.filter(ImageFilter.GaussianBlur(34))


def compose(top, bottom, dog, shadow_alpha=90, glow=True):
    icon = gradient(top, bottom).convert("RGBA")
    if glow:
        g = Image.new("RGBA", (ICON_SIZE, ICON_SIZE), (0, 0, 0, 0))
        gd = ImageDraw.Draw(g)
        gd.ellipse((-260, -320, 760, 640), fill=(255, 255, 255, 90))
        icon = Image.alpha_composite(icon, g.filter(ImageFilter.GaussianBlur(120)))
    target_h = 700
    sprite = scaled_dog(dog, target_h)
    base_y = 878
    icon = Image.alpha_composite(
        icon, shadow_layer(int(sprite.width * 0.92), base_y + 14, shadow_alpha))
    icon.alpha_composite(sprite, ((ICON_SIZE - sprite.width) // 2,
                                  base_y - sprite.height))
    return icon


def tinted_icon(dog):
    icon = gradient(TINT_TOP, TINT_BOTTOM).convert("RGBA")
    target_h = 700
    sprite = scaled_dog(dog, target_h)
    base_y = 878
    icon = Image.alpha_composite(
        icon, shadow_layer(int(sprite.width * 0.92), base_y + 14, 110))
    alpha = sprite.getchannel("A")
    light = Image.new("RGBA", sprite.size, (236, 236, 236, 255))
    light.putalpha(alpha)
    icon.alpha_composite(light, ((ICON_SIZE - sprite.width) // 2,
                                 base_y - sprite.height))
    return icon


def write_badge(dog):
    BADGE_DIR.mkdir(parents=True, exist_ok=True)
    master = 768
    scale = master / dog.height
    sized = dog.resize((round(dog.width * scale), master), Image.LANCZOS)
    canvas = Image.new("RGBA", (master, master), (0, 0, 0, 0))
    canvas.alpha_composite(sized, ((master - sized.width) // 2, 0))
    files = []
    for suffix, px in (("", 256), ("@2x", 512), ("@3x", 768)):
        out = BADGE_DIR / ("ErGouBadge%s.png" % suffix)
        canvas.resize((px, px), Image.LANCZOS).save(out, optimize=True)
        files.append((out.name, suffix))
    contents = {
        "images": [
            {"filename": "ErGouBadge.png", "idiom": "universal", "scale": "1x"},
            {"filename": "ErGouBadge@2x.png", "idiom": "universal", "scale": "2x"},
            {"filename": "ErGouBadge@3x.png", "idiom": "universal", "scale": "3x"},
        ],
        "info": {"author": "xcode", "version": 1},
    }
    (BADGE_DIR / "Contents.json").write_text(
        json.dumps(contents, indent=2) + "\n")
    return files


def write_icon_contents():
    contents = {
        "images": [
            {"filename": "appicon-1024.png", "idiom": "universal",
             "platform": "ios", "size": "1024x1024"},
            {"appearances": [{"appearance": "luminosity", "value": "dark"}],
             "filename": "appicon-dark-1024.png", "idiom": "universal",
             "platform": "ios", "size": "1024x1024"},
            {"appearances": [{"appearance": "luminosity", "value": "tinted"}],
             "filename": "appicon-tinted-1024.png", "idiom": "universal",
             "platform": "ios", "size": "1024x1024"},
        ],
        "info": {"author": "xcode", "version": 1},
    }
    (ICON_DIR / "Contents.json").write_text(
        json.dumps(contents, indent=2) + "\n")


def main():
    dog = dog_rgba()
    ICON_DIR.mkdir(parents=True, exist_ok=True)

    light = compose(LIGHT_TOP, LIGHT_BOTTOM, dog, 90, glow=True)
    light.convert("RGB").save(ICON_DIR / "appicon-1024.png", optimize=True)

    dark = compose(DARK_TOP, DARK_BOTTOM, dog, 130, glow=False)
    dark.convert("RGB").save(ICON_DIR / "appicon-dark-1024.png", optimize=True)

    tinted = tinted_icon(dog)
    tinted.convert("RGB").save(ICON_DIR / "appicon-tinted-1024.png",
                               optimize=True)

    write_icon_contents()
    badge_files = write_badge(dog)
    print("wrote AppIcon (light/dark/tinted) 1024x1024 from %s %d" % POSE)
    print("wrote ErGouBadge.imageset:", ", ".join(name for name, _ in badge_files))


if __name__ == "__main__":
    main()
