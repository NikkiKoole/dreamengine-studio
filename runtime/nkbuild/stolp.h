// nkbuild/stolp.h — a STOLP FARM (a Noord-Holland stolpboerderij, a dairy farm still working in 1999) with
// its land. NOT shelf. The land cart's first kind (nk-land). Checks: nb_farm (below), caps.h (the farmer's
// household), access.h, dark.h.
//
// The stolp is one square under a pyramid roof: everything under it. Front (the dike road, high y) to back:
//   the DWELLING (the kitchen with the daily side door, the front room with the formal front door nobody
//   uses, two bedrooms, the bathroom) | the MILK ROOM (the bulk tank; its outer door for the tanker) beside
//   the STABLE: the cows in a row of standings along the gutter, their troughs at the FEEDING FENCE, the
//   feeding passage behind it | the VIERKANT in the middle, four posts holding the hay from the floor to the
//   ridge | the DEEL down the other side, the big doors at the back for the hay wagons.
// Round it the ERF (the farmyard) inside its own DITCH, a dam with a gate to the road, the garden fenced off,
// trees on the weather side, the dung heap by the stable door. Behind it the LAND: parcels between ditches
// along a farm TRACK, each through a gate on a dam: PASTURE (a trough, the herd's gates open to it) and
// ARABLE (tilled, sown with navkit's own crops: wheat, flax, lentils), and two home pastures beside the erf.
// Ditches are navkit water, 5/7 deep: nobody, no cow, crosses one but on a dam. The fields are navkit farm
// cells (NbCell.farm: tilled + the crop), on navkit's farmable soil (clay or peat: floorMat below the field).
#ifndef NKBUILD_STOLP_H
#define NKBUILD_STOLP_H
#include <stdio.h>
#include "park.h"
#include "norms.h"

typedef struct { int size; uint32_t seed; } StolpLot;
static int st_S, st_S0, st_T0, st_cows, st_summer, st_peat, st_tx, st_E0, st_E1, st_EY0, st_EY1, st_arable;   // (for tests)
enum { ST_W = 120, ST_H = 92 };

static void st_ditch(Prefab *p, int x0, int y0, int x1, int y1) {
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { if (!pf_in(p, x, y, 0)) continue; NbCell *c = pf_at(p, x, y, 0);
        c->cell = NK_CELL_AIR; c->flags &= ~NB_FLOOR; c->room = 0; c->water = 5; c->farm = 0; }
}
static void st_dam(Prefab *p, int x0, int y0, int x1, int y1) {   // dry ground across a ditch
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 0); c->water = 0; c->room = 0; }
}
static void st_area(Prefab *p, int r, int x0, int y0, int x1, int y1) {   // open ground claimed by room r
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 0); if (c->water) continue; c->room = r; }
}

static void stolp_build(Prefab *p, const StolpLot *L) {
    NbRng rng = { L->seed * 2654435761u + 211 }; NbRng *rg = &rng;
    int S = L->size < 22 ? 22 : L->size > 24 ? 24 : L->size;
    const int W = ST_W, H = ST_H, mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mW = NK_MAT_OAK;
    nb_gen_reset();
    // VARIATION: the soil (clay or peat), the season (the herd out on the pasture or in the stable), which
    // parcels are arable and what they grow, mirrored (the stable and the milk room west or east)
    int peat = nb_pick(rg, 2), summer = nb_pick(rg, 2), mirror = nb_pick(rg, 2);
    int soil = peat ? NK_MAT_PEAT : NK_MAT_CLAY;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    int u = ++p->nunit; p->unitPeople[u] = 4;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) pf_at(p, x, y, 0)->floorMat = soil;   // the polder's soil, under all the open ground
    int cx = W / 2, E0 = cx - 24, E1 = cx + 23, EY1 = H - 8, EY0 = EY1 - 39, tx = cx - 1;
    st_S = S; st_peat = peat; st_summer = summer; st_tx = tx; st_E0 = E0; st_E1 = E1; st_EY0 = EY0; st_EY1 = EY1;
    // ---- the dike road, the ditches ----
    for (int y = H - 4; y < H; y++) for (int x = 0; x < W; x++) pf_floor(p, x, y, 0, mC, 0);
    st_ditch(p, 1, EY1 + 1, W - 2, EY1 + 2);                  // along the road
    st_ditch(p, 1, 1, 2, EY1 + 2); st_ditch(p, W - 3, 1, W - 2, EY1 + 2); st_ditch(p, 1, 1, W - 2, 2);   // round the land
    st_ditch(p, 1, EY0 - 2, W - 2, EY0 - 1);                  // between the land and the erf's band
    st_ditch(p, E0 - 2, EY0, E0 - 1, EY1); st_ditch(p, E1 + 1, EY0, E1 + 2, EY1);   // the erf's sides
    // ---- the erf, its gate to the road (a dam 4 wide) ----
    int erf = pf_room(p, RK_YARD, u, 0); st_area(p, erf, E0, EY0, E1, EY1);
    int fd = cx + 8;
    st_dam(p, fd, EY1 + 1, fd + 3, EY1 + 2);
    for (int k = 0; k < 4; k++) { pf_door(p, fd + k, EY1 + 1, 0, u, 0); pf_at(p, fd + k, EY1 + 1, 0)->water = 0; }
    // ---- the stolp ----
    int T0 = EY0 + 8, T1 = T0 + S - 1, S0 = cx - S / 2, S1 = S0 + S - 1, H8 = T1 - 8, DY0 = T1 - 11, C = S - 14;
    int cows = S - 14;   // a standing a row, the stall rows run from the back to the milk room
    st_S0 = S0; st_T0 = T0; st_cows = cows;
    gal_hwall(p, S0, S1, T0, 0, mB); gal_hwall(p, S0, S1, T1, 0, mB); gal_vwall(p, S0, T0, T1, 0, mB); gal_vwall(p, S1, T0, T1, 0, mB);
    gal_hwall(p, S0, S1, H8, 0, mB);
    for (int y = T0; y <= T1; y++) for (int x = S0; x <= S1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_SLATE; }   // the great roof
    // the stable: gutter, standings, troughs at the feeding fence
    int st = pf_room(p, RK_STABLE, u, 0);
    for (int y = T0 + 1; y <= DY0 - 2; y++) { pf_floor(p, S0 + 1, y, 0, mC, st); pf_floor(p, S0 + 2, y, 0, mC, st); pf_floor(p, S0 + 3, y, 0, mC, st);
        pf_set(p, S0 + 4, y, 0, NKP_CELL_RAILING, mW); pf_thing(p, NB_FURN, NKP_FURN_TROUGH, S0 + 3, y, 0); }
    pf_door(p, S0, T0 + 1, 0, u, 0); pf_at(p, S0, T0 + 1, 0)->flags |= NB_ASSOC;   // the herd's door: let out in the morning
    // the milk room
    int dr = pf_room(p, RK_DAIRY, u, 0);
    gal_hwall(p, S0 + 1, S0 + 7, DY0 - 1, 0, mB); gal_vwall(p, S0 + 7, DY0 - 1, H8, 0, mB);
    for (int y = DY0; y < H8; y++) for (int x = S0 + 1; x <= S0 + 6; x++) pf_floor(p, x, y, 0, mC, dr);
    pf_door(p, S0 + 1, DY0 - 1, 0, u, 0);                     // stable -> milk room (shut to the cows)
    pf_door(p, S0, DY0 + 1, 0, u, 0);                         // the tanker's hose
    pf_thing(p, NB_FURN, NKP_FURN_MILK_TANK, S0 + 3, DY0 + 1, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, S0 + 6, DY0, 0);
    // the barn: the feeding passage, the vierkant (hay to the ridge), the deel; its big doors at the back
    int barn = pf_room(p, RK_BARN, u, 0);
    for (int y = T0 + 1; y < H8; y++) for (int x = S0 + 5; x <= S1 - 1; x++) { if (x <= S0 + 7 && y >= DY0 - 1) continue; pf_floor(p, x, y, 0, mW, barn); }
    int k0 = S0 + 9, k1 = k0 + C - 1, ky0 = T0 + 2, ky1 = ky0 + C - 1;
    pf_wall(p, k0, ky0, 0, mW); pf_wall(p, k1, ky0, 0, mW); pf_wall(p, k0, ky1, 0, mW); pf_wall(p, k1, ky1, 0, mW);   // the four posts
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ (int8_t)k0, (int8_t)ky0, 0, (uint8_t)C, (uint8_t)C };   // the hay
    for (int k = 0; k < 3; k++) pf_door(p, S1 - 5 + k, T0, 0, u, 0);
    // the dwelling
    int kit = pf_room(p, RK_KITCHEN, u, 0), liv = pf_room(p, RK_LIVING, u, 0), bA = pf_room(p, RK_BEDROOM, u, 0), bB = pf_room(p, RK_BEDROOM, u, 0), bath = pf_room(p, RK_BATH, u, 0);
    for (int y = H8 + 1; y < T1; y++) { for (int x = S0 + 1; x <= S0 + 7; x++) pf_floor(p, x, y, 0, mW, kit); for (int x = S0 + 9; x <= S0 + 13; x++) pf_floor(p, x, y, 0, mW, liv);
        pf_wall(p, S0 + 8, y, 0, mB); pf_wall(p, S0 + 14, y, 0, mB); }
    for (int y = H8 + 1; y <= T1 - 5; y++) for (int x = S0 + 15; x <= S1 - 1; x++) pf_floor(p, x, y, 0, mW, bA);
    gal_hwall(p, S0 + 15, S1 - 1, T1 - 4, 0, mB);
    for (int y = T1 - 3; y < T1; y++) { for (int x = S0 + 15; x <= S0 + 16; x++) pf_floor(p, x, y, 0, mC, bath); pf_wall(p, S0 + 17, y, 0, mB); for (int x = S0 + 18; x <= S1 - 1; x++) pf_floor(p, x, y, 0, mW, bB); }
    pf_door(p, S0 + 11, T1, 0, u, 0);                         // the front door: weddings and funerals
    pf_door(p, S0, T1 - 3, 0, u, 0);                          // the side door everyone uses
    pf_door(p, S0 + 8, T1 - 4, 0, 0, 0); pf_door(p, S0 + 14, T1 - 6, 0, 0, 0); pf_door(p, S0 + 14, T1 - 2, 0, 0, 0); pf_door(p, S0 + 19, T1 - 4, 0, 0, 0);
    pf_door(p, S0 + 2, H8, 0, 0, 0); pf_door(p, S0 + 11, H8, 0, 0, 0);   // kitchen -> milk room, front room -> barn
    for (int x = S0 + 9; x <= S1 - 1; x++) if (x != S0 + 11 && x != S0 + 14 && x != S0 + 17) gal_window(p, x, T1, 0);
    for (int y = H8 + 2; y < T1; y += 2) if (y != T1 - 3) gal_window(p, S0, y, 0);
    row_kitchen(p, rg, kit, 0, S0 + 1, H8 + 1, S0 + 7, T1 - 1); row_table(p, rg, kit, 0, S0 + 1, H8 + 1, S0 + 7, T1 - 1, 4);
    row_living(p, rg, liv, 0, S0 + 9, H8 + 1, S0 + 13, T1 - 1, 0);
    row_bedroom(p, rg, bA, 0, S0 + 15, H8 + 1, S1 - 1, T1 - 5, 1, 0, 0); row_bedroom(p, rg, bB, 0, S0 + 18, T1 - 3, S1 - 1, T1 - 1, 0, 2, 0);
    row_bath(p, rg, bath, 0, S0 + 15, T1 - 3, S0 + 16, T1 - 1);
    // ---- the erf round it: the garden fenced off, trees on the weather side, the dung heap ----
    { int gx0 = S1 + 3, gy0 = T1 - 5, gard = pf_room(p, RK_GARDEN, u, 0);
      for (int y = gy0; y < EY1; y++) for (int x = gx0; x < E1; x++) pf_at(p, x, y, 0)->room = gard;
      for (int x = gx0 - 1; x <= E1; x++) { pf_set(p, x, gy0 - 1, 0, NKP_CELL_RAILING, mW); pf_at(p, x, gy0 - 1, 0)->room = 0; }
      for (int y = gy0 - 1; y <= EY1; y++) { pf_set(p, gx0 - 1, y, 0, NKP_CELL_RAILING, mW); pf_at(p, gx0 - 1, y, 0)->room = 0; }
      pf_door(p, gx0 - 1, gy0 + 2, 0, u, 0);
      for (int y = gy0 + 1; y <= gy0 + 3; y++) for (int x = gx0 + 6; x <= E1 - 2; x++) pf_at(p, x, y, 0)->farm = NB_TILLED | NK_CROP_LENTILS;   // the kitchen garden
      pk_tree(p, gx0 + 2, EY1 - 3); }
    for (int y = EY0 + 2; y <= EY1 - 2; y += 6) pk_tree(p, E0 + 2, y);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ (int8_t)(S0 - 5), (int8_t)(T0 + 3), 0, 3, 3 };   // the dung heap
    // ---- the land: the track, the parcels, their gates; two home pastures beside the erf ----
    int track = pf_room(p, RK_PATH, u, 0);
    for (int y = 3; y <= EY0 - 1; y++) for (int x = tx; x <= tx + 2; x++) { NbCell *c = pf_at(p, x, y, 0); c->water = 0; pf_floor(p, x, y, 0, NK_MAT_GRAVEL, track); }
    st_ditch(p, tx - 2, 3, tx - 1, EY0 - 3); st_ditch(p, tx + 3, 3, tx + 4, EY0 - 3);
    for (int k = 0; k < 3; k++) { pf_door(p, tx + k, EY0 - 1, 0, u, 0); pf_at(p, tx + k, EY0 - 1, 0)->flags |= NB_ASSOC; }   // the back gate: the herd goes out this way
    static const int ry0[3] = { 3, 17, 31 }; const int rh = 12;
    st_ditch(p, 3, 15, W - 4, 16); st_ditch(p, 3, 29, W - 4, 30);
    for (int y = 3; y <= EY0 - 3; y++) for (int x = tx; x <= tx + 2; x++) { NbCell *c = pf_at(p, x, y, 0); c->water = 0; c->room = track; c->flags |= NB_FLOOR; c->floorMat = NK_MAT_GRAVEL; }
    int arableA = nb_rnd(rg, 6), arableB = (arableA + 1 + nb_rnd(rg, 5)) % 6;
    if (!nb_vary) { arableA = 0; arableB = 4; }
    int crops[2] = { NK_CROP_WHEAT, nb_pick(rg, 2) ? NK_CROP_LENTILS : NK_CROP_FLAX }, nar = 0, cowsOut = summer ? cows : 0;
    st_arable = 0;
    int pastures[8], np = 0;
    for (int k = 0; k < 6; k++) {
        int side = k % 2, row = k / 2, y0 = ry0[row], y1 = y0 + rh - 1, x0 = side ? tx + 5 : 3, x1 = side ? W - 4 : tx - 3;
        int ar = k == arableA || k == arableB;
        int r = pf_room(p, ar ? RK_ARABLE : RK_PASTURE, u, 0); st_area(p, r, x0, y0, x1, y1);
        int my = y0 + rh / 2 - 1, dx = side ? tx + 3 : tx - 1, damx = side ? tx + 4 : tx - 2;
        st_dam(p, damx, my, damx, my + 2);
        for (int j = 0; j < 3; j++) { pf_door(p, dx, my + j, 0, u, 0); pf_at(p, dx, my + j, 0)->water = 0; if (!ar) pf_at(p, dx, my + j, 0)->flags |= NB_ASSOC;
            pf_at(p, damx, my + j, 0)->water = 0; pf_at(p, damx, my + j, 0)->room = ar ? track : r; }   // (the dam: the pasture's own ground, or the track's)
        if (ar) { int cr = crops[nar++ % 2]; st_arable++;
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (!pf_at(p, x, y, 0)->water) pf_at(p, x, y, 0)->farm = NB_TILLED | cr; }
        else { pf_thing(p, NB_FURN, NKP_FURN_TROUGH, side ? x0 + 2 : x1 - 2, y0 + 1, 0); pastures[np++] = r; }
    }
    for (int side = 0; side < 2; side++) {   // the home pastures, beside the erf: the herd's first stop
        int x0 = side ? E1 + 3 : 3, x1 = side ? W - 4 : E0 - 3;
        int r = pf_room(p, RK_PASTURE, u, 0); st_area(p, r, x0, EY0, x1, EY1);
        int my = EY0 + 10, dx = side ? E1 + 1 : E0 - 1, damx = side ? E1 + 2 : E0 - 2;
        st_dam(p, damx, my, damx, my + 2);
        for (int j = 0; j < 3; j++) { pf_door(p, dx, my + j, 0, u, 0); pf_at(p, dx, my + j, 0)->water = 0; pf_at(p, dx, my + j, 0)->flags |= NB_ASSOC; pf_at(p, damx, my + j, 0)->water = 0; pf_at(p, damx, my + j, 0)->room = r; }
        pf_thing(p, NB_FURN, NKP_FURN_TROUGH, side ? x0 + 2 : x1 - 2, EY0 + 2, 0); pastures[np++] = r;
    }
    // ---- the herd: in the stable (winter), out on the pastures (summer) ----
    for (int k = 0; k < cows; k++) {
        if (!cowsOut) { pf_thing(p, NB_ANIMAL, NK_ANIMAL_GRAZER, S0 + 2, T0 + 1 + k, 0); continue; }
        int r = pastures[k % np], placed = 0;
        for (int t = 0; t < 400 && !placed; t++) { int x = 3 + nb_rnd(rg, W - 6), y = 3 + nb_rnd(rg, EY1 - 3);
            if (pf_at(p, x, y, 0)->room == r && pf_thing_at(p, x, y, 0) < 0 && pf_walkable(p, x, y, 0)) { pf_thing(p, NB_ANIMAL, NK_ANIMAL_GRAZER, x, y, 0); placed = 1; } }
    }
    p->entX = fd; p->entY = EY1 + 3;
    NB_GEN("%s polder, %s; %d cows, %d parcels arable (%s and %s), the stable %s", peat ? "a peat" : "a clay", summer ? "summer: the herd out" : "winter: the herd in",
           cows, st_arable, nk_crop_name(crops[0]), nk_crop_name(crops[1]), mirror ? "east" : "west");
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}

// ---------- FARM norms (a stolp: a household with a STABLE and a BARN) ----------
//   SOIL     every arable cell is farmable by navkit's own rule (IsFarmableSoil: open ground, nothing built,
//            dry, natural soil below: dirt, clay, sand, peat or gravel), tilled and sown
//   REACH    the farmer walks from the house to every parcel (across the ditches only on the dams)
//   WAGON    a hay wagon (2 x 2) gets from every parcel to the deel, through the gates and the barn doors
//   GRAZE    let out (the doors the herd may pass), the cows from their standings reach a pasture with a
//            trough, and never an arable field, the garden, the house or the road
//   STALLS   a standing at a trough for every cow
//   HAY      the vierkant holds a winter's hay: its floor x 8 m (to the ridge) >= 28 m3 a cow (our rule)
//   MILK     the tanker (3 x 3) from the road reaches the milk room's door; the milk room is reached from
//            the stable without crossing the dwelling
enum { FM_SOIL, FM_REACH, FM_WAGON, FM_GRAZE, FM_STALLS, FM_HAY, FM_MILK, FM_COUNT };
static const char *fm_name(int c) { static const char *n[] = { "soil", "reach", "wagon", "graze", "stalls", "hay", "milk" }; return n[c]; }
typedef struct { int farms, cows, standings, arable, hayM3, can[FM_COUNT], need[FM_COUNT]; } NbFarmScore;
// navkit IsFarmableSoil, for a prefab cell at z 0 (the soil is floorMat below open ground)
static int nb_farmable(const Prefab *p, int x, int y) {
    const NbCell *c = &p->c[0][y][x];
    if (c->cell != NK_CELL_AIR || (c->flags & NB_FLOOR) || c->water || !pf_walkable(p, x, y, 0)) return 0;
    int m = c->floorMat ? c->floorMat : NK_MAT_DIRT;
    return m == NK_MAT_DIRT || m == NK_MAT_CLAY || m == NK_MAT_SAND || m == NK_MAT_PEAT || m == NK_MAT_GRAVEL;
}
// can an n x n box (a wagon, a lorry) get from a box inside `from` to one touching `to` (cell masks)?
static int nb_box_reach(const Prefab *p, int n, uint8_t from[NB_H][NB_W], int fromAll, uint8_t to[NB_H][NB_W], int toAll) {
    static uint8_t ok[NB_H][NB_W], seen[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H];
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { ok[y][x] = pf_walkable(p, x, y, 0) && p->c[0][y][x].cell != NKP_CELL_RAILING; seen[y][x] = 0; }
    int h = 0, t = 0;
#define BOX_ALL(X, Y, M, ALL) ({ int a_ = 1, o_ = 0; for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { int v = (M)[(Y) + j][(X) + i]; a_ &= v; o_ |= v; } (ALL) ? a_ : o_; })
#define BOX_OK(X, Y) ((X) >= 0 && (Y) >= 0 && (X) + n <= p->w && (Y) + n <= p->h && ({ int g_ = 1; for (int j = 0; j < n && g_; j++) for (int i = 0; i < n; i++) if (!ok[(Y) + j][(X) + i]) { g_ = 0; break; } g_; }))
    for (int y = 0; y + n <= p->h; y++) for (int x = 0; x + n <= p->w; x++) if (BOX_OK(x, y) && BOX_ALL(x, y, from, fromAll)) { seen[y][x] = 1; qx[t] = x; qy[t++] = y; }
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    while (h < t) { int x = qx[h], y = qy[h++];
        if (BOX_ALL(x, y, to, toAll)) return 1;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (nx < 0 || ny < 0 || seen[ny][nx] || !BOX_OK(nx, ny)) continue; seen[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } }
#undef BOX_ALL
#undef BOX_OK
    return 0;
}
static NbFarmScore nb_farm(const Prefab *p) {
    NbFarmScore s = { 0 };
    char m[96];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int stable = 0, barn = 0;   // a farm: a household with a stable AND a barn (a castle has a stable too)
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_STABLE && p->room[r].unit > 0 && p->room[r].cells && p->unitPeople[p->room[r].unit]) stable = r;
    if (!stable) return s;
    int u = p->room[stable].unit;
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_BARN && p->room[r].unit == u && p->room[r].cells) barn = r;
    if (!barn) return s;
    s.farms = 1; for (int c = 0; c < FM_COUNT; c++) s.need[c] = 1;
    for (int i = 0; i < p->nthing; i++) if (p->thing[i].kind == NB_ANIMAL && p->thing[i].type == NK_ANIMAL_GRAZER) s.cows++;
    // SOIL
    { int bad = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r || p->room[r].kind != RK_ARABLE) continue;
          s.arable++; if (!nb_farmable(p, x, y) || !(p->c[0][y][x].farm & NB_TILLED) || !(p->c[0][y][x].farm & 0x7f)) bad++; }
      s.can[FM_SOIL] = !bad; if (bad) { snprintf(m, sizeof m, "%d m2 of arable field navkit can't farm (or not sown)", bad); nb_note(NF_NORM, m); } }
    // REACH: the farmer from the kitchen
    { memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (r && p->room[r].unit == u && p->room[r].kind == RK_KITCHEN && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1; }
      nb_walk(p, u, WALK_SEEDED);
      int miss = 0; for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; if (p->room[r].unit != u || !p->room[r].cells || (k != RK_PASTURE && k != RK_ARABLE)) continue; if (!of_room_reached(p, r)) miss++; }
      s.can[FM_REACH] = !miss; if (miss) { snprintf(m, sizeof m, "%d parcels the farmer can't walk to", miss); nb_note(NF_NORM, m); } }
    // WAGON: from every parcel to the barn (a box that fits in the barn)
    { static uint8_t from[NB_H][NB_W], to[NB_H][NB_W]; int miss = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; to[y][x] = r && p->room[r].kind == RK_BARN && p->room[r].unit == u; }
      for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; if (p->room[r].unit != u || !p->room[r].cells || (k != RK_PASTURE && k != RK_ARABLE)) continue;
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) from[y][x] = p->c[0][y][x].room == r;
          if (!nb_box_reach(p, 2, from, 1, to, 1)) miss++; }
      s.can[FM_WAGON] = !miss; if (miss) { snprintf(m, sizeof m, "%d parcels a hay wagon can't bring in to the deel", miss); nb_note(NF_NORM, m); } }
    // GRAZE: the herd let out (the -2 walker: open doors and the doors the herd may pass)
    { memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == stable && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1;
      nb_walk(p, -2, WALK_SEEDED);
      int trough = 0, wrong = 0;
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[0][t->y][t->x].room;
          if (t->type == NKP_FURN_TROUGH && t->kind == NB_FURN && r && p->room[r].kind == RK_PASTURE && nb_walk_reaches_thing(t)) trough = 1; }
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (!nb_walked[0][y][x]) continue; int r = p->c[0][y][x].room;
          if (!r) { if (p->c[0][y][x].cell == NK_CELL_AIR && !(p->c[0][y][x].flags & NB_FLOOR) && p->c[0][y][x].water) continue; if (p->c[0][y][x].cell != NK_CELL_DOOR) wrong |= 4; continue; }   // off the farm: the road
          int k = p->room[r].kind; if (k == RK_ARABLE) wrong |= 1; if (k == RK_GARDEN) wrong |= 2; if (k == RK_LIVING || k == RK_KITCHEN || k == RK_BEDROOM || k == RK_BATH) wrong |= 8; }
      s.can[FM_GRAZE] = trough && !wrong;
      if (!trough) nb_note(NF_NORM, "the herd can't get to a pasture with a trough");
      if (wrong) { snprintf(m, sizeof m, "the herd gets %s%s%s%s", wrong & 1 ? "onto an arable field " : "", wrong & 2 ? "into the garden " : "", wrong & 4 ? "onto the road " : "", wrong & 8 ? "into the house" : ""); nb_note(NF_NORM, m); } }
    // STALLS
    { int stand = 0;   // a standing: a trough in the stable with room beside it for the cow
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->kind != NB_FURN || t->type != NKP_FURN_TROUGH || t->z || p->c[0][t->y][t->x].room != stable) continue;
          int by = 0; for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, 0) && p->c[0][y][x].room == stable && pf_walkable(p, x, y, 0)) by = 1; }
          stand += by; }
      s.standings = stand; s.can[FM_STALLS] = s.cows && stand >= s.cows;
      if (!s.can[FM_STALLS]) { snprintf(m, sizeof m, "%d standings at a trough for %d cows", stand, s.cows); nb_note(NF_NORM, m); } }
    // HAY
    { int area = 0; for (int i = 0; i < p->npile; i++) { const NbPile *P = &p->pile[i]; int r = p->c[P->z][P->y + P->h / 2][P->x + P->w / 2].room; if (r && p->room[r].kind == RK_BARN) area += P->w * P->h; }   // (its middle: a corner may be a post)
      s.hayM3 = area * 8; s.can[FM_HAY] = s.hayM3 >= 28 * s.cows;
      if (!s.can[FM_HAY]) { snprintf(m, sizeof m, "%d m3 of hay for %d cows (28 m3 a cow)", s.hayM3, s.cows); nb_note(NF_NORM, m); } }
    // MILK
    { int dairy = 0, tank = 0, inside = 0;
      for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_DAIRY && p->room[r].unit == u && p->room[r].cells) dairy = r;
      if (dairy) {
          static uint8_t from[NB_H][NB_W], to[NB_H][NB_W]; memset(to, 0, sizeof to);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) from[y][x] = y >= p->h - 4 && !p->c[0][y][x].room;
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR || !nb_door_of(p, dairy, x, y, 0)) continue;
              for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];   // the yard outside the milk room's door
                  if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room && rk_outdoor(p->room[p->c[0][ny][nx].room].kind)) to[ny][nx] = 1; } }
          tank = nb_box_reach(p, 3, from, 1, to, 0);
          memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r) continue; int k = p->room[r].kind;
              if (r == stable && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1;
              if (p->room[r].unit == u && (k == RK_LIVING || k == RK_KITCHEN || k == RK_BEDROOM || k == RK_BATH)) nb_avoid[0][y][x] = 1; }
          nb_walk(p, u, WALK_SEEDED); inside = of_room_reached(p, dairy); }
      s.can[FM_MILK] = dairy && tank && inside;
      if (!s.can[FM_MILK]) nb_note(NF_NORM, !dairy ? "no milk room" : !tank ? "the milk tanker can't get to the milk room's door" : "the milk room only through the house"); }
    return s;
}
#endif
