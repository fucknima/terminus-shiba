#!/usr/bin/env python3

import json
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "app"
KRW = ROOT.parent / "sources" / "krw"
CELLS = ROOT.parent / "tools" / "akamugi_cells.json"


def read(path: Path) -> str:
    return path.read_text(errors="strict")


def png_size(path: Path) -> tuple[int, int]:
    data = path.read_bytes()
    assert len(data) >= 24, f"{path.name}: truncated PNG"
    assert data[:8] == b"\x89PNG\r\n\x1a\n", f"{path.name}: bad PNG signature"
    assert data[12:16] == b"IHDR", f"{path.name}: missing IHDR"
    width, height = struct.unpack(">II", data[16:24])
    return width, height


def main() -> None:
    project = read(ROOT / "Demo.xcodeproj" / "project.pbxproj")
    assert "PRODUCT_BUNDLE_IDENTIFIER = com.forcequit.demo;" in project
    assert "name = Demo;" in project
    assert "DEVELOPMENT_TEAM" not in project
    assert "/Users/" not in project
    assert "../sources/krw" in project
    assert "../sources/kaslr" in project
    assert "kaslr_slide.c in Sources" in project
    assert "kernel_layout.c in Sources" in project
    assert "target.m in Sources" in project
    assert "target_profile" not in project
    assert "device_profiles" not in project
    assert "grabkernel.m in Sources" in project
    assert "libkrw_conformance" not in project
    assert "krw_private.h" in project
    assert "krw_private.m in Sources" in project
    assert "krw_ane_read.m in Sources" in project
    assert "krw_ane_write.m in Sources" in project
    assert "krw_socket.m in Sources" in project
    assert "krw_bulk.m in Sources" in project
    assert "krw_util.m in Sources" in project
    assert (KRW / "krw.m").is_file()

    runner = read(APP / "demo_run.m")
    targets = read(APP / "demo_target.m")
    lease = read(APP / "bulk_session_lease.m")
    for value in (
        "iPhone12,8",
        "24B156",
        "iPhone19,2",
        "24A446",
        "iPhone19,4",
        "24A94425",
    ):
        assert value in targets
    assert "RCDemoTargetUnsupported" in runner
    assert "krw_duo_remote_call" in runner
    assert "bulk_session.open" in lease

    duo = read(APP / "remotecall" / "duo_milestone.m")
    offsets = read(APP / "remotecall" / "offsets_24a94425.h")
    for invariant in (
        "RCPrepareCrossProcessExceptionReply",
        "RCThreadInMachException",
        "no-ptrauth",
        "replaceable_same_boot=1",
        "krw_duo_remote_call",
        "restore=state,fields,task-guard",
        "AkamugiFilmBuild(",
        "overlay=PASS mode=akamugi-film",
        "film=1 akamugi=1 fx=1",
        "RC DUO AKAMUGI b=film cells=133 slots=2700 fps=30",
        "RC DUO FX b=shape=1 kinds=3 frames=6",
        "RC DUO TAP hosts=",
        "imageWithContentsOfFile",
        "setAnimationImages:",
        "arrayWithObjects:count:",
        "CGPathAddLines",
        "akamugi_film",
        "akamugi_fx_",
        "transform.scale.x",
        "contentsRect",
        '#include "akamugi_film.h"',
        "setPath:",
        "setAnimationRepeatCount:",
        "RCDuoMugiRetain",
        "RCDuoMugiArrayFromObjects",
        "RCQuiesceTransportFlags",
        "mugi-phase-window",
        "mugi-phase-3-checkin",
        "24A446 final nested run loop is disabled",
        "target_gone=1 stale_kernel_access_skipped=1",
        "RC DUO HANDLER held=1",
        "held-port AST_GUARD",
        "skipping_tro=1",
        "held-port-guard-restore",
    ):
        assert invariant in duo, f"missing in duo_milestone.m: {invariant}"
    for forbidden in (
        "RCDuoMugiBuildAkamugiPortrait",
        "RCDuoAkamugiRenderEffectPNG",
        "RCDuoMugiVectorRig",
        "RCDuoMugiBuildFilm",
        "kRCDuoIdleClips",
        "RC DUO AKAMUGI b=portrait",
        "mode=mugi-vector",
        "MGVSample",
        "MGVNode",
        "MGVBrush",
        "RCDuoAkamugi",
        "slots=1800",
    ):
        assert forbidden not in duo, f"forbidden in duo_milestone.m: {forbidden}"
    for value in ("0xfffffe000b7c8840", "0xfffffe000b87f948"):
        assert value in offsets

    # v7: atlas + 18 FX PNGs replace the old vector/portrait path.
    expected_fx = [
        f"akamugi_fx_{kind}_{i}.png"
        for kind in ("hearts", "stars", "notes")
        for i in range(6)
    ]
    expected_pngs = ["akamugi_film.png"] + expected_fx
    for name in expected_pngs:
        assert project.count(f"/* {name} in Resources */") == 2, f"missing resource {name}"
        assert project.count(f"/* {name} */") == 3, f"missing file reference {name}"

    film_png = APP / "akamugi_film.png"
    assert film_png.is_file(), "missing akamugi_film.png"
    assert png_size(film_png) == (3072, 1920), "akamugi_film.png must be 3072x1920"

    fx_pngs = sorted(APP.glob("akamugi_fx_*.png"))
    assert len(fx_pngs) == 18, f"expected 18 akamugi_fx PNGs, got {len(fx_pngs)}"
    assert sorted(p.name for p in fx_pngs) == sorted(expected_fx)
    for fx in fx_pngs:
        assert png_size(fx) == (64, 64), f"{fx.name} must be 64x64"

    all_pngs = sorted(APP.glob("*.png"))
    assert len(all_pngs) == 19, f"expected 19 PNGs in app, got {len(all_pngs)}"
    assert sorted(p.name for p in all_pngs) == sorted(expected_pngs)
    assert all(p.name.startswith("akamugi_") for p in all_pngs)

    film_header_path = APP / "remotecall" / "akamugi_film.h"
    assert film_header_path.is_file(), "missing remotecall/akamugi_film.h"
    film_header = read(film_header_path)
    assert "AkamugiFilmBuild" in film_header
    assert "AKA_FILM_SLOTS 2700" in film_header

    cells = json.loads(read(CELLS))
    assert cells["cols"] == 16
    assert cells["rows"] == 10
    assert cells["cell_px"] == 192
    assert cells["used_cells"] == 133
    assert cells["atlas"] == "akamugi_film.png"

    assert "MARKETING_VERSION = 7.1;" in project
    assert "CURRENT_PROJECT_VERSION = 71;" in project
    assert project.count("MARKETING_VERSION = 7.1;") == 2
    assert project.count("CURRENT_PROJECT_VERSION = 71;") == 2
    assert "MARKETING_VERSION = 7.0;" not in project
    assert "CURRENT_PROJECT_VERSION = 70;" not in project
    assert "MARKETING_VERSION = 6.1;" not in project
    assert "CURRENT_PROJECT_VERSION = 61;" not in project

    view = read(APP / "content_view.swift")
    assert "CFBundleShortVersionString" in view
    assert '"7.1"' in view
    assert '"7.0"' not in view
    assert '"71"' in view
    assert '"70"' not in view
    assert '"6.1"' not in view
    assert "载入赤麦图集与物理影片" in view
    assert "载入阿卡姆吉矢量与身体动画" not in view
    assert (APP / "MugiVector" / "MugiVector.h").is_file()
    assert (APP / "MugiVector" / "MugiVectorData.h").is_file()

    print("PASS")


if __name__ == "__main__":
    main()
