# Plumbing: pipes in the floors, the walls and the stacks

STATUS: PROPOSAL (2026-11-24). The architecture half of water for the nk-build and nk-land generators: where pipes run, and the rules
that makes buildings obey. Nothing is built yet. The life half (supply failing, frozen pipes, floods) is navkit's, later.

Today a sink, a toilet, a bath or a shower works wherever it stands: navkit's tap gives "clean water without end (no plumbing yet)",
and our generators place fixtures anywhere a room has space. Real buildings aren't planned like that. Drains need fall and run
straight down, so wet rooms stack over each other storey by storey, kitchens sit back to back with bathrooms, and every block of
flats has shafts full of pipes. This doc proposes pipes as a thing the generators lay and the checks judge, so that rule shapes
the plans the way it shapes real ones.

Related: [nk-building-generator.md](nk-building-generator.md) (the generators and the checks),
[nk-land.md](nk-land.md) (farms, glasshouses, allotments), [nk-navkit-wishlist.md](nk-navkit-wishlist.md) (what navkit lacks).

## Where pipes live

The grid is 1 cell = 1 m and 1 z-level = 1 storey, so a pipe can't have a level of its own: a pipe layer under every floor would
double the building. Three places instead, none of which costs a cell:

1. **In the floor.** navkit already gives each cell a floor (`HAS_FLOOR(x,y,z)`), which sits between two storeys. A pipe flag on
   that floor is "under your feet" for the room at z and "in the ceiling" for the room below. Horizontal runs go here: the screed
   or the ceiling void, which is where drains really run.
2. **In the walls.** Our walls are whole 1 m cells, so a pipe in a wall is a flag on a wall cell. Short drops and connections from
   a fixture to the nearest stack go here. Every wall cell is fair game (no cavity rule).
3. **In stacks.** A stack runs straight through every storey to the ground. It is a wall cell (it blocks walking, bounds
   rooms) with a stack bit, one above the other through the z levels: the leidingschacht of a block of flats, or the stack
   inside the back wall of a row house. The soil stack and the supply riser share it. No new cell type: navkit's only shaft
   (`CELL_ELEVATOR`, `CF_SHAFT`) means "walkable, a car changes levels", and a second kind of shaft would collide with it.

**How navkit would store it** (navkit-46, 2026-11-24): not as cell flags (`cellFlags` is one byte and all eight bits are
taken) but as a layer of its own, `pipeGrid`, one byte per cell. A layer is one `LAYER_DEF` row in grid_layers.c; untouched
pages cost no memory and saves run-length code each layer, so a mostly empty pipe layer is nearly free (one save bump, older
saves have no pipes). The byte has room for supply-in-floor, drain-in-floor, supply-in-wall, drain-in-wall and stack, with
bits to spare. A floor pipe's bits sit on the cell whose floor it is in: the cell at z with `HAS_FLOOR`, or the solid cell below.

**The ground floor is the exception that reads as "one level below".** Dutch houses have a crawl space (kruipruimte) under the
ground floor, and that's where the pipes and the sewer connection run. It's the same floor layer at z 0, read as the crawl space,
so it needs no extra level either.

## Two networks

- **Supply (drinking water):** the main in the street, one connection and a meter per building, risers up the stacks, a stopcock
  per dwelling where its pipes leave the riser, then floor and wall runs to each tap. Pressure falls with height (see the numbers below).
- **Drainage (waste water):** each fixture's waste pipe, through floor or wall, to a soil stack, down to the crawl
  space or the ground floor, out to the sewer under the street side. Drains need fall, so they can only run a few metres
  sideways before they must reach a stack.

Rainwater (gutters, downpipes) is a third network in Dutch practice (a separate sewer since the 1990s), and the kassen already has
its basin. It stays out of the first step.

A fixture is **connected** when its cell's floor, or the wall cell next to it, carries both networks back to a stack and the
street. Only a connected fixture provides its capability (washing, toilet, water). That one gate is what navkit would need from
all of this: everything else (no shower, the bush, dirt, mood) follows from rules navkit already has.

## The rules (our norms)

Each one becomes a norm in the checks, with a sabotage case that proves it can fail, like every other norm.

| norm | the rule | fails when |
|---|---|---|
| connected | every sink, toilet, bath, shower, tap, fridge with water, trough reaches both networks | a fixture stands on a dry floor |
| fall | a drain runs at most N cells sideways to its stack; a toilet's (a fat pipe) fewer | a toilet far from any stack |
| stacks | a stack is one unbroken column of stack walls from its top fixture to the ground | a stack interrupted by a room on a storey |
| stacked wet rooms | a storey's wet rooms lie over the ones below, or reach a stack in N cells | a bathroom moved to the far side of the plan |
| sewer | every stack ends at the sewer on the street side, through the crawl space | a stack with no way out |
| not under the neighbours | a drain doesn't run under another dwelling's floor (it can't be reached to mend) | a run across the flat next door |
| stopcock | each dwelling has its own stopcock where it meets the riser | two flats behind one stopcock |
| pipes avoid openings | no pipe through a door or window cell | a run through a doorway |
| pressure | above a height, the building has a booster pump (hydrofoor) on the riser | a tall slab without one |

Stacked wet rooms is the rule with the most bang: it's why real floor plans look the way they do, and our flats would have to
earn it. Some of today's generators place bathrooms per flat with no thought for the storey below; this norm would show which.

## Per building kind

- **Flats (galerij, portiek, slab, khrushchyovka, microrayon, kommunalka):** stacks in the walls of the bathroom-kitchen cores, stacked
  storey on storey; a stopcock per flat on the gallery or landing; the slab and the microrayon towers need a booster.
- **Row houses, brownstones, villa:** one stack at the back, the crawl space under the ground floor, the meter in the hall.
- **Shops, cafe, restaurant, bar:** the kitchen and the toilets on one stack; the toilet lobby's sinks next to it.
- **Prison, koepel, night shelter, hospital:** a toilet and a sink in every cell or room means a stack per row of cells, the
  densest pipework of the city.
- **Farms, slaughterhouse, kassen:** troughs and drinkers on a supply ring; the slaughterhouse's floor gullies drain every hall;
  the kassen's basin is rainwater, not mains.
- **Volkstuinen, camping:** no buildings to speak of: standpipes on a buried supply line, a sanitary block on one stack. The
  volkstuinen water goes off in winter (the life half).

## Who does what

**Us (dreamengine, runtime/nkbuild):** this is the architecture side, so all of it can start here, the way every other proposed
word did: a pipe byte per cell (the future `pipeGrid`) and the stopcock and booster go in as proposed vocabulary (`NKP_*`), the generators lay pipes,
the checks judge the norms above, the bench gets a pipes view, and the wishlist counts what navkit would need. No navkit change
is needed to start.

**navkit, later:** the `pipeGrid` layer (a save bump); the "connected" gate on fixture capabilities, one check where
capabilities are written (SpawnFurniture / RebuildCapabilityGrid) or a pipe-network pass that clears them; then the life half: supply on
or off per network (vacancy, an unpaid bill, a closed stopcock), pressure by height, frozen pipes from temperature, a burst
pipe becoming a water source in its water sim, a blocked drain overflowing into floor dirt.

## Numbers (provisional)

Not yet checked against the norms themselves; to be confirmed before they become norms:

- **Fall:** about 1:50 for a horizontal waste pipe (NTR 3216 advice, quoted for the run behind a kitchen). Over 3 m that's 6 cm,
  which fits in a screed or a ceiling void, so floor runs of a few cells are plausible.
- **Maximum sideways run:** NTR 3216 table 4.2 holds the real limits for a horizontal waste pipe. A forum figure (not a norm)
  gives about 3.5 m for a single toilet connection. Placeholder: a toilet within 3 cells of a stack, a sink within 6.
- **Booster:** a KWR model assumes a hydrofoor in blocks from 4 storeys; that's a model assumption, not a law. The real
  threshold depends on the mains pressure at the connection. Placeholder: from 5 storeys up.

Sources: [NTR 3216 changes (Techniek Nederland)](https://technieknederland.nl/media/ypkpj2uw/informatieblad-wijzigingen-en-aanvullingen-in-ntr-3216.pdf),
[NEN 3215 changes 2022](https://technieknederland.nl/media/bq4dj3np/informatieblad-wijzigingen-en-aanvullingen-in-nen-3215-2022.pdf),
[KWR: pressure zones in urban areas](https://api.kwrwater.nl//uploads/2016/12/Mededeling-035-Drukzones-in-stedelijke-gebieden.pdf),
[klusidee forum: toilet drain size](https://www.klusidee.nl/Forum/topic/toilet-minimale-afvoerdikte.77520).

## Open questions

- Does a pipe in a floor block anything (a hatch, a ladder through that floor)? Probably not at this scale.
- Should hot water be a third network (a boiler per flat, or district heating in the microrayon)? It would make the boiler a
  fixture with a place, which the kassen already has.
- How visible should pipes be in the bench: a view of its own, or drawn over the plan in the existing overlays?

## Next

1. Agree this model (this doc).
2. Proposed vocabulary in nav.h: a pipe byte per cell mirroring navkit's future `pipeGrid` (floor and wall bits for supply and
   drain, the stack bit), the stopcock and the booster as furniture.
3. Lay pipes in one generator first, the portiekflat (stacked bathrooms, one stack per staircase), with the norms and their sabotage tests.
4. Then every generator, the pipes view on the bench, and the wishlist counting it.
