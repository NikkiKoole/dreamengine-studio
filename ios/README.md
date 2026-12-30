# ios/ — Tinyjam native iOS scaffold

The reusable, **Xcode-GUI-free** build loop for shipping carts as native iOS apps.
Rationale, decisions, and the spike roadmap: [`../docs/design/ios-plan.md`](../docs/design/ios-plan.md).
Why we ship apps (not the editor): [ADR-0023](../docs/decisions/0023-ship-carts-as-apps-not-the-editor.md).

## Prerequisites (one-time)

- **Full Xcode active** — `xcode-select -p` must point at `Xcode*.app/Contents/Developer`, NOT
  `/Library/Developer/CommandLineTools`. Set it (the bit that needs your password):
  ```bash
  sudo xcode-select -s /path/to/Xcode.app/Contents/Developer
  sudo xcodebuild -license accept
  xcodebuild -runFirstLaunch
  ```
- **xcodegen** — `brew install xcodegen`.

**`build.sh` is simulator-only: no code-signing, no Apple-account interaction, free.** The other
three scripts below are not — `device.sh` signs and installs over a cable, `testflight.sh` archives
and uploads to App Store Connect, and `mac.sh` builds the Catalyst variant and its AUv3. (This
sentence used to scope the whole file, which stopped being true when the device and store rungs
landed; AUv3 itself was completed in the simulator, spike 7.)

## The scripts, and which one ships

| script | rung | notes |
|---|---|---|
| `build.sh` | simulator | no signing, no Apple account, free |
| `device.sh` | cable | signed, installs to a connected iPhone/iPad. `APP=<name>` for a manifest app |
| `testflight.sh` | **store** | archive + upload. `SKIP_UPLOAD=1` to stop after archiving, `DERIVE_ONLY=1` to run only the spec derivation (~1s, no Xcode) |
| `mac.sh` | macOS | the Mac Catalyst variant + its AUv3 |

Two files are **sourced, not run**, by all three, because a per-app rule with three copies drifts and
the copy that mattered least kept being the only correct one:

- **`au-identity.sh`** — the AU's name and its `(type, subtype, manufacturer)` triple, derived from
  the app manifest. ⚠ Those codes are **forever**: a DAW stores them to re-instantiate a saved
  plug-in, so changing a shipped one orphans every project that used it.
- **`app-flags.sh`** — the resizable define and the orientation decision (they are one decision, and
  the file says why), the microphone purpose string, and **`app_preflight`**: the pre-upload
  assertion that the built archive matches what the manifest asked for. Everything it checks has
  actually gone wrong — an extension stamped with a different `CFBundleVersion` than its app
  (ITMS-90473), an orientation lock that reached only the simulator, a purpose string for a
  capability the app does not have.

## Run the demo yourself (terminal)

```bash
cd ios
./build.sh                     # generate project → build → boot simulator → install → launch
```

That builds the app and launches it on the **first available iPhone simulator** (auto-picked —
installed sim profiles differ per machine, so nothing is hardcoded; the script prints which one).
You'll see the lo-fi canvas (pink ball), hear the arpeggio, and see the green VU + store-gate dot.
Variations:

```bash
SHOT=snap.png ./build.sh                        # also save a screenshot to snap.png
DEVICE="iPhone 17 Pro" ./build.sh               # a specific iPhone (name or UDID)
DEVICE="iPad Pro 13-inch (M5)" ./build.sh       # or an iPad — eyeball the device-adaptive layouts
xcrun simctl list devices available              # see all installed simulators
```

**See the simulator window** (`build.sh` boots the sim headless, so nothing shows until you open one):
```bash
open -a /Applications/Xcode.app/Contents/Applications/DeviceHub.app   # Xcode 27+: Simulator is gone, DeviceHub shows the sims
open -a Simulator                                # Xcode 26 and older (also ⌘-Tab → "Simulator")
```

**Stop the sound / app** (the arpeggio loops forever by design):
```bash
xcrun simctl terminate booted com.tinyjam.hello   # quit the app, keep the sim up
xcrun simctl shutdown booted                       # shut the whole simulator down
```
(`booted` = whichever sim `./build.sh` just launched — no need to know its name.)

**Take a screenshot anytime** (the app keeps running):
```bash
xcrun simctl io booted screenshot shot.png
```

## Run on a real iPhone

```bash
cd ios
./device.sh                      # build signed → install → launch on the connected iPhone
```

One-time setup: add your Apple ID in **Xcode → Settings → Accounts** (mints the signing cert),
`brew install ios-deploy`, and connect + unlock the phone. We use `ios-deploy` (not `devicectl`)
because CoreDevice doesn't enroll older devices (iOS 15) without a GUI step. First launch may need:
iPhone → Settings → General → VPN & Device Management → trust the "Apple Development" profile.

## Run the StoreKit tests yourself

Proves in-app purchases with **no Apple account and no network** (a local `Tinyjam.storekit`
config via the StoreKitTest framework):
```bash
cd ios
xcodebuild test -project TinyjamHello.xcodeproj -scheme TinyjamHello \
  -sdk iphonesimulator -destination 'platform=iOS Simulator,name=iPhone 16 Pro' \
  -derivedDataPath build-test CODE_SIGNING_ALLOWED=NO
```
Expect `Test Suite 'StoreTests' passed` (buys a rack → entitlement unlocks; master pass unlocks all).
(Swap the `name=` for one from `xcrun simctl list devices available`, or use `-destination 'id=<UDID>'`.
The AUv3 host test is the same command with `-only-testing:TinyjamHelloTests/AUHostTests`.)

> ⚠ **`-derivedDataPath build-test` IS NOT OPTIONAL — a shared one leaves an app that CRASHES AT
> LAUNCH.** `build.sh` uses `-derivedDataPath build`, and a `test` build embeds the XCTest and
> swift-testing frameworks into the very same `TinyjamHello.app`. The test runner injects
> `lib_TestingInterop.dylib` at launch; the **iOS 18.4 runtime does not ship it**, so the next plain
> `./build.sh` launches a contaminated bundle and dyld kills it before `main`:
> *"Library not loaded: @rpath/lib_TestingInterop.dylib … Termination Reason: DYLD, Library missing"*.
> It looks exactly like the app crashing, and nothing in it points at the test run that caused it
> (bit us 2026-08-14). If you hit it, the app is fine — delete the product and rebuild:
> `rm -rf build/Build/Products/Debug-iphonesimulator/TinyjamHello.app && ./build.sh`.

> ⚠ **NOT any installed sim, since the Xcode 26 upgrade (2026-07-06).** The **iOS 26 sim runtime killed
> in-app `SKTestSession`** — it now needs a real XCTest run context, not merely XCTest loaded, and dlopen
> tricks do not help (the 17.2 runtime was auto-deleted during the upgrade). `Store.swift` therefore SKIPS
> local IAP testing gracefully on iOS 26+, so a run on a 26 sim proves nothing about purchases while still
> reporting success. **The purchase dev-loop lives on an 18.x runtime:** install the iOS 18.4 runtime and
> use `DEVICE="iPhone 16 (18.4)" ./build.sh` — verified working 2026-07-06. Device IAP testing still waits
> on ASC IAP records (Monetization → In-App Purchases); the bundled `.storekit` only covers the sim.

## Files

- `project.yml` — the xcodegen spec; the **only** hand-edited project file. Add targets/sources here.
- `Sources/` — app source: `App.swift` (SwiftUI shell), `CanvasView.swift` (engine framebuffer →
  screen + touch), `AudioEngine.swift` (CoreAudio → the real `de_audio_render`), `engine.h` (the
  platform-seam decls the bridging header exposes to Swift), `Store.swift` + `tinyjam_store.h`
  (StoreKit 2 in-house bridge), `Tinyjam.storekit` (local IAP config), `save.{h,c}` + `Save.swift`
  (Documents-dir save layer), `Bridging-Header.h`. **`canvas.{h,c}` / `audio.{h,c}` are the spike
  stand-ins — excluded from the app now (the real engine replaced them); kept only for the AUv3 target.**
- `AU/` — the AUv3 instrument extension: `TinyjamAU.swift` (`AUAudioUnit` whose render block calls
  the shared C synth) + bridging header. Registration is generated into `AU/Info.plist` by xcodegen.
- `Tests/` — `StoreTests.swift` (headless IAP via SKTestSession), `SaveTests.swift` (save round-trip),
  `AppGroupTests.swift` (entitlement sharing), `AUHostTests.swift` (our own host: finds + renders the
  AUv3, no GarageBand/device needed).
- `build.sh` — the one-command run loop above.
- `history/` — committed milestone screenshots (the visual changelog; see `history/README.md`).
- `.gitignore` — the generated `*.xcodeproj/` and `build/` are never committed (regenerated by `build.sh`).

## Phase 2 — the real engine (omnichord), not the spike stand-ins

The app now hosts the **real dreamengine** (`runtime/studio.c` + `sound.h` + a cart), not the spike
stand-in `canvas.c`/`audio.c`. `./build.sh` first regenerates the cart (`build/cart.c` + data headers)
via `play.js`, then builds it into the app with `-DDE_NO_RAYLIB`. Swap the cart without touching code:

```bash
cd ios
CART=omnichord ./build.sh          # the default; any tools/carts/<name>.c works
SHOT=snap.png CART=tb303 ./build.sh # build a different cart's app + screenshot
RESIZABLE=1 CART=respond ./build.sh # device-adaptive: build the cart with -DDE_RESIZABLE so it
                                    # FILLS the device + reflows (else a fixed cart letterboxes at
                                    # its compile size). Needs "resizable":true intent in the cart's
                                    # layout; see docs/design/device-adaptive-layout.md (Phase 2).
```

`CanvasView` blits the engine's software framebuffer (`de_framebuffer()`, flipped — `sw_cbuf` is
bottom-up) and feeds UIKit touches to `de_touch_*`; `AudioEngine` pulls the real mixer
(`de_audio_render`). The desktop twin of this build is `../tools/build-nr.sh`.

**The AUv3 extension is a playable instrument rack** hosting the real engine (a separate cart —
`AU_CART`, default `epiano`, a keybed instrument). `AU/TinyjamAU.swift`'s render block parses the
host's MIDI event list → `de_midi_event()`, sample-clocks `de_frame()` (the cart's keybed plays the
notes), then pulls `de_audio_render()` — correct even under a host's offline render, and all on the
one audio thread (no MIDI-ring locking). Verified by `AUHostTests`: silent with no MIDI (peak 0.000),
then a host note-on → peak 0.106. Engine seam: `midi_input.h` exposes `de_midi_event`/`de_midi_bend`
under `DE_NO_RAYLIB` (portable host-feed, like the web bridge). Next: MIDI CC → cart knobs.

## Gotchas (hard-won — read before debugging these)

**`open -a Simulator` can launch the WRONG Xcode's Simulator and dyld-crash.** It picks up the stale
Xcode 15.1 copy left in `~/Downloads`; open the current Xcode's `Simulator.app` by full path instead
(`/Applications/Xcode26_6.app/Contents/Developer/Applications/Simulator.app`). Found 2026-07-06 alongside
the `SKTestSession` change above. **Xcode 27 has no `Simulator.app` at all** (not in
`Contents/Developer/Applications/`, which no longer exists): the sims are shown by
`Xcode.app/Contents/Applications/DeviceHub.app` (bundle id `com.apple.dt.Devices`). Found 2026-12-30.

- **A Swift collection shared between the main thread and a background `Task` = heap corruption, not
  a "tolerable race."** `Store.unlockedIDs` was a plain `static var Set<String>` read by the C
  entitlement gate every frame (main thread) while `refresh()` reassigned it from a StoreKit `Task`
  (background). A `Set`/`Dictionary`/`String` is a refcounted copy-on-write heap object — a read
  racing the write corrupts its storage refcount → **nano-zone heap corruption that aborts LATER at an
  unrelated `malloc`** (we saw it deep in CoreFoundation/UIAccessibility string formatting, on the buy
  screen, "instantly and randomly"). It never reproduced off-device (the desktop build stubs `Store_*`
  → no background thread). Fix: guard both sides with an `NSLock` and have the reader copy the set out
  under the lock (commit `07690c9b`). Rule: any `@_cdecl` bridge the C loop reads every frame must be
  a lock-guarded snapshot or a primitive, never a bare Swift collection.
- **Multi-cart app build:** `APP=tinyjam ./build.sh` (not `CART=`) builds the manifest app;
  `APP=tinyjam RESIZABLE=1 ./build.sh` makes it fill the device. `de_reflow` is **binary-wide**, so
  `RESIZABLE=1` makes *every* cart resizable — carts not written with `screen_w()`/`safe_rect()` render
  in the top-left band. Per-cart reflow is a backlog item (see device-adaptive-layout.md §2026-07-06).
- **Pixel chunkiness = `CanvasView.swift` `pixelChunk` (K).** The canvas reflows to `points / K`
  logical pixels (K=2 today) so pixels stay chunky-lo-fi + controls finger-sized instead of hi-res-tiny
  at 1pt/px. Safe-area insets are passed in the same `÷K` units. Why 2 (not 3): the fixed 8px font
  overflows a phone width at K=3.
- **Desktop-only:** dragging the cart *window* mid-playback freezes the music (macOS modal-resize loop
  blocks the main-thread transport; GLFW fires no callback during it — backed out, see
  device-adaptive-layout.md §2026-07-06). Does NOT affect iOS (rotation is one discrete `de_resize`).
- **`CompileAssetCatalog` fails for an arbitrary single cart** (`** BUILD FAILED ** … CompileAssetCatalog
  … Assets.xcassets`). `project.yml` sets `ASSETCATALOG_COMPILER_APPICON_NAME=AppIcon`, and despite the
  `optional: true` on the catalog source, **xcodegen still emits the reference** — so `actool` runs and
  HARD-fails when `gen/Assets.xcassets` is absent or has no `AppIcon` set (a minimal Contents.json is
  NOT enough — the named app icon must exist). Only `APP=<manifest>` builds with a manifest `icon` ever
  staged one. Fix (commit `56bcfdc2`): `build.sh`/`device.sh` stage `ios/default-icon.png` (a 1024,
  no-alpha placeholder) into a valid `AppIcon.appiconset` before `xcodegen` whenever one isn't already
  present, so `CART=<any>`, `EDITOR=1`, and icon-less apps all build. `gen/` is gitignored; the default
  icon is the only committed asset. A dev build just shows the placeholder icon (cosmetic).

## Status

Spike 0 (toolchain) ✅ · 1 (software-canvas render + inverted loop) ✅ · 2 (audio → CoreAudio) ✅ ·
3 (save → Documents dir) ✅ · 4 (StoreKit 2 + local config, headless) ✅ · 5 (App Group sharing) ✅ ·
6.5 (runs on a real iPhone, signed) ✅ · 7 (AUv3 extension, self-hosted render) ✅ ·
**8 (the REAL engine renders + sounds on iOS — Phase 2) ✅**. Optional remaining: 6 (CloudKit),
confirming a real third-party host, migrating the AUv3 off the stand-in arpeggio, and the on-device
renderer FPS measurement. Ladder + decisions in [`../docs/design/ios-plan.md`](../docs/design/ios-plan.md).
