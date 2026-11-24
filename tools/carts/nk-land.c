/* de:meta
{
  "slug": "nk-land",
  "title": "NavKit land generator: a stolp farm, a polder, a pig farm, a slaughterhouse, volkstuinen, kassen, a park, a camping",
  "status": "active",
  "created": "2026-11-24",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": ["dungeon-generation"],
  "lineage": "The land half of the nk-build bench (runtime/nkbuild/bench.h, shared): farms, polders, gardens and nature in navkit's own cells, its fields real navkit farm cells. Design in docs/design/nk-land.md.",
  "description": {
    "summary": "Rules grow the Dutch countryside cell for cell in navkit's world format (first: a stolp farm with its polder land), and checks judge it as navkit and a farmer would.",
    "detail": "A STOLP FARM (a Noord-Holland stolpboerderij, a dairy farm still working in 1999) is one square under a pyramid roof: the dwelling at the front, the cows in their stable down one side with their troughs at the feeding fence, the milk room with the bulk tank, the vierkant in the middle holding the hay from the floor to the ridge, the deel with the big doors for the hay wagons. Round it the farmyard inside its own ditch, a dam and a gate to the dike road, the garden fenced off, trees on the weather side; behind it the land, parcels between ditches along a farm track, pastures with troughs and arable fields tilled and sown with navkit's own crops (wheat, flax, lentils) on navkit's farmable soil (clay or peat). Ditches are navkit water deep enough to stop a walker or a cow. The seed picks the soil, the season (the herd in the stable or out on the pasture), which parcels are arable and what they grow. Farm norms check the fields by navkit's own IsFarmableSoil, the farmer's walk to every parcel, a hay wagon from every parcel to the deel, the herd let out reaching a pasture with a trough and never an arable field, the garden, the house or the road, a standing for every cow, a winter's hay in the vierkant, and the milk tanker to the milk room's door. A POLDER lies below the water and is kept dry: the boezem behind the dike, the gemaal built into the dike pumping the polder water up into it, a poldermolen on the crown, and inside long strips between sloten that run into the tocht, the main drain to the gemaal, under the farm tracks in culverts, with a kwelsloot along the foot of the dike; polder norms check the dike keeps the two waters apart, every ditch drains to the gemaal, the gemaal lets out into the boezem, no field is more than 10 m from a ditch, the fields are farmable, every farmer and the keeper get in, and the molenbiotoop keeps the wind free round the mill. A PIG FARM as Brabant builds them is a closed world behind a fence: three long sheds of pens on slatted floors over the manure pit, an air scrubber at the head of each, the central corridor, the loading bay the pigs leave by and nothing comes back through, the feed silos filled over the fence, the cadaver bin standing in it; people come in only through the hygiene lock (the dirty changing room, the shower, the clean one). The seed picks a closed farm, a sow farm or a finishing farm. Pig farm norms check that nobody reaches the pigs without the shower, that every pen can be driven to the bay and the pig truck reaches it from outside, the cadaver bin filled from inside and emptied from outside, the silos filled from outside, the Varkensbesluit's floor a pig, slats and a manure outlet the truck reaches, and every shed's air through a scrubber. A SLAUGHTERHOUSE takes the pigs the other way, west to east and one way only: the livestock truck in its own fenced yard, the lairage pens with water and a welfare camera each, the race to stunning, then the hook rail through the scald hall, through a hatch in the wall between dirty and clean, past the vet's stand in the evisceration hall, winding through the chiller, to the cutting hall (or none) and dispatch with its dock in the second yard; two crews, each with its own changing room and boot-and-hand wash. Slaughterhouse norms check the rail is one line through the stages in order, the dirty crew never walks into the clean side without washing, every carcass passes the vet, each truck reaches its door and the two yards meet only on the road, the lairage has water, a way to stunning and room for two truckloads, the meat reaches dispatch through cold rooms only, and a camera watches every room with live pigs. VOLKSTUINEN are many small owners behind one fence: one gate from the parking on the members' key, a main path and cross paths, gardens of 11 x 13 m between low fences, each its own member's behind its own gate, each with a shed at the back, beds of navkit's crops, berry bushes and a bench; standpipes along the paths, the clubhouse with its bar and toilets, the manure heap the truck tips onto in spring. Volkstuin norms check every member gets into his own garden and nobody else's, a standpipe within 15 m of every gate, at most one shed a garden and none over 12 m2, no bed in a shed, half of every garden cultivated on farmable soil, every member to the clubhouse's toilet and tap, and the manure truck to the heap. KASSEN are a Westland tomato grower's glasshouse: glass walls and a glass roof, the middle path across it, rows of hanging gutters with a pipe rail between every two (the heating pipes the picking trolleys run on), the boiler house feeding a header along the middle path, grow lamps and blackout screens in winter, the hygiene room that is the crew's only way in, the packing hall the trolleys come into, the cold store and the auction truck's dock, the rainwater basin, and sometimes a house for eight seasonal pickers (judged as any home). Glasshouse norms check every gutter is under glass, every gutter has a rail to the middle path and the trolleys reach the packing hall, every rail is joined to the boiler, a lit glasshouse has every screen drawn, the basin holds 500 m3 a hectare of glass, the cold store reaches the dock and the truck reaches it, and nobody gets into the glass without the hygiene room. A PARK (a Dutch city park) has an iron fence with a hedge, gates open 7-23 (a 3 m main gate for the park's van), a gravel ring path, a central path crossing the pond on a railed footbridge, lawns with trees, benches along the paths, a fenced playground away from the water, and a tea house (the street row's cafe, its keeper's flat above) on the ring path; park norms check the gates, closed at night, every gate, bench, the playground and the tea house on the paths alone, a bench every 25 m, no path along deep water without a railing, the playground fenced and 20 m from deep water, half the benches in the shade, a public toilet, and the van to the tea house.  A CAMPING is a fenced field of pitches along gravel lanes, hedges between them, tents, touring caravans and mobile homes, taps and power posts in the hedge gaps, a sanitary block per band and a reception at the gate; camping norms check beds, a tap within 25 m, caravans within cable reach of power, sanitary within 100 m and enough of it, 3 m between neighbours' tents and caravans, and a fire engine that can get within hose reach of every one.  (The park and the camping were moved over from nk-build.) The same bench as nk-build: TAB for navkit's verdict, its rooms, reach, access and the night; V ages the farm (vacant, broken into, squatted, anti-kraak).",
    "controls": "click a kind in the top bar (or B) · SPACE new seed · -= the stolp's size, the polder's strips, the pig farm's kind, the slaughterhouse's cutting hall, the gardens a row, the glasshouse lit or not, the park's width and the camping's; [ ] the park's depth, the camping's bands; M the camping's mix · Q / E level · TAB view · V vacancy · L legend · wheel / Z X zoom · right-drag pan"
  }
}
de:meta */
#include <stdio.h>
#include "studio.h"
#include "ui.h"          // ui_spr_button_styled: the kind icons in the top bar
#include "nkbuild/nav.h"
#include "nkbuild/check.h"
#include "nkbuild/galerij.h"
#include "nkbuild/caps.h"
#include "nkbuild/row.h"
#include "nkbuild/access.h"
#include "nkbuild/factory.h"
#include "nkbuild/fkitchen.h"
#include "nkbuild/khrushch.h"
#include "nkbuild/flow.h"
#include "nkbuild/norms.h"
#include "nkbuild/stolp.h"
#include "nkbuild/polder.h"
#include "nkbuild/pigfarm.h"
#include "nkbuild/slaughter.h"
#include "nkbuild/volk.h"
#include "nkbuild/kassen.h"
#include "nkbuild/camping.h"
#include "nkbuild/park.h"

// nk-land — the land generator bench: the countryside in navkit's own cells. The bench itself (the map, the
// views, the verdict panel, the legend, the sweep) is runtime/nkbuild/bench.h, shared with nk-build.
#define BAR_ROW 18
static StolpLot stlot = { 22, 1 };
static PolderLot pdlot = { 4, 1 };
static PigLot pglot = { -1, 1 };
static SlLot sllot = { -1, 1 };
static VtLot vtlot = { 8, 1 };
static KsLot kslot = { -1, 1 };
static CampLot cplot = { 100, 2, 1, 1 };   // (moved over from nk-build)
static ParkLot pklot = { 104, 72, 1 };
#define NKINDS 8
static const char *KIND_NAME[NKINDS] = { "STOLP FARM", "POLDER", "PIG FARM", "SLAUGHTERHOUSE", "VOLKSTUINEN", "KASSEN", "CAMPING", "PARK" };
static const int BAR_ORDER[NKINDS] = { 0, 1, 2, 3, 4, 5, 7, 6 };   // the farms, the food chain, the gardens, then the park and the camping
static int bkind = 0;   // 0 = stolp farm, 1 = polder, 2 = pig farm, 3 = slaughterhouse, 4 = volkstuinen, 5 = kassen, 6 = camping, 7 = park
// the bench's hooks (nkbuild/bench.h)
#define BN_KHR_AXIS (-1)
#define BN_FLATS 0
#define BN_LOCK_LOT 1
#define BN_ROUTE_FAIL 0
#define BN_STRICT 1
#include "nkbuild/bench.h"

static NbFarmScore farmS;
static NbPolderScore poldS;
static NbPigScore pigS;
static NbSlaughterScore slS;
static NbVolkScore vtS;
static NbKassenScore ksS;
static void rebuild(void) {
    nb_gen_reset();
    if (bkind == 7) park_build(&pf, &pklot); else if (bkind == 6) camping_build(&pf, &cplot); else if (bkind == 5) kassen_build(&pf, &kslot); else if (bkind == 4) volk_build(&pf, &vtlot); else if (bkind == 3) slaughter_build(&pf, &sllot); else if (bkind == 2) pigfarm_build(&pf, &pglot); else if (bkind == 1) polder_build(&pf, &pdlot); else stolp_build(&pf, &stlot);
    bn_score();
    farmS = nb_farm(&pf);
    poldS = nb_polder(&pf);
    pigS = nb_pigs(&pf);
    slS = nb_slaughter(&pf);
    vtS = nb_volk(&pf);
    ksS = nb_kassen(&pf);
}
static void sweep(void) {
    float t0 = now();
    static Prefab tmp; StolpLot sl = stlot; PolderLot pl = pdlot; PigLot gl = pglot; SlLot ll = sllot; VtLot vl = vtlot; KsLot kl = kslot; CampLot cl = cplot; ParkLot pl2 = pklot; seedsTried = 40; seedsBuggy = 0; seedsWorst = 0;
    for (int s = 1; s <= seedsTried; s++) {
        if (bkind == 7) { pl2.seed = 1000 + s; park_build(&tmp, &pl2); } else if (bkind == 6) { cl.seed = 1000 + s; camping_build(&tmp, &cl); } else if (bkind == 5) { kl.seed = 1000 + s; kassen_build(&tmp, &kl); } else if (bkind == 4) { vl.seed = 1000 + s; volk_build(&tmp, &vl); } else if (bkind == 3) { ll.seed = 1000 + s; slaughter_build(&tmp, &ll); } else if (bkind == 2) { gl.seed = 1000 + s; pigfarm_build(&tmp, &gl); } else if (bkind == 1) { pl.seed = 1000 + s; polder_build(&tmp, &pl); } else { sl.seed = 1000 + s; stolp_build(&tmp, &sl); }
        int fail = bn_fails(&tmp);
        NbFarmScore fs = nb_farm(&tmp); for (int c = 0; c < FM_COUNT; c++) fail |= fs.can[c] < fs.need[c];
        NbPolderScore ps = nb_polder(&tmp); for (int c = 0; c < PD_COUNT; c++) fail |= ps.can[c] < ps.need[c];
        NbPigScore gs = nb_pigs(&tmp); for (int c = 0; c < PG_COUNT; c++) fail |= gs.can[c] < gs.need[c];
        NbSlaughterScore ls = nb_slaughter(&tmp); for (int c = 0; c < SL_COUNT; c++) fail |= ls.can[c] < ls.need[c];
        NbVolkScore vs = nb_volk(&tmp); for (int c = 0; c < VT_COUNT; c++) fail |= vs.can[c] < vs.need[c];
        NbKassenScore ks = nb_kassen(&tmp); for (int c = 0; c < KS_COUNT; c++) fail |= ks.can[c] < ks.need[c];
        if (fail) { seedsBuggy++; if (!seedsWorst) seedsWorst = 1000 + s; }
        if (now() - t0 > 0.15f) { seedsTried = s; break; }
    }
}
static void cart_rebuild(void) { rebuild(); }
static void cart_sweep(void) { sweep(); }
static int cart_norm_lines(int x, int y) {
    if (farmS.farms) {
        int hx = x; hx = print("farm norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < FM_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(fm_name(c), hx, y, farmS.can[c] == farmS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (poldS.polders) {
        int hx = x; hx = print("polder norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PD_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(pdn_name(c), hx, y, poldS.can[c] == poldS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (pigS.farms) {
        int hx = x; hx = print("pig farm norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PG_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(pg_name(c), hx, y, pigS.can[c] == pigS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (slS.plants) {
        int hx = x; hx = print("slaughter norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < SL_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(sl_name(c), hx, y, slS.can[c] == slS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (vtS.complexes) {
        int hx = x; hx = print("volkstuin norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < VT_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(vt_name(c), hx, y, vtS.can[c] == vtS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (ksS.growers) {
        int hx = x; hx = print("glasshouse norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < KS_COUNT; c++) { if (!ksS.need[c]) continue; if (hx > 330) { y += 7; hx = x + 8; } hx = print(ks_name(c), hx, y, ksS.can[c] == ksS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    return y;
}

void init(void) { colorkey(0); level = 0; rebuild(); sweep(); rebuild(); }   // (the land: open on the ground)
static void set_kind(int k) { bkind = k; level = 0; panX = panY = 0; }

void update(void) {
    int changed = 0, lotChanged = 0;
    if (keyp('Q') && level > 0) level--;
    if (keyp('E') && level < pf.d - 1) level++;
    if (keyp('V')) { vacancy = (vacancy + 1) % VC_COUNT; changed = 1; }
    if (keyp('B')) { int i = 0; while (i < NKINDS && BAR_ORDER[i] != bkind) i++; set_kind(BAR_ORDER[(i + 1) % NKINDS]); lotChanged = 1; }
    if (wantKind >= 0) { if (wantKind != bkind) { set_kind(wantKind); lotChanged = 1; } wantKind = -1; }
    if (bkind == 0) {
        if (keyp(KEY_SPACE)) { stlot.seed++; changed = 1; }
        if (keyp('-') && stlot.size > 22) { stlot.size--; lotChanged = 1; }
        if (keyp('=') && stlot.size < 24) { stlot.size++; lotChanged = 1; }
    } else if (bkind == 1) {
        if (keyp(KEY_SPACE)) { pdlot.seed++; changed = 1; }
        if (keyp('-') && pdlot.strips > 4) { pdlot.strips--; lotChanged = 1; }
        if (keyp('=') && pdlot.strips < 6) { pdlot.strips++; lotChanged = 1; }
    } else if (bkind == 2) {
        if (keyp(KEY_SPACE)) { pglot.seed++; changed = 1; }
        if (keyp('-')) { pglot.type = pglot.type < 0 ? 2 : pglot.type - 1; lotChanged = 1; }
        if (keyp('=')) { pglot.type = pglot.type >= 2 ? -1 : pglot.type + 1; lotChanged = 1; }
    } else if (bkind == 3) {
        if (keyp(KEY_SPACE)) { sllot.seed++; changed = 1; }
        if (keyp('-') || keyp('=')) { sllot.cut = sllot.cut < 0 ? 1 : sllot.cut == 1 ? 0 : -1; lotChanged = 1; }
    } else if (bkind == 4) {
        if (keyp(KEY_SPACE)) { vtlot.seed++; changed = 1; }
        if (keyp('-') && vtlot.cols > 6) { vtlot.cols--; lotChanged = 1; }
        if (keyp('=') && vtlot.cols < 8) { vtlot.cols++; lotChanged = 1; }
    } else if (bkind == 5) {
        if (keyp(KEY_SPACE)) { kslot.seed++; changed = 1; }
        if (keyp('-') || keyp('=')) { kslot.lit = kslot.lit < 0 ? 1 : kslot.lit == 1 ? 0 : -1; lotChanged = 1; }
    } else if (bkind == 6) {
        if (keyp(KEY_SPACE)) { cplot.seed++; changed = 1; }
        if (keyp('M')) { cplot.mix = (cplot.mix + 1) % 3; lotChanged = 1; }
        if (keyp('-') && cplot.width > 48) { cplot.width -= 4; lotChanged = 1; }
        if (keyp('=') && cplot.width < NB_W) { cplot.width += 4; lotChanged = 1; }
        if (keyp('[') && cplot.bands > 1) { cplot.bands--; lotChanged = 1; }
        if (keyp(']') && cplot.bands < 2) { cplot.bands++; lotChanged = 1; }
    } else if (bkind == 7) {
        if (keyp(KEY_SPACE)) { pklot.seed++; changed = 1; }
        if (keyp('-') && pklot.width > 88) { pklot.width -= 4; lotChanged = 1; }
        if (keyp('=') && pklot.width < 124) { pklot.width += 4; lotChanged = 1; }
        if (keyp('[') && pklot.depth > 64) { pklot.depth -= 4; lotChanged = 1; }
        if (keyp(']') && pklot.depth < 92) { pklot.depth += 4; lotChanged = 1; }
    }
#ifdef DE_TRACE
    for (int c = 0; c < FM_COUNT; c++) if (farmS.need[c]) watch(fm_name(c), "%d/%d", farmS.can[c], farmS.need[c]);
    for (int c = 0; c < PD_COUNT; c++) if (poldS.need[c]) watch(pdn_name(c), "%d/%d", poldS.can[c], poldS.need[c]);
    for (int c = 0; c < PG_COUNT; c++) if (pigS.need[c]) watch(pg_name(c), "%d/%d", pigS.can[c], pigS.need[c]);
    for (int c = 0; c < SL_COUNT; c++) if (slS.need[c]) watch(sl_name(c), "%d/%d", slS.can[c], slS.need[c]);
    for (int c = 0; c < VT_COUNT; c++) if (vtS.need[c]) watch(vt_name(c), "%d/%d", vtS.can[c], vtS.need[c]);
    for (int c = 0; c < KS_COUNT; c++) if (ksS.need[c]) watch(ks_name(c), "%d/%d", ksS.can[c], ksS.need[c]);
#endif
    bn_update_common(changed, lotChanged);
}

// the panel's first column: the land on show
static void cart_lot_panel(int x, int y) {
    if (bkind == 0) {
        print("STOLP FARM", x, y, CLR_ORANGE); y += 9;
        print(str("%d m square, seed %u", st_S, stlot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%s, %s", st_peat ? "peat" : "clay", st_summer ? "summer" : "winter"), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d cows, hay %d m3", farmS.cows, farmS.hayM3), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d m2 tilled", farmS.arable), x, y, CLR_LIGHT_GREY); y += 7;
        print(st_summer ? "the herd out" : "the herd in", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= size SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 1) {
        print("POLDER", x, y, CLR_ORANGE); y += 9;
        print(str("%d strips, seed %u", pd_strips, pdlot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d arable, %s", pd_arable, pd_summer ? "summer" : "winter"), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d waters (2: dry)", poldS.components), x, y, CLR_LIGHT_GREY); y += 7;
        print("gemaal, a mill", x, y, CLR_LIGHT_GREY); y += 7;
        print("Q/E: the mill", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= strips SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 2) {
        print("PIG FARM", x, y, CLR_ORANGE); y += 9;
        print(str("%s, seed %u", pglot.type < 0 ? "any farm" : pg_type_name(pglot.type) + 2, pglot.seed), x, y, CLR_WHITE); y += 9;
        print(pg_type_name(pg_type), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d pens, %d pigs", pigS.pens, pigS.pigs), x, y, CLR_LIGHT_GREY); y += 7;
        if (pg_pigs[0]) { print(str("%d sows", pg_pigs[0]), x, y, CLR_LIGHT_GREY); y += 7; }
        if (pg_pigs[1]) { print(str("%d weaners", pg_pigs[1]), x, y, CLR_LIGHT_GREY); y += 7; }
        if (pg_pigs[2]) { print(str("%d finishers", pg_pigs[2]), x, y, CLR_LIGHT_GREY); y += 7; }
        y = SCREEN_H - 23;
        print("-= farm SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 3) {
        print("SLAUGHTERHOUSE", x, y, CLR_ORANGE); y += 9;
        print(str("%s, seed %u", sllot.cut < 0 ? "any plant" : sllot.cut ? "cutting hall" : "no cutting", sllot.seed), x, y, CLR_WHITE); y += 9;
        print(sl_cut ? "cuts its own meat" : "half carcasses out", x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d lairage pens", slS.pens), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d pigs waiting", slS.pigs), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d m of hook rail", slS.rail), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= cutting SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 4) {
        print("VOLKSTUINEN", x, y, CLR_ORANGE); y += 9;
        print(str("%d a row, seed %u", vt_cols, vtlot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d gardens, %d sheds", vtS.gardens, vtS.sheds), x, y, CLR_LIGHT_GREY); y += 7;
        print(vt_summer ? "summer: sown" : "winter: bare beds", x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d m2 tilled", vtS.tilled), x, y, CLR_LIGHT_GREY); y += 7;
        print("a key for each garden", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= gardens SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 5) {
        print("KASSEN", x, y, CLR_ORANGE); y += 9;
        print(str("%s, seed %u", kslot.lit < 0 ? "any season" : kslot.lit ? "lit" : "unlit", kslot.seed), x, y, CLR_WHITE); y += 9;
        print(ks_lit ? "lit: screens drawn" : "unlit (summer)", x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d m of gutter", ksS.gutters), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d m2 glass", ksS.glassM2), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("basin %d m3", ksS.basinM3), x, y, CLR_LIGHT_GREY); y += 7;
        print(ks_house ? "pickers live here" : "pickers in town", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= lit SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    } else if (bkind == 6) {
        static const char *CMIX[] = { "mostly tents", "mixed", "caravans" };
        print("CAMPING", x, y, CLR_ORANGE); y += 9;
        print(str("field %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", cplot.seed), x, y, CLR_WHITE); y += 7;
        print(str("mix: %s", CMIX[cplot.mix]), x, y, CLR_WHITE); y += 9;
        int k3[3] = { 0 }, people = 0;
        for (int i = 0; i < camp_npitch; i++) { k3[camp_pitch[i].kind]++; people += pf.unitPeople[camp_pitch[i].unit]; }
        print(str("%d pitches, %d campers", camp_npitch, people), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d tents %d caravans", k3[0], k3[1]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d mobile homes", k3[2]), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d sanitary blocks", camp_nsan), x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("M mix  SPC seed", x, y, CLR_DARK_GREY); y += 7;
        print("-= width [] bands", x, y, CLR_DARK_GREY);
    } else if (bkind == 7) {
        print("PARK", x, y, CLR_ORANGE); y += 9;
        print(str("site %dx%d m", pf.w, pf.h), x, y, CLR_WHITE); y += 7;
        print(str("seed %u", pklot.seed), x, y, CLR_WHITE); y += 9;
        print(str("%d gates, open 7-23", parkS.gates), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d trees", parkS.trees), x, y, CLR_LIGHT_GREY); y += 7;
        print(str("%d benches", parkS.benches), x, y, CLR_LIGHT_GREY); y += 7;
        print("a tea house, a pond", x, y, CLR_LIGHT_GREY); y += 7;
        y = SCREEN_H - 23;
        print("-= width [] depth SPC", x, y, CLR_DARK_GREY); y += 7;
        print("Q/E level TAB view", x, y, CLR_DARK_GREY);
    }
}

void draw(void) { bn_draw(); }
