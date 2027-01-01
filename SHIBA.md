# Terminus Demo — Shiba Inu overlay edition

A small fork of [Revealer-team/Terminus](https://github.com/Revealer-team/Terminus) whose
SpringBoard RemoteCall demo plays a bouncing **Shiba Inu head** instead of the squircle
logo, with safe take-down built in.

Target: iPhone 18 Pro (`iPhone19,2`) on iOS 27.0.1 (`24A446`) — the upstream
`RCDemoTargetX1Phone24A446` route (same path as iPhone Duo's arm64e.x1 layout). Other
supported Terminus targets are unchanged.

## What changes from upstream

- **Akamugi film pet (v7.0)**: the overlay is now a 60 s / 30 fps **physics-baked
  film** drawn from the PR #1 head (3f5bed9) Akamugi vector clips.  A 16×10
  atlas of 192 px cells (`akamugi_film.png`, 133 used cells: walk 27, trot 18,
  run 22, jump 12, sit 8, stand 4, sniff 8, scratch 4, lounge 8, drowsy 4,
  sleep 4, snack 6, bow 4, yawn 4; rendered from the PR header by
  `tools/akamugi_render.py`) feeds one 64 pt container layer; three tracks
  installed in one reveal transaction drive it: a discrete `contentsRect`
  flipbook over 1800 slot pointers (133 shared cell NSValues), a 901-point
  `position` CGPath (slots sampled every second slot), and a discrete
  `transform.scale.x` mirror track keyed at every turnaround.  The film is
  produced on the host by `akamugi_film.h`: a fixed six-panel story
  (lounge 90 / run 88 [4 strides, host x ±96 pt] / sit 75 / snack 72 /
  drowsy 60 / sleep 120 / yawn 36 slots), then 3–5 free-roam legs (walk 8.5 pt
  per 27-slot cycle, trot 10 pt / 18, run 24 pt / 22; cadence ramps 1.35↔1.0
  for acceleration so the paws stay locked to the ground), 1–2 hops with a
  real 0.5·900·t·(0.7−t) lift over the jump clip's air slots, eight activities,
  a zigzag return home (|dy| ≤ 0.5|dx|) and a phase-aligned lounge tail whose
  slot 1799 equals slot 0 (seamless loop).  Tap hearts / stars / notes stay
  (18 FX PNGs from the bundle, one keyWindow host, 3 recognizers).  See the
  v7.0 section at the end.
- **Akamugi vector pet (v6.0)**: the overlay is now the Akamugi portrait
  clip from `art/Mugi` (PR #1), replayed into SpringBoard as 13 CAShapeLayer
  parts (shadow, tail, body, two paws, cream belly, two ears, head, cheeks,
  eyes, nose, mouth) under one root layer.  The portrait loop (tail wag, ear
  twitches, blinks, breathing) is carried by 18 CAKeyframeAnimations built
  from subsampled PR keyframes; the 60 s behaviour film moves the 64 pt
  container over the **whole screen** with no reserved bands, and taps on the
  desktop fire hearts / stars / notes rendered at runtime from the PR effects
  clips.  See the v6.0 section at the end.
- `demo/app/revealer_squircle.png` is the Mugi stand pose (256×256 PNG), so the
  upstream legacy bounce demo shows the same dog.
- **Mugi sprite-film pet (v5.0; 64 pt in v5.1; atlas + body track in v5.2)**: the Duo
  (x1 24A446) overlay is one transparent **64 pt** `UIWindow` (about one home-screen
  icon; the visible dog is ~53 pt) in SpringBoard's main window scene
  (`app.windows.firstObject.windowScene`), holding an empty container view.  Since
  v5.2 the container's layer **is** the film: `contents` is the sprite atlas
  (`mugi_film_atlas.png`, 8×6 cells of 192 px, built by `tools/gen_film_atlas.py`),
  and a discrete `CAKeyframeAnimation` on `contentsRect` picks one cell per 0.12 s
  film slot (501 keyframes, last = first, so the loop seams).  A second keyframe
  animation on the same layer animates `transform` with a quantised `CATransform3D`
  body track (9 squash/stretch levels × 3 lean levels, 27 shared NSValues reused
  across the 500 slots): hops stretch, landings squash, walking leans into the travel
  direction, scratching wobbles.  A third animates `position`.  All three share one
  60 s duration — one clock, so the 6-frame trot, the sin² bounce, sleepy breathing,
  the scratch wiggle, the body language and the travel can never drift apart or
  overlap.  The film is generated per install from a time seed
  following the original Mugi controller: a **shuffled 3×4 zone lap that visits all 12
  patrol zones exactly once** (both screen halves get equal time; the seed is retried
  until 44–56 % of the lap is in the left half), 13 idle clips (sit, listen, stretch,
  scratch, yawn, 5 s nap with breathing, sniff, butterfly, watch, happy, play, curious,
  snack) with three clipped stops per lap, a one-slot stand bridge after clips that end
  sitting, and a closing walk back to the start so the loop seams without a jump.  The
  patrol box keeps **12 pt to the left/right edges, 64 pt from the top** (status
  bar / island) **and 34 pt from the bottom** (home indicator), so the sprite never
  leaves the screen or slips under system chrome.  Sprites are 48 PNGs in the app
  bundle: 24 Mugi poses, 6 mirrored walk frames (right-facing) and 18 new FX-only frames
  (hearts / notes+star / sparkle) for the tap reactions.
- **Tap reactions**: three `UITapGestureRecognizer`s (1/2/3 fingers) on the visible
  SpringBoard windows (`cancelsTouchesInView` / `delays` off) call `startAnimating` on
  the three FX-only `UIImageView`s (6 frames, `repeatCount` 1).  They overlay the pet
  and never draw a second dog.  All recognizers are kept in one array associated with
  `UIApplication`, so 收走 is a short deterministic sequence.
- **Reveal order**: the three keyframe tracks (contentsRect film, body transform,
  position) and `setHidden:NO` go out in the same transaction, then one run-loop
  check-in.  An animation committed while the window is still hidden is dropped on
  this target (upstream device note), so nothing is added before the unhide.
- **B probe (v5.2)**: the same transaction also tries a `CAShapeLayer` built from raw
  C calls (`CGColorSpaceCreateDeviceRGB` → `CGColorCreate`, `CGPathCreateMutable` →
  `CGPathAddLines`, `setPath:` / `setFillColor:`) and flashes a small orange dot over
  the pet for ~1.5 s (opacity keyframes 1,1,0 + forwards fill).  Log line:
  `RC DUO PROBE b=shape=1 ...` or `b=shape=0 step=...`.  Seeing the dot means the
  vector (CAShapeLayer / Lottie-style) renderer is viable on this target; the pet
  itself never depends on the probe.
- **Hide**: find the tagged window(s) → `setHidden:YES` → walk the associated
  recognizer array (`view` + `removeGestureRecognizer:`) → clear the association,
  back-to-back with **no run-loop pause** (the v4/v5 `hide-checkin` 1 s slice is where
  the worker socket died on device in v5.0; v3 ran the same calls without it).
  `removeFromSuperview` / `setWindowScene:nil` are never called on a window (they
  crashed SpringBoard in v1.0).
- **Stale state**: the app persists the boot timestamp and SpringBoard PID on start; on
  foreground it clears a stale `pet.running` after a reboot/respring.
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

## v5.0 review: why the v4 pure-code pet never showed

Device logs from the v4 builds (`Documents/Demo.log`, 24A446 / iOS 27.0.1):

- v4.0 and v4.1 both died on `objc:orangeColor ... return=0x0` → `pet color creation
  failed`.  `+[UIColor orangeColor]` (and friends, at least `clearColor` back in v1.6)
  returns nil through this RemoteCall path whether the class/selector is resolved with
  the shared-cache slide or with in-SpringBoard `objc_getClass` / `sel_registerName`.
  Colour-driven drawing is a dead end here.
- v4.2 packed the colours with `NSKeyedArchiver` and the install logged
  `overlay=PASS mode=code-shiba ... setup_ms=8613` — and still nothing appeared.
  v4.2 also attached the window to `app.keyWindow.windowScene`; v2/v3 (and v5) use
  `app.windows.firstObject.windowScene`, which is the scene that has actually displayed
  the pet.
- v4.3 put the scene back and added a visibility log, but the pure-code tree still
  relied on colour-driven `UIView`s (nothing in any build that really showed — v1.6
  through v3.0 — ever drew from `backgroundColor`; they all drew through `UIImage` /
  `UIImageView`) and on CA animations added while the window was hidden with run-loop
  check-ins in between (dropped, per the upstream device note).
- v3.0 also had a visible bug the pure-code rewrite tried to solve: the walk loop and
  the pose timeline were two views switched by opacity keyframes, so the dog overlapped
  itself around action switches and taps.  The single film removes the second clock.

v5 therefore uses only primitives that have lit up on device: `imageWithContentsOfFile:`
from the app bundle, `UIImageView.animationImages` + `startAnimating`, a container
`CAKeyframeAnimation` `position`, tap recognizers whose action is the 0-arg
`startAnimating`, `firstObject.windowScene`, difftime-seeded `setWindowLevel:`, KVC
`frame`.  The 44-asset Mugi set is trimmed to the 48 sprites actually used
(`mugi_react_*`, `mugi_fx_*` and `mugi_blank` are gone).

## v5.1: icon-size pet, full-screen patrol, hide reliability

Device feedback on v5.0 (`Documents/Demo.log`, `Documents/worker.log`, 24A446):

- **Too big**: all Mugi sprites fill 82–92 % of their 256 px canvas, so the 136 pt
  container drew a ~112–120 pt dog (about twice a home-screen icon).  v5.1 drops the
  container to **64 pt** (visible dog ≈ 53 pt) and scales the idle lifts with it.
- **Off-screen / right-leaning**: the old patrol box had only a 2 pt margin (the body
  touched the edge on every idle lift) and the near-distance weighting plus a
  right-bottom start let seeds spend whole films on the right side; worse,
  `(uint32_t)(CFAbsoluteTimeGetCurrent() * 1000.0)` saturates on arm64, so every
  install replayed the same right-leaning film.  v5.1:
  - patrol box padded 12 pt left/right, 64 pt top (status bar / island), 34 pt bottom
    (home indicator), idle lifts sized to the 64 pt pet so nothing leaves the screen;
  - one shuffled zone lap visiting each of the 12 zones exactly once (no distance
    bias), three idle clips per lap, leg lengths scaled to fill all 500 slots and a
    closing leg back to the start for a seamless loop; the seed is retried until the
    lap spends 44–56 % of its time in the left half;
  - the seed now folds the millisecond clock through 64 bits so each install really
    gets its own film.
- **收走失败** (hide): the first stop attempt died with `queued TRO helper failed to
  return` (the queued worker handoff occasionally does not wake its helper), the retry
  died with `task_exc_guard restore ... worker write ... errno=32` — the localhost
  worker socket was closed mid-session right after the 1 s `hide-checkin` run-loop
  slice, so the guard word could not be restored (`reboot_required=1`).  v5.1:
  - the `hide-checkin` run-loop pause is gone (hide is the v3-style straight run of
    `setHidden:` → recogniser removal → assoc clear);
  - `RCDuoWorkerIOIsBroken()` — once a worker exchange fails at the transport level
    (EPIPE/garbled frame), every read/write/quiesce falls back to the in-process KRW
    carrier so the session can still restore the guard word, thread state and the
    exception reply instead of leaving SpringBoard armed;
  - the app retries the hide session once automatically when the first session fails
    (`[Stop] retrying once after a failed hide session`).

## v5.2: atlas film + CA body track + B probe; app identity refresh

- **Atlas film** — `mugi_film_atlas.png` (8×6 cells of 192 px = 64 pt at 3×) replaces
  the 30 per-pose `UIImage` loads and the 500-element `animationImages` array.  The
  container layer's `contents` is the atlas CGImage (`-[UIImage CGImage]` →
  `setContents:`), `contentsScale` 3, and a discrete `contentsRect` keyframe
  animation (48 shared cell NSValues, 501 adds) walks the film cells on the same CA
  clock as `position`.
- **Body language** — a `transform` keyframe animation with a quantised
  `CATransform3D` track (`{CATransform3D=16 doubles}` NSValue): 9 squash levels from
  the baked lift (sy 1→1.045, sx 1→0.97) × 3 leans (±0.035 rad on walk direction /
  scratch side) = 27 shared matrices over 501 slots.
- **B probe** — `RC DUO PROBE` (see above) tests CGColor/CGPath/CAShapeLayer directly.
- **App icon & UI** — the icon (`tools/gen_app_icon.py`) is now the Mugi stand pose on
  the cream→apricot gradient instead of the old Terminus `{R}` mark; CFBundleDisplayName
  is 麦麦; `ContentView` was rebuilt around a shared header card (avatar, name, version
  pill, status line), a 2×2 feature grid and one-tap primary actions, with the
  version read from `CFBundleShortVersionString`.
- **Versioning** — `MARKETING_VERSION` was stuck at 1.0; from v5.2 it tracks the
  release tag and moves +0.1 per build (5.2 / build 52 here, shown as `v5.2` in the
  app).

## v5.3: fix the v5.2 atlas heap overflow (SpringBoard crash)

v5.2 device log: setup died at `mugi-phase-atlas-run-loop` with
`code1=0x3fc5555555555555` (= double 1/6) and SpringBoard crashed.  Cause: the
48 atlas cell CGRects were built as 4 doubles each (32 bytes, 1536 bytes total)
but the target buffer was malloc'd 0x400 and the NSValue loop stepped 16 bytes —
a 512-byte heap overrun plus garbage cell rects.  v5.3 allocates 0x800 and
steps 32 bytes; nothing else in the film/body/probe setup changed.
`MARKETING_VERSION` 5.3 / build 53.

## v5.4: shorter RemoteCall setup; the real v5.3 crash surfaced in the full log

The v5.3 log attachment was truncated at ~1 MB in the middle of the body-array
loop; that was an attachment limit, not the crash point.  v5.4 shortened the
session (packed `+[NSArray arrayWithObjects:count:]` keyframe arrays, quiet
per-call quiesce trace, fewer/spaced pauses) so its full `Demo.log` fit: it
reached the layer setup and died at the first `setValue:forKey:@"contentsRect"`
(`code1=0xdac11a30`, `valid=0`).  v5.4 is therefore **broken on device** too,
for the latent bug fixed in v5.5 below.

## v5.5: fix the KVC key bug + stale-thread kernel panic guard

v5.4 device log (`Documents/Demo.log`, 24A446, build 54) shows the complete
setup through the film/position/body keyframe arrays and all three
`CAKeyframeAnimation`s.  The first failing call is the container layer's
`setValue:forKey:@"contentsRect"`:

- `RCDuoMugiSetLayerRect` / `RCDuoMugiSetLayerPoint` received a **table offset**
  (`offsetContentsRect`, etc.) and passed `setup->buffer + keyOffset` — a raw
  C string in the target heap — as the `key` argument of KVC, instead of the
  `NSString *` created earlier (`keyContentsRect`).  KVC sent Objective-C
  messages to a fake object; the target faulted (`EXC_BAD_ACCESS`,
  `code1=0xdac11a30`, a pointer-auth/faulting-instruction address) and
  SpringBoard did not come back from the state reply (no repeated exception
  within 750 ms).  v5.3 had the same latent bug; its log just never reached
  this call before truncation.
- After the target died, the app's cleanup did a KRW bulk read of the cached
  `targetThread + 0x428` (`thread_ro`).  SpringBoard's main-thread allocation
  had been freed/reallocated with a new iOS 27 MTE tag, so the kernel's
  `host_statistics64` copyout hit:
  `Kernel tag check fault (expected tagged address: 0xf2fffe1d35551480)` at
  `pc 0xfffffe004228b4b8` (`memcpy` inside `host_statistics64`) and the device
  rebooted.  The panic stack confirms the KRW read path
  (`BulkHostStatisticsFill -> bulkReadAtAddress -> krw_kreadbuf`) on the Demo
  worker thread while the RC thread waited in `RCClearInstalledExceptionActions`.

v5.5 changes:
- **KVC keys fixed** — `RCDuoMugiSetLayerRect/Point` take the real `NSString *`
  key objects (`keyContentsRect`, `keyBounds`, `keyPosition`); the probe dot
  layer gets the same fix.
- **B probe disabled for this build** — `RCDuoMugiProbeShapeLayer` logs
  `RC DUO PROBE b=shape=0 step=disabled` and returns before any untested
  `CAShapeLayer` / `CGColor` / `CGPath` calls.  The code remains for a later
  build once the film is stable on device.
- **Stale-thread guard (belt and braces)** — the session snapshots
  SpringBoard's `proc_pidinfo` identity at start; before the guard/restore
  read, before the post-restore action clear, and before every cleanup
  target-memory step, it verifies the same SpringBoard process is still alive
  (`proc_pidinfo` or `kill(pid, 0)`).  If the target died/restarted, cleanup
  skips the cached thread/task kernel accesses (`RC DUO CLEANUP target_gone=1
  stale_kernel_access_skipped=1`) instead of triggering an MTE tag-check
  panic.  The KVC fix removes the fault that started this path.
- **Keyframe array layout** — film/body arrays stay packed with
  `arrayWithObjects:count:`; the position array returns to the proven
  `NSMutableArray addObject:` loop (each NSValue retained before the
  `mugi-phase-path` slices).  Key strings, `CAKeyframeAnimation`s and the
  keyframe arrays are retained across the run-loop slices via
  `RCDuoMugiRetain`.
- Version 5.5 / build 55.

## v5.6: re-enable the B probe (vector / Lottie-style route feasibility)

v5.5 removed the only known fault in the vector probe path (the KVC keys for
`bounds`/`position` were raw C strings); with the sprite film now verified on
device, v5.6 turns `RCDUO_MUGI_ENABLE_B_PROBE` back on so the first transaction
also creates the `CAShapeLayer` orange dot (`CGColorSpaceCreateDeviceRGB` →
`CGColorCreate`, `CGPathCreateMutable` → `CGPathAddLines(24 points)`,
`setPath:`/`setFillColor:`, an opacity keyframe `1,1,0` over 3 s with
`forwards` fill, then `addSublayer:`), all in the same hidden
window transaction as the film.

- On success, `Demo.log` contains
  `RC DUO PROBE b=shape=1 path=1 color=1 layer=0x... dot=1 size=22 pos=32,-9 duration=3`
  and a small orange dot appears above the pet for ~1.5 s.  That confirms the
  CAShapeLayer/CGColor/CGPath (Lottie-style) vector channel works on this
  target — the prerequisite for moving the pet's limbs/outline into vector
  shape layers in a later build.
- On any missing symbol or step failure it logs
  `RC DUO PROBE b=shape=0 step=<symbols|malloc|write|colorspace|color|path|lines|layer|opacity>`
  and the pet itself continues untouched (the probe is non-fatal).
- The pet still renders through the proven atlas film + transform + position
  tracks; nothing about the film changes.
- Version 5.6 / build 56.

## Use

Build the `Demo` target unsigned, then sign it with your own tool (SideStore, Feather,
AltStore, Sideloadly, …):

```sh
xcodebuild -project demo/Demo.xcodeproj -target Demo -configuration Release \
  -sdk iphoneos CODE_SIGNING_ALLOWED=NO build
```

or grab the unsigned IPA from the GitHub Actions artifact / release of this repo.

1. Open the app, tap **放麦麦出去**.  The numbered step list shows the current
   stage in real time and ticks each step off as it completes.
2. When the state reaches `done`, Mugi starts walking/idling on SpringBoard and the app can be left or killed.
3. Tap **收走麦麦** to hide the pet window (setHidden:YES) and remove its tap
   recognizers; the 5-step list shows the stop session progress.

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
  matching the 24A446 kernel layout now derived dynamically by upstream `kaslr/kernel_layout`.
- Installed in the app bundle as `kernelcache.iphone19,2-24A446`, which
  `bundledKernelcachePath` resolves before any network path, so `krw_init`
  skips the download and goes straight to the KASLR disclosure step.

## v5.7: stop session reuses the held exception handler (no second TRO dance)

v5.6 device log (24A446) confirmed the probe: `RC DUO PROBE b=shape=1 path=1
color=1 layer=0x0600007bf7b31f20 dot=1 size=22 pos=32,-9 duration=3` and
`overlay=PASS mode=mugi-film ... slots=500 atlas=1 body=1 setup_ms=11315`.
The stop tap then hit a different failure: the hide session started a fresh
TRO dance and the device died with a watchdog timeout (panic log: `watchdog
timeout: no checkins from watchdogd in 94 seconds`, kernel_task thread 631).

The stackshot showed the deadlock cycle the stop dance created:
- Demo's TRO helper (`RCDuoHelperExitTrampoline`) and PerfPowerServices'
  `com.apple.powerlog.workqueue.PLCoalitionAgent` thread were both blocked on
  the same kernel mutex owned by Demo's wake thread (the dummy thread's
  forged kernel mutex, owner ctid = wake thread).  PerfPowerServices walks
  Demo's threads while the mutex is forged.
- Demo's worker I/O thread (inside the queued TRO script) was blocked in
  `krw_kread_bulk_session_begin -> KRWContext(ANEWrite) write64MaxAtAddress ->
  -[KRWTransport loadModelData:operation:error:]` waiting on the same
  PerfPowerServices thread's power/ANE lock; the controller thread waited in
  `RCDuoWorkerIOTROFinish` while the wake thread spun in `RCDuoMutexWakeThread`
  and watchdogd starved for 94 s.
So repeating the TRO dance for the stop session is the hazard; it is not an
overlay-setup or probe problem.

v5.7 keeps the exception action + receive port installed after a successful
overlay session and reuses them for the stop session:
- **Held handler** — the overlay session skips the pre-reply/post-restore
  action clears and records the live `thread_ro->exc_actions` pointer plus
  pid/task/thread (`RC DUO HANDLER held=1 ...`).  The stop session verifies
  the same SpringBoard pid/task/thread, the action array pointer and a nonzero
  EXC_GUARD slot (`RC DUO HANDLER held_action=... guard_slot=... reuse=1
  skipping_tro=1`).
- **Direct stop trigger** — when the held handler is valid the stop session
  skips `thread_create`/the dummy thread/the TRO helper entirely: it writes
  the monotonic mach_exc info/code words, the task guard word and AST_GUARD
  through the worker (`RC DUO INJECT ... armed=held-port`), receives the
  guard exception on the held port, restores the two mach_exc words and
  drains the carrier (`held-port-guard-restore`), then runs the existing hide
  dispatch (`RC DUO HIDE ... found=1 hidden=1 gestures_removed=24`).
- After the stop restore is verified, all held action slots are cleared and
  the held state is released (`RC DUO HANDLER released=1`).  If the held
  handler is not valid (app relaunched, target changed, slot cleared), the
  old TRO-dance path remains as fallback.
- Version 5.7 / build 57.

## v5.8: vector Mugi (Lottie-style CAShapeLayer pet) — first vector pass

With the probe validated and the stop session moved to the held-port path
(v5.7), the pet itself moves to vector shape layers:
- **8 CAShapeLayer parts** in the 64 pt container: tail (round-capped curled
  stroke, anchor at its base), body ellipse, head ellipse + two ear triangles,
  cream belly/muzzle/paws/brow dots, pink inner ears/cheeks, dark eyes, dark
  nose and a two-stroke mouth.  Every part is a sampled point list pushed into
  the existing 0x2000 target buffer and added with `CGPathAddLines` (the
  function proven by the probe); subpaths are merged with `CGPathAddPath` so
  multi-shape layers stay separate.  Colors come from
  `CGColorSpaceCreateDeviceRGB` + `CGColorCreate` (orange, cream, pink, dark,
  clear).
- **Animations**: the vector layers ride the existing 60 s position track and
  27-matrix body track on the container layer.  In addition the tail wags via
  a `transform.rotation` CAKeyframeAnimation around its base anchor
  (`-0.16 → 0.0 → 0.18 → 0.0 → -0.16`, 1.2 s repeat) and the eyes blink via an
  opacity keyframe (`1,1,0,1,1` with keyTimes `0/0.90/0.94/0.96/1`, 5 s
  repeat).  Both animations are added in the same reveal transaction as the
  unhide.
- **Fallback**: if any vector step fails the builder logs
  `RC DUO VECTOR b=shape=0 step=<symbols|colorspace|colors|tail|body|head|cream|pink|eyes|nose|mouth|tail-animation|blink-animation|add-sublayers>`
  before adding any sublayer, and the setup falls back to the proven sprite
  film (`atlas=1 vector=0`).  Success logs
  `RC DUO VECTOR b=shape=1 layers=8 tail=1 blink=1` and the PASS line becomes
  `overlay=PASS mode=mugi-vector ... atlas=0 body=1 vector=1`.
- Version 5.8 / build 58.

## v5.9: fix hide window scan cap, remove all PNG assets, vector life pass

- **收走修复**：v5.8 hide log showed `RC DUO HIDE ... found=0 hidden=0` even
  though `hide_overlay=1` and the dog stayed on screen.  SpringBoard had 26
  windows and the pet window is appended at the end; both the hide scan and
  the setup scans clamped at 24, so the tagged window was never examined.
  All window scans now clamp at 64 (and the gesture-host scan is gone with
  the old image FX).
- **All old images deleted**: the 48 sprite PNGs, the 8x6 film atlas and
  `revealer_squircle.png` are removed from `demo/app` and from the Xcode
  project; `UIImage`, `UIImageView`, `imageWithContentsOfFile:`, the film
  atlas/`contentsRect` path, the old probe and the image-based tap FX views
  are removed from `duo_milestone.m`.  The app badge in `content_view.swift`
  uses the vector SF Symbol `dog.fill` instead of `mugi_stand.png`.  The
  overlay is now vector-only (no film fallback).
- **Vector life pass**: the rig is 13 CAShapeLayer parts — tail, ground
  shadow, body, head + outer ears, cream belly/muzzle/brows, pink cheeks,
  left/right inner ears, eyes, nose, mouth, left/right paws.  On top of the
  existing 60 s position and 27-matrix body tracks, the rig animates: tail
  wag (`transform.rotation`), eye blink (`opacity` keyTimes), two inner-ear
  twitches and two alternating paw steps (`transform.rotation` around each
  paw's top anchor).  Success log:
  `RC DUO VECTOR b=shape=1 layers=13 tail=1 blink=1 ears=2 paws=2`;
  overlay PASS log is `overlay=PASS mode=mugi-vector ... slots=500 body=1
  vector=1 setup_ms=...`; hide log is
  `RC DUO HIDE window=0x... found=1 hidden=1`.
- Tap interactions will return as vector reactions in the next design pass.
- Version 5.9 / build 59.

## v6.0: Akamugi vector portrait, full-screen roam, tap reactions

- **PR #1 assets adopted**: `demo/app/MugiVector/MugiVector.h` and
  `MugiVectorData.h` are now in the repo.  `duo_milestone.m` includes the
  header-only vector library and replays the light `MGVPortrait` clip
  (240 frames @ 30 fps, 27 nodes, 13 shape layers, 14 joints) through the
  existing RemoteCall layer builder.  Full PR clips (`sit` 109 shapes,
  `walk` 119 shapes, …) remain host-only; the portrait clip is the one small
  enough for the target call budget.
- **Portrait rig**: 13 `CAShapeLayer`s + 1 root `CALayer`, 12 cached
  `CGColorCreate` colors, sampled polylines via `CGPathAddLines` +
  `CGPathAddPath` (546 points, 23 subpaths).  Joint tracks become 18
  `CAKeyframeAnimation`s added in the reveal transaction: 10 `transform`
  keyframe animations (tail 17 samples, ears 13, body/cream/head/cheeks/nose/
  mouth 7, eyes 41) and 8 `position` path animations (CGPath through the
  sampled joint positions).  Identity model transforms and `(0,0)` positions
  are skipped.  Setup log: `RC DUO AKAMUGI b=portrait layers=14 anims=18`.
- **Full-screen roam**: the old 12 pt side margins, 64 pt top inset, 34 pt
  bottom inset and the 44–56 % left/right lap retry are gone.  The film
  bounds are `minX = minY = 32`, `maxX = W - 32`, `maxY = H - 32` (the 64 pt
  container always stays fully inside the screen); the shuffled 3×4 zone
  lap, three idle stops, hello clip, bounce/lean body track and 60 s loop
  remain.  The position/body tracks are sampled every second 0.12 s slot and
  the 251 move NSValues are packed into one `+[NSArray arrayWithObjects:
  count:]` call instead of 251 `addObject:` calls.
- **Tap interaction**: the PR `hearts` / `stars` / `notes` clips are rendered
  in the app process with CoreGraphics at runtime (64 px, 6 frames each, no
  PNG assets on disk), written to SpringBoard as `NSData`/`UIImage` and set
  as `animationImages` on three `UIImageView`s inside the pet container.
  Three `UITapGestureRecognizer`s (1/2/3 fingers → hearts/stars/notes) are
  attached to SpringBoard's key/first window and call `startAnimating`
  (`cancelsTouchesInView` / `delays` off).  Recognizers are retained in an
  array associated with `UIApplication`; 收走 removes them before hiding the
  window (`gestures_removed=` in the HIDE log).  FX log:
  `RC DUO FX b=shape=1 kinds=3 frames=6`; tap log: `RC DUO TAP hosts=…
  recognizers=…`.
- **Overlay PASS line**: `overlay=PASS mode=mugi-vector … body=1 vector=1
  akamugi=1 fx=1 setup_ms=…`.
- Version 6.0 / build 60.

## v6.1: fix portrait builder failing at the root art layer

- **Bug in v6.0**: the skip-if-identity / skip-if-zero conditions in
  `RCDuoAkamugiMakeShapeLayer` and `RCDuoAkamugiMakePlainLayer` were written as
  positive OR terms inside the failure `if (...) return NO;` chain.  Setting
  the root art layer's position succeeded, the expression evaluated to true,
  and the builder returned `NO` before setting the transform or adding the
  layer.  On device the setup log stopped at `RC DUO AKAMUGI b=0 step=art`
  (no `akamugi-xf-bytes`, no `addSublayer:`), and the overlay failed.
- **Fix**: the conditions now express failure explicitly:
  `((posX != 0 || posY != 0) && !RCDuoMugiSetLayerPoint(...))` and
  `(!RCDuoAkamugiTransformIsIdentity(transform) && !RCDuoAkamugiSetTransform(...))`.
  The root art layer now gets its scale 0.95 transform and is added to the
  container; all 13 shape layers, 18 animations, 3 FX image views and the tap
  recognizers can build.
- Version 6.1 / build 61.

## v7.0: Akamugi film — PR #1 head art, 30 fps atlas, physics-baked 60 s life

- **PR #1 head re-synced**: `demo/app/MugiVector/MugiVector.h` (11,118 B) and
  `MugiVectorData.h` (645,934 B) are now the exact PR head `3f5bed97` bytes
  (the v6.1 copies were an older snapshot: 29 clips, no `MGVRun`, max 151
  nodes).  The head adds `MGVRun` (22 f), `MGVComicPanels` / `MGVComicFrames
  = 1183`, drops `MGVMaxNodes` to 128 and redraws the clips (walk 128 nodes /
  93 brushes / 1027 points, lounge 300 f, sit 210, drowsy 195, sleep 240,
  snack 150).  The stale local copies are gone; `duo_milestone.m` no longer
  includes `MugiVector.h`.
- **Atlas** `demo/app/akamugi_film.png`: 16×10 cells of 192 px (64 pt @3×),
  3072×1920, 2,406,985 B, sha256 `0dc2e52f…42b1de`; 133 used cells (0..132)
  from the fixed cell table in `tools/akamugi_cells.json` + 27 spare
  transparent cells.  Rendered on Linux by `tools/akamugi_render.py` +
  `tools/akamugi_frames.c` (C dumper that samples the PR tracks, composes the
  parent chain and emits SVG; cairosvg rasterises 192 px; PIL pastes the
  grid).  Ink bbox in 64-pt space (4.33, 1.67)→(62.33, 59.67), no clipping.
  `tools/akamugi_atlas_report.json` records sha / bytes / bbox.  The 18 tap
  FX frames are 64 px PNGs `akamugi_fx_{hearts,stars,notes}_{0..5}.png`
  sampled mid-phase (PR frame 0 of each effects clip is fully transparent).
- **Film** `demo/app/remotecall/akamugi_film.h` (header-only, host-side, no
  UIKit): `AkamugiFilmBuild(seed, W, H, slots, stats)` fills 1800 slots at
  dt = 1/30 s.  Storyboard: slots 0–89 lounge, 90–177 run (4 strides, host
  moves `dir·96 pt` along x at the run cadence), 178–252 sit, 253–324 snack,
  325–384 drowsy, 385–504 sleep, 505–540 yawn, roam from 541, tail lounge
  phase-aligned so slot 1799 == slot 0 (cell 103, flip 0, home xy).
  Locomotion: walk 8.5 pt / 27-slot cycle, trot 10 pt / 18, run 24 pt / 22;
  cadence multiplier ramps 1.35→1.0 (12 slots) and back for accel/decel so
  the ground speed always equals stride × cadence (no paw slide); a 6-slot
  stand beat precedes every flip.  Hops use the jump clip's air slots 9..29
  (`lift = 0.5·900·t·(0.7−t)`, max ≈55 pt, base y ≥ 92).  Activities: sit
  75 / sniff 48 / scratch 36 / lounge 96 / drowsy 60 / sleep 150 / bow 36 /
  yawn 36 / stand 24 slots.  Roam targets stay in `[36, W−36] × [0.30H,
  0.70H]`, |dy| ≤ 0.5|dx|, 60–260 pt; return-home uses a zigzag waypoint
  router under the same slope rule; the whole plan is seed-driven (clock
  folded like v6.0) and has a deterministic fallback so every seed closes.
  `tools/akamugi_check.c` (run in CI) asserts bounds, seam, gait lock,
  jump curve, coverage and a 527-seed × 3-size scan: 0 failures, 16,333 gait
  lock samples in the 6-seed suite.
- **SpringBoard build** (v7 `RCDuoRunOverlay`, prefix `RCDuoFilm*`):
  one 64 pt container; layer `contents` = atlas CGImage, `contentsScale` 3;
  three CAKeyframeAnimations added with `setHidden:NO` in one transaction:
  • `contentsRect` — `calculationMode = discrete`, 1800 pointers referencing
  133 shared cell NSValues (one 14,400 B write + `arrayWithObjects:count:`);
  • `position` — CAKeyframeAnimation `path`, 901 CGPoint = `slots[2k]` for
  k = 0..899 plus `slots[0]` (14,416 B write + `CGPathCreateMutable` +
  `CGPathAddLines`);  • `transform.scale.x` — discrete mirror, shared
  ±1 NSNumber values, keyTimes at every flip (`0 … 1.0`, keyCount ==
  valueCount).  Two extra 0.25 s run-loop pauses (`mugi-phase-film`,
  `mugi-phase-move`) keep the long sequence from blocking SpringBoard's main
  thread; array buffer raised 0x2000 → 0x5000.  Removed: the v5 500-slot
  film / body matrix and the whole v6 portrait vector builder plus its
  in-app FX PNG renderer.
- **FX**: 3 UIImageViews loaded from the 18 bundle PNGs
  (`imageWithContentsOfFile:` — 18 calls instead of v6.0's byte push which
  cost ~100 RemoteCall spills per 8 KB frame);
  durations 0.90 / 0.84 / 1.02 s, repeatCount 1; one recognizer host
  (keyWindow, fallback firstWindow) with 1/2/3-finger recognizers → 3
  recognizers instead of 6.
- **Logs**: `RC DUO AKAMUGI b=film cells=133 slots=1800 fps=30 flips=%d
  hops=%d`, `RC DUO FX b=shape=1 kinds=3 frames=6`, `RC DUO TAP hosts=1
  recognizers=3`, PASS `RC DUO CALL overlay=PASS mode=akamugi-film
  window=… pose=… slots=1800 cells=133 film=1 akamugi=1 fx=1 setup_ms=…`;
  failures `RC DUO AKAMUGI b=0 step=<slots|build|tracks|image|atlas|cgimage>`.
  Budget estimate ≈ 880–900 RemoteCall dispatches (80 B/spill), same class
  as v5.7's proven ~900 / 11.3 s.
- **Tests / CI**: `demo/tests/audit_static.py` rewritten for v7 (19 PNG
  resources in the pbxproj, atlas 3072×1920, FX 18 × 64×64, cells json,
  film log strings, no `RCDuoAkamugi`/`MGV*`/old film symbols, versions);
  both workflows run `tools/akamugi_check.c`; the m15 workflow also runs a
  non-blocking macOS CA replay check (`tools/akamugi_ca_check.m`).  Version
  7.0 / build 70.

## v7.1: whole-screen roam, one action per stop, stand bridges, mid-leg hops, multi-host taps

Device log from v7.0 (`overlay=PASS … slots=1800 … setup_ms=8133`, `RC DUO TAP
hosts=1 recognizers=3`) showed a healthy install but four behaviour faults:
the roam targets stayed inside `y∈[0.30H,0.70H]` with a `|dy| ≤ 0.5|dx|` slope
rule and a 4-segment zigzag router (measured y span 56–133 pt = 7–16 % of the
840 pt walkable height); the 18 s six-panel chain put five clips (sit → snack
→ drowsy → sleep → yawn → stand) on one spot and roam stops stacked jump +
activity + stand (up to 7 clips at one coordinate); every clip cut was a hard
cut; and the single-keyWindow recognizer host never received SpringBoard's
touches.

- **Whole-screen 2D roam** (`akamugi_film.h`): targets are drawn from the full
  `[36, W−36] × [36, H−36]` inset screen (3×4 shuffled zone bag), 80–480 pt
  away, no slope rule, no zigzag — the dog walks a straight line to the target
  (heading by the sign of dx; near-vertical legs keep the heading). Home is
  only the opening/closing anchor. Film length 60 s → **90 s (2700 slots)**.
  Coverage assertions: x span ≥ 80 % and y span ≥ 70 % of the walkable area,
  ≥4 of the six 3×2 zones visited (527-seed scan: min 0.851 / 0.777, zones ≥4).
- **One action per stop**: the fixed six-panel replay is gone. The 90 s film
  is: 0–89 lounge at home → stand bridge 4 → 5–8 straight roam legs; each stop
  = one activity block from {sit 75, sniff 60, scratch 42, lounge 90, snack 72,
  bow 36, sleep = drowsy 45 + sleep 90 + yawn 36}, flanked by ≥3 stand slots
  (the stand now advances through its 4 frames with a global bridge phase),
  a 6-slot stand beat for turns, no adjacent repeats, same-activity cooldown
  ≥ 750 slots, sleep/snack at most once, stops ≥ 60 pt apart → return home →
  flip back to 0 → lounge tail phase-aligned so slot 2699 == slot 0.
- **Mid-leg hops**: the 36-slot jump now sits inside a leg (leg ≥ 90 slots,
  hop start y ≥ 92): x/y keep advancing at the leg's gait speed while slots
  9..29 add `lift = 0.5·900·t·(0.7−t)`; 1–2 hops per film (527-seed scan:
  179–188 one-hop, 339–355 two-hop). No jump at rest stops any more.
- **Transitions**: every non-walk switch goes through the stand bridge
  (4 slots at stops, 6 at turns, opening walk→stand→legs, closing
  legs→stand→lounge). Checked in `tools/akamugi_check.c` (block flanking stand
  slots ≥3, flip only on stand or the first slot of a leg, block distance
  60 pt, cooldown, coverage, gait lock 33,416 samples, 527 seeds × 3 sizes
  fail=0, max non-jump step 1.091 pt, max jump-air step 11.1 pt).
- **Multi-host taps** (`duo_milestone.m`): the v5.7 host walk is back —
  every non-hidden, non-pet SpringBoard window (≤8 hosts deduped, counts
  scanned up to 64) gets the three 1/2/3-finger recognizers targeting the FX
  views (≤24 recognizers in one UIApplication-associated array). Log
  `RC DUO TAP hosts=… recognizers=…`; 收走 removes them all via the existing
  hide path (`gestures_removed` = 3 × hosts). The 0.90/0.84/1.02 s FX
  UIImageViews are unchanged.
- **Budget**: `arrayBuffer` 0x5000 → **0x7000** (2700 pointers = 21,600 B;
  1351 path points = 21,616 B); film duration text 90.0; film log
  `RC DUO AKAMUGI b=film cells=133 slots=2700 fps=30 flips=%d hops=%d`.
  Estimated ≈1,200 RemoteCall dispatches (v7.0 measured 8.13 s at ≈860);
  expected setup ≈10.5–11 s. If a device run lands above 12 s, drop to
  60 s again (−180 calls) or cap hosts at 6 (−42 calls).
- Version 7.1 / build 71.

## v7.2: rebuilt walk / trot / run gaits + reaction-sticker taps (random preset per install)

Device feedback on v7.1: the slow walk and the run looked awkward; taps should
change the dog's action, not only show hearts — several preset actions, chosen
at random, with proper transitions.

- **Gait rebuild in the art source** (`art/Mugi/` is now in the repo from PR #1
  head; `node art/Mugi/export.mjs` regenerates `MugiVectorData.h`);
  `tools/akamugi_gait_check.mjs` guards the result.  The old `legs()` IK ran
  out of reach (near-side hips sit 75 of 79 units above the sole, so ±17–20
  unit steps clamped and the dog shuffled); the walk used a diagonal footfall
  order; the run used the rigid `dash` leap drawing.  Now:
  - `walk` 16 f (0.533 s), reach 24 → 12 pt stride, **lateral-sequence** 4-beat
    footfalls (hind 0, fore .25, hindFar .5, foreFar .75), stance .62, lift 12,
    body drop 9 + bob 1.6 (2/cycle) + pitch ±1.2°;
  - `trot` 12 f (0.4 s), reach 28 → 14 pt, diagonal pairs (hind 0, hindFar .5,
    fore .5, foreFar 0), stance .46, lift 16, drop 10, bob 3.0, pitch ±2°;
  - `run` 12 f (0.4 s), reach 32 → 16 pt, **rotary gallop** on the standing rig
    (hind 0, hindFar .12, foreFar .42, fore .56), stance .30 (≈14 % flight),
    lift 22, drop 14, bob 4.2 (1/cycle), pitch ±3.5°, tail lifted, tongue out.
  Speeds 22.5 / 35 / 40 pt/s.  Every frame/leg: IK distance ≤ 77.86 units
  (limit 78.7, no clamp), stance foot x-speed error 0.00000, cycle closes.
  `films.dash` and the `dash` rig branch are gone (`dash.mjs` keeps `eager`/
  `plume`); `MGVComicFrames` 1183 → 1143; clip enum and names unchanged.
- **Atlas**: 16×10, 106 used cells (walk 0–15, trot 16–27, run 28–39, jump
  40–51, sit 52–59, stand 60–63, sniff 64–71, scratch 72–75, lounge 76–83,
  drowsy 84–87, sleep 88–91, snack 92–97, bow 98–101, yawn 102–105; 54 spare);
  1,802,810 B, sha256 `55353309…5797f92`; ink bbox (3.33, 1.67)→(62.67, 59.67).
  `tools/akamugi_render.py` no longer renders the old FX frames.
- **Sim** (`akamugi_film.h`): new cell bases + `AKA_CELLS_USED 106`; gait
  cycles 16/12/12 slots with strides 12/14/16 pt; distance thresholds
  < 150 walk / 150–320 trot / > 320 run; cadence ramp stays in 1.0–1.35 (never
  faster than nominal).  90 s / 2700 slots, one action per stop, stand
  bridges, mid-leg hops, seam and coverage assertions unchanged.  Check:
  527 seeds × 3 sizes fail = 0; gait-lock samples 27,417 (walk 1,573 / trot
  9,955 / run 15,889); max non-jump step 1.333 pt.
- **Reaction stickers replace hearts / stars / notes**: 6 presets in fixed
  order `sit, wave, beg, tilt, scratch, belly`; each is 14 frames (192 px,
  12 fps = 1.1667 s): pop-in 2 → 8 action frames → pop-out 2 → 2 transparent
  frames.  Every frame is an opaque cream card (#FFF3DC, 1.6 pt #522610 rim,
  r = 5 pt) covering the whole ink box with the action drawing at 0.82 scale,
  so it hides the film dog underneath.  `tools/akamugi_react.py` renders all
  84 PNGs (`akamugi_react_<name>_<f>.png`) from the PR data (idempotent,
  `--check`); `tools/akamugi_react.json` records frames/sha.  At install the
  host folds the clock seed into an LCG + Fisher–Yates, picks 3 distinct
  presets and assigns them to 1 / 2 / 3 fingers (`RC DUO REACT b=files=1
  presets=6 pick=a,b,c frames=14`).  The 3 UIImageViews sit in the container
  (they ride with the dog and mirror with it); the multi-host tap recognizers
  call `startAnimating` exactly as before.  The old 18 FX PNGs, their paths
  and the `RC DUO FX` log line are gone; film log is now `cells=106 slots=2700
  fps=30`; PASS prints `cells=106`.
- **Build**: pbxproj drops the 18 FX entries and adds 84 `akamugi_react_*`
  (85 PNG resources including the atlas); audit + both workflows assert
  `cells=106`, `RC DUO REACT b=files=1 presets=6`, 84 react PNGs, 0 FX PNGs,
  7.2 / 72; `content_view` fallback 7.2/72 and feature copy updated.
  Budget estimate ≈ 1,250–1,290 RemoteCall dispatches.
- Note: one-shot install has no runtime callback, so the preset is random per
  install (and per finger), not per tap; the sticker auto-clears after its
  reel (trailing transparent frames) and the film continues underneath.
- Version 7.2 / build 72.

## v7.3: takeover TRO dance hardened — hide the dummy thread from thread walkers

Device report after 7.2: the setup session wedged at the takeover step and the
device rebooted.  `Demo.log` ended at `RC DUO IO phase=owner-store state=done
mode=queued-worker`; `worker.log` ended at `WORKER TRO seq=889 start=received`
(no `signature=PASS`); the panic log is `watchdog timeout: no checkins from
watchdogd in 91 seconds`.  This is the same deadlock class the v5.7 notes
described for the stop-session TRO dance, now hit by the setup dance:

- the dance forges the dummy thread's `thread_mutex` (owner = the wake
  thread's ctid) while the helper parks on `thread_lock(dummy)`;
- PerfPowerServices' `PLCoalitionAgent` walks the app's listed threads
  (`task_threads` / `thread_info` locks every thread) and blocks on that
  forged mutex; while blocked it can hold the power/ANE lock the worker's ANE
  model loads need → worker stalls inside `krw_kread_bulk_session_begin` /
  exact writes, controller waits in `RCDuoWorkerIOTROFinish`, watchdogd
  starves → panic.  7.2 had no setup-path changes; the race is in the
  long-standing TRO dance and the earlier runs simply won it.

Fix (`duo_milestone.m`, inside `RCSetExceptionPortWithTRODance`):
- **`RCDuoTRODummyUnlink`** — before the owner store, take the dummy thread
  off `selfTask`'s thread list so `task_threads` / `thread_info` walkers never
  see it during the forged window.  Strict validation first: `prev` must be a
  kernel back-pointer slot that currently holds the dummy (LIST-style
  `thread_task_threads` next + `+8` back-pointer), `next` must be 0 or a
  thread whose back-pointer returns to the dummy; circular sentinels or any
  mismatch leave the thread linked (log `RC DUO TRO dummy-unlink skipped=1`)
  and the dance behaves as before.  Logs `RC DUO TRO dummy-unlink prev=…
  next=… head=…`.
- **`RCDuoTRODummyRelink`** — after the forge is gone (worker path: after the
  wake and helper exit; direct path: after the mutex release), verify the slot
  still points where the unlink left it, then restore `prev->next = dummy`
  and `next->prev = &dummy->next`.  Logs `RC DUO TRO dummy-relink …` /
  `failed=1`; a failure after the helper resumed skips the relink instead of
  re-exposing a forged mutex (`dummy-relink skipped=1`).
- No other behaviour change in 7.3 (art, film, reactions, pbxproj resources
  are 7.2's).  Residual race: a walk that already snapshotted the dummy
  before the unlink could still lock it, but that snapshot-to-lock span is
  milliseconds instead of the multi-second forged window.
- Version 7.3 / build 73.

## v7.4: make the takeover dummy-unlink actually engage (XNU queue_head_t layout)

v7.3 device logs: setup and hide both passed (TRO seq=950 completed, overlay
`setup_ms=7511`, `RC DUO REACT pick=1,3,5`, `RC DUO TAP hosts=8 recognizers=24`,
hide `reuse=1 skipping_tro=1`, `gestures_removed=24`), but the log shows
`RC DUO TRO dummy-unlink skipped=1` — the guard never engaged, so that run
was still the old unprotected dance and only got lucky.

Cause: v7.3 validated a LIST-style layout (back-pointer slots).  XNU's
`task->threads` is a circular `queue_head_t`: each thread's
`thread_task_threads` next (+0x418) / prev (+8) hold **thread pointers**, the
sentinel is the queue head itself (`task + task_threads`; its next at +0,
its prev at +8), and a middle node's prev is the previous thread, not a slot
address.  So `*(prev)` read a thread struct instead of the dummy and the
validation always bailed out.

- `RCDuoTRODummyUnlink` now resolves the two link slots for the queue layout:
  `prev->next` is `listHead` when prev is the head else `prev + 0x418`;
  `next->prev` is `listHead + 8` when next is the head else
  `next + 0x420`.  Both slots must currently point at the dummy (tag-masked
  compare, `RCDuoTROSameNode`) before anything is written; then
  `prev->next = rawNext`, `next->prev = rawPrev`.  Skip log now carries the
  raw `prev/next/head` values (`dummy-unlink skipped=1 prev=… next=… head=…`).
- `RCDuoTRODummyRelink(dummy, RCDuoTROHiddenLinks)` checks that both slots
  still hold the values the unlink left (`slotA/expectA`, `slotB/expectB`)
  and writes the dummy back into both; otherwise leaves the list untouched
  (`dummy-relink failed=1`).
- Offline circular-queue simulation covers head/middle/tail unlink → walk →
  relink with backlink integrity; helper syntax + block syntax + audit pass.
- Version 7.4 / build 74.

## v7.5: reinsert the dummy at the queue head with direct krw (fix v7.4 relink tag fault)

v7.4 device run: the `dummy-unlink` **engaged** (`slotA=0xf4fffe29de8a7c28
slotB=0xfcfffe29de4cdc70 prev=0xf4fffe29de8a7810 next=0xfcfffe29de4cd850
head=0xfdfffe230c95ceb8`), the worker TRO completed (seq 733: `signature=PASS`
→ retarget → handoff → phase 7/8/9 frames), `ARM method=queued-worker-tro
script_pass=1`, `mutex-wake … released=1`, `ARM COMPLETE helper_result=0x0
wait_ms=0`.  The hang is gone.  Then the kernel panicked:
`Kernel tag check fault (expected tagged address: 0xf3fffe29de4cdc70) at pc …
` in `aned` (AppleH16ANEInterface backtrace), far `0xfcfffe29de4cdc70` — the
exact `slotB` address (helper thread + 0x420) we had saved.

Cause: after `ARM COMPLETE` the helper pthread had already exited
(`pthread_exit` from the trampoline) and its thread object was freed /
MTE-re-tagged (tag f3, old pointer tag fc).  v7.4's `RCDuoTRODummyRelink`
(1) read the saved neighbour slots — reading `slotB` through the ANE
carrier touched the freed, re-tagged memory → tag check fault → panic;
(2) also went through the worker RPC path while the worker script was
waiting for the `Restore` command frame, which aborted the script (phase 9
status -4).  The dummy's saved `next` neighbour is exactly the helper that
exits by design, so the old-neighbour relink can never be safe.

v7.5:
- **`RCDuoTRODummyReinsert`** replaces the neighbour relink: after the forge
  is gone it inserts the dummy at the **head** of `selfTask`'s circular
  thread queue (validated against the live head: `head->next` must be a
  kernel thread pointer whose `prev` points back to the head; empty queue
  handled).  It writes dummy.next = first, dummy.prev = head, first.prev =
  dummy, head.next = dummy.  No saved/freed neighbour is ever touched again.
- The reinsert uses **direct `krw_kreadbuf` / `krw_kwrite64_exact`** (krw API
  is independent of the worker socket), so the worker stays in its
  Restore-wait command frame and the phase-9 restore proceeds normally.
- `dummy-unlink` stays exactly as in 7.4 (it worked).  Cleanup calls
  reinsert only when `success || !helperResumed`; skips otherwise
  (`dummy-reinsert skipped=1`).  Logs: `RC DUO TRO dummy-reinsert at=head
  first=… head=…` or `dummy-reinsert failed=1 step=…`.
- audit strings updated (`RCDuoTRODummyReinsert`, `RC DUO TRO dummy-reinsert`;
  old relink strings forbidden).  Version 7.5 / build 75.

## v7.6: takeover stability hardening + dog UI (live log console, adaptive icon)

Stability only (no speed work), per the review plan:

- **Thread-list surgery (unlink)**: `RCDuoTRODummyUnlink` now rolls back the
  first write (`dummy unlink rollback prev->next`) if the second link write
  fails, so the queue is never left half-spliced.  `RCSetExceptionPortWithTRODance`
  retries the unlink up to 3 times; if it still cannot be proven it **aborts
  before the mutex forge** (`RC DUO TRO dummy-unlink failed=1 abort=1`,
  `RCError 172`) instead of running the old exposed dance.
- **Thread-list surgery (reinsert)**: the helper pthread is joined first
  (`pthread_join` once `gRCDuoHelperExited` is set) so its `pthread_exit` has
  finished unlinking before the dummy is spliced in.  `RCDuoTRODummyReinsert`
  retries with a fresh head snapshot, accepts an already-spliced head only if
  the full link readback holds, and verifies the four links afterwards
  (`RCDuoTRODummyReinsertVerify`, `dummy-reinsert failed=1 step=verify-*`).
  A failed reinsert returns through the new `dummyReinsertFailed` out-param:
  cleanup then **never calls `thread_terminate`** on an unlinked dummy
  (`RC DUO CLEANUP dummy_quarantined=1 reason=dummy-reinsert-unproven`).
- **Bounded exception waits**: `RCDuoWaitExceptionBounded` (5 s slices,
  20 s total budget, liveness re-check through `RCVerifyLiveSpringBoardIdentity`
  after each timed-out slice) replaces the two `MACH_MSG_TIMEOUT_NONE` waits
  (`RCDuoRemoteDispatch` and the getpid return): a dead or wedged target can no
  longer hang the app in "接管中" forever.
- **Window reuse**: the overlay reuses the newest leftover tagged pet window
  (hidden, stale subviews removed with `removeFromSuperview`, duplicates
  hidden) instead of allocating a fresh `UIWindow` per install; the 64-window
  scan cap can no longer hide the wrong window.  Log: `RC DUO WINDOW reuse=1
  window=0x…`.
- **UI rebuilt around the current dog**: header/badge use the Akamugi `sit`
  frame 120 art (`MugiBadge` imageset generated from `MugiVectorData.h` via
  `tools/akamugi_render.py`), not the `dog.fill` SF Symbol; header gradient
  and foreground colours follow the colour scheme.
- **App icon re-rendered from the current art**: `tools/gen_app_icon.py` now
  renders the same vector pose with `akamugi_frames.c` (the old script read
  `mugi_stand.png`, deleted in v5.9) and writes `appicon-1024.png`,
  `appicon-dark-1024.png`, `appicon-tinted-1024.png` plus the three
  `MugiBadge` images; `AppIcon` `Contents.json` lists the dark/tinted
  appearance entries (iOS 18+).
- **Live log console**: `DemoSetLogSink` (bridging header + `demo_run.m`)
  streams every `DemoLog` line to the app; `LogStore`/`LogRow` in
  `content_view.swift` render it in a "实时日志" console below the step list
  for both 放麦麦出去 and 收走麦麦 (also after a failure), collapsing the
  repeated `RC DUO CALL call=…` / `RC DUO STATE_REPLY phase=…` lines into one
  row with `×N`, with a 复制 button and per-step `▸ 步骤 n/9 …` markers.
- Audit updated (7.6 / 76, new duo/UI invariants, 7.5 strings forbidden).
  Version 7.6 / build 76.

## v7.7: keep the AST-armed window short — defer the reinsert, bulk-session link I/O (fix 7.6 watchdog respring)

v7.6 device run (24A446) ended with a SpringBoard watchdog kill (`bug_type 409`,
`WATCHDOG monitoring timed out for service: SpringBoard [1473] thread 146532
stuck for 30s`, `120 seconds since last successful checkin`; the stackshot
shows the main thread in `mach_msg receive` with a turnstile blocked on
Demo, i.e. parked in our EXC_GUARD waiting for a reply).  The 收走 session had
to do a full TRO dance because the held handler from the previous app
instance was stale (`HANDLER stale_action=… clearing_ports=1`); the worker
log shows `seq=451 frame status=-4 phase=9 flags=0x7f` — the worker timed out
its 120 s Restore-command wait and answered `-4`.

Cause: v7.6's reinsert readback (`RCDuoTRODummyReinsertVerify`) added four
more direct `krw_kreadbuf` calls **inside the AST-armed window** (after the
worker armed AST_GUARD, before the Restore command).  A direct ANE qword read
without an open bulk read session costs tens of seconds (several 900 ms
settles + dozens of model loads).  With 6 such reads (2 link reads + 4
verify) the reinsert alone took longer than the worker's 120 s Restore wait
and SpringBoard's 120 s watchdog check-in — the worker gave up (phase 9 -4),
the target stayed parked, and watchdogd killed SpringBoard; the retry then
found the respawned SpringBoard and began the same slow dance again.

v7.7:
- **Deferred reinsert**: `RCSetExceptionPortWithTRODance` takes a new
  `dummyLeftUnlinked` out-param.  The main session passes it: after a
  successful unlink the dance leaves the dummy unlinked (the suspended dummy
  is harmless off-list) and `RCRunDuoRemoteCall` cleanup reinserts it once the
  target has been replied to and the AST-armed window is over (right before
  the `thread_terminate` of the dummy).  The two probes still pass NULL and
  reinsert inline as before.  So between AST_GUARD and the Restore command
  there is no slow krw I/O left (only the helper `pthread_join` + the
  restore send).
- **Bulk-session link I/O**: `RCDuoTRODummyReinsert` (and its verify helper)
  now use `RCRead64`/`RCWrite64` inside one `RCReadSessionBegin/End` bulk
  read session (`RC DUO TRO dummy-reinsert session=0` if the session cannot
  be opened) instead of direct `krw_kreadbuf`/`krw_kwrite64_exact`; the
  reads become bulk-cache reads and the writes go through the observed
  bulk path, so the whole reinsert is seconds instead of minutes.
- **Unlink in a bulk session too**: the v7.6 unlink retry block is wrapped in
  its own `RCReadSessionBegin/End` (`RC DUO TRO dummy-unlink session=0` on
  failure), removing the two slow direct reads that delayed every TRO dance
  before the AST was armed.
- Version 7.7 / build 77; audit updated (7.7/77 strings, `dummyLeftUnlinked`
  + session logs required, no direct `krw_kreadbuf(listHead` in the
  reinsert).

## v7.8: speech-bubble taps (二狗 quips) + rename the pet to 二狗

- **Tap reaction stickers removed; speech bubbles added**: the 84 v7.2
  reaction-card PNGs (`akamugi_react_*`: cream card + dog action) are gone.
  `tools/akamugi_bubble.py` now renders 84 speech-bubble PNGs
  (`akamugi_bubble_<name>_<f>.png`, 216x78 px = 72x26 pt @3x, 14 frames
  @12 fps: pop-in 2 / hold 8 / pop-out 2 / 2 transparent) for 6 quips:
  `hello` 你好啊, `mad` 莫挨老子, `pet` 摸摸我嘛, `bark` 汪！汪！,
  `hungry` 饿啦, `sleepy` 困困 (font: bundled OFL
  `tools/fonts/ZCOOLKuaiLe-Regular.ttf`; tail tip at the bottom centre).
  - `RCDuoBubble*` replaces `RCDuoReact*`: the same LCG picks 3 distinct
    quips per install and assigns them to the 1/2/3-finger tap recognizers;
    the log line is now `RC DUO BUBBLE b=files=1 presets=6 pick=… frames=14`
    (failure: `RC DUO BUBBLE b=0 step=…`).
  - the three `UIImageView`s sit at frame `(-4, -21, 72, 26)` inside the
    64 pt container — above the dog's head (the container does not clip).
  - **upright text under mirroring**: the bubble subviews inherit the
    container's discrete `transform.scale.x` mirror track, so each bubble
    layer receives the same ±1 track in the reveal transaction
    (container × bubble = +1): the quip stays readable when the dog turns.
  - pbxproj entries renamed (`akamugi_react_*` → `akamugi_bubble_*`, same
    84 resource slots); audit/workflows now check `akamugi_bubble` names,
    the 216x78 size and the `RC DUO BUBBLE` strings.
- **App display name is now 二狗 everywhere**: all user-visible strings in
  `content_view.swift` (header "二狗", "把二狗放到桌面上", "放二狗出去",
  "收走二狗", status/step titles "搭建二狗窗口" / "载入二狗图集与物理影片" /
  "收起二狗并移除互动", live-log session titles, footer "二狗桌面柴犬", the
  tap feature copy "轻点二狗：头顶冒一句俏皮话（三指各一套）") and
  `info.plist` `CFBundleDisplayName` = 二狗.
- Version 7.8 / build 78.

## v7.9: single/double tap bubbles + kernelcache off the IPA (GitHub download / import)

- **Tap vocabulary**: 1/2/3-finger recognizers are gone (two/three fingers
  never landed on device).  Each SpringBoard tap host now gets a
  **single-tap** recognizer (bubble[0]) and a **double-tap** recognizer
  (bubble[1], `setNumberOfTapsRequired:2`); the single-tap recognizer gets
  `requireGestureRecognizerToFail:` on the double-tap one so the first touch
  of a double tap does not also fire the single-tap bubble.  The per-install
  LCG now picks 2 of the 6 quips (`RCDuoBubblePick = 2`).
  Log: `RC DUO BUBBLE b=files=1 presets=6 pick=%d,%d frames=14`,
  `RC DUO TAP hosts=%u recognizers=%u` (16 recognizers on 8 hosts).
  (`numberOfTouchesRequired` calls are dropped; single tap uses defaults.)
- **Kernelcache no longer bundled**: `demo/app/kernelcache.iphone19,2-24A446`
  (23.8 MB) is removed from the app + pbxproj; the IPA shrinks by ~24 MB.
  The exact file now lives in its own GitHub release:
  `kernelcache-24A446` asset `kernelcache.iPhone19.2-24A446`
  (sha256 ce84f1d4f833d8a92a08f82f24f1d89d990d6f380870f08b60627ef45f7f6b33,
  23,847,493 bytes).
  `sources/krw/krw.m` `bundledKernelcachePathForMachine:build:` now also
  searches Documents (`kernelcache.<machine>-<build>[.im4p]` / `kernelcache`)
  and the `Library/Caches/Kernelcaches/kernelcache.<machine>-<build>.im4p`
  location before giving up (bundle search kept for compatibility).
- **In-app download / import** (`content_view.swift`, `demo_app.swift`):
  new `KernelCacheStore` (`URLSession` background configuration with
  identifier `com.forcequit.demo.kernelcache`, progress via
  `didWriteData`, destination `Documents/kernelcache.iPhone19,2-24A446`,
  SHA-256 check against the expected kernelcache, removes a mismatched
  file) + `DemoAppDelegate` (`handleEventsForBackgroundURLSession` /
  `urlSessionDidFinishEvents` so background downloads finish while the app
  is suspended/relaunched).  `KernelFilePicker` (UIDocumentPicker, `.data`,
  asCopy) imports a manually provided kernelcache; files dropped into the
  app's Documents folder via the Files app work as well.
  New "内核缓存" card on the launch screen: status badge
  (未就绪/下载中/已就绪/失败), 下载内核缓存 / 从文件导入 buttons, download
  progress; 放二狗出去 is disabled until the cache is ready.
  `kernelCache.refresh()` runs on appear / scene active.
- Version 7.9 / build 79.

## v7.10: 单姿动作 + 按机型/版本匹配内核缓存（网速 / 灵动岛 / 后台保活）

- **右下角连续变换姿态修复**（`akamugi_film.h` + `tools/akamugi_check.c`）：
  - 唯一的“多姿态连播”来源是 sleep 动作块（旧版 drowsy 45 槽 → sleep 90 槽
    → yawn 36 槽，5.7 秒里连续换三种姿态）。现在 sleep 块只播单一 sleep
    姿态（90 槽、4 帧 × hold 22 约 3 秒），不再串 drowsy/yawn；
    `AKA_BLK_SLEEP` 时长改为 90，`aka_classify_block` / `classify_block`
    只接受单组（SIT/SNIFF/SCRATCH/LOUNGE/SNACK/BOW/SLEEP），
    `akamugi_check` 同步更新。每个落点仍只做一个动作（一个姿态）。
  - 活动帧动画整体放慢，避免快放时看起来像在快速换姿态：hold 改为
    sit 9 / sniff 8 / scratch 10 / lounge 11 / snack 12 / bow 9 / sleep 22
    （约 2.5–3.75 fps；4 帧循环 actions 约 1.2–1.3 秒一轮），片头/片尾
    lounge 也用 hold 11 并与接缝相位对齐（`off` 按 88 槽循环计算）。
  - `akamugi_check`（527 seeds × 3 尺寸）仍全过；`akamugi_dump.c` 同步去掉
    旧的 `run == 3 => sleep` 判定。
- **内核缓存清单 + 自动匹配**：
  - 新增 `kernelcaches/manifest.json`（源码内的整理清单，schema 1）并发布
    GitHub release `kernelcaches`：资产 `manifest.json` 与
    `kernelcache.iPhone19.2-24A446`（23,847,493 B，
    sha256 ce84f1d4f833d8a92a08f82f24f1d89d990d6f380870f08b60627ef45f7f6b33）。
    清单按 `machine`（`hw.machine`）+ `build`（`kern.osversion`）分组，
    目前收录 iPhone19,2 / 24A446（iOS 27.0.1，iPhone 18 Pro）。
  - `KernelCacheStore.startDownload()` 先拉
    `.../releases/download/kernelcaches/manifest.json`，解码后按当前设备
    `hw.machine` + `kern.osversion` 精确匹配；命中则用后台 URLSession 下载
    清单里的 `file`，校验大小 + SHA-256 后落到
    `Documents/kernelcache.<machine>-<build>`（与 `krw.m` 查找路径一致）。
  - 清单没有当前机型/版本（或拉清单失败）时，卡片直接显示橙色提示：
    “清单里暂时没有 <machine> / <build> 的内核缓存，请自行寻找
    kernelcache.<machine>-<build> 文件，然后用‘从文件导入’选中它。”
    并可通过“从文件导入”手动指定；失败/不可用状态在回到前台时保留，不会被
    `refresh()` 清掉。
  - 下载页实时显示**网速**（0.25 秒采样 + 指数平滑 EMA，KB/s 或 MB/s）、
    已下载/总大小、百分比；后台任务列表与 `UserDefaults` 里的 pending 条目
    让后台下载在 App 被挂起/重启后仍能被接管并完成（`getAllTasks` 恢复
    `downloading` 状态 + 复用已有灵气岛活动）。
- **灵动岛 Live Activity**（新增 WidgetKit 扩展 target `DemoWidgets`）：
  - `demo/app/widgets/KernelDownloadActivity.swift` 定义共享
    `KernelDownloadAttributes`（`progress` / `downloaded` / `total` /
    `speedBytesPerSecond` / `status` / `detail` / `updatedAt` + 标题）；
    `DemoWidgetsBundle.swift` 提供锁屏卡片 + 展开态（左右图标/百分比、
    标题、进度条、明细）与紧凑态/最小态（百分比 / Gauge）。
  - `Info.plist`（App）加 `NSSupportsLiveActivities` 与
    `NSSupportsLiveActivitiesFrequentUpdates`。
  - 下载用标题“二狗 · 内核缓存”，明细行如“12.3 MB / 23.8 MB · 2.31 MB/s”；
    放/收远程调用也用同一套 Live Activity 显示步骤进度（“二狗 · 放二狗出去”
    / “二狗 · 收走二狗”，明细“步骤 3/9 · 查找 SpringBoard 进程”），
    每秒最多更新一次（步骤变化强制更新），结束 4 秒后自动收起。
  - `demo/Demo.xcodeproj/project.pbxproj` 新增 `DemoWidgets` app-extension
    target（`com.forcequit.demo.widgets`，arm64e，iOS 27.0）与
    `Embed Foundation Extensions` 拷贝阶段（产物在 `Demo.app/PlugIns/DemoWidgets.appex`），
    `KernelDownloadActivity.swift` 同时编入 App 与扩展两个 target。
  - 下载在后台被系统挂起时，后台 URLSession 继续传输；App 重新获得执行时间
    （后台唤醒/回到前台）时同步最新进度并结束活动。
- **后台保活**：
  - 新增 `BackgroundTaskKeeper`（`UIApplication.beginBackgroundTask`，
    过期自动 `endBackgroundTask`，全部在主线程操作）：清单查询/下载期间
    （`KernelCacheStore`）与整个放/收远程调用期间（`ContentView.run()` /
    `stop()`）都持有后台任务；`scenePhase` 进入 `.background` 时重新申请一次，
    让切到别的 App/锁屏后短时间内不被立刻挂起，配合灵动岛显示步骤/下载进度。
    进入 `.active` 时 `refresh()` 重新核对缓存与二狗状态。
- **文件导入改用 UIKit DocumentPicker**：
  - 删除 SwiftUI `KernelFilePicker` wrapper；新增
    `KernelImportPresenter`（`UIDocumentPickerViewController(forOpeningContentTypes:
    [UTType.item], asCopy: true)`，找到最上层 ViewController 弹出，
    `shouldShowFileExtensions = true`，单文件，取消时清掉回调）。
  - `KernelCacheStore.importFile(from:)` 在后台队列复制（安全作用域访问）、
    校验大小 ≥ 1 MB、落到 Documents 再进入 ready；新增 `importing` 状态
    （状态徽标“导入中”、按钮禁用、失败原因提示）。
- **UI**：内核缓存卡片文案改为按当前设备动态显示
  `<hw.machine> / <kern.osversion>`；下载状态显示百分比 + 网速 + 已下/总量，
  提示“可切到后台：进度与网速会同步显示在灵动岛”；“下载内核缓存”在
  已就绪/忙碌时禁用，“从文件导入”在忙碌时禁用；顺带把 v7.8 遗留的功能文案
  “三指各一套”改成“单击/双击头顶冒俏皮话”。
- **版本 7.10 / build 80**：pbxproj 4 处配置（App Debug/Release +
  DemoWidgets Debug/Release）、两个 workflow 的 PlistBuddy 断言、audit 的版本/
  资源/扩展/清单检查同步更新；workflow 额外验证
  `PlugIns/DemoWidgets.appex`、扩展 Info.plist 版本与 NSExtensionPointIdentifier、
  App Info.plist 的 `NSSupportsLiveActivities`。

## v7.11: host-statistics cache count gate (fix 7.10 WeChat kernel panic)

- **Root cause**: v7.10 attempted run panicked with `bug_type 210` (WeChat pid
  823 tid 42503, kernel data abort `far=0` pc offset `+0x8f34b8` in the
  kernel's memmove).  The stack/register signature is byte-for-byte identical
  to the v7.7 WeChat panic (same slide-relative pc/backtrace/registers).
  Disassembly of the exact 24A446 kernelcache (`/root/work/kernel.bin`, same
  `com.apple.kernel` UUID 99771081-…) identified the cache layout:
  `host_statistics64` caches per-flavor records in a 0x28-byte-stride array at
  static `0xfffffe000b740100` (slot 1 = HOST_VM_INFO64, slot 2 =
  HOST_EXTMOD_INFO64, slot 7 = HOST_CPU_LOAD_INFO / flavor 3).  Each record
  holds `+0x00` timestamp, `+0x08` counter, `+0x10` limit, `+0x18` data
  pointer, `+0x20` 32-bit copyout count.  The fast path does
  `len = min(requested_count, record->count) * 4; memmove(out,
  record->data, len)`.  `_bulk.control + 0x18` is slot 7's data pointer and
  the panic's `x8` register is slot 7 (`0xfffffe00528c4218` − KernelCache
  slide `0x47184000` = `0xfffffe000b740218`).  The old bulk retarget used
  `composedWrite64AtAddress` (zero then max) on that pointer; between the two
  ANE model loads the pointer was 0, and another process calling
  `host_statistics64(HOST_CPU_LOAD_INFO)` did `memmove(out, NULL, 16)`.
  Finding `x8`/`pc` also confirmed `KernelCache slide` (`0x47184000`) — not
  `Kernel slide` (`0x4718c000`, which differs by the 0x8000 image header) —
  is the right slide for static addresses in the outer fileset kernelcache.
- **Count gate** (`krw_bulk.m`, `krw_internal.h`, `krw_ane_write.m`):
  - `KRWBulkSessionState` gains `primaryCount`/`primaryCountGateClosed` and
    `ackCount`/`ackCountGateClosed` plus `lowerRetargetCount`/
    `monotonicRetargetCount`.
  - After the ack cache is redirected to the primary pointer field, its
    48-byte copyout doubles as an observer of the primary control record:
    word 0..1 = primary pointer, word 2 = cached count at `control+0x20`.
  - `setBulkReadDataPointer` monotonic max stores stay ungated (old/new
    pointers are both valid).  Every lowering/uncertain composed retarget now
    runs `closePrimaryCacheCountGate` → `zero64AtAddress(control+0x20)` →
    poll `observePrimaryCacheCount` until zero (3 s budget) → 1 ms grace for
    in-flight count→pointer readers → `composedWrite64AtAddress` on the
    pointer → `waitForBulkReadDataPointer` confirms the new pointer while the
    count is still zero → `openPrimaryCacheCountGate`
    (`write64MaxAtAddress(control+0x20, primaryCount)` + poll until the
    count reads back).  A concurrent `host_statistics64` caller therefore
    always copies `min(requested, 0) == 0` words (the kernel memmove returns
    before touching a NULL source for length 0; verified in the disassembly).
  - The ack cache pointer redirect/restore at session begin/teardown uses the
    same gate for `ackControl+0x20` (original count 12): gate close →
    zero+max pointer → 1.2 s two-map visibility bound → count restore/verify
    via a flavor-5 probe.  Teardown lowers to the original ack pointer only
    under that gate; monotonic restores keep the max-only path.
  - `krw_ane_write.m` guards `zero64AtAddress` and `composedWrite64AtAddress`:
    any write overlapping `hostVMInfo64ControlBase+0x18`,
    `bulkReadAckControlBase+0x18` or `bulkReadControlBase+0x18` is rejected
    (`code 90`) unless the matching count gate is closed (and for the primary
    pointer, the ack observer is ready).
  - Visibility waits bumped from 1.5 s to 3 s; teardown emits
    `KRW bulk cache restored lower=N monotonic=N primary_count=N` for device
    diagnostics.
- **Discovery PID cache** (`duo_milestone.m/.h`, `demo_run.m`,
  `content_view.swift`): `RCDuoSetCachedSpringBoardPID` /
  `RCDuoLastKnownSpringBoardPID`; `DemoAdoptCachedSpringBoardPID` reads
  `mugi.pet.sbpid` from UserDefaults before 放/收 so warm sessions resolve
  SpringBoard via the PID hash (`RC DUO DISCOVERY source=cached`) instead of
  the allproc walk.  Successful runs write the kernel-discovered PID back to
  UserDefaults; `DemoCurrentSpringBoardPID` falls back to the last known PID
  when the SpringBoardServices lookup returns -1 (it did on this device).
- Version 7.11 / build 81; audit_static.py checks the new gate/guard/PID
  tokens and version strings.

## v7.12: count-gate carrier release + inner transport error diagnostics

- v7.11 device log reached the allproc walk under the new count gate but the
  count-restore max write failed with the opaque `write64_max transport
  failure` (every other load, including the gate zero and the composed
  pointer max, succeeded immediately before it).
- v7.12:
  - `zero64AtAddress` / `write64MaxAtAddress` now preserve the underlying
    `loadModelData` error text (`zero64 transport failure: …` /
    `write64_max transport failure: …`) instead of overwriting it with the
    generic code-25/27 message, so the next device log shows whether the
    carrier hit admission high-water, a failed unload, model creation, or a
    file write failure.
  - Gate writes now capture their `KRWModelLoadResult` and acknowledge
    (`releaseObservedLoadResult`) the carrier slot as soon as the store is
    verified visible (primary/ack count zero store after the count poll, max
    restore after the count-readback poll).  `setBulkReadDataPointer` releases
    the composed zero+max results after `waitForBulkReadDataPointer` and
    before `openPrimaryCacheCountGate`; the begin ack redirect and teardown
    ack restore release their max result after the two-map 1.2 s bound and
    before the count-restore max load.  This keeps the transport below its
    4-slot pending-unload high-water mark when the extra count-restore load
    is issued.
  - `openPrimaryCacheCountGate` / `openAckCacheCountGate` retry the max
    restore once after 150 ms when the failure is not an admission failure
    (e.g., transient `_ANEModel` creation/load hiccup).
- Version 7.12 / build 82.

## v7.13: recover a stale zero host-statistics count at session begin

- v7.12 device log (same boot as the v7.11 failure): `bulk primary-cache
  prime failed kr=0x0 count=0`.  The v7.11 failure left the primary cache's
  copyout count at 0 in the kernel (the host cache lives in static kernel
  data and persists across app relaunches until reboot), so every
  `host_statistics64(flavor 3, count=4)` now returned success with count 0
  and `beginBulkReadSession` failed at the prime step before any gate ran.
- v7.13 adds `repairHostStatsCountForControl:dataField:flavor:inputCount:label:error:`
  at the start of `beginBulkReadSessionWithError` (after the address
  invariants, before priming):
  - Probe the flavor once with the expected count.  A healthy cache
    (including a fresh boot, where the kernel refresh path returns 4/12)
    passes and skips all writes.
  - If the probe returns a different count (e.g. 0) or fails:
    1. max-write the cache's data pointer at `control+0x18` to the layout's
       canonical backing store (a no-op when the leftover pointer is already
       larger, e.g. a tagged kernel window; raises 0 to a valid address);
    2. wait the two-map carrier visibility bound (1.2 s; 50 ms otherwise)
       and release the carrier slot;
    3. max-write the count at `control+0x20` to the expected value and poll
       `waitForHostStatsFlavor` until the flavor reports the expected count
       (retry after another 1.2 s bound if needed); release the slot;
    4. emit `KRW bulk cache recovered <label> count=N`.
  - Done for both the primary flavor (3 / count 4) and ack flavor (5 /
    count 12).  This repairs the state left by a crashed or aborted previous
    session without needing a device reboot.
- Version 7.13 / build 83.

## v7.14: background execution + periodic SpringBoard check-in + stale-thread guard

- v7.13 device run got past recovery, discovery, TRO takeover and the whole
  film setup (the count-gate logs show `lower=203 monotonic=90` in the
  discovery session, then small TRO sessions, all restoring `primary_count=4`),
  and reached `amakugi-path-points-bytes` call 61/271.  Then the device
  panicked with a **kernel tag check fault** in `host_statistics64` memmove:
  `x1=0xf6fffe2eb5444930` (tag `f6`) vs expected tagged address
  `0xf9fffe2eb5444930` — i.e. `targetThread+0xC0` (the window used for the
  per-call `thread_options` observed write) now belonged to a freed/re-tagged
  allocation.  The panic log's process table shows SpringBoard pid **1969**
  while the log's target was pid **1812**: SpringBoard had been killed and
  respawned mid-run.  The Demo app had only `beginBackgroundTask` (~30 s);
  when the app was backgrounded during the long remote-call loop the process
  was suspended, SpringBoard's main thread stayed parked in our exception
  wait, watchdogd restarted SpringBoard, and the next foregrounded
  `thread_options` write read the stale tagged thread.
- v7.14:
  - **Whole-process background execution** (`BackgroundAudioKeepAlive` in
    `content_view.swift` + `UIBackgroundModes=audio` in `info.plist`): while
    a kernelcache download or the 放/收 remote call is active it plays a
    one-second silent 8 kHz PCM WAV loop with
    `AVAudioSession.Category.playback` + `.mixWithOthers`, keeping the app
    running in the background so the remote-call exception cycle and the
    Live Activity keep going instead of being suspended after ~30 s.
    Started/stopped in `ContentView.run()`/`stop()` and
    `KernelCacheStore.startDownload()`/every terminal download path.
  - **Stale-target guard before every remote access**:
    `RCDuoRemoteDispatch` and `RCPrepareCrossProcessExceptionReply` verify
    `RCVerifyLiveSpringBoardIdentity(gRCDuoLastSpringBoardPID, …)` before
    touching `targetThread+thread_options` or replying; if SpringBoard has
    exited/restarted the session aborts cleanly instead of reading a freed
    MTE-tagged thread allocation (no kernel panic).
  - **Periodic SpringBoard run-loop check-in** (`watchdog-checkin`):
    after the overlay string table is live in the target, every 48 remote
    dispatches run a short `CFRunLoopRunInMode` slice on SpringBoard's main
    thread (same mechanism as the phase pauses, 0.25 s) so watchdogd receives
    its main-thread check-in during long byte-write loops (film array 270
    spills, path points 271 spills) even if a phase pause did not land on the
    checkin timer.  Recursion guarded; liveness checked; state cleared on
    leaving the overlay call.
- Version 7.14 / build 84.

## v7.15: plan A — jinsb pump backend (kernel only at bootstrap; user-space calls)

- **来源与许可**：移植 jinsb (34306, GPL-3.0 Terminus 衍生) 的调用通道层，
  新增 `sources/kaslr/kpf.[ch]`（kernel patchfinder：从当前 kernelcache 推导
  allproc/proc_ro/ucred/label 偏移、host_statistics64 cache、ANE plane 几何）、
  `sources/krw/krw_ext.[hm]`（`krw_process_layout` / `krw_kzero64` /
  socket-carrier 查询）、`sources/krw/sandbox_token.[hm]`（在既有 KRW 会话上
  为 `/private/var`、`/` 签发并 consume 读写沙盒扩展），以及
  `demo/app/remotecall/pump.[hm]`、`pump_kernel.[hm]`、`pump_inject.[hm]`
  （call pump、bootstrap、Kernel 层）。原有 v7.11–v7.13 的 host_statistics64
  计数门/恢复与 KRW 引擎保留为底座，不替换我们的 KRW 实现。
- **共享缓存 slide 翻译（本 fork 补强）**：第三方签名 App 与 SpringBoard 的
  Team ID 不同，dyld shared cache 属于不同的 shared region，slide 不同
  （日志 `self_slide` vs `target_slide`）。`pump.m` 增加
  `pump_target_addr/sel/class`：读取 SpringBoard task 的
  `task_shared_region_slide`（偏移来自 `offsets_24a94425.h`，24A446/24A94425
  同布局）算出 bias；所有从 App 侧传给 SpringBoard 的共享缓存函数/类/
  selector 地址统一加 bias 后再签名或调用；非共享缓存指针不变。
- **Bootstrap（只在 KRW 会话内做一次）**：
  `RCDuoPumpSessionRun(inject_bootstrap)` 在既有 `krw_init` 会话里：
  1. `krw_process_layout`（kpf 从 `Documents/kernelcache.<machine>-<build>`
     或 Caches 里的 kernelcache 推导；24A446 实测得到 allproc=0xfffffe000b7c8840、
     procPid=0x60、procRO=0x18、procROCred=0x30、credLabel=0x78、
     labelSandbox=0x10、ANE redirect 237/93）；
  2. `krw_sandbox_issue_tokens(@["/private/var", "/"])` 并 consume；
  3. `krw_kread_bulk_session_begin`（ANE 载体加速 bootstrap 读）；
  4. `find_proc` 定位本进程 proc/task；
  5. `inject_bootstrap`：借 SpringBoard 的 A-key（jop_pid）签名、dummy 线程
     exception-port swap、`EXC_GUARD` 触发、state reply 慢调用（约 40 次）
     在 SpringBoard 主队列搭好 pump A、后台队列搭好 pump B；
     之后结束 bulk session，内核不再参与。
  6. 不安装 Hook 用的主线程 EXC_BAD_ACCESS port（plan A 没有常驻 hook 引擎），
     不加载 Hook/Bridge/TweakRT/Script 那一层。
- **覆盖层/收起改走 pump**：
  - `RCDuoRemoteDispatch` 增加 pump 分支：每次“远程调用”变成一次 pump turn
    （共享文件触发 → SpringBoard 主队列 `___invoking___`），签名用
    `g_pump_sign`；`atof` 返回的 d0 由 `RCDuoPumpCall` 捕获并在紧接着的
    无参数消息（`setDuration:`/`numberWithDouble:` 等）里放进 frame q0。
  - `RCDuoRemoteWriteBytes` 的 setjmp/callee-saved 80 字节 spill 改为
    pump scratch + 目标 `memcpy`（一次调用写任意 ≤64 KB，不再受 80 字节限制）。
  - 所有跨 pump turn 的自动释放对象显式 retain（strings、NSValues、数组、
    NSNumber、UIImage、UIApplication windows/firstWindow/windowScene/
    keyWindow/subviews 等），因为 SpringBoard 主队列的自动释放池会在两次
    pump turn 之间回收（jinsb Bridge 的同一经验）。
  - 揭示动画改为 **一个 pump turn 内 4 个调用**（film/move/mirror 三个
    addAnimation:forKey: + window setHidden:NO，`RCDuoPumpBatch`），避免主
    循环在隐藏窗口动画与 unhide 之间 commit 导致动画被丢弃；气泡层的
    counter-mirror 动画在窗口可见后追加。
  - `RCDuoRemotePhasePause*` 与 watchdog check-in 在 pump 路径直接跳过
    （主线程不再被停住，每次 pump turn 之间 SpringBoard 主循环正常运行）。
  - 同一 App 进程内若上次 bootstrap 的 pump 仍有效且 SpringBoard PID 未变，
    直接复用（`RC DUO PUMP REUSE`），收走二狗不再需要重新 bootstrap 或内核；
    SpringBoard 重启/PID 变化时自动重建。`--legacy-tro` 启动参数可回退旧的
    TRO 逐次内核写路径（排障用），默认走 pump。
  - 游戏逻辑（akamugi film、bubble、tap recognizers、窗口复用）不变；二狗仍是
    安装在 SpringBoard 里的 CA 动画/UIKit recognizer，关掉 Demo App 后继续玩。
- **版本 7.15 / build 85**；audit/workflow 增加 pump 源文件/关键符号/版本检查。

## v7.16: pump 首跑修复（同轮 retain，修 UAF）+ 移植 jinsb store 校准

- **v7.15 真机日志定位**（Demo.log）：bootstrap 全通——sandbox token 2 个、
  kpf layout、`shared cache slide app=0x1e648000 target=0x17990000
  bias=-113999872`、signer 借用线程、getpid=37、pump A/B 建好、bulk 收尾；
  随后 malloc/memset/写表都成功，第 1–4 个 `stringWithUTF8String:` 返回
  tagged pointer 后紧跟的 retain 正常；第 5 个（contentsRect，12 字符）
  返回堆对象 `0x0b000079187f56a0`，下一轮 `objc:retain` 超时（SpringBoard
  不再应答）。根因：pump 每轮是 SpringBoard 主队列的一次独立 dispatch 事件，
  SpringBoard 主队列的自动释放池在两轮之间就把 `stringWithUTF8String:` 等
  工厂方法返回的 autoreleased 对象释放了；下一轮再 retain 是 use-after-free，
  目标进程崩溃/卡死（pump 超时）。
- **修复：对象工厂/返回对象一律在同一个 pump turn 内 retain**：
  - 新增 `RCDuoRemoteMessageRetained` / `RCDuoMugiMsgRetained`：pump 模式用
    2 个 slot 的一轮（slot0 = objc_msgSend 带参数；slot1 = `objc_retain`，
    frame alias 到 slot0 的返回寄存器 x0，与 jinsb Bridge rl_raw retain 机制
    相同）；slot0 带 d0 待定值（numberWithDouble: 等）。非 pump 旧路径仍按
    原顺序发送再 retain。
  - 全部改用同轮 retain 的调用点：`stringWithUTF8String:`、`array`/
    `arrayWithObjects:count:`、`valueWithBytes:objCType:`（view struct 和
    NSValue cells/points）、`imageWithContentsOfFile:`（atlas + 56 bubble
    images）、`numberWithDouble:`、`numberWithInt:`、`animationWithKeyPath:`
    （film/move/mirror）、`sharedApplication`/`windows`/`firstObject`/
    `windowScene`/`subviews`/`keyWindow`，以及收走流程的 `windows`。
    alloc/init 家族（UIWindow/UIView/UIImageView/UITapGestureRecognizer）
    本身 +1，无需同轮 retain；layer/CGImage 由已持有对象保活。
  - 删掉之前“下一轮再 retain”的 pump 专属调用，避免无谓轮次与窗口。
- **移植 jinsb store 校准**（v7.15 日志里 bootstrap 用了 83.8 s：52 个慢调用
  每个都走 `krw_kwrite64_exact` 的固定 1.2 s two-map settle，正好 64 s）：
  - `krw_bulk.m` 的 `beginBulkReadSession` 在冻结 ack host_statistics64 cache
    之后调用 `KRWExtCalibrateStores`（jinsb `krw_ext.m`，用冻结 cache 实测一次
    max store 可见延迟；同步则 0，异步取 3×最坏+20 ms）。
  - `krw_ane_write.m` 两处 `usleep(1200*1000)` 与 `krw_bulk.m` 八处
    two-map 1.2 s 等待改为 `KRWExtSettleAsyncStores(1200)`（校准失败则回退
    原 1200 ms 固定等待）；保留 v7.11–v7.13 计数门逻辑与所有锁存顺序。
  - 预计 bootstrap 由 ~84 s 降到数秒级；日志会多出
    `KRW store timing: worst ... us over 3 stores (visible on return/asynchronous)`。
- 版本 7.16 / build 86；audit 增加同轮 retain/校准断言；workflow 版本同步。

## v7.17: 恢复全局悬浮（windowLevel 1000000）+ 精简 App 布局 + bootstrap 重试

- **只在桌面显示的原因**：v7.16 Demo.log 证实 pump 收走/建场/校准都工作
  （`KRW store timing: worst 0 us ... visible on return`；hide 找到 tag
  0x53484942 的窗口并隐藏、移除 16 个手势）。但覆盖层建窗时原代码用
  `difftime(1000000, 0)` 把 1000000 留在 d0，再让无参数的
  `setWindowLevel:`（double 参数在 d0）沿用；旧 TRO 保留下一条异常 state
  的 FP 寄存器，而 pump 每次从共享 frame 装载寄存器，v7.16 的 pump
  `RCDuoRemoteDispatch` 只对 label 含 `atof` 的调用捕获返回 q0 →
  `difftime` 的 1000000 被丢掉，windowLevel 实际写成 0，所以只在主屏
  （普通窗口层）可见，进 App 就被盖住。
  - 修复：pump 分支对 label 含 `window-level` 也捕获 q0 并在下一条消息
    里放进 frame q0；`setWindowLevel:` 恢复 1000000，二狗重新全局悬浮
    （盖在 App 上方），与之前行为一致。
- **Bootstrap 重试**：日志第一次 hide 的 bootstrap 在
  `[INJ] dummy mutex not as expected (ast 40 L0 2200001f hi 0)` 失败，重试后
  成功（新鲜 pthread 偶发带 pending AST 被采样）。现在
  `RCRunDuoPumpRemoteCall` 在 bootstrap 失败时自动重试一次（`RC DUO PUMP
  RETRY step=bootstrap code=...`），放二狗出去也不必用户手动重试。
- **App 布局精简**（content_view.swift）：
  - 删除放/收/失败/失败重试界面里的编号步骤列表（`1. 解析内核滑动 (KASLR)`
    …… `9. 恢复现场并完成` / `1..5` 收走步骤）及其 `stepList`/`StepState`/
    `stepState`/`color(for:)`/`runCurrentStep`；只保留“正在…”转圈标题与
    重试按钮；步骤数组仍用于日志/Live Activity 明细。
  - 删除首页/生效页的四块功能简介（`featureGrid`、`Feature`、
    `features`：慢走小跑/90 秒巡游/轻点气泡/住进 SpringBoard 四块）。
  - 首页现在只剩：标题介绍卡片、内核缓存卡片、放二狗出去按钮、实时日志、
    页脚。
- 版本 7.17 / build 87；audit 增加 window-level 捕获、retry 与 UI 删除断言。

## v7.18: 清理 aned 保留的 ANE 模型副本（System Data 不再增长）

- **上游 jinsb 2.0.1（4aa2e64f21）** 修复：aned 会把每个带
  kANEFPerformanceStatsMask 加载的 ANE 模型编译副本保存在自己目录里
  （以模型路径命名），unload 后也不删，一次内核会话会留下数百 MB 的
  “系统数据”。上游现在记住本次会话创建的 `_ANEModel` / 编译器 clone 模型，
  会话结束调用 `_ANEClient purgeCompiledModel:` 删除。
- **我们的情况**：有同样问题。我们的 `sources/krw/transport.m` 是从
  jinsb 旧版（2.0 之前）移植/同源的，创建模型的三个路径都没有记忆和清理：
  1. `loadClonedModelData` 里 `compileModel`（`modelAtURL:key:mpsConstants:`
     + `compileModel:options:qos:error:`）；
  2. `loadClonedModelData` 里编译后 clone carrier 的 `model`；
  3. `loadModelData` 直接加载路径的 `model`。
  每次 `krw_init` / bulk 会话 / 写模型都会加载很多模型（一次放狗/bootstrap
  几十到几百次 load），没清理就会留在系统数据里。
- **v7.18 修复**（移植上游实现）：
  - `transport.m` 新增 `KRWRememberModel(client, model)` 与
    `KRWExtPurgeLoadedModels()`（`transport.h` 声明），在上述三个创建点全部
    登记模型；清理时对 `_ANEClient` 逐个调用
    `purgeCompiledModel:`（带 @try/@catch），返回清理数量。
  - `demo_run.m` 新增 `DemoPurgeLoadedModels()`：在 `ReleaseKRW()` 的
    `krw_deinit()` 之后，以及 `RemoteCallRun`/`RemoteCallStop` 的 `krw_init`
    失败路径，异步（utility 队列）清理，不阻塞界面；日志：
    `[KRW] N model copies removed in X.X s`。
  - 同时保留我们已有的共享缓存 slide 偏差翻译（上游 2.0.1 用任务
    shared region 字段为普通 App 做同样的事；我们只面向 SpringBoard，
    现有 `task_shared_region_slide` bias 已验证）。
- 版本 7.18 / build 88；audit 增加模型登记/清理断言。

## v7.19: 真正的原因——卸载延迟没走校准（ANE 负载被 1.5 s 延迟卡住）+ jinsb 2.0.1 的 swap/AST 优化

- **根因（Demo.log 逐段算出来的）**：
  - v7.16 移植了 jinsb 的 store 校准（`KRWExtCalibrateStores`，日志
    `KRW store timing: worst 0 us over 3 stores (visible on return)`），也实现了
    `KRWExtUnloadDelayNS()`，但 `sources/krw/transport.m` 的
    `scheduleUnloadModel` 仍然写死上游的 1.5 s 延迟 `KRWUnloadDelayNS`，没有
    调用校准值（jinsb 2.0.1 是
    `KRWExtUnloadDelayNS(KRWUnloadDelayNS)`）。
  - transport 有“待卸载高水位 = 4”：挂起的 unload 达到 4 个，之后每次
    `loadModelData` 都在 `waitForLoadCapacity` 里等。未确认结果的写（`fc_kwrite64`
    → `krw_kmax64` / `krw_kwrite64_exact`，没有任何 `loadResult` 去 ack）每写一次
    都留下一个要等 1.5 s 才卸载的 ticket。于是每 4 个这样的 store 就把 ANE 加载
    卡到下一张 ticket 到期：
    - 每次 slow call 的 unflag（清 TH_IN_MACH_EXCEPTION）是一次跨模型 exact
      write，2 个待卸载 ticket；约 52 次 slow call 的 pump 构建稳定被拖到
      20 s 左右（≈ 380 ms/call），系统忙时 60 s+（7.17 那份日志 63.8 s）。
    - 每次 bulk session 的 setup store 也一样，sandbox tokens 多花 1.5 s 左右
      （日志 1.9–5.0 s），`find_proc` 前的第二次 bulk session 同样。
    - 日志里的 2043 model copies 基本都来自这些反复加载。
  - jinsb 的日志说“Reads are copied out 16 bytes at a time (about 10 ms each)”
    是因为它校准后 unload 延迟为 0，pending 永远不到高水位；我们少接了最后
    一根线，把同一套引擎拖慢了 3–10 倍。
- **修复**：`transport.m` 引入 `krw_ext.h`，`scheduleUnloadModel` 改用
  `KRWExtUnloadDelayNS(KRWUnloadDelayNS)`。本机校准结果为“可见于返回时”，
  延迟直接为 0。
- **顺带移植 jinsb 2.0.1 的 swap / bootstrap 改进**（`pump_inject.m`）：
  - 借线程前给 dummy thread 置 `TH_OPT_IDLE_THREAD`（0x80），避免
    powerexceptionsd 取 task lock 时冻结（jinsb 2.0 修的手机卡死问题），swap
    完再清掉；等待 helper 阻塞的轮询从 50 ms 改成 3 ms。
  - 记住 `swapDepth`（NSUserDefaults），下次只读栈顶 0x60 字节命中位置，不再
    每次从 0x4000 向下按 0x200 扫（一次 swap 省 26 个读窗口）。
  - AST 设置前的检查只读必要的两段（excinfo 24 B + AST/mutex 16 B），从
    0x100（16 个窗口）降到 4 个窗口。
  - bootstrap 的 pump A 自检用新的 `pump_call_timeout(..., 30000, ...)`：
    SpringBoard 主队列一时忙不再 10 s 就判失败、整个重建重试（上份日志这一项
    白花了 40+ s）。
- 预期：sandbox tokens < 1 s，pump 构建从 20 s 级降到几秒，整个 bootstrap
  从 60–100 s 回到 10 s 级（仍受 16 字节读窗口限制）；系统数据清理保持不变。
- 版本 7.19 / build 89；audit 增加 unload-delay 接线与 swap 优化断言。

## v7.20: 默认清理旧注入残留 + 狗的过渡/动作丰富（134 格图集、地面基线对齐、慢起慢停、姿态族动作链、片尾入睡）

### 默认清理（无按钮）
- `duo_milestone.m` 新增 `RCDuoPumpAskDanglingModelsGC()`：每次 App 进程第一次进入
  pump 会话（放狗或收狗，`RC DUO PUMP READY` / `REUSE` 之后）时，通过 pump 在
  SpringBoard 里调用 `_DASScheduler.sharedScheduler` 的
  `forceRunActivities:@[@"com.apple.aned.danglingModelsGC"]`，让 iOS 自己清理以前
  注入留在系统数据里的 ANE 模型副本（源文件已不在的 dangling copies）。没有按钮、
  没有弹窗；日志 `RC DUO CLEAN danglingModelsGC=asked`（失败时 `skipped=...` /
  `failed`）。本次会话自己的副本仍由 `KRWExtPurgeLoadedModels` 在 `krw_deinit` 后清。

### 图集：106 → 134 格（仍 16×10，空 26 格备用）
- `stand` 4→8 格（源 clip 225 帧里取 8 帧），站姿呼吸循环放慢。
- 新增 6 组坐姿动作（源 clip 现成帧）：`pet`、`beg`、`wave`、`smile`、`tilt`、`lick`，
  各 4 格。`tools/akamugi_cells.json`、`akamugi_film.png`、
  `akamugi_atlas_report.json` 同步重建（`akamugi_render.py --check` 通过）。

### 影片物理/过渡（akamugi_film.h）
- **地面基线对齐**：每个格子按 atlas 的实际 ink bbox 底部做 y 偏移
  （`aka_cell_shift[134]`），站/走基线 56.667 pt；坐姿约 -2.67、趴 -3.0、犯困 +8.3、
  睡 +5.5 pt。原先 drowsy/sleep/drowsy 画面离地浮 5–8 pt 的问题消失，姿态切换时
  脚底保持同一地面线。
- **慢起慢停**：加速/减速 12 槽的步频系数从 1.35→1 改成 3.2→1（起步 31%→100%，
  到站前降到 31%），不再在 74% 巡航速度时硬切 stand。
- **stand 桥**：4 槽(0.13 s) → `AKA_SETTLE_SLOTS` 12 槽(0.4 s)，8 格慢呼吸
  （hold 10 槽/格，约 2.7 s 一轮）；转向前 5 槽旧朝向 + 后 5 槽新朝向，镜像在中间
  切，不再是 6 槽 stand 开头直接翻面。
- **姿态族动作配方**（`AkaBlkDef`，15 种）：不再全是单组硬循环，改为同骨架族链：
  - 坐姿族：`SIT`、`GROOM`(sit→scratch→sit)、`PET`、`TILT`、`BEG`、`WAVE`、
    `SMILE`、`LICK`；动作块进出仍是 stand settle 12 槽，但块内不再跨族硬切。
  - 站立族：`SNIFF`、`BOW`。
  - 躺姿族：`LOUNGE`、`LAZE`(lounge→yawn→drowsy→lounge)、`SLEEP`
    (lounge→yawn→drowsy→sleep→drowsy→lounge，整段 200 槽 6.7 s，每片一次)。
  - `SNACK` 每片一次。`yawn`/`drowsy` 终于被用上。
  - 各格 hold 放慢：sit 9、sniff 8、lounge 12、drowsy 12、sleep 24、snack 12、
    yawn 10、pet/beg/wave/smile/tilt 12、lick 10（呼吸/动作周期 2–3 s 级）。
- **90 s 片尾自然入睡**：返家后剩余 ≥168 槽(5.6 s) 时走
  `lounge 24 → yawn 24 → drowsy 36 → sleep(≥48 且 12 的倍数) → drowsy 24 →
  lounge 收尾(相位对齐到片头 cell0)`；剩余时间不足才退回纯 lounge 尾。
  片头 90 槽 lounge 接片尾 lounge cell0，自检仍保持 seamless。
- **自检**：`akamugi_film.h` 内置 self-check 同步更新（逻辑地面坐标、块配方、
  尾段睡眠程序、134 格）；`tools/akamugi_check.c` / `akamugi_dump.c` 更新到
  20 组/134 格，527 seeds × 3 尺寸扫描通过；`RC DUO AKAMUGI ... cells=134`
  与两份 workflow grep / `audit_static.py` 同步。
- 版本 7.20 / 90。

## v7.21: 真正的姿态过渡帧（stand↔sit / stand↔lounge，自绘中间姿态）

- 原因：v7.20 只加了 settle 时间、地面基线和同骨架动作链，stand→sit/趴 这种
  跨骨架切换仍是 contentsRect 单帧换图（用户反馈“还是硬换动作”）。
- 新增 `tools/gen_transition_cells.mjs`（Node，复用 `art/Mugi` 的 stand rig + 2 骨 IK）
  生成 8 张中间姿态 SVG 到 `tools/akamugi_transitions/`：
  - `sit_down_0..3`：s = 0.30/0.55/0.76/0.92，后腿折叠坐下、前腿站直、躯干降低
    上仰、尾巴下落；
  - `lie_down_0..3`：s = 0.30/0.55/0.76/0.92，四腿折叠、腹部落地、胸/头保持
    抬起，最后一帧脚底与 lounge 基线一致（shift -3）。
- 图集 134 → 150 格（16×10 仍留 10 格备用）：新增 4 组 `sit_down`/`sit_up`
  (4 格, hold 2, 8 槽)/`lie_down`/`lie_up` (4 格, hold 3, 12 槽)；`sit_up`/`lie_up`
  用同一组 SVG 逆序排列。`akamugi_render.py` 支持 cells.json 里 `svg_files`
  的 bitmap 过渡格；报告/`--check` 同步。
- 影片（`akamugi_film.h`）：
  - 所有坐姿族 block 配方自动在头尾加 `SIT_DOWN 8` / `SIT_UP 8`；
  - 所有躺姿族 block（LOUNGE/LAZE/SLEEP）加 `LIE_DOWN 12` / `LIE_UP 12`；
  - 片尾（纯 lounge 尾或入睡序列）先播 `LIE_DOWN 12` 再趴下；
  - `AKA_GRP_SIT_DOWN..LIE_UP` 纳入 activity 族，block 分类/自检/check/dump
    全部支持配方与 150 格；527 seeds × 3 尺寸扫描通过。
- 版本 7.21 / 91。

## v7.22: 所有动作链的过渡都补到位（同骨架矢量插值过渡 + 连续打瞌睡/醒来）

- 问题：7.21 只补了 stand↔sit/lie 的大姿态，动作块内部的连续动作切换（sit→pet→sit、
  lounge→yawn→drowsy→sleep→…）还是单帧换图；而且 drowsy/sleep 是另一套骨架，
  和 lounge/yawn 之间无法平滑插值。
- 图集 150 → 200 格（16×13，空 8 格）：
  - 新增 23 组“边过渡”格（每组 2 格，hold 2槽 = 4槽 0.133 s），由
    `tools/gen_transition_cells.mjs` 用同一个 rig 在两个端点姿态状态之间做矢量
    关节插值（同时插值位置/旋转/缩放/透明度），生成 SVG 到
    `tools/akamugi_transitions/`：
    * 坐姿：`t_sit_scratch/t_scratch_sit`、`t_sit_pet/t_pet_sit`、
      `t_sit_tilt/t_tilt_sit`、`t_sit_beg/t_beg_sit`、`t_sit_wave/t_wave_sit`、
      `t_sit_smile/t_smile_sit`、`t_sit_lick/t_lick_sit`（14 组）；
    * 躺姿：`t_lounge_yawn`、`t_yawn_drowsy`、`t_drowsy_sleep`、
      `t_sleep_wake`、`t_wake_lounge`（5 组）；
    * 站姿：`t_stand_sniff/t_sniff_stand`、`t_stand_bow/t_bow_stand`（4 组）。
  - `drowsy`/`sleep` 两组换成 lounge rig 的自定义连续打瞌睡格（低头 10→44、闭眼、
    闭嘴，sleep 为呼吸循环 48/50），新增 `wake` 组（抬头 32→5、睁眼），
    整条 `LOUNGE→YAWN→DROWSY→SLEEP→WAKE→LOUNGE` 全程同一个 rig，无跨视角硬切；
    片尾入睡序列同样用这套。
  - `snack`（meal rig，侧视+碗）与坐姿族视角不同，无法同骨架过渡，暂时不排进
    巡游（block 权重 0，素材/格保留）。站姿 sniff/bow 加了 4 槽过渡。
- 影片（`akamugi_film.h`）：
  - 所有坐姿族 block 的配方改成 `SIT_DOWN → SIT(60帧止) → [2帧过渡] → 动作 →
    [2帧过渡] → SIT → SIT_UP`（SCRATCH 单动作也包进 SIT）；
  - LAZE：`LIE_DOWN→LOUNGE→T_LOUNGE_YAWN→YAWN40→T_YAWN_DROWSY→DROWSY30→
    WAKE30→T_WAKE_LOUNGE→LOUNGE→LIE_UP`；
  - SLEEP：`… DROWSY30→T_DROWSY_SLEEP→SLEEP96→T_SLEEP_WAKE→WAKE30→
    T_WAKE_LOUNGE→…`，总 296 槽（9.9s），每片一次；
  - YAWN 段加长到 40 槽（4 格完整循环，末尾闭嘴回中性）；
  - `AKA_SHIFT_MAX=0`（不再有浮空格），`AKA_GRP_*` 48 组、`AKA_BLK_MAX_SEG 16`；
  - 自检/`akamugi_check.c`/`akamugi_dump.c` 支持新配方和 200 格，527 seeds ×
    3 尺寸全部通过；`akamugi_render.py --check` 通过；`audit_static.py` 通过。
- 版本 7.22 / 92。

## v7.23: 修走动时前爪（以及后爪）的滑步——步幅与源动画的落脚距离锁死

- 问题：影片原先用 `stride = 12/14/16 pt` 每周期（速度 22.5/35/40 pt/s），但源
  `motion.mjs` 里的腿 IK 在支撑期（stance）要把脚相对身体向后移动
  `2 * reach`：
  - walk: reach 6 pt, stance .62 → 支撑期脚相对移动 12 pt；原影片身体只前进
    12 * .62 = 7.44 pt → 每步前爪（四爪）向后滑 ≈4.6 pt；
  - trot: reach 7 pt, stance .46 → 相对 14 pt，身体 14*.46=6.44 pt → 滑 ≈7.6 pt；
  - run: reach 8 pt, stance .30 → 相对 16 pt，身体 16*.30=4.8 pt → 滑 ≈11.2 pt。
  这就是“走动时前腿/前爪看起来在滑/蹬不实”的原因。
- 修复：`aka_gait_def` 的 stride 改成 `2*reach / stance`：
  - walk `12.0 / 0.62` pt/cycle（36.3 pt/s）
  - trot `14.0 / 0.46` pt/cycle（76.1 pt/s）
  - run `16.0 / 0.30` pt/cycle（133.3 pt/s）
  由于影片每槽位移 = stride * inc，而脚相对位移 = 2*reach * inc / stance，两者恒等
  相反，支撑期爪子在屏幕上严格贴地（加速/减速斜坡也一样锁住，不只是巡航）。
- 随之调整：
  - `aka_self_check`/`akamugi_check.c` 的非跳跃单槽位移上限改为 4.5 pt（run 巡航
    4.444 pt/slot），跳跃单槽上限 16 pt（水平 4.44 + 抬升）；
  - `fallback` 的跳跃改为依次尝试各路直到有一个满足跳跃窗口（新速度下首个方向
    可能越过屏幕顶部 92.2 限制）；
  - `akamugi_check.c` 的 stride/speed 断言更新为 12/.62、14/.46、16/.30，
    527 seeds × 3 尺寸全部通过；
  - 路线/块数量/覆盖度在扫描中仍满足 legs 5–8、blocks 5–8、六区覆盖。
- 版本 7.23 / 93。

## v7.24: 跟进上游（Terminus #60 KASLR 内存上限、jinsb 2.2/2.2.1 两处稳健性修复）

逐条看了两个上游自 v7.15/v7.18 以来的更新：

- **Revealer-team/Terminus（自 12-28 同步后的 91 个提交）**：绝大多数是重构/精简
  （KRW core 压到 2500 行、RemoteCall 偏移改为动态解析、去掉 PAC 签名器、
  恢复官方 bouncing icon 演示等），依赖我们 fork 自己的 RemoteCall/offsets 架构，
  不适用。唯一直接相关的功能修复是 **#60“Bound KASLR memory pressure
  dynamically”**：KASLR squeeze 的持有上限改成 5 GiB、按进程可用内存动态留余量，
  内存告急时每轮最多释放 16 个 chunk（256 MiB）而不是一次把整个 hold 丢掉。
- **34306/jinsb（2.0.1 → 2.2.1）**：大部分是新 tweak、App 注入、ClipLog、
  Atria 等，和我们的 SpringBoard overlay 无关；2.0.3 的“清理旧注入 ANE 模型副本”
  我们 v7.20 已经用 DAS `danglingModelsGC` 做了。真正相关的是：
  - **2.2 #93**：iOS 会清空 `Library/Caches`；jinsb 把 `krw-process-layout.plist`
    挪到 `Documents`（与 slide cache 同目录）并在读不到 kernelcache 时重新下载。
    我们的 Demo App 本来就把 kernelcache 存在 `Documents` 且 UI 先检查 ready
    （`KernelCacheStore`），所以下载部分不需要；**已移植 layout 缓存迁到
    `Documents`（旧的 Caches 文件命中时自动搬过去）**，Caches 被清后不用每次
    重新跑 KPF。
  - **2.2.1 #99**：从 SpringBoard 读数组要“一次调用先 copy 出来”，否则
    count 和 objectAtIndex 之间列表变短会在 SpringBoard 主线程抛越界异常。
    **已移植**：新增 `RCDuoMugiCopyList`，安装时扫描 `app.windows`、复用窗口的
    `subviews`、tap host 的 `windows`，以及收走时扫描 `windows` 和关联的
    recognizer 数组，全部改成先 `copy` 再按快照遍历（copy 对象保留下来，每次
    安装/收起多一个小数组，可忽略）。其余 2.0.2/2.0.5/2.0.6 的注入锁、Pump
    唤醒省电、RBSAssertion 保活是针对 App 注入 tweak 的；我们的 pump 只在
    同步调用 turn 里跑，没有常驻轮询，不需要跟。
- **KASLR 内存余量实测**：旧日志（v7.23 之前）显示 11543 MB RAM、App 可用
  6528–6539 MB，旧 squeeze 会持有 6144 MB（只剩约 390 MB 余量）；现在最多
  5120 MB（5 GiB），余量约 1.4 GB，且低于一半余量时按 256 MiB/轮限速释放。
  日志新增 `squeeze: %zu MB held, %zu MB target headroom, ...`。
- 版本 7.24 / 94。

## v7.25: 修 SpringBoard 内存 highwater（反复“放/收”每轮泄漏 30MB 图集 + 一堆对象）

- 用户提供的 2027-01-01 12:19 memorystatus 报告（bug_type 298，iPhone19,2 /
  24A446）显示：`largestProcess=Aweme`，但 **SpringBoard（pid 916）带
  `"reason":"highwater"`**（rpages 37681 ≈ 589 MB，lifetimeMax 44357 ≈ 693 MB）。
  这是 jetsam 因 SpringBoard 超过自身 highwater 上限把它杀掉（respring），
  不是内核 panic，也不是 KASLR/exploit 崩溃。
- 根因在 overlay 的 SpringBoard 侧内存：
  - 每次“放”都在 SpringBoard 里新建 UIKit/CA 对象，并通过
    `RCDuoMugiRetain` / `RCDuoRemoteMessageRetained` 取 +1 引用；v7.6 起窗口
    地址会复用（`window=0x07000077a98a9400` 跨版本一直是同一个），但窗口里的
    旧 subview 被移除后，**我们额外持有的引用从未 release**。
  - 最大的一个是 `atlasImage`（UIImage，3072×2496 解码 30.7 MB），每轮“放”至少
    泄漏一份；另外 28 张气泡 UIImage（84 PNG 里按 pick=2 加载）、CAAnimation、
    200 个 cell NSValue、84 个路径 NSString、NSValue KVC 临时值、数组、
    recognizer 等都各留一份 +1。
  - 同一个 SpringBoard 连续经历多个测试会话/多次放收后，累积几百 MB，最终
    在系统本身被 Aweme/WeChat 占满时撞到 SpringBoard highwater 被杀。
- v7.25 修复：
  - 新增 `gRCDuoOverlayOwned[]`（4096 槽）记录 overlay 在 SpringBoard 取的每个
    +1：`RCDuoRemoteMessageRetained` 的返回值、`RCDuoMugiRetain` 的额外 retain、
    alloc 出来的 window/container/bubble view/recognizer，以及 copy 出来的列表
    快照（copy 本身 +1，只记一次，不再用 Retained 造成双重持有）。
  - 收起时先照旧隐藏、移除 recognizer 和 assoc，然后**移除 tagged 窗口的所有
    subview**（先 copy 快照再遍历，避免列表变化），再逐个向这些对象发 `release`
    释放我们持有的引用；`RC DUO HIDE ...` 日志新增 `released=N`。
  - 释放后图集 CGImage、layer tree、动画、气泡图、字符串/NSValue 等全部回收，
    SpringBoard 回到安装前基线；反复放/收不再累积。
  - 每次“放”开始时若没有在显隐藏的 overlay（`gRCDuoOverlayWindow == 0`），也先
    释放上一轮失败 setup 留下的引用。
  - 注意：7.24 及更早版本已经泄漏在 SpringBoard 里的引用无法从新进程定位，
    安装 7.25 后重启一次（或用一次导致 SpringBoard 重启的操作）即可清掉旧账。
- 版本 7.25 / 95。
