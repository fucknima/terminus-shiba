# Terminus Demo — Shiba Inu overlay edition

A small fork of [Revealer-team/Terminus](https://github.com/Revealer-team/Terminus) whose
SpringBoard RemoteCall demo plays a bouncing **Shiba Inu head** instead of the squircle
logo, with safe take-down built in.

Target: iPhone 18 Pro (`iPhone19,2`) on iOS 27.0.1 (`24A446`) — the upstream
`RCDemoTargetX1Phone24A446` route (same path as iPhone Duo's arm64e.x1 layout). Other
supported Terminus targets are unchanged.

## What changes from upstream

- `demo/app/revealer_squircle.png` is replaced by a hand-drawn kawaii Shiba Inu head
  (rendered from `shiba_head.svg`, 200×200, transparent). Same size/scale as upstream, so
  the bounce ranges and timing (x 50→325, y 50→617, 2.4 s / 3.2 s, autoreverse forever)
  are unchanged.
- **Mugi desktop pet (v2.0)**: the overlay is a 168x168 pt pet window showing the
  full-body cartoon Shiba from the `mugi-in-app` branch (24 poses: stand/sit/wave/beg/
  jump/fetch/sleep/... plus 6 FX icons).  The walker covers the whole screen with the
  branch's 3x4 zone bag: each round visits all 12 zones, picks a jittered point inside
  the chosen zone (weighted near, 18% long excursions, edges reachable), walks a straight
  CA animation route (52-70 pt/s, paused between actions), and at each destination either
  starts the next route (28%) or plays a random idle clip from a 10-clip bag (listen,
  stretch, scratch, nap with zzz, sniff, butterfly, watch, happy, yawn, sit).  Tapping
  the pet plays one of 12 tap reactions from a no-repeat bag (hello, giggle, kiss, beg,
  play, leap, roll, curious, snack, music, highFive, bounce) with the matching FX icon.
  A sparse app loop wakes ~0.5 s (walking) / ~0.4 s (action) to poll the UIImageView tap
  sensor, sync the window's real frame to the route, swap action poses and then let
  SpringBoard's main run loop run for most of the interval (0.48 s / 0.26 s), keeping
  system frame rate normal.  The app holds a silent looping `AVAudioPlayer`
  (`UIBackgroundModes: audio`) so the loop keeps running in the background; `收走柴犬`
  signals the loop to `setHidden:YES` the same window before restoring the target
  thread, and a best-effort `applicationWillTerminate` hook requests the loop to stop
  first.
- **No auto-hide**: the 30-second `NSTimer` from the previous build is gone. The overlay
  stays until the user taps the app's `收走柴犬` button (v1.1 request: manual exit only).
- **Collect**: after the demo reaches `done`, the app stays in the foreground and shows a
  `收走柴犬` button. It runs a fresh RemoteCall session
  (`krw_duo_remote_hide_overlay`, same exact x1 24A446 path) which calls **only**
  `-[UIWindow setHidden:YES]` on the recorded window. The v1.0 cleanup also called
  `removeFromSuperview` / `setWindowScene:nil` on the UIWindow and that crashed
  SpringBoard; v1.1 does not touch those.
- After the hide succeeds the app does **not** call `exit(0)` by itself either; it shows
  "柴犬已收走 ✅" and the user exits the app manually.
- `ContentView` no longer suspends and exits by itself after `done` (upstream does that,
  leaving the overlay behind).
- **v1.2/v1.3 speed-ups** (same target, no behaviour change to the overlay):
  - SpringBoard PID lookup: `kern.proc.all` sysctl is denied by the iOS sandbox, so
    the app probes `SBSProcessIDForDisplayIdentifier` (SpringBoardServices MIG
    client call), `proc_listpids`+`proc_name` and `getppid()` as candidates,
    validating each candidate's kernel `p_comm` before use and logging
    `RC DUO PIDLOOKUP ...` after each step.  (An XPC service probe was removed
    after it crashed SpringBoard by sending XPC traffic to its MIG service.)
    The discovered PID is cached for the stop session.  Only if none names
    SpringBoard does the kernel `allproc` walk run (with the 3-byte `p_comm`
    prefilter).
  - The reply-phase bulk read session now opens right after the first trap and
    stays open through the getpid preflight, every overlay/hide RemoteCall, guard
    restore and state restore, so all `thread_options` clears run through
    `krw_kwrite64_observed` (observed store, immediate unload acknowledgement)
    instead of the composed exact route with its 1.2 s H18 control settle and
    unload visibility wait.
  - The cooperative PAC signer setup is skipped on the main path: the target thread
    is switched to the kernel NO_PTRAUTH state mode and every delivered state is
    rejected unless it carries that flag, so the key-transplant helper is never
    used (only shared-cache slide translation is kept).
  - Removed the `CAMediaTimingFunction` linear timing remote calls.
  - The app UI now shows a live numbered step list (1–9) after tapping
    **放柴犬出去** (KASLR → KRW init → find SpringBoard → take over thread → remote
    call test → build window → place image → start animation → restore & finish),
    and a 5-step list while **收走柴犬** runs (find SpringBoard → take over thread →
    remote call test → hide window → restore & finish).

Everything else is upstream Terminus. Overlay logic lives in
`demo/app/remotecall/duo_milestone.m` (`RCDuoRunOverlay` / `RCDuoRunHideOverlay`) and the
app plumbing in `demo/app/demo_run.m` (`RemoteCallStop`), `demo/app/bridging_header.h` and
`demo/app/content_view.swift`.

## Use

Build the `Demo` target unsigned, then sign it with your own tool (SideStore, Feather,
AltStore, Sideloadly, …):

```sh
xcodebuild -project demo/Demo.xcodeproj -target Demo -configuration Release \
  -sdk iphoneos CODE_SIGNING_ALLOWED=NO build
```

or grab the unsigned IPA from the GitHub Actions artifact / release of this repo.

1. Open the app, tap **放柴犬出去**.  The numbered step list shows the current
   stage in real time and ticks each step off as it completes.
2. When the state reaches `done`, a Shiba head starts bouncing on SpringBoard.
3. Tap **收走柴犬** to hide the window (setHidden:YES); the 5-step list shows the
   stop session progress. When the app shows "柴犬已收走 ✅" you can leave the app
   manually (Home / app switcher).

## Safety notes

- The overlay window is created with `setUserInteractionEnabled:NO` at a high window level,
  so it never intercepts touches.
- No kernel memory is written for the overlay or cleanup: only Objective-C calls on
  `UIWindow` made from the Terminus RemoteCall session.
- No reboot is needed after a successful run; after a failed/cancelled run follow upstream
  Terminus advice (reboot before retrying if `Documents/bulk_session.open` survives).
- v1.4/v1.5 clears the exception-action ports installed on the SpringBoard thread
  when each RemoteCall or hide session finishes (the target action array is a
  normal kernel allocation; its port fields are written to `IP_NULL`).  A later
  app launch therefore never finds a dead exception port on SpringBoard's main
  thread, and a real Mach-port guard violation cannot wedge the thread waiting
  for a reply from a port that died with the previous app process.  If an older
  build left stale action ports, the next launch also clears them before arming
  the thread guard.  The thread's persistent NO_PTRAUTH machine flag stays set
  so the action slot remains replaceable in the same boot and resets on reboot.

## v1.5 hardening (hide-session reboot)

- Guard arming (`task_exc_guard` + thread `mach_exc_info`/`code`) is no longer
  written before the TRO helper is prepared.  The worker TRO script now arms
  those fields itself inside the Trigger step — after the helper has returned
  and the live exception port is installed — and only then issues `AST_GUARD`.
  This removes the multi-second window where SpringBoard's main thread had an
  armed guard policy with no live exception port (a real guard violation there
  could wedge/kill SpringBoard, freezing or restarting the device during 收走).
- TRO owner store returns to the max carrier plus an explicit 1.2 s H18
  settle window (no transient zero on the dummy mutex).
- Worker TRO steps and the controller helper setup steps now log to
  `Documents/worker.log` and `Documents/Demo.log`.

## Credits / license

Fork of [Revealer-team/Terminus](https://github.com/Revealer-team/Terminus) (GPL-3.0,
with the upstream Dopamine/MIT-fork exception). The Shiba Inu artwork is an original
SVG drawn for this fork (public domain, CC0).

## Bundled kernelcache (offline KASLR)

The first build failed on device with `KASLR KERNELCACHE download failed` —
libgrabkernel2 could not fetch the exact-build kernelcache at runtime. This
fork bundles the kernelcache instead:

- Source: `kernelcache.release.v6x-pandia` from
  `iPhone19,2_27.0.1_24A446_Restore.ipsw` (Apple CDN link from AppleDB),
  23,847,493 bytes, IM4P + LZFSE.
- Decoded Mach-O: 78,315,520 bytes, SHA-256
  `dec73956a9a443c5bb2e4aa7d6310c4133720e7333a8c42280f8fd79f54b3e13`,
  matching `device_profiles/iphone19,2-24a446.json`.
- Installed in the app bundle as `kernelcache.iphone19,2-24A446`, which
  `bundledKernelcachePath` resolves before any network path, so `krw_init`
  skips the download and goes straight to the KASLR disclosure step.
