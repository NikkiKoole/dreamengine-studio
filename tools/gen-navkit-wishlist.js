#!/usr/bin/env node
// gen-navkit-wishlist.js — GENERATE docs/design/nk-navkit-wishlist.md: what navkit would need, measured
// from every building the nk-build generator makes (runtime/nkbuild/).
//
// The generator writes navkit's own CellType / MaterialType / FurnitureType numbers and, where 1999 needs
// something navkit lacks, PROPOSED vocabulary (ids >= NK_PROPOSED in nav.h). The checks also say where
// navkit's room detector can't name a room (a GAP) and which capabilities navkit's code doesn't have yet.
// This tool compiles a small C driver against runtime/nkbuild, builds every building kind over a fixed set
// of seeds, and writes what they use and navkit lacks, ranked by how many building kinds need it. Nothing in
// the doc is typed by hand, so it can't drift from the code: rerun after any nkbuild change.
//
//   node tools/gen-navkit-wishlist.js           regenerate the doc
//   node tools/gen-navkit-wishlist.js --check   exit 1 if the doc is stale, or a builder is missing below
//   node tools/gen-navkit-wishlist.js --print   write the doc to stdout instead
//
// Every `static void <name>_build(Prefab *p, ...)` in runtime/nkbuild/*.h must be driven by a row of
// BUILDINGS below (or be listed in VIA as reached through another builder): a new building that isn't
// added here fails --check, so the list never silently leaves one out. Needs clang (macOS dev machines);
// without it the tool prints "skipped" and exits 0.
'use strict'
const fs = require('fs'), path = require('path'), os = require('os'), cp = require('child_process')

const ROOT = path.join(__dirname, '..')
const NKB = path.join(ROOT, 'runtime', 'nkbuild')
const OUT = path.join(ROOT, 'docs', 'design', 'nk-navkit-wishlist.md')
const SEEDS = 20

// [label, header, C statement building into `p` from seed S]
const BUILDINGS = [
  ['galerijflat', 'galerij.h', 'GalLot L = { 70, 22, 2 + S % 8, S % 3, S & 1, S }; gal_build(&p, &L);'],
  ['street row', 'row.h', 'RowLot L = { 4 + S % 5, S % 3, S }; row_build(&p, &L);'],
  ['corner shops', 'row.h', 'RowLot L = { 8, 2, S, 0, 1 }; row_corner_build(&p, &L);'],
  ['cafe', 'row.h', 'RowLot L = { 3, 0, S, SHOP_CAFE + 1 }; row_build(&p, &L);'],
  ['supermarket', 'market.h', 'MarketLot L = { 46, 34, S & 1, S }; market_build(&p, &L);'],
  ['portiekflat', 'portiek.h', 'PortLot L = { 3, 4, S % 3, S }; port_build(&p, &L);'],
  ['factory', 'factory.h', 'FactoryLot L = { 64, 32, S % 3, S }; factory_build(&p, &L);'],
  ['garment atelier', 'atelier.h', 'AtelierLot L = { 12, 18, S & 1, S }; atelier_build(&p, &L);'],
  ['camping', 'camping.h', 'CampLot L = { 100, 2, 1, S }; camping_build(&p, &L);'],
  ['night shelter', 'shelter.h', 'ShelterLot L = { 32, 20, S }; shelter_build(&p, &L);'],
  ['prison', 'prison.h', 'PrisonLot L = { 84, S }; prison_build(&p, &L);'],
  ['koepel prison', 'prison.h', 'PrisonLot L = { 56 + S % 9, S, 1 }; prison_build(&p, &L);'],
  ['station', 'station.h', 'StationLot L = { 90, 4, S & 1, S }; station_build(&p, &L);'],
  ['shopping mall', 'mall.h', 'MallLot L = { 96, S }; mall_build(&p, &L);'],
  ['L-shaped mall', 'mall.h', 'MallLot L = { 110, S, 1 }; mall_l_build(&p, &L);'],
  ['castle', 'castle.h', 'CastleLot L = { 96, 58, S & 1, S }; castle_build(&p, &L);'],
  ['brutalist slab', 'unite.h', 'UniteLot L = { 80, 2, S }; unite_build(&p, &L);'],
  ['kommunalka', 'kommunalka.h', 'KommLot L = { 40, 4, 0, S }; komm_build(&p, &L);'],
  ['dom-kommuna', 'narkomfin.h', 'NarkLot L = { 70, S }; nark_build(&p, &L);'],
  ['khrushchyovka', 'khrushch.h', 'KhrLot L = { 3, 5, S }; khr_build(&p, &L);'],
  ['microrayon', 'microrayon.h', 'MicroLot L = { 2, S }; mr_build(&p, &L);'],
  ['factory-kitchen', 'fkitchen.h', 'FkLot L = { 64, S }; fk_build(&p, &L);'],
  ['office block', 'office.h', 'OfficeLot L = { 96, 4, S }; office_build(&p, &L);'],
  ['primary school', 'school.h', 'SchoolLot L = { 1 + S % 2, S }; school_build(&p, &L);'],
  ['GP practice', 'gp.h', 'GpLot L = { 2 + S % 4, S }; gp_build(&p, &L);'],
  ['hospital', 'hospital.h', 'HospLot L = { 104, 2, S }; hosp_build(&p, &L);'],
  ['park', 'park.h', 'ParkLot L = { 104, 72, S }; park_build(&p, &L);'],
  ['night shop', 'nightshop.h', 'NightLot L = { 9, S }; night_build(&p, &L);'],
  ['restaurant', 'restaurant.h', 'RestLot L = { 18, 0, S }; rest_build(&p, &L);'],
  ['luxe restaurant', 'restaurant.h', 'RestLot L = { 24, 1, S }; rest_build(&p, &L);'],
  ['brownstones', 'brownstone.h', 'BrownLot L = { 4, S }; brown_build(&p, &L);'],
  ['villa', 'villa.h', 'VillaLot L = { 48, 56, S }; villa_build(&p, &L);'],
  ['police station', 'police.h', 'PoliceLot L = { 6 + S % 2, S }; police_build(&p, &L);'],
  ['bar', 'nightlife.h', 'BarLot L = { 16 + S % 3, 0, S }; bar_build(&p, &L);'],
  ['club', 'nightlife.h', 'BarLot L = { 22 + S % 7, 1, S }; bar_build(&p, &L);'],
  ['coffeeshop', 'nightlife.h', 'CoffeeLot L = { 14 + S % 3, S }; coffee_build(&p, &L);'],
  ['public space', 'public.h', 'PubLot L = { S % 3, S }; public_build(&p, &L);'],
  ['casino', 'casino.h', 'CasinoLot L = { 50 + S % 15, S }; casino_build(&p, &L);'],
  ['stolp farm', 'stolp.h', 'StolpLot L = { 22 + S % 3, S }; stolp_build(&p, &L);'],
  ['polder', 'polder.h', 'PolderLot L = { 4 + S % 3, S }; polder_build(&p, &L);'],
  ['pig farm', 'pigfarm.h', 'PigLot L = { S % 3, S }; pigfarm_build(&p, &L);'],
  ['slaughterhouse', 'slaughter.h', 'SlLot L = { S % 2, S }; slaughter_build(&p, &L);'],
  ['volkstuinen', 'volk.h', 'VtLot L = { 6 + S % 3, S }; volk_build(&p, &L);'],
  ['kassen', 'kassen.h', 'KsLot L = { S % 2, S }; kassen_build(&p, &L);'],
  // squat.h ages any building (V in the cart): two of them stand for the transform's vocabulary
  ['squatted portiekflat', 'squat.h', 'PortLot L = { 3, 4, S % 3, S }; port_build(&p, &L); nb_vacate(&p, VC_SQUAT);'],
  ['anti-kraak office block', 'squat.h', 'OfficeLot L = { 96, 4, S }; office_build(&p, &L); nb_vacate(&p, VC_ANTIKRAAK);'],
]
const VIA = { koepel_build: 'prison_build (PrisonLot.koepel)' }   // builders reached through another

const args = process.argv.slice(2)
const CHECK = args.includes('--check'), PRINT = args.includes('--print')

function builders() {   // every builder the headers define
  const out = new Set()
  for (const f of fs.readdirSync(NKB).filter((f) => f.endsWith('.h'))) {
    const src = fs.readFileSync(path.join(NKB, f), 'utf8')
    for (const m of src.matchAll(/static\s+void\s+(\w+_build)\s*\(\s*Prefab\s*\*\s*\w+\s*,/g)) out.add(m[1])
  }
  return [...out].sort()
}

function driver() {
  const heads = [...new Set(BUILDINGS.map((b) => b[1]))]
  let c = '#include <stdio.h>\n#include <string.h>\n' + heads.map((h) => `#include "nkbuild/${h}"\n`).join('') +
    '#include "nkbuild/norms.h"\n#include "nkbuild/flow.h"\nstatic Prefab p;\n' +
    'static void dump(void) {\n' +
    '    nb_nfind = 0; nb_untyped[0] = 0; nb_nuntyped = 0;\n' +
    '    nb_judge(&p); nb_homes(&p);\n' +
    '    nb_wishlist(&p); nb_wish_caps(&p);\n' +
    '    for (int i = 0; i < nb_nwish; i++) printf("W\\t%s\\t%s\\t%d\\n", nb_wish[i].what, nb_wish[i].name, nb_wish[i].count);\n' +
    '    for (int i = 0; i < nb_nfind; i++) if (nb_find[i].sev == NF_GAP) printf("G\\t%s\\t%d\\n", nb_find[i].msg, nb_find[i].count);\n' +
    '    static uint8_t said[RK_COUNT]; memset(said, 0, sizeof said);\n' +
    '    for (int r = 1; r < p.nroom; r++) { const NbJudge *J = &nb_judged[r]; int k = p.room[r].kind;\n' +
    '        if (p.room[r].cells && J->verdict == NF_GAP && J->ntype == NT_GENERIC && rk_expect(k) == NT_GENERIC && !said[k]) { said[k] = 1; printf("T\\t%s\\n", rk_name(k)); } }\n' +
    '}\nint main(void) {\n'
  // the whole proposed vocabulary (to list what no building uses yet)
  c += '    for (int f = NK_PROPOSED; f < NKP_FURN_END; f++) printf("V\\tfurniture\\t%s\\n", nk_furn_name(f));\n'
  c += '    printf("V\\tcell\\t%s\\n", nk_cell_name(NKP_CELL_TURNSTILE));\n'
  c += '    printf("V\\tlayer\\tPIPES (pipeGrid)\\n");\n'
  c += '    for (int m = NK_PROPOSED; m < NKP_MAT_END; m++) printf("V\\tmaterial\\t%s\\n", nk_mat_name(m));\n'
  c += '    for (int k = NK_PROPOSED; k < NKP_CAP_END; k++) if (!nb_cap_built(k)) printf("V\\tcap\\t%s\\n", nb_cap_name(k));\n'
  for (const [label, , stmt] of BUILDINGS)
    c += `    for (int S = 1; S <= ${SEEDS}; S++) { printf("K\\t${label}\\n"); ${stmt} dump(); }\n`
  return c + '    return 0;\n}\n'
}

function run() {
  const dir = path.join(ROOT, 'build', '.nkwish')
  fs.mkdirSync(dir, { recursive: true })
  const src = path.join(dir, 'driver.c'), bin = path.join(dir, 'driver')
  fs.writeFileSync(src, driver())
  cp.execFileSync('clang', ['-O2', '-w', '-I', path.join(ROOT, 'runtime'), '-o', bin, src, '-lm'], { stdio: ['ignore', 'ignore', 'inherit'] })
  return cp.execFileSync(bin, { maxBuffer: 64 << 20 }).toString()
}

const WHAT = [   // section order and wording
  ['material', 'Materials', 'a material navkit has no MaterialType for'],
  ['cell', 'Cells', 'a cell navkit has no CellType for'],
  ['layer', 'Grid layers', 'a per-cell layer navkit has no grid for (counted in cells)'],
  ['furniture', 'Furniture', 'a thing navkit has no FurnitureType for'],
  ['cap', 'Capabilities we propose', 'a station capability neither navkit\'s code nor its capability spec has'],
  ['cap planned', 'Capabilities navkit has planned, not built', 'in navkit\'s capability spec (docs/todo/architecture/capability-based-tasks.md), not yet in its code'],
]

function render(raw) {
  const items = new Map(), gaps = new Map(), untyped = new Map(), vocab = []
  const kinds = []
  let kind = null
  const bump = (map, key, k, n) => { let e = map.get(key); if (!e) map.set(key, e = { kinds: new Map(), total: 0 }); e.kinds.set(k, (e.kinds.get(k) || 0) + n); e.total += n }
  for (const line of raw.split('\n')) {
    const f = line.split('\t')
    if (f[0] === 'K') { kind = f[1]; if (!kinds.includes(kind)) kinds.push(kind) }
    else if (f[0] === 'W') bump(items, f[1] + '\t' + f[2], kind, +f[3])
    else if (f[0] === 'G') bump(gaps, f[1], kind, +f[2])
    else if (f[0] === 'T') bump(untyped, f[1], kind, 1)
    else if (f[0] === 'V') vocab.push([f[1], f[2]])
  }
  const N = kinds.length
  const used = (e) => { const k = [...e.kinds.keys()].sort((a, b) => kinds.indexOf(a) - kinds.indexOf(b))
    if (k.length === N) return 'every kind'
    if (k.length >= N - 8) return 'all but ' + kinds.filter((x) => !e.kinds.has(x)).join(', ')
    return k.join(', ') }
  const rank = (a, b) => b[1].kinds.size - a[1].kinds.size || b[1].total - a[1].total || (a[0] < b[0] ? -1 : 1)
  const fmt = (v) => v >= 10 ? Math.round(v).toLocaleString('en') : v >= 1 ? v.toFixed(1).replace(/\.0$/, '') : '<1'
  const most = (e) => { let bk = '', bv = -1; for (const [k, v] of e.kinds) if (v > bv) { bv = v; bk = k } return `${fmt(bv / SEEDS)} (${bk})` }
  let md = `# What navkit would need (generated)

STATUS: LIVING (regenerated from the code by tools/gen-navkit-wishlist.js; never edited by hand).

<!-- GENERATED by tools/gen-navkit-wishlist.js from runtime/nkbuild: do not edit by hand.
     Regenerate: node tools/gen-navkit-wishlist.js   Drift gate: --check (repo-doctor). -->

Every building kind the nk-build generator makes ([nk-building-generator.md](nk-building-generator.md)),
${N} of them, is built ${SEEDS} times (the seed varies the plan), and everything it uses that navkit's own code
doesn't have yet is counted: vocabulary we had to propose (ids >= \`NK_PROPOSED\` in \`runtime/nkbuild/nav.h\`),
capabilities, and the rooms navkit's room detector (ported in \`check.h\`) can't name. Ranked by how many
building kinds need it: the top of each table is what would unlock the most of the city. "Most in one build"
is the building kind that uses it most, on average over its ${SEEDS} builds (cells for materials and cells,
things otherwise).

`
  for (const [what, title, means] of WHAT) {
    const rows = [...items].filter(([k]) => k.split('\t')[0] === what).sort(rank)
    md += `## ${title}\n\n${means[0].toUpperCase() + means.slice(1)}.\n\n`
    if (!rows.length) { md += '(none in use)\n\n'; continue }
    md += '| | building kinds | most in one build | used by |\n|---|---|---|---|\n'
    for (const [k, e] of rows) md += `| **${k.split('\t')[1]}** | ${e.kinds.size} of ${N} | ${most(e)} | ${used(e)} |\n`
    md += '\n'
  }
  md += `## Rooms navkit can't name\n\nnavkit's room detector has a handful of room types; these intended rooms come out as a generic room\n(no type of their own), counted by building kind.\n\n`
  md += '| room | building kinds | used by |\n|---|---|---|\n'
  for (const [k, e] of [...untyped].sort(rank)) md += `| ${k} | ${e.kinds.size} of ${N} | ${used(e)} |\n`
  md += `\n## Rooms navkit names wrong, and other gaps\n\nThe room detector's verdict differs from the room's intended kind, or a rule of navkit's doesn't fit.\n\n`
  md += '| gap | building kinds | used by |\n|---|---|---|\n'
  for (const [k, e] of [...gaps].sort(rank)) md += `| ${k} | ${e.kinds.size} of ${N} | ${used(e)} |\n`
  const inUse = new Set([...items.keys()].map((k) => k.split('\t')[1]))
  const idle = vocab.filter(([, n]) => !inUse.has(n))
  md += `\n## Proposed, but no building uses it\n\n`
  md += idle.length ? idle.map(([w, n]) => `- ${n} (${w})`).join('\n') + '\n' : '(none: every proposed word is in use)\n'
  return md
}

// ---- main ----
try { cp.execFileSync('clang', ['--version'], { stdio: 'ignore' }) } catch { console.log('gen-navkit-wishlist: skipped (no clang)'); process.exit(0) }
const drove = new Set(BUILDINGS.map((b) => (b[2].match(/(\w+_build)\(/) || [])[1]))
const missing = builders().filter((b) => !drove.has(b) && !VIA[b])
if (missing.length) {
  console.error(`gen-navkit-wishlist: no row drives ${missing.join(', ')}: add the building to BUILDINGS (or VIA) in tools/gen-navkit-wishlist.js`)
  process.exit(1)
}
const md = render(run())
if (PRINT) process.stdout.write(md)
else if (CHECK) {
  const old = fs.existsSync(OUT) ? fs.readFileSync(OUT, 'utf8') : ''
  if (old !== md) { console.error(`gen-navkit-wishlist: ${path.relative(ROOT, OUT)} is stale: run node tools/gen-navkit-wishlist.js`); process.exit(1) }
  console.log(`gen-navkit-wishlist: ok (${BUILDINGS.length} building kinds x ${SEEDS} seeds)`)
} else { fs.writeFileSync(OUT, md); console.log(`wrote ${path.relative(ROOT, OUT)}`) }
