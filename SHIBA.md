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
- **One-shot hide timer**: right before unhiding the window the overlay schedules an
  `NSTimer` in SpringBoard calling `-[UIWindow setHidden:]` after 30 s. If the app crashes,
  is swiped away or the user simply leaves it, the dog goes away by itself.
- **Collect & exit**: after the demo reaches `done`, the app stays in the foreground and
  shows a `收走柴犬并退出` button. It runs a fresh RemoteCall session
  (`krw_duo_remote_hide_overlay`, same exact x1 24A446 path) which calls
  `setHidden:YES`, `removeFromSuperview` and (when the setter exists)
  `setWindowScene:nil` on the recorded window, then exits the app.
- `ContentView` no longer suspends and exits by itself after `done` (upstream does that,
  leaving the overlay behind).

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

1. Open the app, tap **放柴犬出去**.
2. When the state reaches `done`, a Shiba head starts bouncing on SpringBoard.
3. Tap **收走柴犬并退出** to hide and detach the window, then exit the app.
   If you just leave the app, the 30 s timer hides the window.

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
