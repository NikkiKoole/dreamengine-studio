# nk-building-generator: the 1999 city catalogue, stamped in navkit's own cells

STATUS: BUILDING (2026-11-23). First building type works: the galerijflat (`tools/carts/nk-build.c`,
rules in `runtime/nkbuild/`). 0 generator bugs on 40 seeds; 1 to 13 floors; every flat reachable by
stairs alone; every household can cook, keep food cold, wash, use a toilet, sleep and sit at its
table (the station check). Second type works: the **street row** (row houses and shops with a flat
above; B in the cart), with **access** (locks, public rooms) and **shop** checks: 0 failures over
120 rows. Third type works: the **supermarket** (self-service: turnstile in, checkouts out), with
pay / aisle / queue / staff / bottle checks; 0 failures over 200 mixed buildings (40 markets, 120
rows, 20 flats). Fourth type works: the **portiekflat** (walk-up, a key per stairwell); 0 failures
over 190 mixed buildings. Fifth: the **cafe** (public toilets, guest seats, serving from the kitchen);
0 failures over 220 mixed buildings. Sixth: the **factory** (navkit's own workshops joined by
conveyor belts, a production check that simulates the goods); 0 failures over 230 mixed buildings.
Seventh: the **garment atelier**, legal or a sweatshop, with workplace **norms** (a new severity next
to BUG and GAP); legal ones break no norm, sweatshops exactly their six, over 80 ateliers. Next: the
office block (see "Build order"). Eighth: the **camping** (an outdoor site; camping norms), 0 bugs and
0 broken norms over 40 campings and 60 other buildings. Ninth: the **night shelter** (opening hours
with a clock, an intake desk, two wings), 0 bugs and 0 broken norms over 40 shelters + 70 others. Tenth:
the **prison** (the shelter inside out), 0 bugs and 0 broken norms over 30 prisons + 80 others.
Eleventh: the **station**, 1:1 with navkit's own trains; 0 bugs and 0 broken norms over 40 stations;
its port of navkit's stop detection found a **navkit bug** (see the station section), since fixed in navkit
(ac6a0c5b) and mirrored here. Twelfth: the **shopping mall** (many tenants under one landlord, a
shared service side, escalators), 0 bugs and 0 broken norms over 30 malls + 150 others. Thirteenth:
the **castle** (a Dutch water castle, or with a stone keep), the first building generated
**variation-first** (see "Variation"), 0 bugs and 0 broken norms over 40 castles, every other sweep still clean.

## What this is

navkit (`~/Projects/navkit`) can build walls, floors and doors and can detect rooms, but nothing
**stamps** a building: `docs/todo/world/island.md` names it as the missing step. This experiment
grows that step here, in a bench cart, one building type at a time, toward a whole city catalogue
for `docs/vision/city-1999.md`: apartment blocks, corner shops, a supermarket, a school, a hospital,
a factory, a power plant.

Decisions (with the maker, 2026-11-23):

- **The stamping step.** Lot in, building out. Placing lots across a city is a separate problem
  (city-1999 says "hand-built block first, generator later"; `citygen.h` exists if we want it).
- **20th century, 1999.** As the buildings stand in 1999, not as they were built.
- **Rules, not templates.** A flat's size picks a household, the household picks the furniture; room
  bands, door rules and placement rules make the plan. Walls repeat on every floor (they are the
  structure); what lives inside varies per flat.
- **navkit's data, 1:1.** Same enum values for cells, materials, furniture and workshops, so a
  prefab stamps with no translation table. `tools/nkbuild-sync.js` fails if navkit's headers drift.
- **1 cell = 1 m, 1 z-level = 1 storey**, walls are whole cells (navkit's model; makes interiors
  chunky: a 3x3 m bedroom is 3x3 cells inside a ring of wall cells).
- **Grow the missing vocabulary here.** What 1999 needs and navkit lacks is written as *proposed*
  ids (>= 200, never inside navkit's numbering) and counted into a "navkit would need" list. When
  navkit adds one for real, it moves into the mirror.
- **dreamengine only for now.** No navkit edits; a loader on the navkit side comes later.

## The data (`runtime/nkbuild/nav.h`)

A `Prefab` is a w x h x d block of cells, each `{cell, wallMat, floorMat, flags}` exactly as navkit
stores them (`GRID`, `WALL_MAT`, `FLOOR_MAT`, `CELL_FLAG_HAS_FLOOR`), plus lists of furniture,
1x1 workshops and stockpile zones. Each cell also carries the *intended* room id (export-free: it
is
there so the checks can compare intent with what navkit makes of it). The street is the high-y edge;
z 0 sits on the ground.

Stairs are navkit **ramps**: one ramp per storey, switching back in a 2x3 well (ramp N, landing,
ramp S, ...). **The ramp rule** (navkit 4a82460d, `CanStepAcrossRamps`): a ramp is entered and left only
through its low end (same level) or its high end (one level up), never across its sides. Both walkers
(`nb_reach`, `nb_walk`) apply it via `pf_step_ok` in `nav.h`; so a storey between two flights needs a
flat landing you step off onto, not a ramp you arrive on. A roof hatch is a **ladder** (LADDER_UP below, LADDER_DOWN on the roof). Lifts are
navkit **elevator shaft** cells. No new stair vocabulary was needed.

## Stations: capabilities, not workshops (`runtime/nkbuild/caps.h`)

navkit is moving from workshops to **stations** (maker, 2026-11-23; spec in navkit
`docs/todo/architecture/capability-based-tasks.md`): preparing food doesn't need a kitchen workshop,
just something with a counter and something with heat nearby. Levels 0-3 (campfire heat 1, stove
heat 2, kiln heat 3). So the generator places *providers*, and a building is judged by what its
people can **do** there, not by what its rooms are called.

Three layers, mirrored and synced by `tools/nkbuild-sync.js`:

| layer | where | in nkbuild |
|---|---|---|
| BUILT | navkit `CapabilityFlag` (furniture.h): `PREP_SURFACE` (table, counter), `WATER_SOURCE` (tap) | `NK_CAPF_*`, `nb_capflags()` |
| PLANNED | the spec's `CapabilityType` (heat, flat surface, seating, sleeping, ...) | `NK_CAP_*` (synced against the spec doc's code block) |
| PROPOSED | what 1999 needs and the spec lacks: COLD_STORAGE, WASHING, TOILET, SELLING, DISPLAY | `NKP_CAP_*`, on the wishlist |

Plus one field the spec lacks: **places** (a double bed sleeps 2, a sofa seats 3), needed to ask
"does everyone have a bed".

**The home check** (`nb_homes`), per dwelling: can the household cook (heat + flat surface + water
in ONE room: the spec's "nearby = reachable"), keep food cold, wash, use a toilet, sleep everyone,
and eat together (a chair at a table per person)? A failure is a BUG. It also counts kitchens where
navkit's TODAY rule (`HasNearbyCapability`, a square of radius 8, walls ignored) says yes and the
same-room rule says no: proven with a tap moved into the hall next to the kitchen.

What it found on day one: 4 of 16 flats couldn't seat everyone at the table (a family of four needs
a table with all sides free). Fixed by trying table spots until every resident gets a chair, and by
counting chairs as passable when checking a room can still be walked through (you reach a table
from its chair; navkit furniture never blocks anyway).

Spec mismatches to raise on the navkit side: the built bit is `PREP_SURFACE`, the planned type is
`FLAT_SURFACE`; the spec has no capacity (places) per provider.

## Access: who may go where (`runtime/nkbuild/access.h`)

city-1999's core shift is "in a city everything belongs to someone". The prefab now says it, as
**proposed** data (navkit has no locks or ownership yet):

- every **door** has a `lock`: 0 = never locked, a unit id = that household holds the key,
  `NB_BLDKEY` = the building key (every household of the building); and a `PUBLIC_HOURS` flag for a
  door the public may use in opening hours (a shop door);
- every **room** has a `unit` (the household it belongs to; 0 = the building's shared parts) and
  `pub` (open to the public: a shop floor).

The check walks the building three times with navkit's movement rules, each time holding the keys
that person would hold:

| walker | keys | must |
|---|---|---|
| a stranger | none (open doors + shop doors in opening hours) | never reach a private room |
| each household | its own + the building key | reach every room it owns (incl. its storage box, its garden) |
| a delivery | the shopkeeper's, starting from the back alley, never crossing a public room | reach the stockroom |

Then each **shop** must be able to **sell** (a till in a public room that both a stranger and the
shopkeeper reach), **display** (goods out where customers are), take **deliveries** at the back, and
**make** its goods when it heats anything (a baker's oven, heat 3, or a fryer, heat 2, must share a
room with a work surface). All proven able to fail: an unlocked stockroom door lets a stranger in, a
shop door closed to the public can't sell, a walled-up garden gate stops deliveries, a snack bar
without counters can't fry, a storage box with the wrong lock locks its own household out.

The delivery rule had to be tightened once: the first version let the shopkeeper "deliver" by
walking round the end of the row and in through the shop, which is the one route that doesn't count.

## Street row (`runtime/nkbuild/row.h`)

The Dutch street of 1999 and city-1999's first hand-built block: 6-7 m lots sharing party walls,
each with a back garden behind a wooden fence and a gate onto the alley (the achterpad), the
pavement in front. Mix: all houses / corner shops (+ one mid-row) / shopping street.

- **Row house**, 2 storeys: a side hall with the stair, the living room across the front and
  middle, a kitchen and wc at the back with the back door; upstairs a front bedroom, a back
  bedroom (kids share when there are two) and a bathroom.
- **Shop with a flat above**, 3 storeys: shop at the front (shop window, door public in opening
  hours, a counter line with a till and a gap for the shopkeeper, goods along the far wall), a
  stockroom or bakehouse behind (private, back door for deliveries), staff wc; the flat's own street
  door and stair; living + kitchen + bath on the first floor, bedrooms and a box room on the second.
- Kinds: **grocer** (shelves + a display fridge), **bakery** (bread shelves; bakehouse with oven, work
  table, tap), **greengrocer** (crates), **snack bar** (fryer behind the counter, a customer table).
- **A steep Dutch stair**: one ramp in the 1 m side hall up to a landing. A shop's house has two upper
  storeys, and its second flight **turns back** (ramp S in the column beside the first, a wall beyond
  it): the first version stacked the ramps straight, which carried you past the first floor with no
  way off once the ramp rule was applied (9 of 10 shop rows failed: the kitchens, baths and living
  rooms of the flat became unreachable). Confirmed with navkit: stepping sideways off a ramp is not
  allowed.

Generator bugs the checks caught while building it: a lower neighbour's roof overwrote the taller
shop's party wall (top-floor rooms leaked into the roof); the kitchen windows overwrote the back door
(deliveries had no back way in, hidden until the delivery rule was tightened).

New navkit findings: an open-air **garden** behind a fence reads as a room (same as galleries and
balconies); a **shop** with goods on a stockpile reads as STORAGE (or DINING for a snack bar); two
kids sharing a bedroom reads as BARRACKS. No pitched roofs: every roof is a flat walkable floor.

## Supermarket (`runtime/nkbuild/market.h`)

A 1999 neighbourhood supermarket on one storey, owned by a **business** (a unit with 0 people: no
home checks; its own staff checks instead). Back to front: service yard with a double loading door;
back of house (staff room, wc, office, stockroom, cold store) behind staff-only doors; the sales
floor (chillers on the back wall, two-sided shelf gondolas with 2-3 m aisles, wall shelves, produce
crates); the **checkout band** (per checkout: a lane, a belt + checkout, a cashier box closed to the
next lane; railings everywhere else; two one-way turnstiles at the entrance end); the front zone
(cart bay, bottle machine); bike racks on the pavement. Up to 8 checkouts, gondolas fill the width.

New vocabulary (proposed): CHECKOUT (selling, places 1), BELT, CHILLER (display + cold), CART_BAY,
BOTTLE_MACHINE (a new capability, EXCHANGE: goods in, coins out, city-1999's exchange stations), and
the TURNSTILE cell. **Now navkit's own (2026-11-24):** navkit-c9 added one-way doors (a `CELL_DOOR` with
`ONEWAY_N/E/S/W` in its `oneWayLayer`), so a turnstile is a door passed one way (`pf_turnstile`), and
every walk here follows navkit's rule (`pf_step_ok`: steps into or out of a one-way door go its way only).
A station's ticket barrier is a different thing (passed both ways, with a ticket) and stays proposed as
the FARE_GATE cell; navkit's key sets could make it a door locked to ticket holders.

**Blocking furniture.** navkit's `FurnitureDef` has a `blocking` field none of its furniture uses;
shelves, belts, checkouts, chillers, crates, cart bays and the bottle machine block here (you walk
round a shelf, not over it), and a blocked cell drops out of its room, as navkit's comment says.
(Shelves in the street-row shops now block too.)

**Shop checks** are now counted per need (a corner shop has no turnstile, so it isn't judged on
paying): sell, display (now: EVERY product reachable by a customer), deliveries, make, plus
- **queue**: every till has at least 3 free public cells within 3 steps, none in front of a door
  or turnstile;
- **pay** (self-service shops, those with a turnstile): with the turnstiles one-way and every cell
  next to a till closed, no goods connect to the street. Walking past a cashier counts as paying;
  a gap in the railing no till watches does not;
- **enter** (self-service): from the street, with the till lanes shut and the turnstiles passable their
  own way, a customer reaches the goods (turnstiles turned round fail it);
- **aisles** (self-service): every product has a 2x2 free block beside it (two carts can pass);
- **staff** (a business without a household upstairs): a wc, water and a chair at a table,
  reachable with the business's key;
- **bottles**: the bottle machine reachable by customers.

All proven able to fail (a railing gap by the turnstiles, a turnstile turned into floor, one aisle
squeezed to 1 m, the staff toilet removed, a staff door unlocked, a checkout fenced in, the turnstiles
turned round). Two of the
first sabotage tests were wrong, not the checker: a gap next to a checkout IS walking past the
cashier, and squeezing a 3 m aisle leaves 2 m.

## Portiekflat (`runtime/nkbuild/portiek.h`)

The Dutch walk-up of 1920-1965: 2-5 storeys, no lift, a row of **portieken** (stairwells) side by
side. Each stairwell has a stair bay sticking out of the facade with its own street door; on every
landing one flat left and one right (the galerijflat's flat planner, with the front door moved to
the flat's edge by the stair: `GalUnit.entryFirst`); each flat's storage box at the back of the
stairwell on its own landing; flats on the ground floor too. Stairs: the galerijflat's switchback.

**Group keys.** A lock of `NB_BLDKEY + g` is a group key, held by every household with
`unitGroup == g`; shared rooms carry the group they serve (`NbRoom.grp`). The galerijflat is one
group (0); a portiekflat has one per stairwell. Two new access checks, for every building:
- a household must not get into **another entrance's** shared parts (the next stairwell);
- a household must not walk into **another household's** private rooms (found missing when a hole
  in a party wall only showed up as a room leak).
Both proven able to fail (a street door given the next stairwell's lock; a hole in a party wall).

The prefab is now 128 cells wide (x is stored as an int8: 127 is the last cell).

## Cafe (`runtime/nkbuild/row.h`, `row_cafe_ground`)

A Dutch brown cafe on a **double-width street-row lot** (13-15 m), the owner's flat above (the
shop-house upstairs). It is a street-row lot type (`SHOP_CAFE`), so it turns up in mixed streets; its
top-bar button shows it with a few row-house neighbours (`RowLot.force`). Ground floor:
- the cafe room: the bar along the far wall (staff behind it, a BEER_TAP, the till at its street end,
  stools on the guest side) and as many 4- and 2-seat tables as fit with the room still walkable;
- the back band, from the stair side: stockroom with the back door (crates), the **public toilets**
  (a lobby with two sinks, gents and ladies cubicles), the **cafe kitchen** whose staff-only door opens
  behind the bar;
- a **terrace** on the pavement: public, outdoors, two small tables.

New checks (shop checks, counted per need):
- **seats**: every guest chair sits at a table or the bar and a guest can reach it (a chair right
  next to a till is the cashier's, not a guest seat: the supermarket taught that);
- **guest wc**: more than 10 seats needs 2 public toilets (more than 50: 3) and a sink guests reach;
- **serve**: a walk from the kitchen's stove, with the keeper's keys and the toilets closed off,
  reaches every guest table; and there are drinks on tap the keeper reaches.
Display is no longer asked of a cafe or a snack bar (they serve, they don't show goods). All proven
able to fail: a kitchen door moved into the toilet lobby, a toilet removed, no beer tap, a table taken
away from its chairs, the kitchen door left unlocked.

Found on the way: the street row had been drawing its shop kinds from the whole SHOP list since the
supermarket joined it; it now picks from an explicit `ROW_SHOPS` list.

New proposed vocabulary: BEER_TAP (a new capability, DRINKS); room kinds cafe, cafe kitchen, toilet
lobby, terrace. navkit reads the cafe room as DINING (its tables and chairs), close to right.

## Factory (`runtime/nkbuild/factory.h`, check `flow.h`)

A one-storey 1999 works on a yard: the office annex on the street (entrance, office, canteen, wc,
changing room with lockers), the work hall behind it, the yard at the back with a goods-in and a
goods-out loading door. The production line is navkit's own, 1:1:
- **multi-cell workshops** (`NbWorks`: type, top-left, one bill = a recipe index, the linked hopper),
  with navkit's real templates (`#` machinery blocks, `X` work, `O` output, `F` fuel);
- **belts** (`NbBelt`, navkit `BeltDir`); **stockpile filters** (`NbPile.item[]`, SetStockpileFilter);
- three products, chains of navkit recipes: furniture (sawmill, carpenter), bricks (kiln, burns
  charcoal), clothing (rope maker twice, loom, tailor).
The mirror grew: navkit's `ItemType`, `BeltDir`, every workshop template, and the recipe rows used
(`NK_RECIPES`), all checked by `tools/nkbuild-sync.js` (a planted template or recipe change is caught).

Belts are routed by BFS through the hall with navkit's line rules built in: a line from a store
starts straight out of it, a line from a workshop starts ON its output tile with no stockpile behind
(it would pull that pile empty), every line ends facing into its pile; work and fuel approaches kept
clear.

**The production check** reads only the prefab and simulates the goods with navkit's belt rules
(a line takes from the pile behind its start and what lies on its first cell; the pile at its end
must accept the load or the line jams; a workshop runs when its linked hopper holds its recipe's
input, plus fuel at its F tile). From the supply stores (filled by deliveries) to a fixed point:
- **fed** every workshop gets its input; **carried** something takes each output away; **finished**
  goods reach a store;
- **workers** reach every work tile, fuel tile and hopper; **fuel** a fuel pile they can reach;
- **goods in / out**: the raw and finished stores reachable from the yard by a delivery.
Proven able to fail: a hopper filtered to the wrong item (jam, and everything downstream starves),
one belt cell turned the wrong way (dumps on the floor), a workshop unlinked from its hopper, a wrong
bill, the charcoal pile refiltered to clay, a hopper moved behind an output belt (the belt pulls it
empty), all loading doors walled up.

That last test found a hole in the DELIVERY walk, for every building: with the loading doors gone the
"lorry" walked round to the office's front door and down the corridor. Deliveries now cross only
outdoor ground and goods rooms (`rk_goods`: stockroom, bakehouse, work hall, garden, yard, cafe
kitchen), never an office, corridor or shop floor.

navkit names the work hall right (WORKSHOP: its rooms.c counts a crafting workshop with a tile in the
room). New proposed vocabulary: LOCKER; room kinds work hall, changing room, yard.

## Garment atelier, legal or a sweatshop (`runtime/nkbuild/atelier.h`, norms `norms.h`)

The illegal garment workshops (confectie-ateliers) of 1990s Amsterdam: an old two-storey back-street
workshop. Ground floor: entrance with a steep stair, the boss's office, the cutting room (cutting
tables, irons, cloth), the storeroom (back stair up, back door, wc). Upstairs: the sewing room.
One generator, two versions (M in the cart):
- **legal**: machines in rows with 2 m aisles, toilets sized to the workforce (one per 15), glass
  windows, a lunch table, panic bars on the front and back door, a back stair: two ways out;
- **sweatshop**: machines shoulder to shoulder, one toilet, the windows boarded (wooden walls), no
  lunch table, mattresses in the storeroom, the doors locked (the boss's key), the back stair walled
  in by clothes racks.

**A new severity, NORM**: a BUG is the generator's mistake, a GAP is navkit's missing vocabulary, a
NORM is the building breaking a rule. Workplace norms (`norms.h`, for every room where people work
all day: sewing room, cutting room, work hall), close to the 1990s Dutch working-conditions rules but
simplified, not the letter of the law:
- **space** at least 5 m2 of room per worker; **toilets** one per 15 workers;
- **daylight** a glass window for every 4 workers (boarded ones don't count; per worker, so a big
  factory hall with four crafters isn't failed for its floor area);
- **escape** with 10+ workers, every workroom reaches 2 exits fleeing a fire with no keys (only
  unlocked doors and panic bars, proposed `NB_ESCAPE`), and no single inside door whose blocking
  leaves it with no way out: two INDEPENDENT routes. Pulled forward from the office block;
- **no sleeping** at the workplace; and access.h's **staff** check (wc, water, a seat at a table)
  now counts as a norm too.
Workers = the places of the work stations (a sewing machine 1, a cutting table 2, an iron 1, a navkit
workshop 1). The sweep asserts both directions: legal ateliers break nothing, sweatshops break exactly
space, toilets, daylight, escape, sleeping and staff, and no building trips a BUG. Proven able to fail
on the legal one: a back door without its panic bar (one way out), a toilet removed, the windows
boarded, a mattress, and the storeroom door walled up (two exits, but "both ways out pass the same
door"). The generator's own first bug: the first row of sewing machines blocked the upstairs wc door.

New proposed vocabulary: SEWING_MACHINE (capability SEWING; navkit's tailor is a 2x1 workshop, a
1999 sewing machine is a one-cell station), CUTTING_TABLE, IRON, CLOTHES_RACK, MATTRESS, the panic-bar
door flag; room kinds sewing room, cutting room.

## Camping (`runtime/nkbuild/camping.h`, norms `nb_camp` in `norms.h`)

Shown in the land cart since 2026-11-24 ([nk-land.md](nk-land.md)); the generator and its norms are unchanged.

The first mostly-outdoor site: a fenced field off the street with one entrance. The reception sits on
the fence line by the gate (shop counter and till, the warden's office at the back, stockroom and wc
on the street side with its own delivery door), the car park on the other side of a 3 m gravel main
road. Bands of 8 x 9 m pitches either side of 3 m gravel lanes, hedges (navkit `CELL_BUSH`) between
them; in the hedge gaps on the lane a water TAP or a POWER_POST, alternating so every pitch has one
of each. A sanitary block (toilets, showers, washing-up sinks; public) takes the first slot of each
band. Pitches by the mix: TENTS (one or two, a camping table, a camping stove, the car), a touring
CARAVAN (walled 3 x 6: bed, table, stove), a MOBILE HOME (walled 5 x 8: bedroom and living room).
The prefab grew to 64 deep for it (y is int8: < 128).

Campers (`unitCamp`) aren't judged as homes; a pitch is someone's but has no door, so the trespass
checks skip it (`rk_open`) while its caravan still locks. **Camping norms** (simplified Dutch rules):
beds for everyone; a tap within 25 m walking; a caravan within cable reach (3 m) of a power post; a
sanitary block within 100 m and enough of them (a toilet per 10 pitches, a shower per 15, a sink per
20); **fire gaps**, 3 m of open ground between neighbours' tents and caravans; and the **fire engine**,
a 3 x 3 vehicle that can't drive through hedges, buildings or parked cars, getting from the street to
within hose reach (20 m walking) of every tent and caravan door.

Proven able to fail (taps removed, power posts removed, toilets removed, a tent short, two tents
either side of a hedge, cars blocking the road where it crosses the hedge line). Three of those first
"passed" for honest reasons worth keeping: the neighbours' own margins still left 3 m when only one
tent moved; the fire engine drove round a single car over the verge (grass is drivable); and the
third was a real CHECKER bug: the engine check read a distance grid the per-pitch loop had already
overwritten with the sanitary distances, so it could never fail. The misfit count also caught a
GENERATOR bug that no check could: the placement helper treated only built floors as free, so no
table ever fit on a grass pitch.

New proposed vocabulary: TENT, CAR, CAMP_STOVE, SHOWER, POWER_POST (capability POWER); room kinds
pitch, caravan, sanitary block.

## Night shelter (`runtime/nkbuild/shelter.h`, norms `nb_shelter` in `norms.h`)

city-1999's own building. Two storeys, detached, a yard behind. Ground: the entrance hall, cut off by
an INTAKE LINE (a wall with one INTAKE_DESK and one door right beside it), the dining hall behind it
(soup kitchen: tables, a TEA_URN; the main stair up; the kitchen and the guest toilets along one
side), an office, a staff room + wc, a stockroom with a yard door. Upstairs a MEN'S and a WOMEN'S
wing that meet only on the landing at the top of the main stair; each wing its own corridor,
dormitories (navkit plank beds and a LOCKER per bed: navkit names them BARRACKS, an OK verdict at last),
a washroom (toilets, showers, sinks) and its own escape stair down to the yard (panic bar).

New in the data: **opening hours** per public door (`NbHours`, through midnight when open > close)
and a **clock** the access walks run at (`nb_hour`, -1 = "in opening hours"); rooms carry a **side**
(`NbRoom.who`: men / women / any).

**Generator rules worth keeping**: the dining hall is furnished first, and the shelter takes only as
many guests as it can feed in two sittings (beds <= 2 x seats); a wing holds at most 40 (its washroom
fits 4 toilets + 4 showers); guest toilets follow the cafe rule (a third past 50 seats).

**Shelter norms**: NIGHT (at 22:00 a guest from the street reaches every bed, their side's toilet
and shower, a dining seat), DAY (at 12:00 no dormitory is reachable), GATE (with the cells next to the
intake desk closed, no way to a dormitory), APART (each side reaches its own washroom without entering
the other's rooms; no door or opening joins the sides), SPACE (4 m2 per bed), LOCKERS (one per bed,
same side), WASH (a toilet and a shower per 10 beds per side), ESCAPE (two independent ways out of
every dormitory; a dormitory may share its OWN door, the corridor may not: how real buildings treat
small rooms), MEALS (seats for half the beds). The soup kitchen also runs the cafe's seats / guest wc
/ serve checks (drinks from the tea urn). The shelter is exempt from "nobody sleeps at work".

All proven able to fail: a second door in the intake line, the street door open day and night, the
intake door locked, a door between the wings, the women's escape door without its panic bar (both
ways out then run through the men's wing: same door), lockers removed, showers removed, three in four
dining chairs gone. The checks found four generator bugs on the way: the intake gap merged the hall
and the dining hall into one navkit room (now a door); the stair landings were separate rooms open to
the corridor; a back dormitory's door sat on the wing's own door (one blocked door cut it off); and
wide shelters out-grew their washrooms (hence the wing of 40).

## Prison (`runtime/nkbuild/prison.h`, norms `nb_prison` in `norms.h`)

A 1999 Dutch remand prison (huis van bewaring), one storey: the night shelter turned inside out (the
walls keep people IN). A perimeter wall round the site; a sports field at the back; two CELL WINGS
(men, women) either side of a secure central corridor, each with its own enclosed YARD, a day room, a
shower room and single cells (9 m2: bed, toilet, sink, desk, a window onto the field or a light
strip); the kitchen and staff room off the corridor; a GATEHOUSE on the perimeter with the staff
SALLY PORT (two staff doors in series), the CONTROL ROOM, and the visitors' side: hall (street door
open 13-17), VISITOR AIRLOCK, VISITING ROOM (an inmates' door from the secure side).

Two new door kinds (proposed): `NB_ASSOC` (inmates pass it in association hours: cell, day-room and
yard doors) and `NB_STAFFREL` (a secure door the staff release centrally in a fire). New walkers: an
inmate (key -2: association doors only) and the fire walk now also opens staff-release doors; the
airlocks never open in a fire (you evacuate to the yards and the field, inside the wall).

**Prison norms**: CONTAIN (in association an inmate from any cell never reaches the street), APART
(the wings never meet), SALLY PORT (with every airlock closed off, not even the staff get from the
cells to the street: the visitors' side needs its own airlock or it is a way out), VISITS (visitors at
15:00 reach the visiting tables and nothing secure; staff can escort an inmate there without crossing
a public room), ESCAPE (two ways from every cell to an outdoor place inside the wall, a cell sharing
only its own door), CELLS, SHOWERS (one per 10 inmates per wing), YARDS. navkit names every cell a
BEDROOM: OK verdicts.

All proven able to fail (both wing doors open in association, the sally port unlocked, a hole in the
perimeter by a yard, a staff passage past the visitor airlock, the visiting door shut, a wing door
not released in a fire, a sink, a shower, a yard door). One test passed honestly: the field door not
released still leaves each cell two ways out, through the other wing's yard. Found on the way: the
staff block's wall cut the central corridor (the whole secure side unreachable), and the shelter
checks ran on the prison (both sleep on purpose; the shelter check now keys on the shelter itself).

## Koepel prison: the round panopticon (`koepel_build` in `runtime/nkbuild/prison.h`, norms `nb_prison`)

The prison's second type (`PrisonLot.koepel`): a koepelgevangenis, the domed cell houses the Netherlands
built after Bentham's panopticon (Breda and Arnhem 1886, Haarlem 1901). The cells stand in rings along a
round outer wall, three or four storeys of them, their doors on ring GALLERIES (2 m, a railing on the
void side) round an open hall; in the middle of the hall floor the GUARD POST (`RK_POST`), glass all round,
from which one warder sees every cell door on every gallery. The ring is cut into sectors of about 14 m2
(9 m2 clear once the radial walls are up): a cell each, with a door onto the gallery, a window in the outer
wall, a plank bed, toilet, sink and desk; the sector beside the east stair is the gallery's shower room, a
sliver too small for a cell a store. Two stairs (east, west) are switchbacks in the ring itself. On the
ground floor a passage runs north through the ring to the walled AIRING YARD and one south along a
corridor across the field to the front building: the remand prison's kitchen and staff block and its
gatehouse (sally port, control room, the visitors' hall, airlock and visiting room), now shared code
(`prs_front`). Men only, as the koepels were. A dome of 40-48 m (the lot's width), 47 to 112 cells.

The prison norms now read every storey (they read the ground floor only), and gain **SIGHT**, needed only
where there is a guard post: from the post every cell door is in plain view, a straight line in plan at the
door's storey over the hall floor, the void and the gallery, nothing solid between (glass, railings and the
post's own glazed door see through). Rasterising a circle threw up two generator bugs on the way: a cell
door at a sector's corner that opened into two cells at once (no longer a dead end, so neither cell's door
was exempt), and the post's own door hiding the cells due south.

It also found a bug in the shared escape check: a STAIR room has one door per storey and goes on by its
ramps, but `nb_escape_rooms` took any room whose doors all lead to one place for a dead end and never
tried blocking its door, so the only stair door off a top gallery was never caught as a single point of
failure. Circulation rooms are never dead ends now; every building (33 kinds x 60 seeds) still passes.
Proven able to fail (`neg31`), each alone: a cupboard on the gallery on the line from the post to a cell
door, and one on the hall floor (sight), the airing yard's door shut in association (yards), the east
stair's door on the top gallery bricked up (escape), a cell window bricked up and a cell without its toilet
(cells), three showers taken out (showers), the yard's gate onto the street (contain, sally port, visits).
200 koepels clean; the remand prison's verdicts (`neg10`) unchanged.

## Station (`runtime/nkbuild/station.h`, norms `nb_station` in `norms.h`)

A 1999 Dutch station on a through line, 2 or 4 tracks, and the first building that plugs straight
into a navkit system that already runs: its trains. Real `CELL_TRACK` rows run the full width of the
lot (a line through) and real `CELL_PLATFORM` platforms line them: platform 1 behind the hall, an
island platform (4 tracks), a back platform; fenced at their ends and along the hall's sides. A
footbridge at the upper level crosses the tracks, with stairs AND lifts at every platform; they stand
in the platforms' middle rows so the edges stay unbroken (a navkit stop only follows contiguous
platform cells). The hall: entrance open 05:00-01:00, ticket windows (a desk in the office wall, the
till in front), ticket machines, a kiosk, public toilets, luggage lockers, benches, bins, departures
boards; bike parking on the street. Ticket barriers are optional (M): **Dutch stations had none in
1999** (the OV-chipkaart gates came around 2009), so "open" is the authentic default; "gated" is a
metro-style variant.

**Station norms**: STOPS (a port of navkit's `RebuildStations`: every platform that touches a track
gets a stop), LINES (every track runs through end to end), REACH (at 08:00 every platform without
stepping on a track), STEP-FREE (the same with stairs off limits: the lifts), TWO WAYS OFF, WIDTH (an
island 4 m, a side platform 3), TICKETS (a machine or window before any barrier), FARE (gated: no way
past the barriers), BENCHES (a bench and a bin per platform, a public toilet). Proven able to fail: a
lift removed, a gap in the barrier railing, a gap in the fence beside the hall, no machines or tills, a
broken track, no benches, a platform's stair and lift removed. (WIDTH is not yet sabotage-tested.)

**A navkit bug, found by porting `RebuildStations` faithfully.** A stop claims up to 8 platform cells,
walking `+trackDir` first and then `-trackDir`, and only the first cell is checked against cells
already claimed. `trackDir` is derived from which side the platform is on, so for a platform BELOW
(or left of) its track `+trackDir` runs back over cells an earlier stop already claimed: scanning left
to right, nearly every platform cell starts a new stop. An 82-cell platform above its track makes 11
stops; the same platform below it makes 75. With `MAX_STATIONS` at 64, one ordinary 4-track station
(172 stops) blew the cap. **Fixed in navkit ac6a0c5b** (both walks stop at the first claimed cell; the
queue direction flips when only `-trackDir` found cells) and mirrored in `nb_station`: the 82-cell
platform now gives 11 stops on either side, a 4-track station 44. Overlap is now reported as a BUG
(the port has drifted); more than 64 stops as a GAP.

Found on the way: the open (ungated) hall left the ticket office and kiosk without a top wall (a
stranger walked into the ticket office; the gated version's railing had hidden it); the public
toilets' door sat on a wall junction; platform 1, wider than the hall, could be walked onto from the
pavement; and "a shop with a turnstile is self-service" asked the station kiosk for cart aisles.

## Shopping mall (`runtime/nkbuild/mall.h`, norms `nb_mall` in `norms.h`)

A 1990s Dutch covered mall (overdekt winkelcentrum), two storeys: many businesses under one roof and a
**landlord** who owns what they share. Back to front: the service road; a **service corridor** on both
floors with a goods lift, shared by every tenant (unit 0, group 1, so the dock doors take the tenants'
group key, the same mechanism as a portiekflat's stairwell); each shop's back door (its own key), a
stockroom, the sales floor, a glass front with a shutter door that is public in the shop's hours; then
the **arcade** (the landlord's, public), the glass front with two entrances. Upstairs the shops open
onto a **gallery** with a railing round an **atrium** that is open down to the arcade; two
**escalators** (ramps flagged `NB_ESCALATOR`: navkit has no one-way ramp, so they walk both ways for
now) and a lift. The shop row: a fire stair at the left end (out to the side street), a shared **staff
room** + wc for every tenant's staff behind the **public toilets**, two **food stalls** (snack-bar
tenants: fryer + counter + till) facing a food court of tables in the arcade, the tenants (clothes,
shoes, electronics, books, drugstore, jeweller: shelves on the side walls, clothes racks, gondolas, a
till by a counter), a second fire stair, and the **anchor**: a two-storey department store with its own
stair. Hours: the mall 09-21, the shops 10-18, the food stalls 11-20.

Each tenant runs through the access checks as its own business: it sells, shows its goods, gets
deliveries through the service side only, has a queue at each till, and its staff count the **shared
staff room** (a unit-0 room of their own group: the one change to the staff check). No tenant can
walk into another's stockroom. The landlord sells nothing (sell, display, deliveries not asked of it)
but owns the food court's seats and the public toilets, so the guest checks apply to it.

**Mall norms**: PUBLIC (at noon the public reaches only public rooms: never the service corridor, a
stair, the staff room), HOURS (at noon every till and shelf is in reach; at 19:00 the arcade is open
and the shops are shut; at 22:00 nothing), STAIRS (every upstairs shop by the mall's own stairs and
escalators with the lifts out of order: a department store's inside stair doesn't count, or a tenant
would carry the mall's circulation), STEP-FREE (by lift), EXITS (the arcade, the gallery and every shop
reach two exits in a fire, a shop's own front counting as open, and no single door cuts them off),
TOILETS (two public toilets and a sink), FOOD (a stall, and 8 seats at tables). Proven able to fail:
the dock and staff doors left unlocked, one shop open till 21:00, the mall doors open till 23:00, the
customer lift removed, the escalators removed, panic bars on one entrance only, one entrance bricked
up, no sinks, the food court's tables gone, a tenant's back door unlocked (a neighbour reaches every
stockroom behind it), the public toilets' door bricked up.

Found on the way: a sabotage test that removed the escalators still passed, because the public went
up through the department store; real, but the mall can't lean on a tenant's stair, so STAIRS now
ignores ramps inside shops.

## Castle (`runtime/nkbuild/castle.h`, norms `nb_castle` in `norms.h`)

Out of the 1999 catalogue on purpose: a late-medieval castle. navkit has one already (`terrain.c`
`GenerateCastle`, scenario 13: a square curtain wall with corner and stair towers climbed by ladders, a
wall walk with merlons, a gate), a test map rather than a judged building. This one is the **Dutch
water castle** (Muiderslot is the model: square, brick, corner towers, a moat), with a **keep** variant
(granite, the lord in a freestanding tower house: the British keep-and-bailey).

It needs less proposed vocabulary than any 1999 building: navkit's own **hearth** (a 2x2 workshop with
no bill: the kitchen fire), butcher, counter, plank beds, tables, chairs, stockpiles with food filters,
ladders. New: **water** (`NbCell.water`, navkit's own 0..7 level per cell: the moat at 7), the
**drawbridge** (`NB_DRAWBRIDGE`, a bridge span that can be raised), a **well**, an altar, a trough.
`flow.h` now ignores workshops without a bill: a hearth is a fire, not a production line.

The plan: the moat all round; a bridge from the street whose last two cells are the drawbridge; the
gate passage through the front wall (open 07:00-19:00); a curtain wall 2 m thick, two storeys; a
three-storey tower on every corner (one a great tower, 7 m, with a treasury), climbed by a ladder
(navkit's castle does the same: a spiral stair is a ladder to navkit), with doors onto the courtyard
and onto the wall walk both ways; the **wall walk** on top, merlons on the outer edge. **Ranges** stand
against the inside of the walls round the courtyard: the great hall with its kitchen (a door between
them) and stores; the lord's solar and chambers; the garrison's barracks and armoury; the chapel
(public by day) and a guard room by the gate; the stables. Lanes run round every corner tower. The
keep: a cellar with its own well and stores, a hall entered only on the first floor up an outside
stair, the lord's chamber, a roof with battlements, a ladder through all four.

**The garrison is as big as the hall can feed** in two sittings: barracks beds beyond that are left out
(a rule, not a fix-up; a narrow hall means a small garrison).

**Castle norms**: CLOSED (at night the shut gate alone keeps everyone out, drawbridge down, no swimming:
each layer must hold on its own), MOAT (with every door open and the bridge raised, no dry way to the
foot of a wall), BY DAY (the public reaches only the courtyard, the gate passage, the chapel), WALL WALK
(from the courtyard the defenders reach every metre of it and every tower, and no single door cuts any
of it off), WELL, FOOD (a kitchen fire, stores, seats for half the household), BEDS, LORD APART (his
chambers without passing the barracks), KEEP (one door, a storey up; shut in, its own water, stores and
a bed). Each proven able to fail (`neg13`): the gate unlocked, a dry causeway, a fixed bridge, the
barracks unlocked, only one tower open, the well filled in, the stores emptied, a bed short, the lord's
chamber behind a barracks, a cellar door in the keep, the keep's well filled in.

Found on the way: the side ranges sealed the lane round a corner tower whenever the ranges were as deep
as the tower was wide (every tower unreachable); and CLOSED first passed with the gate left unlocked,
because the raised drawbridge alone held. Both layers are now judged apart.

## Brutalist slab: an Unité d'Habitation (`runtime/nkbuild/unite.h`, norms `nb_unite` in `norms.h`)

Le Corbusier's Unité (Marseille 1952) and its 1960s offspring: flats, a shopping street and a roof
terrace in one concrete block. The SECTION is the point: z0 PILOTIS (the slab on legs, only the cores
touch the ground); DUPLEX BANDS of three floors whose middle floor carries the residents' CORRIDOR (the
rue intérieure); a SHOPPING STREET floor between two bands; the ROOF TERRACE. Each slot along a corridor
holds two interlocking duplexes: the UP flat (kitchen + living at corridor level on the north side, its
own stair up to a full-depth floor over the corridor: two bedrooms, one per facade, a bath) and the DOWN
flat (the same on the south side, its stair going down), so every flat has windows on both facades.
CORES: a central core (stair + lift) and an escape stair at each end, full depth, every floor; their
doors open only onto the corridors, the street, the ground and the roof. The street: small shops both
sides (stockroom at the facade, the till by the counter, a shared staff room), public 08-20 up the
central core. The roof: a terrace with railings, a nursery, a paddling pool (navkit water level 2).
KEYS: residents hold the building key (corridors, roof, the entrance out of hours); shopkeepers group key
1 (the street doors and a service door at the core's foot: they stock up the lift before opening).

New: `Prefab.upDeliver` (shops stocked up a goods lift: access.h leaves their deliveries to nb_unite),
room kinds shopping street and nursery.

**Slab norms**: STEP-FREE (every flat's front door by lift: the lift opens onto the corridors), STREET (the
public reaches it step-free at noon), PRIVATE (the public never reaches a residents' corridor, the roof, the
nursery or an escape stair), DELIVERIES (at 07:00, the street shut, every shopkeeper gets from the ground
to the stockroom with their own keys, never through a residents' corridor or the roof), ROOF (the terrace
reached; nowhere a resident can walk borders a drop, a stair's own opening over its ramp aside; the pool
shallow), NURSERY (a toilet and a sink), ESCAPE (every corridor and the street: two independent ways out).
Proven able to fail (`neg14`): the lift taken out, the core's corridor doors unlocked, the service door
bricked up, one metre of roof railing missing, the nursery's toilet out, the pool 1.5 m deep, the escape
stairs' panic bars gone, the street's core doors bricked up. 100 slabs clean.

Found on the way: the party walls between flats ran straight through the corridor (two thirds of the
flats unreachable); and the first railing check only looked at terrace cells, so a missing railing (whose
cell has floor but no room) went unseen. It now judges every cell a resident can reach on any floor, and
learnt that furniture blocking a floor is not a drop.

**Loggias**: every flat has a loggia (an outdoor room recessed into the facade, the Unité's deep concrete
grid and its brise-soleil) in front of each outer room: its living room on the corridor floor and both
bedrooms on its own other floor. Side walls shared with the neighbours, a parapet (railing) at the outer
edge, a door from the room behind (RK_BALCONY: open air, a navkit GAP when detected as a room). The
RAILINGS norm now uses the lock-free reach map, so every flat's parapets are judged, not one resident's;
one metre of a loggia's parapet missing is caught. The slab grew 2 m each side; with three loggias a
flat the biggest slab passed 1,024 rooms, so NB_MAXROOM is now 4,096 (and the room detector's cap
4,096). A family's table could miss in the now tighter living room: `row_table` got the same exhaustive
fallback as the galerijflat's (every spot in turn after the random tries). Not done: the double-height
living room of the Marseille original.

The seed varies the flats' width (5-6 m), the loggias' depth (1-2 m), which band the street sits over,
the central core's place, a pool or not; the lot gives the length and the number of duplex bands (1-4;
4 bands is 15 storeys).

## Kommunalka (`runtime/nkbuild/kommunalka.h`, norms `nb_kommunalka` in `norms.h`)

The first of the socialist buildings (the order agreed: kommunalka, Narkomfin dom-kommuna,
Khrushchyovka, microrayon, factory-kitchen). A pre-revolution apartment house (a dokhodny dom): the
PARADNAYA (grand front stair) from the street, the CHORNY KHOD (back service stair) down to the
courtyard, and on every floor one big flat divided among several families. A long corridor; family rooms
off both sides, the big old rooms often split by a board PARTITION into two families; one shared KITCHEN
by the back stair with a fixed arrangement (a stove line under the windows, a family table each along the
corridor wall and an island row, the sink and the counter); one BATHROOM and one TOILET, plus the
servants' toilet off the kitchen when a floor has more than 30 people. Each family room is everything at
once (beds, a table, a wardrobe, its own fridge) behind the family's own key; the corridor, kitchen,
bathroom and toilets are shared: unit 0, the apartment's group, behind a door only that floor's families
open. The paradnaya and back stair are the building's (public).

The household check learnt SHARED rooms: a room with no owner but a group serves every household of that
group (stove, sink, toilet count for each; beds and table seats stay their own). The generator plans each
floor's rooms first and un-splits partitions until the families fit the kitchen (a stove place per two
families, a table place each); a wider building gets a bigger kitchen. CROWDED (M, like the sweatshop):
every old room split, people at 5 m2 each, a stove per four families, a table per two.

**Kommunalka norms**, per apartment: SPACE (9 m2 a person, the Soviet sanitary norm), STOVES (one per two
families), KITCHEN TABLES (one each), MORNING QUEUE (everyone through 06:00-09:00: 10 minutes at a washing
place, the kitchen sink included, 6 at a toilet), ESCAPE (the corridor: the paradnaya and the back stair
through the kitchen, independently). Normal kommunalkas break nothing, crowded ones exactly space, stoves
and kitchen tables (200 sweep). Proven able to fail (`neg15`): a stove out, a kitchen table out, the
kitchen sink out (that floor's families can't cook), every toilet out, a family taking in three relatives,
the kitchen's back door walled up, the apartment's doors left unlocked (the other floors' families walk in:
72 group leaks).

## Dom-kommuna, after the Narkomfin building (`runtime/nkbuild/narkomfin.h`, norms `nb_domkommuna`)

The constructivist house-commune (Moscow 1928-30, Ginzburg and Milinis), the Unité's ancestor. A LIVING
SLAB on pilotis with a stair core at each end and two kinds of split-level flat off one-sided corridors
along the north facade: K-UNITS (family flats WITH a kitchen: kitchen + living at the corridor on floor 2,
their own stair down to two bedrooms and a bath) and F-UNITS (small flats WITHOUT a kitchen: a fridge and
a table, no stove; living at the corridor on floor 3, their own stair up to a sleeping floor with a
shower and a wc). A COMMUNAL BLOCK behind the slab, joined at floor 2 by a covered BRIDGE: gym + laundry,
library + nursery, the CANTEEN + its kitchen at the bridge. A roof terrace. Every household holds the
commune's key (group 1) and the communal rooms are shared, so the household check counts the canteen's
kitchen for everyone: an F-unit "can cook" exactly when the communal kitchen serves it (take its stoves
out and the kitchenless flats can't). The communal block grows until the canteen seats half the commune.

**Commune norms**: MEALS (the canteen seats half the commune in two sittings, its kitchen cooks, and every
corridor reaches it INDOORS, over the bridge), SERVICES (laundry with a sink, library, gym, nursery with a
wc and a sink, all indoors), ESCAPE (both corridors: two independent ways out). Proven able to fail
(`neg16`): the bridge bricked up (meals and every service out of reach indoors), the canteen kitchen's
stoves out (the 11 kitchenless households can't cook), half the canteen chairs gone, the nursery's toilet
out, the laundry's sinks out, the west stair's corridor doors without panic bars. 200 communes clean.
The kommunalka norms now skip a group with a canteen (it is a commune); a cross-check runs every norm set
on every kind of building: each is judged by its own only.

## Khrushchyovka: the panel block, from a catalogue (`runtime/nkbuild/khrushch.h`, norms `nb_khrushch`)

The Soviet mass housing of 1958 on (the GDR's Plattenbau is its cousin), generated the way it was
DESIGNED: from a catalogue. A 4 m axis grid (a 3 m room plus a 1 m bearing wall: our 1 m cells make the
walls thick, so the flats come out a little larger than the originals). The catalogue holds three FLAT
PLANS, drawn as templates like navkit's workshops (1K: the room doubles as bedroom and living; 2K: the
living room is WALK-THROUGH and the parents sleep in it; 3K: living walk-through to one bedroom, the
other off the hall), each with the COMBINED bathroom (bath, wc and sink in one small room) and a kitchen
the family eats in, plus the typical SECTIONS that pair two plans round a stair (one mirrored). A building
is a row of sections the seed picks; five storeys, no lift; each section its own street door and key.
Partitions inside a flat go where the plan says; the bearing walls stand on the axes.

**Panel norms**: LIFT (more than five storeys needs one: why they stopped at five), SPACE (9 m2 of living
area a person, a kitchen of 5 m2 or more), NO BEDROOM PASSED THROUGH (block each bedroom: the flat's
other rooms still reached from its front door; a walk-through living room is allowed and counted),
PANEL GRID (every full-depth bearing wall on the 4 m axes). The grid's origin is passed in (the cart
gives it only for this kind), so no other building is judged as a panel block. Proven able to fail
(`neg17`): a sixth storey without a lift, a bearing wall off the grid, a bedroom reachable only through
another, a kitchen walled down under 5 m2, a family taking in three. 200 blocks clean. The cart's top
bar now holds seventeen icons; its help text is shorter.

## Microrayon: a courtyard of the micro-district (`runtime/nkbuild/microrayon.h`, norms `nb_microrayon`)

The Soviet planning unit round the panel blocks. A real microrayon is 300-500 m across; the bench's site
(124 x 96 m) holds one courtyard of it, so the school (in the next microrayon over) is left out. Three
KHRUSHCHYOVKA blocks from the catalogue, copied in with `pf_blit`: along the north, along the south street
turned a HALF (pf_blit learnt rot 2: its entrances face the courtyard too, as you came in from the yard),
and turned a QUARTER to close the west; pf_blit's new GROUP OFFSET keeps each block's section keys apart.
In the courtyard: a KINDERGARTEN (a business: the hall where parents hand over the children is public in
its hours, two group rooms with their own toilets and nap mattresses, a kitchen, a fenced play yard
reached only through the groups), a PLAYGROUND with a sandpit in front of each block, and a GASTRONOM on
the street corner, stocked from the courtyard side. The cart draws the 96 m site at 1 px a metre (Z
zooms).

**District norms**, walked over the open ground from every section's street door: KINDERGARTEN within 300
m, GASTRONOM within 500 m, a PLAYGROUND within 60 m; SPACING: from every flat's window, straight out, no
other block within 30 m (twice the height of five storeys). Proven able to fail (`neg18`): a fence
across the whole site (half the entrances cut off; a first fence with a gap only made the walk longer,
96 and 219 m, which the norm rightly accepted), the north block's playground built over (73 m), the
gastronom's door shut to the public, a garage block 12 m in front of the north block's windows. 100
districts clean.

## Factory-kitchen: a fabrika-kukhnya (`runtime/nkbuild/fkitchen.h`, norms `nb_fkitchen`)

The Leningrad and Samara factory-kitchens of 1929-31 cooked for a whole district, so that the women of
the dom-kommuna were freed from the stove. Built as a FACTORY in navkit's own terms (it reuses
`factory.h`'s routing and is judged by `flow.h`): the ground floor is the KITCHEN HALL with three
production LINES side by side, each a raw store at the west wall with a loading door, a belt into a
hopper, a HEARTH with navkit's own bill ("Bake Bread", "Cook Lentils", "Cook Meat": the three hearth
recipes are now mirrored in `NK_RECIPES`), and a belt from its output tile to a finished-food store at the
east wall with a DISPATCH door (the thermos containers went out to the district's canteens). The quern
has no output tile (navkit drops its flour on its own work tile, where no belt can start), so flour
arrives ready milled. A DUMBWAITER beside the finished stores lifts food to the SERVERY; the public
CANTEEN fills the whole upper floor (tables of four, guest toilets, a till at the counter, its own stair
from the street, open 11-20). South of the hall a staff annex: changing room, wc, office, staff room,
a staff street door. `flow.h` now counts a factory-kitchen as the business that runs the lines, and
`access.h` asks it to SELL (not show goods or take deliveries through the shop).

**Kitchen norms**: SERVE, every finished-food store reaches the servery without crossing the public
canteen (the dumbwaiter's job); SEATS, at least 40 at table. The workplace norms (space, toilets,
daylight, two ways out) judge the kitchen hall. Proven able to fail (`neg19`): the dumbwaiter taken out
(serve: "3 of 3 food stores can't reach the servery"), a belt cell missing (the load dumped on the
floor), the bread hearth's bill set to Cook Meat (one hearth never gets its item), all but nine of the
canteen's tables gone (36 seats), the guest toilets taken out. 200 factory-kitchens clean.

**The socialist series**, in the order agreed, is done: kommunalka, dom-kommuna, khrushchyovka,
microrayon, factory-kitchen.

## Office block, after the Groot Handelsgebouw (`runtime/nkbuild/office.h`, norms `nb_office`)

Rotterdam's Groot Handelsgebouw (Maaskant and Van Tijen, opened 1953; built for the wholesalers bombed
out in 1940) was then the largest collective business building in the Netherlands: hundreds of firms
under one roof, lorries driving into the building, galleries round its inner court, the roof meant as
public space. What the generator takes from it, at the bench's scale (72-124 m, 2-6 storeys):

- many FIRMS (`SHOP_FIRM`) under one LANDLORD (`SHOP_OFFICES`): each an OFFICE FLOOR (`RK_BUREAU`, a
  workplace: desks in two rows by the facade windows), a SHOWROOM for the buyers (public in office hours,
  samples on racks or shelves, a shop window onto the gallery) and a STOREROOM;
- two long wings round an INNER COURT, with GALLERIES along the court on every floor (a ring: the end
  cores carry it round); the firms' doors open onto them;
- the LORRIES' YARD: on the ground floor the court is the yard, entered and left through PASSAGES under
  the two end cores (a lorry drives in from one side street and out at the other);
- END CORES: a stair, the shared toilets (on the ground floor, where the passage runs, they move beside
  the goods dock), a GOODS LIFT on the tenants' key;
- the HALL on the station square: street doors, a PORTER'S DESK (proposed `PORTER_DESK`) beside the one
  door through to the lift lobby (two lifts, the main stair); upstairs the lift lobby opens onto the
  gallery, with the landlord's meeting room behind;
- the ROOF a terrace round the court, with the staff CANTEEN pavilion (sized from the desks).

**Office norms** (`nb_office`): PORTER (with the cells beside the porter's desk closed, no visitor gets
upstairs), VISITORS (at noon every showroom is open to a visitor and nothing private is), CLOSED (at 22:00
nothing indoors), STEP-FREE (every upstairs showroom by lift), GOODS (every storeroom reached by trolley
from the yard: no steps, never through the hall, a lobby, a showroom or another firm), LORRIES (a 3 x 3
vehicle through the building, side street to side street), TWO DOORS (an office of 10+ desks has two
doors that each lead out on their own; replaces the workplace ESCAPE norm for firms, whose doors are
locked to the walk of the fleeing), ESCAPE (galleries, lobbies, the hall, the terrace and the canteen:
two exits, no single door on both ways), DAYLIGHT (every desk within 6 m of a glass window of its own
room: the reason for the court), TOILETS (shared, per floor, one per 15 desks, and a sink), CANTEEN (seats
for an eighth of the desks). The workplace norms judge each office floor too: a desk is now one worker's
place, and a group's shared toilets count for its firms.

Proven able to fail (`neg20`): a back door from the yard into the lift lobby (porter, closed), the
passenger lifts out (step-free: 33 showrooms), one goods lift out (passes: the gallery ring reaches the
other) and both out (goods), the east passage bricked up (lorries), offices reached only through their
showroom (two doors), the corner stairs locked from the galleries (escape: the porter's door then lies on
both ways out), the north facade bricked up on a floor (daylight, and the workplace daylight), half a
floor's toilets gone, half the canteen's tables gone, the showrooms kept locked (visitors), the street
doors left unlocked (closed). 200 office blocks clean. The dom-kommuna's norms used to fire on any
shared canteen: they now need households in its group.

## Primary school: a 1990s Dutch basisschool (`runtime/nkbuild/school.h`, norms `nb_school`)

One school (`SHOP_SCHOOL`): the teachers hold its key, the pupils are the public of school hours. A
stream is eight groups: groups 1-2, the infants (kleuters), share two rooms; groups 3-8 have a classroom
each (`RK_CLASSROOM`: tables in two rows, a chair either side, 28 places; an infants' room 24, and the
teacher's desk). One stream builds one storey; two streams build two, with two stairs.

From the schoolyard (north) to the street (south): the yard, fenced, with the infants' own yard fenced
apart and a GATE in the playground fence that opens only 8-9 (fenced in at break); the north row: the
INFANTS' WING (a pair of rooms with their toilets between, each a door onto their yard), a PASSAGE to the
playground door, the CLASSROOMS (windows onto the yard); the HALL, a corridor that widens into the AULA at
the front door; the south row outward from the aula: the TEACHERS' ROOM, the head's OFFICE and the staff
wc on one side, the pupils' TOILETS (as many as the floor's classrooms need) and the caretaker's store on
the other, the infants' MOTOR-PLAY room and a LIBRARY in what is left; east, the GYM (one storey) with two
changing rooms with showers and a door of its own for the evening clubs. Upstairs (two streams): the rest
of the classrooms, then SPARE classrooms (falling rolls in the 1990s), one over the aula, the toilets, a
library. The yard's depth is sized from the classrooms (3 m2 a pupil), the toilets from the classrooms of
the floor: the generator reasons from the norms rather than hoping.

**School norms** (`nb_school`): CLASSES (every group a room, seated at tables, a teacher's desk; 3
classrooms per 2 infants' rooms), SPACE (2 m2 a pupil), DAYLIGHT (every seat within 6 m of a window of its
room), TOILETS (per floor, one per 15 pupils and a sink, from the hall, not through the infants' rooms),
INFANTS (each infants' room reaches a toilet, a sink and its yard without crossing the hall), YARD (3 m2
a pupil in each yard), FENCED (at 10:00, from each yard, no child gets out to the street or into the
other yard except through the building), TEACHERS (a seat at the table per teacher, a staff toilet), GYM
(100 m2+, reached indoors from the hall, two changing rooms with showers), ESCAPE (classrooms, infants'
rooms, the gym, the library and the hall: two exits, no door but their own on both ways), HOURS (at 8:00
every classroom reached from the street, at 22:00 nothing indoors). The microrayon's district norms used
to fire on any playground: they now need a public one (unit 0).

Proven able to fail (`neg21`): a gap in the back fence and the gate left open all day (fenced), the
infants' fence taken down (fenced, and the yards' areas run together), a block of pupils' toilets gone,
the infants' toilets walled off (infants), three tables out of a classroom (classes), four more pupils
squeezed in (space), a classroom's windows bricked up (daylight), two of the teachers' tables gone, the
gym's door from the corridor bricked up (gym), no panic bar but the front door's (escape: the hall has one
way out), the front door left unlocked at night (hours), a shed over half the playground (yard). 200
schools clean, one and two streams.

## GP practice, with a pharmacy next door (`runtime/nkbuild/gp.h`, norms `nb_gp`)

A 1990s Dutch group practice (huisartsenpraktijk) of 2-5 doctors (`SHOP_GP`), and a PHARMACY
(`SHOP_PHARMACY`, judged as a shop: sell, show, deliveries from the alley, its staff). Two ROUTES: the
PATIENTS from the street (the HALL with the intake desk, the WAITING ROOM with its benches, the patients'
corridor, a consulting room when called) and the STAFF from the back alley (the back door, the STAFF
CORRIDOR behind the consulting rooms, a staff passage through to the front for the assistants). Each
doctor has a CONSULTING ROOM (`RK_CONSULT`: the desk, the doctor behind it and the patient across) with a
door from each corridor, and behind it a TREATMENT ROOM (`RK_EXAM`: the couch, proposed `COUCH`, a sink)
entered only through it. The front row: the assistants' room behind the intake desk (a hatch), the
waiting room, the patients' wc, the assistants' own treatment room (blood tests, dressings). The access
check now counts a chair at a desk as seated (the patient across from the doctor), and the café's
guest-toilet rule does not apply to a practice (its own WC norm does).

**Practice norms** (`nb_gp`): COUNTER (the intake desk reached by patients from the street and by the
assistants), WAITING (4 bench places a doctor), PRIVACY (every consulting room reached from the waiting
room through no other consultation; no treatment room reached except through its consulting room),
TREATMENT (each consulting room has its own: couch, sink, one door), STAFF ROUTE (the doctors reach their
consulting rooms' back doors and the staff room from the alley without the patients' parts; the
assistants reach their room without the waiting room or the hall), WC (a patients' toilet and sink off
the waiting room), ESCAPE (the waiting room, the hall, the corridor), HOURS (8-17).

Proven able to fail (`neg22`): a door between two doctors' suites (treatment), a suite entered through
its treatment room (privacy, treatment), the couches out (treatment), two benches gone (waiting), the
staff passage bricked up (staff route), the consulting rooms' back doors bricked up (staff route,
escape), the patients' toilet gone (wc), no intake desk (counter), the back door without a panic bar
(escape), the street door left unlocked (hours). 200 practices clean.

## Hospital: a 1990s general hospital as a slab (`runtime/nkbuild/hospital.h`, norms `nb_hospital`)

One hospital (`SHOP_HOSPITAL`, a business where people sleep). Every floor is the same skeleton: a
BED-WIDE corridor (3 m) with 6 m rooms on both sides, a stair at each end, and the CORE in the middle: the
main stair, two BED LIFTS (2 x 2 lift cells: a bed and its porter) and two visitors' lifts in the lift
lobby, double doors into the wings. The ground floor: the ENTRANCE HALL on the street (reception), the
OUTPATIENT CLINICS in one wing (a waiting room, consulting rooms), the EMERGENCY DEPARTMENT in the other
(its own waiting room off the hall, treatment rooms, the resuscitation room) with the AMBULANCE BAY at its
end. The first floor: a ward, and the OPERATING SUITE, a clean zone (theatres with an operating table,
recovery) entered only through the staff's CHANGING ROOMS or the PATIENT TRANSFER (beds), its stair door an
emergency exit only (a lock nobody holds, with a panic bar). Above: WARDS. A wing is one nursing unit, or
two when it runs past ~40 m: patient rooms (4-bed and single, double doors, a sink), and in the middle
of the unit the NURSES' STATION (a window on the corridor) with the sluice room, a bathroom, toilets and a
pantry; the DAY ROOM sits over the hall. Visitors 14-20, at the wings' double doors.

**Hospital norms** (`nb_hospital`): BEDS (a 2 x 2 bed, no steps, through double doors and the bed lifts,
from the street to every patient room, theatre and the recovery), A LIFT OUT (the same with either bed
lift out of order; two needed), CLEAN (even with the staff's keys, the theatres and the recovery are
reached only through a changing room or the transfer), WARDS (a patient room: 4 beds at most, 8 m2 a bed,
a sink, every bed within 6 m of a window; a ward: a toilet per 6 beds, a bath or shower, a sluice room, a
nurses' station, a pantry), NURSES (every patient room's door within 25 m of a station, along the
corridor), VISITORS (at 15:00 every patient room and nothing staff-only; at 22:00 no patient room),
EMERGENCY (from the ambulance bay every treatment room and a bed lift on the ground floor without the
entrance hall or a stair), ESCAPE (every corridor, lobby, the hall, the waiting and day rooms).

Building it found three holes in the shared escape check (`nb_escape_rooms`): a DOUBLE door counted as
two ways out (blocking a door now blocks its whole doorway); the skipOwn exemption ("a room's own door may
be on both ways", meant for a cell) also excused a corridor whose only way out was its own doorway (now
only a LEAF room is exempt, one whose doors lead to at most one way on, and never a corridor, lobby or
stair); and a ward's patient rooms made it slow (a door into a dead-end room needs no walk: 147 -> 32 ms
on the biggest hospital). Every building's sweeps and sabotage tests still pass and fail as before.

Proven able to fail (`neg23`): one bed lift out (a lift out), both out (beds, a lift out, emergency), a
patient room with a single door (beds), the theatres' stair door on the staff's key (clean zone), a
floor's nurses' stations cleared out, a floor's toilets gone, the patient rooms' sinks out, a floor's
windows bricked up (wards), the wards and the front door open till midnight, the sluice rooms left
unlocked (visitors), the ambulance door and its stair's door bricked up (emergency), the end stairs walled
off from the wards (escape). 200 hospitals clean.

## Park: a Dutch city park (`runtime/nkbuild/park.h`, norms `nb_park`)

Shown in the land cart since 2026-11-24 ([nk-land.md](nk-land.md)); the generator and its norms are unchanged.

Not a building: open ground the city (`SHOP_PARK`) owns, its rooms LAWN, PATH and POND (open air). An
iron FENCE with a hedge (navkit's bush cells) inside it; GATES open 7-23 on the group key: the main
gate on the street is 3 m (the park's van), two or three more on the other sides; a gravel RING path round
the inside (corners rounded off); a CENTRAL path from the main gate through the park that crosses the
POND (navkit water: a shallow, reedy edge, the deep middle) on a FOOTBRIDGE of planks with railings either
side; LAWNS with TREES (navkit's own tree cells: a trunk and its crown); BENCHES on the lawn beside the
paths, inside the ring; a fenced PLAYGROUND (sand, benches for the parents); and a TEA HOUSE: the street
row's own CAFE, built on a one-lot row and copied in whole with `pf_blit` (its keeper's flat above it),
its alley and pavement turned into park paths, so it keeps every cafe check (deliveries, guest toilets,
the kitchen, the terrace). The generator reasons from the norms: deep water stops 20 m short of the
playground, a tree is planted behind each bench first, and wherever a stretch of path is still more than
25 m from a bench, a bench goes beside it. The delivery walk now lets goods along a public open-air goods
route (a park path, `rk_goods`), never across a terrace or a shop floor.

**Park norms** (`nb_park`): GATES (3 or more on 2 sides or more), CLOSED (at 23:00 nobody gets in),
PATHS (from the main gate on the paths alone, a pram or a wheelchair: every other gate, every bench, the
playground's gate, the tea house's door), BENCHES (nowhere on the paths more than 25 m from a bench),
WATER (no path along deep water without a railing), PLAYGROUND (fenced all round, a bench, 20 m from deep
water), SHADE (half the benches within 4 m of a tree), TOILETS (a public toilet with a sink at noon), VAN
(3 x 3 from the main gate to the tea house on the paths).

Proven able to fail (`neg24`): a gap in the fence and the gates open all night (closed), the side gates
fenced over (gates), every other bench gone (benches), the footbridge's railings gone (water), a gap in
the playground's fence and a deep ditch 6 m from it (playground), every tree cut down (shade), the tea
house's toilets out (toilets), bins narrowing the main path (van), the main path fenced across (paths,
van). 200 parks clean.

## Night shop (`runtime/nkbuild/nightshop.h`, norms `nb_nightshop`)

A Dutch avondwinkel (an off-licence): a narrow shop house (8-11 m), the shop open 16:00-01:00 when the
supermarkets are shut, the shopkeeper's family living on the two floors above (`SHOP_NIGHTSHOP`, a
household that runs a shop, like the street row's). Back to front: the STOCKROOM (the back door for the
crates, the stair up to the flat walled off at its side); behind the counter the SPIRITS AND TOBACCO
(proposed `SPIRITS_CABINET`); the COUNTER, a line of counters with tills wall to wall and a flap the
shopkeeper lifts; the customers' side with open FRIDGES of beer and SHELVES of crisps and sweets; the shop
window and the door. Upstairs: kitchen and living room, then bathroom and bedroom.

**Night shop norms** (`nb_nightshop`): HOURS (open at 23:00 and at midnight, shut at 10:00: the evening
licence), SPIRITS (at 23:00 no customer reaches a spirits cabinet, the shopkeeper reaches every one),
SIGHT (a clear line from a till to the street door), COLD (beer in an open fridge customers reach).
Proven able to fail (`neg25`): open from the morning, shut at 22:00 (hours), the flap left open, one
cabinet out on the shop floor (spirits), shelves across the shop (sight), no fridges (cold). 200 clean.

## Restaurant, plain or luxe (`runtime/nkbuild/restaurant.h`, norms `nb_restaurant`)

One generator, two modes (and two icons): `SHOP_RESTAURANT`, a horeca business. Back to front: the
back-of-house STRIP (the COLD STORE, `RK_COLD`; the DRY STORE with the back door for deliveries; luxe: the
WINE room; the staff's CHANGING ROOM with its own door, lockers and the staff table; the staff wc), the
KITCHEN (the cooking line as an island, stoves by the covers, the dish wash, fridges, the PASS beside the
service door, which sits near the middle so no table is far), the DINING ROOM (the bar along one wall, the
waiters coming out behind it; guest toilets in a corner, a third when there are more than 50 seats; tables
on a grid), an emergency door to the side passage. The plain one has a TERRACE on the pavement (most
seeds); the LUXE one an ENTRANCE with the maitre d's desk and a CLOAKROOM (`RK_CLOAK`), twos and fours set
wide apart, a bigger kitchen, and a SERVICE LOBBY whose doors turn a corner (a sideboard in it) so the
kitchen is never in view.

**Restaurant norms** (`nb_restaurant`): COVERS (16 or more at tables), SPACE (gross dining floor per
cover: 1.2 m2, luxe 1.8), KITCHEN (30% of the dining room's floor, luxe 40%), WAITERS (every table within
30 m of the kitchen's service door, never through the toilets), ESCAPE (the dining room: two ways out);
luxe only (a restaurant with a cloakroom): CLOAK (the cloakroom off the entrance the street door opens
into) and SCREENED (no guest's chair has a line of sight into the kitchen, even through open doors).
Proven able to fail (`neg26`): half the kitchen taken for storage (kitchen), the emergency door bricked up
(escape), the service door bricked up (waiters), six tables gone (covers), the cloakroom opening off the
dining room (cloakroom), a door straight from the kitchen (screened), the dining floor packed with
tables (space, at 1.7 m2 a cover). 200 restaurants clean, both modes.

## Brownstones: a New York row (`runtime/nkbuild/brownstone.h`, norms `nb_brownstone`)

A row of 3-6 rowhouses of the 1870s-90s, faced in brown sandstone (navkit's `SANDSTONE`), each on an 8 m
lot, four storeys: the GARDEN LEVEL (the ground floor here; entered from the areaway under the stoop),
the PARLOR FLOOR up the STOOP (`RK_STOOP`: a ramp from the sidewalk to a landing at the front door), two
bedroom floors. Inside, along one party wall, the stair HALL the full depth with a bathroom behind the
stair on every floor; beside it a FRONT and a REAR room joined by a wide door (the double parlor). Behind:
the YARD, fenced, a gate at the back. The seed makes each house SINGLE (one family), CONVERTED (a garden
apartment, the owners' triplex above it, the stair from the garden level closed off) or FLATS (one a
floor off a common stair hall, the stoop door on the house's key). A house of more than one household gets
a FIRE ESCAPE (`RK_FIREESC`): an iron balcony off every upper household's rear room (a door with a panic
latch), ladders down into the yard, which is then the house's common yard.

The escape check learnt one thing for it: upstairs, a door onto a stoop is a way out (the stoop runs down
to the street), and exits are now counted on every level (only that door qualifies above the ground).

**Brownstone norms** (`nb_brownstone`): STOOPS (every stoop reached from the sidewalk, a door at its top,
the garden level's door under it), EGRESS (in a house of more than one household, every household's rooms
above the garden level reach two ways out in a fire, the stair and the fire escape, no door on both),
DAYLIGHT (a window in every bedroom and living room). Proven able to fail (`neg27`): the flats' fire
escape doors bricked up, the ladders taken off (egress), a stoop torn down (stoops), the garden door
bricked up (stoops), a floor's front windows bricked up (daylight). 200 rows clean.

## Villa (`runtime/nkbuild/villa.h`, norms `nb_villa`)

A detached family house (a Dutch 1930s villa in brick, or a modern one in concrete and glass with the
kitchen open to the dining room) on its own lot (40-64 x 48-72 m). A FENCE all round with a hedge inside;
the FRONT GARDEN behind a gate any caller may open; the gravel DRIVE behind its own gate up to the GARAGE
(`RK_GARAGE`) beside the house; locked side gates into the BACK GARDEN with the TERRACE off the living room
(french doors) and the park's trees. Ground floor: the HALL with the stair and the front door, a STUDY
(`RK_STUDY`), the KITCHEN at the front with a door into the garage, the LIVING and DINING rooms at the
back. Upstairs: the landing, the MASTER BEDROOM with its EN-SUITE (its only door into the bedroom), two
more bedrooms, the family bathroom. The household check now counts a family's own dining room and terrace
(work-kind rooms are skipped only when they belong to a business or to nobody).

**Villa norms** (`nb_villa`): DRIVE (a car, 3 x 3, from the street through the drive's gate to stand in
the garage), TERRACE (the living room opens onto a terrace with seats at a table), PRIVATE (a stranger
never reaches the back garden or the terrace), DOORBELL (a caller reaches the front door), EN-SUITE (the
master bedroom's own bathroom: a toilet, a basin, no other door), GROCERIES (from the garage to the kitchen
without crossing the living or the dining room). Proven able to fail (`neg28`): the garage door narrowed
by a pier (drive), the french doors bricked up (terrace), a side gate left unlocked (private), the front
gate locked (doorbell), the en-suite given a door to the landing (en-suite), the kitchen only through the
dining room (groceries). 200 villas clean, both styles.

## Police station (`runtime/nkbuild/police.h`, norms `nb_police`)

A 1990s Dutch politiebureau, two storeys, the first of the city's underside. Its plan keeps three people
apart: the PUBLIC (a victim reporting a burglary, someone asking the way), the ARRESTED (brought in by van,
booked, held, questioned) and the STAFF who move between them. Back (the alley) to front (the street):
the CUSTODY BLOCK: the GARAGE (`RK_GARAGE`, the van drives in and the gate shuts: the sally port), 6 or 7
CELLS along the back wall (9 m2, a plank bed, a steel toilet, no window), the CELL CORRIDOR
(`RK_CELLBLOCK`), the CUSTODY DESK (`RK_CUSTODY`: the garage's inner door, the cell corridor's and the
staff's all open into it), two INTERVIEW ROOMS (`RK_INTERVIEW`) either side of the OBSERVATION ROOM
(`RK_OBSERVATION`: one-way glass into each, an observer's post behind it), the forensic doctor's room, the walled
AIRING YARD open to the sky; the STAFF CORRIDOR with a side door; the CHANGING ROOM with the WEAPONS ROOM
(`RK_ARMOURY`) behind it, the staff wc, a staff passage with the main stair, the FRONT OFFICE behind the
counter window, a second stair; the REPORT ROOMS (`RK_REPORT`: a door from the hall for the victim, one
from the staff passage for the officer) and the HALL with the front desk, benches and a public wc.
Upstairs: the team room (the briefing), the detectives, the canteen, the archive, the chief, a wc. The
cell and custody doors are staff-release (opened centrally in a fire, as in the prison); the desk is open
8-22, or day and night at a district's main station.

**Police norms** (`nb_police`): DESK (by day a stranger reaches the front desk and every report room, and
nothing that isn't public), REPORT (the victim comes in from the hall through the report room's own door,
nobody walks through it, and an officer reaches it from the staff side without crossing the hall), BACK
WAY (the van drives from the street into a closed garage through no other room, and from the van the
arrested reach the custody desk and every cell without leaving the garage, desk, corridor and cells),
UNSEEN (no glass between that way and the street or a public room), CELLS (9 m2, a bed, a toilet, the door
within 30 m of the custody desk: the rounds; our rule), CUSTODY (with the custody desk shut, a key-holder
from the cells reaches nothing beyond the block: every way in or out passes the desk), INTERVIEWS (two or
more, reached from the cells inside the block), AIRING (an airing yard open to the sky, reached the same
way), ESCAPE (two ways from every cell to the open air in a fire, no door but its own on both), ARMS (the
weapons room has no window and opens only onto the changing room: you arm where you change), OBSERVED (every
interview room has one-way glass from an observation room with an observer's post, and no plain window to
it: the detectives watch, the suspect sees a mirror; the night map marks both rooms seen end to end). The staff are
judged by the workplace norms; a cell's plank bed no longer counts as "people sleep at the workplace".

The generator reasons from the norms: an eighth cell would put the far cell door past the rounds' 30 m,
so the row stops at seven, and the doctor's room fits only beside seven cells; the
big upstairs offices got a second door each when the workplace escape check asked for it. Proven able to
fail (`neg30`), each alone: the staff door behind the front desk left unlocked (desk), a report room
without the officer's door (report), the garage gate bricked up (back way), a garage window onto the
alley (unseen), a cell without its toilet (cells), an interview room with a door to the staff corridor
(custody), one interview room walled off (interviews), plain glass into one interview room instead of
one-way, and nobody behind the glass (observed), the airing yard roofed over (airing), the airing
yard's door not released in a fire (escape: both ways out then pass the custody desk's door), a window in
the weapons room and a second weapons-room door into the staff wc (arms). 200 stations clean.

At night (the second reading): a day-and-night station is half watched (46-49%: the lit hall sees the
street) and its hall is 13 dry sleeping spots, every one of them in view; that is real, the 24-hour desk
is where people with nowhere to go end up. An 8-22 station drops to 25-29%: the custody desk is staffed
all night but has no window, so the station watches nothing round the back.

## Bar, club and coffeeshop: the city at night (`runtime/nkbuild/nightlife.h`, norms `nb_bar`, `nb_coffeeshop`)

Three places that open when the shops shut, on one skeleton: a shop house on the street with the alley
behind. The BACK BAND holds the stockroom (the back door, and the staff's corner: a wc, a tap, a table), the
guest toilets and, at a bar, a fire-exit corridor and the SMOKING ROOM (`RK_SMOKING`). The main room comes
next: the BAR ROOM (`RK_BAR`), a club's DANCE FLOOR (`RK_DANCE`) or the coffeeshop's LOUNGE (`RK_LOUNGE`).
A counter runs along one wall: a new proposed `BAR_COUNTER` that blocks (navkit's counter is a walkable work
tile, so guests could walk behind it), with a till at its end where you order, the taps behind it, and a
flap the staff lift. At the front is the VESTIBULE: two doors in series and the doorman's desk. A bar and a
coffeeshop have NEIGHBOURS: two flats above with their own street door and stair in the front corner, so
the overlast has someone to land on. A CLUB (22-28 m) is a wide hall with no one above: a cloakroom off the
vestibule (and a second way out through it), a `DJ_BOOTH`, more toilets.

**Bar norms** (`nb_bar`): DOOR (at 23:00 the bar is open and every way in passes the doorman: a door
policy), SOUND LOCK (two doors in series between the bar room and the street, so the music stays in when
the door opens; Dutch nightlife licences ask it where people live), SMOKING (a smoking room that serves
nothing and that nobody passes through), TOILETS (one per 100 guests, at least two; guests 1 a m2 of bar
room, 1.5 a m2 of dance floor: our rule, and the generator sizes the toilet block from it), TAPS (the
bartender reaches the taps from the stock without crossing a guest room, and no guest reaches them),
ESCAPE (two ways out of the bar room), CLOAKROOM (a club's, off the vestibule).

**Coffeeshop norms** (`nb_coffeeshop`): the AHOJ-G criteria a Dutch coffeeshop is tolerated under (1996:
no Advertising, no Hard drugs, no Overlast, no Jeugd, no Grote hoeveelheden), as far as a plan shows them.
ID AT THE DOOR (every way into the lounge passes the ID check: the J), 500 G (never more in the house, each
`SAFE` holding 100 g, and no customer reaches a safe: the G), NO ALCOHOL, COUNTER (the counter reached, the
stockroom not), INSIDE (8 seats at tables or more and no terrace: smoked inside, not in the street: the O),
HOURS (open at 20:00, shut at 03:00 and 08:00). Nothing goes on show, so the shop checks ask no display (the
A). The back door is where the policy contradicts itself: selling is tolerated, buying in is not, so the
stock comes in at the back. The panel says whether a lit window sees that door at night. With neighbours
above it always does, in all 20 seeds we tried: their kitchen and bedroom windows face the alley. A club's
back door, with no one above, is never seen.

Proven able to fail (`neg32`), each alone unless said: the fire exit propped open from the alley (door), the
wall between the vestibule and the bar taken out (sound lock), a beer tap in the smoking room (smoking, and
taps: a guest can reach it), a guest toilet out of order (toilets), the flap at the counter's end left
unlocked (taps), the fire exit bricked up (escape), the club's cloakroom shut off (cloakroom); a door from
the neighbours' stair into the lounge with their street door on the latch (ID, and hours: that door never
shuts), three more safes (500 g: 600 g in the house), a beer tap behind the counter (no alcohol), the fire
door into the stockroom left unlocked (counter, and 500 g: the safe in reach), six chairs taken out
(inside), open till 04:00 (hours). 200 bars, 200 clubs and 200 coffeeshops clean.

At night: a bar is 88% watched (its own lit room and its windows), a club 75%, a coffeeshop 81% (open till
23:00 or 01:00). The open bar room counts as about 21 dry places to sleep, all in view, the way a 24-hour
police desk does.

## Public space: the small public things (`runtime/nkbuild/public.h`, norms `nb_public`)

Not a building: the bits a city leaves between its buildings, the ones a rough sleeper reads as shelter and
a robber as cover. One street, north to south: a ROW OF HOUSES (the street row, copied in: its living rooms
face the road, the eyes on the street), the road, the PAVEMENT with a BUS SHELTER (`BUS_STOP_SIGN`, a glass
roof, a bench), then three pockets: a PLANTSOEN (lawn, trees, bosjes and hedges, a path from the pavement to
the tunnel), a PARKING lot (`RK_PARKING`, parked cars) with a row of LOCK-UP GARAGES at its back and the
ALLEY behind them, and a SHOP PARADE with doorway recesses (portiekjes), shut at night; then the RAILWAY DIKE
with a TUNNELTJE through it (`RK_UNDERPASS`, the railway's floor its roof) and the path beyond.

**Three designs of the same street** (M in the cart; the seed keeps the plan):
- AS BUILT (a 1970s street): an advertising panel for the shelter's back wall, a hedge along the pavement and
  bushes up to the path, a hollow clump under a tree, a hedge round the parking, a narrow dogleg tunnel with
  a niche and no light, doorway recesses 3 m deep, the garages' alley open, two lamps.
- SAFE DESIGN: the Dutch police's rules for public space (the Politiekeurmerk and the guidance that grew from
  it, "Veilig Ontwerp en Beheer"): glass all round, planting kept 2 m back from the paths, a see-through
  fence, a wide straight lit tunnel, flush doorways, the alleys gated; and a lamp wherever a way is still
  dark (the generator computes what its lamps light and adds one until every way is lit).
- HOSTILE: safe, and then the measures aimed at the people who sleep there: benches with armrests
  (`BENCH_ARMRESTS`: seats, no bed), night grilles across the doorway recesses.

**Public-space norms** (`nb_public`): BUS STOP (a roof, a seat, glass walls: who waits is seen), TUNNEL (from
each end you see out of the other, 3 m wide, lit end to end), RECESSES (no doorway recess open at night),
PLANTING (no shrub or hedge right beside a path), LIGHT (every way open at night lit), PARKING (no hedge
round it, some window overlooks it), HIDING (no hiding place on or beside a way). As built breaks all seven
on purpose; the safe and hostile designs pass all seven (200 streets each).

**The night, piece by piece** (sleeping spots / hiding places, the average over 20 seeds):

| | bus shelter | plantsoen | parking | garage alley | doorways | tunnel |
|---|---|---|---|---|---|---|
| as built | 4 / 0 | 7 / 40 | 0 / 37 | 0 / 23 | 5 / 3.6 | 2 / 2 |
| safe design | 4 / 0 | 0 / 18 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |
| hostile | 2 / 0 | 0 / 18 | 0 / 0 | 0 / 0 | 0 / 0 | 0 / 0 |

What it says: safe design takes away the hiding places along the ways (what's left is on the lawns behind
the bushes, away from any path) and most of the shelter with them. The doorways, the hollow clump and the
tunnel's dry floor go. What remains is the bus shelter, in view of the houses and under a lamp. Hostile
design then goes after that too: the armrests take away the bench, and what's left is the two dry corners of
the shelter's floor. Hiding places, that design removes for everyone; shelter it removes only from the
people who have nowhere else.

The second reading grew two rules for this (`dark.h`): street lamps light 5 m round them (LIT; walls,
hedges and trunks cast shadow) and a lit cell is no hiding place; and outdoors a plain bench under a roof
is a bed (the one with armrests isn't). No earlier building has lamps or a roofed outdoor bench, so their
night readings are unchanged. Proven able to fail (`neg33`, on the safe design unless said): an advertising
panel for the shelter's back wall (bus stop), the tunnel narrowed to 2 m (tunnel, and light: the new walls
shade a corner), the tunnel's lamps out (tunnel, light), the night grilles taken out of the hostile
recesses (recesses), a shrub planted beside the path (planting), the pavement's lamps out (light), a hedge
inside the parking fence (parking), a kiosk beside the path with the path's lamps out (hiding, and light).

## Casino: the eye in the sky (`runtime/nkbuild/casino.h`, norms `nb_casino`)

A 1990s Holland Casino, and with it a new rule for the second reading: ONE-WAY GLASS (`ONE_WAY_GLASS`, a
proposed material). Back to front: the back of house (the security control room, the staff stair up to the
catwalk, the staff room and wc, the COUNT ROOM, the CAGE with its hatch onto the floor, the bar's stock, a
staff corridor with the back door where the cash van stops), the GAMING FLOOR (`RK_GAMING`: gaming tables in
rows, banks of slot machines along the wall and sometimes an island, the bar along one side, a fire exit in
the side wall; no window anywhere, nothing that tells the time), and the FOYER with the reception (ID: in the
Netherlands everyone registers, no one under 18), the cloakroom, the guest toilets off the floor. Above the
floor a false ceiling (solid), and through it the CATWALK: a spine along the back and strips out over the
floor every 9 m, floored with one-way glass, with an `OBSERVER_POST` on the spine. Guests never reach it.

**One-way glass** (`dark.h`): a window or a floor panel of one-way glass watches from its dark side, when the
room behind it has an observer's post (or a staffed desk), and blocks every view from the bright side: there
it is a mirror. A floor panel sees the storey below, 4 m round. What it sees is WATCHED, and EYE too: seen,
without seeing who sees you. The police station's observation room uses it too (one-way windows into its
two interview rooms). Nothing else uses it, so the other night readings are unchanged.

**Casino norms** (`nb_casino`): EYE (every gaming table and slot machine watched through one-way glass; the
generator spaces the catwalk strips so a panel's 4 m reaches every one), UNSEEN (no guest reaches the
catwalk, the control room or the count room, and no ordinary window joins a guest room to them), ID (every
way onto the floor passes the reception), CAGE (guests reach its hatch, never the cage or the count room),
MONEY (from the count room the cash reaches the back door without crossing a guest room), NO DAYLIGHT (no
window from the floor to the open air: the casino's own rule, the workplace norms' turned round), ESCAPE
(two ways out of the floor). 200 casinos clean.

Proven able to fail (`neg34`), each alone: nobody on the catwalk (eye: 0 m2 seen), one strip floored with
plain glass instead of one-way (eye: the 3 tables and machines under it drop out: only one-way glass is the
eye), the dealers' door and the control room's left unlocked (unseen), the fire exit unlocked as a side
entrance (ID), a door in the cage's hatch left open (cage), the back door bricked up (money: the cash could
only go across the floor), a window in the floor's side wall (no daylight), the fire exit bricked up
(escape). At night the floor is open and watched end to end, two thirds of it by the eye.

## Vacancy: any building, aged (`runtime/nkbuild/squat.h`, `nb_vacate`, norms `nb_squat`)

Not a generator but a transform: V in the cart ages whatever is on show, in five stages.
- IN USE: as generated.
- VACANT (leegstand): everyone gone, the loose furniture and the cars out (the fittings stay: toilets, sinks,
  baths, taps, the stoves, counters, shelves and desks, with nobody behind them; a counter can be what
  splits a room from the next), the shops shut, nothing indoors open to anyone, the ground floor's outer
  windows boarded (a new proposed material, `BOARDS`).
- BROKEN INTO: the burglar reads the night. Of the outer doors a stranger can reach at 23:00 he forces the
  one nobody watches and no lamp lights, round the back. The doors inside are kicked open (only doors with
  rooms on both sides: a gate between two gardens stays shut), and two boards come off at the back.
- SQUATTED (kraak): squatters move into a room with a window behind the forced door, on any storey, and put
  their own lock on that door. They live in that room (its boards off: a lit window again) and bring what
  made a squat a home in Dutch law from 1971 (the Hoge Raad) until squatting became a crime in 2010: a bed,
  a table and a chair. With the gas cut off there's a camp stove too.
- ANTI-KRAAK (the owner's answer, leegstandbeheer): a guardian lives in one room by the entrance, with a
  mattress, a table, a chair and an unboarded window; the building stays locked.

**Squat norms** (`nb_squat`): BED, TABLE, CHAIR in the room they live in, OWN LOCK on the door they came in by,
WAY IN (they reach their room from the street with their key). Every squat holds over 20 seeds of every
building kind. The castle and the park never get squatted: the moat and the park's night gates keep the
burglar off every door. No stage of any building gives the room detector a bug.

**What it says** (seed 1; % of the night ground watched, sleeping spots, hiding places):

| | in use | vacant | broken into | squatted | anti-kraak |
|---|---|---|---|---|---|
| galerijflat | 61%, 0, 0 | 0%, 0, 0 | 0%, 244, 253 | 0%, 0, 0 | 23%, 0, 0 |
| portiekflat | 93%, 0, 0 | 0%, 0, 12 | 0%, 305, 364 | 17%, 0, 10 | 17%, 0, 11 |
| office block | 8%, 4, 4 | 0%, 4, 4 | 0%, 15, 15 | 3%, 4, 4 | 9%, 4, 4 |
| villa | 48%, 0, 21 | 0%, 0, 22 | 0%, 41, 68 | 48%, 0, 21 | 48%, 0, 21 |
| brownstones | 89%, 0, 0 | 0%, 0, 4 | 0%, 12, 20 | 41%, 0, 4 | 41%, 0, 4 |
| street row | 59%, 0, 0 | 0%, 0, 0 | 0%, 50, 58 | 40%, 0, 0 | 40%, 0, 0 |
| primary school | 0%, 0, 0 | 0%, 0, 0 | 0%, 72, 85 | 2%, 0, 0 | 20%, 0, 0 |

Vacancy takes every eye off the street at once, though the doors still hold. One forced door then turns the
building into the biggest unwatched shelter in the catalogue (a portiekflat: 305 dry places to sleep, 364
to hide). The squatters lock it up again, and their one lit window gives the street back some of its eyes.
The anti-kraak guardian does the same from the owner's side; the numbers barely differ, only who holds the
key. A squatted galerijflat watches nothing: the room the squatters reach is in the plinth, and its window
looks onto the dark side.

## The second reading: every building at night (`runtime/nkbuild/dark.h`, `nb_dark`)

The first reading plans for the people a building is for. The second reads the same prefab at 23:00 for
the people it doesn't plan for: the homeless looking for somewhere to sleep, the offender looking for
somewhere to wait, the resident walking home. It follows the Dutch police's safe-housing label of 1996
(Politiekeurmerk Veilig Wonen): eyes on the street, no hiding places, entrances shut at night, a short and
watched way home. It describes; it never fails a build (the sweeps don't count it). In the cart: TAB to
"night", and two lines in the verdict panel.

- **NIGHT**: what a stranger reaches at 23:00: the street and the open ground, every common part left
  unlocked, anything still open (a night shop, a shelter, a hospital's hall).
- **WATCHED**: a cell some lit window looks at: a home's living room, kitchen or dining room, a room still
  open to the public (it also watches its own floor), a staffed desk's room. The view starts just outside
  the glass, runs outward up to 15 m, and stops at walls, hedges and trunks (glass and railings let it
  through); a window upstairs sees the ground below but never under a roof (a gallery, a porch, an
  underpass, the pilotis).
- **EYE**: watched through one-way glass, a window or a floor panel with an observer behind it (the casino):
  seen, without seeing who sees you; one-way glass blocks every view from its bright side.
- **LIT**: a cell a street lamp lights (5 m round it; walls, hedges and trunks cast shadow).
- **HIDE**: a night cell nobody watches and no lamp lights, boxed in on two sides or more (a corner, a niche, an alley).
- **SLEEP**: a night cell under a roof, out of the wind on two sides, dry, not a stair: a rough sleeper's
  spot; counted again when nobody watches it. Outdoors a plain bench under a roof is one too (a bus
  shelter's); a bench with armrests isn't.
- **ROUTE**: each household's way home: the shortest walk at 23:00 from the street to its first private
  room, with its own keys. Its blind metres count only what a stranger could stand on (behind a locked
  entrance nobody waits); the door that matters is the first one a stranger can't pass (keys out, back to
  the street), overlooked if the spot in front of it is watched.

**The safe-housing reading**, where people live: ENTRANCE (no common part open to strangers at night),
FRONT DOORS (every household's first locked door overlooked), WAY HOME (none with more than 15 m unwatched),
HIDING (no hiding spot beside a way home).

What it says about what we built, and why that is right: the galerijflat's and the portiekflat's
entrances are not overlooked (the galerij's sits under the gallery in a plinth of storage boxes, the
portiek's in a porch whose side walls hide it: both are the typologies' known faults, the ones the label
was written against); the Unite's are under the pilotis; the khrushchyovka, the microrayon, the brownstones
and the villa pass. The business districts are dark at night (the office block 4% watched: Jane Jacobs's
point). Leave a galerij's street doors unlocked and it turns into 177 sleeping spots and 173 hiding places,
its ways home 34 m in the dark. Proven to respond (`neg29`): those unlocked doors, a brownstone row's lower
front windows bricked up (front doors, hiding), hedges along a villa's front path (hiding beside the way
home), a villa without windows on the street side (front doors).

**Next, the city's underside** (places the second reading wants to read; proposed, in this order): a
~~POLICE STATION~~ (built, above), a ~~COFFEESHOP~~ (built, above), a
~~DERELICT / SQUAT mode~~ (vacancy, built above: V), a DAY
CENTRE for the homeless (the shelter closes at 9:00: showers, lockers, a laundry, a postal address). After
those: a drug house (a mode for a flat), lock-up garages and a chop shop, ~~a nightclub with a door policy~~ (the club, above),
a gambling hall, window brothels (as a regulated workplace whose norms can be broken), a bank branch, a
petrol station with a night window, a courthouse (defendants, public, witnesses and judges on routes that
never meet), a women's shelter (a secret address, controlled entry, a way out the back), a locked
psychiatric ward, an underpass and a multi-storey car park.

## The bench, and the land

The bench (the map and its views, the top bar, the hover line, the verdict panel, the legend, the scores, the
seed sweep's failure test) now lives in `runtime/nkbuild/bench.h`, shared with a second cart for the
countryside: [nk-land.md](nk-land.md) (first kind: a stolp farm). The move was pure (520 frames of a walk
through every kind byte-identical). Two things the land brought back to every building: navkit's water walk
rule (deep water, 4 or more, stops a walker: the castle's moat now keeps a stranger off at night, 1344 ->
498 m2 of night ground) and navkit's farm cells and crops in the prefab (`NbCell.farm`).

## Variation (the seed decides the building, not just the furniture)

Until the castle, the seed mostly moved doors and furniture; the shelter, the prison and the station
ignored it entirely. Now that every building has checks that can fail and a 40-seed sweep, the seed
can make **structural** choices: the checks say which variants break. A generator draws a short
**genome** from the seed and says what it chose (`nb_genome` in `nav.h`, `NB_GEN(...)`; the cart shows it
in a strip across the top of the map). `nb_pick(rng, n)` is a structural choice: with `nb_vary = 0` it
returns 0, the **reference layout**, which the sabotage tests use (they poke known coordinates); the
sweeps run with variation on, 200 seeds a building. `gal_mirror_x` now also mirrors opening hours,
belts and workshops, so any generator can mirror.

What the seed decides, per building:

| Building | Variation |
|---|---|
| castle | moat width, range depth, the gate's place, the great tower's corner, which wall each range stands against and its rooms' order, the keep's and the well's place |
| station | the hall's width (25-31 m) and where it stands along the line, how far the platforms run, the ticket office's side (mirror), 1-3 street doors, bench spacing |
| night shelter | mirror (kitchen side, which wing is the men's), the intake desk's place on its line, the washrooms by the escape stairs or by the landing, 1-3 front dormitories a wing |
| prison | mirror (the visitors' side, which wing is the men's), yard width (7-10 m), day-room width (5-8 m), cells 3 or 4 m wide (so the cell count changes) |
| shopping mall | mirror (the anchor at either end), the anchor's width, where the escalators and the lift stand along the arcade, 2 or 3 entrances, the tenants' target width (7-11 m, so their number); a big mall (104 m+) may get a second anchor: a one-storey supermarket at the far end, open 08-20, tenants above it (the HOURS norm lets food trade after 19:00: stalls and a supermarket) |
| supermarket | (the lot's mirror as before) up to 4-8 checkouts, aisles 2 or 3 m (so the gondola count), produce by the entrance or on the far wall, a bottle machine or not, the order of the small back rooms |
| galerijflat | (the flat mix as before) a second, stair-only escape stair at the far end of a long block, the gallery 2 or 3 m deep; a **shop plinth** (winkelplint) on long blocks: the boxes and the bike shed keep the first part of the ground floor, shops take the rest (grocer, greengrocer, drugstore, bookshop, shoe shop: a stockroom with a staff wc and table, a back door for deliveries, a shop front on the street, 09-18). The shopkeepers hold their own group key, not the flats': a door from a shop into the box corridor is caught as a group leak |
| street row | stairs mirrored in pairs or all on one side, gardens 4-6 m, houses 6-8 m wide, some houses a storey taller (a switchback stair) |
| portiekflat | the two flats of a landing may differ (a one-bed beside a three-bed) |
| factory | the line's row in the hall, the gap between workshops (when the lot allows), the order of the office annex's rooms. No mirror: navkit's workshop templates have one orientation, so a mirrored line would put the belts on the wrong tiles |
| garment atelier | mirror (the side alley on either side) |
| camping | pitches 8-10 m wide, the main road left / central / right, mirror (the reception on either side) |
| factory-kitchen | the three lines' order north to south, how far into the hall the hearths stand (0, 2 or 4 m) |
| villa | 1930s or modern, mirrored (the garage on either side), the house's place on the lot, where the trees stand |
| bar, club | mirrored (the counter on either side), the street door's place, the club's DJ at the front or on the side wall; the width sizes the toilet block |
| coffeeshop | mirrored, the street door's place, 300-500 g in the safe, open 10-23 or 12-01 |
| casino | mirrored (the cage and the bar on either side), the table rows 5 or 6 m apart, an island of slot machines or not, the width (so the number of catwalk strips) |
| public space | the design (as built, safe, hostile: M), where the tunnel goes through the dike (so the path), how full the parking is, where the bus stops, 2 or 3 shops in the parade |
| koepel prison | three or four storeys, the dome 40-48 m across (the lot), so the cells a ring; mirrored (the visitors' side) |
| police station | mirrored (the garage on either side), 6 or 7 cells (so the interview rooms and the doctor change), the desk open 8-22 or day and night, the front door's place along the hall |
| brownstones | each house single, converted or flats; each house's hall (and stair) on the left or the right |
| restaurant | mirrored (the bar and the toilets on either side), a terrace (plain, most seeds), the tables' grid offset |
| night shop | mirrored (the stair and the counter's flap on either side), the street door's place, a gondola down the middle (wide shops) |
| park | the tea house east or west of the central path (the playground opposite), which sides have a gate and where, the pond's size and place, how densely the trees stand |
| hospital | mirrored (the emergency and the operating suite at either end), the core off centre, the wards' room mix (4-bed and single rooms, 4-bed rooms with singles between, 4-bed rooms only) |
| GP practice | mirrored (the pharmacy at either end), each treatment room left or right of its consulting room, the patients' wc and treatment room by the hall or at the far end |
| primary school | the yard's depth (+0/2/4 m over what the pupils need), the aula off centre, the staff on the aula's west or east side, the playground gate at the side or the back |
| office block | the court's depth (10-14 m), the firms' width (8-12 m, so their number), the hall off centre, which side of it the canteen stands, each firm's storeroom left or right of its showroom |

Found by the wider sweeps: a family's table could fail to fit in a tight galerij living room (the
random tries missed; an exhaustive pass now follows them), and a real hole in the reach check: a flat
counted as reachable by stairs if ANY of its rooms was, so a flat cut off upstairs still counted
through its storage box in the plinth. A household now counts only if every room it owns is reached
(the old "ramp removed" sabotage test passed for that reason; it now fails as it should).

**Irregular lots, first one: the CORNER block** (street row, C in the cart). `pf_blit` (nav.h) copies a
prefab into another, optionally turned a quarter, renumbering rooms and households (door locks with
them) and turning ramps, things, stockpiles and opening hours. The corner is leg A along the south
street plus leg B, a second row turned to face the east street, its front wall flush with leg A's end
wall; leg A's back alley opens onto the east street between them, so every garden gate keeps its
alley. 200 corner blocks clean (stairs-only reach included, so the turned ramps work).

**The L-SHAPED mall** (K in the cart's mall). `mall_build` learnt two wing modes: the south wing's east
end becomes a NODE (the arcade turns north through the whole depth, the gallery and its railing turn
with it, the anchor moves to the other wing), and the east wing's west end is left open (no fire stair,
staff block, food court or escalators there: it shares the south wing's). `mall_l_build` turns the east
wing a quarter onto the east street with its arcade lined up on the node, and `pf_blit`'s new maps
merge its landlord, arcade and gallery into the south wing's: one landlord, one arcade, one gallery,
entrances on both streets. The prefab is now 96 m deep (NB_H) to fit it. 200 L-malls clean; bricking up
the join is caught three ways (the east wing's upstairs shops lose their stairs, their lift and an
independent way out). The corner block and the L-mall lay their east street as pavement.

**Speed.** Toggling the L-mall froze the bench for ~5 s: the cart re-sweeps 40 seeds on every lot
change, and the escape checks walked the building once per room per door (an L-mall's mall norms: 106 ms
a seed, a prison's 108 ms). `nb_escape_rooms` (norms.h) now serves the mall, prison, shelter and
workplace escape norms: one walk per room to count its exits, then per door on any room's way ONE walk
out from the exits with that door blocked (the walk is symmetric), testing every room at once. With the
walk buffers cleared only to the building's depth (not all 16 levels): prison 108 -> 6.5 ms a seed, L-mall
121 -> ~33 ms, mall 23 -> 8 ms. The cart's sweep also stops after ~0.15 s and says how many seeds it
tried; every escape sabotage test still fails as before.

Next: more irregular lots (an L-shaped plot, a wedge).

## Build order (each one adds what later ones need)

1. ~~Portiekflat~~: a key per entrance, ground-floor flats.
2. ~~Cafe / eetcafe~~: public toilets, seats counted against guests, kitchen behind the bar serving out.
3. ~~Small factory~~: production chains (goods in, stations in order, goods out; navkit's workshops and
   belts), loading docks, dirty zones.
4. ~~Office block~~ (after the Groot Handelsgebouw): a porter's desk that gates who goes further, desk
   workplaces, many firms under one landlord, lorries into the court.
5. ~~Night shelter~~ (city-1999's own): opening hours that matter, intake desk, dormitories, lockers,
   soup kitchen.
6. ~~Primary school~~: two user groups (pupils, staff), ratios (a wc per 15 pupils, seats per class),
   playground, gym hall; the infants apart, the fence and the gate's hours.
7. ~~GP practice~~ (with a pharmacy): waiting room as seated queuing, privacy (no walking through a
   treatment room), patient and staff routes.
8. ~~Railway / metro station~~: big public hall, platforms (navkit trains), ticket barriers, shops, warm
   all night.
9. ~~Hospital~~: all of the above plus bed-wide corridors and lifts, clean zones entered only through a
   changing room, separate flows.
10. **Power plant**: machine hall, trained-staff zones, fuel by rail or belt, a site-scale chain.

For city-1999 first: pull the shelter and the station forward right after the cafe.

## The checks (`runtime/nkbuild/check.h`)

1. A **faithful port of navkit's room detector** (`src/simulation/rooms.c`: per-z flood fill bounded
   by blocking cells and doors, `ClassifyRoom` priorities, dining set = table + chair on a side
   cell). It knows only navkit's vocabulary, so a proposed sofa is invisible to it, as in the game.
2. **Reachability** with navkit's movement rules (walk, ramps, ladders, shafts), twice: with the
   lift, and **stairs only** (the lift is out of order). A flat reachable only by lift is a bug.
3. Each intended room gets a verdict: **OK** (navkit names it right), **GAP** (navkit's vocabulary
   can't say it: a wishlist item, not our fault), **BUG** (the generator's fault: unreachable, a
   leak into another room, open to outside).

   Railings (navkit 271b2d5b, 2026-11-24): a railing stops walking but not the room flood, so a
   railed pen joins its shed's hall and a fenced garden is outdoors. The judge detects a second
   time with railings as walls: a merge that only the railing causes is a GAP ("sow pen is one room
   with hall over a railing"), a fenced room that opens to the outside is OK. A missing wall is
   still a BUG (it caught the slab's roof nursery, which stood against the parapet railing).

   Room types (navkit 2e16c42e and 6861df82, 2026-11-24): navkit names LIVING, HALL, WC, BATHROOM,
   STAIRS, LOBBY (24+ cells, a door outside), OFFICE (desk + seat) and OUTDOORS (less than half the
   room under cover), counts doors per room after the level's flood; cooking makes a kitchen (a
   fridge doesn't), a bath or shower a bathroom, a double bed a bedroom. Our room kinds expect these (`rk_expect`).
   An indoor room navkit reads as OUTDOORS is a BUG ("has no roof"): the prison, the slab and
   dom-kommuna tops, the camping, the pig farm and the station footbridge had none, and now get
   `pf_roof_indoor()` (nav.h). Since navkit 87fb5203 and b2813e71 a cell blocked only by furniture
   is still room floor (a shelf between two aisles joins them into one room), a counter only preps
   (cooking is a stove or a fire), and BARRACKS means three single beds. So a desk in a gap of a wall
   joins the rooms on both sides: a ticket or intake counter is a window with the desk on it.

The checks can fail: deliberately broken buildings (a ramp removed, a door walled up, a hole in a
wall, a front door removed) each produce the expected BUG. The cart also sweeps 40 seeds at the
current lot and shows how many produce any bug.

## Galerijflat rules (`runtime/nkbuild/galerij.h`)

The archetype from [galerijflat.md](galerijflat.md), in plan:

- **Cross-section** (back to street): railing, balcony x2, back wall, back band x4 (living room,
  bedrooms), wall, hall, wall, front band x3 (kitchen, entry, bathroom, wc, a third bedroom), front
  wall, gallery x2, railing. 20 m deep including balconies and gallery.
- **Along the slab**: end wall, core (stair well, lift, lobby, mailboxes), then flats separated by
  party walls. Neighbouring flats are mirrored, like real ones.
- **Plinth** (z 0): storage boxes (bergingen) on both sides of a corridor, each with a 2x2 stockpile
  so navkit reads it as STORAGE; a bike shed with its own street door; a back door at the far end.
- **Flat mix**: 1-bed (10 m), 2-bed (13 m), 3-bed (14 m), picked by the mix knob to fill the slab;
  leftover metres widen flats.
- **Households**: 1-bed holds a single, couple or elderly couple; 2-bed a couple, elderly couple or
  small family; 3-bed a family with two kids. A couple gets a double bed, a kid a bed and a desk,
  everyone a table with a chair per person, a sofa and a TV.
- **Furniture placement**: against a wall / off the walls / next to an item, never in front of a
  door, and only if the room stays connected and every item and door still touches free floor.

## What the first building found (navkit would need)

The full list, for every building kind and kept in step with the code, is generated:
[nk-navkit-wishlist.md](nk-navkit-wishlist.md) (`node tools/gen-navkit-wishlist.js`; `--check` is a repo-doctor gate).
What follows is the first building's list, kept as history.

Counted per building in the cart; the shape of the list at 4 floors, 70 m lot:

- **Materials**: CONCRETE (every slab, party wall and core).
- **Cells**: RAILING (galleries and balconies), a balustrade that blocks movement but not light.
- **Furniture**: double bed, wardrobe, desk, sofa, TV, bath, sink, fridge, bike rack, mailbox.
- **Room types navkit can't name**: living room (reads as DINING via the dining set), bathroom, wc,
  hall, lobby, bike shed. All read GENERIC.

And three findings about navkit's rules themselves (worth a look on the navkit side):

1. **A stove doesn't make a kitchen.** `IsCookingWorkshop` only counts campfire, ground fire and
   hearth, so every 1999 kitchen reads GENERIC.
2. **A double bed isn't a bed, two single beds are "barracks".** A couple's bedroom needs a bed that
   sleeps two.
3. **Open-air decks read as rooms.** The flood stops at a drop as well as at walls, so a gallery,
   a balcony and a flat roof (anything walkable with a drop or railing around it) are enclosed
   rooms. Room detection needs "open to the sky / to a drop" as outdoors.

Also noticed: navkit furniture is 1 cell; a real bed is 1x2 m. Not a problem yet.

## Open

- Supermarket: past 8 checkouts the rest of the band is railing; a **service desk** (cigarettes,
  lottery: a till + counter) belongs there. Real queues (people waiting, places 1) need the sim.
- Opening hours are one flag; real hours (and a night view of the street) come with city-1999's
  schedules.
- Facade windows on end walls, a lift motor room drawn properly, vacant flats.
- The navkit side: a prefab loader (later, by the maker's call).
