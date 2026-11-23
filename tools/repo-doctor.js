#!/usr/bin/env node
// ============================================================================
// repo-doctor.js — the ONE aggregated health strip over every meta-check.
//
//   node tools/repo-doctor.js          # summary: one ✓/⚠/✗ line per check + a verdict
//   node tools/repo-doctor.js --full   # + dump the full output of every non-clean check
//   node tools/repo-doctor.js --quiet  # CI/hook mode: print only failing GATES, exit 1 if any
//
// THE FRICTION THIS KILLS. The repo has a dozen self-audit tools (lint-docs,
// lint-xrefs, design-board --lint, stale-doc-check, handoff --check, the
// build-* --check staleness gates…) and each requires REMEMBERING a command —
// so in practice they run never, and drift accumulates invisibly (a 2026-07-10
// audit found reflections.html stale, 42 unmarked design docs, and 3 drifted
// driftable snapshots, all flagged by tools nobody had run). This tool runs
// them all, in parallel, and prints one glanceable strip. It is the "check at
// a moment you already visit" answer: bare `orient` embeds the summary, so
// every cold session start sees the strip without asking for it.
//
// TWO TIERS (the balancing act, deliberately):
//   GATES     — a ✗ means a generated artifact or reference is actually broken/
//               stale (lint-docs, lint-carts, the build-* --check family).
//               These fail --quiet.
//   ADVISORY  — a ⚠ is hygiene/backlog, never blocks (design-board --lint's
//               unmarked-docs backlog, stale-doc-check's nudge tiers, missing
//               backlinks, stale handoff lanes, drifted driftable snapshots).
//               (design-board --lint GRADUATED to a gate 2026-07-10 when its
//               42-doc backlog was cleared — the promised path for any advisory
//               check that reaches zero.)
//
// Token/size contract: the SUMMARY is one line per check (counts, never
// listings) — safe to embed in orient. The listings live behind --full, or in
// each tool run directly (every row IS its own tool; run that tool to fix).
// What we deliberately DON'T gate at all: docs/design/driftable-docs.md
// → "what we deliberately don't gate".
//
// Plain node, CommonJS, no deps. Children run in parallel; ~8s total (was ~3s before the
// `sw canvas` row, which COMPILES AND RENDERS drawall — the only check here that builds anything).
// Two consequences worth knowing: the extra ~5s is compile time and does not shrink with --frames,
// and in a multi-agent repo that row goes ✗ whenever the shared engine is momentarily mid-edit by
// someone else. That is a true signal (the engine does not build) but it reads as a canvas
// regression, so check `node tools/canvas-diff.js drawall --golden` directly before believing it.
// ============================================================================

const { exec } = require("child_process");
const path = require("path");

const ROOT = path.resolve(__dirname, "..");
const FULL = process.argv.includes("--full");
const QUIET = process.argv.includes("--quiet");

// count-extracting helpers for advisory ⚠ decisions (exit code alone isn't enough:
// stale-doc-check/lint-xrefs always exit 0 but may report real findings)
const num = (re) => (out) => { const m = out.match(re); return m ? Number(m[1]) : 0; };

const CHECKS = [
  // --- GATES: broken artifact / broken reference ---
  { name: "lint-docs",    tool: "lint-docs.js",          args: [],              gate: true },
  { name: "lint-carts",   tool: "lint-carts.js",         args: [],              gate: true },
  { name: "compendium",   tool: "build-compendium.js",   args: ["--check"],     gate: true },
  { name: "design board", tool: "build-design-board.js", args: ["--check"],     gate: true },
  { name: "band briefs",  tool: "build-band-briefs.js",  args: ["--check"],     gate: true },
  { name: "field notes",  tool: "build-field-notes.js",  args: ["--check"],     gate: true },
  { name: "reflections",  tool: "build-reflections.js",  args: ["--check"],     gate: true },
  { name: "cart index",   tool: "build-cart-index.js",   args: ["--check"],     gate: true },
  { name: "history",      tool: "build-history.js",      args: ["--check"],     gate: true },
  { name: "rhythmbox",    tool: "gen-rhythmbox.js",      args: ["--check"],     gate: true },
  { name: "drumpat",      tool: "gen-drumpat.js",       args: ["--check"],     gate: true },  // runtime/rhythmbox.h is derived from design/rhythm-box-patterns.md; edit the doc, regenerate
  { name: "navkit wishlist", tool: "gen-navkit-wishlist.js", args: ["--check"], gate: true },  // docs/design/nk-navkit-wishlist.md is measured from runtime/nkbuild; rerun the tool after an nkbuild change
  { name: "wavescan",     tool: "gen-wavescan.js",      args: ["--check"],     gate: true },  // runtime/wavescan_data.h is generated from Plinky's recipes; rerun the tool, never hand-edit
  // GATED, unlike the ledger row below it: this asserts the CHECKER against a known-answer fixture,
  // so it is deterministic and must always pass. A red ledger row is a backlog; a red selftest row
  // means the tool's findings cannot be believed at all. See checks-and-oracles.md "self-test the
  // checker". More meta-linters should grow a --selfcheck and join this row.
  { name: "selftest: ledger",  tool: "status-check.js",    args: ["--selfcheck"], gate: true },
  { name: "selftest: xrefs",   tool: "lint-xrefs.js",      args: ["--selfcheck"], gate: true },
  { name: "selftest: doc refs",tool: "stale-doc-check.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: links",   tool: "lint-docs.js",       args: ["--selfcheck"], gate: true },
  { name: "selftest: lanes",   tool: "handoff.js",         args: ["--selfcheck"], gate: true },
  { name: "selftest: cap claims", tool: "lint-capability-claims.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: gate ctl",  tool: "gate-controls.js",           args: ["--selfcheck"], gate: true },
  { name: "selftest: fxicons", tool: "lint-fxicons.js",    args: ["--selfcheck"], gate: true },
  { name: "selftest: aux params", tool: "lint-aux-params.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: seam", tool: "lint-engine-seam.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: pro seam", tool: "pro-check.js",     args: ["--selfcheck"], gate: true },
  // The PUBLISH path's first control. build-site.js is a generator, not a linter, so it never
  // appeared as a gap in gate-controls — but its freshness decision IS a gate, and when it was
  // wrong it pushed a stale wasm to the public gallery while printing "up to date" (2026-09-16,
  // ladderface). Builds nothing: the decision is pure, judged on synthetic files.
  { name: "selftest: web freshness", tool: "build-site.js", args: ["--selfcheck"], gate: true },
  // The first AUDIO gate to join this row. It renders no cart: the pitch detector is pure, so it
  // is judged on synthetic tones with answers known from arithmetic. See its header for why an
  // audio gate needs one at all — the failure mode is going blind, not crying wolf.
  { name: "selftest: tuning", tool: "tune-check.js", args: ["--selfcheck"], gate: true },
  // Second audio gate on this row. Also renders no cart — it synthesises audio whose answer is
  // known by construction, because a clean take and a blind splice detector print the same line.
  { name: "selftest: clicks", tool: "click-check.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: dc", tool: "dc-check.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: levels", tool: "level-check.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: fx", tool: "fx-check.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: soak", tool: "soak-check.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: psola", tool: "psola-check.js", args: ["--selfcheck"], gate: true },
  // SELFCHECK ONLY, on purpose: the full bypass-check renders five WAVs (~35 s) and belongs in the
  // effects-edit loop, not in a health strip. This row gates the analyser, whose three failure
  // verdicts are the interesting half (a byte-identical pair must read INCONCLUSIVE, never PASS).
  { name: "selftest: bypass", tool: "bypass-check.js", args: ["--selfcheck"], gate: true },
  // ANALYSER ONLY — deliberately toolchain-free so this row runs on any machine. The half it cannot
  // reach (does the comparison reach the DSP) is `web-audio-check.js --bypass`, which needs emcc.
  { name: "selftest: web parity", tool: "web-audio-check.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: spec", tool: "spec.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: mirror", tool: "mirror-diff.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: roads", tool: "road-check.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: canvas", tool: "canvas-diff.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: saved state", tool: "lint-saved-state.js", args: ["--selfcheck"], gate: true },
  { name: "selftest: carts",   tool: "lint-carts.js",      args: ["--selfcheck"], gate: true },
  { name: "selftest: fx frame", tool: "lint-fx-frame.js",  args: ["--selfcheck"], gate: true },
  { name: "selftest: ui audit", tool: "ui-audit.js",       args: ["--selfcheck"], gate: true },
  { name: "selftest: dupes",   tool: "cart-dupes.js",     args: ["--selfcheck"], gate: true },
  { name: "selftest: mobile",  tool: "mobile-lint.js",    args: ["--selfcheck"], gate: true },
  { name: "selftest: analyze", tool: "cart-analyze.js",   args: ["--selfcheck"], gate: true },
  { name: "selftest: squishy", tool: "squishy-features.js", args: ["--selfcheck"], gate: true },
  // Joined 2026-07-31 (field note 028): reddit-gaps had printed a confident green verdict table for
  // ten straight rotations while three of its signals were degraded — two of them in the false-
  // NEGATIVE direction, which is self-sealing (no finding means no reason to look). Its --check flag
  // is the older spelling of --selfcheck; both are accepted here.
  { name: "selftest: demand",  tool: "reddit-gaps.js",     args: ["--check"], gate: true },
  { name: "selftest: apps",    tool: "build-app.js",       args: ["--selfcheck"], gate: true },
  // GATED from birth (2026-07-30): mechanical (an FX_* kind either has a glyph or it doesn't),
  // and it was written already AT zero after fixing the two kinds that had shipped without one —
  // so there is no backlog to work down first, unlike the ledger row above.
  { name: "fx glyphs",    tool: "lint-fxicons.js",       args: ["--strict"],    gate: true },
  { name: "engine seam", tool: "lint-engine-seam.js",  args: ["--strict"],    gate: true },
  { name: "saved state", tool: "lint-saved-state.js",  args: ["--strict"],    gate: true },
  // The PRO entitlement seam. It is a gate row rather than an advisory one because pro.h fails
  // OPEN: a target that forgot to link the real answer does not misbehave, it silently gives the
  // paid features away, and nothing else in the repo can see that.
  { name: "pro seam",    tool: "pro-check.js",          args: ["--quiet"],     gate: true },
  // JOINED 2026-08-14, and the reason is the whole point of the two-row pattern above. The aux-param
  // SELFTEST row had been green for weeks while the lint ITSELF was red: the per-instance refactor
  // moved `eng_p[]` into sound_ctx.h, the lint read only sound.h, and it reported three findings on
  // a healthy engine that nobody saw, because nothing here ran it against the real source. A
  // selftest row proves the checker works on a fixture; only this row proves it is looking at the
  // repo. Any lint worth a --selfcheck row is worth this one too.
  { name: "aux params",  tool: "lint-aux-params.js",   args: ["--quiet"],     gate: true },
  // JOINED 2026-08-16, and it is the aux-param story again in the one place that HURTS: the store
  // path. Nothing in this repo ran build-app.js — only a human about to ship did — so when
  // SOUND_CART_CTX moved into the generated sound_ctx.h and the parser still grepped sound.h, EVERY
  // app build was dead for weeks behind a fully green board, and the error blamed the wrong file.
  // This stages every apps/*/app.json through the real front half. ⚠ It stops before the first
  // clang, so a cart that no longer COMPILES still breaks an archive and this stays green — that
  // half is build-all.js. It covers what build-all cannot see: the manifest, the roster, the ctx
  // cap, the engine constants the builder reads.
  { name: "app manifests", tool: "build-app.js",       args: ["--check"],     gate: true },
  // JOINED 2026-08-14, at zero from birth. Every engine static must be either moved into a context
  // or written down in ctx-classification.json with a reason. It checks the CLASS the per-instance
  // refactor kept failing at — a group moved HALF way — rather than its instances, and it found two
  // whole files (mic.h, midi_output.h) that had never been classified at all.
  { name: "ctx classified", tool: "ctx-gen.js",        args: ["--verify", "--quiet"], gate: true },
  // GATED from birth for the same reason as fx glyphs above: it was already AT zero (0 findings
  // across 573 carts), so there is no backlog to work down. It had been in NO gate at all, which
  // is why nobody would have noticed if its parser had gone blind — the fixture row above is the
  // other half of that fix. `--strict`, not `--quiet`: quiet prints nothing when clean, which
  // makes the health-strip row read "(no output)".
  { name: "fx per-frame", tool: "lint-fx-frame.js",      args: ["--strict"],    gate: true },
  { name: "status ledger", tool: "status-check.js",       args: ["--check"],     gate: false }, // ADVISORY on purpose: 81 findings on the day it was written (2026-07-30 audit). Gate it once the backlog is worked down, like doc-statuses and xrefs graduated.
  { name: "doc statuses", tool: "design-board.js",       args: ["--lint"],      gate: true }, // GRADUATED 2026-07-10: backlog reached 0 (was 42) — see driftable-docs.md "deliberately don't gate"
  { name: "xrefs",        tool: "lint-xrefs.js",         args: ["--strict"],    gate: true }, // GRADUATED 2026-07-10: both tiers reached 0 (were 58/203) — exempt classes documented in its header
  { name: "icon mask",    tool: "icon-mask.js",          args: ["--check"],     gate: true }, // committed app-icon mask vs Apple's ictool; skips (exit 0) without Xcode
  // The SOFTWARE-CANVAS regression gate. Added 2026-07-30 after it was found RED FOR 20 DAYS: the
  // golden was blessed at 23:30:33 and `drawall: exercise engine blend()` landed at 23:33:28 without
  // re-blessing, and because `--golden` was a manual command nobody ran it while every other gate
  // stayed green. That is exactly the failure this tool exists to stop. Unlike the parity check
  // (GPU vs SW, which needs a 64px budget because GPUs break texel ties differently), this one
  // compares the SW render against a committed PNG and is deterministic everywhere, so it is
  // pixel-exact and a real gate. Costs ~5s and runs in parallel with the rest, so the strip goes
  // ~3.5s -> ~5.2s rather than 8.7s.
  { name: "sw canvas",    tool: "canvas-diff.js",        args: ["drawall", "--golden"], gate: true },
  // --- ADVISORY: hygiene / backlog / nudges ---
  { name: "handoff",      tool: "handoff.js",            args: ["--check"] },
  { name: "driftable",    tool: "stale-doc-check.js",    args: ["--driftable"], warn: num(/(\d+) likely drifted/) },
  // ADVISORY on purpose despite currently sitting at 0: it JUDGES prose with regexes, so a
  // legitimately-historical claim can fire in a way no discriminator sees. The fix is one
  // acknowledgement line, never a code change — so this must not be able to block anyone.
  // Graduate it to a gate (--strict) if it holds at 0 through a few real staleness cycles.
  { name: "cap claims",   tool: "lint-capability-claims.js", args: [], warn: num(/SHIPPED CAPABILITY.*?\((\d+)\)/) },
  { name: "doc freshness",tool: "stale-doc-check.js",    args: [],              warn: num(/(\d+) broken/) },
  // ADVISORY and it should stay that way: a gate without a control is a QUESTION ("what would you
  // break to make this go red?"), not a defect — plenty of gates fail loudly and need nothing. It is
  // here for the same reason --selfcheck spread from 4 audio tools to 15: nobody fixes what nobody counts.
  { name: "gate controls",tool: "gate-controls.js",      args: ["--quiet"],     warn: num(/· (\d+) with neither/) },
];

// For a clean check the tool's own final summary line is the row. For a non-clean
// one prefer its count-headers ("ERRORS (1)", "NO STATUS LINE (42)") or STALE line —
// the last line of a failing linter is usually just its stats footer.
function pickSummary(out, status) {
  const lines = out.split("\n").map((l) => l.trim()).filter(Boolean);
  if (status !== "ok") {
    const hits = lines
      .filter((l) => /STALE|^[A-Z][A-Z0-9 -]+\(\d/.test(l))
      .map((l) => (l.match(/^([A-Z][A-Z0-9 -]+\([^)]*\))/) || [null, l])[1])
      .slice(0, 3);
    if (hits.length) return hits.join(" · ").slice(0, 110);
  }
  return (lines[lines.length - 1] || "(no output)").slice(0, 110);
}

function run(check) {
  return new Promise((resolve) => {
    exec(
      `node ${JSON.stringify(path.join(ROOT, "tools", check.tool))} ${check.args.join(" ")}`,
      { cwd: ROOT, timeout: 120000, maxBuffer: 16 * 1024 * 1024 },
      (err, stdout, stderr) => {
        const out = `${stdout || ""}${stderr || ""}`;
        const code = err ? (typeof err.code === "number" ? err.code : 1) : 0;
        const status =
          code !== 0 ? (check.gate ? "fail" : "warn")
          : check.warn && check.warn(out) > 0 ? "warn"
          : "ok";
        resolve({ ...check, code, out, summary: pickSummary(out, status), status });
      }
    );
  });
}

(async () => {
  const results = await Promise.all(CHECKS.map(run));
  const fails = results.filter((r) => r.status === "fail");
  const warns = results.filter((r) => r.status === "warn");

  if (QUIET) {
    for (const r of fails) console.error(`✗ ${r.name} — ${r.summary}`);
    process.exit(fails.length ? 1 : 0);
  }

  const ICON = { ok: "✓", warn: "⚠", fail: "✗" };
  console.log("REPO DOCTOR (each row is its own tool — run it directly to fix; --full for detail)");
  for (const r of results) {
    const cmd = `${r.tool}${r.args.length ? " " + r.args.join(" ") : ""}`;
    console.log(`  ${ICON[r.status]} ${r.name.padEnd(13)} ${r.summary}${r.status === "ok" ? "" : `   [${cmd}]`}`);
  }
  console.log(
    `${results.length} checks · ${results.length - fails.length - warns.length} clean · ` +
    `${warns.length} advisory · ${fails.length} failing` +
    (fails.length ? "  ← fix the ✗ rows (generated artifact or reference is actually stale/broken)" : "")
  );

  if (FULL) {
    for (const r of results.filter((x) => x.status !== "ok")) {
      console.log(`\n───── ${r.name} (${r.tool} ${r.args.join(" ")}) — exit ${r.code} ─────`);
      console.log(r.out.trimEnd());
    }
  }
  process.exit(0);
})();
