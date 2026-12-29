#!/usr/bin/env python3

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "app"
KRW = ROOT.parent / "sources" / "krw"


def read(path: Path) -> str:
    return path.read_text(errors="strict")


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
        "overlay=PASS mode=%@",
        "mugi-vector",
        "RC DUO VECTOR b=shape=1 layers=8 tail=1 blink=1",
        "RCDuoMugiBuildVectorPet",
        "CGPathAddPath",
        "transform.rotation",
        "RCDuoPetFilmSlots = 500",
        "imageWithContentsOfFile:",
        "24A446 final nested run loop is disabled",
        "mugi_film_atlas",
        "contentsRect",
        "CATransform3D",
        "RC DUO PROBE b=shape=",
        "RCDuoMugiBodyMatrixIndex",
        "arrayWithObjects:count:",
        "RCDuoMugiArrayFromObjects",
        "RCQuiesceTransportFlags",
        "mugi-phase-body",
        "mugi-phase-window",
        "RCDuoMugiRetain",
        "RC DUO PROBE b=shape=0 step=disabled",
        "RCDUO_MUGI_ENABLE_B_PROBE 1",
        "target_gone=1 stale_kernel_access_skipped=1",
        "RC DUO HANDLER held=1",
        "held-port AST_GUARD",
        "skipping_tro=1",
        "held-port-guard-restore",
    ):
        assert invariant in duo
    for value in ("0xfffffe000b7c8840", "0xfffffe000b87f948"):
        assert value in offsets

    # v5 sprite film: the 48 slip-in sprites must exist as files and as
    # bundle resources, and every name in the installer must have its PNG.
    sprite_names = ["mugi_" + n for n in (
        "stand sit smile wave bow jump beg tilt fetch cuddle belly relax "
        "scratch yawn drowsy sleep snack butterfly walk0 walk1 walk2 walk3 "
        "walk4 walk5").split()]
    sprite_names += [f"mugi_walk{i}_r" for i in range(6)]
    sprite_names += [f"mugi_rx_{c}_{k}" for c in "abc" for k in range(1, 7)]
    assert len(sprite_names) == 48
    for name in sprite_names:
        assert (APP / f"{name}.png").is_file(), name
        assert f"{name}.png" in project, name
        assert f'"{name}"' in duo, name
    for gone in ("mugi_react_", "mugi_fx_", "mugi_blank"):
        assert gone not in project

    # v5.2 atlas film: the 8x6 192 px atlas is a bundle resource and the
    # only film texture loaded by the overlay (contentsRect keyframes).
    assert (APP / "mugi_film_atlas.png").is_file()
    assert "mugi_film_atlas.png" in project
    assert "MARKETING_VERSION = 5.8;" in project
    assert "CURRENT_PROJECT_VERSION = 58;" in project
    view = read(APP / "content_view.swift")
    assert "CFBundleShortVersionString" in view

    print("PASS")


if __name__ == "__main__":
    main()
