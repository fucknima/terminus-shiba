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
- **v1.2 speed-ups** (same target, no behaviour change to the overlay):
  - `RCRunDuoRemoteCall` first resolves SpringBoard's PID from the local
    `kern.proc.all` sysctl process list (the same source the legacy path uses) and
    only falls back to the kernel `allproc` name walk when that fails.  The fallback
    walk screens each process by the first 3 bytes of `p_comm` (one 16-byte bulk
    window) and reads `p_pid` only on a name match.
  - A bulk read session stays open across `RCDuoRunOverlay`, so each remote call's
    `thread_options` clear runs through `krw_kwrite64_observed` (HostStatistics
    observed store, immediate unload acknowledgement) instead of the composed exact
    route with its fixed 1.2 s H18 control settle and 1.5 s unload visibility wait.
  - Removed the `CAMediaTimingFunction` linear timing remote calls.
  - The app UI now shows a live numbered step list (1–9) after tapping
    **放柴犬出去**: KASLR → KRW init → find SpringBoard → take over thread → remote
    call test → build window → place image → start animation → restore & finish.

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
3. Tap **收走柴犬** to hide the window (setHidden:YES). When the app shows
   "柴犬已收走 ✅" you can leave the app manually (Home / app switcher).

## Safety notes

- The overlay window is created with `setUserInteractionEnabled:NO` at a high window level,
  so it never intercepts touches.
- No kernel memory is written for the overlay or cleanup: only Objective-C calls on
  `UIWindow` made from the Terminus RemoteCall session.
- No reboot is needed after a successful run; after a failed/cancelled run follow upstream
  Terminus advice (reboot before retrying if `Documents/bulk_session.open` survives).
- Like upstream, a successful RemoteCall retains one exception action on the SpringBoard
  thread; it is replaceable in the same boot and resets on reboot.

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
