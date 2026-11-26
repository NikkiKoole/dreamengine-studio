/* de:meta
{
  "slug": "gabberkick",
  "title": "gabberkick",
  "status": "active",
  "created": "2026-11-26",
  "kind": ["instrument"],
  "genre": null,
  "teaches": ["drum-synthesis"],
  "homage": "GABBERKIX by Presethead (2026), a hardcore kick designer firmware for the M-VAVE FM-1",
  "lineage": "A from-scratch rebuild of GABBERKIX's published signal chain (its README is a complete design document), measured sample for sample against its own engine: tools/ref-render/run.sh gabberkix + tools/oneshot-specs/gabberkick.json. Not a code port: GABBERKIX is GPL-3.0, this cart is written in our own words. What is not built yet: docs/design/gabberkick.md.",
  "description": {
    "summary": "A hardcore kick designer: a synthesized 909 (or a kick you made earlier, resampled) driven through extreme EQ, distortion, more EQ and more distortion, a punch for the attack, glued in a clipper, split into a clean sub and the distorted top, clipped again and shaped by an envelope. Throw the dice for a new kick that is never too quiet.",
    "detail": "The trick is EQ in front of distortion. A boost or a deep, narrow cut before a clipper decides what the clipper does, the clipper makes overtones, and the next EQ finds the sweet spots among them before the next clipper presses them together. EQs in a row are only one EQ; the distortions between them make the variety. Pages run in the order of the sound: SRC (the 909, or a saved preset's whole kick played as a sample, so the chain goes over a finished kick again), 909 (a sine diving from a sweep to the root, a noise click, hold then decay), EQ, D1, EQ2, D2, POST, PNCH (the first milliseconds of this kick, or of a saved preset, gated, EQ'd and pushed loud), P.EQ, GROUP A (the body and the punch pressed into one kick by a clipper), SUB (a Linkwitz-Riley split that keeps the lows clean), TOTAL (the last EQ and clipper), ENV (a four-point level line over the whole kick) and PERF (three swept peaks, a drive and a length, to play while the beat runs). Each EQ page draws the curve over the spectrum after the next distortion, so you see what the cut steers. Every kick is rendered whole and played as a sample, re-rendered at each key's pitch, so a higher key is a higher kick, not a shorter one.",
    "controls": "Tabs, 1-9, 0 or TAB: pages. Knobs: drag up/down or scroll. On EQ pages BAND picks the band, or click a numbered dot. SPACE: kick on every beat. R: dice. BACKSPACE: undo the dice, or a SOURCE choice. UP/DOWN or the header's BPM -/+: tempo. LEFT/RIGHT or the header's TR -/+: transpose. Keys (mouse, A-L row, MIDI): a kick at that pitch, G4 is the root. Preset cells: click loads, SAVE then a cell stores. SRC page: SOURCE picks a saved preset to resample (the chain starts blank so you hear it as it was). MASTER volume is on the TOTAL page."
  },
  "todo": [
    "the device around the sound: MIDI clock follow/send, backup import (docs/design/gabberkick.md)",
    "reflow for phones (resizable + safe_rect)"
  ]
}
de:meta */
/* GABBERKICK — the kick, built in layers, all synthesis.
 *
 *   midbody: 909 or a preset's kick (RESAMPLE) -> EQ -> DIST1 -> EQ2 -> DIST2 -> POST --+
 *   punch:   a midbody (this one, or a preset's) -> GATE -> P.EQ -> DRIVE -> GAIN -------+-> GROUP A: EQ -> CLIP
 *   GROUP A -+-> highpass ------------------------+
 *            +-> lowpass -> SUB (env, drive) -----+-> PERF -> TOTAL: EQ -> CLIP -> ENV -> limiter
 *
 * A kick is rendered whole into a buffer (render_kick), loaded into a sample slot, and played back at its
 * own speed. Each pitch is its own render (the 909's root moves; the sweep and the decay keep their times),
 * which is what the FM-1 does too. A small ring of slots lets the last kick finish while the next loads.
 *
 * Reference: GABBERKIX by Presethead, measured against its own engine (tools/ref-render/run.sh gabberkix).
 * Parameter names, units and ranges are the device's, so a NAME=VALUE line means the same kick on both.
 * The code is our own. */
#include "studio.h"
#define UI_KNOB_DRAG_PX 80
#include "ui.h"
#include "keybed.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define RATE    44100
#define MSF     (RATE / 1000.0f)
#define ROOT_HZ 48.999429f                  // G1: TUNE 0
#define ROOT_MIDI 67                        // G4 on the keys plays the root
#define PAD     64                          // silence in front: the sample voice's 1 ms declick lands on it
#define KMAX    (RATE * 5)                  // longest kick (HOLD 1 s + DECAY 4 s)
#define TAPN    8192                        // samples kept at each tap, for the spectra (186 ms)
#define NSLOT   6                           // sample-slot ring
#define SLOT0   5                           // instrument slots SLOT0..SLOT0+NSLOT-1 = sample slots 0..NSLOT-1
#define SRC_MAX RATE                        // RESAMPLE: a source kick is at most a second,
#define SRC_SCALE 8192.0f                   // kept in 16 bits at +-4 full scale (the chain may go over 1)

// ─────────────────────────────────────────────────────────────── parameters ──
enum { U_ST, U_OCT, U_MS, U_PCT, U_DB, U_HZ, U_Q, U_TYPE, U_HZOFF, U_MSOPEN, U_PSRC, U_CLIP, U_SOURCE };
enum { C_LIN, C_LOG, C_SQ };                // how a knob's travel maps onto the range
enum { DT_OFF, DT_TANH, DT_HARD, DT_GABBER, DT_N };
enum { CL_OFF, CL_HARD, CL_SOFT, CL_N };
enum { PS_OFF, PS_SELF, PS_P1, PS_N = PS_P1 + 16 };
enum { B_FREQ, B_GAIN, B_Q, B_N };
enum { D_TYPE, D_DRIVE, D_BIAS, D_OUT, D_MIX, D_N };

// Saved presets are this list, so a parameter is only ever ADDED AT THE END (kick_upgrade fills the rest).
enum {
    P_TUNE, P_SWEEP, P_SWT, P_HOLD, P_DECAY, P_CLICK, P_LEVEL, P_NOISE,
    P_EQ1,
    P_D1   = P_EQ1 + 4 * B_N,
    P_EQ2  = P_D1 + D_N,
    P_D2   = P_EQ2 + 4 * B_N,
    P_POST = P_D2 + D_N,
    P_XFREQ = P_POST + 2 * B_N, P_SGAIN, P_SHOLD, P_SDECAY, P_SDRV,
    P_V1,                                   // the first presets ended here (no punch, group A or TOTAL)
    P_PSRC = P_V1, P_PTUNE, P_PHOLD, P_PDECAY, P_PDRV, P_PGAIN,
    P_PEQ,
    P_AEQ  = P_PEQ + 4 * B_N,
    P_APUSH = P_AEQ + 4 * B_N, P_ACLIP, P_AOUT,
    P_TEQ,
    P_TPUSH = P_TEQ + 4 * B_N, P_TCLIP, P_TOUT,
    P_V2,                                   // the second presets ended here (no PERF, ENV or SOURCE)
    P_PF1 = P_V2, P_PF2, P_PF3, P_PFH, P_PFDRV, P_PFLEN,
    P_EL,                                   // ENV: the level of part j (attack, body, middle, tail)
    P_ET = P_EL + 4,                        // ENV: where part j+1 starts (j 0..2)
    P_SOURCE = P_ET + 3, P_SPITCH, P_SSTART, P_SLEVEL,
    P_N
};

typedef struct { const char *name; short min, max, def; unsigned char unit, curve; } PInfo;

#define BAND(at, n, f) \
    [(at) + B_FREQ] = {"FREQ" n, 20, 19800, f, U_HZ, C_LOG}, \
    [(at) + B_GAIN] = {"GAIN" n, -30, 30, 0, U_DB, C_LIN}, \
    [(at) + B_Q]    = {"Q" n, 10, 3000, 100, U_Q, C_LOG}
#define DIST(at, n, type, drive, out) \
    [(at) + D_TYPE]  = {"TYPE" n, 0, DT_N - 1, type, U_TYPE, C_LIN}, \
    [(at) + D_DRIVE] = {"DRIVE" n, 0, 60, drive, U_DB, C_LIN}, \
    [(at) + D_BIAS]  = {"BIAS" n, -100, 100, 0, U_PCT, C_LIN}, \
    [(at) + D_OUT]   = {"OUT" n, -36, 12, out, U_DB, C_LIN}, \
    [(at) + D_MIX]   = {"MIX" n, 0, 100, 100, U_PCT, C_LIN}

static const PInfo PI[P_N] = {
    [P_TUNE]  = {"TUNE", -12, 12, 0, U_ST, C_LIN},
    [P_SWEEP] = {"SWEEP", 0, 600, 200, U_OCT, C_LIN},
    [P_SWT]   = {"SW.T", 1, 500, 30, U_MS, C_LOG},
    [P_HOLD]  = {"HOLD", 0, 1000, 20, U_MS, C_SQ},
    [P_DECAY] = {"DECAY", 10, 4000, 450, U_MS, C_LOG},
    [P_CLICK] = {"CLICK", 0, 100, 25, U_PCT, C_LIN},
    [P_LEVEL] = {"LEVEL", -36, 12, 0, U_DB, C_LIN},
    [P_NOISE] = {"NOISE", 0, 100, 0, U_PCT, C_LIN},
    BAND(P_EQ1 + 0 * B_N, "1", 50),  BAND(P_EQ1 + 1 * B_N, "2", 100),
    BAND(P_EQ1 + 2 * B_N, "3", 200), BAND(P_EQ1 + 3 * B_N, "4", 500),
    DIST(P_D1, "1", DT_TANH, 12, 0),
    BAND(P_EQ2 + 0 * B_N, "2.1", 100),  BAND(P_EQ2 + 1 * B_N, "2.2", 300),
    BAND(P_EQ2 + 2 * B_N, "2.3", 1000), BAND(P_EQ2 + 3 * B_N, "2.4", 3000),
    DIST(P_D2, "2", DT_GABBER, 6, -9),
    BAND(P_POST + 0 * B_N, "A", 60), BAND(P_POST + 1 * B_N, "B", 3000),
    [P_XFREQ]  = {"X.FREQ", 39, 250, 120, U_HZOFF, C_LOG},
    [P_SGAIN]  = {"S.GAIN", -24, 12, 0, U_DB, C_LIN},
    [P_SHOLD]  = {"S.HOLD", 0, 500, 0, U_MS, C_SQ},
    [P_SDECAY] = {"S.DECAY", 20, 2000, 2000, U_MSOPEN, C_LOG},
    [P_SDRV]   = {"S.DRV", 0, 36, 0, U_DB, C_LIN},
    // the punch: on a new kick this kick's own attack, the first 8 ms, 6 dB up
    [P_PSRC]   = {"SRC", 0, PS_N - 1, PS_SELF, U_PSRC, C_LIN},
    [P_PTUNE]  = {"P.TUNE", -24, 24, 0, U_ST, C_LIN},
    [P_PHOLD]  = {"P.HOLD", 0, 20, 0, U_MS, C_LIN},
    [P_PDECAY] = {"P.DECAY", 1, 200, 8, U_MS, C_LOG},
    [P_PDRV]   = {"P.DRV", 0, 36, 0, U_DB, C_LIN},
    [P_PGAIN]  = {"P.GAIN", -36, 24, 6, U_DB, C_LIN},
    BAND(P_PEQ + 0 * B_N, "P.1", 200),  BAND(P_PEQ + 1 * B_N, "P.2", 800),
    BAND(P_PEQ + 2 * B_N, "P.3", 2500), BAND(P_PEQ + 3 * B_N, "P.4", 6000),
    // group A: a light push into a hard clip
    BAND(P_AEQ + 0 * B_N, "A.1", 60),   BAND(P_AEQ + 1 * B_N, "A.2", 250),
    BAND(P_AEQ + 2 * B_N, "A.3", 1000), BAND(P_AEQ + 3 * B_N, "A.4", 4000),
    [P_APUSH]  = {"PUSH", 0, 36, 6, U_DB, C_LIN},
    [P_ACLIP]  = {"CLIP", 0, CL_N - 1, CL_HARD, U_CLIP, C_LIN},
    [P_AOUT]   = {"A.OUT", -36, 12, -6, U_DB, C_LIN},
    // TOTAL: a light push into a hard clip
    BAND(P_TEQ + 0 * B_N, "T.1", 50),   BAND(P_TEQ + 1 * B_N, "T.2", 150),
    BAND(P_TEQ + 2 * B_N, "T.3", 1000), BAND(P_TEQ + 3 * B_N, "T.4", 4000),
    [P_TPUSH]  = {"T.PUSH", 0, 36, 3, U_DB, C_LIN},
    [P_TCLIP]  = {"T.CLIP", 0, CL_N - 1, CL_HARD, U_CLIP, C_LIN},
    [P_TOUT]   = {"T.OUT", -36, 12, -3, U_DB, C_LIN},
    // PERF: neutral on a new kick (HEIGHT 0: no peaks)
    [P_PF1]    = {"PEAK1", 60, 10000, 300, U_HZ, C_LOG},
    [P_PF2]    = {"PEAK2", 60, 10000, 1000, U_HZ, C_LOG},
    [P_PF3]    = {"PEAK3", 60, 10000, 3000, U_HZ, C_LOG},
    [P_PFH]    = {"HEIGHT", 0, 24, 0, U_DB, C_LIN},
    [P_PFDRV]  = {"DRIVE", -12, 12, 0, U_DB, C_LIN},
    [P_PFLEN]  = {"LENGTH", -50, 50, 0, U_PCT, C_LIN},
    // ENV: flat on a new kick
    [P_EL + 0] = {"ATTACK", -24, 12, 0, U_DB, C_LIN},
    [P_EL + 1] = {"BODY", -24, 12, 0, U_DB, C_LIN},
    [P_EL + 2] = {"MIDDLE", -24, 12, 0, U_DB, C_LIN},
    [P_EL + 3] = {"TAIL", -24, 12, 0, U_DB, C_LIN},
    [P_ET + 0] = {">BODY", 1, 100, 10, U_MS, C_LOG},
    [P_ET + 1] = {">MID", 10, 500, 100, U_MS, C_LOG},
    [P_ET + 2] = {">TAIL", 20, 2000, 300, U_MS, C_LOG},
    // RESAMPLE: the 909 on a new kick
    [P_SOURCE] = {"SOURCE", 0, 16, 0, U_SOURCE, C_LIN},
    [P_SPITCH] = {"PITCH", -24, 24, 0, U_ST, C_LIN},
    [P_SSTART] = {"START", 0, 100, 0, U_MS, C_LIN},
    [P_SLEVEL] = {"S.LEVEL", -24, 12, 0, U_DB, C_LIN},
};
static const char *const DT_NAME[DT_N] = {"OFF", "TANH", "HARD", "GABBER"};
static const char *const CL_NAME[CL_N] = {"OFF", "HARD", "SOFT"};

typedef struct { short v[P_N]; } Kick;

static void kick_default(Kick *k) { for (int i = 0; i < P_N; i++) k->v[i] = PI[i].def; }
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// a preset holding only parameters 0 .. from-1: the rest as a new kick's, but the layers it predates
// switched to straight wires, so it sounds as it did (PERF, ENV and SOURCE are neutral by default)
static void kick_upgrade(Kick *k, int from) {
    for (int i = from; i < P_N; i++) k->v[i] = PI[i].def;
    if (from <= P_PSRC) {
        k->v[P_PSRC] = PS_OFF;
        k->v[P_ACLIP] = CL_OFF; k->v[P_APUSH] = 0; k->v[P_AOUT] = 0;
        k->v[P_TCLIP] = CL_OFF; k->v[P_TPUSH] = 0; k->v[P_TOUT] = 0;
    }
}
// a new SOURCE: the chain blank (EQs flat, no distortion, no punch, the groups and the sub wires, the 909's
// envelope wide open with no dive or click), so the resample sounds as the preset did
static void kick_fresh(Kick *k) {
    int src = k->v[P_SOURCE];
    kick_upgrade(k, 0);
    k->v[P_XFREQ] = PI[P_XFREQ].min;
    k->v[P_D1 + D_TYPE] = DT_OFF;
    k->v[P_D2 + D_TYPE] = DT_OFF;
    k->v[P_SWEEP] = 0;
    k->v[P_CLICK] = 0;
    k->v[P_HOLD] = PI[P_HOLD].max;
    k->v[P_DECAY] = PI[P_DECAY].max;
    k->v[P_SOURCE] = src;
}

// the presets, the tempo, the transpose and the volume: saved between runs
#define PMAX 160                             // room for parameters still to come
typedef struct { int magic, bpm, transpose, used, np; float master; short p[16][PMAX]; } Store;
typedef struct { int magic, bpm, transpose, used; short p[16][P_V1]; } StoreV1;   // the first layout
#define STORE_MAGIC 0x47424B32               // "GBK2"
#define STORE_MAGIC_V1 0x47424B31            // "GBK1"
static Store st;
static int saves;                            // bumps on every SAVE: a resampled source made from it is stale
static Kick preset_kick(int i) { Kick k; memcpy(k.v, st.p[i], sizeof k.v); return k; }
static int preset_used(int i) { return i >= 0 && i < 16 && (st.used >> i & 1); }

static void ptext(int i, int v, char *b, int n) {
    const PInfo *p = &PI[i];
    switch (p->unit) {
    case U_TYPE: snprintf(b, n, "%s", DT_NAME[clampi(v, 0, DT_N - 1)]); break;
    case U_CLIP: snprintf(b, n, "%s", CL_NAME[clampi(v, 0, CL_N - 1)]); break;
    case U_PSRC:
        if (v == PS_OFF) snprintf(b, n, "OFF");
        else if (v == PS_SELF) snprintf(b, n, "SELF");
        else snprintf(b, n, preset_used(v - PS_P1) ? "P%d" : "P%d?", v - PS_P1 + 1);
        break;
    case U_SOURCE:
        if (!v) snprintf(b, n, "909");
        else snprintf(b, n, preset_used(v - 1) ? "P%d" : "P%d?", v);
        break;
    case U_ST:   snprintf(b, n, "%+dst", v); break;
    case U_OCT:  snprintf(b, n, "%d.%02doc", v / 100, v % 100); break;
    case U_PCT:  snprintf(b, n, "%+d%%", v); if (v >= 0 && p->min >= 0) snprintf(b, n, "%d%%", v); break;
    case U_DB:   snprintf(b, n, "%+ddB", v); break;
    case U_Q:    snprintf(b, n, v < 1000 ? "%d.%02d" : "%d.%d", v / 100, v < 1000 ? v % 100 : v % 100 / 10); break;
    case U_HZOFF: if (v == p->min) { snprintf(b, n, "OFF"); break; } /* fallthrough */
    case U_HZ:   if (v >= 1000) snprintf(b, n, "%d.%02dk", v / 1000, v % 1000 / 10); else snprintf(b, n, "%dHz", v); break;
    case U_MSOPEN: if (v == p->max) { snprintf(b, n, "OPEN"); break; } /* fallthrough */
    default:     if (v >= 1000) snprintf(b, n, "%d.%02ds", v / 1000, v % 1000 / 10); else snprintf(b, n, "%dms", v); break;
    }
}

// knob travel u (0..1) <-> value
static float to_u(int i, int v) {
    const PInfo *p = &PI[i];
    float lo = p->min, hi = p->max;
    if (p->curve == C_LOG) return logf(v / lo) / logf(hi / lo);
    if (p->curve == C_SQ)  return sqrtf((v - lo) / (hi - lo));
    return (v - lo) / (hi - lo);
}
static int from_u(int i, float u) {
    const PInfo *p = &PI[i];
    float lo = p->min, hi = p->max, v;
    if (p->curve == C_LOG) v = lo * powf(hi / lo, u);
    else if (p->curve == C_SQ) v = lo + (hi - lo) * u * u;
    else v = lo + (hi - lo) * u;
    return clampi((int)lrintf(v), p->min, p->max);
}

// ─────────────────────────────────────────────────────────────── the DSP ──
// One topology for every filter: the trapezoidal state-variable filter (Andrew Simper, 2013).
// out = m0*in + m1*band + m2*low. A peak at 0 dB is skipped (on = 0).
typedef struct { float g, k, a1, a2, a3, m0, m1, m2; int on; } Svf;
typedef struct { float s1, s2; } SvfZ;

static void svf_set(Svf *f, float hz, float k) {
    if (hz < 20.0f) hz = 20.0f;
    if (hz > 0.45f * RATE) hz = 0.45f * RATE;
    f->g = tanf(3.14159265f * hz / RATE);
    f->k = k;
    f->a1 = 1.0f / (1.0f + f->g * (f->g + f->k));
    f->a2 = f->g * f->a1;
    f->a3 = f->g * f->a2;
}
static void svf_peak3(Svf *f, int hz, int db, int q100) {
    float A = powf(10.0f, db / 40.0f);       // the square root of the gain
    svf_set(f, (float)hz, 1.0f / (q100 * 0.01f * A));
    f->m0 = 1.0f; f->m1 = f->k * (A * A - 1.0f); f->m2 = 0.0f;
    f->on = db != 0;
}
static void svf_peak(Svf *f, const short *b) { svf_peak3(f, b[B_FREQ], b[B_GAIN], b[B_Q]); }
static inline float svf_tick(const Svf *f, SvfZ *z, float x) {
    float v3 = x - z->s2;
    float v1 = f->a1 * z->s1 + f->a2 * v3;
    float v2 = z->s2 + f->a2 * z->s1 + f->a3 * v3;
    z->s1 = 2.0f * v1 - z->s1;
    z->s2 = 2.0f * v2 - z->s2;
    return f->m0 * x + f->m1 * v1 + f->m2 * v2;
}
static inline float eq_tick(const Svf *f, SvfZ *z, int nb, float x) {
    for (int b = 0; b < nb; b++) if (f[b].on) x = svf_tick(&f[b], &z[b], x);
    return x;
}
// the filter's magnitude at hz, from the same coefficients the sound uses (the bilinear map)
static float svf_db(const Svf *f, float hz) {
    float x = tanf(3.14159265f * hz / RATE) / f->g, x2 = x * x;
    float nr = f->m0 * (1.0f - x2) + f->m2, ni = x * (f->m0 * f->k + f->m1);
    float dr = 1.0f - x2, di = f->k * x;
    float num = nr * nr + ni * ni, den = dr * dr + di * di;
    return num < 1e-12f * den ? -120.0f : 10.0f * log10f(num / den);
}

typedef struct { int type, dc; float in, bias, zero, out, mix; } Dist;

static float shape(int type, float u) {      // 1.0 is where it starts to bite
    switch (type) {
    case DT_TANH: return tanhf(u);
    case DT_HARD: return u > 1.0f ? 1.0f : u < -1.0f ? -1.0f : u;
    case DT_GABBER: {                        // 12 dB hotter soft stage, a square term for the even buzz, a hard wall
        float s = tanhf(4.0f * u);
        s = (s + 0.3f * s * s) * 1.4f;
        return s > 1.0f ? 1.0f : s < -1.0f ? -1.0f : s;
    }
    default: return u;
    }
}
static float hard_clip(float x) { return x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x; }
static float soft_clip(float x) {            // straight to half scale, then bent smoothly towards 1
    float a = fabsf(x);
    if (a <= 0.5f) return x;
    float y = 0.5f + 0.5f * tanhf((a - 0.5f) * 2.0f);
    return x < 0.0f ? -y : y;
}
static float clipper(int type, float x) { return type == CL_HARD ? hard_clip(x) : type == CL_SOFT ? soft_clip(x) : x; }

typedef struct Coefs {
    // the midbody
    float inc0, sweep_ratio, sweep_k, decay_k, click, level, noise;
    int hold;
    Svf eq1[4], eq2[4], post[2];
    Dist d1, d2;
    const short *smp;                        // RESAMPLE: the source kick (16-bit), or none: the 909
    int smp_len, smp_start;
    float smp_ratio, smp_level;
    // the punch: its source's midbody (this kick's, or a preset's)
    const struct Coefs *p_src;
    int p_on, p_tune, p_hold;
    float p_decay_k, p_drive, p_level;
    Svf peq[4];
    // group A
    Svf aeq[4]; int a_clip; float a_push, a_out;
    // the sub
    int x_on; Svf xlp, xhp;
    float s_gain, s_drive, s_decay_k; int s_hold;
    // PERF's peaks, TOTAL
    Svf perf[3];
    Svf teq[4]; int t_clip; float t_push, t_out;
    // ENV: four points, a line between them in dB
    int e_on, e_at[3]; float e_db[4];
} Coefs;

static float per_sample_fall(float ms, float db) { return expf(-db * 0.115129255f / (ms * MSF)); }
static float db2lin(float db) { return powf(10.0f, db / 20.0f); }

static void cook_dist(Dist *d, const short *v) {
    d->type = v[D_TYPE];
    d->in = db2lin(v[D_DRIVE]);
    d->bias = v[D_BIAS] * 0.005f;            // 100 %: half way to the bite
    d->zero = shape(d->type, d->bias);
    d->dc = v[D_BIAS] != 0 || d->type == DT_GABBER;
    d->out = db2lin(v[D_OUT]);
    d->mix = v[D_MIX] * 0.01f;
}

// RESAMPLE's source: one buffer for all, the kick of the preset SOURCE names (made when it is chosen,
// and again when that preset is saved anew)
static short src_buf[SRC_MAX];
static int src_len, src_slot = -1, src_saves = -1;

// the midbody (the punch's source needs only this); with_src: may it play the resampled source?
static void cook_mid(const Kick *k, Coefs *c, int with_src) {
    const short *v = k->v;
    c->inc0 = ROOT_HZ * powf(2.0f, v[P_TUNE] / 12.0f) / RATE;
    c->sweep_ratio = powf(2.0f, v[P_SWEEP] / 100.0f) - 1.0f;
    c->sweep_k = expf(-1.0f / (v[P_SWT] * MSF));
    c->hold = (int)(v[P_HOLD] * MSF);
    c->decay_k = per_sample_fall(v[P_DECAY] * (1.0f + v[P_PFLEN] * 0.01f), 60.0f);   // PERF's LENGTH
    c->click = v[P_CLICK] * 0.006f;
    c->level = db2lin(v[P_LEVEL]);
    c->noise = v[P_NOISE] * 0.003f;
    c->smp = with_src && v[P_SOURCE] && src_slot == v[P_SOURCE] - 1 && src_len > 1 ? src_buf : NULL;
    c->smp_len = src_len;
    c->smp_start = (int)(v[P_SSTART] * MSF);
    c->smp_ratio = powf(2.0f, (v[P_SPITCH] + v[P_TUNE]) / 12.0f);
    c->smp_level = db2lin(v[P_SLEVEL]) / SRC_SCALE;
    for (int b = 0; b < 4; b++) {
        svf_peak(&c->eq1[b], &v[P_EQ1 + B_N * b]);
        svf_peak(&c->eq2[b], &v[P_EQ2 + B_N * b]);
    }
    for (int b = 0; b < 2; b++) svf_peak(&c->post[b], &v[P_POST + B_N * b]);
    cook_dist(&c->d1, &v[P_D1]);
    cook_dist(&c->d2, &v[P_D2]);
    if (v[P_PFDRV]) {                        // PERF's DRIVE: both distortions pushed or eased
        float g = db2lin(v[P_PFDRV]);
        c->d1.in *= g; c->d2.in *= g;
    }
}

// everything from the midbody on. psrc: may the punch take a preset as its source (a resample may not)
static void cook_rest(const Kick *k, Coefs *c, Coefs *psrc) {
    const short *v = k->v;
    c->p_on = v[P_PSRC] != PS_OFF;
    c->p_src = c;
    if (psrc && v[P_PSRC] >= PS_P1 && preset_used(v[P_PSRC] - PS_P1)) {   // an empty preset: this kick
        Kick src = preset_kick(v[P_PSRC] - PS_P1);
        cook_mid(&src, psrc, 0);             // its midbody; its own source the 909
        c->p_src = psrc;
    }
    c->p_tune = v[P_PTUNE];
    c->p_hold = (int)(v[P_PHOLD] * MSF);
    c->p_decay_k = per_sample_fall(v[P_PDECAY], 60.0f);
    c->p_drive = v[P_PDRV] ? db2lin(v[P_PDRV]) : 0.0f;
    c->p_level = db2lin(v[P_PGAIN]);
    for (int b = 0; b < 4; b++) {
        svf_peak(&c->peq[b], &v[P_PEQ + B_N * b]);
        svf_peak(&c->aeq[b], &v[P_AEQ + B_N * b]);
        svf_peak(&c->teq[b], &v[P_TEQ + B_N * b]);
    }
    c->a_clip = v[P_ACLIP]; c->a_push = db2lin(v[P_APUSH]); c->a_out = db2lin(v[P_AOUT]);
    c->t_clip = v[P_TCLIP]; c->t_push = db2lin(v[P_TPUSH]); c->t_out = db2lin(v[P_TOUT]);
    c->x_on = v[P_XFREQ] > PI[P_XFREQ].min;
    svf_set(&c->xlp, c->x_on ? v[P_XFREQ] : 100, 1.41421356f);   // Butterworth; twice = Linkwitz-Riley, sums flat
    c->xhp = c->xlp;
    c->xlp.m0 = 0; c->xlp.m1 = 0; c->xlp.m2 = 1;
    c->xhp.m0 = 1; c->xhp.m1 = -1.41421356f; c->xhp.m2 = -1;
    c->xlp.on = c->xhp.on = c->x_on;
    c->s_gain = db2lin(v[P_SGAIN]);
    c->s_drive = v[P_SDRV] ? db2lin(v[P_SDRV]) : 0.0f;
    c->s_hold = (int)(v[P_SHOLD] * MSF);
    c->s_decay_k = v[P_SDECAY] >= PI[P_SDECAY].max ? 1.0f : per_sample_fall(v[P_SDECAY], 60.0f);
    svf_peak3(&c->perf[0], v[P_PF1], v[P_PFH], 200);   // PERF: three peaks of one height, Q 2
    svf_peak3(&c->perf[1], v[P_PF2], v[P_PFH], 200);
    svf_peak3(&c->perf[2], v[P_PF3], v[P_PFH], 200);
    c->e_on = 0;                             // ENV: each point from where the one before ends
    for (int j = 0; j < 4; j++) { c->e_db[j] = v[P_EL + j]; c->e_on |= v[P_EL + j] != 0; }
    for (int j = 0, at = 0; j < 3; j++) {
        int a = (int)(v[P_ET + j] * MSF);
        at = a > at ? a : at + 1;
        c->e_at[j] = at;
    }
}

static float env_db(const Coefs *c, int t) {   // a line through (0, attack), (at0, body), (at1, middle), (at2, tail)
    int t0 = 0;
    for (int j = 0; j < 3; j++) {
        int t1 = c->e_at[j];
        if (t < t1) return c->e_db[j] + (c->e_db[j + 1] - c->e_db[j]) * (float)(t - t0) / (float)(t1 - t0);
        t0 = t1;
    }
    return c->e_db[3];
}

// where the screen listens in
enum { T_D1, T_D2, T_MID, T_PUNCH, T_A, T_OUT, T_N };
static float taps[T_N][TAPN];

static inline float dist_tick(const Dist *d, float *dc, float x) {
    float w = (shape(d->type, x * d->in + d->bias) - d->zero) * d->out;
    float y = x + d->mix * (w - x);
    if (d->dc) {                             // a bias or the gabber's square term leaves DC while the kick sounds
        float o = y - dc[0] + 0.99929f * dc[1];
        dc[0] = y; dc[1] = o; y = o;
    }
    return y;
}

// one midbody: the 909 (or the source kick) and its chain. The kick's own, and the punch's
typedef struct {
    const short *smp; int smp_len; float pos;
    float inc0, inc_sw, phase, sweep, amp, click_env;
    unsigned n1, n2;
    int hold, voice;
    SvfZ ze1[4], ze2[4], zp[2];
    float dc1[2], dc2[2];
} Mid;

static float click_k;
static void mid_start(Mid *m, const Coefs *c, int semis) {
    memset(m, 0, sizeof *m);
    semis = clampi(semis, -24, 24);
    float r = powf(2.0f, semis / 12.0f);
    m->inc0 = c->inc0 * r;
    m->inc_sw = m->inc0 * c->sweep_ratio;
    if (m->inc_sw > 0.2f - m->inc0) m->inc_sw = 0.2f - m->inc0;   // the dive starts at 8.8 kHz at most
    if (c->smp) {                            // RESAMPLE: the source from START, at its speed, the sweep on top
        m->smp = c->smp; m->smp_len = c->smp_len; m->pos = (float)c->smp_start;
        m->inc0 = c->smp_ratio * r;          // (source samples per sample, now)
        m->inc_sw = m->inc0 * c->sweep_ratio;
        if (m->inc_sw > 8.0f * m->inc0) m->inc_sw = 8.0f * m->inc0;
    }
    m->sweep = m->amp = m->click_env = 1.0f;
    m->n1 = 0x12345678u; m->n2 = 0x9E3779B9u;  // the same click and grit every time: a kick is a kick
    m->hold = c->hold;
    m->voice = 1;
}
static float mid_tick(Mid *m, const Coefs *c, float *t_d1, float *t_d2) {
    float s = 0.0f;
    if (m->voice) {                          // the 909
        float inc = m->inc0 + m->inc_sw * m->sweep;
        m->sweep *= c->sweep_k;
        if (m->smp) {                        // the source kick, read between its samples
            int k = (int)m->pos;
            if (k + 1 >= m->smp_len) { m->voice = 0; goto chain; }
            float f = m->pos - (float)k, a = m->smp[k], b = m->smp[k + 1];
            s = (a + (b - a) * f) * c->smp_level * m->amp;
            m->pos += inc;
        } else {
            m->phase += inc; if (m->phase >= 1.0f) m->phase -= 1.0f;
            s = sinf(6.28318531f * m->phase) * m->amp;
        }
        if (m->hold) m->hold--; else m->amp *= c->decay_k;
        m->n1 = m->n1 * 1664525u + 1013904223u;
        s += (float)(int)m->n1 * (1.0f / 2147483648.0f) * m->click_env * c->click;
        if (c->noise > 0.0f) {
            m->n2 = m->n2 * 22695477u + 1u;
            s += (float)(int)m->n2 * (1.0f / 2147483648.0f) * m->amp * c->noise;
        }
        m->click_env *= click_k;
        s *= c->level;
        if (!m->hold && m->amp < 1e-5f && m->click_env < 1e-5f) m->voice = 0;
    }
chain:
    s = eq_tick(c->eq1, m->ze1, 4, s);
    if (c->d1.type != DT_OFF) s = dist_tick(&c->d1, m->dc1, s);
    if (t_d1) *t_d1 = s;
    s = eq_tick(c->eq2, m->ze2, 4, s);
    if (c->d2.type != DT_OFF) s = dist_tick(&c->d2, m->dc2, s);
    if (t_d2) *t_d2 = s;
    return eq_tick(c->post, m->zp, 2, s);
}

#define LIM_CEIL 0.966f                      // -0.3 dBFS
// One kick from silence, at the root + semis, into out[] (up to max). Returns its length.
// want_taps: also fill taps[] (the screen's pictures). limit: the master's peak limiter.
static int render_kick(const Coefs *c, int semis, float *out, int max, int want_taps, int limit) {
    static Mid m, pm;
    SvfZ zpe[4] = {0}, zae[4] = {0}, zte[4] = {0}, zpf[3] = {0}, zl[2] = {0}, zh[2] = {0};
    float s_env = 1, lim = 0, gate = 0, eg = 1, lim_rel = expf(-1.0f / (80.0f * MSF));
    int s_hold = c->s_hold, g_hold = 0, quiet = 0, n;
    click_k = expf(-1.0f / (1.2f * MSF));
    mid_start(&m, c, semis);
    if (c->p_on) { mid_start(&pm, c->p_src, semis + c->p_tune); gate = 1.0f; g_hold = c->p_hold; }
    if (want_taps) memset(taps, 0, sizeof taps);
    for (n = 0; n < max; n++) {
        int tap = want_taps && n < TAPN;
        float d1, d2;
        float s = mid_tick(&m, c, &d1, &d2);
        if (tap) { taps[T_D1][n] = d1; taps[T_D2][n] = d2; taps[T_MID][n] = s; }
        if (c->p_on) {                       // the punch: a midbody's first milliseconds, then its own chain
            float p = 0.0f;
            if (gate > 0.0f) {
                p = mid_tick(&pm, c->p_src, NULL, NULL) * gate;
                if (g_hold) g_hold--; else gate *= c->p_decay_k;
                if (gate < 1e-5f) gate = 0.0f;   // shut: the source stops, P.EQ rings out
            }
            p = eq_tick(c->peq, zpe, 4, p);
            if (c->p_drive > 0.0f) p = hard_clip(p * c->p_drive);   // clipping the punch is allowed, and meant
            p *= c->p_level;
            if (tap) taps[T_PUNCH][n] = p;
            s += p;
        }
        s = eq_tick(c->aeq, zae, 4, s);      // group A: the two layers pressed into one kick
        s = clipper(c->a_clip, s * c->a_push) * c->a_out;
        if (tap) taps[T_A][n] = s;
        if (c->x_on) {                       // the sub: the kick's own lows, clean, with their own envelope
            float lo = svf_tick(&c->xlp, &zl[1], svf_tick(&c->xlp, &zl[0], s));
            float hi = svf_tick(&c->xhp, &zh[1], svf_tick(&c->xhp, &zh[0], s));
            if (c->s_drive > 0.0f) lo = tanhf(lo * c->s_drive);
            s = hi + lo * c->s_gain * s_env;
            if (s_hold) s_hold--; else s_env *= c->s_decay_k;
        }
        s = eq_tick(c->perf, zpf, 3, s);     // PERF's peaks, as if they were TOTAL's own bands
        s = eq_tick(c->teq, zte, 4, s);      // TOTAL
        s = clipper(c->t_clip, s * c->t_push) * c->t_out;
        if (c->e_on) {                       // ENV: a gain each 8 samples
            if ((n & 7) == 0) eg = db2lin(env_db(c, n));
            s *= eg;
        }
        if (limit) {                         // instant attack, 80 ms release
            float a = fabsf(s);
            lim *= lim_rel;
            if (a > lim) lim = a;
            if (lim > LIM_CEIL) s *= LIM_CEIL / lim;
        }
        if (tap) taps[T_OUT][n] = s;
        out[n] = s;
        if (!m.voice && gate <= 0.0f) {      // done once the whole chain has rung out
            if (fabsf(s) < 1e-5f) { if (++quiet >= 2048) { n -= 2047; break; } }
            else quiet = 0;
        }
    }
    return n;
}

static float kbuf[KMAX + PAD];

// RESAMPLE: preset i's whole kick (its own source the 909, its punch its own) into src_buf, as 16 bits
static void make_source(int i) {
    Kick q = preset_kick(i);
    Coefs rc;
    q.v[P_SOURCE] = 0;                       // one level
    cook_mid(&q, &rc, 0);
    cook_rest(&q, &rc, NULL);
    int n = render_kick(&rc, 0, kbuf, SRC_MAX, 0, 0);
    for (int j = 0; j < n; j++) {
        float x = kbuf[j] * SRC_SCALE;
        src_buf[j] = (short)(x > 32767.0f ? 32767.0f : x < -32768.0f ? -32768.0f : x);
    }
    if (n >= SRC_MAX) {                      // longer than the buffer: the last 10 ms faded
        int f = RATE / 100;
        for (int j = 0; j < f; j++) src_buf[n - f + j] = (short)(src_buf[n - f + j] * (float)(f - j) / f);
    }
    src_len = n; src_slot = i; src_saves = saves;
}

static Coefs psrc_coefs;                     // the punch's source when it is a preset
static void cook(const Kick *k, Coefs *c) {
    int s = k->v[P_SOURCE] - 1;
    if (s >= 0 && preset_used(s) && (s != src_slot || src_saves != saves)) make_source(s);
    cook_mid(k, c, 1);
    cook_rest(k, c, &psrc_coefs);
}

// how loud a kick is: one beat at 160 BPM through the limiter, mean square, dBFS
static float loudness(const Coefs *c) {
    int beat = RATE * 60 / 160;
    int n = render_kick(c, 0, kbuf, beat, 0, 1);
    double sum = 0;
    for (int i = 0; i < n; i++) sum += kbuf[i] * kbuf[i];
    sum /= beat;
    return sum > 1e-12 ? 10.0f * log10f((float)sum) : -120.0f;
}

// ─────────────────────────────────────────────────────────────── the dice ──
static unsigned dseed = 0x2545F491u;
static int d_in(int lo, int hi) { dseed = dseed * 1664525u + 1013904223u; return lo + (int)((dseed >> 8) % (unsigned)(hi - lo + 1)); }
static int d_log(int lo, int hi) {           // even over octaves
    dseed = dseed * 1664525u + 1013904223u;
    float u = ((dseed >> 8) & 0xFFFF) / 65535.0f;
    return (int)(lo * powf((float)hi / lo, u) + 0.5f);
}
// every band an extreme peak or dip, as a kick EQ is drawn: cuts deep and narrow, boosts wide.
// no cut inside [keep_lo, keep_hi] (the body stays); no boost above boost_hi; above mild_hi 12 dB at most
static void dice_eq(Kick *k, int base, int flo, int fhi, int keep_lo, int keep_hi, int boost_hi, int mild_hi) {
    for (int b = 0; b < 4; b++) {
        short *v = &k->v[base + B_N * b];
        int cut = d_in(0, 1), f = flo, t;
        for (t = 0; t < 16; t++) {
            f = d_log(flo, fhi);
            if (cut ? f < keep_lo || f > keep_hi : f <= boost_hi) break;
        }
        if (t == 16) cut = 0, f = flo;
        v[B_FREQ] = f;
        v[B_GAIN] = cut ? -d_in(15, 30) : d_in(9, f > mild_hi ? 12 : 24);
        v[B_Q] = cut ? d_log(200, 2500) : d_log(50, 400);
    }
}
static void dice_dist(Kick *k, int at, int lo, int hi) {
    k->v[at + D_TYPE] = d_in(DT_TANH, DT_GABBER);
    k->v[at + D_DRIVE] = d_in(lo, hi);
    k->v[at + D_BIAS] = d_in(0, 2) ? 0 : d_in(-10, 10) * 5;
    k->v[at + D_OUT] = 0;
    k->v[at + D_MIX] = 100;
}
#define RND_LOUD -11.0f
static void dice(Kick *k) {
    Kick d, best = *k; Coefs c;
    float best_off = 1e9f;
    kick_default(&d);
    // POST, TOTAL and PERF back to a new kick's: a colour that suits one throw may not suit the next,
    // and each throw is played from the middle. ENV and SOURCE stay.
    for (int i = P_POST; i < P_POST + 2 * B_N; i++) k->v[i] = d.v[i];
    for (int i = P_TEQ; i <= P_TOUT; i++) k->v[i] = d.v[i];
    for (int i = P_PF1; i <= P_PFLEN; i++) k->v[i] = d.v[i];
    for (int tries = 0; tries < 8; tries++) {
        Kick q = *k;
        float db = -120.0f;
        q.v[P_SWEEP] = d_in(20, 100) * 5;    // the 909's attack: a sweep of 1..5 octaves,
        q.v[P_CLICK] = d_in(0, 40) * 2;      // a click of 0..80 %, a length of 200..900 ms
        q.v[P_DECAY] = d_in(40, 180) * 5;
        dice_eq(&q, P_EQ1, 30, 1000, 35, 90, 1000, 1000);   // the lows steer the first distortion; the body stays
        dice_dist(&q, P_D1, 6, 30);
        dice_eq(&q, P_EQ2, 100, 8000, 0, 0, 5000, 2000);    // the overtones it made, not too shrill
        dice_dist(&q, P_D2, 0, 15);          // milder: a heavy last clip would flatten what the EQs did
        if (d_in(0, 1) == 0) q.v[P_PSRC] = PS_OFF;           // the punch: none one time in two (oldschool)
        else if (q.v[P_PSRC] == PS_OFF) q.v[P_PSRC] = PS_SELF;
        q.v[P_PTUNE] = d_in(-12, 12);
        q.v[P_PHOLD] = d_in(0, 10);
        q.v[P_PDECAY] = d_in(1, 200);
        q.v[P_PGAIN] = d_in(-12, 6);
        dice_eq(&q, P_PEQ, 300, 10000, 0, 0, 10000, 10000);
        q.v[P_XFREQ] = d_log(60, 200);
        q.v[P_SGAIN] = d_in(-3, 6);
        q.v[P_SHOLD] = d_in(0, 100);
        q.v[P_SDECAY] = d_in(0, 2) ? d_in(15, 150) * 10 : PI[P_SDECAY].max;
        q.v[P_NOISE] = d_in(0, 1) ? 0 : d_in(1, 20);
        for (int m = 0; m < 4; m++) {        // DIST2's OUT moved until the kick is as loud as the target
            cook(&q, &c);
            db = loudness(&c);
            if (fabsf(db - RND_LOUD) <= 0.5f) break;
            int out = q.v[P_D2 + D_OUT];
            int to = clampi(out + (int)lrintf(RND_LOUD - db), PI[P_D2 + D_OUT].min, PI[P_D2 + D_OUT].max);
            if (to == out) break;
            q.v[P_D2 + D_OUT] = to;
        }
        if (fabsf(db - RND_LOUD) < best_off) { best_off = fabsf(db - RND_LOUD); best = q; }
        if (best_off <= 1.5f) break;
    }
    *k = best;
}

// ─────────────────────────────────────────────────────────────── state ──
static Kick K, undo_k;
static int has_undo;
static Coefs C;
static int ver = 1;                          // bumps on every change: the slot cache's key
static int slot_ver[NSLOT], slot_semis[NSLOT], slot_len[NSLOT], slot_next;
static float kf[P_N];                        // knob positions 0..1 (kept apart from the ints so slow drags move)
static float master_u;                       // the MASTER knob
static int cur_preset = -1, edited, save_armed;

static void sync_knobs(void) { for (int i = 0; i < P_N; i++) kf[i] = to_u(i, K.v[i]); }
static void changed(void) { cook(&K, &C); ver++; edited = 1; }
static void persist(void) {
#ifndef GK_REFSET
    st.magic = STORE_MAGIC; st.np = P_N; save_bytes(&st, sizeof st);
#endif
}
static void apply_master(void) { for (int s = 0; s < NSLOT; s++) instrument_level(SLOT0 + s, st.master); }

static void store_load(void) {
    static union { Store v2; StoreV1 v1; } raw;
    int n = load_bytes(&raw, sizeof raw);
    memset(&st, 0, sizeof st);
    st.bpm = 160; st.master = 1.0f;
    if (n == (int)sizeof(StoreV1) && raw.v1.magic == STORE_MAGIC_V1) {      // the first layout: 53 parameters
        st.bpm = raw.v1.bpm; st.transpose = raw.v1.transpose; st.used = raw.v1.used; st.np = P_V1;
        for (int i = 0; i < 16; i++) memcpy(st.p[i], raw.v1.p[i], sizeof raw.v1.p[i]);
    } else if (n == (int)sizeof(Store) && raw.v2.magic == STORE_MAGIC) st = raw.v2;
    else return;
    if (st.np < P_N)                         // presets from before a parameter existed: upgraded once
        for (int i = 0; i < 16; i++) { Kick k = preset_kick(i); kick_upgrade(&k, st.np); memcpy(st.p[i], k.v, sizeof k.v); }
    st.np = P_N;
    st.bpm = clampi(st.bpm, 60, 300);
    if (!(st.master >= 0.0f && st.master <= 1.0f)) st.master = 1.0f;
}

// the kick at this pitch, in a sample slot: rendered now unless a slot already holds it
static int kick_slot(int semis, int *len_ms) {
    for (int s = 0; s < NSLOT; s++)
        if (slot_ver[s] == ver && slot_semis[s] == semis) { *len_ms = slot_len[s]; return s; }
    int s = slot_next; slot_next = (slot_next + 1) % NSLOT;
    memset(kbuf, 0, PAD * sizeof(float));
#ifdef GK_REFSET
    int n = render_kick(&C, semis, kbuf + PAD, KMAX, 0, 0);   // the reference is taken before the limiter
#else
    int n = render_kick(&C, semis, kbuf + PAD, KMAX, 0, 1);
#endif
    sample_load(s, kbuf, n + PAD);
    slot_ver[s] = ver; slot_semis[s] = semis;
    slot_len[s] = (n + PAD) * 1000 / RATE + 20;
    *len_ms = slot_len[s];
    return s;
}

// the picture: what the screen shows, recomputed when the kick changes
#define WAVW 316
#define SPN  158
static float wv_lo[WAVW], wv_hi[WAVW], wv_zoom = 1;
static float spec[T_N][SPN];                 // dB, at log-spaced frequencies 20 Hz .. 16 kHz
static int spec_ver[T_N];
static float spec_hz(int i) { return 20.0f * powf(800.0f, i / (float)(SPN - 1)); }
static float outbuf[RATE];                   // the kick at the root, first second (waveform + meter)
static int outlen, pic_ver;

static void spectrum(int tap) {              // computed when a page asks for it (each costs ~1M multiplies)
    static float w[TAPN];
    static int have;
    if (spec_ver[tap] == ver) return;
    spec_ver[tap] = ver;
    if (!have) { for (int i = 0; i < TAPN; i++) w[i] = 0.5f - 0.5f * cosf(6.28318531f * i / (TAPN - 1)); have = 1; }
    for (int k = 0; k < SPN; k++) {          // Goertzel at each column's frequency
        float cw = 2.0f * cosf(6.28318531f * spec_hz(k) / RATE), s1 = 0, s2 = 0;
        for (int i = 0; i < TAPN; i++) { float s0 = taps[tap][i] * w[i] + cw * s1 - s2; s2 = s1; s1 = s0; }
        float p = s1 * s1 + s2 * s2 - cw * s1 * s2;
        spec[tap][k] = 10.0f * log10f(p + 1e-12f) - 10.0f * log10f((float)TAPN * TAPN / 4.0f);
    }
}

static void picture(void) {
    if (pic_ver == ver) return;
    pic_ver = ver;
    outlen = render_kick(&C, 0, outbuf, RATE, 1, 1);
    float pk = 1e-6f;                        // zoom so the body (after the first 10 ms) fills the height
    for (int i = 441; i < outlen; i++) if (fabsf(outbuf[i]) > pk) pk = fabsf(outbuf[i]);
    wv_zoom = 1.0f / pk; if (wv_zoom > 3) wv_zoom = 3; if (wv_zoom < 1) wv_zoom = 1;
    for (int x = 0; x < WAVW; x++) {
        int a = x * RATE / WAVW, b = (x + 1) * RATE / WAVW;
        float lo = 0, hi = 0;
        for (int i = a; i < b && i < outlen; i++) { if (outbuf[i] < lo) lo = outbuf[i]; if (outbuf[i] > hi) hi = outbuf[i]; }
        wv_lo[x] = lo; wv_hi[x] = hi;
    }
}

// ─────────────────────────────────────────────────────────────── playing ──
static int playing, transpose;
static double next_beat;                     // audio_time of the next booked beat
static double kick_t = -1;                   // audio_time of the kick on screen (playhead, flash, meter)
static float meter_db = -48;
#define BEAT_S (60.0 / st.bpm)

static void fire_at(double t, int semis) {
    int len, s = kick_slot(clampi(semis, -24, 24), &len);
    schedule_at(t, 60, SLOT0 + s, 7, len);
    kick_t = t;
}
static void on_key(int midi, int vel) {
    (void)vel;
    int semis = midi - ROOT_MIDI;            // other octaves fold into one down or up, as on the device
    while (semis > 12) semis -= 12;
    while (semis < -12) semis += 12;
    fire_at(audio_time(), semis);
}
static void set_bpm(int b) { st.bpm = clampi(b, 60, 300); persist(); }
static void set_transpose(int t) { transpose = st.transpose = clampi(t, -12, 12); persist(); }
static void roll(void) { undo_k = K; has_undo = 1; dice(&K); changed(); sync_knobs(); }
static void unroll(void) { if (!has_undo) return; Kick t = K; K = undo_k; undo_k = t; changed(); sync_knobs(); }
static void toggle_play(void) { playing = !playing; next_beat = audio_time() + 0.05; }

#ifdef GK_REFSET
// The comparison set: the same lines tools/ref-render/run.sh gabberkix renders through the device's own
// engine. REFPRESETS fill preset slots 1.. (both sides), then each REFSET line is a kick from a new kick's
// defaults: NAME=VALUE sets a parameter, @N plays N semitones from the root, ~ blanks the chain as choosing
// a SOURCE does. One kick every 2 s from 0.5 s; tools/oneshot-specs/gabberkick.json cuts them out.
static const char *const REFPRESETS[] = {
    "TYPE1=3 DRIVE1=20 GAIN2=12 FREQ2=90 DECAY=700",
    "TYPE1=2 DRIVE1=30 TUNE=5 SWEEP=400 CLICK=80 GAIN2.2=-20 Q2.2=900 FREQ2.2=400",
};
static const char *const REFSET[] = {
    "",                                                         // the default kick, the whole chain
    "TYPE1=0 TYPE2=0 X.FREQ=39 SRC=0 PUSH=0 CLIP=0 A.OUT=0 T.PUSH=0 T.CLIP=0 T.OUT=0",   // the bare 909
    "TYPE1=2 DRIVE1=24",                                        // DIST1 HARD
    "TYPE1=3 DRIVE1=18 BIAS1=30",                               // DIST1 GABBER, biased
    "GAIN3=18 Q3=400 DRIVE1=18 GAIN2.2=20 Q2.2=600 TYPE2=2",    // the README's EQ example
    "X.FREQ=80 S.GAIN=6 S.HOLD=40 S.DECAY=300 S.DRV=12",        // the sub, shaped
    "@7 DECAY=900",                                             // a fifth up, longer
    "NOISE=20 CLICK=80 SWEEP=400 SW.T=10",                      // grit, a big click, a deep fast dive
    "GAIN1=-24 FREQ1=150 Q1=1200 GAIN2=12 FREQ2=60 Q2=80 TYPE1=3 DRIVE1=30 GAINA=-6 FREQA=400",
    "TUNE=-5 HOLD=120 LEVEL=-4 MIX1=50 OUT1=-6 GAINB=9 FREQB=2500 QB=150 MIX2=70",   // the v1 knobs left over
    "P.TUNE=12 P.HOLD=3 P.DECAY=25 P.DRV=12 P.GAIN=3 GAINP.2=12 FREQP.2=1500 GAINP.4=-18 QP.4=900",   // punch
    "PUSH=18 CLIP=2 A.OUT=-12 GAINA.2=9 FREQA.2=250 GAINA.4=-15 QA.4=600",                          // group A
    "T.PUSH=12 T.CLIP=2 T.OUT=-9 GAINT.1=6 GAINT.4=-12 QT.4=300 @-3",                               // TOTAL
    "ATTACK=6 BODY=-3 MIDDLE=-12 TAIL=-24 >BODY=5 >MID=80 >TAIL=250",                               // ENV
    "HEIGHT=12 PEAK1=200 PEAK2=900 PEAK3=4000 DRIVE=6 LENGTH=-30",                                  // PERF
    "SRC=3 P.HOLD=6 P.GAIN=0",                                  // the punch from preset 2
    "SOURCE=1 ~ TYPE1=3 DRIVE1=12 PITCH=-5 START=10 S.LEVEL=-3 SWEEP=100 DECAY=500",   // preset 1 resampled
    "SOURCE=2 PITCH=7 @2",                                      // preset 2 resampled, the whole chain over it
};
#define NREF ((int)(sizeof REFSET / sizeof *REFSET))
static void apply_line(Kick *k, const char *src, int *semis) {
    char name[16]; int v, used;
    if (semis) *semis = 0;
    kick_default(k);
    while (*src) {
        while (*src == ' ') src++;
        if (!*src) break;
        if (*src == '~') { kick_fresh(k); src++; continue; }
        if (*src == '@') { int sm = 0; sscanf(src + 1, "%d%n", &sm, &used); src += 1 + used; if (semis) *semis = sm; continue; }
        if (sscanf(src, "%15[^=]=%d%n", name, &v, &used) != 2) break;
        src += used;
        int hit = 0;
        for (int i = 0; i < P_N; i++) if (!strcmp(PI[i].name, name)) k->v[i] = v, hit = 1;
        if (!hit) printh("gabberkick REFSET: no parameter %s", name);
    }
}
static int ref_i = -1;
#endif

// ─────────────────────────────────────────────────────────────── init ──
void init(void) {
    for (int s = 0; s < NSLOT; s++) {
        instrument(SLOT0 + s, INSTR_SAMPLE, 0, 0, 7, 5);
        instrument_sample(SLOT0 + s, s, 60);
        slot_ver[s] = -1;
    }
    for (int a = 0; a < NSLOT; a++)          // one kick at a time, as on the device
        for (int b = 0; b < NSLOT; b++) if (a != b) instrument_choke(SLOT0 + a, SLOT0 + b);
    store_load();
#ifdef GK_REFSET
    st.used = 0;                             // the comparison's own presets, never saved
    for (int i = 0; i < (int)(sizeof REFPRESETS / sizeof *REFPRESETS); i++) {
        Kick k; apply_line(&k, REFPRESETS[i], NULL);
        memcpy(st.p[i], k.v, sizeof k.v); st.used |= 1 << i;
    }
#endif
    transpose = st.transpose;
    master_u = st.master;
    apply_master();
    kick_default(&K);
    cook(&K, &C);
    sync_knobs();
    keybed_config(SLOT0, 3, 22);
    keybed_manage_voices(false);
    keybed_on_note(on_key);
}

// ─────────────────────────────────────────────────────────────── pages ──
// in the order of the sound, so walking through them builds the kick
enum { PG_SRC, PG_909, PG_EQ, PG_D1, PG_EQ2, PG_D2, PG_POST, PG_PNCH, PG_PEQ, PG_A, PG_SUB, PG_TOT, PG_ENV, PG_PERF, PG_N };
static const char *const PG_TAB[PG_N] = {"SRC", "909", "EQ", "D1", "EQ2", "D2", "PST", "PN", "PEQ", "GA", "SUB", "TOT", "ENV", "PRF"};
static const char *const PG_TITLE[PG_N] = {"SOURCE", "909", "EQ", "DISTORTION 1", "EQ 2", "DISTORTION 2", "POST EQ",
                                           "PUNCH", "PUNCH EQ", "GROUP A", "SUB", "TOTAL", "ENVELOPE", "PERFORMANCE"};
static const int PG_COL[PG_N] = {CLR_LIGHT_GREY, CLR_RED, CLR_BLUE_GREEN, CLR_PINK, CLR_TRUE_BLUE, CLR_ORANGE, CLR_GREEN,
                                 CLR_YELLOW, CLR_MEDIUM_GREEN, CLR_PEACH, CLR_INDIGO, CLR_WHITE, CLR_LIME_GREEN, CLR_DARK_ORANGE};
static int page = PG_909, band[PG_N];

static int eq_base(int pg) {
    switch (pg) {
    case PG_EQ: return P_EQ1;  case PG_EQ2: return P_EQ2; case PG_POST: return P_POST;
    case PG_PEQ: return P_PEQ; case PG_A: return P_AEQ;   case PG_TOT: return P_TEQ;
    default: return -1;
    }
}
static int eq_nb(int pg) { return pg == PG_POST ? 2 : 4; }
static const Svf *eq_svf(int pg) {
    switch (pg) {
    case PG_EQ: return C.eq1;  case PG_EQ2: return C.eq2; case PG_POST: return C.post;
    case PG_PEQ: return C.peq; case PG_A: return C.aeq;   default: return C.teq;
    }
}
static int eq_tap(int pg) {                  // the spectrum each EQ is drawn over: after the next distortion
    switch (pg) {
    case PG_EQ: return T_D1;     case PG_EQ2: return T_D2; case PG_POST: return T_MID;
    case PG_PEQ: return T_PUNCH; case PG_A: return T_A;    default: return T_OUT;
    }
}

#define K_BAND   -2
#define K_MASTER -3
// the knobs a page shows: its top row (0..3), then its second row (4..7, the device's SEL-held row)
static void page_knobs(int pg, int *k) {
    for (int i = 0; i < 8; i++) k[i] = -1;
    int e = eq_base(pg);
    switch (pg) {
    case PG_SRC:  { int a[4] = {P_SOURCE, P_SPITCH, P_SSTART, P_SLEVEL}; memcpy(k, a, sizeof a); return; }
    case PG_909:  { int a[8] = {P_SWEEP, P_SWT, P_HOLD, P_DECAY, P_TUNE, P_CLICK, P_LEVEL, P_NOISE}; memcpy(k, a, sizeof a); return; }
    case PG_PNCH: { int a[6] = {P_PSRC, P_PGAIN, P_PHOLD, P_PDECAY, P_PDRV, P_PTUNE}; memcpy(k, a, sizeof a); return; }
    case PG_ENV:  { int a[7] = {P_EL, P_EL + 1, P_EL + 2, P_EL + 3, P_ET, P_ET + 1, P_ET + 2}; memcpy(k, a, sizeof a); return; }
    case PG_PERF: { int a[6] = {P_PFH, P_PF1, P_PF2, P_PF3, P_PFDRV, P_PFLEN}; memcpy(k, a, sizeof a); return; }
    case PG_SUB:  { int a[5] = {P_XFREQ, P_SGAIN, P_SHOLD, P_SDECAY, P_SDRV}; memcpy(k, a, sizeof a); return; }
    case PG_D1: case PG_D2: { int d = pg == PG_D1 ? P_D1 : P_D2; for (int i = 0; i < 4; i++) k[i] = d + i; k[4] = d + D_MIX; return; }
    }
    if (e >= 0) { int b = e + B_N * band[pg]; k[0] = K_BAND; k[1] = b + B_GAIN; k[2] = b + B_Q; k[3] = b + B_FREQ; }
    if (pg == PG_A)   { k[4] = P_APUSH; k[5] = P_ACLIP; k[6] = P_AOUT; }
    if (pg == PG_TOT) { k[4] = P_TPUSH; k[5] = P_TCLIP; k[6] = P_TOUT; k[7] = K_MASTER; }
}

// a knob turned. SOURCE onto a preset blanks the chain (undo takes it back); every change re-cooks
static void set_param(int p, int v) {
    if (v == K.v[p]) return;
    if (p == P_SOURCE && v && preset_used(v - 1)) {
        if (!K.v[P_SOURCE]) { undo_k = K; has_undo = 1; }
        K.v[p] = v;
        kick_fresh(&K);
        changed();
        sync_knobs();
        return;
    }
    K.v[p] = v;
    changed();
}

// ─────────────────────────────────────────────────────────────── update ──
void update(void) {
#ifdef GK_REFSET
    {   // play the comparison set: kick i at 0.5 + 2 i seconds on the sound clock
        double t = audio_time();
        int i = ref_i + 1;
        if (i < NREF && t + 0.15 >= 0.5 + 2.0 * i) {
            int semis; apply_line(&K, REFSET[i], &semis);
            changed();
            fire_at(0.5 + 2.0 * i, semis);
            ref_i = i;
        }
        watch("ref", "%d", ref_i);
    }
#endif
    keybed_update();
    for (int i = 0; i < 9; i++) if (keyp('1' + i)) page = i;
    if (keyp('0')) page = 9;
    if (keyp(KEY_TAB)) page = (page + 1) % PG_N;
    if (keyp('R')) roll();
    if (keyp(KEY_BACKSPACE)) unroll();
    if (keyp(KEY_SPACE)) toggle_play();
    if (keyp(KEY_UP))    set_bpm(st.bpm + 1);
    if (keyp(KEY_DOWN))  set_bpm(st.bpm - 1);
    if (keyp(KEY_RIGHT)) set_transpose(transpose + 1);
    if (keyp(KEY_LEFT))  set_transpose(transpose - 1);
    if (playing) {                           // book the beats that fall in the next 120 ms on the sound clock
        double tnow = audio_time();
        if (next_beat < tnow) next_beat = tnow + 0.02;
        while (next_beat < tnow + 0.12) { fire_at(next_beat, transpose); next_beat += BEAT_S; }
    }
    picture();
    // the meter: the output level after the limiter, falling 30 dB a second
    meter_db -= 30.0f / 60.0f;
    double t = audio_time() - kick_t;
    if (kick_t >= 0 && t >= 0 && t < 1.0) {
        int i = (int)(t * RATE), pk_i = i + 735 < outlen ? i + 735 : outlen;
        float pk = 0;
        for (int j = i; j < pk_i; j++) if (fabsf(outbuf[j]) > pk) pk = fabsf(outbuf[j]);
        float db = pk > 1e-6f ? 20.0f * log10f(pk) : -120.0f;
        if (db > meter_db) meter_db = db;
    }
    if (meter_db < -48) meter_db = -48;
}

// ─────────────────────────────────────────────────────────────── draw ──
#define PX 2
#define PY 23
#define PW 316
#define PH 84

static int db_y(float db, float top, float range) {   // dB -> y in the picture
    float u = (top - db) / range;
    if (u < 0) u = 0; if (u > 1) u = 1;
    return PY + (int)(u * (PH - 1));
}
static int hz_x(float hz) { return PX + (int)(logf(hz / 20.0f) / logf(800.0f) * (PW - 1)); }

static void draw_spectrum(int tap, int col) {
    spectrum(tap);
    for (int i = 0; i < SPN; i++) {
        int x0 = PX + i * PW / SPN, x1 = PX + (i + 1) * PW / SPN;
        int y = db_y(spec[tap][i], 0, 72);
        rectfill(x0, y, x1 - x0, PY + PH - y, col);
    }
}
static void draw_grid(void) {
    static const int F[] = {50, 100, 200, 500, 1000, 2000, 5000, 10000};
    font(FONT_TINY);
    for (int i = 0; i < 8; i++) {
        int x = hz_x(F[i]);
        line(x, PY, x, PY + PH - 1, CLR_DARKER_GREY);
        print(F[i] >= 1000 ? str("%dk", F[i] / 1000) : str("%d", F[i]), x + 1, PY + PH - 6, CLR_DARK_GREY);
    }
    font(FONT_NORMAL);
}

// a set of peaks: each band's own faint curve, their sum bright, a numbered dot per band (click to pick)
static void draw_peaks(const Svf *f, int nb, const int *fr, const int *gn, int *sel, const char *const *lbl, int col) {
    int y0 = db_y(0, 30, 60);
    line(PX, y0, PX + PW - 1, y0, CLR_DARK_GREY);
    for (int b = 0; b < nb; b++) {
        if (!f[b].on) continue;
        int py = -1;
        for (int x = 0; x < PW; x++) {
            float hz = 20.0f * powf(800.0f, x / (float)(PW - 1));
            int y = db_y(svf_db(&f[b], hz), 30, 60);
            if (py >= 0) line(PX + x - 1, py, PX + x, y, sel && b == *sel ? CLR_DARK_GREY : CLR_DARKER_GREY);
            py = y;
        }
    }
    int py = -1;
    for (int x = 0; x < PW; x++) {
        float hz = 20.0f * powf(800.0f, x / (float)(PW - 1)), db = 0;
        for (int b = 0; b < nb; b++) if (f[b].on) db += svf_db(&f[b], hz);
        int y = db_y(db, 30, 60);
        if (py >= 0) line(PX + x - 1, py, PX + x, y, col);
        py = y;
    }
    font(FONT_TINY);
    for (int b = 0; b < nb; b++) {
        int x = hz_x(fr[b]), y = db_y(gn[b], 30, 60), on = sel && b == *sel;
        circfill(x, y, 4, on ? col : CLR_DARK_GREY);
        print(lbl[b], x - 1, y - 2, on ? CLR_BLACK : CLR_WHITE);
        if (sel && mouse_down(0) && abs(mouse_x() - x) <= 5 && abs(mouse_y() - y) <= 5) *sel = b;
    }
    font(FONT_NORMAL);
}
static const char *const NUM[4] = {"1", "2", "3", "4"}, *const AB[2] = {"A", "B"};

static void draw_eq(int pg, int col) {
    int nb = eq_nb(pg), base = eq_base(pg), fr[4], gn[4];
    draw_grid();
    draw_spectrum(eq_tap(pg), CLR_DARKER_BLUE);
    for (int b = 0; b < nb; b++) { fr[b] = K.v[base + B_N * b + B_FREQ]; gn[b] = K.v[base + B_N * b + B_GAIN]; }
    draw_peaks(eq_svf(pg), nb, fr, gn, &band[pg], pg == PG_POST ? AB : NUM, col);
}

static void draw_perf(int col) {           // PERF: its three peaks over the whole kick's spectrum
    int fr[3] = {K.v[P_PF1], K.v[P_PF2], K.v[P_PF3]}, gn[3] = {K.v[P_PFH], K.v[P_PFH], K.v[P_PFH]};
    draw_grid();
    draw_spectrum(T_OUT, CLR_DARKER_BLUE);
    draw_peaks(C.perf, 3, fr, gn, NULL, NUM, col);
}

static void draw_wave(int col) {
    int mid = PY + PH / 2;
    line(PX, mid, PX + PW - 1, mid, CLR_DARKER_GREY);
    for (int x = 0; x < WAVW; x++) {
        int a = mid - (int)(wv_hi[x] * wv_zoom * (PH / 2 - 1)), b = mid - (int)(wv_lo[x] * wv_zoom * (PH / 2 - 1));
        if (a < PY) a = PY; if (b > PY + PH - 1) b = PY + PH - 1;
        line(PX + x, a, PX + x, b, col);
    }
    double t = audio_time() - kick_t;        // the playhead runs through as the kick sounds
    if (kick_t >= 0 && t >= 0 && t < 1.0) { int x = PX + (int)(t * PW); line(x, PY, x, PY + PH - 1, CLR_WHITE); }
    font(FONT_TINY);
    if (wv_zoom > 1.05f) print(str("X%.1f", wv_zoom), PX + PW - 18, PY + 1, CLR_DARK_GREY);
    print("1s", PX + PW - 9, PY + PH - 6, CLR_DARK_GREY);
    font(FONT_NORMAL);
}

static void draw_env(int col) {            // ENV: the kick faint, its level line over it (+12 top, -24 bottom)
    draw_wave(CLR_DARK_GREY);
    int py = -1;
    for (int x = 0; x < PW; x++) {
        float db = C.e_on ? env_db(&C, x * RATE / PW) : 0.0f;
        int y = db_y(db, 12, 36);
        if (py >= 0) line(PX + x - 1, py, PX + x, y, col);
        py = y;
    }
    int y0 = db_y(0, 12, 36);
    font(FONT_TINY);
    print("0dB", PX + 2, y0 - 6, CLR_DARK_GREY);
    for (int j = 0; j < 3; j++) {            // where each part starts
        int x = PX + C.e_at[j] * PW / RATE;
        if (x < PX + PW) circfill(x, db_y(C.e_db[j + 1], 12, 36), 2, col);
    }
    font(FONT_NORMAL);
}

// PNCH: the first 50 ms, the whole kick faint and the punch bright over it
static void draw_punch(int col) {
    const int N = RATE / 20;
    int mid = PY + PH / 2;
    float pk = 1e-6f;
    for (int i = 0; i < N; i++) {
        if (fabsf(taps[T_OUT][i]) > pk) pk = fabsf(taps[T_OUT][i]);
        if (fabsf(taps[T_PUNCH][i]) > pk) pk = fabsf(taps[T_PUNCH][i]);
    }
    float z = (PH / 2 - 1) / pk;
    line(PX, mid, PX + PW - 1, mid, CLR_DARKER_GREY);
    for (int pass = 0; pass < 2; pass++) {
        const float *x = taps[pass ? T_PUNCH : T_OUT];
        for (int c = 0; c < PW; c++) {
            float lo = 0, hi = 0;
            for (int i = c * N / PW; i < (c + 1) * N / PW; i++) { if (x[i] < lo) lo = x[i]; if (x[i] > hi) hi = x[i]; }
            if (hi > lo) line(PX + c, mid - (int)(hi * z), PX + c, mid - (int)(lo * z), pass ? col : CLR_DARK_GREY);
        }
    }
    font(FONT_TINY);
    if (!C.p_on) print("PUNCH OFF", PX + 3, PY + 2, CLR_DARK_GREY);
    print("50ms", PX + PW - 17, PY + PH - 6, CLR_DARK_GREY);
    font(FONT_NORMAL);
}

static void draw_sub(int col) {
    draw_grid();
    draw_spectrum(T_A, CLR_DARKER_BLUE);
    if (!C.x_on) { print("NO SPLIT", PX + PW / 2 - 32, PY + PH / 2 - 4, CLR_DARK_GREY); return; }
    int pl = -1, ph = -1;
    float g = 20.0f * log10f(C.s_gain);
    for (int x = 0; x < PW; x++) {
        float hz = 20.0f * powf(800.0f, x / (float)(PW - 1));
        int yl = db_y(2 * svf_db(&C.xlp, hz) + g, 12, 60), yh = db_y(2 * svf_db(&C.xhp, hz), 12, 60);
        if (pl >= 0) { line(PX + x - 1, pl, PX + x, yl, col); line(PX + x - 1, ph, PX + x, yh, CLR_LIGHT_GREY); }
        pl = yl; ph = yh;
    }
    font(FONT_TINY);
    print("SUB", PX + 3, PY + 2, col);
    print("TOP", PX + PW - 14, PY + 2, CLR_LIGHT_GREY);
    font(FONT_NORMAL);
}

static void draw_source(int col) {
    draw_wave(col);
    font(FONT_TINY);
    const char *s = !K.v[P_SOURCE] ? (st.used ? "THE 909. SOURCE PICKS A SAVED PRESET TO RESAMPLE"
                                              : "THE 909. SAVE A PRESET FIRST, THEN RESAMPLE IT HERE")
                  : !C.smp ? "EMPTY PRESET: PLAYING THE 909"
                  : str("P%d RESAMPLED, %d MS", K.v[P_SOURCE], src_len * 1000 / RATE);
    rectfill(PX, PY, text_width(s) + 5, 8, CLR_BLACK);   // legible over the waveform
    print(s, PX + 2, PY + 2, CLR_LIGHT_GREY);
    font(FONT_NORMAL);
}

void draw(void) {
    cls(CLR_BLACK);
    ui_begin();
    int col = PG_COL[page];
    double since = audio_time() - kick_t;
    // header: the page's title in full; it flashes in the page's colour at each kick and fades
    float fl = kick_t >= 0 && since >= 0 && since < 0.25 ? 1.0f - (float)(since / 0.25) : 0;
    rectfill(0, 0, SCREEN_W, 10, fl > 0.5f ? (col == CLR_WHITE ? CLR_LIGHT_GREY : col) : fl > 0.1f ? CLR_DARKER_GREY : CLR_BROWNISH_BLACK);
    print(PG_TITLE[page], 3, 1, fl > 0.5f ? CLR_BLACK : col);
    font(FONT_SMALL);
    print(str("TR%+d", transpose), 160, 2, transpose ? CLR_WHITE : CLR_LIGHT_GREY);
    print(str("%dBPM", st.bpm), 244, 2, CLR_LIGHT_GREY);
    font(FONT_NORMAL);
    if (ui_button(182, 1, 13, 8, "-")) set_transpose(transpose - 1);
    if (ui_button(197, 1, 13, 8, "+")) set_transpose(transpose + 1);
    if (ui_button(288, 1, 14, 8, "-")) set_bpm(st.bpm - 5);
    if (ui_button(304, 1, 14, 8, "+")) set_bpm(st.bpm + 5);

    // tabs, in the order of the sound
    font(FONT_TINY);
    for (int i = 0; i < PG_N; i++) {
        int x = 2 + i * 15, on = i == page;
        rectfill(x, 12, 14, 9, on ? PG_COL[i] : CLR_DARKER_GREY);
        print(PG_TAB[i], x + 7 - text_width(PG_TAB[i]) / 2, 14, on ? CLR_BLACK : PG_COL[i]);
        if (mouse_down(0) && ui_in(mouse_x(), mouse_y(), x, 12, 14, 9)) page = i;
    }
    font(FONT_NORMAL);
    if (ui_button(214, 12, 34, 9, playing ? "STOP" : "PLAY")) toggle_play();
    if (ui_button(250, 12, 34, 9, "DICE")) roll();
    if (ui_button(286, 12, 32, 9, "UNDO")) unroll();

    // the picture
    rect(PX - 1, PY - 1, PW + 2, PH + 2, CLR_DARKER_GREY);
    clip(PX, PY, PW, PH);
    if (eq_base(page) >= 0) draw_eq(page, col);
    else if (page == PG_D1 || page == PG_D2) { draw_grid(); draw_spectrum(page == PG_D1 ? T_D1 : T_D2, col); }
    else if (page == PG_SUB) draw_sub(col);
    else if (page == PG_PNCH) draw_punch(col);
    else if (page == PG_ENV) draw_env(col);
    else if (page == PG_PERF) draw_perf(col);
    else if (page == PG_SRC) draw_source(col);
    else draw_wave(col);
    clip(0, 0, 0, 0);

    // the knobs: the page's top row, then its second row
    int k[8];
    page_knobs(page, k);
    font(FONT_SMALL);
    for (int i = 0; i < 8; i++) {
        int x = 20 + i * 40, y = 124;
        if (i == 4) line(x - 20, 112, x - 20, 140, CLR_DARKER_GREY);
        if (k[i] == -1) continue;
        char val[16];
        const char *nm;
        if (k[i] == K_BAND) {
            static float bu;
            int nb = eq_nb(page);
            bu = band[page] / (float)(nb - 1);
            if (ui_knob_at(&bu, x, y, 9, NULL)) band[page] = clampi((int)lrintf(bu * (nb - 1)), 0, nb - 1);
            nm = "BAND";
            snprintf(val, sizeof val, page == PG_POST ? (band[page] ? "B" : "A") : "%d", band[page] + 1);
        } else if (k[i] == K_MASTER) {       // the master volume: not part of a preset
            if (ui_knob_at(&master_u, x, y, 9, NULL)) { st.master = master_u; apply_master(); }
            if (ui_released(&master_u)) persist();
            nm = "MASTER";
            snprintf(val, sizeof val, "%d%%", (int)lrintf(st.master * 100));
        } else {
            int p = k[i];
            if (ui_knob_at(&kf[p], x, y, 9, NULL)) set_param(p, from_u(p, kf[p]));
            nm = PI[p].name;
            ptext(p, K.v[p], val, sizeof val);
        }
        print(nm, x - text_width(nm) / 2, 108, i < 4 ? col : CLR_LIGHT_GREY);
        print(val, x - text_width(val) / 2, 136, CLR_WHITE);
    }
    font(FONT_NORMAL);

    // presets: one cell each; SAVE arms, then a cell stores
    font(FONT_SMALL);
    if (ui_button(2, 145, 30, 9, save_armed ? "SAVE?" : "SAVE")) save_armed = !save_armed;
    for (int i = 0; i < 16; i++) {
        int x = 35 + i * 15, used = preset_used(i);
        int c = i == cur_preset ? col : used ? CLR_DARK_GREY : CLR_DARKER_GREY;
        rectfill(x, 145, 13, 9, c);
        print(str("%d", i + 1), x + 7 - text_width(str("%d", i + 1)) / 2, 147, i == cur_preset ? CLR_BLACK : used ? CLR_WHITE : CLR_DARK_GREY);
        if (mouse_pressed(0) && ui_in(mouse_x(), mouse_y(), x, 145, 13, 9)) {
            if (save_armed) {
                memcpy(st.p[i], K.v, sizeof K.v); st.used |= 1 << i; saves++; persist();
                save_armed = 0; cur_preset = i; edited = 0;
                cook(&K, &C); ver++;         // a punch or a SOURCE may take this preset
            } else if (used) { K = preset_kick(i); changed(); sync_knobs(); cur_preset = i; edited = 0; }
        }
    }
    if (cur_preset >= 0) print(str("P%d%s", cur_preset + 1, edited ? " EDITED" : ""), 276, 147, CLR_LIGHT_GREY);
    // the meter: after the limiter, -48..0 dBFS
    int mw = (int)((meter_db + 48) / 48 * 316);
    rectfill(2, 156, 316, 2, CLR_DARKER_GREY);
    if (mw > 0) rectfill(2, 156, mw, 2, meter_db > -1 ? CLR_RED : col);
    font(FONT_NORMAL);

    // the keys: G4 is the root
    keybed_layout(2, 160, 316, 40);
    keybed_draw();
    for (int i = 0; i < keybed_white_count(); i++)
        if (keybed_white_midi(i) == ROOT_MIDI + transpose) {
            int x, y, w, h; keybed_white_rect(i, &x, &y, &w, &h);
            circfill(x + w / 2, y + h - 5, 2, col);
        }
    ui_end();
}
