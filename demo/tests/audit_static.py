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
    assert "PRODUCT_BUNDLE_IDENTIFIER = com.er.gou;" in project
    assert project.count("PRODUCT_BUNDLE_IDENTIFIER = com.er.gou;") == 2
    assert project.count("PRODUCT_BUNDLE_IDENTIFIER = com.er.gou.widgets;") == 2
    assert "com.forcequit.demo" not in project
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
        "RC DUO AKAMUGI b=film cells=200 slots=2700 fps=30",
        "RC DUO BUBBLE b=files=1 presets=6",
        "RC DUO BUBBLE b=0 step=",
        "RC DUO TAP hosts=",
        "RCDuoTRODummyUnlink",
        "RCDuoTRODummyReinsert",
        "RC DUO TRO dummy-unlink",
        "RC DUO TRO dummy-reinsert",
        "akamugi_bubble_",
        "RCDuoBubbleFrameX",
        "imageWithContentsOfFile",
        "setAnimationImages:",
        "arrayWithObjects:count:",
        "CGPathAddLines",
        "akamugi_film",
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
        "cells=133",
        "RC DUO FX",
        "akamugi_fx_",
        "RC DUO REACT",
        "akamugi_react_",
    ):
        assert forbidden not in duo, f"forbidden in duo_milestone.m: {forbidden}"
    for value in ("0xfffffe000b7c8840", "0xfffffe000b87f948"):
        assert value in offsets

    # v7.8: atlas + 84 speech-bubble PNGs (6 phrases x 14 frames).
    expected_bubble = [
        f"akamugi_bubble_{name}_{f}.png"
        for name in ("hello", "mad", "pet", "bark", "hungry", "sleepy")
        for f in range(14)
    ]
    expected_pngs = ["akamugi_film.png"] + expected_bubble
    assert len(expected_bubble) == 84
    assert len(expected_pngs) == 85
    for name in expected_pngs:
        assert project.count(f"/* {name} in Resources */") == 2, f"missing resource {name}"
        assert project.count(f"/* {name} */") == 3, f"missing file reference {name}"
    assert "akamugi_fx_" not in project, "stale akamugi_fx_ entries in project.pbxproj"
    assert "kernelcache.iphone19,2-24A446" not in project, "kernelcache must not be bundled"
    assert not (APP / "kernelcache.iphone19,2-24A446").exists(), "kernelcache must not be in app"
    krw = read(KRW / "krw.m")
    assert "documentsURL" in krw and "kernelcache.%@-%@.im4p" in krw

    film_png = APP / "akamugi_film.png"
    assert film_png.is_file(), "missing akamugi_film.png"
    assert png_size(film_png) == (3072, 2496), "akamugi_film.png must be 3072x1920"

    bubble_pngs = sorted(APP.glob("akamugi_bubble_*.png"))
    assert len(bubble_pngs) == 84, f"expected 84 akamugi_bubble PNGs, got {len(bubble_pngs)}"
    assert sorted(p.name for p in bubble_pngs) == sorted(expected_bubble)
    for bubble in bubble_pngs:
        assert png_size(bubble) == (216, 78), f"{bubble.name} must be 216x78"
    assert not sorted(APP.glob("akamugi_react_*.png")), "stale akamugi_react PNGs in app"

    fx_pngs = sorted(APP.glob("akamugi_fx_*.png"))
    assert not fx_pngs, f"stale akamugi_fx PNGs in app: {[p.name for p in fx_pngs]}"

    all_pngs = sorted(APP.glob("*.png"))
    assert len(all_pngs) == 85, f"expected 85 PNGs in app, got {len(all_pngs)}"
    assert sorted(p.name for p in all_pngs) == sorted(expected_pngs)
    assert all(p.name.startswith("akamugi_") for p in all_pngs)

    film_header_path = APP / "remotecall" / "akamugi_film.h"
    assert film_header_path.is_file(), "missing remotecall/akamugi_film.h"
    film_header = read(film_header_path)
    assert "AkamugiFilmBuild" in film_header
    assert "AKA_FILM_SLOTS 2700" in film_header

    cells = json.loads(read(CELLS))
    assert cells["cols"] == 16
    assert cells["rows"] == 13
    assert cells["cell_px"] == 192
    assert cells["used_cells"] == 200
    assert cells["atlas"] == "akamugi_film.png"
    assert "fx" not in cells, "v7.2 cells json must not carry an fx section"

    assert "MARKETING_VERSION = 1.0;" in project
    assert "CURRENT_PROJECT_VERSION = 96;" in project
    assert project.count("MARKETING_VERSION = 1.0;") == 4
    assert project.count("CURRENT_PROJECT_VERSION = 96;") == 4
    assert "MARKETING_VERSION = 7.25;" not in project
    assert "CURRENT_PROJECT_VERSION = 91;" not in project
    assert "CURRENT_PROJECT_VERSION = 90;" not in project
    assert "CURRENT_PROJECT_VERSION = 87;" not in project
    assert "MARKETING_VERSION = 7.16;" not in project
    assert "CURRENT_PROJECT_VERSION = 86;" not in project
    assert "MARKETING_VERSION = 7.15;" not in project
    assert "CURRENT_PROJECT_VERSION = 85;" not in project
    assert "MARKETING_VERSION = 7.14;" not in project
    assert "CURRENT_PROJECT_VERSION = 84;" not in project
    assert "MARKETING_VERSION = 7.13;" not in project
    assert "CURRENT_PROJECT_VERSION = 83;" not in project
    assert "MARKETING_VERSION = 7.12;" not in project
    assert "CURRENT_PROJECT_VERSION = 82;" not in project
    assert "MARKETING_VERSION = 7.11;" not in project
    assert "CURRENT_PROJECT_VERSION = 81;" not in project
    assert "MARKETING_VERSION = 7.10;" not in project
    assert "CURRENT_PROJECT_VERSION = 80;" not in project
    assert "MARKETING_VERSION = 7.9;" not in project
    assert "CURRENT_PROJECT_VERSION = 79;" not in project
    # v7.11: host_statistics64 cache count gate (no transient NULL pointer)
    bulk_src = read(KRW / "krw_bulk.m")
    for token in (
        "closePrimaryCacheCountGate",
        "openPrimaryCacheCountGate",
        "closeAckCacheCountGate",
        "openAckCacheCountGate",
        "observePrimaryCacheCount",
        "_bulk.control + 0x20",
        "words[2]",
        "KRW bulk cache restored lower=",
        "repairHostStatsCountForControl",
        "count-gate recovery pointer write failed",
        "KRW bulk cache recovered",
    ):
        assert token in bulk_src, f"missing in krw_bulk.m: {token}"
    ane_write_src = read(KRW / "krw_ane_write.m")
    assert "sharedHostCachePointerWriteAllowed" in ane_write_src
    assert "shared host-statistics cache pointer write requires a closed count gate" in ane_write_src
    internal_src = read(KRW / "krw_internal.h")
    assert "primaryCountGateClosed" in internal_src
    assert "ackCountGateClosed" in internal_src
    assert "lowerRetargetCount" in internal_src
    for token in ("gRCDuoPeriodicCheckinReady", "watchdog-checkin",
                  "RCVerifyLiveSpringBoardIdentity(liveSpringBoard"):
        assert token in duo, f"missing in duo_milestone.m: {token}"
    run_src = read(APP / "demo_run.m")
    assert "DemoAdoptCachedSpringBoardPID" in run_src
    assert "RCDuoLastKnownSpringBoardPID" in run_src
    assert "ergou.pet.sbpid" in run_src
    assert "RCDuoSetCachedSpringBoardPID(pid_t pid)" in duo
    assert "RCDuoLastKnownSpringBoardPID(void)" in duo
    # v7.10: embedded WidgetKit extension for the Dynamic Island Live Activity
    assert "DemoWidgets.appex in Embed Foundation Extensions" in project
    assert 'productType = "com.apple.product-type.app-extension";' in project
    assert "KernelDownloadActivity.swift in Sources" in project
    assert project.count("KernelDownloadActivity.swift in Sources */ =") == 2
    assert project.count("KernelDownloadActivity.swift in Sources */,") == 2
    assert "DemoWidgetsBundle.swift in Sources" in project
    assert "@main" in read(APP / "widgets" / "DemoWidgetsBundle.swift")
    assert "WidgetBundle" in read(APP / "widgets" / "DemoWidgetsBundle.swift")
    assert "ActivityConfiguration" in read(APP / "widgets" / "DemoWidgetsBundle.swift")
    assert "DynamicIsland" in read(APP / "widgets" / "DemoWidgetsBundle.swift")
    assert "struct KernelDownloadAttributes: ActivityAttributes" in read(
        APP / "widgets" / "KernelDownloadActivity.swift")
    widget_plist = read(APP / "widgets" / "Info.plist")
    assert "com.apple.widgetkit-extension" in widget_plist
    assert "CFBundlePackageType" in widget_plist and "<string>XPC!</string>" in widget_plist
    assert "<string>二狗</string>" in widget_plist
    # v7.20: pose-family block recipes + natural sleep chains
    assert "static const AkaBlkDef aka_blk_def[AKA_BLK_COUNT]" in film_header
    assert "AKA_GRP_YAWN" in film_header and "AKA_GRP_DROWSY" in film_header
    assert "AKA_GRP_SLEEP" in film_header and "AKA_GRP_PET" in film_header
    assert "aka_blk_dur" not in film_header
    # v7.10: organized upstream kernelcache manifest
    manifest = json.loads(read(ROOT.parent / "kernelcaches" / "manifest.json"))
    assert manifest["schema"] >= 1
    entry = next(e for e in manifest["caches"]
                 if e["machine"] == "iPhone19,2" and e["build"] == "24A446")
    assert entry["file"] == "kernelcache.iPhone19.2-24A446"
    assert entry["size"] == 23847493
    assert entry["sha256"] == "ce84f1d4f833d8a92a08f82f24f1d89d990d6f380870f08b60627ef45f7f6b33"
    assert "RCDuoTRODummyRelink" not in duo
    assert "RC DUO TRO dummy-relink" not in duo
    assert "MARKETING_VERSION = 7.8;" not in project
    assert "CURRENT_PROJECT_VERSION = 78;" not in project
    assert "MARKETING_VERSION = 7.7;" not in project
    assert "CURRENT_PROJECT_VERSION = 77;" not in project
    assert "MARKETING_VERSION = 7.6;" not in project
    assert "CURRENT_PROJECT_VERSION = 76;" not in project
    assert "MARKETING_VERSION = 7.5;" not in project
    assert "CURRENT_PROJECT_VERSION = 75;" not in project
    assert "MARKETING_VERSION = 7.4;" not in project
    assert "CURRENT_PROJECT_VERSION = 74;" not in project
    assert "MARKETING_VERSION = 7.3;" not in project
    assert "CURRENT_PROJECT_VERSION = 73;" not in project
    assert "MARKETING_VERSION = 7.2;" not in project
    assert "CURRENT_PROJECT_VERSION = 72;" not in project
    assert "MARKETING_VERSION = 7.1;" not in project
    assert "CURRENT_PROJECT_VERSION = 71;" not in project
    assert "MARKETING_VERSION = 7.0;" not in project
    assert "CURRENT_PROJECT_VERSION = 70;" not in project
    assert "MARKETING_VERSION = 6.1;" not in project
    assert "CURRENT_PROJECT_VERSION = 61;" not in project

    for invariant in (
        "RCDuoTRODummyReinsertVerify",
        "RC DUO TRO dummy-unlink failed=1 abort=1",
        "dummy-reinsert failed=1 step=verify-head",
        "RCDuoWaitExceptionBounded",
        "RC DUO WINDOW reuse=1",
        "dummy-reinsert-unproven",
        "dummyLeftUnlinked",
        "RC DUO TRO dummy-unlink session=0",
        "RC DUO TRO dummy-reinsert session=0",
    ):
        assert invariant in duo, f"missing in duo_milestone.m: {invariant}"
    assert "krw_kreadbuf(listHead" not in duo

    bridge = read(APP / "bridging_header.h")
    assert "DemoSetLogSink" in bridge
    assert "DemoSetLogSink" in runner
    assert "gDemoLogSink" in runner

    view = read(APP / "content_view.swift")
    assert "CFBundleShortVersionString" in view
    assert "com.er.gou.kernelcache" in view
    assert "com.forcequit.demo" not in view
    assert '"1.0"' in view
    assert '"7.25"' not in view
    assert '"7.20"' not in view
    assert '"7.19"' not in view
    assert '"7.16"' not in view
    assert '"7.15"' not in view
    assert '"7.14"' not in view
    assert '"7.13"' not in view
    assert '"7.12"' not in view
    assert '"7.11"' not in view
    assert '"7.10"' not in view
    assert '"7.9"' not in view
    assert '"7.8"' not in view
    assert '"7.7"' not in view
    assert '"7.6"' not in view
    assert '"7.5"' not in view
    assert '"7.4"' not in view
    assert '"7.3"' not in view
    assert '"7.2"' not in view
    assert '"7.1"' not in view
    assert '"7.0"' not in view
    assert '"96"' in view
    assert '"95"' not in view
    assert '"90"' not in view
    assert '"89"' not in view
    assert '"86"' not in view
    assert '"85"' not in view
    assert '"84"' not in view
    assert '"83"' not in view
    assert '"82"' not in view
    assert '"81"' not in view
    assert '"80"' not in view
    assert '"79"' not in view
    assert '"78"' not in view
    assert '"77"' not in view
    assert '"76"' not in view
    assert '"75"' not in view
    assert '"74"' not in view
    assert '"73"' not in view
    assert '"72"' not in view
    assert '"71"' not in view
    assert '"70"' not in view
    assert '"6.1"' not in view
    assert "载入二狗图集与物理影片" in view
    assert "二狗" in view
    assert "麦麦" not in view
    assert "赤麦" not in view
    plist_text = read(APP / "info.plist")
    assert "<string>二狗</string>" in plist_text
    assert "麦麦" not in plist_text
    assert "载入阿卡姆吉矢量与身体动画" not in view
    for ui in ("实时日志", "LogStore", "ErGouBadge", "DemoSetLogSink"):
        assert ui in view, f"missing in content_view.swift: {ui}"
    for ui in ("KernelCacheStore", "KernelImportPresenter",
               "UIDocumentPickerViewController", "forOpeningContentTypes",
               "releases/download/kernelcaches/manifest.json"):
        assert ui in view, f"missing in content_view.swift: {ui}"
    assert "KernelFilePicker" not in view, "stale KernelFilePicker wrapper in content_view.swift"
    for ui in ("import ActivityKit", "PetLiveActivity", "BackgroundTaskKeeper",
               "beginBackgroundTask", "speedText", "keepAliveInBackground"):
        assert ui in view, f"missing in content_view.swift: {ui}"
    app_swift = read(APP / "demo_app.swift")
    assert "handleEventsForBackgroundURLSession" in app_swift
    assert "KernelCacheStore" in app_swift
    assert "adoptBackgroundEvents" in app_swift
    assert "NSSupportsLiveActivities" in plist_text
    assert "<key>NSSupportsLiveActivities</key>" in plist_text
    assert "<key>UIBackgroundModes</key>" in plist_text
    assert "<string>audio</string>" in plist_text
    assert "BackgroundAudioKeepAlive" in view
    assert "import AVFoundation" in view
    assert (APP / "MugiVector" / "MugiVector.h").is_file()
    assert (APP / "MugiVector" / "MugiVectorData.h").is_file()

    # v7.15 (plan A): jinsb pump backend
    for path in (
        ROOT.parent / "sources" / "kaslr" / "kpf.c",
        ROOT.parent / "sources" / "kaslr" / "kpf.h",
        KRW / "krw_ext.m",
        KRW / "krw_ext.h",
        KRW / "sandbox_token.m",
        KRW / "sandbox_token.h",
        APP / "remotecall" / "pump.m",
        APP / "remotecall" / "pump.h",
        APP / "remotecall" / "pump_kernel.m",
        APP / "remotecall" / "pump_kernel.h",
        APP / "remotecall" / "pump_inject.m",
        APP / "remotecall" / "pump_inject.h",
    ):
        assert path.is_file(), f"missing v7.15 pump file: {path}"
    for token in (
        "krw_ext.m in Sources", "sandbox_token.m in Sources", "kpf.c in Sources",
        "pump.m in Sources", "pump_kernel.m in Sources", "pump_inject.m in Sources",
    ):
        assert token in project, f"missing pump source in project: {token}"
    pump_inject = read(APP / "remotecall" / "pump_inject.m")
    for token in ("pump_set_target_slide", "pump_build(&g_pumpB",
                  "pump_local_create(&g_pumpA", "inject_bootstrap",
                  "offsets_24a94425.h"):
        assert token in pump_inject, f"missing in pump_inject.m: {token}"
    assert "excport_setup" not in pump_inject, "plan A must not install the hook exception port"
    pump_m = read(APP / "remotecall" / "pump.m")
    for token in ("pump_target_addr", "pump_set_target_slide",
                  "pump_target_sel", "pump_target_class", "pump_invoking"):
        assert token in pump_m, f"missing in pump.m: {token}"
    for token in (
        "RCDuoPumpSessionRun(inject_bootstrap", "RCDuoPumpCall(", "RCDuoPumpBatch(",
        "pump_target_addr", "RC DUO PUMP BEGIN", "RC DUO PUMP REUSE",
        "RCDuoLegacyTROEnabled", "--legacy-tro", "mugi-reveal",
    ):
        assert token in duo, f"missing v7.15 pump token in duo_milestone.m: {token}"
    assert "CATransaction" not in duo, "unexpected transaction dependency in duo_milestone.m"
    # v7.16: same-turn retain for autoreleased objects + store calibration
    for token in (
        "RCDuoRemoteMessageRetained",
        "pump_set(&g_pumpA, 1, retainSigned, 0, PUMP_FRAME)",
        "objc_retain",
        "RCDuoMugiMsgRetained(setup, setup->stringClass",
        "RCDuoMugiMsgRetained(setup, setup->arrayClass",
        "RCDuoMugiMsgRetained(setup, setup->valueClass",
        "RCDuoMugiMsgRetained(setup, setup->keyframeClass",
        "RCDuoMugiMsgRetained(&setup, imageClass",
    ):
        assert token in duo, f"missing v7.16 token in duo_milestone.m: {token}"
    bulk_cal = read(KRW / "krw_bulk.m")
    assert "KRWExtCalibrateStores(self, _target.bulkReadAckFlavor" in bulk_cal
    assert "KRWExtSettleAsyncStores(1200)" in bulk_cal
    ane_cal = read(KRW / "krw_ane_write.m")
    assert "KRWExtSettleAsyncStores(1200)" in ane_cal
    assert "usleep(1200 * 1000)" not in ane_cal
    # v7.17: windowLevel d0 (global overlay) + trimmed UI + bootstrap retry
    assert '"window-level"' in duo
    assert "RC DUO PUMP RETRY" in duo
    assert "featureGrid" not in view
    assert "stepList" not in view
    assert "StepState" not in view
    for removed in ("慢走、小跑、奔跑", "90 秒随机巡遍整块屏幕",
                    "住进 SpringBoard，关掉 App 也不停"):
        assert removed not in view, f"stale feature copy in content_view.swift: {removed}"
    # v7.18: purge the ANE model copies aned keeps after each kernel session
    transport_m = read(KRW / "transport.m")
    transport_h = read(KRW / "transport.h")
    assert "KRWExtPurgeLoadedModels" in transport_h
    assert "KRWExtPurgeLoadedModels" in transport_m
    assert "KRWRememberModel" in transport_m
    assert transport_m.count("KRWRememberModel(_client,") == 3  # compile clone, clone load, direct load
    assert "purgeCompiledModel:" in transport_m
    run_m = read(APP / "demo_run.m")
    assert "DemoPurgeLoadedModels" in run_m
    assert "KRWExtPurgeLoadedModels" in run_m
    assert "[KRW] %lu model copies removed in %.1f s" in run_m
    # v7.19: unload delay calibrated (the missing call that throttled every load to the 1.5 s unload delay)
    assert "KRWExtUnloadDelayNS(KRWUnloadDelayNS)" in transport_m
    assert "KRWExtUnloadDelayNS" in transport_m
    inject_m = read(APP / "remotecall" / "pump_inject.m")
    assert "swap_ports_held" in inject_m
    assert "OPT_IDLE" in inject_m
    assert "swapDepth" in inject_m
    assert "pump_call_timeout(&g_pumpA, 30000" in inject_m
    pump_m = read(APP / "remotecall" / "pump.m")
    assert "pump_callv_timeout" in pump_m
    assert "pump_call_timeout" in pump_m
    # v7.20: automatic dangling-model GC (no button) + ground-aligned 134-cell film,
    # slow settles/turn/ramp, sit & lying pose-family chains, natural sleep tail
    assert "RCDuoPumpAskDanglingModelsGC" in duo
    assert "forceRunActivities:" in duo
    assert "com.apple.aned.danglingModelsGC" in duo
    assert "RC DUO CLEAN danglingModelsGC=" in duo
    assert "RCDuoPumpAskDanglingModelsGC(logger);" in duo
    assert cells["used_cells"] == 200
    assert "AKA_CELL_PET" in film_header and "AKA_CELL_LICK" in film_header
    for token in ("AKA_BLK_GROOM", "AKA_BLK_LAZE", "AKA_BLK_SLEEP",
                  "AKA_SETTLE_SLOTS", "AKA_TURN_PRE", "aka_cell_shift",
                  "AKA_RAMP_SLOW 3.2", "aka_emit_lounge_tail",
                  "aka_emit_segment"):
        assert token in film_header, f"missing v7.20 token in akamugi_film.h: {token}"
    assert '"pet", "beg", "wave", "smile", "tilt", "lick"' in read(ROOT.parent / "tools" / "akamugi_dump.c")
    check_c = read(ROOT.parent / "tools" / "akamugi_check.c")
    assert "AKA_CELLS_USED != 200" in check_c
    assert "AKA_SETTLE_SLOTS" in check_c
    report = json.loads(read(ROOT.parent / "tools" / "akamugi_atlas_report.json"))
    assert report["atlas"]["used_cells"] == 200
    assert len(report["cells"]) == 200
    # v7.22: every chained action boundary has vector transition cells;
    # drowsy/sleep/wake are lounge-rig custom cells; snack retired (weight 0)
    names722 = [g["name"] for g in cells["groups"]]
    for gname in ("drowsy", "sleep", "wake"):
        assert gname in names722
        g = next(g for g in cells["groups"] if g["name"] == gname)
        assert g["clip"] == "custom" and len(g["svg_files"]) == 4
    transitions = [n for n in names722 if n.startswith("t_")]
    assert len(transitions) == 23, len(transitions)
    for gname in transitions:
        g = next(g for g in cells["groups"] if g["name"] == gname)
        assert g["count"] == 2 and len(g["svg_files"]) == 2
        for rel in g["svg_files"]:
            assert (ROOT.parent / rel).is_file(), f"missing transition svg {rel}"
    for token in ("AKA_GRP_T_SIT_SCRATCH", "AKA_GRP_T_LOUNGE_YAWN",
                  "AKA_GRP_T_STAND_SNIFF", "AKA_GRP_WAKE",
                  "AKA_GRP_T_BOW_STAND", "AKA_GRP_COUNT"):
        assert token in film_header, f"missing v7.22 token: {token}"
    assert "AKA_BLK_MAX_SEG 16" in film_header
    assert "AKA_GRP_SLEEP, 96" in film_header
    assert "AKA_GRP_SNACK, 72" in film_header
    # v7.21: custom in-between transition cells (stand <-> sit / lie)
    for token in ("AKA_GRP_SIT_DOWN", "AKA_GRP_SIT_UP", "AKA_GRP_LIE_DOWN",
                  "AKA_GRP_LIE_UP", "AKA_SIT_TRANS_SLOTS", "AKA_LIE_TRANS_SLOTS",
                  "AKA_GRP_LIE_DOWN, trans"):
        assert token in film_header, f"missing v7.21 token in akamugi_film.h: {token}"
    names = [g["name"] for g in cells["groups"]]
    for gname, count in (("sit_down", 4), ("sit_up", 4), ("lie_down", 4), ("lie_up", 4)):
        assert gname in names
        g = next(g for g in cells["groups"] if g["name"] == gname)
        assert g["count"] == count and len(g["svg_files"]) == count
        for rel in g["svg_files"]:
            assert (ROOT.parent / rel).is_file(), f"missing transition svg {rel}"
    assert "gen_transition_cells.mjs" in sorted(p.name for p in (ROOT.parent / "tools").iterdir())
    # v7.23: planted-foot stride lock (walk 12/.62, trot 14/.46, run 16/.30 pt/cycle)
    assert "12.0 / 0.62" in film_header
    assert "14.0 / 0.46" in film_header
    assert "16.0 / 0.30" in film_header
    assert "4.5 + 1e-3" in film_header
    assert "16.0 + 1e-3" in film_header
    assert "12.0 / 0.62 / 16.0" in check_c
    # v7.24/1.0: upstream fixes kept in 1.0
    # - Terminus #60: bound the KASLR memory hold (max 5 GiB, dynamic headroom,
    #   bounded emergency release) instead of filling the full 6.5 GiB allowance
    slide_c = read(KRW.parent / "kaslr" / "kaslr_slide.c")
    for token in ("SQ_APP_MARGIN_MIN", "SQ_HOLD_MAX (5ull << 30)",
                  "SQ_EMERGENCY_RELEASE_CHUNKS 16", "squeeze_margin(",
                  "sq_app_margin = squeeze_margin(avail)",
                  "released < SQ_EMERGENCY_RELEASE_CHUNKS"):
        assert token in slide_c, f"missing v7.24 KASLR token: {token}"
    assert "SQ_APP_MARGIN +" not in slide_c
    # - jinsb 2.2 #93: keep the process-layout cache in Documents (Library/Caches is purged)
    krw_ext_m = read(KRW / "krw_ext.m")
    assert "jinsb 2.2 #93" in krw_ext_m
    assert 'URLByAppendingPathComponent:@"krw-process-layout.plist"]' in krw_ext_m
    assert "URLsForDirectory:NSDocumentDirectory" in krw_ext_m
    # - jinsb 2.2.1 #99: read SpringBoard lists from a one-turn copy
    assert "RCDuoMugiCopyList" in duo
    assert 'RCDuoMugiMsg(setup, list, "copy"' in duo
    for token in ("uint64_t scanWindows = windows;", "uint64_t scanSubviews = oldSubviews;",
                  "uint64_t hostList = windows;", "uint64_t hideList = windows;",
                  "uint64_t recList = recognizers;"):
        assert token in duo, f"missing v7.24 list-copy token: {token}"
    # v7.25/1.0: hide tears down the overlay and releases every SpringBoard +1
    # (fixes the per-install 30.7 MB atlas / bubble image leak behind a
    # SpringBoard highwater jetsam after repeated 放/收 cycles)
    for token in ("RCDuoOverlayOwnedMax 4096", "RCDuoOverlayOwnedAdd(",
                  "RCDuoOverlayReleaseOwned(", "released=%u",
                  "RCDuoOverlayOwnedAdd(*result);", "RCDuoOverlayOwnedAdd(copy);",
                  "RCDuoOverlayOwnedAdd(container);", "RCDuoOverlayOwnedAdd(view);",
                  "RCDuoOverlayOwnedAdd(recognizer);", "RCDuoOverlayOwnedAdd(window);",
                  "RCDuoOverlayReleaseOwned(signer, targetThread,",
                  "RC DUO HIDE window=0x%016llx found=%d hidden=%d gestures_removed=%u released=%u",
                  "tear the overlay subviews down while hidden"):
        assert token in duo, f"missing v7.25 token: {token}"
    assert duo.count('"release", 0, 0, 0, 0, 0, NULL, NULL, NULL') >= 1
    # 1.0 cleanup / official release invariants
    assert "MugiBadge" not in view
    assert "MugiBadge" not in project
    assert (ROOT.parent / "docs" / "experience.md").is_file()
    assert (ROOT.parent / "readme.md").is_file()
    assert not (ROOT.parent / "SHIBA.md").exists()
    assert not (ROOT.parent / "PLAN-v7-living-dog.md").exists()
    assert not (ROOT.parent / "Terminus.xcodeproj").exists()
    assert not (ROOT.parent / "device_profiles").exists()
    assert not (APP / "remotecall" / "preflight.m").exists()
    assert not (ROOT.parent / "tools" / "model_building").exists()
    assert not (ROOT.parent / "tools" / "remotecall_layout").exists()
    print("PASS")


if __name__ == "__main__":
    main()
