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
        "overlay=PASS mode=mugi-vector",
        "akamugi=1 fx=1",
        "mugi-vector",
        "RC DUO AKAMUGI b=portrait layers=14",
        "RCDuoMugiBuildAkamugiPortrait",
        "RCDuoMugiVectorRig",
        "RCDuoAkamugiRenderEffectPNG",
        "RC DUO FX b=shape=1 kinds=3 frames=6",
        "RC DUO TAP hosts=",
        "CGPathAddPath",
        "CGPathAddLines",
        "setPath:",
        "setAnimationRepeatCount:",
        "RCDuoPetFilmSlots = 500",
        "24A446 final nested run loop is disabled",
        "CATransform3D",
        "RCDuoMugiBodyMatrixIndex",
        "arrayWithObjects:count:",
        "RCDuoMugiArrayFromObjects",
        "RCQuiesceTransportFlags",
        "mugi-phase-body",
        "mugi-phase-window",
        "RCDuoMugiRetain",
        "target_gone=1 stale_kernel_access_skipped=1",
        "RC DUO HANDLER held=1",
        "held-port AST_GUARD",
        "skipping_tro=1",
        "held-port-guard-restore",
    ):
        assert invariant in duo
    for value in ("0xfffffe000b7c8840", "0xfffffe000b87f948"):
        assert value in offsets

    # v5.9: all old sprite/atlas/FX PNGs and their UIKit image path are gone.
    assert not list(APP.glob("*.png"))
    assert "mugi_" not in project
    assert "mugi_film_atlas" not in duo
    assert "imageWithContentsOfFile" not in duo
    assert "mugi_stand" not in read(APP / "content_view.swift")
    assert (APP / "MugiVector" / "MugiVector.h").is_file()
    assert (APP / "MugiVector" / "MugiVectorData.h").is_file()
    assert "MARKETING_VERSION = 6.0;" in project
    assert "CURRENT_PROJECT_VERSION = 60;" in project
    view = read(APP / "content_view.swift")
    assert "CFBundleShortVersionString" in view

    print("PASS")


if __name__ == "__main__":
    main()
