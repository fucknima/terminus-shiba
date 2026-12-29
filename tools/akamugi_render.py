#!/usr/bin/env python3
"""tools/akamugi_render.py — Akamugi v7 film atlas renderer (Linux; no CoreGraphics).

Reads tools/akamugi_cells.json (read-only, owned by lead), asks tools/akamugi_frames.c
(compiled with gcc against demo/app/MugiVector/MugiVectorData.h, PR #1 head
3f5bed97f9d47d64d0745c8abbea0eeb9881d0e1) for the draw list of every requested (clip, frame),
turns each list into an SVG (viewBox 0 0 64 64, y down), rasterises it with cairosvg and
pastes the 192 px cell into the 16x10 atlas demo/app/akamugi_film.png (3072x1920 RGBA,
cell = row*16 + col, top-left pixel origin, unused cells fully transparent).

FX: 18 little 64x64 PNGs (hearts/stars/notes x 6 frames) in demo/app/.

It also measures the ink bounding box (alpha > 8) over the 133 used cells in 64 pt space,
writes tools/akamugi_atlas_report.json, renders the PR-head art/Mugi/Preview.svg preview
and a contact sheet into the work dir (default /root/work/amakugi_a; override AKAMUGI_WORK).

Usage:
    python3 tools/akamugi_render.py            # full idempotent rebuild + report
    python3 tools/akamugi_render.py --check    # verify existing outputs against report
"""
import hashlib
import io
import json
import os
import subprocess
import sys
import urllib.request
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont
import cairosvg

ROOT = Path(__file__).resolve().parent.parent
CELLS_JSON = ROOT / "tools" / "akamugi_cells.json"
DUMPER_C = ROOT / "tools" / "akamugi_frames.c"
HEADER_DIR = ROOT / "demo" / "app" / "MugiVector"
HEADER_FILE = HEADER_DIR / "MugiVectorData.h"
ATLAS_PATH = ROOT / "demo" / "app" / "akamugi_film.png"
FX_DIR = ROOT / "demo" / "app"
REPORT_PATH = ROOT / "tools" / "akamugi_atlas_report.json"

PR_REF = "3f5bed97f9d47d64d0745c8abbea0eeb9881d0e1"
REPO = "fucknima/terminus-shiba"
PR_PREVIEW_URL = ("https://api.github.com/repos/%s/contents/art/Mugi/Preview.svg?ref=%s"
                  % (REPO, PR_REF))

CANVAS = 64          # pt
CELL_PX = 192        # 3x of 64 pt
COLS, ROWS = 16, 10
ATLAS_W, ATLAS_H = COLS * CELL_PX, ROWS * CELL_PX
USED_CELLS = 133
EMPTY_ALPHA16_MIN = 200   # a used cell must have > 200 pixels with alpha > 16
BBOX_ALPHA = 8            # ink bbox threshold
FX_KINDS = ["hearts", "stars", "notes"]
CONTACT_PICKS = [
    ("lounge", 0), ("lounge", 4), ("sit", 0), ("sit", 4),
    ("snack", 0), ("snack", 3), ("drowsy", 0), ("sleep", 0),
    ("walk", 0), ("walk", 7), ("walk", 14), ("walk", 21),
    ("trot", 0), ("trot", 9), ("run", 0), ("run", 11),
    ("jump", 0), ("jump", 5),
]
# source palette of the PR head brushes, used only for the colour sanity report
SOURCE_SWATCHES = {
    "cream_FFF4DE": (0xFF, 0xF4, 0xDE),
    "gold_D89550": (0xD8, 0x95, 0x50),
    "tan_BC7535": (0xBC, 0x75, 0x35),
    "brown_784729": (0x78, 0x47, 0x29),
    "dark_522610": (0x52, 0x26, 0x10),
    "sand_E8BE92": (0xE8, 0xBE, 0x92),
}


def work_dir():
    wd = Path(os.environ.get("AKAMUGI_WORK", "/root/work/amakugi_a"))
    try:
        wd.mkdir(parents=True, exist_ok=True)
    except OSError:
        # /tmp is full on the build box; only fall back if /root/work is not writable
        import tempfile
        wd = Path(tempfile.gettempdir()) / "amakugi_a"
        wd.mkdir(parents=True, exist_ok=True)
    return wd


def sha256_bytes(b):
    return hashlib.sha256(b).hexdigest()


def sha256_file(p):
    return sha256_bytes(Path(p).read_bytes())


def build_dumper(wd):
    """gcc-compile tools/akamugi_frames.c against the PR-head data header."""
    exe = wd / "akamugi_frames"
    deps = [DUMPER_C, HEADER_FILE]
    if exe.exists():
        newest = max(p.stat().st_mtime for p in deps)
        if exe.stat().st_mtime >= newest:
            return exe
    env = dict(os.environ)
    env["TMPDIR"] = str(wd)
    cmd = ["gcc", "-O2", "-std=c99", "-I", str(HEADER_DIR), str(DUMPER_C),
           "-o", str(exe), "-lm"]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    if r.returncode != 0:
        sys.stderr.write(r.stdout + r.stderr)
        raise SystemExit("akamugi_render: gcc failed for tools/akamugi_frames.c")
    if r.stderr.strip():
        sys.stderr.write(r.stderr)
    return exe


def load_cells():
    cells = json.loads(CELLS_JSON.read_text())
    assert cells["cols"] == COLS and cells["rows"] == ROWS and cells["cell_px"] == CELL_PX, cells.keys()
    assert cells["used_cells"] == USED_CELLS
    return cells


def make_jobs(cells):
    """[(cell, clip, frame, group)] for the 133 used cells, in cell order."""
    jobs = []
    seen = {}
    for g in cells["groups"]:
        assert len(g["frames"]) == g["count"], g["name"]
        for i, fr in enumerate(g["frames"]):
            cell = g["first"] + i
            assert 0 <= cell < USED_CELLS, (g["name"], i, cell)
            assert cell not in seen, ("duplicate cell", cell, seen.get(cell), g["name"])
            seen[cell] = (g["name"], fr)
            jobs.append((cell, g["clip"], fr, g["name"]))
    assert len(jobs) == USED_CELLS, len(jobs)
    assert sorted(seen) == list(range(USED_CELLS))
    jobs.sort()
    return jobs


def dump_frames(exe, clip_frames):
    """Run the C dumper once for all (clip, frame); returns {(clip, frame): shapes}."""
    keys = sorted(set(clip_frames))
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
        assert d["clip"] == k[0] and abs(d["frame"] - k[1]) < 1e-6, (k, d["clip"], d["frame"])
        out[k] = d["shapes"]
    return out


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


def alpha_hist_count(alpha, thresh):
    """Number of pixels with alpha > thresh."""
    h = alpha.histogram()
    return sum(h[thresh + 1:])


def alpha_bbox(alpha, thresh):
    lut = [0] * (thresh + 1) + [255] * (255 - thresh)
    return alpha.point(lut).getbbox()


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


def fetch_pr_preview(wd, report):
    svg_path = wd / "pr_preview.svg"
    png_path = wd / "pr_preview.png"
    info = {"url": PR_PREVIEW_URL, "svg": str(svg_path), "png": str(png_path)}
    svg = None
    if svg_path.exists():
        svg = svg_path.read_bytes()
        info["source"] = "cache"
    if svg is None:
        req = urllib.request.Request(PR_PREVIEW_URL, headers={
            "Accept": "application/vnd.github.raw",
            "User-Agent": "akamugi-render/1.0",
        })
        try:
            with urllib.request.urlopen(req, timeout=60) as resp:
                svg = resp.read()
            svg_path.write_bytes(svg)
            info["source"] = "github-api"
        except Exception as e:  # keep the build alive; report the failure
            info["error"] = "%s: %s" % (type(e).__name__, e)
            return info
    info["svg_bytes"] = len(svg)
    info["svg_sha256"] = sha256_bytes(svg)
    try:
        png = cairosvg.svg2png(bytestring=svg)
    except Exception as e:
        info["error"] = "cairosvg: %s: %s" % (type(e).__name__, e)
        return info
    png_path.write_bytes(png)
    im = Image.open(io.BytesIO(png)).convert("RGBA")
    info["png_bytes"] = len(png)
    info["size"] = list(im.size)
    a = im.getchannel("A")
    info["opaque_px"] = alpha_hist_count(a, 16)
    info["ink_px"] = alpha_hist_count(a, 200)
    info["colors"] = color_summary(im)
    return info


def color_summary(im):
    """PIL-only colour sanity: quantised palette + families + source swatch hits."""
    alpha = im.getchannel("A")
    opaque = alpha_hist_count(alpha, 200)
    bg = Image.new("RGBA", im.size, (255, 255, 255, 255))
    comp = Image.alpha_composite(bg, im).convert("RGB")
    q = comp.quantize(colors=24, method=Image.MEDIANCUT)
    palette = q.getpalette() or []
    cols = q.getcolors() or []
    total = im.size[0] * im.size[1]
    entries = []
    families = {"white_bg": 0, "cream": 0, "golden": 0, "brown": 0, "dark": 0, "other": 0}
    swatch = {k: 0 for k in SOURCE_SWATCHES}
    for cnt, idx in sorted(cols, key=lambda t: -t[0]):
        r, g, b = palette[idx * 3: idx * 3 + 3]
        share = cnt / float(total)
        if r > 244 and g > 244 and b > 244:
            fam = "white_bg"
        elif min(r, g, b) > 195 and (max(r, g, b) - min(r, g, b)) < 70:
            fam = "cream"
        elif r > g > b and r >= 150 and b < 170 and (r - b) >= 45:
            fam = "golden"
        elif r > g > b and 45 < r < 175 and (r - b) >= 18:
            fam = "brown"
        elif max(r, g, b) < 95:
            fam = "dark"
        else:
            fam = "other"
        families[fam] += cnt
        entries.append({"rgb": [r, g, b], "hex": "#%02x%02x%02x" % (r, g, b),
                        "share": round(share, 4), "family": fam})
        # nearest source swatch if close enough (quantisation noise tolerance)
        best, bd = None, 1e9
        for name, (sr, sg, sb) in SOURCE_SWATCHES.items():
            dd = (r - sr) ** 2 + (g - sg) ** 2 + (b - sb) ** 2
            if dd < bd:
                best, bd = name, dd
        if best and bd <= 34 ** 2:
            swatch[best] += cnt
    # palette entries are quantised averages; swatch hits are a lower bound indicator
    ink_total = max(1, total - families["white_bg"])
    out = {
        "opaque_px_alpha200": opaque,
        "quantized_top": entries[:10],
        "families_px": families,
        "families_share_of_ink": {k: round(v / float(ink_total), 4)
                                  for k, v in families.items() if k != "white_bg"},
        "source_swatch_hits_px": swatch,
    }
    return out


def build_contact_sheet(atlas, cells, wd):
    groups = {g["name"]: g for g in cells["groups"]}
    picks = []
    for gname, idx in CONTACT_PICKS:
        g = groups[gname]
        assert idx < g["count"], (gname, idx)
        picks.append((gname, idx, g["first"] + idx, g["frames"][idx]))
    cols = 4
    rows = (len(picks) + cols - 1) // cols
    label_h = 20
    tile_w, tile_h = CELL_PX, CELL_PX + label_h
    sheet = Image.new("RGBA", (cols * tile_w, rows * tile_h), (40, 42, 48, 255))
    # checkerboard behind every tile so transparency is visible
    chk = Image.new("RGBA", (tile_w, tile_h), (58, 60, 68, 255))
    dchk = ImageDraw.Draw(chk)
    for yy in range(0, tile_h, 16):
        for xx in range(0, tile_w, 16):
            if ((xx // 16) + (yy // 16)) % 2 == 0:
                dchk.rectangle([xx, yy, xx + 15, yy + 15], fill=(70, 72, 82, 255))
    font = load_font(13)
    draw = ImageDraw.Draw(sheet)
    for n, (gname, idx, cell, frame) in enumerate(picks):
        col, row = n % cols, n // cols
        ox, oy = col * tile_w, row * tile_h
        sheet.paste(chk, (ox, oy))
        x = (cell % COLS) * CELL_PX
        y = (cell // COLS) * CELL_PX
        crop = atlas.crop((x, y, x + CELL_PX, y + CELL_PX))
        sheet.alpha_composite(crop, (ox, oy))
        label = "%s[%d] cell %d f%d" % (gname, idx, cell, frame)
        draw.text((ox + 4, oy + CELL_PX + 3), label, fill=(238, 238, 240, 255), font=font)
    out = wd / "contact_sheet.png"
    sheet.save(out, "PNG")
    return out, picks


def measure_atlas(atlas, jobs):
    """Per-cell ink counts (alpha>16), bbox union (alpha>8) in 64 pt space + details."""
    cells_out = []
    gx0 = gy0 = 10 ** 9
    gx1 = gy1 = -1
    min_ink = 10 ** 9
    empty = []
    for cell, clip, frame, group in jobs:
        col, row = cell % COLS, cell // COLS
        x, y = col * CELL_PX, row * CELL_PX
        crop = atlas.crop((x, y, x + CELL_PX, y + CELL_PX))
        alpha = crop.getchannel("A")
        ink = alpha_hist_count(alpha, 16)
        bb = alpha_bbox(alpha, BBOX_ALPHA)
        if ink < EMPTY_ALPHA16_MIN or bb is None:
            empty.append(cell)
        min_ink = min(min_ink, ink)
        if bb is None:
            cells_out.append({"cell": cell, "group": group, "clip": clip, "frame": frame,
                              "ink_px": ink, "bbox_64": None})
            continue
        bx0, by0, bx1, by1 = bb
        gx0 = min(gx0, bx0)
        gy0 = min(gy0, by0)
        gx1 = max(gx1, bx1)
        gy1 = max(gy1, by1)
        cells_out.append({
            "cell": cell, "group": group, "clip": clip, "frame": frame, "ink_px": ink,
            "bbox_64": [round(bx0 * CANVAS / CELL_PX, 3), round(by0 * CANVAS / CELL_PX, 3),
                        round(bx1 * CANVAS / CELL_PX, 3), round(by1 * CANVAS / CELL_PX, 3)],
        })
    bbox_64 = {
        "x0": round(gx0 * CANVAS / CELL_PX, 3),
        "y0": round(gy0 * CANVAS / CELL_PX, 3),
        "x1": round(gx1 * CANVAS / CELL_PX, 3),
        "y1": round(gy1 * CANVAS / CELL_PX, 3),
    }
    bbox_px = [gx0, gy0, gx1, gy1]
    touches = []
    if bbox_64["x0"] <= 0.0:
        touches.append("x0")
    if bbox_64["y0"] <= 0.0:
        touches.append("y0")
    if bbox_64["x1"] >= CANVAS:
        touches.append("x1")
    if bbox_64["y1"] >= CANVAS:
        touches.append("y1")
    return {
        "cells": cells_out,
        "empty_cells": empty,
        "min_ink_px": min_ink,
        "ink_bbox_px_in_cell": bbox_px,
        "ink_bbox_64": bbox_64,
        "bbox_alpha_threshold": BBOX_ALPHA,
        "touches_canvas_edge": touches,
    }


def check_spare_cells(atlas):
    used_px = USED_CELLS * CELL_PX  # rows 0..8 (cells 0..143), row 8 partial
    # Cells 133..159 are in row 8 (cells 128..143: 133..143) and row 9 (144..159).
    spare = [(c % COLS, c // COLS) for c in range(USED_CELLS, COLS * ROWS)]
    for col, row in spare:
        x, y = col * CELL_PX, row * CELL_PX
        crop = atlas.crop((x, y, x + CELL_PX, y + CELL_PX)).getchannel("A")
        if crop.getbbox() is not None:
            return False, [col, row]
    return True, None


def render_fx(fx_shapes, cells, wd):
    fx = cells["fx"]
    items = []
    names = []
    for kind in FX_KINDS:
        spec = fx[kind]
        assert spec["count"] == 6 and len(spec["frames"]) == 6, kind
        for i, frame in enumerate(spec["frames"]):
            shapes = fx_shapes[(kind, frame)]
            svg = shapes_to_svg(shapes)
            img = render_svg_png(svg, CANVAS)  # 64x64
            assert img.size == (64, 64)
            fname = spec["file"] % i
            path = FX_DIR / fname
            img.save(path, "PNG")
            a = img.getchannel("A")
            items.append({
                "file": fname,
                "kind": kind,
                "index": i,
                "frame": frame,
                "bytes": path.stat().st_size,
                "sha256": sha256_file(path),
                "ink_px": alpha_hist_count(a, 16),
                "opaque_px_alpha200": alpha_hist_count(a, 200),
                "bbox_px": list(alpha_bbox(a, BBOX_ALPHA) or ()),
                "shapes": len(shapes),
            })
            names.append(fname)
    return names, items


def write_report(report):
    REPORT_PATH.write_text(json.dumps(report, indent=1, ensure_ascii=False) + "\n")


def build():
    wd = work_dir()
    cells = load_cells()
    jobs = make_jobs(cells)
    exe = build_dumper(wd)
    all_keys = [(clip, fr) for _, clip, fr, _ in jobs]
    fx_keys = []
    for kind in FX_KINDS:
        for fr in cells["fx"][kind]["frames"]:
            fx_keys.append((kind, fr))
    shapes = dump_frames(exe, all_keys + fx_keys)
    print("dumped %d frames" % len(shapes))

    atlas = Image.new("RGBA", (ATLAS_W, ATLAS_H), (0, 0, 0, 0))
    shape_counts = []
    for cell, clip, frame, group in jobs:
        svg = shapes_to_svg(shapes[(clip, frame)])
        img = render_svg_png(svg, CELL_PX)
        assert img.size == (CELL_PX, CELL_PX)
        col, row = cell % COLS, cell // COLS
        atlas.alpha_composite(img, (col * CELL_PX, row * CELL_PX))
        shape_counts.append(len(shapes[(clip, frame)]))
    atlas.save(ATLAS_PATH, "PNG", optimize=True)
    atlas_bytes = ATLAS_PATH.stat().st_size
    atlas_sha = sha256_file(ATLAS_PATH)
    print("atlas %dx%d %d B sha256=%s" % (ATLAS_W, ATLAS_H, atlas_bytes, atlas_sha))

    meas = measure_atlas(atlas, jobs)
    spare_ok, spare_bad = check_spare_cells(atlas)
    fx_names, fx_items = render_fx(shapes, cells, wd)
    print("fx: %d files" % len(fx_names))

    colors = color_summary(atlas)
    pr = fetch_pr_preview(wd, None)
    contact_path, picks = build_contact_sheet(atlas, cells, wd)

    atlas_meta = {
        "path": "demo/app/akamugi_film.png",
        "bytes": atlas_bytes,
        "sha256": atlas_sha,
        "size": [ATLAS_W, ATLAS_H],
        "mode": "RGBA",
        "cols": COLS,
        "rows": ROWS,
        "cell_px": CELL_PX,
        "used_cells": USED_CELLS,
        "empty_cells": meas["empty_cells"],
        "nonempty_cells": USED_CELLS - len(meas["empty_cells"]),
        "min_ink_px_alpha16": meas["min_ink_px"],
        "empty_threshold_alpha16": EMPTY_ALPHA16_MIN,
        "spare_cells_133_159_transparent": bool(spare_ok),
        "shape_count_total": sum(shape_counts),
        "shape_count_min": min(shape_counts) if shape_counts else 0,
        "shape_count_max": max(shape_counts) if shape_counts else 0,
    }
    if not spare_ok:
        atlas_meta["spare_dirty_cell_xy"] = spare_bad

    clipped = bool(meas["touches_canvas_edge"])
    anomalies = []
    blank_fx = [it["file"] for it in fx_items if it["ink_px"] == 0]
    if blank_fx:
        anomalies.append({
            "kind": "blank_fx_frame",
            "files": blank_fx,
            "detail": ("tools/akamugi_cells.json lists frame 0 for hearts/stars/notes; at frame 0 every "
                       "joint opacity in the PR-head data is 0 (fade-in keys), so those three 64x64 PNGs "
                       "are fully transparent by construction. Frames 1..5 hold the artwork. Rendered "
                       "verbatim from the cell table; switch to frame 1/7/.. if a visible first FX frame "
                       "is wanted."),
        })
    report = {
        "tool": "tools/akamugi_render.py",
        "cells_json": "tools/akamugi_cells.json",
        "source": {
            "header": "demo/app/MugiVector/MugiVectorData.h",
            "header_bytes": HEADER_FILE.stat().st_size,
            "header_sha256": sha256_file(HEADER_FILE),
            "pr_ref": PR_REF,
        },
        "atlas": atlas_meta,
        "ink_bbox_64": meas["ink_bbox_64"],
        "ink_bbox_px_within_cell": meas["ink_bbox_px_in_cell"],
        "bbox_alpha_threshold": BBOX_ALPHA,
        "bbox_touches_canvas_edge": meas["touches_canvas_edge"],
        "clipped": clipped,
        "clipped_note": (
            "INK TOUCHES THE 64-pt CANVAS EDGE (%s): those cells may be cut off at 1x/3x."
            % ",".join(meas["touches_canvas_edge"]) if clipped else
            "ink stays inside 0..64 pt on all four sides; no cell is cut by the canvas edge"),
        "fx": {"count": len(fx_names), "files": fx_names, "items": fx_items},
        "colors": colors,
        "cells": meas["cells"],
        "anomalies": anomalies,
    }
    write_report(report)

    print("bbox64 = (%(x0)s, %(y0)s, %(x1)s, %(y1)s)" % meas["ink_bbox_64"])
    print("touches edge: %s -> clipped=%s" % (meas["touches_canvas_edge"], clipped))
    print("nonempty cells: %d / %d, min ink px(alpha>16)=%d"
          % (atlas_meta["nonempty_cells"], USED_CELLS, atlas_meta["min_ink_px_alpha16"]))
    print("pr_preview: %s" % pr.get("png"))
    print("contact_sheet: %s" % contact_path)

    problems = []
    if meas["empty_cells"]:
        problems.append("empty cells: %s" % meas["empty_cells"])
    if not spare_ok:
        problems.append("spare cell dirty: %s" % (spare_bad,))
    if clipped:
        print("!! WARNING: ink bbox touches the 64-pt canvas edge: %s"
              % meas["touches_canvas_edge"])
    if problems:
        sys.stderr.write("akamugi_render: " + "; ".join(problems) + "\n")
        raise SystemExit(1)
    return 0


def check():
    wd = work_dir()
    ok = True
    if not ATLAS_PATH.exists():
        print("CHECK FAIL: atlas missing: %s" % ATLAS_PATH)
        return 1
    raw = ATLAS_PATH.read_bytes()
    sha = sha256_bytes(raw)
    try:
        atlas = Image.open(io.BytesIO(raw))
        atlas.load()
        atlas = atlas.convert("RGBA")
    except Exception as e:
        print("CHECK FAIL: atlas unreadable: %s" % e)
        return 1
    if atlas.size != (ATLAS_W, ATLAS_H):
        print("CHECK FAIL: atlas size %s != (%d, %d)" % (atlas.size, ATLAS_W, ATLAS_H))
        ok = False
    cells = load_cells()
    jobs = make_jobs(cells)
    meas = measure_atlas(atlas, jobs)
    if meas["empty_cells"]:
        print("CHECK FAIL: empty cells %s" % meas["empty_cells"])
        ok = False
    spare_ok, spare_bad = check_spare_cells(atlas)
    if not spare_ok:
        print("CHECK FAIL: spare cell %s not transparent" % (spare_bad,))
        ok = False
    # FX files
    fx = cells["fx"]
    fx_files = []
    for kind in FX_KINDS:
        for i in range(fx[kind]["count"]):
            fname = fx[kind]["file"] % i
            p = FX_DIR / fname
            fx_files.append(fname)
            if not p.exists():
                print("CHECK FAIL: missing FX %s" % fname)
                ok = False
                continue
            im = Image.open(p)
            if im.size != (64, 64) or im.mode != "RGBA":
                print("CHECK FAIL: FX %s size/mode %s %s" % (fname, im.size, im.mode))
                ok = False
    # report comparison
    if not REPORT_PATH.exists():
        print("CHECK FAIL: report missing: %s" % REPORT_PATH)
        ok = False
        rep = None
    else:
        rep = json.loads(REPORT_PATH.read_text())
        if rep["atlas"]["sha256"] != sha:
            print("CHECK FAIL: report sha != atlas sha")
            ok = False
        if rep["atlas"]["bytes"] != len(raw):
            print("CHECK FAIL: report bytes != atlas bytes")
            ok = False
        if rep["ink_bbox_64"] != meas["ink_bbox_64"]:
            print("CHECK FAIL: report bbox %s != measured %s"
                  % (rep["ink_bbox_64"], meas["ink_bbox_64"]))
            ok = False
    print("atlas %dx%d bytes=%d sha256=%s" % (atlas.size[0], atlas.size[1], len(raw), sha))
    print("used=%d nonempty=%d min_ink_px=%d" % (USED_CELLS, USED_CELLS - len(meas["empty_cells"]),
                                                  meas["min_ink_px"]))
    print("ink_bbox_64 = %s  touches=%s" % (meas["ink_bbox_64"], meas["touches_canvas_edge"]))
    print("fx files present: %d/18" % sum(1 for f in fx_files if (FX_DIR / f).exists()))
    print("CHECK %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv):
    if "--check" in argv[1:]:
        return check()
    return build()


if __name__ == "__main__":
    sys.exit(main(sys.argv))
