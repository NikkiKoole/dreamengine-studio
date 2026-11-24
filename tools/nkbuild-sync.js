#!/usr/bin/env node
// nkbuild-sync.js — is runtime/nkbuild/nav.h still a 1:1 mirror of navkit's enums, workshop templates
// and the recipes the factory uses?
//
// The building generator writes navkit's CellType / MaterialType / FurnitureType / WorkshopType
// numbers directly (docs/design/nk-building-generator.md), so a drift (navkit appends or
// reorders a value) would silently turn a wall into something else when a prefab is stamped. This
// reads both sides and compares names IN ORDER (value = position), every workshop's width/height/template
// string (workshops.c workshopDefs[]), and each mirrored recipe row's name, input, output and fuel flag.
//
//   node tools/nkbuild-sync.js            report; exit 1 on drift
//   node tools/nkbuild-sync.js --navkit <dir>   navkit checkout (default ~/Projects/navkit, or $NAVKIT_DIR)
//
// No navkit checkout on this machine -> prints "skipped" and exits 0 (the repo is worked from
// several machines; the mirror is only checkable where navkit lives).
'use strict'
const fs = require('fs'), path = require('path'), os = require('os')

const args = process.argv.slice(2)
const ai = args.indexOf('--navkit')
const NAVKIT = ai >= 0 ? args[ai + 1] : (process.env.NAVKIT_DIR || path.join(os.homedir(), 'Projects', 'navkit'))
const MIRROR = path.join(__dirname, '..', 'runtime', 'nkbuild', 'nav.h')

// [navkit file, navkit enum typedef name, navkit prefix, mirror prefix, mirror count sentinel]
const PAIRS = [
  ['src/world/grid.h', 'CellType', 'CELL_', 'NK_CELL_', 'TYPE_COUNT'],
  ['src/world/material.h', 'MaterialType', 'MAT_', 'NK_MAT_', 'COUNT'],
  ['src/entities/furniture.h', 'FurnitureType', 'FURNITURE_', 'NK_FURN_', 'TYPE_COUNT'],
  ['src/entities/workshops.h', 'WorkshopType', 'WORKSHOP_', 'NK_WS_', 'TYPE_COUNT'],
  // built capability bits (no count sentinel: the last value stands in for it)
  ['src/entities/furniture.h', 'CapabilityFlag', 'CAP_', 'NK_CAPF_', 'SELLING'],
  ['src/simulation/rooms.h', 'RoomType', 'ROOM_TYPE_', 'NT_', 'COUNT'],
  // PLANNED capability types: the spec doc's code block, not code (the station model)
  ['docs/todo/architecture/capability-based-tasks.md', 'CapabilityType', 'CAP_', 'NK_CAP_', 'TYPE_COUNT'],
  ['src/entities/items.h', 'ItemType', 'ITEM_', 'NK_ITEM_', 'TYPE_COUNT'],
  ['src/entities/belts.h', 'BeltDir', 'BELT_', 'NK_BELT_', 'DOWN'],
  ['src/world/grid.h', 'OneWay', 'ONEWAY_', 'NK_ONEWAY_', 'W'],
  ['src/simulation/farming.h', 'CropType', 'CROP_', 'NK_CROP_', 'TYPE_COUNT'],
  ['src/entities/animals.h', 'AnimalType', 'ANIMAL_', 'NK_ANIMAL_', 'PREDATOR'],
]

const stripComments = (s) => s.replace(/\/\*[\s\S]*?\*\//g, '').replace(/\/\/.*$/gm, '')

// names of the typedef enum whose closing "} Name;" matches
function navkitEnum(src, name) {
  const re = new RegExp(`typedef\\s+enum\\s*\\{([^}]*)\\}\\s*${name}\\s*;`)
  const m = stripComments(src).match(re)
  if (!m) return null
  return m[1].split(',').map((t) => t.trim().split('=')[0].trim()).filter(Boolean)
}
// mirror: every identifier with the prefix, in file order, up to and including the count sentinel
function mirrorEnum(src, prefix, sentinel) {
  const out = []
  const re = new RegExp(`\\b${prefix}([A-Z0-9_]+)\\b`, 'g')
  const body = stripComments(src)
  // take only the enum block that ends with the sentinel
  const end = body.indexOf(prefix + sentinel)
  const start = body.lastIndexOf('enum', end)
  let m
  const block = body.slice(start, end + (prefix + sentinel).length)
  while ((m = re.exec(block))) out.push(m[1])
  return out
}

if (!fs.existsSync(path.join(NAVKIT, 'src'))) {
  console.log(`nkbuild-sync: skipped (no navkit checkout at ${NAVKIT})`)
  process.exit(0)
}
const mirror = fs.readFileSync(MIRROR, 'utf8')
let bad = 0
for (const [file, tname, nprefix, mprefix, sentinel] of PAIRS) {
  const src = fs.readFileSync(path.join(NAVKIT, file), 'utf8')
  const nk = navkitEnum(src, tname)
  if (!nk) { console.log(`DRIFT  ${tname}: enum not found in ${file}`); bad++; continue }
  const nkNames = nk.map((n) => n.startsWith(nprefix) ? n.slice(nprefix.length) : n)
  const mi = mirrorEnum(mirror, mprefix, sentinel)
  const len = Math.max(nkNames.length, mi.length)
  const diffs = []
  for (let i = 0; i < len; i++) if (nkNames[i] !== mi[i]) diffs.push(`  [${i}] navkit ${nkNames[i] ?? '(none)'} vs mirror ${mi[i] ?? '(none)'}`)
  if (diffs.length) { console.log(`DRIFT  ${tname} (${file}):`); console.log(diffs.slice(0, 8).join('\n')); bad++ }
  else console.log(`ok     ${tname}: ${nkNames.length - 1} values + count match`)
}
// ---- workshop templates: navkit workshopDefs[] vs nav.h NK_WS_TEMPLATE[] ----
{
  const wsSrc = stripComments(fs.readFileSync(path.join(NAVKIT, 'src/entities/workshops.c'), 'utf8'))
  const nk = {}
  // parse inside the workshopDefs[] initializer only, so its own [WORKSHOP_TYPE_COUNT] doesn't swallow an entry
  const dStart = wsSrc.indexOf('workshopDefs[')
  const defs = wsSrc.slice(wsSrc.indexOf('{', wsSrc.indexOf('=', dStart)) + 1)
  for (const m of defs.matchAll(/\[WORKSHOP_([A-Z_]+)\]\s*=\s*\{([\s\S]*?)\n\s*\},/g)) {
    const body = m[2]
    const w = +(body.match(/\.width\s*=\s*(\d+)/) || [])[1], h = +(body.match(/\.height\s*=\s*(\d+)/) || [])[1]
    const tm = body.match(/\.template\s*=\s*((?:"[^"]*"\s*)+)/)
    const t = tm ? [...tm[1].matchAll(/"([^"]*)"/g)].map((x) => x[1]).join('') : null
    if (t) nk[m[1]] = { w, h, t }
  }
  const mine = {}
  for (const m of stripComments(mirror).matchAll(/\[NK_WS_([A-Z_]+)\]\s*=\s*\{\s*(\d+)\s*,\s*(\d+)\s*,\s*((?:"[^"]*"\s*)+)\}/g))
    mine[m[1]] = { w: +m[2], h: +m[3], t: [...m[4].matchAll(/"([^"]*)"/g)].map((x) => x[1]).join('') }
  const diffs = []
  for (const k of Object.keys(nk)) {
    const a = nk[k], b = mine[k]
    if (!b) diffs.push(`  ${k}: missing from the mirror`)
    else if (a.w !== b.w || a.h !== b.h || a.t !== b.t) diffs.push(`  ${k}: navkit ${a.w}x${a.h} "${a.t}" vs mirror ${b.w}x${b.h} "${b.t}"`)
  }
  if (diffs.length) { console.log('DRIFT  workshop templates:'); console.log(diffs.join('\n')); bad++ }
  else console.log(`ok     workshop templates: ${Object.keys(nk).length} match`)
  // ---- the mirrored recipes: name, input, output, fuel at that index of that array ----
  const rdiffs = []
  let nrec = 0
  for (const m of stripComments(mirror).matchAll(/\{\s*NK_WS_[A-Z_]+\s*,\s*(\d+)\s*,\s*"(\w+)"\s*,\s*"([^"]+)"\s*,\s*NK_ITEM_(\w+)\s*,\s*(\d+)\s*,\s*NK_ITEM_(\w+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}/g)) {
    nrec++
    const [, idx, arr, name, inI, inN, outI, outN, fuel] = m
    const am = wsSrc.match(new RegExp(`Recipe\\s+${arr}\\[\\]\\s*=\\s*\\{([\\s\\S]*?)\\n\\};`))
    if (!am) { rdiffs.push(`  ${arr}: not found`); continue }
    const rows = [...am[1].matchAll(/\{\s*"([^"]+)"\s*,([^}]*)\}/g)]
    const row = rows[+idx]
    if (!row) { rdiffs.push(`  ${arr}[${idx}]: no such row`); continue }
    const f = row[2].split(',').map((x) => x.trim())
    // fields after the name: in1 n1 in2 n2 in3 n3 out1 n1 out2 n2 time passive matMatch mat fuel ...
    const want = { name, in: 'ITEM_' + inI, inN, out: 'ITEM_' + outI, outN, fuel }
    const got = { name: row[1], in: f[0], inN: f[1], out: f[6], outN: f[7], fuel: f[14] }
    for (const k of Object.keys(want)) if (String(want[k]) !== String(got[k])) rdiffs.push(`  ${arr}[${idx}] ${k}: navkit ${got[k]} vs mirror ${want[k]}`)
  }
  if (rdiffs.length) { console.log('DRIFT  recipes:'); console.log(rdiffs.join('\n')); bad++ }
  else console.log(`ok     recipes: ${nrec} mirrored rows match`)
}
process.exit(bad ? 1 : 0)
