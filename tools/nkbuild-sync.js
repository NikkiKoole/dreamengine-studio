#!/usr/bin/env node
// nkbuild-sync.js — is runtime/nkbuild/nav.h still a 1:1 mirror of navkit's enums?
//
// The building generator writes navkit's CellType / MaterialType / FurnitureType / WorkshopType
// numbers directly (docs/design/nk-building-generator.md), so a drift (navkit appends or
// reorders a value) would silently turn a wall into something else when a prefab is stamped. This
// reads both sides and compares names IN ORDER (value = position).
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
  ['src/entities/furniture.h', 'CapabilityFlag', 'CAP_', 'NK_CAPF_', 'WATER_SOURCE'],
  // PLANNED capability types: the spec doc's code block, not code (the station model)
  ['docs/todo/architecture/capability-based-tasks.md', 'CapabilityType', 'CAP_', 'NK_CAP_', 'TYPE_COUNT'],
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
process.exit(bad ? 1 : 0)
