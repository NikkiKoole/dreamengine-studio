# NavKit UI sketches: playable design studies

STATUS: BUILDING (2026-11-25). Nine sketches played and committed, a tenth (`nk-find`, 2026-11-24) and an eleventh (`nk-toolbar`, 2026-11-25) built and waiting to be played: `nk-sandbox`, `nk-sims`, `nk-colony`, `nk-survival`, `nk-pie`, `nk-dev`, `nk-steer`, the insights cart `nk-dials`, and the scale cart `nk-tribe` (which didn't land; see its notes). Each cart's de:meta carries its FINDINGS.

NavKit (`~/Projects/navkit`, C + raylib) is a 3D-grid colony sim hosting three games: Survival
(colony), Dollhouse (two people, needs and mood) and Sandbox (free draw). Its UI was just
restructured so the LOOK can be redesigned. These carts are that redesign in sketch form: small
playable mockups at 320x200, one UI idea each, so the ideas can be judged by clicking them instead
of by reading a plan. They are design studies, not games.

NavKit's own plans (read there, never edited from here): `docs/todo/ui-redesign.md` (bottom panel,
Huisje / Boompje / Beestje tabs, selection model, roster by population, draw-vs-designate options
A-D, pie menu), `docs/todo/ui/pie-menu.md`, `docs/todo/ui/icon-list.md`,
`docs/todo/ui/game-structure.md`.

## What the sketches add up to (2026-11-21)

Written after building six sketches on one shared world. Opinions, to be argued with.

**1. One game, two dials.** Every game and sketch is a setting of two independent dials: how much
you care about ONE person (household / one life / workforce) and how directly you steer (possess /
order / designate / paint). Most games keep them matched; **Survival crosses them** (Dollhouse
stakes, colony controls), which is why it needed its own sketch: flip `nk-survival` to MY ORDER and
it is Dollhouse plus fog, death and crafting. So the games are presets (needs on/off, fog, death,
starting population, default control), and the UI should follow the dials, not the game name:
the "roster adapts to population" idea from NavKit's `ui-redesign.md`, applied to everything.
The "possess" end (steer one mover yourself) didn't exist yet: `nk-steer`.

**2. The keystone widget: "what will this person do next, and why".** Three sketches drew it
without planning to: the action queue (`nk-sims`), the plan strip (`nk-survival`), the per-colonist
log + claimed job (`nk-colony`). One concept at three zooms: a person's plan = own needs + assigned
work + your orders. NavKit doesn't have it yet (`ui-redesign.md`: shift-click queuing "needs action
queue"). It unlocks Dollhouse, makes Survival stop feeling disobedient, and gives pie/list menus
something to order. Build this first.

**3. Toolbar for areas, menus for things.** Sorting verbs by TARGET settles draw-vs-designate:
area verbs (walls, zones, chop this forest, paint water) are a toolbar + drag in every sketch;
object verbs (cook at THIS stove, talk to Kira) are a context menu, pie or list. Instant vs
designated is the game preset (option D); the dev layer is the always-instant escape hatch.
NavKit mixes them today (workshop bills on hover keys, chop in the Work bar).

**4. NavKit's data is already UI-shaped.** The `nk-dev` palette is just search over `settings.c`
plus the console commands. Pie and list menus are renderings of a per-object action list; the
action registry needs two fields (a fixed compass slot, area-vs-object verb). Alerts, time-to-danger,
plan reasons ("thirsty: drink first"), the dev inspector and tooltips are ONE describe layer at
different verbosity (`describe.c` with its tones is halfway there).

**5. The screen settles into one layout.** Top strip = WHO (roster / plan / task), bottom strip =
WHAT YOU CAN DO (tools / needs), world between, ONE floating thing at a time. The only clash was
`nk-colony`'s build tools vs inspector, which backs "one panel area whose content follows selection".

**6. Smaller things that held up.** Discovery-gated tools (`?` slots) turn `HasRocks` checks into
goals. The shape/material refactor makes "Aseprite for terrain" natural; cell layers gave eraser and
fill semantics for free. One role per mover reads as a roster at 14 rows, and only means something
when roles do visible work. The pie fits object verbs (few, fixed, briefly held) and probably not the
build catalog as a root menu, which may be where "too big" came from (pending the maker's play).

**Next:** `nk-steer` (the possess end of the control dial), then an insights cart showing one
person's plan rendered at every dial setting.

**7. Scale: hundreds (2026-11-22, `nk-tribe`).** Past a few dozen, the person stops being the unit
and the crew takes its place. What breaks: the face strip, per-person orders, per-person alerts,
names, and one pathfinder per person. What survives one level up: the plan grammar (a crew has a plan
in the same colours; a crew banner's stacked bar is the 14-person underline row, rolled up), the
layout (top = crews, bottom = what you can do, one panel), and possession as the bottom of the drill
(tribe > crew > person > plan). What's new: delegation (orders go to a crew and the leader fans them
out, so a person's "why" becomes a chain back to you), a fourth plan source (the crew WANTS, and can
push back against your order), rules as a stop on the control dial past designate (how all of them
decide, not what one does), and exceptions instead of alerts. Under the hood: shared distance fields
per destination, not a path per person. Caveat: the cart showing all of this at once did not read
well when played; the lesson is to grow into scale one concept at a time (see the nk-tribe notes).

## Rules every sketch follows

- **Same fake world, different UI.** All four stand on `runtime/nkdesign/world.h` (a private
  module dir like `lockup/`, NOT shelf): a 48x30x3 tile grid with three layers per cell (ground /
  build / plant), a stone house with stove, beds and chairs, a pond, trees, and named people with
  four needs (hunger, thirst, energy, comfort) that drift and send them walking (BFS) to the thing
  that fixes it. Fake but alive; no real simulation. That keeps the comparison fair.
- **Placeholder icons** from NavKit's icon list, 16x16, generated by `tools/carts/nkdesign-icons.js`
  (each cart's `.cart.js` requires it; slot order = the `NKI_*` enum).
- **Native 320x200, on purpose.** The small screen forces choices; if something truly doesn't fit,
  the cart notes it rather than growing the canvas.
- **Mouse first, keys as accelerators.**
- **Findings travel with the cart**: each cart's `de:meta` description/todo carries 3-5 lines on
  what the sketch showed.
- Collection slug: `navkit-design` (`node tools/collections.js navkit-design`).

## The questions

| cart | question |
|---|---|
| `nk-sandbox` | Should NavKit's Draw mode be "Aseprite for terrain", with the tool (shape) separate from the material? |
| `nk-sims` | Is character-first (portrait strip, big needs, action queue, click-object menus) right for Dollhouse? |
| `nk-colony` | Modern RimWorld at 320x200: how much fits before it becomes a spreadsheet? |
| `nk-steer` | NavKit has no mode where you just ARE the mover: what does steering one person feel like, and what happens when you let go? |
| `nk-dials` | The insights as one cart: is NavKit one game with two dials (control x people), with one person's plan as the keystone widget? |
| `nk-dev` | NavKit's dev UI is ~35 accordion sections over ~166 tunables: can it be a summonable cheat layer (brush bar, overlays, ONE searchable palette with pins) instead? |
| `nk-survival` | One settler steered by designations: keep "marks picked up nearest-first", or make them a visible plan you reorder? |
| `nk-tribe` | What changes at hundreds of people in your tribe: crews as the unit, orders through crews, rules over commands, drill-down over a face strip? |
| `nk-pie` | Does the pie menu still "feel too big" once you can use it (mark-ahead, sub-rings, timed vs a list)? |
| `nk-find` | NavKit's tables keep growing and nothing should need hand-made UI. Can one GENERATED palette stay discoverable for someone never told about `/`: bare search, search + a browse tree, or right-click context? |
| `nk-toolbar` | The player's side of find: can one table row per button (tab, tool, a fixed option or a limited chooser, an unlock) give every game mode and scenario its toolbar, and should a button you can't use yet be hidden (NavKit today) or shown with what it needs? |

## nk-sandbox: notes from building it

- Swatches are grouped by the cell layer they write (GROUND / BUILD / ITEMS / PLANTS). A paint
  picks its own layer, so "stone wall" on grass keeps the grass underneath; erase removes the
  top-most layer. Fill fills what you SEE (same top-most paint), so a flood stops at walls.
- Right-drag erases with the current tool's shape (eraser line, eraser rect): one fewer tool switch.
- Level slider: an empty cell on z1/z2 shows the level below, dithered dark.

## nk-sims: notes from building it

- The shared world grew a player-ORDER path (`nk_person_order` / `nk_person_stop`, `.finished`):
  autonomy runs only while nothing ordered is queued, which is the Sims "free will" split.
- The queue shows the person's OWN idea too (greyed, "own idea") so you can see why they walked off.
- Build and Buy pause time and cost money; Buy picks up existing objects to move them (Del sells).
- Click on bare ground walks straight there, no menu: only things with verbs open a menu.

## nk-colony: notes from building it

- Roles do fake but visible work (builder/cutter/hauler/cook) so the roles table means something:
  plans cost wood, wood comes from cutters + haulers, meals from cooks. The alerts fall out of that.
- The selection panel and the build tool row share the bottom-left corner: opening a build tab
  clears the selection. At 320x200 the architect and the inspector cannot both be open.
- 14 portraits at 18 px fill the top bar; 16 is the hard limit before the bar needs scrolling or grouping.
- Gotcha hit in all three carts: a tooltip kept as `str()`'s pointer gets overwritten by the next
  `str()` call in draw. Format tooltips into the cart's own buffer (`TIP()` macro).

## nk-survival: notes from building it

- Modelled on NavKit's Survival (`src/core/games.c` StartSurvival, `docs/done/05a-explore-designation.md`,
  `05-fog-of-war-exploration.md`): one settler, fog of war, steered only by designations + Explore.
- The cart owns the settler's brain (needs first, then marks); the shared header's autonomy is held
  off by keeping the idle timer up. Warmth reuses need slot 3 (comfort) with its own drain function.
- Balance that makes the UI question bite: with no plans the settler drinks at known water, eats
  carried berries, curls up at night and survives night 1 at ~0.2 warmth, then starves on day 2.
  So every hour of the plan matters, which is when "nearest first" vs "my order" is felt.
- The tool tray grows with discovery (NavKit's `HasRocks`/`HasLeaves` gating, made visible as `?` slots).

## nk-pie: notes from building it

- Built from NavKit's `docs/todo/ui/pie-menu.md`: press-drag-release, dead zone = the inner radius,
  fixed compass slots per object (never rearranged), sub-rings, unrotated labels, max 8 slices.
- Two ways into a sub-ring: cross the rim (mark-ahead, one stroke: "up, then up" = Build > Wall,
  measured 0.07 s blind) or rest on a parent slice for 0.35 s (novice). A quick click keeps the menu open.
- The pick is judged by direction from the PRESS point; the ring is only drawn clamped on screen.
  That solves the screen-edge problem without warping the cursor, at a price: when the ring is
  pushed in, the pointer no longer sits over the slice it picks, so a "virtual pointer" dot is drawn.
- Words need the big ring (size 3) at 7 slices; icons fit size 2. The ring is ~72-100 px across on a
  200 px screen: "big" is real, but it only exists while the button is held.

## nk-dev: notes from building it

- Modelled on NavKit's TAB sidebar (`src/render/ui_panels.c`: ~35 nested `SectionHeader`s), its
  settings table (`src/core/settings.c`, rows grouped by path like `Simulation/Fire/Advanced`) and
  console commands (`src/ui/console.c`: clear / rain / weather / season / spawn / scenario ...).
- The settings table is already a flat list with group paths, so a search palette costs almost
  nothing: every word typed must appear in "group name". Console commands sit in the same list.
- Pins (up to 5) keep the tunable you're working on next to its effect; that is what the
  accordion was really used for.
- Small fake sims (water flows + freezes, fire burns fuel + spreads downwind + heats + smokes,
  heat diffuses + ignites) so the tunables visibly act. Pause + single-step (.) in the top bar.
- Gotcha: a list driven by both keyboard and mouse must only let hover take the selection when the
  mouse MOVES, or the arrow keys get overridden every frame (caught by tracing the selection).

## nk-steer: notes from building it

- The "possess" end of the control dial: WASD walks one person with tile collision; the thing you
  face (or point at with the mouse, within a 1.6-tile reach ring) gets ONE prompt with at most two
  verbs, E and Q. No menus. Click further away = click-to-move, doing the main verb on arrival.
- Letting go is part of the design: after 8 idle seconds the shared autonomy drives the same person
  ("AUTOPILOT: wandering"), with a 3-second countdown first; any key or click takes control back.
  Possession and autonomy are one person in two states, not two game modes.
- Sleeping fast-forwards time (x6) and any key wakes you; sit and sleep step you onto the chair / bed.

## nk-dials: notes from building it

- The plan is ONE list per person with three sources, colour-coded everywhere it appears: red =
  own need (cuts in at the front, pausing the rest), blue = you asked, yellow = claimed work. Each
  plan also draws into the world as a dotted line through its targets.
- One brain loop serves every dial setting; only steer bypasses it (for the focused person).
- The dials re-lay the UI live, by the doc's layout rule. PEOPLE: 1 = the plan IS the top strip,
  3 = faces with the focused plan beside them, 14 = faces with a coloured underline (what drives each
  one), and the plan moves into a floating inspector. CONTROL: steer = WASD + E on what you face,
  order = a menu for the thing you click (Shift appends), designate = an area toolbar whose marks
  people claim nearest-first.
- People moved off-stage by the population dial drop their claimed work, so marks don't stay locked.

## nk-tribe: notes from building it

- 240 people in 12 crews of 20 at 320x200: the whole 48x30 map fits at 5 px a cell beside an
  80 px panel, and people are 2x2 dots. Z zooms to 10 px figures with a cap in their why-colour. The
  12 banners only just fit across 320 px (26 px each); a bigger tribe needs more crews per banner
  (clans) or a scrolling strip, which is the same problem one level up again.
- Why-colours, now five: red own need, blue you asked, yellow the crew claimed it, pink the crew
  wants (rest, when mood runs out), grey idle. Crew identity moved to flags so it doesn't fight the
  why-colours; V switches the dots between the two.
- Delegation reads well as a chain in the person panel: "job: chop / for Tig's crew / because you
  asked". With no crew picked, a drag makes OPEN work and idle crews claim it, so leaving out the
  "who" is itself a choice.
- Pushback: a crew's mood drains while it works your orders (faster at hard pace) and a pink
  "we want rest" step cuts in front. It's legible from the banner alone ("rest" in pink).
- The finding I didn't expect: 240 workers finish everything in seconds. At this scale the player's
  job is keeping work in the pipeline, and "N crews idle" is the most common exception. Jobs were
  slowed (chop 20 s) and the woods regrow so the sketch stays alive; a real game wants standing or
  repeating orders, which is the rules idea again.
- Movement is one BFS distance field per destination (3 needs, 6 camps, one per task), rebuilt when
  the world or a task changes; everyone walks downhill. The crowds walk in visible streams to the pond
  as a side effect.

**Played (2026-11-22): didn't land.** The maker found it unintuitive and couldn't tell what was
going on, unlike the earlier sketches. Kept as a probe because that is the finding. Likely why:
- Too many new ideas at once: crews, delegation, open work vs orders, mood, pushback, rules and five
  colours all appear in the first second. Every earlier cart added one idea on top of a visible person.
- No body to watch. 240 dots carry no story; the meaning lives in bars and a panel you have to read.
- Cause and effect are far apart: you drag a box, a leader "splits it up", dots drift for seconds, a
  bar shifts a little. Nothing says "that happened because of you".
- It opens mid-story (six tasks running, a crew already pushing back), so there's no "before".

What it suggests for NavKit: scale can't be shown all at once, it has to be grown into. The people
dial should move up during play, and each step should bring in exactly one new concept (crews appear
when faces stop fitting, rules when crews stop fitting). If that's worth testing, the cheap rework is
one crew of 5 with faces, a "more people" button (5 > 20 > 60 > 240), and the UI announcing each
change of form as it happens.

## nk-find: notes from building it

What it would take to replace NavKit's dev UI with it: [nk-find-coverage.md](nk-find-coverage.md).

**The maker on it (2026-11-24):** B and C over A. And the scope: find replaces the dev and cheat side (the
sidebar, the console, the debug keys). Players get a real toolbar with the limited buttons their game mode or
scenario gives. So the brief's "someone never told about /" matters less than speed and completeness for
the developer, who knows it's there.

Briefed by navkit-3a (2026-11-24). Not played yet; these are what building it showed.

- Every row of every table is ONE entry with a path (`Items/Containers/Backpack`,
  `Settings/Simulation/Fire/spread chance`, `Commands/for a bin/empty bin`, `World/Bins/by the house/Empty Can`),
  and the three variants are three views of that list: a flat filter (A), a tree built from the paths with
  Recent and Pinned on top (B), and the same tree cut down to one thing (C). The tree needs no hand-written
  sections: its headers are the path prefixes.
- Context is derived, never declared: a setting applies to a person because its group starts
  `Entities/Movers`, a command to a bin because its argument is a bin. So a new table row appears in all
  three variants with zero UI work, and a new GROUP appears as a new tree branch.
- World objects are rows too: a bin's contents, what a person carries. "What's in the bin" becomes a search
  (A types "bin" and sees them) or a branch (B: World > Bins), not a special window.
- A command with an argument is a brush, the same gesture as an item: pick "empty bin", click a bin.
- Bare search in table order (A, like nk-dev) puts the Rain Coat above the rain command when you type
  "rain". B and C rank an exact name first, then names that start with the word; with synonyms
  ("faster" finds spread chance, "bag" finds the backpack) and did-you-mean ("rian").
- NavKit's slider-plus-button controls (spawn N movers) are commands with an argument. The argument's spec
  (an int range, a list of choices) generates the control on the row, the last value is remembered (Recent
  shows "spawn movers 5"), and pinning keeps the value: a pinned setting is a slider, a pinned command a
  button you made yourself. A command brush carries its number on the cursor ("x5"); the wheel changes it.
- Tools as rows (2026-11-24): a tool table in NavKit's action-registry shape (path Draw/Build, hotkey,
  gesture, options as arguments). A row ARMS the tool like an item brush, but it stays armed: left-drag
  builds (an outline for walls, a filled area for floors and ground, a click for doors and furniture, hold
  to paint plants), right-drag erases, a plain right-click or the tool's key again puts it away. The option
  (material, recipe, terrain) rides on the cursor and changes with 1-n, R or the wheel, as in NavKit. The row
  shows the hotkey, so the palette teaches it. A tool pinned with its option ("furniture bed") is a toolbar
  button the developer made; a player's per-game toolbar would be a curated set of the same rows. Work tools
  (chop, mine) mark designations that a fake crew works off, which keeps "instant draw" and "ask for work"
  visibly apart.
- Long option lists (2026-11-24): a short list (up to 6) stays a `< chooser >` on the tool's row; a long
  one (the wall's 10 recipes, the workshop's 19 kinds) becomes a branch of child rows, each armable and
  pinnable ("workshop kiln" as its own button). Every option is findable by search ("kiln", "cob", "plank"
  finds the plank item, the wall recipe and the floor material together). While a tool is armed, Tab opens
  the palette narrowed to its options, the same move as C's right-click narrowing to a person. This makes a
  tool's options and NavKit's child actions (its 19 workshop actions under one parent) the same thing: "this
  tool, with this choice".
- One tool, two ways (2026-11-24): NavKit has Draw/Build (instant) and Work/Build (blueprints people build)
  as two copies of every build tool, which its redesign doc names as confusing; dig and harvest exist only
  as Work. In nk-find every tool is ONE row with a "how": now (the developer's cheat) or order (a
  designation), flipped with Q while armed and on the row. Ordered builds are ghost blueprints the crew
  builds; ordered remove is deconstruct; dig and harvest get a now (the tree is just gone). Painting the
  ground stays now-only: it isn't a job. The cursor and the bottom bar say which way, the drag preview turns
  yellow for an order, a "jobs" count sits in the top bar, and in C a right-click on an order offers cancel,
  do it now, do this first. A player's toolbar would simply be "order" always: whether things are instant is
  a preset of the game, not a second set of tools.
- Context alone can't reach everything: "rain" belongs to no object, so in C it still needs `/`.
- The person card opens on the side away from its person (it first swallowed the click meant for her).
- Typed text doesn't reach headless script runs (`text_input` reads real key characters), so under
  `DE_TRACE` the palette also takes letter key presses; scripted runs of all four tasks in A, the tree walk
  in B and the right-click give in C are how it was tested.

## nk-toolbar: notes from building it (2026-11-25)

- **A toolbar is a table.** NavKit's `GameDef.tools` row (tab, label, action, recipe, `available()`)
  plus one field: a chooser limited to the options this game allows (Survival's wall: log or wattle,
  Dollhouse's: all ten). A fixed option (Campfire = the workshop tool with "campfire") and a limited
  chooser are the same row. Four games (Survival, Dollhouse, Sandbox, the Hut scenario) are 33 rows.
- **Unlocking and affording are two questions.** NavKit's `available()` is live ("do you have sticks
  now"), so a button VANISHES when you spend below it: in a scripted Survival run Wall and Door went
  as soon as walls used the logs, and Campfire blinked in and out every couple of seconds as the crew
  chopped and built, with the armed tool left armed and no button under it. Variant B makes the unlock
  sticky (shown greyed with what it needs and a progress line until the first time; then a "new" flash
  and a dot on its tab) and puts the cost on the ORDER: a job without its materials waits (outlined
  red) and the crew moves on. Suggestion for NavKit: `available()` decides discovery once; costs stay
  with the job.
- **The game decides how tools work**, not the tool: orders for a crew with costs (Survival,
  Dollhouse, Hut) or now and free (Sandbox). That is the per-game default "how" from nk-find.
- **The dev tab is the same table unfiltered** (every tool, now, free; D). Find is a search over it.

