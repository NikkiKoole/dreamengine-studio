# Plumbing: pipes in the floors, the walls and the stacks

STATUS: BUILDING (2026-11-24). The architecture half of water for the nk-build and nk-land generators: where pipes run, and the rules
that makes buildings obey. Built so far: the pipe byte, the norms (`runtime/nkbuild/plumb.h`), the portiekflat laying its pipes,
the bench's pipes view (TAB). The life half (supply failing, frozen pipes, floods) is navkit's, later.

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
bits to spare. A floor pipe's bits always sit on the cell standing on that floor (the cell at z, z 0 included for the crawl space), so each floor
pipe has exactly one cell.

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

Built in `runtime/nkbuild/plumb.h` as connected, fall, stacks, neighbours, stopcock and intake. The intake rule (navkit-46,
2026-11-24): a supply END sits on or beside a water cell or a source piece: the water main (the meter, endless like navkit's tap,
something the game can shut off and a squatter can open) or, in the survival game, a barrel or a tank. One rule for a hut and a
city. Stacked wet rooms and pipes avoiding openings follow from fall, stacks and "wall pipes only in walls"; pressure waits.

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

## The pipe byte (as built, proposed to navkit, flexible)

`NbCell.pipe` in `runtime/nkbuild/nav.h`, mirroring navkit's future `pipeGrid`:

| bit | name | meaning |
|---|---|---|
| 0 | FLOOR_SUPPLY | a supply pipe in this cell's floor |
| 1 | FLOOR_DRAIN | a drain in this cell's floor |
| 2 | WALL_SUPPLY | a supply pipe in this wall cell |
| 3 | WALL_DRAIN | a drain in this wall cell |
| 4 | STACK | this wall cell's pipes also run to the STACK cell above and below |
| 5 | END | meets the outside: with supply an intake (the main, a barrel, a tank), with drain an outlet (the sewer, a cesspit) |
| 6 | VALVE | a stopcock on the branches leaving this cell; a stack runs on through it |
| 7 | VALVE_CLOSED | that stopcock is shut (state: generators lay them open) |

Connection rule (RimWorld conduits): pipes of one network connect to their 4 neighbours in the same storey, and STACK cells also
up and down. A fixture is on a network if its own cell's floor or a neighbouring wall cell carries it. The booster pump stays
furniture (a machine). navkit-46 agreed the byte and the rule (2026-11-24); its survival toilet ladder (latrine, dry toilet, bucket
flush, piped flush) will use the same layer, so a hut and a block of flats share one pipe system.

## The portiekflat (first)

Supply and drainage run differently, as in a real portiek:

- **Drain:** a soil stack per flat column in the wall between its bathroom and its WC, straight down every storey (the flat planner
  gives every storey the same layout, so the wet rooms stack by themselves), the sewer (END) at its foot, and a floor run from each
  sink, tap, bath and toilet to it.
- **Supply:** a riser per flat column in the party wall beside the stairwell. The water main (`NKP_FURN_WATER_MAIN`, the meter
  cupboard) stands beside its foot in the stair hall, the riser's END. On each landing a stopcock (VALVE) where it branches into
  the flat's hall by the front door, then a floor run from there to each fixture.

One rule changed the plan: the kitchen tap goes on the wet wall (the free kitchen spot nearest the soil stack). Before, it stood
anywhere along the kitchen wall, up to 10 m of drain from the stack, and failed the fall norm in 199 of 200 builds; now 200 of 200
pass every norm. The sabotage test breaks each norm in turn: a tap's pipe taken out, a toilet moved to the far end of the kitchen,
a window where the stack runs, the stack cut from the sewer, a drain run on under the next flat's floor, a stopcock left out (and a
shut stopcock cuts that flat's water, as it should), the water main taken out. When the building stands vacant the meter stays:
it's the building's, and the water company shuts it, a squatter opens it.

Stacked wet rooms is not a norm of its own: the fall norm (every fixture a few metres from a stack) and the stacks norm (a stack
runs unbroken to the ground) together force it.

Until navkit has pipes, its toilets flush by a game rule (navkit f4534785, 2026-11-24): with the setting `toiletsPlumbed` on (city
worlds, the dollhouse, the sandbox) every built toilet flushes; off (survival, island) a toilet needs a tap, sink or water pot within
3 cells, else it's dry and dirties its floor. The radius rule alone left most of our cubicle rows dry (a school 440 of 620 toilets):
a cistern has its own supply, not a sink nearby. Our "connected" norm replaces the setting once navkit has the pipe layer.

## Open questions

- Pressure: the booster norm waits for the first building tall enough (the slab), and for a real threshold.

- Does a pipe in a floor block anything (a hatch, a ladder through that floor)? Probably not at this scale.
- Should hot water be a third network (a boiler per flat, or district heating in the microrayon)? It would make the boiler a
  fixture with a place, which the kassen already has.

## Next

1. ~~Agree this model.~~ ~~The pipe byte in nav.h.~~ ~~The portiekflat, the norms, the sabotage test, the pipes view, the wishlist.~~ (2026-11-24)
2. The next generators: the galerijflat (same flat planner, one stack per flat on the gallery side), then the row houses
   (a stack in the back wall, the crawl space), then the slab (a booster).
3. Every generator that lays pipes is judged; one that doesn't isn't (yet), so the rest of the catalogue stays as it is until its turn.
