# Instrument recipes — the grabbable-patch palette

The supply-side companion to [`instrument-presets.md`](instrument-presets.md). Together
the two files cover both ends of the same trade:

- **[`instrument-presets.md`](instrument-presets.md) + [`radio-voices.md`](radio-voices.md)
  = the demand side** — what the 20 radio stations *use*: the named voices each station
  hand-builds in its `init()`, charted per station, so a shared sound becomes visible on
  one page.
- **`instrument-recipes.md` (this file) = the supply side** — what instrument recipes are
  *available to grab right now*, across the showcase carts, the Roland/classic drum machines,
  the whimsical instruments, and the synth playgrounds. **The showcase carts ARE the de-facto
  preset library** — `mallet.c`'s `PRESET[3]` "vibes" *is* the radio's vibes, `organ.c`'s
  registrations *are* the reggae chop, `moog.c`'s signal path *is* carlos's fat Moog. This
  file indexes every such recipe at its source so the next station builder can shop the
  shelf instead of re-deriving a Wurlitzer from scratch.

A **recipe** here is one cart's complete patch for an `INSTR_*` engine: the `instrument()`
ADSR, any filter/drive, and the `harmonics/timbre/morph` macros (the three universal knobs
on the modeled engines). Unlike the demand side, recipes are *not* deduplicated by sharing
tier — the point is the catalog of what exists, organized by **engine**, so you can see
every way each engine has been voiced.

**Recipe shorthand** is the same legend as
[`instrument-presets.md` → "How to read an entry"](instrument-presets.md): `A/D/R` in ms,
`S` = sustain 0–7; `LP/HP/BP n/q` = filter pass at *n* Hz, resonance *q*; `h/t/m` =
`harmonics/timbre/morph` (0–1); `drive`, `pitch-env`, `cut-env` from `instrument_drive` /
`instrument_env`. Not duplicated here.

> The modeled engines (`PLUCK`, `GUITAR`, `MALLET`, `FM`, `EPIANO`, `ORGAN`, `PD`,
> `MEMBRANE`, `REED`, `PIPE`, `BOWED`, `PIANO`, `VOICE`) each ship one showcase cart whose
> presets are baked **macro positions** on a shared base `instrument()` — the cart is the
> engine's tuning rig. The raw-wave and drawn-wave recipes (last two sections) instead vary
> the *waveform* and full ADSR/filter per voice. Drum-machine voices live under whichever
> engine synthesizes them, **labeled by machine** (808 / 909 / CR-78).

---

## INSTR_PLUCK — Karplus-Strong string

| name | source cart | recipe | character |
|---|---|---|---|
| pluck/default | pluck.c (showcase) | A1 D0 S7 R1200 · h0.5 t0.55 m0.35 | Default ring/brightness/pick-position; the cart is an interactive explorer (no PRESET array), this is the boot knob state. |
| pluck/guitar | spacecho | A1 D0 S7 R150 · h0.72 t0.55 | Bright plucked string with good ring, feeding the RE-201 tape-echo chamber (the effect *is* the instrument). |

> **Cross-ref:** the PLUCK guitars on the radio (`pluck/strat-stab`, `pluck/jangle-guitar`,
> `pluck/nylon-guitar`, `pluck/krieger-guitar`, `pluck/archtop`…) are all hand-rolled
> per-station, not lifted from pluck.c — but pluck.c is the engine's reference rig. The
> macro space pluck.c exposes (ring/brightness/pick-position) is exactly the three knobs
> those station voices bend.

## INSTR_GUITAR — Karplus-Strong string + resonant body

All from **guitar.c** (showcase), same base `A1 D0 S7 R1200`; presets vary only the three
macros. Gate is dynamic: `600ms + (1−morph)² · 14000ms`.

| name | source cart | recipe | character |
|---|---|---|---|
| guitar/harp | guitar.c | h0.05 t0.55 m0.05 · gate~14.6s | Open clear KS, minimal body, long ring — a harp. |
| guitar/nylon | guitar.c | h0.45 t0.20 m0.22 · gate~10.4s | Mid-resonance warm nylon acoustic, dark, gentle mute. |
| guitar/steel | guitar.c | h0.55 t0.70 m0.20 · gate~10.6s | Bright steel-string acoustic, resonant box, medium decay. |
| guitar/banjo | guitar.c | h0.95 t0.85 m0.45 · gate~6.0s | Bright percussive banjo, high resonance, short twangy decay. |
| guitar/koto | guitar.c | h0.80 t0.90 m0.28 · gate~9.5s | Bright Japanese koto, high resonance, long ring, light mute. |
| guitar/uke | guitar.c | h0.60 t0.40 m0.42 · gate~6.8s | Warm small-bodied ukulele, moderate resonance, shorter decay. |
| guitar/pizz | guitar.c | h0.20 t0.60 m0.85 · gate~0.97s | Tight muted pizzicato, minimal body, heavy mute, quick stop. |
| guitar/oud | guitar.c | h0.50 t0.20 m0.55 · gate~4.4s | Dark resonant Middle-Eastern oud, warm timbre, short decay. |
| guitar/mistress | mistress.c | h0.55 t0.70 · A2 R600 · **through `flanger()`** | Bright steel-string strummed into the master flanger — the source isn't the point, the swept comb is. mistress.c exists to show `flanger()`; the guitar is a clean broadband source for it. |
| guitar/combo | combo.c | h0.55 t0.30–0.75 m0.20 · A1 R1200 · **into the amp bundle** | A steel-ish string feeding the combo amp's pinned output stage; `timbre` shifts per voicing (steel 0.75 → nylon 0.30). The character lives in the amp recipe (`drive`+`DRIVE_*`+`eq`+`glue`), not the string — see [`effects-recipes.md` → "amp / cab"](effects-recipes.md). |

> The body-resonance macro (`harmonics`: open/harp→banjo) is what `INSTR_GUITAR` adds over
> `INSTR_PLUCK`. No longer an untapped shelf: `afrobeat` (interlocking rhythm guitars), `air`
> (nylon), and `mariachi` (vihuela / guitarra / guitarrón — one engine, three registers) all
> reach it now. These eight are still the reference rig.

## INSTR_FM4 — four-operator FM

All from **fm4op.c** (showcase). A DX patch is macros + an ADSR (the engine does not
bake amplitude). Two mappings stay live (`MODE_FM4_MAP`): recommended
(voicing / brightness / feedback) and alt (algorithm / brightness / feedback, ratios
from `MODE_FM4_R0..R3`). The `h/t/m` below are the **recommended** triple.

| name | source cart | recipe | character |
|---|---|---|---|
| fm4op/tine | fm4op.c (showcase) | A2 D400 S3 R600 · h0.06 t0.45 m0.10 | DX tine epiano — two 2-op pairs, 14:1 ping + 1:1 body. |
| fm4op/bell | fm4op.c | h0.19 t0.60 m0.15 | Tube bell — √2 pairs (STK TubeBell / TX81Z alg 5). Inharmonic. |
| fm4op/metal | fm4op.c | h0.31 t0.85 m0.55 | 4-stack, 3.5 + √2 + 2.414 — clangorous, no common fundamental. |
| fm4op/brass | fm4op.c | A~70 D~200 S6 R~180 · h0.44 t0.90 m0.40 | Unison 1:1 stack; the slow attack IS the brass. |
| fm4op/bass | fm4op.c | h0.56 t0.70 m0.25 | Sub-octave 2-op + two sines. |
| fm4op/wood | fm4op.c | h0.69 t0.40 m0.12 | Milder additive-ish wood. |
| fm4op/glass | fm4op.c | h0.81 t0.55 m0.20 | One modulator, three carriers; 2.414 / 3.5 / φ. |
| fm4op/organ | fm4op.c | h0.94 t0.35 m0.05 | Four parallel sines, Hammond-ish footages. |

> The named instruments are knob positions, same as fm.c / modal.c. If pressing "bell"
> does not sound like a tube bell, the mapping is wrong, not the preset. Toggle A/B
> in the cart and judge both routes before freezing one.
>
> Linux DE_NO_RAYLIB proof (no Raylib / no window):
> `bash tools/clips/fm4op/render-nr.sh [/opt/cursor/artifacts]` (six clips: tine /
> bell / brass / map-a / map-b / walk). Mac: `node tools/play.js fm4op script
> tools/clips/fm4op/01-tine.script --headless --frames 180 --wav out.wav`.
> Phone/gallery: `fm4op` is in `.github/publish-carts.txt`; live URL plan
> `https://mipolai.com/dreamengine/fm4op/`. From a machine that can publish:
> `node tools/build-site.js fm4op` then the `site/` push in `tools/publish-cart.sh`.

## INSTR_MODAL — exciter into resonator

All from **modal.c** (showcase). Same base `A1 D0 S7 R1600`; presets vary the three macros
plus `MODE_MODAL_*`. Two mappings stay live (`MODE_MODAL_MAP`): recommended
(geometry / material / exciter) and Elements (geometry / brightness / damping, exciter
from `MODE_MODAL_EXCITE`). The `h/t/m` below are the **recommended** triple.

| name | source cart | recipe | character |
|---|---|---|---|
| modal/marimba | modal.c (showcase) | h0.62 t0.22 m0.06 · pos0.32 dir0.12 modes0.25 | Wooden bar, strike, 6 modes — the mallet-gap this engine exists to cover. |
| modal/bowl | modal.c | h0.92 t0.12 m0.10 · pos0.55 dir0.08 modes0.75 | Glass / singing bowl, high inharmonicity, long ring. |
| modal/steel | modal.c | h0.18 t0.32 m0.12 · pos0.48 dir0.18 modes0.50 | Steel drum — plate geometry, strike bite from direct gain. |
| modal/tube | modal.c | h0.72 t0.38 m0.48 · pos0.22 dir0.05 modes0.40 | Stopped tube / blown bar — blow exciter, additive-ish sustain. |
| modal/bowed | modal.c | h0.88 t0.18 m0.92 · pos0.60 dir0.10 modes0.65 | Bowed glass — continuous friction (scratch→tone) into a bell bank, not a strike + ding. |
| modal/breath | modal.c | h0.38 t0.55 m0.50 · pos0.20 dir0.22 modes0.15 | Tuned noise / chiff — blow into a few string modes. |

> The named instruments are knob positions, same as mallet.c. If pressing "bowl" does not
> sound like a glass bowl, the mapping is wrong, not the preset. Toggle A/B in the cart
> and judge both routes before freezing one.
>
> Linux DE_NO_RAYLIB proof (no Raylib / no window):
> `bash tools/clips/modal/render-nr.sh [/opt/cursor/artifacts]` (six clips: strike /
> blow / bow / map-a / map-b / walk). Mac: `node tools/play.js modal script
> tools/clips/modal/01-marimba-strike.script --headless --frames 180 --wav out.wav`.
> Phone/gallery: `modal` is in `.github/publish-carts.txt`; live URL plan
> `https://mipolai.com/dreamengine/modal/`. From a machine that can publish:
> `node tools/build-site.js modal` then the `site/` push in `tools/publish-cart.sh`.

## INSTR_WAVESCAN — a scanned table bank into a low-pass gate

From **wavescan.c** (showcase; [plinky-harvest](../design/plinky-harvest.md) §3). `h` = SCAN through the
twelve cycles (continuous: shape k sits at `k / 11`, between two it crossfades), `t` = SPREAD (four
oscillators ±0.125 st), `m` = GATE (cutoff follows the envelope). `res / nz / iv` are
`MODE_WAVESCAN_RES / NOISE / INTERVAL` (`iv` = `0.5 + semitones / 24`). The gate only reads as a
"plonk" when the ENVELOPE moves, so give it a real decay and a low sustain. Default macros peak at the
library median (−15.1 dBFS).

| name | source cart | recipe | character |
|---|---|---|---|
| wavescan/plonk | wavescan.c (showcase) | `A2 D420 S2 R520` · h0.40 t0.35 m0.85 · res0.25 nz0.15 iv0.5 | The cart's boot voice: between FM and square, bright on the strike and darkening as it fades. |
| wavescan/glass fifths | wavescan.c | `A2 D420 S2 R520` · h0.18 t0.20 m1.0 · res0.5 iv0.792 (+5th) | Folded sines with a fifth stacked on: a resonant, bell-ish chord from one key. |
| wavescan/buzz pad | wavescan.c | `A300 D0 S7 R900` · h0.95 t0.8 m0.0 · iv0.0 (−oct) | The noise-cycle end with the gate off: a wide, held, gritty drone with an octave under it. |
| wavescan/sine pluck | wavescan.c (SCAN + SPREAD to 0) | `A2 D420 S2 R520` · h0.0 t0.0 m1.0 | A pure sine through the gate: the softest marimba-like plonk the engine makes. |

## INSTR_GRAIN — a granular voice per note

From **grainstrings.c** (showcase; [plinky-harvest](../design/plinky-harvest.md) §4.1). Needs a buffer:
`instrument_sample(slot, sample_slot, root)` (+ `instrument_sample_region` for a chop). `h` = POSITION in
the region (set it on the SLOT before `note_on`, then ride `note_harmonics(handle, x)` to scrub), `t` =
SIZE (5 ms … 1 s; 0.5 = 70 ms), `m` = SPEED (0 frozen, 0.5 original, 1 double). `sc / dt / rev` are
`MODE_GRAIN_SCATTER / DETUNE / REVERSE`. A soft attack (≥ 20 ms) hides the first grain's start. At `m0.5`,
no scatter/detune, on the root note, it plays the region back as a plain loop (grain-check T1).

| name | source cart | recipe | character |
|---|---|---|---|
| grain/drift | grainstrings.c (showcase) | `A40 D0 S7 R600` · t0.55 m0.12 · sc0.2 | The cart's default: big grains creeping slowly through a sung chord, a gentle smear. |
| grain/freeze chord | grainstrings.c | `A40 D0 S7 R600` · h<any> t0.6 m0.0 | SPEED down: one instant held still; three strings = one moment of a voice as a chord. |
| grain/shimmer | grainstrings.c | `A40 D0 S7 R600` · t0.45 m0.1 · sc0.5 dt0.45 | Scatter + upward detune: the sound breaks into a glittering cloud of upper pitches. |
| grain/buzz | grainstrings.c | `A20 D0 S7 R300` · t0.05 m0.5 | Tiny grains (≈7 ms) at normal speed: the source turns into a pitched, reedy buzz. |
| grain/backwards | grainstrings.c | `A40 D0 S7 R600` · t0.5 m0.5 · rev1 | Grains and playhead running backward: a sung phrase sucked back in. |

## INSTR_SINTER — synthetic percussion

All from **sintered.c** (showcase). Base `A0 D0 S7 R20` and a hit() longer than the voice's own
length (`.018 + decay² × tail`; the cart uses its render length + 30 ms). `h` picks the MODEL (aim at
the detent centre, `(model + 0.5) / 6`), `t` = MOD, `m` = C; `a / b / mo / dec` are
`MODE_SINTER_A / B / MOTION / DECAY`. Trimmed per model to -12 dBFS at these defaults; knobs move
the level on purpose (MOD and C drive into tanh).

| name | source cart | recipe | character |
|---|---|---|---|
| sinter/knot kick | sintered.c (showcase) | h0.08 t0.55 m0.20 · a0.35 b0.30 mo0.85 dec0.40 · note 36 | Phase-modulated sine that snaps at the start; low fold keeps it a kick. |
| sinter/shard snare | sintered.c | h0.25 t0.45 m0.35 · a0.62 b0.40 mo0.70 dec0.30 · note 51 | Folded two-osc sum with feedback teeth: a crunchy, pitched snare. |
| sinter/burst hat | sintered.c | h0.42 t0.40 m0.15 · a0.85 b0.10 mo0.80 dec0.18 · note 72 | Mostly bright noise; `a` toward 0 turns it into tone. |
| sinter/comb clank | sintered.c | h0.58 t0.50 m0.70 · a0.30 b0.30 mo0.65 dec0.35 · note 48 | A short comb line fed by both oscillators: metallic, resonant, the longest tail. |
| sinter/logic blip | sintered.c | h0.75 t0.60 m0.25 · a0.40 b0.10 mo0.50 dec0.20 · note 66 | XOR of the quantised pair, chip-bitcrush percussion; `b` picks the op. |
| sinter/melt tom | sintered.c | h0.92 t0.45 m0.40 · a0.45 b0.35 mo0.30 dec0.45 · note 42 | FM-warped oscillator with a slow swell: a bending, liquid tom. |

## INSTR_METAL — the six-square metal bank

All from **bogie.c** (showcase). Base `A0 D0 S7 R30` and a hit() longer than the longest
lifetime (the lifetimes end the note, the ADSR just passes it). `h` = tone (0 hat ratios → 1
cymbal ratios, noise brighter with it), `t` = noise mix, `m` = STAGGER direction (0 lows live
longest = the 808 cymbal, 0.5 one lifetime = the chord, 1 highs live longest = Bogie);
`dec / spr` = `MODE_METAL_DECAY / SPREAD`. Mode 0 sits at f0 × 1.18, so the note IS the bank's
base: a hat wants ~A3..C4, a cymbal ~C4..E4. Put the onset sweep on `instrument_env(ENV_PITCH)`
and any highpass on `instrument_filter`.

| name | source cart | recipe | character |
|---|---|---|---|
| metal/closed hat | bogie.c (showcase) | h0.45 t0.55 m0.85 · dec0.20 spr0.20 · note 57..60, hit 150 ms · pitch env +1.4 st over 80 ms · HPF 700 Hz | The 808 closed hat with lifetimes: at this short a decay the six modes nearly share one, so it is a 40 ms chord with bright noise on top. |
| metal/open hat | bogie.c | h0.45 t0.55 m0.85 · dec0.55 spr0.20 · note 57..60, hit 600 ms | The row-2 sound: the lows die first and the tail brightens. Choke it from the closed hat (instrument_choke). |
| metal/cymbal | bogie.c | h0.50 t0.45 m0.85 · dec0.70 spr0.25 · note 62..66, hit 1500 ms | Bogie's cymbal, tail brightening. |
| metal/808 cymbal | bogie.c | same, m0.15 | Same bank, stagger flipped: the lows carry the tail and it darkens, Synth Secrets' description of the real 808 cymbal's band decays. |
| metal/chord | bogie.c | same, m0.50 | One lifetime for all six: what tr808.h's hat is today. Keep it as the control when judging the other two. |
| metal/bell | bogie.c | h0.9 t0.05 m0.3 · dec0.9 spr0.6 · note 72, hit 3 s | Not a drum: cymbal ratios spread wide, almost no noise, a long slow-darkening ring. |

> **⚠ These are 808-style cymbals. For an ACOUSTIC kit, do not copy their filter.** METAL's built-in
> bright noise sits at **15-20 kHz**, and a high-pass (as above) keeps exactly that: drumhand's cymbals,
> built from these rows, measured as hiss (its crash 3-20 kHz, flatness 0.82; a real 18" crash is
> 3.5/4.7/7.7 kHz, 10/50/90% energy). For acoustic cymbals **LOW-pass** and place the bank by NOTE
> (mode 0 = f0 × 1.18). What worked against CC0 recordings (`tools/oneshot-compare.js`, refs via
> `tools/fetch-refs.js`), all in `drumhand.c` with the numbers:
> - **hats**: h0.70 t0.85 m0.85 · LP 12.5 kHz/4 · tip note 81, shank 84 (a real shank is the BRIGHTER one)
> - **crash**: h0.55 t0.30 m0.30 · dec0.68 spr0.15 · LP 8.5 kHz/4 · note 100
> - **ride**: ONE bank cannot do it (its six squares fill 0.65-2.7 kHz, where a ride is nearly empty), so
>   two voices per stroke: METAL shimmer at note 110 (t0.15, LP 11 kHz) + a MODAL plate body ~590 Hz,
>   both D45 S4 for the stick's hit. The bell: METAL spr0 through BAND 3.4 kHz/10, note 88
> - **ride, MEASURED (2026-11-06, drumhand K)**: the realistic route. `INSTR_MODAL` 0/0/7/2000, mono,
>   `instrument_modes` = the recorded ride's 400 strongest modes with their measured phases +
>   `instrument_modes_noise` = 12 half-octave washes + 5 ticks (all from `tools/mode-extract.py`), HP 180
>   res 4 + `instrument_fx_filter` HP 180, level .316. Per stroke: harmonics +0.45×spot (where the stick
>   lands), timbre +0.4×(force-0.68). A single hit within ~1-4 dB of the recording per octave over 3 s. Guide: [tuning-drum-voices.md](tuning-drum-voices.md) "Taking a cymbal's modes"
> - **every cymbal `instrument_mono`**: one physical cymbal = one voice. As separate voices, eighth-note
>   ride strokes stacked into a pulsing drone (heard as "a train locomotive")
> - **pick the reference by ear first**: matched to a dark "wash" ride, the ride came out all body, no ping

> Measured on single hits (wav-envelope, 60 ms windows): with noise at 0 the bank's brightness
> RISES across the decay at m0.85 (0.33 → 0.44) and FALLS at m0.15 (0.30 → 0.20); with noise on,
> the noise (on the base lifetime) shapes the first ~100 ms and the bank the rest. The shipped
> tr808.h open hat reads the same brightness in every window.

## INSTR_MME — the multi modulation engine

All from **mme.c** (showcase). Base `A3 D0 S7 R220` (a held voice). `h` picks the MODEL
(7 detents: aim at the detent centre, `(model + 0.5) / 7`), `t` = amount, `m` = flow;
`fb / sh / pair / iv` are `MODE_MME_FEEDBACK / SHAPER / PAIR / INTERVAL`. Every model is trimmed
to the same peak in the engine, so these differ in character, not level.

| name | source cart | recipe | character |
|---|---|---|---|
| mme/ring bass | mme.c (showcase) | h0.07 t0.55 m0.15 · fb0.25 sh0 pair sin/sin iv0.5 | Diode ring on two sines: the analog path is a hard-railed square-ish growl; flow toward 1 softens it into the digital ring. |
| mme/fold | mme.c | h0.21 t0.6 m0.5 · fb0.3 sh0.2 pair tri/sin iv0.5 | Wavefolder brass; amount is the fold gain. |
| mme/vpm lead | mme.c | h0.5 t0.5 m0.5 · fb0.25 sh0 pair sin/sin iv0.5 | Phase modulation both ways, flow crossfades which oscillator is the carrier. The default patch. |
| mme/sync | mme.c | h0.64 t0.8 m0.3 · fb0.2 sh0 pair saw/tri iv0.62 | Hard sync: amount is how hard B resets, flow is where in its cycle it lands. |
| mme/logic | mme.c | h0.78 t0.7 m0.2 · fb0.4 sh0.3 pair sq/sq iv0.75 | 16-bit XOR of the two oscillators, flow toward 1 becomes a comparator. Chip-noise. |
| mme/vocode pad | mme.c | h0.93 t0.6 m0.5 · fb0.15 sh0 pair sin/sq iv0.5 | B's band envelopes gate A through 20 bands; flow shifts the bank. The softest model. |

> Feedback past ~0.65 is squared into deliberately ugly territory but never collapses: the
> reinjected signal is DC-blocked. Press E in the cart to hear the same knobs on the cart-land
> reference render the engine was written from.

## INSTR_MALLET — modal struck bar

| name | source cart | recipe | character |
|---|---|---|---|
| mallet/marimba | mallet.c (showcase) | A1 D0 S7 R1200 · h0.00 t0.45 m0.35 | Bright wooden struck bar, warm mellow marimba. |
| mallet/xylophone | mallet.c | h0.15 t0.80 m0.15 | Dry percussive click, hard bright xylophone attack. |
| mallet/celesta | mallet.c | h0.50 t0.55 m0.45 | Glass-like shimmer, metallic bar, moderate sustain. |
| mallet/vibraphone | mallet.c | h0.25 t0.50 m0.90 | Spinning vibe motor, long rich sustain with modulation. |
| mallet/glockenspiel | mallet.c | h0.90 t0.85 m0.60 | Bright metallic bell, high partials, steady ring. |
| handpan/ring | handpan.c (whimsical) | A1 D0 S7 R1400 · h0.55 m0.72 | Steel hang-drum field — warm, metallic, long ring; per-strike offset (0.14–0.72) sweeps soft palm thump → bright ping. |
| handpan/tok | handpan.c | A1 D0 S5 R200 · h0.32 t0.85 m0.05 | Dry woody shoulder strike on bare steel — percussive tick, bone-dry. |
| mallet/struck | mt70.c (showcase) | A1 D0 S7 R1200 · no filter | Alternate engine for mt70's struck presets (VIBES/CHIME/BELLS/CELSTA/BANJO) via the SRC control. |

> **Cross-ref (the catalog's clearest copy-propagation case):** mallet.c's `PRESET[3]`
> "vibraphone" (`h0.25 t0.50 m0.90`, key 4) is the source of the radio's shared
> `mallet/vibes` — lowend, motorik, and cocktail all hand-copy these exact macros (see
> [`instrument-presets.md` → mallet/vibes](instrument-presets.md)). `PRESET[2]` "celesta"
> is lifted directly into exotica's bell chair (`mallet/celesta`). The default-MALLET
> `hit()` (no macros) also backs `multitouch`'s touch-paint pings.

## INSTR_FM — 2-op DX-style FM

All from **fm.c** (showcase): a DX-FM rig where each preset is 3 macros (harmonics ratio,
timbre brightness, morph feedback) + a separate ADSR. The 1:1 detent carries a built-in DX
tine harmonic.

| name | source cart | recipe | character |
|---|---|---|---|
| fm/epiano | fm.c | A2 D703 S3 R351 · h0.15 t0.45 m0.10 | DX E-piano, bright strike + mellow tail, 1:1.5 ratio with a singing tine. |
| fm/bell | fm.c | A1 D894 S2 R596 · h0.55 t0.60 m0.15 | Bright bell, long resonant decay, 1:3.5 ratio (inharmonic sidebands). |
| fm/bass | fm.c | A1 D245 S5 R121 · h0.00 t0.75 m0.30 | Punchy sub-ratio carrier, bright mod, feedback growl, no tine. |
| fm/brass | fm.c | A70 D204 S6 R184 · h0.15 t0.90 m0.45 | Slow brass swell (70ms attack lets the brass speak), bright peak then mellow. |
| fm/clang | fm.c | A1 D609 S2 R395 · h0.55 t0.95 m0.95 | Bell detent (1:3.5) cranked to extreme brightness + feedback — metallic clang. |

> **Cross-ref:** the radio's FM voices (`fm/rhodes` yacht, `fm/brass-stab` italo,
> `fm/ostinato-bass` addis, `fm/glass-bell`/`fm/finger-cymbal` exotica) are hand-built but
> map cleanly onto these five archetypes — `fm/epiano` is the Rhodes-detent shelf,
> `fm/bell`/`fm/clang` the bell/cymbal shelf, `fm/bass` the bass shelf. The 909's hats are
> also FM (see INSTR_FM under tr909, below).

**FM percussion kit** — from **fmbox.c** (the Elektron Model:Cycles reimagined): the SAME
`INSTR_FM` engine voiced as six drum "machines" via the three macros + a per-note pitch-env, all
on `instrument(slot, INSTR_FM, 0, 120, 0, R)` with the gate length set per hit. `fm/snare` is the
genuine new recipe (the brief's predicted gap) — an FM body layered with an `INSTR_NOISE` crack; no
other cart pairs FM with a noise layer.

| name | source cart | recipe | character |
|---|---|---|---|
| fm/kick | fmbox.c | R60 · h0.02 t0.15 m0.10 · pitch-env +27st→note, MIDI~32 | Sub-ratio FM kick; the hard downward pitch blip is the donk. |
| fm/snare | fmbox.c | R50 · h0.45 t0.80 m0.55 + INSTR_NOISE (BAND 1900/3) crack | Bright FM body under a band-passed noise snap — the new gap. |
| fm/metal | fmbox.c | R320 · h0.62 t0.85 m0.20 · long gate | Inharmonic ringing accent (off-integer ratio) — the metallic soul. |
| fm/perc | fmbox.c | R80 · h0.40 t0.55 m0.10 · pitch-env, short gate | Tuned glassy blip / tom, dry and short. |
| fm/tone | fmbox.c | R140 · h0.15 t0.45 m0.20 · MIDI~39 | Round low-ratio FM bass/lead — the melodic machine. |
| fm/chord | fmbox.c | R180 · h0.15 t0.50 m0.15 · root+3+7 triad | FM epiano-ish stab, the one polyphonic machine. |

> **Cross-ref:** these overlap the fm.c archetypes on purpose — `fm/metal` is `fm/bell`/`fm/clang`
> voiced short, `fm/kick`/`fm/tone` sit on the `fm/bass` sub-ratio shelf, `fm/chord` on `fm/epiano`.
> The genuinely new one is `fm/snare` (FM + noise). What makes fmbox distinct is per-STEP macro
> moves (p-locks) + conditional trigs, not the base voices — see
> [`../design/fmbox-blind-brief.md`](../design/fmbox-blind-brief.md).

## INSTR_EPIANO — electric-piano (Rhodes/Wurli/Clav models)

All from **epiano** (showcase), same base `A1 D0 S7 R1500`; the harmonics macro picks the
model (Rhodes 0.15 / Wurli 0.50 / Clav 0.85), plus WAH and TREMOLO modulation.

> ⚠ **Temporary — the TREM/WAH columns are provisional.** The tremolo and auto-wah baked
> into these presets are a stopgap living *inside* the instrument. They're slated to move to
> the planned **effects bus**; once that lands they may be **removed** from these recipes (the
> dry patch is just the macros + ADSR — the wobble/vowel-sweep becomes a bus send). Don't
> treat the `TREM`/`WAH` parts as a permanent property of the epiano recipes.

| name | source cart | recipe | character |
|---|---|---|---|
| epiano/rhodes | epiano | h0.15 t0.30 m0.25 · TREM 5Hz/35% | Warm suitcase Rhodes with classic volume wobble, clean fundamental. |
| epiano/rho-brite | epiano | h0.15 t0.78 m0.55 · TREM 5Hz/30% | Bright stage Rhodes with snap and bark, hard hammer. |
| epiano/suitcase | epiano | h0.15 t0.20 m0.12 · TREM 5Hz/45% deep | Mellow clean long-ring suitcase, deep tremolo, vintage. |
| epiano/wurli | epiano | h0.50 t0.35 m0.30 · TREM 5Hz/50% | Soul-ballad Wurlitzer, deeper amp wobble than Rhodes. |
| epiano/wur-buzz | epiano | h0.50 t0.66 m0.82 · WAH (BP 1300Hz, LFO 7.5Hz) · TREM 5Hz/55% | Cranked reed Wurli with auto-wah vowel sweep + heavy tremolo. |
| epiano/clav | epiano | h0.85 t0.75 m0.55 · WAH env (LP 500Hz, A2/R110ms → 2800Hz) · no TREM | Funky bridge-pickup Clavinet with fast env-wah quack. |

> **Cross-ref:** the radio voices its Rhodes/Wurli on `INSTR_EPIANO` too —
> `epiano/rhodes-detent` (italo) and `epiano/wurli-comp` (addis) are the station-side
> equivalents of `epiano/rhodes` and `epiano/wurli`. yacht instead fakes its Rhodes on
> `INSTR_FM` (`fm/rhodes`); lowend fakes one on TRI (`tri/tremolo-rhodes`). epiano's six
> presets are the modeled reference.

## INSTR_ORGAN — tonewheel drawbar

All from **organ.c** (showcase), same base `A1 D0 S7 R200`; eight registrations vary
`h/t/m` + drive, plus three Leslie rotor recipes layered on every note.

| name | source cart | recipe | character |
|---|---|---|---|
| organ/reggae | organ.c | h0.06 t0.55 m0.00 drive0 | Hollow upstroke registration, no motion — thin drawbars, dark. |
| organ/combo | organ.c | h0.19 t0.45 m0.30 drive0 | Soft cocktail combo with light chorus shimmer. |
| organ/bookerT | organ.c | h0.31 t0.45 m0.22 drive0 | 1960s clean registration, light chorus. |
| organ/jimmy | organ.c | h0.44 t0.55 m0.75 drive0 | Fat jazz B3, percussion + C3 chorus (boot default). |
| organ/larry | organ.c | h0.56 t0.60 m0.65 drive0 | Modern jazz, mid-range brightness + animation. |
| organ/ballad | organ.c | h0.69 t0.60 m0.55 drive0 | Sub+fund+sparkle registration, moderate animation. |
| organ/jonlord | organ.c | h0.81 t0.70 m0.40 drive0.30 | Rock growl — all bars bright, overdriven tube grit (combo-organ grind). |
| organ/gospel | organ.c | h0.94 t0.65 m0.88 drive0 | Full registration, all drawbars out, full shimmer + percussion chip. |
| leslie/off | organ.c | depth_vol0 depth_pitch0 rate0 | Leslie bypass — pure organ tone. |
| leslie/slow | organ.c | depth_vol0.45 depth_pitch0.16 → 0.8Hz | Slow chorale rotor — smooth tremolo + gentle doppler, mechanical spin-up. |
| leslie/fast | organ.c | depth_vol0.45 depth_pitch0.16 → 6.6Hz | Fast tremolo rotor — pulsing volume + pitch doppler, rapid spin-up. |
| organ/cathedral | cathedral.c | A30 D0 S6 R600 · h0.62 t0.50 m0.50 · **drenched in `reverb(size,damping)`** (instrument_reverb send ~0.6) | A plain full drawbar registration — the patch is almost beside the point; cathedral.c exists to show `reverb()`, so the organ is a clean source that *blooms* into a vast stone hall. The reverb is the instrument. |

> **Cross-ref:** organ.c is a confirmed showcase-cart lineage. `organ/reggae` (preset 0) is
> lifted verbatim into dub's skank (`organ/reggae-chop`). The radio's other organ voices —
> `organ/combo-drone` (motorik), `organ/addis-comp` (addis) — are hand-built registrations
> on the same engine, but organ.c is the registration shelf they shop. roadhouse instead
> draws its own combo-organ wave on `INSTR_USER0` (`user0/combo-organ`).

## INSTR_PD — Casio CZ phase distortion

All from **pd.c** (showcase); each preset is the wavetype/distortion/DCW-sweep macro triple
plus its own ADSR.

| name | source cart | recipe | character |
|---|---|---|---|
| pd/cz-bass | pd.c | A0 D400 R200 S3 · h0.06 t0.62 m0.40 | Bright saw, punchy decay, light DCW snap — classic CZ bass. |
| pd/reso-lead | pd.c | A20 D320 R300 S4 · h0.94 t0.55 m0.45 | Resonant saw with bright peak, sustained, moderate DCW sweep. |
| pd/synth-brass | pd.c | A420 D300 R320 S5 · h0.56 t0.70 m0.50 | Sawpulse hybrid, slow swell, buzzy bright sustain — CZ brass. |
| pd/sweep-pad | pd.c | A500 D620 R700 S4 · h0.69 t0.38 m0.95 | Resonant triangle, full-sweep DCW — the classic Casio "wowww" pad. |
| pd/cz-pluck | pd.c | A0 D300 R220 S0 · h0.31 t0.72 m0.80 | Tight pulse, hard DCW snap, no sustain — plucky percussive. |
| pd/pdbass | pdbass.c | A2 D150 S4 R220 · h0.20 m0.40 · t = TIMBRE slider 0→1 (clean→buzzy), live | A playable CZ bass on a string fingerboard. Sustains while held so SLIDES ring; INSTR_PD glides both ways (the bowed upright can't) → true smooth up/down slide + signed pull-bend. The one slider sweeps the distortion macro live. |
| pd/monochord | monochord.c | A2 D1500 S0 R300 · h0.50 t0.42 m0.50 | A plucked one-string: instant attack, long decay so it rings, sustain 0. Picked **per pitch from segment length** (no fixed key); INSTR_PD glides both ways so a ringing note bends as the bridge slides (the đàn bầu). |
| pd/fretboard | fretboard.c | A2 D1500 S0 R300 · h0.50 t0.45 m0.50 | The pd/monochord patch across six fretless strings (standard tuning E A D G B e), one ringing voice per string. Pitch from finger position along each string; glides as you slide. |

> **Cross-ref:** italo's `pd/soaring-lead` and addis's `pd/synth-horn` are the station-side
> PD voices — `pd/soaring-lead` mirrors `pd/reso-lead`, `pd/synth-horn` mirrors
> `pd/synth-brass`. pd.c is the engine's reference rig.

## INSTR_MEMBRANE — struck drumhead

All from **tabla.c** (showcase), same base `A1 D0 S7 R250`; macros are
tuned↔inharmonic / strike-position center↔edge / pitch-bend flat↔glissando.

| name | source cart | recipe | character |
|---|---|---|---|
| membrane/tabla | tabla.c | h0.10 t0.45 m0.45 · ring~1.8s | Tuned harmonic tabla, mid-strike + pitch glissando, rings open. |
| membrane/conga | tabla.c | h0.55 t0.35 m0.15 · ring~1.4s | Warm inharmonic conga, near-center, minimal bend. |
| membrane/bongo | tabla.c | h0.72 t0.65 m0.10 · ring~600ms | Bright inharmonic bongo, edge strike, flat pitch, snappy. |
| membrane/djembe | tabla.c | h0.85 t0.55 m0.22 · ring~900ms | Inharmonic djembe, mid-edge slap, moderate bend, medium thud. |
| membrane/tom | tabla.c | h0.62 t0.18 m0.55 · ring~1.5s | Center-strike boom, strong pitch drop, long resonant ring. |
| membrane/tom-kit | fingerdrums.c | h0.28 t0.18 m0.12 · A1 D0 S7 R300 @ MIDI 62/56/45 | Tuned drum-kit tom — tighter ring + far less bend than tabla's tom, played at three fixed pitches for a rack-hi / rack-mid / floor set. |
| membrane/upright-body | upright.c | A0 D170 S0 R60 · h0.45 m0 · LP2200 · belly t0.22 @ MIDI31–45 / neck t0.68 @ MIDI48–60 · + a NOISE knuckle | The bass body as percussion — slap the belly for a low center thump, knock the neck for a drier edge tick. Location maps pitch + strike position; same woody character. |

> **Cross-ref:** addis is the first radio station to use `INSTR_MEMBRANE` for real modeled
> drums — its `membrane/kebero`/`conga`/`bongo` and gamelan's `membrane/kendang` are
> hand-tuned, but tabla.c is the hand-percussion reference rig. (The 808/909/CR-78 drum
> machines use raw waves, not `INSTR_MEMBRANE` — see below.)

## INSTR_REED — blown-reed waveguide (self-oscillating)

All from **reed.c** (showcase), same base `A1 D0 S4 R1200`; macros are bore
cylinder↔cone / reed soft↔stiff / breath still↔growl.

| name | source cart | recipe | character |
|---|---|---|---|
| reed/clarinet | reed.c | h0.00 t0.30 m0.40 | Cylindrical bore, soft cane, dark hollow chalumeau. |
| reed/sop_sax | reed.c | h0.92 t0.70 m0.55 | Strongly conical, stiff reed, bright cutting soprano. |
| reed/alto_sax | reed.c | h0.78 t0.45 m0.55 | Conical, medium reed, warm jazz horn. |
| reed/tenor_sax | reed.c | h0.82 t0.30 m0.62 | Conical, soft big reed, breathy and round. |
| reed/oboe | reed.c | h0.55 t0.92 m0.50 | Narrow conical, very stiff reed, nasal and penetrating. |

> **Cross-ref:** gamelan's `reed/suling` (bamboo flute) is the first charted radio use of
> `INSTR_REED`. reed.c is the engine's reference rig — five orchestral reeds.

## INSTR_PIPE — blown-pipe / flute

All from **pipe.c** (showcase), same base `A1 D0 S4 R1200`; macros shape
embouchure/air/overblow.

| name | source cart | recipe | character | tuning |
|---|---|---|---|---|
| pipe/flute | pipe.c | h0.00 t0.38 m0.70 | Concert flute — pure fundamental, moderate air, focused embouchure. | ✓ in tune C4→~E6 |
| pipe/recorder | pipe.c | h0.00 t0.55 m0.30 | Hollow, breathier, low embouchure — medieval recorder. | ⚠ low embouchure → flat up high; keep below ~C5 |
| pipe/pan-pipe | pipe.c | h0.08 t0.78 m0.50 | Very airy, a shimmer of overblow. | ~ borderline (m0.50); fine mid-register |
| pipe/piccolo | pipe.c | h0.55 t0.28 m0.82 | Overblown to the octave, focused, less air. | ⚠ overblow = deliberate flageolet octave jump, not strict pitch |
| pipe/breathy | pipe.c | h0.00 t0.90 m0.42 | Maximum air, jazzy breathy flute. | ⚠ low-ish embouchure → flat up high |

> **⚠ PIPE TUNING — read before picking a flute voice.** A jet-drive waveguide flute's
> intonation **tracks the morph (embouchure) macro**: it's in tune for a FOCUSED embouchure
> (**morph ≳ 0.5**, like `pipe/flute` m0.70 — verified in tune C4→~E6) but a hollow/low
> embouchure (morph ≲ 0.4) or overblow (harmonics) drifts flat and gets unstable toward the
> top. **For a melodic flute lead, use morph ≳ 0.5 and keep it in a natural register, then
> verify:** `node tools/tune-check.js --engine PIPE --macros h,t,m --range lo-hi` (the default
> `tune-check.js` sweep tests morph 0 — the worst case — so always recipe-check a flute voice).
> The full why: [`design/audio-notes.md`](../design/audio-notes.md) §18, [`STATUS`](../STATUS.md) #31.

> **Cross-ref:** the radio dial now uses `INSTR_PIPE` for real — **air**'s Cherry Blossom flute
> (`pipe/air-flute`, m0.70, register 64–86) and **polopan**'s NANGA flute (m0.68, dropped to
> C4–F5 to sit in the in-tune zone). Earlier breathy flutes faked it on SINE (bossa's
> `sine/breathy-flute`, jingle's `sine/singing-lead`); those stay as cheaper stand-ins.

## INSTR_BOWED — bowed-string waveguide

All from **bowed.c** (showcase), same base `A80 D0 S7 R300` (pizz uses A1); macros map the
Schelleng bowing wedge (position/pressure/speed).

| name | source cart | recipe | character |
|---|---|---|---|
| bowed/violin | bowed.c | h0.45 t0.30 m0.70 | Mid bow, light clean pressure, moderate speed — bright singing violin. |
| bowed/viola | bowed.c | h0.50 t0.38 m0.60 | Slightly over the fingerboard, added weight and fullness. |
| bowed/cello | bowed.c | h0.55 t0.42 m0.55 | Over the fingerboard, fuller pressure, slower bow — warm cello. |
| bowed/ponticello | bowed.c | h0.10 t0.55 m0.80 | Near the bridge, heavy pressure, fast bow — glassy edgy scratch. |
| bowed/tasto | bowed.c | h0.90 t0.18 m0.45 | Far over the fingerboard, feather pressure, slow bow — flute-like whisper. |
| bowed/tremolo | bowed.c | h0.40 t0.35 m0.85 | Fast hard bow speed, moderate position/pressure — driving tremolo. |
| bowed/pizzicato | bowed.c | A1 D0 S7 R300 (pizz, friction off) · h0.30 t0.42 | Plucked string, same waveguide, pluck seeded — warm finger pluck. |
| bowed/upright-pizz | upright.c | A4 D0 S7 R90–790 (RING) · eng_tune(0,1) pizz · h0.30 t0.30 m0.45 · LP 500–2700 (TONE) · low register E1–G3 | Jazz double-bass pizzicato — woody finger pluck that rings and thumps. The RING knob sets the release/damp tail. |
| bowed/upright-arco | upright.c | A110 D0 S7 R260 · bowed (friction on) · h0.40 t0.45 m0.50 · vibrato LFO_PITCH 5/0.12 · LP ~TONE+400 | The same string drawn with the bow — slow speak, sustains, left-hand vibrato. |

> **Cross-ref:** **`mariachi.c` is the FIRST radio station to use `INSTR_BOWED`** — its violin
> section (`bowed/mariachi-violin`, two desks panned wide + a portamento scoop). tango's violin
> section (`saw/violins-arco`/`saw/violins-pizz`) still fakes both arco and pizz on SAW; bowed.c
> models the real thing, including the arco↔pizz technique split (mirrors tango's pair).

## INSTR_BRASS — lip-reed waveguide (self-oscillating)

All from **brass.c** (showcase), held voice `A1 D0 S4 R1200`; macros are
harmonics = instrument/bore (trumpet→tuba), timbre = brassiness (round→blatty), morph =
breath/lip lean-in. The `oct` column is the cart's register shift, not part of the patch.

| name | source cart | recipe | character |
|---|---|---|---|
| brass/trumpet | brass.c | h0.15 t0.60 m0.42 (oct +1) | Tight bright bore, plenty of brassiness — the blatty lead horn. |
| brass/cornet | brass.c | h0.30 t0.44 m0.40 (oct +1) | A touch darker and rounder than the trumpet. |
| brass/flugelhorn | brass.c | h0.46 t0.28 m0.45 | Mellow conical bore, low brassiness — the dark warm one. |
| brass/trombone | brass.c | h0.56 t0.52 m0.46 | Mid bore — the slide horn (drag the slide for a glissando). |
| brass/french-horn | brass.c | h0.70 t0.34 m0.50 | Dark, round, a little breath — the orchestral horn. |
| brass/tuba | brass.c | h0.92 t0.46 m0.48 (oct −1) | Wide dark bore, an octave down — the bass brass. |

> **Cross-ref:** real `INSTR_BRASS` is on the dial now — `afrobeat`'s horn-section trumpet
> (first) and `mariachi`'s two trumpets (`brass/mariachi-trumpet`). The faked brass remains —
> italo's `INSTR_FM` brass stabs and citypop's saw-brass anticipation hits; an A/B retrofit of
> italo's stabs is a tracked follow-up (instrument-engines.md §8.8.10).

## INSTR_PIANO — StifKarp struck stiff string (inharmonic shimmer)

All from **piano.c** (showcase), same base `A1 D0 S7 R2000`; macros are
voicing/stiffness / hammer-softness / pedal-sustain.

| name | source cart | recipe | character |
|---|---|---|---|
| piano/grand | piano.c | h0.08 t0.50 m0.62 | Pure stiff-string tone, minimal stiffness, mellow felt hammer, medium-long decay. |
| piano/bright | piano.c | h0.25 t0.55 m0.55 | Bright metallic shimmer, harder plectrum attack, moderate sustain. |
| piano/harpsichord | piano.c | h0.42 t0.50 m0.20 | Pronounced stiffness + inharmonic stretch, hard plectrum, dry staccato. |
| piano/dulcimer | piano.c | h0.58 t0.50 m0.50 | Heavy metallic shimmer (mid stiffness), balanced hammer + sustain. |
| piano/clavichord | piano.c | h0.75 t0.50 m0.30 | Extreme stiffness, intimate soft hammer, short damped tone. |
| piano/celesta | piano.c | h0.92 t0.50 m0.60 | Maximum metallic shimmer, bright tuned percussion, long sustain. |
| piano/steinway | pianoref.c, openstrings.c | h0.08 t0.50 m1.00 + `instrument_mode(slot, MODE_PIANO_MODEL, 1)` | The grand measured note by note against a real Steinway D (2026-11-09): felt hammer (dark round bass, a clean treble whose octave sits 12-20 dB under the note), an onset that builds over a few ms, a steady ~5 dB/s fade on every key, no knock crack at the KNOCK centre. Opt-in; model 0 (the default) is the classic grand, bit-exact. |

> **MODE_PIANO_MODEL** (idx 6): 0 = the classic engine for every voicing; >= 0.5 switches the GRAND voicing
> (h 0.08) to the Steinway-matched model. Measured with `tools/carts/pianoref.c` (S = ours, then the real
> note) + `node tools/oneshot-compare.js --render pianoref --spec tools/oneshot-specs/pianoref.json --frames 2760`.
> Its attack is the weak spot (the maker: tail good, onset not yet), so the grand's real answer is the
> HYBRID below.

| piano/steinway hybrid | openstrings.c, pianoref.c | as piano/steinway + `#include "steinway.h"` → `steinway_attach(slot, 0)` | A REAL Steinway D per note (13 recordings baked in, ~0.9 MB ADPCM, CC BY 4.0: show `STEINWAY_CREDIT`), fading into the modelled string at 2.6 s so held notes ring on past the 3.2 s recording. By ear: "sounds great". |
| piano/pleyel + soft pedal | grandkeys.c | the steinway hybrid + per NOTE: `instrument_filter(slot, FILTER_LOW, …)` then `note_cutoff` / `note_filter(h, FILTER_OFF)` + `note_vol` | No new samples. PLEYEL (after the 1840s piano Chopin played; Flyfish's idea, our numbers): a low-pass at 7x the fundamental (900-5000 Hz), 6 dB/s extra fade ridden with `note_vol`, 0.85 touch. SOFT PEDAL (una corda), applied at the strike: x0.65 volume and a low-pass at 9x the fundamental (1200-6000 Hz). ⚠ A note needing no darkening must play with its filter OFF: an "open" 18 kHz low-pass took 2.4 dB off the Steinway's top. |

> **The hybrid** (`instrument_piano_attack(slot, sample_slot, root_midi, splice_ms, xfade_ms)`, wrapped by
> `steinway.h`): the recording plays from the strike, the model runs silently beside it, and at the splice
> the model is level-matched and an equal-power fade hands over. **Splice LATE.** Measured by ear
> 2026-11-09: at 70-300 ms the transition is plainly audible, because the real and modelled strings still
> differ in tone colour (brightness, beating, partial balance) that early, and no level match fixes that.
> At 2.6 s with a 0.5 s fade nobody hears it. A note above its recording reads it faster and runs out
> sooner, so the engine pulls that note's splice earlier to fit (up to ~0.5 s at +3 semitones).

> **Cross-ref:** `INSTR_PIANO` reached the dial with **eno** (the first radio station to use it).
> Before that, every piano on the dial
> is faked on TRI/SINE (`tri/felt-grand`, `sine/closed-lid-piano`, satie's `tri/felt-piano`).
> piano.c models the real thing; satie in particular is flagged as an *upgrade candidate*
> (it predates the engine) in [`instrument-presets.md`](instrument-presets.md). The six
> presets are a ready shelf.

## INSTR_VOICE — formant voice

All from the voice-lab carts; same base ADSR (`A45 D60 S7 R160`) plus formant/prosody
params (vowel, size, breath, openq, tilt, vibrato, nasal, F1/F2). Most voice carts are
audition tools that *modulate* one base voice rather than defining fixed patches — see "By
cart" for those. The named layouts:

| name | source cart | recipe | character |
|---|---|---|---|
| voice/gen | voxlab.c (showcase) | vowel0.5 size0.33 breath0.1 openq0.5 tilt0.3 vib0.15 | Neutral vowel foundation, moderate effort — vowel/size/breath axes. |
| voice/mouth | voxlab.c | vowel0.5 size0.33 breath0.04 openq0.45 tilt0.15 vib0 | Clean bright vowel, minimal breath — articulation layout. |
| voice/creat | voxlab.c | vowel0.3 size0.06 breath0.28 openq0.16 tilt0.55 vib0.05 | Tiny, breathy, roughened — experimental sonics, exaggerated tilt. |
| voice/sing | voxlab.c | vowel0.55 size0.42 breath0.12 openq0.58 tilt0.22 vib0.62/0.66 | Full vibrato-rich singing voice, strong vibrato amount + rate. |
| voice/formant | vox.c (voice) | A45 D60 S7 R200 · vib 5.5Hz · voice_consonant/coda | Interactive formant synth — VOWEL/SIZE/EFFORT axes, CV/VC onset/coda timing, pentatonic jam pad. |
| voice/melodyne | voxroll.c (melodyne roll) | A40 D80 S7 R220 · MONOPHONIC 1 voice · `note_pitch` drives the drawn contour · `note_glide` 45ms legato · `note_lfo` vib 5.5Hz · per-note VOWEL (harmonics) + SIZE (timbre) | Melodyne-style vocal piano roll — draggable vowel-blobs, FORMANT (size) decoupled from pitch via the ✱ tab, connect-on-touch glide (touching notes slide, gaps break + re-attack). |
| voice/zingen | zingen.c (lyrics in Dutch, Mipomi, Japanese, Spanish, Swahili, Hawaiian) | A5 D60 S7 R190 · reverb send 0.25 · lyric.h Singer: per-syllable vowel = F1/F2 target via note_aux 8/9 on the nearest base vowel · onset cluster via re-fired voice_consonant · diphthong + chained voice_coda at release, note_off after the last consonant | Sings Dutch text one syllable per note; the ATK/REL are JIANT FM's singer values (5 ms onset, a vowel that carries into the next consonant). |

> **Cross-ref:** `INSTR_VOICE` is on the dial in **air, eno, napoleon, polopan, thexx and wba**.
> The voice carts (voxlab, vox, say,
> voxab, voxpad) are the engine's reference + audition rigs; `voice/formant` (vox.c) is the
> only one with a single concrete `instrument()` recipe worth naming — the rest live-modulate
> a base voice (see "By cart").

## INSTR_USER0 — drawn / hand-edited single-cycle waves

| name | source cart | recipe | character |
|---|---|---|---|
| drawn/square | stylophone.c (synth) | A6 D130 S6 R110 · LP 2600/3 · square seed, 0–5 smoothing passes (TONE) | Hand-drawn wave, square seed; smoothing rounds raw edits into a 64-sample cycle. |
| drawn/sine | stylophone.c | A6 D130 S6 R110 · LP 2600/3 · sine seed, 0–5 smoothing | Sine seed; smoothing blends edits into a warped sinusoid. |
| drawn/sawtooth | stylophone.c | A6 D130 S6 R110 · LP 2600/3 · sawtooth seed, 0–5 smoothing | Sawtooth seed; smoothing rounds the ramp edits. |
| drawn/organ | stylophone.c | A6 D130 S6 R110 · LP 2600/3 · additive organ seed (f + 2f·0.55 + 3f·0.28 + 4f·0.18 + 5f·0.12), 0–5 smoothing | Additive harmonic organ seed; smoothing tames the multi-tone blend. |
| user0/mellotron-strings | mellotron.c (machine) | A140 D0 S6 R600 · LP 700–4000/2 (TONE) · vibrato LFO_PITCH 5.2/0.10 · drift LFO_CUTOFF 0.30/220 · 7-harmonic bowed stack · + noise CHIFF (INSTR_NOISE A0 D26 R18, LP2600) · `chorus`(0.55/0.50/0.45) · `tape`(0.40/0.25/0.40) · `reverb`(0.55/0.45) | A faked tape "recording" of a string section — the drawn wave supplies the spectrum, the chiff/chorus/tape/reverb supply the recording cues. Held note force-released at the 2–8s TAPE length. |
| user0/mellotron-choir | mellotron.c | same chassis; wave = vocal "aah" (f + 2f·0.62 + 3f·0.89 + 4f·0.93 + 5f·0.49 + 6f·0.22, the formant bump on h3–h4) | Mellotron 8-voice choir. |
| user0/mellotron-flute | mellotron.c | same chassis; wave = near-pure (f + 2f·0.18 + 3f·0.08) | Mellotron flute (the Strawberry Fields timbre); breath is the chiff + lowpass. |
| user0/mellotron-brass | mellotron.c | same chassis; wave = bright 8-harmonic stack (the blare) | Mellotron brass section. |
| user0/mellotron-blend | mellotron.c | LAYERING — the active voices' tables are summed into one cycle and peak-normalized to 0.95, then `wave_set` (additive, still one note-voice). Presets: STR+CH, STR+FL, CHO+FL, FULL | A blended "tape frame" — stack timbres without multiplying polyphony. |

> **Cross-ref:** the radio's drawn-wave voices — roadhouse's `user0/combo-organ` and tango's
> `user0/bandoneon` — pull the same `wave_set` lever, hand-drawing a drawbar/free-reed cycle
> rather than using a modeled engine. stylophone.c is the playground that exposes the
> wave-drawing UI with seedable starting points.

## Raw waves (SQUARE / SAW / TRI / SINE / NOISE)

Recipes built straight on the raw oscillators — full ADSR + filter per voice, no macro
triple. This is where the **drum machines** live (each voice labeled by machine) alongside
the additive synths, whimsical toys, and live synth patches.

### minipops (machine — the Korg Mini Pops MP-7, 15 voices, from minipops.c)

Every voice measured against the real MP-7's one-shots (`tools/oneshot-compare.js`). The era's sound: the
pitched voices are near-pure sine pings, the snares pure filtered noise with no drum body.

| name | engine | recipe | character |
|---|---|---|---|
| mp7/kick | SINE | 0/75/0/40 · LP400/1 · note 33 · hit 90 ms | A short round 54 Hz thump, no pitch drop. |
| mp7/snare | NOISE | 0/160/0/40 (snare 2: 0/100/0/30) · BP3700/11 | Pure noise, 3.0 / 4.9 / 13 kHz (real 2.9 / 5.4 / 12.4). |
| mp7/rim | TRI | 0/8/0/5 · BP1600/6 · note 91 | A ~1.6 kHz click. |
| mp7/bongo-h/m/l | SINE | 0/120/0/20 · notes 74/67/54 · hits 18/28/60 ms | 587 / 392 / 185 Hz pings (real 592 / 398 / 183). |
| mp7/cowbell | SINE | 0/60/0/20 · note 80 · tune +0.4 | A pure 851 Hz ping. |
| mp7/clave | SINE | 0/40/0/12 · notes 68 + 97 (the 97 two velocity steps under) | 409 Hz + a 2175 Hz partial ~8 dB under. |
| mp7/maracas | NOISE | 0/35/0/10 · BP7200/12 | 6.3 / 9.3 / 17 kHz (real 5.5 / 9.6 / 15.5). |
| mp7/tambourine | NOISE | 0/45/0/30 · BP4600/15 | A narrow 4.6 kHz ring (the CR-78's idea too). |
| mp7/cymbal-s/l | NOISE | 0/400/0/60 · BP4800/12 · hits 130 / 340 ms | 4.1 / 5.9 / 12.7 kHz (real 4.7 / 6.4 / 11.5). |
| mp7/guira | SCRAPE | body 0.92 · rate 0.82 · gesture 0 · note 50 · hit 940 ms | A metal scraper: 66.5 teeth/s (real 65.7), body 3.5 / 4.9 / 7.1 kHz. |
| mp7/quijada | SCRAPE | = scrape/quijada · hit 500 ms | The recipe was fitted to THIS machine's quijada. |

### tr808 (machine — all 16 voices, from tr808.c)

Voices use raw waves (SINE/NOISE/TRI/SQUARE), some layered. Per-voice TUNE/DECAY/character
knobs add live variation; 6 pattern presets (PLANET ROCK, HEALING, HOUSE, ELECTRO, BOOM BAP,
COWBELL JAM) are grids, not recipes. **Measured 2026-11-04 against a real TR-808** (Michael Fischer's
free 1994 set: every voice at five knob marks, `tools/oneshot-compare.js`): pitches, bands and decays
below match it, and the DECAY knobs (kick, open hat, cymbal) follow the real machine's measured curve
by setting the slot's decay per hit; tom/conga TUNE spans ±2 semitones like the real knob.

| name | engine | recipe | character |
|---|---|---|---|
| 808/kick | SINE | decay from the knob (-20 dB 40/95/320/480/765 ms at marks 0..10) · LP 250/3 · pitch-env →+26 (0/50) · drive 0.28 | Boomy 808 sub kick, ~54 Hz. |
| 808/snare | SINE+NOISE | body 0/100/0/30 LP1200/1 (180 Hz + 330 Hz ~10 dB under) + snappy 0/130/0/40 LP7500/4 | Body↔snap knob; real snappy sits at 3.7-8.5 kHz. |
| 808/tom-lo/mid/hi | SINE+NOISE | sine 0/260/0/50 pitch-env →+6 (0/80) + thud 0/28/0/12 BP900/2 | midi 40/48/54 = 86/140/194 Hz, -20 dB in ~210/130/105 ms. |
| 808/conga-lo/mid/hi | SINE | 0/260/0/30 · pitch-env →+4 (0/25) | midi 56/61/68 = 205/280/409 Hz, short. |
| 808/rimshot | TRI | 0/18/0/8 · HP500/3 (455 Hz loud + 1667 Hz ~7 dB under) | A ~10 ms knock, mostly its low mode. |
| 808/claves | TRI | 0/40/0/14 · LP4000/5 (2500Hz) | Sharp wooden clave ping. |
| 808/clap | NOISE | 0/110/0/50 · BP1100/8 · 3× retrigger ~10ms + 140ms tail | Real clap: 0.9 / 1.5 / 4.5 kHz. |
| 808/maracas | NOISE | 0/24/0/10 · BP8500/13 | Real: 6.7 / 10.6 / 15.5 kHz. |
| 808/cowbell | SQUARE | 0/250/0/60 · BP900/6 (831 + 554 Hz, the 554 ~15 dB under) | A narrow 0.8 kHz clank (a real 808's: 807-840 Hz). |
| 808/cymbal | SQUARE | low band decay from the knob (295..600 ms) · BAND 5000/9 + mid BAND 6200 + high BAND 7100 | Three bands decaying unequally (Part 39). |
| 808/hat-open | NOISE | decay from the knob (80..500 ms), a STRAIGHT-LINE decay · BP6600/14 | Real: 6.2 / 7.3 / 11.3 kHz, a steady loud burst that then shuts. Squares rang (a chord of one tone's harmonics); an exponential fade lost the impact and grew a tail. |
| 808/hat-closed | NOISE | 0/42/0/16 · BP8800/14 | ~40 ms, brighter (real 6.7 / 11.5 / 15.3 kHz), chokes the open hat. |

### morphdrum (morphing — 6 voices, from morphdrum.h)

The CONTINUUM between the fixed 808/909 recipes: each voice is one parametric model, its
`CHARACTER` knob morphing the 808↔909 *structure* while the rest are absolute knobs whose ranges
reach past both machines. Design: [`design/morphdrum.md`](../design/morphdrum.md); home cart =
`morphbox`. NOT `tr808.h`/`tr909.h` (fixed & faithful) and NOT `drumkit.h` (a pad map).

| name | engine | recipe (knob → range) | character |
|---|---|---|---|
| morph/kick | SINE + NOISE click + SINE sub | TUNE midi 19–52 · DEC 40–1100 · PUNCH pitch-env 0–48st · SNAP env 8–150ms · CUT LP 55–3900 · DRIVE 0–1 · CLICK 0–7 · SUB 0–7; CHAR → click HP 1500→3200 | 808 boom ↔ 909 punch, then sub-deep / endless / distorted beyond. |
| morph/snare | SINE body + NOISE | TUNE 46–74 · DEC 30–320 · PUNCH 0–12st · CUT LP 400–6400 · TONE body↔noise · NDEC noise 30–420; CHAR → noise HP 1800→1400 | 808 crisp ↔ 909 fat; TONE rides tom-thud ↔ white-crack. |
| morph/hat | FM (one metal voice, closed+open) | TUNE 80–110 · DEC closed 10–220 · OPEN 80–800 · CUT HP 3000–12000 · RES 0–12 · TONE=timbre · METL=morph; CHAR → harmonics 0.40→0.70 | One metal source, square-ish tick ↔ full clang; open hat choked by the next closed. |
| morph/pluck | PLUCK (melodic) | TUNE = minor-pentatonic over 3 oct (base 33) · OCT ±2 · DEC 60–1400 (=harmonics ring) · CUT LP 200–6400 · RES 0–10 · ATK 0–25ms · TONE=morph · CHAR → timbre 0.25→0.90 | The bass/lead voice; CHAR = dark round ↔ bright metallic. Pitch snaps to a scale so per-step TUNE p-locks make a musical line. |
| morph/upright | BOWED pizz (MODE_BOW_PIZZ) | TUNE = pentatonic (base 33) + OCT ±2 · RING 120–1600 · PRES=timbre(pressure) · CUT LP 300–6800 · RES 0–8 · ATK 2–30ms · +0.16 reverb; CHAR → bow position 0.70→0.10 (tasto/dark → ponticello/bright) | The woody double-bass pizz from walkroll/walkbox; rings down on its own. Pentatonic + per-step TUNE p-locks = a walking bass line. |
| morph/pad | SAW (detuned, chord) | CHAR → cutoff 400–6400 (warm→bright) · TUNE = pentatonic root · HOLD 300–2500 · WIDE = unison detune 0–0.3 · SWEL atk 20–600 · REL 400–2500 · RESO 0–8 · fires a pentatonic TRIAD (i, i+2, i+4) | The groovebox lush pad, as a per-step chord that swells + overlaps; breathes under the kick PUMP. Warm↔bright via CHAR. |

### tr909 (machine — 11 voices, from tr909.c)

Mixed: kick/snare/toms are SINE+NOISE, hats/crash/ride the **METAL** bank (FM until 2026-11-04),
clap/rim raw. **Measured against a real TR-909** (the "TR909 - all" knob-mark set, `tools/oneshot-compare.js`):
TUNE and DECAY follow the real knobs' measured curves. Metal XY pad = the metal slots' LOWPASS + resonance; 6 pattern
presets (GOOD LIFE, THE BELLS, ENERGY FLASH, HARDFLOOR, REVOLUTION 909, GABBER) are grids.

| name | engine | recipe | character |
|---|---|---|---|
| tr909/kick | SINE+NOISE | decay from the knob (-20 dB 85/115/170/220 ms at marks 0/3/7/10) · LP380/2 · pitch-env →+30 (0/35) · drive0.22 + click 0/9/0/4 HP2500/2 | 54 Hz at mark 3; TUNE 54→97 Hz across the knob, as measured. |
| tr909/snare | SINE+NOISE | 0/90/0/25 LP1400 pitch-env →4 (0/15) · 161 Hz + 2nd mode ~1.4× + noise 0/170/0/50 LP8500/4 | TUNE 129→248 Hz; energy mostly the body (real snare tops out ~8-9 kHz). |
| tr909/ltom/mtom/htom | SINE+NOISE | decay from the knob · pitch-env →+7 (0/60) + an octave layer ~9 dB under + click 0/12/0/5 BP2000/3 | 86/108/129 Hz at mark 3; TUNE ~-2.5..+7.4 semitones, uneven like the real knob. |
| tr909/rimshot | TRI | 0/28/0/10 · HP150/2 (215 Hz + 466 Hz ~7 dB under) | A real 909 rim: 215 + 463 Hz. |
| tr909/clap | NOISE | 0/100/0/45 · BP1200/5 · 3× retrigger @9ms + room tail 0/130/0/45 | Triple-attack handclap + soft decay tail. |
| tr909/chh | METAL | h0.70 t0.85 m0.85 · dec0.40 spr0.20 · note 84 · LP via the pad (14.5k × pad) · decay 25..95 ms from the knob | Real: 3.3 / 7.6 / 13.7 kHz; ours 2.4 / 7.2 / 15. Chokes the open hat. |
| tr909/ohh | METAL | same bank · dec0.66 · decay 145..260 ms from the knob | Choked by the closed hat. |
| tr909/crash | METAL+NOISE | h0.55 t0.30 m0.30 · dec0.80 spr0.15 · note 100 · LP 11k × pad + noise wash LP 10k × pad | TUNE = playback rate: pitch ±6 semitones AND length (845→430 ms on the real one). |
| tr909/ride | METAL | h0.62 t0.35 m0.30 · dec0.80 spr0.20 · note 104 · LP 15k × pad | The Jeff Mills bell; TUNE moves pitch + length like the crash. |

### tr606 (machine — 7 voices, from tr606.c)

Retuned 2026-11-04 against real TR-606 one-shots (pitch, band, -20 dB time; the set is normalized, so
not level). Every voice is a 7 ms gate into an EXPONENTIAL release (`RELEASE_EXP`), R from the DECAY
knob (~2.2x the -20 dB time), the slot redefined per hit. 6 pattern presets are grids.

| name | engine | recipe | character |
|---|---|---|---|
| 606/kick | SINE | midi 33 (~54 Hz) LP300/2 · pitch-env +2 (0/14) · R 235 · TONE adds a 2nd resonator (midi 41, R 120) | real: -20 dB at 85 ms (ours 80). One tone, no 87 Hz partner. |
| 606/snare | SINE+NOISE | body midi 57 tune +0.47 (226 Hz) R 110 + noise LP4000/2 R 110 (24 dB under) | real 50 ms (ours 55); the noise is DARK, not bright paper. |
| 606/tom-lo/hi | SINE+NOISE | midi 50/55 (151/205 Hz) pitch-env +3 (0/60) · R 250/175 + rumble LP400/2 | real LT 115 ms (ours 105), HT 205 Hz exact. |
| 606/cymbal | NOISE×2 | BAND6800/13: burst R 50 + tail R 1250 | burst drops 10 dB in 40 ms over a long tail; real 260 ms to -20 (ours 300). |
| 606/hat-open | NOISE | BAND6900/13 · R = 2.2 × (3 steps, 150..1000 ms) | TEMPO-LINKED like the hardware; choked by the closed hat. |
| 606/hat-closed | NOISE | BAND6900/13 · R 92 | real 40 ms (ours 45). Fires the shut-off circuit (chokes the open hat). |

### cr78 (machine — 16 voices, from cr78.c)

Every voice retuned 2026-11-04 against a real CR-78 sample set (pitch, energy band, decay, level vs
the kick), and cross-checked against a second pack (CR-78 Kit 06, same pitches and bands); `lvl` = `instrument_level`. The narrow noise bands need the 2026-11-04 per-voice filter fix.

| name | engine | recipe | character |
|---|---|---|---|
| cr78/kick | SINE | A0 D140 S0 R40 · LP320/2 · pitch-env →+2 (0/30) · note 36 | Soft round 65 Hz, barely any drop. |
| cr78/snare-body | SINE | A0 D60 S0 R20 · pitch-env →+2 (0/15) · note 63 · lvl 0.15 | 311 Hz shell, kept low under the rattle. |
| cr78/snare-rattle | NOISE | A0 D70 S0 R25 · LP8000/6 | Noise to ~10 kHz; a lowpass, since a low-Q bandpass trails to 20 kHz. |
| cr78/rim | TRI + SINE | TRI 0/0/7/6 RELEASE_EXP · BP1500/2 · note 90, 1 ms gate + SINE 0/0/7/8 exp · note 57 (faint) | A CLICK: one swing + a damped ~1.5 kHz ring, -20 dB in ~4 ms like the real one. A 10 ms resonant ping read as a woodblock. |
| cr78/hat-closed | NOISE | A0 D22 S0 R10 · BP8400/15 · lvl 0.38 | The CR-78 swish: a NARROW 7.4-9.7 kHz band. |
| cr78/hat-open | NOISE | A0 D290 S0 R150 · BP8400/15 · lvl 0.38 · hit 420 ms | Same band, long; checked against a second CR-78 pack's open hat (-20 dB at ~250 ms). |
| cr78/cymbal | NOISE | A0 D400 S0 R150 · BP8600/15 · lvl 0.21 | The hat band held ~450 ms. |
| cr78/tambourine | NOISE | A8 D200 S0 R60 · BP4650/15 · lvl 0.18 | A narrow ring at 4.65 kHz, shaken in. |
| cr78/cowbell | SQUARE | A0 D55 S0 R25 · LP1100/2 · notes 79 + 73 · lvl 0.35 | Detuned pair lowpassed nearly to two sines. |
| cr78/claves | SINE | A0 D40 S0 R12 · note 99 · tune -0.23 | A pure 2.46 kHz ping. |
| cr78/maracas | NOISE | A0 D15 S0 R8 · BP8700/15 · lvl 0.47 | The shortest burst, a narrow 8.7 kHz band. |
| cr78/bongo | SINE | A0 D40 S0 R25 · notes 74 (high) / 67 (low) | Damped sines at 587 / 392 Hz. |
| cr78/bongo-mode | SINE | A0 D25 S0 R10 · note 99 (with the low bongo) | The low bongo's 2.5 kHz second mode. |
| cr78/conga | SINE | A0 D160 S0 R60 · note 55 | 196 Hz damped sine. |
| cr78/guiro | SCRAPE | = scrape/guiro (body 0 · rate 0.87 · gesture 0) · level 0.99 · note 60 · hit 270 ms | The ratchet, now measured against a real CR-78 guiro sample. It was bandpassed noise chopped by a 36Hz LFO (BP2800/7 · LFO_VOL 36Hz); that patch scraped at half the machine's rate through a 2.8-17 kHz hiss with no gaps between teeth. |
| cr78/guiro-long | SCRAPE | scrape/guiro with rate 0.92 (83 teeth/s) · tune -0.5 · level 0.75 · note 60 · hit 820 ms | The machine's second guiro: one steady stroke held ~820 ms, measured against the pack's Guiro 2 (77 teeth, 83/s, same 6 kHz body). |
| cr78/metal-beat | TRI | A0 D60 S0 R25 · BP5400/6 · notes 114 + 112 + 107 · lvl 0.36 | Three high tones (5.9 / 5.3 / 3.9 kHz), as the real one rings. |

> **Cross-ref:** cr78.c is a confirmed showcase-cart lineage — ymo lifts the *whole* CR-78
> kit (`kit/cr78`) into its drum slots, the first time a station borrows an entire kit
> rather than one voice (see [`instrument-presets.md` → kit/cr78](instrument-presets.md)).

### scraper (INSTR_SCRAPE — scraped + rattled percussion, from scraper.c)

One `instrument(slot, INSTR_SCRAPE, 0, 0, 7, 30)` plus three macros each: harmonics = BODY (0 gourd · 0.5
bone/box · 1 metal), timbre = TOOTH RATE (10·10^t per second), morph = GESTURE (0 steady scrape for the
gate · 1 a rattle that swells then dies). Each tooth is a click + a little friction through a two-mode
body, the frequency drawn per tooth. Guiro + quijada are fitted to the samples Puppetmaker 2 shipped and
gated by `tools/scrape-check.js` (20 checks: rate, body band, tooth ring, floor, level shape). The NOTE
transposes the body (C4 = as voiced); each note is one fixed hit.

| name | engine | recipe | character |
|---|---|---|---|
| scrape/guiro | SCRAPE | 0/0/7/30 · body 0.00 · rate 0.87 · gesture 0.00 · hit ~270 ms | 75 teeth/s at 6 kHz, each its own ring; replaces the LFO-on-noise trick. Measured vs guiro1: 76 /s, body 5.5/5.9/6.5 kHz (10/50/90%) vs 5.5/6.0/6.9. |
| scrape/quijada | SCRAPE | 0/0/7/30 · body 0.50 · rate 0.35 · gesture 1.00 · hit ≥ 500 ms | The jawbone / vibraslap: 22 clacks/s at 2.5 kHz, bouncing at first, swelling ~50 ms then dying to a tenth. vs mp7-quijada: 23 /s, 1.9/2.5/3.3 vs 2.0/2.6/3.2 kHz. |
| scrape/cabasa | SCRAPE | 0/0/7/30 · body 1.00 · rate 0.62 · gesture 0.55 · short hits | Beads on steel: mostly noise through a low-Q bright band; the half-way gesture makes a scrape that dies away. |
| scrape/ratchet | SCRAPE | 0/0/7/30 · body 0.38 · rate 0.10 · gesture 0.00 · note 55 · hit ~500 ms | A slow pawl on a wooden cog, ~13 clicks/s: a low body between gourd and bone, the note dropped a fourth. Hold it as long as the crank turns. |

### drummachine (machine — 6 voices, from drummachine.c)

| name | engine | recipe | character |
|---|---|---|---|
| drummachine/kick | SINE | A0 D280 S0 R60 · pitch-env →+30 (0/55) | 909-style boom, upward pitch punch, long tail. |
| drummachine/snare | NOISE | A0 D130 S0 R50 · BP1400/3 | Noise bark filtered to a tonal snare crack. |
| drummachine/closed_hat | NOISE | A0 D25 S0 R15 · HP6500/2 | Bright crisp highpassed tick. |
| drummachine/open_hat | NOISE | A0 D180 S0 R80 · HP6000/2 | Same sizzle, longer sustain. |
| drummachine/clap | NOISE | A0 D60 S0 R30 · BP1100/5 · 3× @12/24ms | Bursting handclap from three echoed noise bursts. |
| drummachine/bass | SQUARE | A1 D100 S3 R60 · LP900/4 | Rounded square bass, warm lowpass color. |

### tracker (machine — 8 presets, from tracker.c)

The tracker's fixed instrument bank (the Song→Chain→Phrase tracker cart — one preset per
inst-column digit 0–7). Drums are the drummachine kit reused on purpose.

| name | engine | recipe | character |
|---|---|---|---|
| tracker/lead | SQUARE | A2 D120 S5 R90 · duty 0.25 · LP2600/2 | Hollow chip-pulse lead, top tamed by the lowpass. |
| tracker/bass | SQUARE | A1 D100 S4 R60 · LP700/5 | The `drummachine/bass` shape with a darker cutoff — round sub. |
| tracker/bell | FM | A1 D400 S0 R300 | Stock 2-op FM bell, long ring. |
| tracker/pluck | PLUCK | A1 D200 S0 R150 | Dry Karplus-Strong string. |
| tracker/pad | SAW | A180 D300 S5 R400 · LP1200/2 · LFO_CUT 0.7Hz/500 | Slow saw wash, filter breathing. |
| tracker/kick | SINE | — | The `drummachine/kick` recipe verbatim. |
| tracker/snare | NOISE | — | The `drummachine/snare` recipe verbatim. |
| tracker/hat | NOISE | — | The `drummachine/closed_hat` recipe verbatim. |

### onenote (machine — 3 voices, from onenote.c)

| name | engine | recipe | character |
|---|---|---|---|
| onenote/kick | SINE | A0 D280 S0 R60 · pitch-env →+30 (0/55) | The `drummachine/kick` recipe — 909-style boom. |
| onenote/snare | NOISE | A0 D130 S0 R50 · BP1400/3 | The `drummachine/snare` recipe — bandpassed bark. |
| onenote/bass | SAW | A0 D210 S2 R140 · drive0.22 · LADDER (cutoff 120Hz–5kHz / res 0–12 = the XY pad, live) | The one-note funk bass: plucky driven saw through the Moog 4-pole ladder, tone shaped live by the XY pad (right = brighter, up = quackier). Plays a single pitch; the keybed transposes the whole loop. |

### grenadier (machine — 3 filterbank voices, from grenadier.c)

The Grendel RA-99 triple filterbank, cart-side: three held drone voices on one root, each
through its own resonant filter, summed; the cutoffs are ridden live from an Alpha/Beta XY pad.

| name | engine | recipe | character |
|---|---|---|---|
| grenadier/bank | USER0 (trapezoid) | A8 D0 S7 R240 · drive0.35 · ×3 voices, same root, held | three voices summed; the trapezoid VCO morphs triangle→square via `wave_set` (MORPH). The oscillator feeding the bank. |
| grenadier/filter-LP | — | `FILTER_LOW`, cutoff = `base·2^((α−.5)·4)`, res = 1..14 (Q) | voice 1 in RA-99 layout: the lowpass leg of the bank, swept by Alpha. |
| grenadier/filter-BP×2 | — | `FILTER_BAND` at `base·space` and `base·space²`, res = Q | voices 2 & 3: the two bandpass legs; Beta opens the spacing tight→wide. RA-9 layout flips voice 1 to BP too. |

### onenote — bass tone (the v2 XY pad), see the row above

> `onenote/bass` (above) is a `SAW` through `FILTER_LADDER`, cutoff 120 Hz–5 kHz / res 0–12 ridden
> live from the cart's XY pad. The kick/snare reuse the `drummachine` recipes.

### kaoss (machine — reuses the groovebox loop, from kaoss.c)

> Kaoss has **no new voice recipes** — its built-in loop reuses the `groovebox`/`drummachine` kit
> (kick/clap/chat/ohat `INSTR_NOISE`+`INSTR_SINE`, bass + arp `INSTR_SAW`). The cart's whole point
> is the **master effects** the XY pad rides (filter / varispeed / echo / tremolo) — see those rows in
> [`effects-recipes.md`](effects-recipes.md).

### euclid (machine — 5 Euclidean drum rings, from euclid.c)

| recipe | engine | params | notes |
|---|---|---|---|
| euclid/kick | SINE | A0 D280 S0 R60 · pitch-env →+30 (0/55) · drive0.26 | The `drummachine/kick` boom (as `onenote/kick`), a touch of drive. |
| euclid/snare | NOISE | A0 D130 S0 R50 · BP1400/3 | The `onenote/snare` bandpassed bark + an `INSTR_TRI` body blip. |
| euclid/chat | NOISE | A0 D24 S0 R14 · HP7000/2 | Closed-hat tick (the `kaoss`/groovebox closed hat). |
| euclid/ohat | NOISE | A0 D180 S0 R90 · HP6500/2 | Open-hat sizzle (the `kaoss`/groovebox open hat). |
| euclid/perc | TRI | A0 D55 S0 R30 · BP2200/4 @ MIDI79 | A bright wooden clave "tok" — the one new voice; gives the inner 3-in-8 tresillo ring its woodblock. |

> No new *engine* work: the rhythm comes from the `euclid(hits, steps, b)` Bjorklund helper, one
> call per ring per step, with a per-track step count (polymeter). The voices are the standard
> synth-drum kit; only the clave perc is bespoke.

### circlemachine (instrument — 3 voices on a ring, from circlemachine.c)

| recipe | engine | params | notes |
|---|---|---|---|
| circlemachine/ring | SQUARE | A1 D150 S0 R40 · LP3200/2 | The stepped electronic bleep — one clean square per lit bulb, softened by a lowpass. Default voice; bulb brightness = scale degree. |
| circlemachine/glide | SINE | A8 D260 S6 R140 · `note_glide` 90ms | The Clavivox — ONE held sine that `note_pitch`-slides between lit steps (portamento); a rest drops it to vol 0. |
| circlemachine/bongo | MEMBRANE | A0 D90 S0 R40 | The Bandito auto-drummer — a pitched electronic bongo per step. |

> No new *engine* work — the character is the RIG, not the patch: two rings on independent phase
> accumulators (HUMAN wobble + DRIFT de-sync + SYNC re-lock), a DIRT bus (`tape` + `chorus` +
> `amp_noise` + `crush`), `ringmod` clang, and reverb/echo **SENDS** (`instrument_reverb` /
> `instrument_echo` — configuring the tank alone is silent). Design + the send gotcha:
> [`../design/scott-blind-brief.md`](../design/scott-blind-brief.md).

### turing (machine — 1 sequence voice + 2 drums, from turing.c)

| recipe | engine | params | notes |
|---|---|---|---|
| turing/seq | SAW | A0 D150 S0 R~eighth · LP1700/6 · drive0.15 | The Berlin-school sequence bleep — a resonant lowpass saw, staccato; pitch is the shift-register readout (scale-locked, 1–3 octaves via RANGE). |
| turing/kick | SINE | A0 D250 S0 R60 · pitch-env →+30 (0/55) · drive0.26 | The `drummachine/kick` boom, fired when register bit 0 is set. |
| turing/hat | NOISE | A0 D28 S0 R16 · HP7000/2 | Closed-hat tick, fired when register bit 2 is set. |

> No new *engine* work: the rhythm/melody is a cart-side 16-bit shift register (rotate + flip the
> recirculated bit with a probability = the CHAOS knob), read out as a scale degree. The voices are
> the standard sequence/drum kit; the generativity is all in the register, not the patch.

### pocketbox (machine — 8 track-role engine MENUS, from pocketbox.c)

Not fixed patches: each of the 8 track roles carries a small **engine menu** whose 4 macro params
are the player's (and the p-locks') surface, so every entry is a *family* of sounds around the
default below. The drum defaults descend from the `drummachine`/`tr808`/`tr909` recipes above.

| recipe | engine | params (at defaults) | notes |
|---|---|---|---|
| pocketbox/909-kick | SINE+NOISE | 0/290/0/60 · pitch-env →+29 (0/55) · click layer 0/16/0/10 | The `drummachine/kick` boom + a p-lockable click layer. TUNE/DEC/PNCH/CLIK. |
| pocketbox/808-kick | SINE | 0/580/0/120 · LP 1060/0 · pitch-env →+14 (0/80) | Longer, rounder, TONE = lowpass. |
| pocketbox/drumhead | MEMBRANE | 0/300/0/80 · h0.4 t0.5 | The modeled head — TUNE/DEC/MATL/STIK are the engine macros. |
| pocketbox/909-snr | NOISE+TRI | band 1470/3 noise bark + TRI body 0/45/0/30 | BODY mixes the tonal layer; TUNE moves it. |
| pocketbox/clap | NOISE | band 1150/5 · 3 bursts 8–24ms apart | SPRD = burst spacing, TAIL = last-burst ring. |
| pocketbox/808-hat | NOISE | 0/44/0/12 · HP 6800/1 | DEC p-locks make OPEN hats on the same track (the demo groove does this). |
| pocketbox/fm-hat | FM | 0/54/0/16 · h0.75 t0.75 | The metallic 909-style clang from FM's off-integer ratios. |
| pocketbox/acid | SAW | 0/186/2/60 · FILTER_DIODE 1020/8 · cutoff-env →+1440 (0/126) | The `tb303` squelch as a bass-menu entry: CUT/RES/ENV/DEC. |
| pocketbox/wave | USER0..3 | 0/305/2/60 · LP 3800/2 · pitch-env punch | Plays the four **finger-drawn** single-cycle waves; a p-lock can't swap the wave but the engine pick can (WAVE A–D). |

> Lead/chord menus (PD LEAD / CHIP / PLUCK / FM BELL · SAW PAD / E.PIANO / ORGAN) are thin
> macro wrappers over the engine showcases — see those engines' sections above for the timbre space.

### dubsiren (machine — a 2-voice siren, from dubsiren.c)

| recipe | engine | params | notes |
|---|---|---|---|
| dubsiren/siren | SQUARE | A1 D0 S9 R220 · drive0.12 · held, `note_lfo(LFO_PITCH)` 0.5–20Hz × 0–12st | The siren tone — a sustaining square warbled by the pitch LFO (shape = whoop/two-tone/ramp/zigzag); pitch ridden live from the FIRE PAD's Y. |
| dubsiren/body | SAW | A1 D0 S9 R220 · held, detuned +0.09st, same LFO | A detuned saw under the square for beating/fatness. |

> Both voices are `note_on`-held and start at vol 0 (silent until the pad fires). Their character is
> mostly the **effects**, not the patch: `echo()` feedback throw (ride past 1.0 = self-osc howl) +
> `reverb()` splash — see [`effects-recipes.md`](effects-recipes.md). **Set `instrument_echo`/
> `instrument_reverb` BEFORE `note_on`** — the sends are sampled at trigger, so a held voice set after
> never feeds the buses.

### lpg (machine — 8 west-coast marimba bars, from lpg.c)

| recipe | engine | params | notes |
|---|---|---|---|
| lpg/bar | TRI | A4 D0 S9 R90 · FILTER_LOW 300–8000 (rides env) · DRIVE_FOLD 0–`fold`×env · held | The low-pass-gate voice: a sustaining triangle whose VCA *and* lowpass close together from one vactrol envelope (note_vol = env, note_cutoff = 300 + 7700·env^1.6 so highs die first), with a wavefolder (note_drive = fold·env) blooming metallic on the strike and settling to a pure tone. 8 voices = a C-pentatonic, 2-octave marimba. |

> The instrument is the **coupling**, not the patch. COUPLE morphs note_cutoff from "always open"
> (a plain VCA — tone stays bright as it fades) to "tracks the envelope" (the organic plonk). All
> per-voice (`note_vol`/`note_cutoff`/`note_drive` on `note_on` handles), so it's polyphonic on one slot.

### easel (machine — a west-coast voice, from easel.c)

| recipe | engine | params | notes |
|---|---|---|---|
| easel/voice | FM | A2 D0 S9 R120 · FILTER_LOW 300–8000 (gate) · DRIVE_FOLD 0–`fold`×gate · held · `note_harmonics`=RATIO, `note_timbre`=cross-mod | The Buchla complex-osc voice: an FM tone (ratio + index = west-coast cross-mod, ridden live) through a wavefolder, gated by a low-pass gate (note_vol + note_cutoff coupled, `cut = 300 + 7700·g^1.6`). The function generator (rise/fall, one-shot/cycle) or finger pressure drives the gate level `g`. |

> Like `lpg`, the instrument is the **gate coupling** + the additive timbre, not a fixed patch — RATIO/
> TIMBRE/FOLD and the function generator are all played live. Far brighter to gate than lpg's triangle
> because the FM osc + folder make rich harmonics for the lowpass to remove.

### loopstation (synth — 7 fixed tracks, from loopstation.c)

| name | engine | recipe | character |
|---|---|---|---|
| sine/kick | SINE | A0 D130 S0 R60 · pitch-env 0→90→26ms | Punchy kick, pitch sweep sharp→thump. |
| noise/snare | NOISE | A0 D90 S0 R80 · BP1800/4 | Snappy snare, tight bandpass mid-range. |
| noise/hat | NOISE | A0 D25 S0 R30 · HP6500/6 | Crisp closed hat, bright highpass sizzle. |
| saw/bass | SAW | A2 D160 S4 R120 · LP750/7 · cut-env 0→140→1400ms | Fat plucky bass, filter envelope sweeps closed. |
| pulse/lead | SQUARE | A4 D120 S5 R160 · duty0.25 · LFO_PITCH 5.5Hz/0.25 | Thin vibrato lead, tight pulse width. |
| sine/theremin | SINE | A40 D100 S7 R200 · LFO_PITCH 5.5Hz/0.3 · glide30ms | Warm theremin swell, sustained sine, vibrato (live + ghost voices). |
| tri/click | TRI | A0 D30 S0 R20 | Dry triangle metronome click. |

### omnichord (whimsical — harp + 6 drums, from omnichord.c)

The harp is the only explicit `instrument()`; the 6 drum rows use `hit()` convenience calls
(decay-only, no ADSR).

| name | engine | recipe | character |
|---|---|---|---|
| harp/sonic-strings | TRI | A1 D180 S1 R280 · LP2200/4 | Soft plucked bell tone for strumplate glissandos — the melodic voice. |
| drum/kick | TRI | D100ms · pitch 36 (C1) | Deep triangular kick. |
| drum/snare | NOISE | D120ms · pitch 55 | Bright noise snare. |
| drum/hihat | NOISE | D28ms · pitch 84 | Crisp closed hi-hat. |
| drum/ohat | NOISE | D170ms · pitch 84 | Open hi-hat, long ring (same pitch as closed). |
| drum/clap | NOISE | D60ms · pitch 64 | Noise handclap. |
| drum/bass | SQUARE | D110ms · pitch 36+root | Square bass following the selected chord root. |

### fingerdrums (whimsical — play-by-hand kit, FIVE kits, from fingerdrums.c)

Five kits cycled with TAB, each a matched look + sound. A shared 12-slot pool is
re-voiced per kit on switch; voices fire via `schedule_hit` (each role gets its own gate)
and velocity (1..7) comes from vertical hit position. The two ACOUSTIC-style kits share a
perspective layout, the two DIGITAL kits share a pad grid, PIKUNIKU has its own canvas.

**ACOUSTIC** — raw-wave + one modeled `INSTR_MEMBRANE` voice (the toms, `membrane/tom-kit`
above):

| name | engine | recipe | character |
|---|---|---|---|
| acoustic/kick | SINE | A0 D300 S0 R80 · LP220/2 · pitch-env →+28 (0/55) · drive 0.15 | Punchy acoustic kick, short pitch drop, lightly saturated. |
| acoustic/snare-body | SINE | A0 D90 S0 R40 · LP1500/1 · pitch-env →+4 (0/18) | The drum tone under the wires — a tuned thwack. |
| acoustic/snare-snap | NOISE | A0 D120 S0 R60 · BP1900/3 | Bandpassed noise crack — the snare wires (layered over the body). |
| acoustic/hat-closed | NOISE | A0 D45 S0 R25 · HP8500/2 | Tight highpassed tick; chokes the open hat. |
| acoustic/hat-open | NOISE | A0 D60 S2 R220 · HP8200/2 | Sustain>0 so it washes; killed by a closed-hat hit. |
| acoustic/crash | NOISE | A0 D220 S0 R600 · HP5000/1 | Long bright noise wash — the crash cymbal. |
| acoustic/ride | NOISE | A0 D90 S0 R300 · BP7000/3 | Bandpassed noise ping — a ride bell, shorter than the crash. |

**MPC PADS** — 808-style; reuses the **tr808** recipes above (boom kick, sine+noise snare,
retrigger clap, square cowbell). The only divergence is its hats/cymbals, a simpler
NOISE-highpass tick rather than tr808's 3-oscillator square bank.

**PIKUNIKU** — bouncy toy/chiptune voices (genuinely new):

| name | engine | recipe | character |
|---|---|---|---|
| piku/boop-kick | SINE | A0 D190 S0 R70 · LP600/1 · pitch-env →+10 (0/70) | Soft round low "boop" — a cushioned, bouncy kick. |
| piku/bop-snare | TRI | A0 D80 S0 R50 · LP2200/2 · pitch-env →+8 (0/30) | A pitched triangle "bop" — single-layer toy snare. |
| piku/tik-hat | NOISE | A0 D28 S0 R18 · HP7000/1 | A tiny soft tick. |
| piku/boop-tom | TRI | A0 D170 S0 R90 · LP2600/1 · pitch-env →+4 (0/55) | Melodic bouncy boops, played at pitches so you can plink a tune. |
| piku/pop | NOISE | A0 D80 S0 R50 · BP1500/4 | A soft round "pop" clap. |
| piku/ding-sparkle | MALLET | h0.92 t0.6 m0.42 · ring~400ms | An `INSTR_MALLET` glockenspiel chime — the cute melodic accent. |

Master FX: a gentle `chorus(1.3, 0.25, 0.22)` for playful width.

**MAC DEMARCO** (acoustic) — the perspective kit voiced soft & dead (towel kick LP150,
mellow snare, dark HP6500 hats, warm `membrane/tom-kit` at +0.06 semitone detune), then the
whole mix through the woze: `tape(0.45, 0.30, 0.45)` + `chorus(0.8, 0.35, 0.30)` — the
bedroom-tape wow/flutter/warble that IS the sound.

**MAC - TAPE** (digital) — a lo-fi drum-machine version (warm pitched-down SINE kick, soft
synth snare/clap, gentle hats, pitched SINE toms), same woze plus cassette grit:
`tape(0.50, 0.35, 0.50)` + `chorus(0.9, 0.40, 0.35)` + `crush(7.5, 0.6, 0.35)`.

### mariopaint (whimsical — 6 melodic voice stamps, from mariopaint.c)

| name | engine | recipe | character |
|---|---|---|---|
| tri/meow | TRI | 2/120/2/200 · LFO_PITCH 6Hz/0.4 | Vibrato meow with wobble (CAT). |
| sine/bell | SINE | 1/240/0/340 | Bright bell / glock attack (STAR). |
| square/tuba | SQUARE | 2/90/0/90 · duty0.5 · LP700/3 | Warm mellow tuba (MUSH). |
| square/lead | SQUARE | 3/60/5/120 · duty0.15 | Thin bright lead (NOTE). |
| sine/swell | SINE | 70/0/7/380 | Slow-attack soft swell (HEART). |
| saw/harp | SAW | 2/110/1/150 · LP1700/5 | Warm plucky harp (FLWR). |

### mt70 (showcase — Casiotone MT-70, additive SINE stacks, from mt70.c)

Two/three SINE oscillators per key, each with its own decay; some add a MALLET attack or
NOISE click. All use `INSTR_SINE` as the base voice.

| name | engine | recipe | character |
|---|---|---|---|
| sine/piano | SINE | A2 D800 R300 S0 · LP2400 | Plain sine decay — the dullest piano ever. |
| sine/organ | SINE | A10 D100 R80 S6 · LP3400 · o2@19.02st sustains | Fundamental + sustained 3rd harmonic. |
| sine/flute | SINE | A50 D100 R120 S5 · LP2850 · o2@12st decay830ms | Octave overtone fades to a pure sine. |
| sine/vibes | SINE | A2 D1200 R400 S0 · LP4000 · o2@24st decay500ms · mallet(0.25/0.50/0.90) | 4:1 partial decays first — realistic vibraphone. |
| sine/chime | SINE | A1 D1500 R500 S0 · LP5700 · o2@5.01st · mallet(0.80/0.60/0.55) | Two tones a 4th apart, same decay. |
| sine/bells | SINE | A1 D1000 R600 S0 · LP6800 · o2@24st + o3@12st · mallet(0.90/0.70/0.60) | Three sines at +0/+2/+1 octaves — bell timbre. |
| sine/cosmic | SINE | A2 D150 R150 S4 · LP3400 · o2@12st · click(NOISE HP5000) | Click then high octave fades to medium. |
| sine/jzorg | SINE | A2 D100 R60 S5 · LP2850 · o2@19.02st · click(NOISE HP5000) | Hammond-like with percussive key click. |
| sine/celsta | SINE | A1 D600 R300 S0 · LP5700 · o2@19.02st · mallet(0.50/0.55/0.45) | Music box; bass resembles a steel drum. |
| sine/banjo | SINE | A1 D400 R150 S0 · LP3400 · o2@12st + o3@19.02st · mallet(0.10/0.90/0.10) | Hollow and resonant, fast-fading octave + 5th. |

### tb303 (synth — one voice, two wave variants, from tb303.c; ×2 in acidrack.c)

> **The filter is `FILTER_DIODE` since 2026-07-02** (audio-notes §25): a real diode-ladder
> model — ~18dB/oct, bass drains as resonance climbs, saturation INSIDE the loop so it
> growls. Older acid recipes on `FILTER_LOW` (braindance, squarepusher) still work but are
> the clean-SVF approximation — upgrading them is a one-constant swap worth taking when
> touching those carts.

| name | engine | recipe | character |
|---|---|---|---|
| saw/303 | SAW | 2/60/25 S6 · FILTER_DIODE 60–3840Hz/0–15Q · ENV_CUTOFF 0–3000Hz · drive · 0.48 duty · echo | Acid house — saw through the diode ladder, live envelope + drive. The classic TB-303 squelch. |
| square/303 | SQUARE | 2/60/25 S6 · FILTER_DIODE 60–3840Hz/0–15Q · ENV_CUTOFF 0–3000Hz · drive · echo | Same path, square wave — brighter, more digital bite. |

### juno (poly synth — saw+sub+resonant-LP, the chorus IS the patch, from juno.c)

| name | engine | recipe | character |
|---|---|---|---|
| saw/juno | SAW | A24 D0 S6 R460 · FILTER_LOW 200–6000Hz / 0–12Q · sub = root −12 at lower vol · **`chorus(rate,depth,mix)` master BBD** (OFF / I 0.1Hz·0.45 / II 0.22Hz·0.62) | The Roland Juno-6. The dry voice is a plain saw+sub poly synth ("sh101 with more voices"); the **master chorus** is what makes it a Juno — flip I/II and a centered mono chord fans into a lush wide stereo wash (antiphase taps). Chorus is master-wide (not per-slot). |

### solina (string machine — 6 stacked-saw footage tabs, the chorus IS the patch, from solina.c)

The divide-down sibling to juno: where juno's chorus widens *one* voice, solina builds the timbre from **one SAW slot per footage tab** (all firing per held key = the divide-down mix), then the ensemble chorus is its whole identity. Each tab = the same swell envelope at a different octave + cutoff.

| name | engine | recipe | character |
|---|---|---|---|
| saw/solina-tab | SAW | A60–1400 D300 S6 R300–3500 (CRESC/SUST live) · FILTER_LOW (cut×0.5–1.6 TONE)/2 · `instrument_tune` 0.05–0.08 (per-tab detune spread) · LFO_PITCH 0.16Hz/0.04 (tape wow) · brass tabs `instrument_drive` 0.20 | One Solina voice tab. Six slots stacked by footage: Contrabass 16′ (−12, cut 900) · Cello 8′ (0, 1500) · Viola 8′ (0, 2400) · Violin 4′ (+12, 3600) · Trumpet 8′ (brass, 3200) · Horn 4′ (brass, +12, 2600). Bare = a buzzy divide-down organ. |
| (ensemble) | — | **`chorus(rate,depth,mix)` master BBD** — OFF / I 0.9Hz·0.50·0.60 / II 1.6Hz·0.70·0.72 | The triple-BBD string wash. Run lusher/deeper than juno's — it's the entire point of the Solina; off, the stacked saws are static. |

### Whimsical & single-voice synths

| name | source cart | engine | recipe | character |
|---|---|---|---|---|
| pulse/square | stylophone.c | SQUARE | A6 D130 S6 R110 · LP2600/3 · duty0.10–0.50 (TONE) | Buzzy PWM oscillator, nasal→fat sweep. |
| otamatone/reed | otamatone | SQUARE | A8 D90 S6 R130 · duty12% · LP500/9 · LFO_PITCH 6Hz/0.22 | Thin nasal square reed, mouth sweeps the filter live. |
| saw/mouth-harp | mouthharp | SAW | A2 D0 S7 R500 · LP_BAND 700/14 | Buzzy fixed-pitch drone shaped by a dynamic formant (vowel) sweep. |
| noise/tongue-tick | mouthharp | NOISE | A0 D25 S0 R28 | Percussive tongue strike on pluck attack. |
| sine/glass | glassharmonica.c | SINE | A220 D200 S7 R900 · LFO_PITCH 5Hz/0.12 · LFO_VOLUME 0.7Hz/0.18 | Pure sine, faint shimmer + slow breathing tremolo — wet glass. |
| saw/drone-tonic | hurdygurdy | SAW | 140/300/500 S7 · LP600/4 | Warm reedy saw drone on C2 (tonic), crank-controlled. |
| saw/drone-fifth | hurdygurdy | SAW | 140/300/500 S7 · LP600/4 (note_on 43) | Same drone voiced on G2 (fifth). |
| saw/melody-vibrato | hurdygurdy | SAW | 40/200/220 S7 · LP1400/6 · LFO_PITCH 5.5Hz/0.15 | Bright reedy saw with fiddle vibrato — the melody line. |
| sine/bow | musicalsaw | SINE | A120 D200 S7 R600 · LFO_VOLUME 5.2Hz/0.22 | Eerie bowed sine, shimmering vibrato, live wobble-modulated. |
| saw/theremin | heldnotes.c | SAW | A40 D120 S6 R350 · LP1600/11 · LFO_PITCH 5Hz/0.18 | Warm sawtooth pad, resonant lowpass + gentle vibrato. |
| saw/synth-piano | touchpiano | SAW | A8 D140 S6 R260 | Snappy sawtooth synth-piano, quick attack, moderate sustain. |
| voice/formant | vox.c | VOICE | (listed under INSTR_VOICE) | — |

### fartsynth (whimsical — 6 presets, from fartsynth.c)

Synthesis via rapid `note()` hits (every 2 frames) with linear pitch bend + sinusoidal
wobble; no `instrument()` ADSR. Volume fades over the last 25%.

| name | engine | recipe | character |
|---|---|---|---|
| fart/rumbler | SAW | pitch28 len800ms bend−10 wobble3 vol6 | Deep bass fart, downward slide, subtle vibrato. |
| fart/squeaker | SQUARE | pitch60 len250ms bend+6 wobble8 vol5 | High squeaky fart, upward slide, aggressive wobble. |
| fart/trumpet | SAW | pitch44 len500ms bend0 wobble6 vol6 | Mid-range trumpet-ish fart, steady pitch. |
| fart/wetone | NOISE | pitch32 len600ms bend−8 wobble10 vol6 | Noisy wet fart, downward bend, intense wobble. |
| fart/silentbutdeadly | SINE | pitch30 len1000ms bend−4 wobble1 vol2 | Long sine fart, minimal slide, barely audible. |
| fart/machinegun | SQUARE | pitch40 len450ms bend−2 wobble12 vol7 | Rapid-fire square fart, heavy vibrato, max volume. |

> **Cross-ref (raw-wave radio voices):** the dance/groove stations' synth kits and basses
> live on these same raw waves — see [`instrument-presets.md`](instrument-presets.md) for the
> demand side (`drum/french-house-kick`, `tri/disco-bass`, `square/da-funk-lead`, the
> PWM-square lead family, etc.). The drum machines above (808/909/CR-78/drummachine) are the
> *machine* sources those station kits echo.

### modrack (modular patcher — presets are module graphs, from modrack.c)

modrack's presets wire `MOD_*` modules (CLOCK/TURING/GRIDS/MARBLES/TIDES/VOICE/MACRO/SAT…)
into self-running patches, so most are **module wiring, not timbres** and carry no nameable
voice recipe (see "By cart" below). The two **Raymond Scott homages** are the exception —
each builds a distinctive voice worth naming. Both run dirty through `MOD_SAT` (`DRIVE_ASYM`
tube glue, mix 0.8) for the analog character.

| name | engine | recipe | character |
|---|---|---|---|
| modrack/electronium-voice | VOICE (resonant saw) | cut 480 · res 8 · saw · fenv +900 · free-running TIDES (0.13Hz) → cutoff · over a penta-min TURING melody (rnd 0.35, 12-step) · 104 BPM swing 0.10 | The self-composing-machine lead: a resonant saw whose filter slowly morphs under a free-run TIDES LFO so it never quite repeats. MARBLES adds shaped randomness (dens 0.55 / spread 0.6). |
| modrack/bandito-bongos | MEMBRANE (MACRO eng 6) | h0.5 t0.6 m0.1 drive0.2 — struck head between tabla/djembe, edge slap, ~flat | "Bandito the Bongo Artist" — *real* struck-membrane bongos (replacing an earlier MALLET stand-in) fired off the GRIDS snare pattern, over a VOICE pluck bass (cut 350 / res 6 / saw / fenv +1000, an octave down via XPOSE). 100 BPM swing 0.12. |

> **Cross-ref:** the patches themselves (and the rest of the 30+ presets, which are pure
> module wiring) are logged in [`STATUS.md`](../STATUS.md); only these two carry a timbre
> recipe reusable outside modrack.

---

### autorhythm (organ rhythm box — NO new voices, but a voice-ASSIGNMENT recipe, from autorhythm.c)

`autorhythm` plays 76 preset rhythms read off manufacturer service manuals
([`rhythm-box-patterns.md`](../design/rhythm-box-patterns.md), data in
[`runtime/rhythmbox.h`](../../runtime/rhythmbox.h)) and adds **no new timbres at all**: it fires the
shared `sideman.h` tube bank unchanged. What it contributes to this doc is the other half of an
instrument recipe, the part that is usually implicit: **which voice plays which lane**, when the
source will not tell you.

The problem is specific. The FR-2L chart's lane labels sit in a ~75 dpi scan, so the letterforms are
interpolation rather than ink: the labels are weak evidence, not zero and not fact. Ignoring them
entirely (assign by lane order) was tried first and puts the bass drum on the backbeat of every
latin rhythm, which sounds wrong for a reason that has nothing to do with the data. So the cart
reads the label as a HINT, with the two-letter tokens tested before the one-letter ones (`Cy` must
not be read as `C` for claves), and a prime (`Cy'`, `Sd'`) selecting the softer sibling:

| label | voice | why |
|---|---|---|
| `Bd` | `SM_BASS` | bass drum |
| `Sd` / `Sd'` | `SM_BRUSH` / `SM_TEMP1` | **this bank has no snare**; a wire brush stands in |
| `Cy` / `Cy'` | `SM_CYMBAL` / `SM_BRUSH` | the primed lane is the softer cymbal |
| `Hh` | `SM_MARACAS` | a hi-hat is the nearest thing to shaken noise here |
| `Cb` | `SM_WOOD` | cowbell → wood block: the clack, not the pitch |
| `Hb` / `Lb` | `SM_TOM1` / `SM_TOM2` | high / low bongo |
| `Hc` / `Lc` | `SM_TOM1` / `SM_TOM2` | high / low conga |
| `Rs` | `SM_CLAVES` | rim shot |
| `Tb`, `Gu` | `SM_MARACAS` | tambourine, guiro: both shaken/scraped noise |
| `Me` | `SM_WOOD` | the TR-77 metronome, a click, and **off by default** |
| `OUT n` | lane order | the SGS chips label pins, not instruments |

Two honesty notes that belong with the recipe. The bank is a **decade early** for these charts (1959
tubes against a 1969 transistor box and a 1970s chip), so nothing here claims to be the machine's
own voice. And the mapping is rotatable in the cart (`V`), because a hint is a hint: the patterns are
sourced, the voicing is a choice the player can overrule.

**Except the TR-77, which since 2026-11-04 plays its own voices** (`runtime/tr77.h`, below), with the
Side Man maps one `V` press away.

### tr77.h (Roland Rhythm TR-77, 1972, voiced against real one-shots)

Measured with `oneshot-compare.js --rel kick` against the "Vintage Drums and Keys" TR-77 set (local,
for learning only). Levels are dB vs the kick, ours / real; every voice is a short gate into an
EXPONENTIAL release (release ~2.2x the -20 dB time).

| voice | recipe | -20 dB | level |
|---|---|---|---|
| bass drum | SINE 65 Hz (C2), +1 st pitch blip, HIGHPASS 40 (no DC thud); a 140 Hz partner 25 dB down | 125 / 115 ms | ref |
| snare | SINE 355 Hz shell at level .40 + NOISE through LP 9 kHz res 4 | 65 / 70 ms | +0.5 / +0.3 |
| rim shot | TRI note 86 (1175 Hz) through BAND 1100 res 5, 2 ms gate, + a faint 55 Hz knock | 5 / 5 ms | -0.3 / +0.4 |
| hi-hat / cymbal | NOISE through BAND 8550 / 8650 res 15, gate 30 / 90 ms | 30 / 35, 215 / 255 ms | -5.2 / -4.8 |
| high bongo / low bongo / low conga | SINE settling at 361 / 218 / 145 Hz, started 0.3 / 0.15 / 0.5 st flat (the real pitch drifts UP as it dies), HIGHPASS an octave under each | 60 / 75 / 120 ms | +0.7 / +0.4 |
| claves | SINE 2250 Hz | 20 / 20 ms | +0.5 / +0.4 |
| tambourine | NOISE through BAND 4340 res 15 (`TB'` = the same, 5 dB softer) | 175 / 190 ms | -9.2 / -8.9 |
| guiro | INSTR_SCRAPE, the cr78 gourd (75 teeth/s) | | -12.2 / -12.0 |
| cowbell, maracas | **no TR-77 reference**: the CR-78's recipes, at its balance (-9.2 / -6.6) | | |

What it taught, part two ("a tonal thing", by ear, after the levels all matched): **a switched-on decaying
sine is not a resonator.** A bridged-T rings around zero; a sine started at phase 0 leaves its first
half-swing uncancelled, a DC thud under every hit (5-8 dB more energy below 50 Hz on the toms, 17 dB more
at 20 Hz on the kick). A gentle highpass under the note takes it out, and that was the missing magic,
not the levels. Measure the sub band (below 50 Hz, re the hit's total) of any membrane voice built this way.
And the real toms' pitch drifts UP a few cents to a third of a semitone as the ring dies.

The guiro plays from 2026-11-04: CHA-CHA and MAMBO's guiro lane was drawn as BARS (long, short-short per
beat) and left empty in the data; it is now the stroke starts, each held to half a column before the next.

What it taught: the TR-77 kick, hats and tambourine are the CR-78's circuits a few percent apart (65 Hz,
8.4-8.5 kHz, 4.3-4.65 kHz), so the CR-78 recipes were the right starting point. And a click voice must
put its NOTE inside its filter band: a TRI at 1480 Hz through a 1.1 kHz band still measured 1480 Hz and
6 dB quiet. A second set (Reverb's Rhythm 77 pack) disagrees (an 86 Hz kick, 12 kHz hats): another unit
or other settings, kept as the alternative if this one ever sounds wrong.

### drumkit.h's ACOUSTIC kit (2026-11-04, voiced against a real kit)

Tuned against lennartgreen's CC0 "Vintage Hip Hop" kit (`build/refs/drums-cc0`, recorded at one gain,
so it gives the balance too); the voices are drumhand's, carried into the 8-role kit. Every stroke is
booked by the kit's `fire()` hook, levels in the per-note gains (the kit carries the real balance; a
cart's `dk_level` table is just one overall volume, 0.75 in groovebook/rootwalk/dkprobe).

| role | recipe | ours vs real |
|---|---|---|
| kick | MEMBRANE h0.80 t0.12 m0.30 HIGHPASS 28 · note 31 (g .57, 60 ms, morph +0.5: the strike drops from ~90 Hz) + 44 (g .65, the 118 Hz mode) + 72 (g .15, 10 ms, the beater slap) + 27 (g .40, 900 ms, harmonics -0.40: the long 40 Hz BOOM) | spectrum 35-62 Hz within ~3 dB, the boom -28 vs -29 dB at 380 ms, the 90-350 Hz band within ~3 dB over the first 120 ms |
| snare | head MEMBRANE h0.70 t0.15 m0.10 HIGHPASS 100 note 55 g .36 gate 55 + wires (slot DK_L_WIRES) NOISE LP7000/2 g .057 | 205 Hz, -10.0 vs -10.0 dB under the kick |
| hat closed | METAL h0.70 t0.85 m0.85 dec .66 spr .20 LP12500/4 · note 81 g .028 damp .92 | -17.2 vs -17.3 dB, -20 dB at 65 vs 75 ms |
| hat open | same bank · note 77 timbre -0.25 g .039 damp .46 · choked by the closed hat | -14.4 vs -14.5 dB, darker than drumhand's |
| toms | MEMBRANE h0.30 t0.50/0.55 m0.15 HIGHPASS 45/65 · fundamental + a 2nd note 13 semitones up (lo 40 + 53 g .63/.68, hi 47 + 60 g .95/.62) | lo 86 + 183 Hz, hi 129 + 280 Hz (real 269) |
| crash | METAL h0.55 t0.30 m0.30 dec .68 spr .15 LP7000/4 mono · note 96 g .042 | -15.1 vs -15.9 dB, -20 dB at 1.2 s |
| clap | unchanged NOISE BP1500/4 (the reference kit has none) | not measured |

**No DC thud** (2026-11-04): every membrane has a highpass under its note. A voice switched on and left to
decay leaves a low thud a struck head does not (measured 3-26 dB more energy below each drum's note than
the real kit, the snare worst); see the TR-77 recipe for where this was learned.

A GM-style note passed to `dk_fire` (groovebook/rootwalk pass 36/38/41...) transposes the drum from
its anchor (`DK_GM_ANCHOR`), so GM 41 / 48 on TOM_LO are a floor and a rack tom 7 semitones apart.

### drumkit.h's two kits have DIFFERENT loudness shapes (measured, from groovebook.c)

> **The ACOUSTIC half of this section describes the OLD kit** (before 2026-11-04); the current one
> carries a real kit's balance, see above. The ELECTRO numbers still hold.

Not a timbre recipe: a mix one, and the kind of thing that costs an afternoon if you assume it away.
`drumkit.h` ships `DK_ELECTRO` and `DK_ACOUSTIC` behind one role vocabulary, so it is tempting to
treat them as interchangeable and give them one level table. They are not interchangeable. Measured
with a probe cart that fires each role in isolation 1.5 s apart (the crash rings ~1.1 s, so tighter
spacing measures the previous tail), with level and velocity divided back out:

| voice | ELECTRO intrinsic | ACOUSTIC intrinsic |
|---|---|---|
| closed / open hat | -11 dB | -11 dB |
| crash | -20 dB | **-13 dB** |
| toms | -31 dB (sine) | **-38 dB** (membrane) |
| kick | -33 dB (sine) | **-39 dB** (membrane) |
| snare / clap / rim | -36 to -38 dB (band-filtered noise) | -36 to -37 dB |

Two things follow. **The spread inside one kit is up to 28 dB**, so a flat trim buries the quiet
voices: a blanket `instrument_level(slot, 0.45f)` left ELECTRO's kick 19 dB and its snare 26 dB
under the open hat, and the bug reached a shipped cart. And **the two kits need different tables**:
tuning for ELECTRO leaves ACOUSTIC's toms 13 dB below a crash that has taken the lead.

A kick-led balance therefore means pulling the hats down by 26 dB (ELECTRO) or 33 dB (ACOUSTIC),
which lands the mix around -16 and -22 dBFS peak respectively. That is the ceiling, not a choice:
the kick is already at unity gain and velocity 7. `glue()` does not rescue it either, because on
material this transient the average gain reduction is small and so is its automatic makeup (0.35,
0.55 and 0.75 measured within 0.05 dB of each other). If you need it hotter, the answer is a louder
kick voice, not a louder table.

`groovebook` carries both tables and `spec()` guards them structurally: no role may be at zero, the
toms must sit above the closed hat in BOTH kits, and the two tables must differ. Re-measure with
`tools/carts/dkprobe.c` (set `probe_kit`) and a per-window peak read of the WAV; a per-role stem
render (`play.js --solo-slot <base+role>`) is what shows a single buried lane, which the master-bus
level checks cannot see.

### gabberkick (hardcore kick designer, a CART-RENDERED voice, from gabberkick.c)

Not an `INSTR_*` recipe: the cart renders the whole kick in its own C (a 909 sine diving from SWEEP octaves
to the root, a 1.2 ms noise click, hold then decay → 4-peak EQ → TANH/HARD/GABBER distortion → 4-peak EQ →
distortion → 2-peak POST, + a PUNCH (a second midbody gated to its first ms) → GROUP A's EQ and clipper → a
Linkwitz-Riley split into a clean SUB and the top → PERF's peaks → TOTAL's EQ and clipper → a four-point
ENV → a −0.3 dBFS peak limiter; the 909 can be swapped for a saved preset's whole kick, RESAMPLEd),
`sample_load()`s it and plays it on `INSTR_SAMPLE` at its own speed, one render per pitch. The pattern to
copy when a sound is easier to write as a one-shot DSP chain than to voice from engine parts: pad 64
silent samples in front (the sample voice's ~1 ms declick would eat the attack) and ring a few slots so
a playing kick is never replaced. The default kick = DIST1 TANH +12 dB, DIST2 GABBER +6 dB out −9 dB,
its own first 8 ms +6 dB on top, group A +6 dB into a hard clip out −6, split at 120 Hz, TOTAL +3 dB into a
hard clip out −3. Measured identical to GABBERKIX's own renderer: [`design/gabberkick.md`](../design/gabberkick.md).

## By cart

The alternate view — each cart and the recipe names it stocks. Carts with no fixed recipes
(pure live/sequenced patching, or audition tools that modulate one base voice) are noted.

**Showcase carts (the modeled-engine reference rigs):**

- **pluck.c** → pluck/default
- **guitar.c** → guitar/harp · /nylon · /steel · /banjo · /koto · /uke · /pizz · /oud
- **mallet.c** → mallet/marimba · /xylophone · /celesta · /vibraphone · /glockenspiel
- **fm.c** → fm/epiano · /bell · /bass · /brass · /clang
- **epiano** → epiano/rhodes · /rho-brite · /suitcase · /wurli · /wur-buzz · /clav
- **organ.c** → organ/reggae · /combo · /bookerT · /jimmy · /larry · /ballad · /jonlord · /gospel · leslie/off · /slow · /fast
- **pd.c** → pd/cz-bass · /reso-lead · /synth-brass · /sweep-pad · /cz-pluck
- **pdbass.c** → pd/pdbass (the upright's fingerboard on INSTR_PD — an oscillator that glides both ways, so smooth continuous up/down slides + a live TIMBRE distortion slider; the synth-voiced sibling of `upright`)
- **tabla.c** → membrane/tabla · /conga · /bongo · /djembe · /tom
- **reed.c** → reed/clarinet · /sop_sax · /alto_sax · /tenor_sax · /oboe
- **pipe.c** → pipe/flute · /recorder · /pan-pipe · /piccolo · /breathy
- **bowed.c** → bowed/violin · /viola · /cello · /ponticello · /tasto · /tremolo · /pizzicato
- **upright.c** → bowed/upright-pizz · bowed/upright-arco · membrane/upright-body (jazz double bass — pizz + arco are the SAME INSTR_BOWED string via eng_tune(0,1/0); left/right walks frets (re-articulate), pull-up = continuous bend — a waveguide bends up but not down; the wood body is MEMBRANE percussion)
- **piano.c** → piano/grand · /bright · /harpsichord · /dulcimer · /clavichord · /celesta
- **voxlab.c** → voice/gen · /mouth · /creat · /sing
- **mt70.c** → sine/piano · /organ · /flute · /vibes · /chime · /bells · /cosmic · /jzorg · /celsta · /banjo · mallet/struck
- **spacecho** → pluck/guitar (the cart is a tape-echo effect showcase — one fixed voice)

**Roland / classic machines:**

- **tr808.c** → 808/kick · /snare · /tom-lo/mid/hi · /conga-lo/mid/hi · /rimshot · /claves · /clap · /maracas · /cowbell · /cymbal · /hat-open · /hat-closed
- **tr909.c** → tr909/kick · /snare · /ltom/mtom/htom · /rimshot · /clap · /chh · /ohh · /crash · /ride
- **cr78.c** → cr78/kick · /snare-body · /snare-rattle · /rim · /hat-closed · /hat-open · /cymbal-tone · /cymbal-noise · /tambourine · /cowbell · /claves · /maracas · /bongo · /conga · /guiro · /metal-beat
- **scraper.c** → scrape/guiro · /quijada · /cabasa · /ratchet
- **drummachine.c** → drummachine/kick · /snare · /closed_hat · /open_hat · /clap · /bass

**Synths & sequencers:**

- **tb303.c** → saw/303 · square/303 (note: PRESET[] entries are sequencer patterns, not patches)
- **juno.c** → saw/juno (the chorus showcase — the patch is a plain saw+sub poly synth; the `chorus()` master effect IS the Juno)
- **cathedral.c** → organ/cathedral (the reverb showcase — a clean organ that blooms into a hall; `reverb()` is the instrument)
- **mistress.c** → guitar/mistress (the flanger showcase — a strummed steel string through `flanger()`; the swept comb is the instrument)
- **tapeloop.c** → saw/tapeloop (the tape showcase — a soft saw pad through a long echo loop + `tape()`; the wow/flutter/saturation degradation is the instrument)
- **mellotron.c** → user0/mellotron-strings · -choir · -flute · -brass (drawn-wave fakes of a tape "recording" — wave + noise chiff + `chorus`/`tape`/`reverb` reconstruct the recording cues; the ~8s tape-length force-release is the headline. Cousin of tapeloop)
- **clavinet.c** → epiano/clav-wah (the auto-wah showcase — a percussive INSTR_EPIANO clav (h0.85 t0.75 m0.55) through `instrument_wah()`; the envelope-following quack is the instrument)
- **solina.c** → saw/solina-tab (the chorus companion to juno — a divide-down string machine: 6 stacked-saw footage tabs, the ensemble `chorus()` IS the Solina)
- **stylophone.c** → pulse/square · drawn/square · /sine · /sawtooth · /organ
- **loopstation.c** → sine/kick · noise/snare · noise/hat · saw/bass · pulse/lead · sine/theremin · tri/click
- **touchpiano** → saw/synth-piano
- **heldnotes.c** → saw/theremin
- **sh101.c** → no fixed recipes (one unified 4-source mixer instrument; live faders)
- **moog.c** → no fixed recipes (live patch-building playground; its *signal path* is lifted into carlos's `saw/fat-moog` — see [`instrument-presets.md`](instrument-presets.md))
- **modrack.c** → mostly no fixed recipes (sequencer/patcher; PRESETS are module wiring, not timbres) — except the two Raymond Scott homages `modrack/electronium-voice` · `modrack/bandito-bongos`, which name a reusable voice (see the modrack entry above)

**Whimsical instruments:**

- **handpan.c** → handpan/ring · handpan/tok
- **omnichord.c** → harp/sonic-strings · drum/kick · /snare · /hihat · /ohat · /clap · /bass
- **mariopaint.c** → tri/meow · sine/bell · square/tuba · square/lead · sine/swell · saw/harp
- **otamatone** → otamatone/reed
- **mouthharp** → saw/mouth-harp · noise/tongue-tick
- **glassharmonica.c** → sine/glass
- **hurdygurdy** → saw/drone-tonic · saw/drone-fifth · saw/melody-vibrato
- **musicalsaw** → sine/bow
- **martenot.c** → no fixed recipes (one persistent `INSTR_USER0` voice; the timbre is rebuilt live with `wave_set` by summing the lit O/C/G/N stops — a drawbar, not a patch; the touche lever drives `note_vol`+`note_cutoff`, diffuseurs are `instrument_reverb`/`_chorus` sends. + a souffle `INSTR_NOISE` bed)
- **fartsynth** → fart/rumbler · /squeaker · /trumpet · /wetone · /silentbutdeadly · /machinegun
- **multitouch.c** → no fixed recipes (default-MALLET `hit()` per touch; no `instrument()`)

**Voice carts (INSTR_VOICE):**

- **vox.c** → voice/formant
- **say.c** → no fixed recipes (one base voice; CHARS[] are prosody bundles — NORMAL/ROBOT/KID/GIANT/WHISPER)
- **voxab.c** → no fixed recipes (A/B comparator; pairs toggle single voice_param levers)
- **voxpad.c** → no fixed recipes (one base voice; consonant/coda + SIZE/EFFORT performance sliders)

**Sequencers / visual carts (no instrument recipes):**

- **garden.c** → no fixed recipes (procedural music; transient note()/hit()/strum())
- **wowflutter.c** → no fixed recipes (a sequenced Frippertronics-ish loop: held INSTR_PD pad + INSTR_MALLET pentatonic bells + sub thumps, smeared through `echo()`; the `tape()` master insert + transport warble ARE the degradation — the soft-body / visual companion to tapeloop)
