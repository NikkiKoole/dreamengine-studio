# What "find" would need to replace NavKit's UI

STATUS: EXPLORATION (2026-11-24). A survey of every UI surface in NavKit (read-only, `~/Projects/navkit`),
sorted by the SHAPE of its controls, against what the `nk-find` sketch ([navkit-ui-sketches.md](navkit-ui-sketches.md))
already does. Goal: find first, a few buttons later. Counts are approximate; file:line references are NavKit's.

## The inventory, by shape

| shape | about | where it lives today | generated from a table? |
|---|---|---|---|
| SETTING (a value with a range) | 155 | settings table (143), dev sidebar (5), stockpile steppers, cvars | mostly: `src/core/settings.c:246` |
| TOGGLE | 80 | settings table (69 bools), pause, dev UI, follow, draft, bill pause, sound keys | mostly |
| COMMAND | 60 | ~75 hand-written dev-sidebar buttons, console, F5-F8, keypad sound keys | no: hand-written |
| COMMAND + ARG | 20 kinds | console (`spawn <n> <item>`, `weather <7>`, `season <4>`, `rain`, `grid`, `terrain <25>`, `scenario <38>`, `game <4>`, `tp x y z`, `clear <12>`), sidebar button rows | args are strcmp chains (`src/ui/console.c:733-958`) |
| TOOL / MODE | 94 | action registry (`src/core/action_registry.c:9`, 99 rows): Draw 37, Work 48, Sandbox 12; mostly area-drag, ~33 click | yes; per-tool OPTIONS (material 1-9, ramp/belt direction, recipe, brush size, torch, tree type) are hand-written (`input_mode.c` ~259-400) |
| SELECTION ACTION | ~18 | inspector (`src/render/inspector.c`) + hover hotkeys (`input.c:2390-2547`): mover follow / draft / move-to, workshop 8 verbs, stockpile 7 | no: `selection.c:119-308` |
| LIST EDITOR | 2 | workshop bills (mode, target, pause, remove, + recipe from ~66), stockpile filters (11 categories, 77 items, 4 materials) | the contents yes, the editor no |
| READOUT | many | 10 tooltip kinds and 5 inspector kinds (all from `describe.c`), HUD, time widget, profiler, help panel, derived stats | the describe layer is shared |
| NAVIGATION | ~90 | 33 sidebar accordions, HUD tabs Huisje / Boompje / Beestje, roster, modes and submodes, z-level, games (4), scenarios (38) | partly |

Already a palette in all but looks: the console's TAB completion cycles prefix matches over every command
and every cvar (`console.c:59-66, 296-330`). And the pie menu (`src/core/pie_menu.c`) builds itself from
the action registry, but its opening code is switched off (`input.c:2336-2378`).

## What nk-find already covers

- **Settings and toggles (~235):** every settings-table row is a palette entry with a slider or switch,
  found by its group path. The 33 accordions become the browse tree for free, since they ARE the group paths.
- **Plain commands:** rows that run.
- **Commands with an argument:** an int range or a list of choices draws its own control (slider,
  `< chooser >`). Remembered, pinnable as your own button.
- **Targeted commands:** a command whose argument is a person, bin or place becomes a brush ("then click a bin").
- **Things as brushes:** items picked up and dropped or given (`spawn <n> <item>` is this plus a count).
- **Context:** right-click a thing for what applies there, derived from the rows' own data.
- **Games and scenarios:** rows (a scenario's description is searchable).

## What it would still need

1. **Tools as rows.** The 94 registry actions (build wall, mine, chop area, place workshop) are the biggest
   group the sketch doesn't have. A tool row ARMS the tool, like an item brush, but it stays armed and
   works by drag (area) or click. Its options (material, direction, recipe, brush size) are the tool's
   ARGUMENTS, the same spec as a command's: shown on the row, then on the cursor and the bottom bar while
   armed, with keys or the wheel to change them. Then `input_mode.c`'s hand-written option bar becomes a
   generated one.
2. **Long choice lists as child rows.** A `< chooser >` works for season (4) and weather (7). Terrain (25),
   scenario (38) or recipe (~66) need the choices themselves to be rows under the command, searchable
   ("terrain island").
3. **Arguments of other types.** An ITEM argument (`spawn 5 bread`: the item row with a count), a POSITION
   argument (`tp x y z`: a brush, click the spot), a TEXT or VARIABLE argument (`set <var>`: not needed,
   since every variable is already its own row).
4. **Selection verbs from a table.** Follow, draft, move-to, the workshop and stockpile verbs live in
   `selection.c` code. As a verb table (verb, target kind, key, argument), they become context rows in C and
   pie slices, from the same data.
5. **The two list editors as context rows.** A workshop's bills: each bill a row with its own controls
   (mode chooser, target slider, pause switch), plus "add bill: <recipe>" rows from the recipe table. A
   stockpile's 92 filters: searchable toggles ("filter wood planks"). This is likely BETTER than today's
   letter keys, where 'X' is both the Textile category and "toggle all" (`input.c:2390+`), so toggle-all
   looks unreachable.
6. **Hotkeys shown on rows.** Every row with a key (the registry's `barKey`, F5, Space) shows it, so the
   palette teaches the shortcut. Keys as data also make collisions checkable: D is draw mode, draft (on a
   hovered mover) and deconstruct (on a hovered workshop).
7. **Readouts on request.** The describe layer as an "info" row or the context palette's header (what a
   tooltip says), and derived stats ("fire spread %", balance rates) as read-only rows beside the settings
   they come from.

## What stays outside the palette

- Doing the work on the map: area drags, painting, placing. The palette arms a tool; the map does the rest.
- Hover tooltips (quick look) and the inspector as a panel (its verbs come from the verb table).
- The few buttons the maker wants: time controls, the HUD tabs, probably the most-used tools (a pinned
  palette row IS such a button, so the button bar can be "pins that ship pinned").
- The profiler and the message log (readouts that live on screen).

## What NavKit would add to make it all generated

1. **A command table with argument specs** (name, help, key, argument type: int range, float, choice from
   an enum, item, position, target kind). It replaces the ~75 hand-written sidebar buttons (most duplicate
   console commands: clears, spawns, rain, weather, season, grid), the console's strcmp chains, the
   keypad and F-key handlers and the hand-written "?" help panel. The console then parses arguments from
   the spec.
2. **Tool options as arguments on the action registry** (material, direction, recipe, size), with their keys.
3. **A verb table per selection kind** (mover, animal, workshop, stockpile, blueprint).
4. **Keys as data** on all three, for display and a collision lint.
5. **Describe hooks** per row, which settings already have (`describe()`).

Order that buys the most: 1 (it removes the most hand-written UI and duplication), then 2 (tools are the
biggest group), then 3, 4 and 5.

## Next for the sketch

`nk-find` could try, in this order: tools as rows that arm a drag tool with options on the cursor; long
choice lists as child rows; a person's verbs and a workshop's bills as context rows; hotkeys on every row.
