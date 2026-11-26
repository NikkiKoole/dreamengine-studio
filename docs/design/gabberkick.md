# gabberkick: GABBERKIX's kick designer, rebuilt and measured

> **STATUS: SHIPPED (2026-11-26), the whole sound.** The `gabberkick` cart has all 118 of the device's
> sound parameters on 14 pages: SOURCE (RESAMPLE) → 909 → EQ → DIST1 → EQ2 → DIST2 → POST, the PUNCH with
> P.EQ, GROUP A, the SUB split, PERF, TOTAL, ENV and the master limiter, with dice, a beat, keys, transpose,
> MASTER volume and 16 presets. **Measured identical** to the device's own engine on all 18 reference
> kicks (§3). What is left is the device *around* the sound (§5).

## 1. What it is

[GABBERKIX](https://github.com/ejtb76/gabberkix) (Presethead, 2026, GPL-3.0) is a firmware for the
M-VAVE FM-1 that turns the box into a hardcore kick designer. No samples: a synthesized 909 (a sine
diving from a sweep to the root, a noise click, hold then decay) run through **extreme EQ in front of
distortion**, twice. The EQ picks what the distortion does, the distortion makes overtones, the next EQ
finds the sweet spots among them, the next distortion presses them together. EQs in a row are only one EQ;
the distortions between them make the variety. Its README is a complete design document. Read it first.

One cart, one honest core: this is exactly that.

## 2. How the cart works

- **The whole kick is rendered in cart C** (`render_kick`), one sample at a time, into a float buffer,
  then `sample_load()`ed into a sample slot and played by an `INSTR_SAMPLE` voice at its own speed.
  No engine change was needed.
- **Each pitch is its own render.** The 909's root moves while the sweep and decay keep their times,
  as on the FM-1; resampling a root kick would shorten it instead. Renders are cached per (version,
  semitone) in a ring of 6 slots, so the last kick finishes while the next loads.
- **64 samples of silence in front** of every kick: the sample voice fades in over its first ~1.1 ms
  (a declick), which would dull the 909's 1.2 ms click. The fade lands on the pad instead.
- **The punch is a second midbody**, started from the top at P.TUNE semitones, gated (P.HOLD, then
  P.DECAY to −60 dB), through P.EQ, a hard clip (P.DRV) and P.GAIN. Its source is this kick or a saved
  preset's midbody (`SRC` P1–P16; an empty slot falls back to this kick), so saving a preset bumps the
  render cache.
- **RESAMPLE** renders the SOURCE preset's whole kick once (its own source forced to the 909, its punch
  its own: one level deep) into a 1 s buffer **kept in 16 bits at ±4 full scale**, exactly as the device
  keeps it, so the chain that runs over it gets the same input to the bit. It is made again when that
  preset is saved anew. Turning SOURCE onto a preset blanks the chain (`kick_fresh`: EQs flat, no
  distortion, no punch, the groups and sub wires, the 909's envelope wide open) and UNDO takes it back.
- **ENV** is applied as a gain recomputed every 8 samples, on the same 8-sample grid the device uses.
  **PERF**'s DRIVE and LENGTH live in the midbody's coefficients, so a punch from SELF or from a preset
  hears them too, as on the device.
- **Presets are versioned.** The store keeps how many parameters it was saved with; a preset from before
  a layer existed loads with that layer as a straight wire (punch OFF, both clippers OFF at 0 dB), so it
  sounds as it did. Parameters are only ever appended (`P_V1` marks where the first presets ended).
- **One kick at a time.** Every ring slot chokes the others (a ~3 ms fade; the device fades the old
  kick over 1.5 ms).
- **Parameter names, units, ranges and defaults are the device's**, so `GAIN2.2=20 TYPE2=2` means the
  same kick to both. The code is ours (see §4).
- The beat is booked ahead on the sound clock (`schedule_at`), not fired from frames.
- Keys: `keybed.h` in unmanaged mode (`keybed_on_note`), so mouse, A–L row and MIDI all render a kick at
  the pressed pitch. G4 is the root; other octaves fold into one down or one up, as on the device.

## 3. How close it is: measured

`tools/ref-render/run.sh gabberkix` fetches GABBERKIX into `build/ref-render/` (gitignored, never
vendored) and builds `tools/ref-render/gkrender.c` (our driver) against **the device's own engine**. The
driver does what the device's app and render page do around the engine: preset slots, the SOURCE
resample, the punch's preset source. It renders the cart's `REFPRESETS` as slots 1.. and each `REFSET`
line (both read straight out of `tools/carts/gabberkick.c`, so the lists cannot drift). The cart built
with `-DGK_REFSET` loads the same presets and plays the same lines, one kick every 2 s, without the
limiter (the reference is taken before it too). Line syntax: `NAME=VALUE` in the device's names, `@N`
semitones, `~` = blank the chain as choosing a SOURCE does.

```bash
bash tools/ref-render/run.sh gabberkix
node tools/oneshot-compare.js --render gabberkick --spec tools/oneshot-specs/gabberkick.json --define GK_REFSET --frames 2250
```

Result on 2026-11-26, eighteen kicks, each from the device's own defaults (so line 0 is its default kick,
punch and both clippers included): the bare 909 (every layer wired off), each distortion type, biased
GABBER, the README's EQ example, a shaped sub, a fifth up, noise + big click + deep dive, a deep cut into
GABBER, the v1 knobs no other line touches (TUNE, HOLD, LEVEL, MIX1/2, OUT1, POST B), a shaped punch, group
A into SOFT, TOTAL into SOFT a minor third down, a four-point ENV, PERF (peaks, drive, length), a punch
from a preset, a preset resampled onto a blanked chain (PITCH, START, S.LEVEL, new distortion), and a
preset resampled under the whole default chain two semitones up:

| | |
|---|---|
| waveform correlation, onset-aligned | **1.00000** on all eighteen, lag 0 |
| residual after a gain fit | **−53 to −70 dB** below the kick (the 16-bit WAV floor) |
| each new layer's line vs the default kick | clearly different (−17 to +14 dB), so the match is not vacuous |
| body pitch (zero crossings, 100–300 ms) | identical to 0.01 Hz |
| energy bands 10/50/90 % | identical on 8 of the first 9 (measured before the punch landed) |

Two things that look like differences and are not:

- **Ours is 10.97 dB quieter**, the same on every kick: the engine's sample-voice playback gain, the
  headroom every cart gets. It is not in the DSP.
- **oneshot-compare's `pitch` column reads ours ~2 % sharp.** It is the coarse FFT bin, not the kick;
  the zero-crossing pitch is identical. Trust the correlation.

The correlation check itself is a ten-line onset-align + gain-fit script that lived in the session
scratchpad. If the comparison is needed often, it belongs in `oneshot-compare` as a `--corr` column.

## 4. The licence line

GABBERKIX is **GPL-3.0**. Nothing of its code is in this repo: the cart is written in our own words from
the README's published design plus standard, public DSP (Simper's trapezoidal SVF, tanh/hard clip, a
Linkwitz-Riley split, a peak limiter). It uses the same numbers (ranges, defaults, the GABBER shaper's
constants, the dice's ranges) because "real close" means the same kick. Its renderer is only ever built
under `build/` as a measuring instrument, like STK and Open303 in `ref-render/`. Credit is in the cart's
`homage`. Before copying more, re-read this paragraph.

## 5. Not done yet (the ledger)

Tick items off here as they land; this is the list for the next session.

**The sound** (all of it, 2026-11-26)
- [x] **PUNCH** (PNCH + P.EQ), **GROUP A**, **TOTAL**, **ENV**, **PERF**, **SRC / RESAMPLE**, each
      measured identical (§3), the punch-from-a-preset case included.
- [x] The dice's punch half; TOTAL and PERF reset per throw; ENV and SOURCE kept, as on the device.
- [ ] The **dice** draws its numbers from our own random sequence, so a throw is never the same kick as
      the device's throw. The ranges are the device's.

**Behaviour that differs by construction**
- [ ] **Each kick starts from a silent chain.** On the device the EQ filters and the limiter keep ringing
      into the next kick; here every kick is its own render and the old one is choked. Inaudible at sane
      tempos with short kicks; at 300 BPM with a 4 s decay the device's version would smear differently.
- [ ] **Parameter changes land on the next kick**, not mid-kick (the device's chain follows the knobs at
      once). A knob swept during a long kick shows the difference. **PERF is where this is felt**: it is
      the page made to be swept while the beat runs, and here a sweep moves in steps of one beat. Fixing it
      means rendering the kick in blocks while it plays (a cart-owned audio stream) instead of whole.
- [ ] SOURCE is a knob over all 16 slots (an empty one shows `P3?` and plays the 909); the device skips
      empty slots and says "SAVE + KEY FIRST" when none exist. Our SRC page says the same in its picture.
- [ ] Output is 11 dB under the device's level (§3). MASTER (on the TOTAL page, 0–100 %, not saved in a
      preset) can only turn it down. If carts start being compared by loudness, decide
      whether a kick cart should claim that headroom back.

**The device around the sound (probably never all of it)**
- [ ] MIDI clock follow (DLL-smoothed) and send; Start/Continue/Stop; THRU; the MIDI channel setting; the
      Bluetooth connections page. dreamengine has MIDI clock plumbing (`sync-spike/`), not wired here.
- [ ] Preset backup file and the render-to-WAV/AIFF page (we could do `.gkbk` import so a device user's
      presets open here: the format is fm1-base's backup).
- [ ] The splash, the PLAY-key light, the dim/bright preset-key lights while SEL/SAVE is held.
- [x] Every page's picture (2026-11-26).

**Cart chores**
- [ ] Reflow for phones (`resizable` + `safe_rect`); it is a fixed 320×200 face, and 14 tabs at 15 px
      are already the limit of that width.
- [ ] A `tools/clips/gabberkick/` demo track (beat + a few dice throws).
- [ ] The EQ band dots could be dragged (freq × gain) instead of only picked.
