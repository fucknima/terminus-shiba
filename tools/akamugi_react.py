#!/usr/bin/env python3
"""tools/akamugi_react.py — Akamugi v7.2 reaction stickers (84 PNGs, 192x192 RGBA).

6 presets (fixed order): sit, wave, beg, tilt, scratch, belly.  Each preset has
14 frames @ 12 fps rendered into demo/app/akamugi_react_<name>_<f>.png:

    f0-f1   pop-in   whole card 0.55 -> 0.80 scale, alpha 0.6 -> 0.9 (source frames[0])
    f2-f9   action   8 source frames at 1.0 scale / alpha 1.0
    f10-f11 pop-out  whole card 0.80 -> 0.50 scale, alpha 0.6 -> 0.25 (source frames[7])
    f12-f13 fully transparent (alpha 0)

Every frame = opaque rounded card (rect 0.2..63.8 pt, r 5 pt, fill #FFF3DC,
stroke #522610 1.6 pt, 4x supersampled) + the dog action frame rendered from
tools/akamugi_frames.c at 0.82 scale centred on the card, so the sticker hides
the film dog underneath (old ink bbox 4.33,1.67 - 62.33,59.67).

The script is self-contained: it gcc-compiles tools/akamugi_frames.c itself and
carries its own copy of shapes_to_svg/render_svg_png (the ones in
tools/akamugi_render.py are owned by A1 and may change).  It reads
tools/akamugi_react.json for the preset frame picks (creating it with the
default picks on the first run) and rewrites it with every output file's
sha256/bytes.  Re-running is idempotent.

Usage:
    python3 tools/akamugi_react.py            # build 84 PNGs + json + work reels
    python3 tools/akamugi_react.py --check    # verify outputs against the json
"""
import hashlib
import io
import json
import os
import subprocess
import sys
import time
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFont
import cairosvg

ROOT = Path(__file__).resolve().parent.parent
TOOLS = ROOT / "tools"
DUMPER_C = TOOLS / "akamugi_frames.c"
HEADER_DIR = ROOT / "demo" / "app" / "MugiVector"
HEADER_FILE = HEADER_DIR / "MugiVectorData.h"
APP_DIR = ROOT / "demo" / "app"
JSON_PATH = TOOLS / "akamugi_react.json"

SIZE = 192            # px (64 pt @ 3x)
CANVAS_PT = 64.0
SUPERSAMPLE = 4       # master card/dog composition at 768 px
MASTER = SIZE * SUPERSAMPLE
FRAMES = 14
FPS = 12

CARD_X0, CARD_X1 = 0.2, 63.8
CARD_RADIUS_PT = 5.0
CARD_FILL = "#FFF3DC"
CARD_STROKE = "#522610"
CARD_STROKE_PT = 1.6
DOG_SCALE = 0.82
# master-plane dog size: 768 * 0.82 = 629.76 -> 630 px (=157.5 px at 192)
DOG_PX_MASTER = int(round(MASTER * DOG_SCALE))

OLD_INK_BBOX_PT = (4.33, 1.67, 62.33, 59.67)   # x0, y0, x1, y1

# fixed preset order; frames = 8 source frames from each clip, spanning 14 source
# frames (step 2 at 30 fps -> 8 frames = 0.667 s at 12 fps):
#   sit     40..54  head lifts and looks up at the viewer
#   wave    36..50  paw up, one full wave cycle
#   beg     38..52  both paws up, "begging" waves
#   tilt    32..46  head tilt-in to full tilt
#   scratch 40..54  hind-leg / paw scratching oscillation
#   belly   48..62  belly-up kick cycle
DEFAULT_PRESETS = [
    {"name": "sit",     "clip": "sit",     "frames": [40, 42, 44, 46, 48, 50, 52, 54]},
    {"name": "wave",    "clip": "wave",    "frames": [36, 38, 40, 42, 44, 46, 48, 50]},
    {"name": "beg",     "clip": "beg",     "frames": [38, 40, 42, 44, 46, 48, 50, 52]},
    {"name": "tilt",    "clip": "tilt",    "frames": [32, 34, 36, 38, 40, 42, 44, 46]},
    {"name": "scratch", "clip": "scratch", "frames": [40, 42, 44, 46, 48, 50, 52, 54]},
    {"name": "belly",   "clip": "belly",   "frames": [48, 50, 52, 54, 56, 58, 60, 62]},
]
EXPECTED_CLIP_FRAMES = {"sit": 210, "wave": 111, "beg": 114, "tilt": 108,
                        "scratch": 111, "belly": 135}
PRESET_ORDER = ["sit", "wave", "beg", "tilt", "scratch", "belly"]

# frame -> (scale, alpha, source index into the preset's 8 frames)
FRAME_PLAN = (
    [(0.55, 0.60, 0), (0.80, 0.90, 0)] +          # f0-f1 pop-in
    [(1.00, 1.00, i) for i in range(8)] +         # f2-f9 action
    [(0.80, 0.60, 7), (0.50, 0.25, 7)] +          # f10-f11 pop-out
    [(0.0, 0.0, 0), (0.0, 0.0, 0)]                # f12-f13 blank
)
assert len(FRAME_PLAN) == FRAMES


def work_dir():
    wd = Path(os.environ.get("AKAMUGI_REACT_WORK", "/root/work/amakugi_a2"))
    try:
        wd.mkdir(parents=True, exist_ok=True)
    except OSError:
        import tempfile
        wd = Path(tempfile.gettempdir()) / "amakugi_react"
        wd.mkdir(parents=True, exist_ok=True)
    return wd


def sha256_bytes(b):
    return hashlib.sha256(b).hexdigest()


def sha256_file(p):
    return sha256_bytes(Path(p).read_bytes())


def build_dumper(wd):
    """gcc-compile tools/akamugi_frames.c (retry briefly if the header is mid-edit)."""
    exe = wd / "akamugi_frames_react"
    deps = [DUMPER_C, HEADER_FILE]
    if exe.exists():
        newest = max(p.stat().st_mtime for p in deps)
        if exe.stat().st_mtime >= newest:
            return exe
    env = dict(os.environ)
    env["TMPDIR"] = str(wd)
    cmd = ["gcc", "-O2", "-std=c99", "-I", str(HEADER_DIR), str(DUMPER_C),
           "-o", str(exe), "-lm"]
    last = None
    for attempt in range(6):
        r = subprocess.run(cmd, capture_output=True, text=True, env=env)
        if r.returncode == 0:
            if r.stderr.strip():
                sys.stderr.write(r.stderr)
            return exe
        last = r.stderr
        time.sleep(2)
    sys.stderr.write(last or "")
    raise SystemExit("akamugi_react: gcc failed for tools/akamugi_frames.c")


def clip_frame_counts(exe):
    r = subprocess.run([str(exe), "--clips"], capture_output=True, text=True)
    if r.returncode != 0:
        raise SystemExit("akamugi_react: dumper --clips failed")
    return {c["name"]: c["frames"] for c in json.loads(r.stdout)}


def dump_frames(exe, jobs):
    """Run the C dumper once; returns {(clip, frame): shapes}."""
    keys = sorted(set(jobs))
    inp = "".join("%s %d\n" % (clip, fr) for clip, fr in keys)
    r = subprocess.run([str(exe)], input=inp, capture_output=True, text=True)
    if r.returncode != 0:
        sys.stderr.write(r.stderr)
        raise SystemExit("akamugi_frames failed (rc=%d)" % r.returncode)
    lines = [ln for ln in r.stdout.splitlines() if ln.strip()]
    if len(lines) != len(keys):
        raise SystemExit("akamugi_frames: expected %d lines, got %d" % (len(keys), len(lines)))
    out = {}
    for k, ln in zip(keys, lines):
        d = json.loads(ln)
        if d["clip"] != k[0] or abs(d["frame"] - k[1]) > 1e-6:
            raise SystemExit("akamugi_frames: mismatch %r vs %r" % (k, d["clip"]))
        out[k] = d["shapes"]
    return out


# --- inline copies of the renderer helpers (see module docstring) -----------

def hexcol(v):
    return "#%06x" % (v & 0xFFFFFF)


def shapes_to_svg(shapes):
    parts = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" width="64" height="64">']
    for s in shapes:
        op = float(s["opacity"])
        if op <= 0.001:
            continue
        d = []
        for o in s["ops"]:
            t = o[0]
            if t == "M":
                d.append("M%.3f %.3f" % (o[1], o[2]))
            elif t == "L":
                d.append("L%.3f %.3f" % (o[1], o[2]))
            elif t == "C":
                d.append("C%.3f %.3f %.3f %.3f %.3f %.3f" % tuple(o[1:7]))
            elif t == "Z":
                d.append("Z")
        if not d:
            continue
        fill = hexcol(s["fill"]) if s["fill"] else "none"
        width = float(s["width"])
        stroke = hexcol(s["stroke"]) if (s["stroke"] and width > 0) else "none"
        attrs = [
            'd="%s"' % " ".join(d),
            'fill="%s"' % fill,
            'stroke="%s"' % stroke,
            'stroke-width="%.3f"' % width,
            'stroke-linecap="round"',
            'stroke-linejoin="round"',
            'fill-rule="nonzero"',
        ]
        if op < 0.999:
            attrs.append('opacity="%.3f"' % op)
        parts.append("<path " + " ".join(attrs) + "/>")
    parts.append("</svg>")
    return "".join(parts)


def render_svg_png(svg, size):
    png = cairosvg.svg2png(bytestring=svg.encode("utf-8"), output_width=size, output_height=size)
    return Image.open(io.BytesIO(png)).convert("RGBA")


def card_master():
    """768x768 opaque rounded card (vector SVG, 4x supersampled)."""
    svg = (
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64" '
        'width="%d" height="%d">'
        '<rect x="%.2f" y="%.2f" width="%.2f" height="%.2f" rx="%.2f" ry="%.2f" '
        'fill="%s" stroke="%s" stroke-width="%.2f"/></svg>'
        % (MASTER, MASTER, CARD_X0, CARD_X0, CARD_X1 - CARD_X0, CARD_X1 - CARD_X0,
           CARD_RADIUS_PT, CARD_RADIUS_PT, CARD_FILL, CARD_STROKE, CARD_STROKE_PT)
    )
    return render_svg_png(svg, MASTER)


def dog_master(shapes):
    """768x768 transparent layer with the dog at 0.82 scale, centred."""
    dog = render_svg_png(shapes_to_svg(shapes), DOG_PX_MASTER)
    layer = Image.new("RGBA", (MASTER, MASTER), (0, 0, 0, 0))
    off = (MASTER - DOG_PX_MASTER) // 2
    layer.alpha_composite(dog, (off, off))
    return layer


def build_master(card, shapes):
    """Card + dog clipped to the card's shape, 768x768 RGBA."""
    layer = dog_master(shapes)
    # clip dog to the card's alpha so nothing can leak outside the rounded card
    a = ImageChops.multiply(layer.getchannel("A"), card.getchannel("A"))
    layer.putalpha(a)
    master = card.copy()
    master.alpha_composite(layer)
    return master


# --- RGBA resize in premultiplied space (PIL resize alone fringes edges) -----

_UNPREM_LUT = None


def _unpremultiply(pm):
    global _UNPREM_LUT
    if _UNPREM_LUT is None:
        lut = [0] * 65536
        for a in range(1, 256):
            for c in range(256):
                v = (c * 255 + a // 2) // a
                lut[(a << 8) | c] = 255 if v > 255 else v
        _UNPREM_LUT = lut
    r, g, b, a = pm.split()
    ab = a.tobytes()
    out = []
    for ch in (r, g, b):
        cb = ch.tobytes()
        out.append(bytes(_UNPREM_LUT[(ab[i] << 8) | cb[i]] for i in range(len(ab))))
    out.append(ab)
    return Image.merge("RGBA", [Image.frombytes("L", pm.size, o) for o in out])


def resize_rgba(im, size):
    if im.size == size:
        return im.copy()
    r, g, b, a = im.split()
    pm = Image.merge("RGBA", (ImageChops.multiply(r, a),
                              ImageChops.multiply(g, a),
                              ImageChops.multiply(b, a), a))
    pm = pm.resize(size, Image.LANCZOS)
    return _unpremultiply(pm)


def apply_alpha(im, alpha):
    if alpha >= 0.999:
        return im
    a = im.getchannel("A").point(lambda v: int(round(v * alpha)))
    out = im.copy()
    out.putalpha(a)
    return out


def render_frame(master, scale, alpha):
    """One 192x192 RGBA output frame from the 768px card+dog master."""
    if alpha <= 0.0 or scale <= 0.0:
        return Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    if scale >= 0.999 and alpha >= 0.999:
        return resize_rgba(master, (SIZE, SIZE))
    # scaled card is composed on a transparent 768 canvas, then 4x downsampled
    canvas = Image.new("RGBA", (MASTER, MASTER), (0, 0, 0, 0))
    sz = max(1, int(round(MASTER * scale)))
    im = resize_rgba(master, (sz, sz))
    im = apply_alpha(im, alpha)
    off = (MASTER - sz) // 2
    canvas.alpha_composite(im, (off, off))
    return resize_rgba(canvas, (SIZE, SIZE))


# --- presets / json ----------------------------------------------------------

def default_config():
    return {
        "version": "7.2",
        "size": SIZE,
        "canvas_pt": CANVAS_PT,
        "frames": FRAMES,
        "fps": FPS,
        "duration_s": round(FRAMES / float(FPS), 4),
        "card": {
            "rect_pt": [CARD_X0, CARD_X0, CARD_X1, CARD_X1],
            "radius_pt": CARD_RADIUS_PT,
            "fill": CARD_FILL,
            "stroke": CARD_STROKE,
            "stroke_width_pt": CARD_STROKE_PT,
        },
        "dog": {"scale": DOG_SCALE, "px": round(SIZE * DOG_SCALE), "centered": True},
        "pop": {
            "in": {"frames": [0, 1], "scale": [0.55, 0.80], "alpha": [0.60, 0.90],
                   "source_frame_index": 0},
            "action": {"frames": [2, 9], "scale": 1.0, "alpha": 1.0,
                       "source_frame_index": "0..7"},
            "out": {"frames": [10, 11], "scale": [0.80, 0.50], "alpha": [0.60, 0.25],
                    "source_frame_index": 7},
            "blank": {"frames": [12, 13], "alpha": 0.0},
        },
        "frame_plan": [
            {"f": f, "scale": s, "alpha": a, "src": si}
            for f, (s, a, si) in enumerate(FRAME_PLAN)
        ],
        "presets": [dict(p) for p in DEFAULT_PRESETS],
        "files": [],
    }


def load_config():
    if JSON_PATH.exists():
        cfg = json.loads(JSON_PATH.read_text())
        presets = cfg.get("presets")
        if not isinstance(presets, list) or [p.get("name") for p in presets] != PRESET_ORDER:
            raise SystemExit("akamugi_react: %s presets must be %s" % (JSON_PATH, PRESET_ORDER))
        for p in presets:
            fr = p.get("frames")
            if not isinstance(fr, list) or len(fr) != 8 or not all(isinstance(x, int) for x in fr):
                raise SystemExit("akamugi_react: preset %s needs 8 int frames" % p.get("name"))
        base = default_config()
        # preset frame picks are owned by the json; everything else is canonical
        base["presets"] = [{"name": p["name"], "clip": p["clip"], "frames": list(p["frames"])}
                           for p in presets]
        return base
    return default_config()


def out_name(preset, f):
    return "akamugi_react_%s_%d.png" % (preset, f)


# --- checks ------------------------------------------------------------------

def card_interior_mask():
    """Mask (L) of pixels that must be fully opaque: card interior minus an
    antialias margin: rect [1.5, 62.5] pt with the 5 pt corner arcs respected."""
    m = Image.new("L", (SIZE, SIZE), 0)
    d = ImageDraw.Draw(m)
    s = SIZE / CANVAS_PT  # 3 px/pt
    d.rounded_rectangle([1.5 * s, 1.5 * s, 62.5 * s, 62.5 * s],
                        radius=(CARD_RADIUS_PT - 1.5) * s, fill=255)
    return m


def ink_bbox_mask():
    """Mask of the old film-dog ink bbox (4.33,1.67)-(62.33,59.67) pt inside the
    192 px canvas; every pixel in it must be alpha 255 on action frames."""
    m = Image.new("L", (SIZE, SIZE), 0)
    d = ImageDraw.Draw(m)
    s = SIZE / CANVAS_PT
    x0, y0, x1, y1 = OLD_INK_BBOX_PT
    d.rectangle([int(-(-x0 * s // 1)), int(-(-y0 * s // 1)),
                 int(x1 * s), int(y1 * s)], fill=255)
    return m


def check_frame(im, f, preset, strict=True):
    errs = []
    if im.size != (SIZE, SIZE) or im.mode != "RGBA":
        errs.append("%s f%d: bad mode/size %s %s" % (preset, f, im.mode, im.size))
        return errs
    a = im.getchannel("A")
    if f in (12, 13):
        if a.getbbox() is not None:
            errs.append("%s f%d: expected fully transparent" % (preset, f))
        return errs
    if f in range(2, 10):
        # center row/column full width/height opaque => card spans 0..64 pt
        w, h = im.size
        for x in range(w):
            if a.getpixel((x, h // 2)) != 255:
                errs.append("%s f%d: center row not opaque at x=%d" % (preset, f, x))
                break
        for y in range(h):
            if a.getpixel((w // 2, y)) != 255:
                errs.append("%s f%d: center col not opaque at y=%d" % (preset, f, y))
                break
        interior = card_interior_mask()
        # every pixel inside interior mask must be 255
        lo = ImageChops.multiply(interior, a)
        if ImageChops.difference(lo, interior).getbbox() is not None:
            errs.append("%s f%d: interior pixel with alpha<255" % (preset, f))
        ink = ink_bbox_mask()
        lo2 = ImageChops.multiply(ink, a)
        if ImageChops.difference(lo2, ink).getbbox() is not None:
            errs.append("%s f%d: old ink bbox not covered opaquely" % (preset, f))
        # opaque bbox covers the full 0..64 pt canvas extent (0.2..63.8 inside)
        full = a.point(lambda v: 255 if v == 255 else 0)
        if full.getbbox() != (0, 0, SIZE, SIZE):
            errs.append("%s f%d: opaque bbox %r does not cover canvas" % (preset, f, full.getbbox()))
    return errs


def run_checks(cfg):
    errs = []
    files = []
    for p in cfg["presets"]:
        for f in range(FRAMES):
            fn = out_name(p["name"], f)
            path = APP_DIR / fn
            if not path.exists():
                errs.append("missing %s" % fn)
                continue
            im = Image.open(path)
            errs.extend(check_frame(im, f, p["name"]))
            files.append((fn, path))
    # per-file sha/bytes vs json
    recorded = {e["name"]: e for e in cfg.get("files", [])}
    for fn, path in files:
        b = path.read_bytes()
        e = recorded.get(fn)
        if not e or e.get("sha256") != sha256_bytes(b) or e.get("bytes") != len(b):
            errs.append("%s: json sha/bytes mismatch" % fn)
    if len(cfg.get("files", [])) != 84:
        errs.append("json files count %d != 84" % len(cfg.get("files", [])))
    return errs


# --- reels -------------------------------------------------------------------

def load_font(size):
    for name in ("DejaVuSans.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(name, size)
        except Exception:
            pass
    try:
        return ImageFont.load_default(size)
    except Exception:
        return ImageFont.load_default()


def checker(w, h, a=(58, 60, 68, 255), b=(70, 72, 82, 255), cell=12):
    im = Image.new("RGBA", (w, h), a)
    d = ImageDraw.Draw(im)
    for yy in range(0, h, cell):
        for xx in range(0, w, cell):
            if ((xx // cell) + (yy // cell)) % 2 == 0:
                d.rectangle([xx, yy, xx + cell - 1, yy + cell - 1], fill=b)
    return im


def build_reels(cfg, wd):
    font = load_font(13)
    # --- contact sheet: 6 rows (presets) x 8 cols (f2..f9, 192px each) ---
    cols, tile, lab = 8, SIZE, 18
    pad = 8
    W = pad * 2 + cols * tile
    H = pad * 2 + len(cfg["presets"]) * (tile + lab)
    sheet = Image.new("RGBA", (W, H), (40, 42, 48, 255))
    dr = ImageDraw.Draw(sheet)
    for row, p in enumerate(cfg["presets"]):
        for c in range(8):
            f = 2 + c
            im = Image.open(APP_DIR / out_name(p["name"], f)).convert("RGBA")
            x = pad + c * tile
            y = pad + row * (tile + lab)
            chk = checker(tile, tile)
            chk.alpha_composite(im)
            sheet.paste(chk, (x, y))
            dr.text((x + 3, y + tile + 2),
                    "%s f%d (src %d)" % (p["name"], f, p["frames"][c]),
                    fill=(235, 235, 235, 255), font=font)
    sheet_path = wd / "reels_sheet.png"
    sheet.convert("RGB").save(sheet_path)

    # --- preview gif: 6 columns side by side, 14 frames @ 12 fps, loops ---
    gap = 6
    gw = pad * 2 + 6 * tile + 5 * gap
    cellh = tile + lab
    gh = pad * 2 + cellh
    giframes = []
    for f in range(FRAMES):
        fr = Image.new("RGBA", (gw, gh), (40, 42, 48, 255))
        d = ImageDraw.Draw(fr)
        for col, p in enumerate(cfg["presets"]):
            im = Image.open(APP_DIR / out_name(p["name"], f)).convert("RGBA")
            x = pad + col * (tile + gap)
            y = pad
            chk = checker(tile, tile)
            chk.alpha_composite(im)
            fr.paste(chk, (x, y))
            src = p["frames"][FRAME_PLAN[f][2]] if f not in (12, 13) else -1
            txt = "%s f%d" % (p["name"], f)
            if src >= 0:
                txt += " src %d" % src
            d.text((x + 3, y + tile + 2), txt, fill=(235, 235, 235, 255), font=font)
        giframes.append(fr.convert("RGB"))
    gif_path = wd / "reels_preview.gif"
    giframes[0].save(gif_path, save_all=True, append_images=giframes[1:],
                     duration=int(round(1000.0 / FPS)), loop=0, optimize=False)
    return sheet_path, gif_path


# --- build -------------------------------------------------------------------

def build():
    wd = work_dir()
    cfg = load_config()
    exe = build_dumper(wd)
    counts = clip_frame_counts(exe)
    for name, want in EXPECTED_CLIP_FRAMES.items():
        if counts.get(name) != want:
            raise SystemExit("akamugi_react: clip %s has %r frames, expected %d"
                             % (name, counts.get(name), want))
    for p in cfg["presets"]:
        for fr in p["frames"]:
            if not (0 <= fr < counts[p["clip"]]):
                raise SystemExit("akamugi_react: %s frame %d out of range" % (p["clip"], fr))
        span = p["frames"][-1] - p["frames"][0]
        if not (10 <= span <= 18):
            raise SystemExit("akamugi_react: %s span %d not in 10..18" % (p["name"], span))

    jobs = []
    for p in cfg["presets"]:
        for fr in p["frames"]:
            jobs.append((p["clip"], fr))
    shapes = dump_frames(exe, jobs)

    card = card_master()
    card_a = card.getchannel("A")
    if card_a.getpixel((MASTER // 2, MASTER // 2)) != 255:
        raise SystemExit("akamugi_react: card master centre not opaque")

    entries = []
    all_errs = []
    for p in cfg["presets"]:
        masters = []
        for fr in p["frames"]:
            masters.append(build_master(card, shapes[(p["clip"], fr)]))
        p_files = []
        for f in range(FRAMES):
            scale, alpha, si = FRAME_PLAN[f]
            im = render_frame(masters[si], scale, alpha)
            fn = out_name(p["name"], f)
            path = APP_DIR / fn
            im.save(path, "PNG")
            b = path.read_bytes()
            errs = check_frame(Image.open(path), f, p["name"])
            all_errs.extend(errs)
            meta = {"name": fn, "preset": p["name"], "frame": f,
                    "bytes": len(b), "sha256": sha256_bytes(b)}
            entries.append(meta)
            p_files.append({"frame": f, "name": fn, "bytes": len(b),
                            "sha256": meta["sha256"]})
        p["frame_count"] = FRAMES
        p["files"] = p_files
    if all_errs:
        raise SystemExit("akamugi_react: self-check failed:\n  " + "\n  ".join(all_errs[:20]))

    cfg["files"] = entries
    cfg["count"] = {"presets": len(cfg["presets"]), "frames_per_preset": FRAMES,
                    "png_total": len(entries)}
    JSON_PATH.write_text(json.dumps(cfg, indent=1) + "\n")

    sheet, gif = build_reels(cfg, wd)
    return cfg, sheet, gif


def main(argv):
    if len(argv) > 1 and argv[1] == "--check":
        cfg = json.loads(JSON_PATH.read_text())
        errs = run_checks(cfg)
        if errs:
            for e in errs[:40]:
                print("FAIL", e)
            return 1
        print("akamugi_react check ok: %d presets x %d frames = %d files"
              % (len(cfg["presets"]), FRAMES, len(cfg["files"])))
        return 0
    cfg, sheet, gif = build()
    print("akamugi_react: wrote %d PNGs, %s" % (len(cfg["files"]), JSON_PATH))
    print("reels:", sheet, gif)
    for p in cfg["presets"]:
        print("  %-7s clip=%-7s frames=%s" % (p["name"], p["clip"], p["frames"]))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
