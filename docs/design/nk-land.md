# nk-land: the countryside, stamped in navkit's own cells

STATUS: BUILDING (2026-11-24). The land half of the nk-build catalogue, in its own cart (`tools/carts/nk-land.c`).
Eight kinds: the **stolp farm**, the **polder**, the **pig farm**, the **slaughterhouse**, the **volkstuinen**, the **kassen**,
and the **park** and the **camping**, moved over from the city cart. 200 of each clean; every norm proven able to fail.

The city cart ([nk-building-generator.md](nk-building-generator.md)) filled its top bar at 36 kinds (34 since the park and the camping moved here). The
countryside gets a cart of its own on the same bench: `runtime/nkbuild/bench.h` holds the map and its views
(plan, navkit's verdict, navkit's rooms, reach, access, night), the top bar, the hover line, the verdict
panel, the legend, the scores and the seed sweep's failure test; each cart keeps its kinds, lots, keys and
the first column of the panel, and adds its own norm lines through `cart_norm_lines()`. The bench was moved
out of nk-build as a pure move: 520 frames of a walk through every city kind, view, the legend and vacancy
came out byte-identical.

## Why the land suits navkit better than the city

navkit already simulates most of what a land cart needs, so here the generator can hand navkit real state,
the way the station hands it real tracks and platforms:

- **Farming** (`simulation/farming.c`): a `FarmCell` per cell (tilled, the crop sown, fertility, weeds,
  growth stage), crops `CropType` (wheat, lentils, flax), and `IsFarmableSoil`: a walkable cell on natural
  soil (dirt, clay, sand, peat, gravel), its fertility set by that soil (peat the richest). Mirrored: `NK_CROP_*`
  (checked by `tools/nkbuild-sync.js`), `NbCell.farm` (tilled + the crop), and for open ground at z 0 the
  soil below in `floorMat`. `nb_farmable()` is a port of `IsFarmableSoil`.
- **Water** (`simulation/water.c`, `world/cell_defs.h`): a level per cell, and navkit's walk rule: you wade
  through 1-3, never through 4 or more (`WATER_BLOCKS_MOVEMENT`). Ported into `pf_walkable` for every
  building (the castle's moat now stops a stranger too). A polder's ditches are that water, 5 deep.
- **Animals** (`entities/animals.c`): grazers and predators, movers rather than furniture. Mirrored as
  `NK_ANIMAL_*`; a prefab places them as things of a new kind, `NB_ANIMAL` (a spawn point).
- Still to use: plants and trees, tides, weather and frost, seasons, ground wear.

## The stolp farm (`runtime/nkbuild/stolp.h`, norms `nb_farm`)

A Noord-Holland stolpboerderij, a dairy farm still working in 1999: one square (22-24 m) under a pyramid roof,
everything under it. Front (the dike road) to back: the DWELLING (the kitchen with the side door everyone
uses, the front room with the formal front door nobody does, two bedrooms, the bathroom); the MILK ROOM (the
bulk tank, `MILK_TANK`, a proposed thing; its outer door for the tanker's hose) beside the STABLE, the cows
in a row of standings along the gutter with their troughs at the feeding fence (a railing) and the feeding
passage behind it; the VIERKANT in the middle, four posts holding the hay from the floor to the ridge; the
DEEL down the other side, with the big doors at the back for the hay wagons.

Round it the ERF, the farmyard inside its own ditch: a dam with a gate to the road, the garden fenced off
(with a kitchen garden of lentils), trees on the weather side, the dung heap by the stable door. Behind it
the LAND: parcels between ditches along a farm track, each through a gate on a dam. PASTURE parcels have a
trough and gates the herd may pass (the doors the -2 walker opens). ARABLE parcels are tilled and sown with
wheat and flax or lentils. Two home pastures lie beside the erf. The seed picks the soil (clay or peat), the
season (the herd in the stable, or out on the pastures), which parcels are arable and what they grow, and
mirrors the stolp (stable and milk room west or east).

**Farm norms** (`nb_farm`):
- SOIL: every arable cell is farmable by navkit's own rule, tilled and sown.
- REACH: the farmer walks from the kitchen to every parcel, across the ditches only on the dams.
- WAGON: a hay wagon (2 x 2) gets from every parcel to the deel, through the gates and the barn doors.
- GRAZE: let out, the herd gets from its standings to a pasture with a trough, and never onto an arable
  field, into the garden or the house, or onto the road.
- STALLS: a standing at a trough for every cow.
- HAY: the vierkant holds a winter's hay: its floor x 8 m (to the ridge) >= 28 m3 a cow (our rule).
- MILK: the tanker (3 x 3) gets from the road to the milk room's door, and the milk room is reached from the
  stable without crossing the dwelling.

The farmer's household is judged as every household is (cook, cold, wash, wc, beds, a seat at the table),
and the bench's other readings run as for any building: navkit's verdict on the rooms, access, the night,
vacancy (V).

Proven able to fail (`neg35`), each alone unless said: a concrete pad on the wheat field (soil), the wheat
field's dam dug away (reach and wagon: no way in at all), a pasture's gate narrowed to one metre (wagon: the
farmer still walks through), the wheat field's gate opened to the herd and the garden gate left open (graze),
a trough taken out of the stable (stalls), a vierkant of 3 x 3 m (hay), the milk room's outer door bricked up
(milk). The milk room reached only through the kitchen fails too, on the tanker. 200 farms clean.

## The polder (`runtime/nkbuild/polder.h`, norms `nb_polder`)

Land below the water, kept dry. North to south: the BOEZEM (the storage canal, water high, 7/7); the DIKE
(earth: solid at z 0, its crown a walkable path at z 1, reached by a ramp from the tocht's bank), with the
GEMAAL built into it (`RK_PUMPHOUSE`: its two `PUMP`s lift the polder's water over the dike) and a POLDERMOLEN
on the crown (`RK_MILL`: three floors on navkit ladders, the cap above, kept turning by volunteers); the
KWELSLOOT along the dike's foot, catching the seepage; then the polder itself: long STRIPS, pasture or
arable, between SLOTEN that run into the TOCHT, the 4 m main drain to the gemaal; a farm track either side of
the tocht, the ditches passing under it in CULVERTS (`CULVERT`, proposed: navkit can't put water under a
path, so a culvert is a thing on a dry track cell that water passes); a fence and a gate along each strip;
pollard willows along the road ditch; the polder road. Two farmers hold the strips west and east of the
tocht, the water board the gemaal, the banks and the mill; all three hold the key of the tracks' gates. The
seed picks the soil, the season, which strips are arable and what they grow, and where the mill stands;
the lot sets the strips (4 of 16 m to 6 of 10 m).

**Polder norms** (`nb_polder`), read off the water's own shape (components of wet cells, a culvert passing
water):
- DIKE: the polder's water and the boezem's never meet (the dike holds; only the pump lifts one into the
  other).
- DRAIN: all the polder's water is one water that reaches the gemaal's intake: no ditch drains nowhere.
- OUTLET: the gemaal lets out into the boezem.
- DRAINED: no field more than 10 m from a ditch (our rule: a strip is 20-30 m between two sloten). It is
  what made the kwelsloot necessary: without it the strip along the dike was 16 m from any water.
- FIELDS: every arable cell farmable by navkit's rule, tilled and sown.
- REACH: each farmer gets from the road to every strip of his, and the keeper to the pump.
- WIND: the molenbiotoop, the Dutch rule that keeps a mill's wind free: no tree, hedge or other building
  within 15 m (our scale; the real rule runs out to 400 m with a height that rises with the distance). The
  generator plants its willows outside it.

Proven able to fail (`neg36`), each alone unless said: a breach in the dike (dike, and drain: the two
waters become one), a pond dug in a pasture without a culvert to a ditch (drain), land filled in front of
the gemaal's outlet (outlet), a sloot filled in so two strips become one field (drained; access flags the
farmers in each other's strips too), a concrete pad on the arable strip (fields), the track's gate on a
lock nobody holds (reach), a tree planted in the mill's wind (wind).

The polder found a limit in the prefab: a thing's type was one byte, and the proposed furniture had reached
255 (the milk tank); the pump and the culvert wrapped round to 0 and 1, silently. `NbThing.type` is two bytes
now, every array indexed by a type is `NB_TYPES` long, and a static assert fails the build if the furniture
ever outgrows it. Nothing before the polder had crossed 255; the city cart's frames are unchanged.

## The pig farm (`runtime/nkbuild/pigfarm.h`, norms `nb_pigs`)

A Brabant varkenshouderij around 1999, the intensive kind: a closed world behind a FENCE (the clean zone), with
the dirty world outside it where the trucks stay. Inside, three long low SHEDS side by side, each a drive aisle
down the middle with PENS either side (`RK_SOWPEN`, `RK_WEANERPEN`, `RK_FINISHPEN`) on SLATTED floors over the
manure pit (`SLATTED_FLOOR`, proposed), a trough in each and a gate the pigs are driven through (lock + `NB_ASSOC`:
the -2 walker), daylight strips in the side walls, an AIR SCRUBBER (`RK_SCRUBBER`) at the head of each shed;
the CENTRAL CORRIDOR along the sheds' feet; the LOADING BAY (`RK_LOADING`) through the fence, its inner door on a
lock nobody holds, so pigs leave by it and nothing comes back in; the FEED SILOS (`FEED_SILO`) inside the fence,
filled over it; the CADAVER BIN (`CADAVER_BIN`) standing in the fence; the MANURE OUTLET (`MANURE_OUTLET`) on the
dirty road. The only way in for people is the HYGIENE LOCK: the office (visitors ring here), the dirty changing
room, the SHOWER (`RK_HYGIENE`), the clean changing room with the farm's own overalls and boots, then the corridor.
The farmhouse stands at the road. The pigs are navkit grazers (`NB_ANIMAL`). The seed picks the farm: a CLOSED
farm (sows, weaners, finishers: a shed each), a SOW farm (sows and two sheds of weaners: it sells piglets), or a
FINISHING farm (finishers in every shed). `-`/`=` step through them.

**Pig farm norms** (`nb_pigs`), after Dutch biosecurity practice and the Varkensbesluit:
- SHOWER: from outside with the farm's keys and the shower shut, nobody reaches a pen, an aisle or the corridor.
- LOADING: every pen's pigs can be driven to the bay without passing the hygiene lock, and the pig truck (3 x 3)
  reaches the bay's outer door from the road without coming inside the fence.
- CADAVER: the bin is filled from inside (the staff reach it without leaving the clean zone) and emptied from
  outside (the rendering truck beside it).
- SILOS: every silo is filled from outside the fence (the feed truck within 2 m).
- SPACE: the floor a pig, the Varkensbesluit's minima: 2.25 m2 a sow in a group, 0.3 a weaner, 0.8 a finisher.
- MANURE: every pen on slats, and a manure outlet the manure truck reaches from the road.
- AIR: every pen's gate opens onto an aisle with a door to a scrubber.

Proven able to fail (`neg37`), each alone: a gate in the fence that the farm's key opens (shower), the bay's
inner door bricked up (loading: 90 pens stuck), a fence across the front of the bay (loading: the truck), the
corridor's door to the yard bricked up (cadaver: the staff can't get to the bin), a silo in the yard behind the
sheds (silos), a sow pen filled to the gate (space), a pen floored in concrete (manure), a shed's scrubber door
bricked up (air: 30 pens). 200 farms clean. The first build had the clean yard round the sheds cut off from the
corridor, so a gate in the fence led nowhere and the shower norm passed it; the corridor now has doors to the yard
at both ends, and that sabotage fails it.

## The slaughterhouse (`runtime/nkbuild/slaughter.h`, norms `nb_slaughter`)

The other end of the pig farm's loading bay: a regional Dutch pig slaughterhouse around 1999, one long hall the
pig goes through one way, west to east. The LIVE side: the livestock truck in its own fenced yard at the
unloading door (a cadaver bin there for the pigs dead on arrival), the UNLOADING ALLEY (`RK_LOADING`), the
LAIRAGE PENS (`RK_LAIRAGE`) either side of the race, each with water and a welfare camera, the race to STUNNING
(`RK_STUN`, the `STUNNER`). The DIRTY side: the HOOK RAIL (`HOOK_RAIL`, a thing on every cell the carcass hangs
over) from the stunner through the SCALD HALL (`RK_SCALD`: the `SCALD_TANK`, the `DEHAIRER`). Between dirty and
clean the carcass passes through a HATCH: a window cell with the rail through it, so nothing walks there. The
CLEAN side: the EVISCERATION HALL (`RK_EVISC`) with the vet's stand on the line (`VET_STAND`), the CHILLER
(`RK_CHILL`, the rail winding through it in runs 4 m apart), the CUTTING HALL (`RK_CUTHALL`) or none (a small plant
sells half carcasses), DISPATCH (`RK_DISPATCH`) with its dock in the second fenced yard. On the road side the staff
block: the corridor from the front door, the canteen, the office, the vet's office, and two crews that never meet
at work, each with its own changing room and boot-and-hand wash (`RK_HYGIENE`), one opening onto the scald hall
and one onto evisceration. The seed picks the lairage (two or three pens a side), the chiller (two or three runs
of rail) and the cutting hall; `-`/`=` step through the last.

**Slaughterhouse norms** (`nb_slaughter`):
- LINE: the rail is one unbroken line from stunning to the chiller, through the stages in order (stunning,
  scalding, evisceration, chilling). Read by following the rail cell by cell: no forks, no stray rail, no stage
  out of order, no room on the way that isn't a stage.
- CREWS: inside the building, nobody gets from the dirty side (unloading, lairage, stunning, scalding) to the
  clean side (evisceration onward) except through a hygiene room.
- VET: the vet's stand is beside the rail in the evisceration hall, so every carcass passes the vet before the
  chiller.
- TRUCKS: the livestock truck (3 x 3) reaches the unloading door and the meat truck the dock, each from the road,
  and the two yards meet only on the public road.
- LAIRAGE: water in every pen, a way to stunning the pigs can be driven along from every pen, and room for two
  truckloads (2 x 200 pigs at 0.6 m2 a pig: our rule). A first version checked 0.6 m2 a pig against the pigs drawn
  in each pen. It could never fail: a pig on the map takes a whole cell, so no pen can hold more than one a square
  metre. The sabotage test found it, and the room is now counted for the trucks.
- COLD: from the end of the line the meat reaches dispatch through cold rooms only (the chiller, the cutting
  hall), and dispatch has no door into any other room.
- CAMERAS: a welfare camera in every room where live pigs are kept or stunned.

Proven able to fail (`neg38`), each alone unless said:
- a gap in the rail in the scald hall (line; cold too, because the line now ends in the scald hall)
- the vet's stand moved off the line (vet)
- a door between the scald hall and evisceration (crews: 4 clean rooms)
- the livestock gate fenced shut (trucks)
- gates from both yards onto the front parking (trucks: the yards meet)
- a pen's trough taken out (lairage)
- the south pens used as a store (lairage: room for 293 pigs)
- a pen's gate fenced shut (lairage)
- dispatch walled off from the cold rooms (cold)
- the camera at the stunner taken down (cameras)

200 plants clean.

## The volkstuinen (`runtime/nkbuild/volk.h`, norms `nb_volk`)

A volkstuincomplex as a Dutch volkstuinvereniging keeps one: many small owners behind one fence. One GATE from
the parking, on the members' group key. The MAIN PATH north from it, two CROSS PATHS east, and the GARDENS
(`RK_ALLOTMENT`) either side of them, 11 x 13 m between low fences, each its own member's (its own unit) behind
its own gate on its own lock. In each garden a SHED at the back (`RK_GARDENSHED`, 6, 9 or 12 m2 inside, a chair,
the tools), a terrace and a bench at its door, the path from the gate, the BEDS in rows of four with a walk
between, tilled and sown with navkit's crops (in winter tilled and bare), berry bushes along the side fence. The
garden is open ground, its cells navkit farm cells on the clay. Standpipes (navkit's `TAP`) along the cross
paths. On the west side the vereniging's own: the CLUBHOUSE (`RK_CLUBHOUSE`: the kantine with its bar, the toilets,
the tool store) and the MANURE HEAP, a navkit stockpile. A strip of common grass with benches along the south
fence. The lot sets 6 to 8 gardens a row (24 to 32 gardens); the seed picks the season and each shed's size and
side.

**Volkstuin norms** (`nb_volk`), after a typical huishoudelijk reglement:
- GATES: every member gets from the road to his own garden with his own key and the members' key, and into nobody
  else's.
- WATER: a standpipe within 15 m of every garden's gate, walking along the paths.
- SHEDS: at most one shed a garden, none over 12 m2 inside (our rule; the reglementen run about 10 to 15).
- NIGHTS: no bed in a shed: nobody stays the night (`V`, vacancy, can put one there).
- BEDS: at least half of every garden cultivated, on soil navkit can farm.
- CLUB: every member gets to the clubhouse's toilet and its tap.
- MANURE: the manure truck (3 x 3) gets from the road to the manure heap.

Proven able to fail (`neg39`), each alone:
- garden 1's gate on garden 2's lock (gates: one member locked out, another in)
- a gap in the fence between two gardens (gates)
- the standpipes on the north path taken out (water: 16 gardens)
- a second shed in a garden (sheds)
- a shed built out by 12 m2 (sheds)
- a mattress in a shed (nights)
- a garden gone to grass (beds)
- the clubhouse on a lock the members don't hold (club: all 32)
- the main gate narrowed to 2 m (manure)

200 complexes clean.

The bench learned a word here: an owner with no household and no business (a garden's member, a polder's
farmer) used to read "of the ?" in the hover line; it is now a "holder".

## The kassen (`runtime/nkbuild/kassen.h`, norms `nb_kassen`)

A Westland tomato grower, now. One Venlo GLASSHOUSE (`RK_GLASSHOUSE`), 74 x 59 m, glass walls and a glass roof
(the roof is the z 1 floor over it). The MIDDLE PATH across it, and either side the crop: rows of hanging
GUTTERS (`GROW_GUTTER`, the plants), and between every two rows a PIPE RAIL, the heating pipes the picking
trolleys run on (a floor material, `PIPE_RAIL`: 1,800 things would have been too many), each running out onto the
middle path. The BOILER HOUSE (`RK_BOILER`: a `CHP_BOILER`, its `HEAT_BUFFER` outside) feeds a header of
`HEAT_PIPE` along both edges of the middle path, which feeds every rail. Lit in winter: `GROW_LAMP`s over the
rails, and the screens drawn over all the glass at night (`SCREENED_GLASS`). West of the glass the grower's block:
the office, the canteen, the toilets, the changing room and the HYGIENE room (hand wash, boot bath) that is the
crew's only way in; the PACKING HALL (`RK_PACKING`) the trolleys come into from the middle path, through a door no
person uses; the COLD STORE and its dock for the auction's truck. East: the RAINWATER BASIN. The seed picks lit or
not (`-`/`=` too), the basin's size, and whether the grower houses eight seasonal pickers on the nursery. Their
house is judged as any home is: cook, cold, wash, wc, a bed each, a seat each at the table. Its first version
seated four of the eight.

**Glasshouse norms** (`nb_kassen`):
- GLASS: every gutter is under glass.
- TROLLEY: every gutter has a pipe rail beside it that runs out onto the middle path (a trolley runs along its
  rail, not across), and the trolley (2 x 2) gets from the middle path into the packing hall.
- HEAT: every pipe rail is joined to a boiler by the heating pipes.
- SCREENS: a lit glasshouse has its screens drawn over all its glass, roof and walls, at night (the Dutch rule
  for lit glasshouses keeps the light in). Only asked of a lit one.
- BASIN: a rainwater basin of 500 m3 a hectare of glass (our rule, after what the Westland asks of its growers;
  navkit's water is one level deep, so the basin is counted 3 m deep).
- DOCK: a pallet (2 x 2) gets from the packing hall into the cold store, and the auction's truck (3 x 3) from the
  road to the cold store's dock.
- HYGIENE: nobody gets from outside into the glass without passing the hygiene room.

Proven able to fail (`neg40`), each alone unless said:
- a bay roofed with iron (glass)
- a rail cut short of the middle path (trolley, and heat: the rail is the heating pipe)
- the trolleys' door bricked up (trolley)
- the heating pipe cut at the boiler house (heat: all 1,820 m)
- a roof screen left open (screens)
- most of the basin filled in (basin)
- the dock bricked up (dock)
- the cold store walled off from packing (dock)
- a door from the packing hall into the glass (hygiene)

200 nurseries clean.

The wishlist's list of proposed materials was written out by hand and had already missed the pig farm's slatted
floor; it now loops over every proposed material up to `NKP_MAT_END`.

## The park and the camping (moved over from nk-build)

The PARK ([nk-building-generator.md](nk-building-generator.md) §Park) and the CAMPING (§Camping) were the city
cart's two open-air kinds; they belong with the land, and the city's top bar needed the room. Their generators,
norms and docs did not change: `park.h` and `camping.h` stay where they are, the bench computes `nb_park` and
`nb_camp` for any cart, so the move was the cart's part only (the lots, the keys, the first column of the panel,
the icons). nk-build's kinds above them were renumbered (34 now), and a walk through every kind in both carts
matched each top-bar name to its building and its panel.

## Next

In this cart, proposed in order: an orchard, a kinderboerderij, a dairy farm with a
milking parlour and cubicle shed, woods, heath and dunes, a nature reserve with a bird hide, a salt marsh on
navkit's tides. Readings that fit the land: a season reading (frost, flooding, what grows when), a grazing
reading (where animals can go, what keeps them in), a public-access reading (where a walker may go and where
the farmer's land starts).
