#!/usr/bin/env python3
"""Render the Mugi app icon (1024x1024) from the stand sprite.

Warm cream-to-apricot gradient (same palette as the in-app Mugi badge),
the cropped stand pose centred on a soft ground shadow.  Opaque RGB: iOS
applies the rounded mask itself.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "demo" / "app"
ICON = APP / "Assets.xcassets" / "AppIcon.appiconset" / "appicon-1024.png"

SIZE = 1024
TOP = (0xFF, 0xF6, 0xE6)
BOTTOM = (0xFF, 0xDD, 0xAB)


def vertical_gradient(size: int) -> Image.Image:
    img = Image.new("RGB", (size, size), TOP)
    px = img.load()
    for y in range(size):
        t = y / (size - 1)
        # ease so the warm band sits in the lower half
        t = t * t * (3 - 2 * t)
        color = tuple(round(TOP[i] + (BOTTOM[i] - TOP[i]) * t) for i in range(3))
        for x in range(size):
            px[x, y] = color
    return img


def main() -> None:
    icon = vertical_gradient(SIZE).convert("RGBA")

    # soft glow from the top-left, like a window light
    glow = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    gd.ellipse((-260, -320, 760, 640), fill=(255, 255, 255, 120))
    glow = glow.filter(ImageFilter.GaussianBlur(120))
    icon = Image.alpha_composite(icon, glow)

    sprite = Image.open(APP / "mugi_stand.png").convert("RGBA")
    bbox = sprite.getchannel("A").getbbox()
    dog = sprite.crop(bbox)
    target_h = 800
    scale = target_h / dog.height
    dog = dog.resize((round(dog.width * scale), target_h), Image.LANCZOS)

    # soft ground shadow under the paws
    shadow = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    sd = ImageDraw.Draw(shadow)
    sd.ellipse((512 - 300, 840, 512 + 300, 960), fill=(90, 45, 10, 90))
    shadow = shadow.filter(ImageFilter.GaussianBlur(38))
    icon = Image.alpha_composite(icon, shadow)

    icon.alpha_composite(dog, ((SIZE - dog.width) // 2, 900 - dog.height))
    icon.convert("RGB").save(ICON, optimize=True)
    print(f"wrote {ICON} {icon.size[0]}x{icon.size[1]}")


if __name__ == "__main__":
    main()
