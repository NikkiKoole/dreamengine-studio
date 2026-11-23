# nk-land: the countryside, stamped in navkit's own cells

STATUS: BUILDING (2026-11-24). The land half of the nk-build catalogue, in its own cart (`tools/carts/nk-land.c`).
First kind: the **stolp farm**. 200 farms clean; every farm norm proven able to fail.

The city cart ([nk-building-generator.md](nk-building-generator.md)) filled its top bar at 36 kinds. The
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

## Next

In this cart, proposed in order: a POLDER with its pumping station (gemaal) and windmill, water as the
material; VOLKSTUINEN (allotments: many small owners, sheds, a shared gate); the PARK and the CAMPING moved
over from the city cart; then greenhouses (the Westland), an orchard, a kinderboerderij, a dairy farm with a
milking parlour and cubicle shed, woods, heath and dunes, a nature reserve with a bird hide, a salt marsh on
navkit's tides. Readings that fit the land: a season reading (frost, flooding, what grows when), a grazing
reading (where animals can go, what keeps them in), a public-access reading (where a walker may go and where
the farmer's land starts).
