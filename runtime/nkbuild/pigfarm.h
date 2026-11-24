// nkbuild/pigfarm.h — a PIG FARM as Brabant builds them (an intensive varkenshouderij, around 1999). NOT shelf. The
// land cart's third kind (nk-land). Checks: nb_pigs (below), access.h (the staff: a wc, water, a table),
// caps.h (the farmer's household), dark.h.
//
// A closed world behind a FENCE (the clean zone), and the dirty world outside it where the trucks stay. Inside:
// three long low SHEDS side by side, each a drive aisle down the middle with PENS either side on SLATTED floors
// over the manure pit (a trough in each, a gate the pigs can be driven through), daylight strips in the side
// walls, an AIR SCRUBBER at the head of each shed; the CENTRAL CORRIDOR along the sheds' feet; the LOADING BAY
// (the pigs go out, nothing comes back in: its inner door opens only for pigs being driven); the feed SILOS
// inside the fence, filled over it; the clean yard. The only way in for people is the HYGIENE LOCK: the office,
// the dirty changing room, the SHOWER, the clean changing room, then the corridor. Outside the fence: the DIRTY
// ROAD along it (the pig truck at the bay, the feed truck at the silos, the rendering truck at the CADAVER BIN
// that stands in the fence, the manure truck at the MANURE OUTLET), the farmhouse and its yard at the road.
// The seed picks the farm: a closed farm (sows, weaners, finishers), a sow farm (sows and weaners: it sells
// piglets), or a finishing farm (finishers in every shed).
#ifndef NKBUILD_PIGFARM_H
#define NKBUILD_PIGFARM_H
#include <stdio.h>
#include "stolp.h"   // nb_box_reach (the trucks)

typedef struct { int type; uint32_t seed; } PigLot;   // type: 0 closed, 1 sow farm, 2 finishing farm (-1: the seed picks)
static int pg_type, pg_pigs[3], pg_pens;   // (for tests)
enum { PG_W = 120, PG_H = 92, PG_FX0 = 24, PG_FX1 = 98, PG_FY0 = 4, PG_FY1 = 78 };
static const char *pg_type_name(int t) { return t == 0 ? "a closed farm" : t == 1 ? "a sow farm" : "a finishing farm"; }

static void pigfarm_build(Prefab *p, const PigLot *L) {
    NbRng rng = { L->seed * 2654435761u + 233 }; NbRng *rg = &rng;
    const int W = PG_W, H = PG_H, X0 = PG_FX0, X1 = PG_FX1, Y0 = PG_FY0, Y1 = PG_FY1, mB = NK_MAT_BRICK, mC = NK_MAT_CONCRETE, mI = NK_MAT_IRON;
    nb_gen_reset();
    // VARIATION: the farm (closed, sow, finishing), the farmhouse's place along the road
    int type = L->type >= 0 && L->type <= 2 ? L->type : nb_pick(rg, 3);
    pg_type = type; pg_pigs[0] = pg_pigs[1] = pg_pigs[2] = 0; pg_pens = 0;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) pf_at(p, x, y, 0)->floorMat = NK_MAT_SAND;   // the Brabant sand
    int u = ++p->nunit; p->unitPeople[u] = 4; p->unitShop[u] = SHOP_PIGFARM + 1;
    // ---- the road, the dirty road along the fence ----
    for (int y = H - 4; y < H; y++) for (int x = 0; x < W; x++) pf_floor(p, x, y, 0, mC, 0);
    for (int y = Y1 + 1; y <= H - 6; y++) for (int x = X0; x <= W - 14; x++) pf_floor(p, x, y, 0, mC, 0);
    // ---- the fence ----
    for (int x = X0; x <= X1; x++) { pf_set(p, x, Y0, 0, NK_CELL_RAILING, mI); pf_set(p, x, Y1, 0, NK_CELL_RAILING, mI); }
    for (int y = Y0; y <= Y1; y++) { pf_set(p, X0, y, 0, NK_CELL_RAILING, mI); pf_set(p, X1, y, 0, NK_CELL_RAILING, mI); }
    // ---- the sheds: an aisle, pens either side, a scrubber at the head ----
    static const int shedKind[3][3] = { { RK_SOWPEN, RK_WEANERPEN, RK_FINISHPEN }, { RK_SOWPEN, RK_WEANERPEN, RK_WEANERPEN }, { RK_FINISHPEN, RK_FINISHPEN, RK_FINISHPEN } };
    const int SY0 = 8, SY1 = 69;   // a shed's walls (rows): pens from 9, 15 a side
    for (int s = 0; s < 3; s++) {
        int x0 = 30 + 22 * s, kind = shedKind[type][s];
        gal_hwall(p, x0, x0 + 19, SY0, 0, mB); gal_hwall(p, x0, x0 + 19, SY1, 0, mB); gal_vwall(p, x0, SY0, SY1, 0, mB); gal_vwall(p, x0 + 19, SY0, SY1, 0, mB);
        int aisle = pf_room(p, RK_HALL, u, 0);
        for (int y = SY0 + 1; y < SY1; y++) for (int x = x0 + 9; x <= x0 + 10; x++) pf_floor(p, x, y, 0, mC, aisle);
        for (int y = SY0 + 1; y < SY1; y++) { pf_set(p, x0 + 8, y, 0, NK_CELL_RAILING, mI); pf_set(p, x0 + 11, y, 0, NK_CELL_RAILING, mI); }
        for (int k = 0; k < 15; k++) for (int side = 0; side < 2; side++) {
            int a = side ? x0 + 12 : x0 + 1, b = a + 6, y0 = SY0 + 1 + 4 * k, y1 = y0 + 2;
            int r = pf_room(p, kind, u, 0); pg_pens++;
            for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, NKP_MAT_SLATS, r);
            if (k < 14) for (int x = a; x <= b; x++) pf_set(p, x, y1 + 1, 0, NK_CELL_RAILING, mI);
            int gx = side ? x0 + 11 : x0 + 8;
            pf_door(p, gx, y0 + 1, 0, u, 0); pf_at(p, gx, y0 + 1, 0)->flags |= NB_ASSOC;   // the pen's gate: driven out
            pf_thing(p, NB_FURN, NKP_FURN_TROUGH, side ? b : a, y0 + 1, 0);
            int n = kind == RK_SOWPEN ? 9 : kind == RK_WEANERPEN ? 18 : 19, placed = 0, si = kind == RK_SOWPEN ? 0 : kind == RK_WEANERPEN ? 1 : 2;
            for (int y = y0; y <= y1 && placed < n; y++) for (int x = a; x <= b && placed < n; x++) if (pf_thing_at(p, x, y, 0) < 0 && (x + y + k) % (kind == RK_SOWPEN ? 2 : 1) == 0) { pf_thing(p, NB_ANIMAL, NK_ANIMAL_GRAZER, x, y, 0); placed++; }
            pg_pigs[si] += placed;
        }
        for (int x = x0 + 1; x <= x0 + 7; x++) pf_wall(p, x, SY1 - 1, 0, mB);   // (the row left under the last pens)
        for (int x = x0 + 12; x <= x0 + 18; x++) pf_wall(p, x, SY1 - 1, 0, mB);
        for (int y = SY0 + 2; y < SY1 - 1; y += 4) { gal_window(p, x0, y, 0); gal_window(p, x0 + 19, y, 0); }   // the daylight strip
        pf_door(p, x0 + 9, SY1, 0, 0, 0); pf_door(p, x0 + 10, SY1, 0, 0, 0);   // the aisle onto the central corridor
        // the air scrubber at the head of the shed
        int sc = pf_room(p, RK_SCRUBBER, u, 0);
        gal_hwall(p, x0 + 5, x0 + 14, Y0, 0, mB); gal_vwall(p, x0 + 5, Y0, SY0, 0, mB); gal_vwall(p, x0 + 14, Y0, SY0, 0, mB);
        for (int y = Y0 + 1; y < SY0; y++) for (int x = x0 + 6; x <= x0 + 13; x++) pf_floor(p, x, y, 0, mC, sc);
        pf_door(p, x0 + 9, SY0, 0, u, 0);
        for (int y = SY0; y <= SY1; y++) for (int x = x0; x <= x0 + 19; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_IRON; }   // the shed's roof
    }
    // ---- the central corridor along the sheds' feet; its door to the clean yard ----
    int cor = pf_room(p, RK_HALL, u, 0), CY = SY1 + 1;
    for (int y = CY; y <= CY + 1; y++) for (int x = 29; x <= X1 - 2; x++) pf_floor(p, x, y, 0, mC, cor);
    gal_hwall(p, 28, X1 - 1, CY + 2, 0, mB); gal_vwall(p, X1 - 1, SY1, CY + 2, 0, mB);
    for (int x = 29; x <= X1 - 1; x++) if (pf_at(p, x, SY1, 0)->cell == NK_CELL_AIR) pf_wall(p, x, SY1, 0, mB);   // between the sheds
    pf_door(p, 40, CY + 2, 0, 0, 0); pf_door(p, 29, SY1, 0, 0, 0); pf_door(p, X1 - 3, SY1, 0, 0, 0);   // the yard south, and round the sheds
    // ---- the loading bay: through the fence; its inner door opens only for pigs being driven ----
    int bay = pf_room(p, RK_LOADING, u, 0);
    for (int y = CY + 3; y < Y1; y++) for (int x = 60; x <= 64; x++) pf_floor(p, x, y, 0, mC, bay);
    gal_vwall(p, 59, CY + 2, Y1, 0, mB); gal_vwall(p, 65, CY + 2, Y1, 0, mB); gal_hwall(p, 59, 65, Y1, 0, mB);
    pf_door(p, 62, CY + 2, 0, NB_BLDKEY + 9, 0); pf_at(p, 62, CY + 2, 0)->flags |= NB_ASSOC;   // (nobody holds that key: pigs only, one way)
    pf_door(p, 62, Y1, 0, u, 0);                                                                 // the truck's side
    // ---- the hygiene lock, the office: the only way in for people ----
    { int of = pf_room(p, RK_OFFICE, u, 0), dc = pf_room(p, RK_CHANGING, u, 0), sh = pf_room(p, RK_HYGIENE, u, 0), cc = pf_room(p, RK_CHANGING, u, 0);
      gal_hwall(p, 13, 20, 62, 0, mB); gal_vwall(p, 13, 62, CY + 3, 0, mB); gal_vwall(p, 20, 62, 68, 0, mB); gal_hwall(p, 13, 28, 68, 0, mB); gal_hwall(p, 13, 28, CY + 3, 0, mB);
      gal_vwall(p, 20, 68, CY + 3, 0, mB); gal_vwall(p, X0, 68, CY + 3, 0, mB); gal_vwall(p, 28, 68, CY + 3, 0, mB);
      for (int y = 63; y <= 67; y++) for (int x = 14; x <= 19; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, of);
      for (int y = 69; y <= CY + 2; y++) { for (int x = 14; x <= 19; x++) pf_floor(p, x, y, 0, mC, dc); for (int x = 21; x <= 23; x++) pf_floor(p, x, y, 0, mC, sh); for (int x = 25; x <= 27; x++) pf_floor(p, x, y, 0, mC, cc); }
      pf_door(p, 13, 65, 0, u, 0);                            // the office, from the yard (visitors ring here)
      pf_door(p, 17, 68, 0, 0, 0); pf_door(p, 20, CY, 0, 0, 0); pf_door(p, X0, CY, 0, 0, 0); pf_door(p, 28, CY, 0, 0, 0);
      gal_window(p, 13, 64, 0); gal_window(p, 16, 62, 0);
      pf_thing(p, NB_FURN, NK_FURN_DESK, 14, 63, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 15, 63, 0); pf_thing(p, NB_FURN, NK_FURN_TAP, 19, 63, 0);
      row_table(p, rg, of, 0, 14, 64, 19, 67, 4);
      for (int y = 69; y <= CY + 2; y++) pf_thing(p, NB_FURN, NKP_FURN_LOCKER, 14, y, 0);
      pf_thing(p, NB_FURN, NK_FURN_TOILET, 19, 69, 0); pf_thing(p, NB_FURN, NK_FURN_SINK, 19, CY + 2, 0);
      pf_thing(p, NB_FURN, NKP_FURN_SHOWER, 21, 69, 0); pf_thing(p, NB_FURN, NKP_FURN_SHOWER, 23, 69, 0);
      for (int x = 25; x <= 27; x++) { pf_thing(p, NB_FURN, NKP_FURN_CLOTHES_RACK, x, 69, 0); pf_thing(p, NB_FURN, NKP_FURN_CLOTHES_RACK, x, CY + 2, 0); }   // the farm's own overalls and boots
      for (int y = 62; y <= CY + 3; y++) for (int x = 13; x <= 28; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mC; } }
    // the fence round the hygiene lock: the building is the fence there
    for (int y = 68; y <= CY + 3; y++) if (pf_at(p, X0, y, 0)->cell == NK_CELL_RAILING) pf_wall(p, X0, y, 0, mB);
    // ---- the silos (filled over the fence), the cadaver bin in the fence, the manure outlet ----
    for (int s = 0; s < 3; s++) { int x0 = 30 + 22 * s; pf_thing(p, NB_FURN, NKP_FURN_SILO, x0 + 3, Y1 - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_SILO, x0 + 16, Y1 - 1, 0); }
    pf_thing(p, NB_FURN, NKP_FURN_CADAVER_BIN, 40, Y1 + 1, 0);
    pf_thing(p, NB_FURN, NKP_FURN_MANURE_OUTLET, 86, Y1 + 1, 0);
    // ---- the clean yard: what's left inside the fence ----
    int yard = pf_room(p, RK_YARD, u, 0);
    for (int y = Y0 + 1; y < Y1; y++) for (int x = X0 + 1; x < X1; x++) { NbCell *c = pf_at(p, x, y, 0); if (c->cell == NK_CELL_AIR && !c->room) c->room = yard; }
    // ---- the farmhouse at the road ----
    { int hx = 1 + (nb_vary ? nb_rnd(rg, 2) : 0), hy = 70;
      int liv = pf_room(p, RK_LIVING, u, 0), kit = pf_room(p, RK_KITCHEN, u, 0), bath = pf_room(p, RK_BATH, u, 0), bA = pf_room(p, RK_BEDROOM, u, 0), bB = pf_room(p, RK_BEDROOM, u, 0);
      gal_hwall(p, hx, hx + 9, hy, 0, mB); gal_hwall(p, hx, hx + 9, hy + 14, 0, mB); gal_vwall(p, hx, hy, hy + 14, 0, mB); gal_vwall(p, hx + 9, hy, hy + 14, 0, mB);
      gal_hwall(p, hx, hx + 9, hy + 6, 0, mB); gal_hwall(p, hx, hx + 9, hy + 10, 0, mB); gal_vwall(p, hx + 5, hy + 6, hy + 14, 0, mB);
      for (int y = hy + 1; y <= hy + 5; y++) for (int x = hx + 1; x <= hx + 8; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, liv);
      for (int y = hy + 7; y <= hy + 9; y++) { for (int x = hx + 1; x <= hx + 4; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, kit); for (int x = hx + 6; x <= hx + 8; x++) pf_floor(p, x, y, 0, mC, bath); }
      for (int y = hy + 11; y <= hy + 13; y++) { for (int x = hx + 1; x <= hx + 4; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, bA); for (int x = hx + 6; x <= hx + 8; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, bB); }
      pf_door(p, hx + 9, hy + 3, 0, u, 0); pf_door(p, hx + 2, hy + 6, 0, 0, 0); pf_door(p, hx + 7, hy + 6, 0, 0, 0); pf_door(p, hx + 2, hy + 10, 0, 0, 0); pf_door(p, hx + 7, hy + 10, 0, 0, 0);
      gal_window(p, hx + 3, hy, 0); gal_window(p, hx + 6, hy, 0); gal_window(p, hx + 3, hy + 14, 0); gal_window(p, hx + 7, hy + 14, 0);
      row_living(p, rg, liv, 0, hx + 1, hy + 1, hx + 8, hy + 5, 4); row_kitchen(p, rg, kit, 0, hx + 1, hy + 7, hx + 4, hy + 9); row_bath(p, rg, bath, 0, hx + 6, hy + 7, hx + 8, hy + 9);
      row_bedroom(p, rg, bA, 0, hx + 1, hy + 11, hx + 4, hy + 13, 1, 0, 0); row_bedroom(p, rg, bB, 0, hx + 6, hy + 11, hx + 8, hy + 13, 0, 2, 0);
      for (int y = hy; y <= hy + 14; y++) for (int x = hx; x <= hx + 9; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_SLATE; } }
    p->entX = 16; p->entY = H - 5;
    NB_GEN("%s: %d sows, %d weaners, %d finishers in %d pens", pg_type_name(type), pg_pigs[0], pg_pigs[1], pg_pigs[2], pg_pens);
    pf_roof_indoor(p, NK_MAT_IRON);
    pf_finish(p);
}

// ---------- PIG FARM norms (unitShop SHOP_PIGFARM), after Dutch biosecurity practice and the Varkensbesluit ----------
//   SHOWER   nobody gets from outside to the pigs (a pen, an aisle, the corridor) without passing the shower
//   LOADING  every pen's pigs can be driven to the loading bay without passing the hygiene lock, and the pig truck
//            (3 x 3) reaches the bay's outer door from the road without coming inside the fence
//   CADAVER  the cadaver bin is filled from inside (the staff reach it without leaving the clean zone) and
//            emptied from outside (the rendering truck beside it, outside the fence)
//   SILOS    every feed silo is filled from outside the fence (the feed truck within 2 m)
//   SPACE    the floor a pig: 2.25 m2 a sow in a group, 0.3 a weaner, 0.8 a finisher (the Varkensbesluit's minima)
//   MANURE   every pen on slats over the manure pit, and a manure outlet the manure truck reaches from the road
//   AIR      every shed's air goes out through a scrubber (a scrubber's door on the aisle every pen opens onto)
enum { PG_SHOWER, PG_LOADING, PG_CADAVER, PG_SILOS, PG_SPACE, PG_MANURE, PG_AIR, PG_COUNT };
static const char *pg_name(int c) { static const char *n[] = { "shower", "loading", "cadaver", "silos", "space", "manure", "air" }; return n[c]; }
typedef struct { int farms, pens, pigs, can[PG_COUNT], need[PG_COUNT]; } NbPigScore;
static int pg_pen(int k) { return k == RK_SOWPEN || k == RK_WEANERPEN || k == RK_FINISHPEN; }
static NbPigScore nb_pigs(const Prefab *p) {
    NbPigScore s = { 0 };
    char m[96];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_PIGFARM + 1) u = k;
    if (!u) return s;
    s.farms = 1; for (int c = 0; c < PG_COUNT; c++) s.need[c] = 1;
    static int pigs[NB_MAXROOM]; memset(pigs, 0, sizeof pigs);
    for (int i = 0; i < p->nthing; i++) if (p->thing[i].kind == NB_ANIMAL) { pigs[p->c[0][p->thing[i].y][p->thing[i].x].room]++; s.pigs++; }
    int bay = 0; for (int r = 1; r < p->nroom; r++) { if (pg_pen(p->room[r].kind) && p->room[r].cells) s.pens++; if (p->room[r].kind == RK_LOADING && p->room[r].unit == u) bay = r; }
    // SHOWER: from outside with the farm's keys, the shower shut
    { memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (r && p->room[r].kind == RK_HYGIENE) nb_avoid[0][y][x] = 1; }
      memset(nb_seed, 0, sizeof nb_seed[0] * p->d);
      for (int x = 0; x < p->w; x++) nb_seed[0][p->h - 1][x] = 1;
      nb_walk(p, u, WALK_SEEDED);
      int in = 0; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (!nb_walked[0][y][x]) continue; int r = p->c[0][y][x].room; if (r && p->room[r].unit == u && (pg_pen(p->room[r].kind) || p->room[r].kind == RK_HALL)) in = 1; }
      s.can[PG_SHOWER] = !in; if (in) nb_note(NF_NORM, "a way to the pigs that skips the shower"); }
    // LOADING: every pen to the bay (driven: the -2 walker), never through the hygiene lock; the truck to the bay's outer door
    { int stuck = 0;
      for (int r = 1; r < p->nroom; r++) { if (!pg_pen(p->room[r].kind) || !p->room[r].cells) continue;
          memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int q = p->c[0][y][x].room;
              if (q == r && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1;
              if (q && (p->room[q].kind == RK_HYGIENE || p->room[q].kind == RK_CHANGING || p->room[q].kind == RK_OFFICE)) nb_avoid[0][y][x] = 1; }
          nb_walk(p, -2, WALK_SEEDED);
          if (!bay || !of_room_reached(p, bay)) stuck++; }
      int truck = 0;
      if (bay) { static uint8_t from[NB_H][NB_W], to[NB_H][NB_W]; memset(to, 0, sizeof to);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) from[y][x] = y >= p->h - 4 && !p->c[0][y][x].room;
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR || !nb_door_of(p, bay, x, y, 0)) continue;
              for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && !p->c[0][ny][nx].room) to[ny][nx] = 1; } }
          truck = nb_box_reach(p, 3, from, 1, to, 0); }
      s.can[PG_LOADING] = bay && !stuck && truck;
      if (stuck) { snprintf(m, sizeof m, "%d pens whose pigs can't be driven to the loading bay", stuck); nb_note(NF_NORM, m); }
      else if (!truck) nb_note(NF_NORM, "the pig truck can't get to the loading bay from outside"); }
    // the staff inside: from the corridor, the hygiene lock shut behind them
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int q = p->c[0][y][x].room; if (!q) continue;
        if (p->room[q].kind == RK_HALL && p->room[q].unit == u && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1;
        if (p->room[q].kind == RK_HYGIENE || p->room[q].kind == RK_CHANGING || p->room[q].kind == RK_OFFICE) nb_avoid[0][y][x] = 1; }
    nb_walk(p, u, WALK_SEEDED);
    static uint8_t inside[NB_H][NB_W]; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) inside[y][x] = nb_walked[0][y][x];
    static uint8_t road[NB_H][NB_W]; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) road[y][x] = y >= p->h - 4 && !p->c[0][y][x].room;
    // CADAVER
    { int ok = 0;
      for (int i = 0; i < p->nthing && !ok; i++) { const NbThing *t = &p->thing[i]; if (t->type != NKP_FURN_CADAVER_BIN || t->kind != NB_FURN) continue;
          int in = 0; for (int y = t->y - 2; y <= t->y + 2; y++) for (int x = t->x - 2; x <= t->x + 2; x++) if (pf_in(p, x, y, 0) && inside[y][x]) in = 1;
          static uint8_t to[NB_H][NB_W]; memset(to, 0, sizeof to);
          for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, 0) && !p->c[0][y][x].room && pf_walkable(p, x, y, 0)) to[y][x] = 1; }
          if (in && nb_box_reach(p, 3, road, 1, to, 0)) ok = 1; }
      s.can[PG_CADAVER] = ok; if (!ok) nb_note(NF_NORM, "the cadaver bin isn't filled from inside and emptied from outside"); }
    // SILOS
    { int n = 0, bad = 0;
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->type != NKP_FURN_SILO || t->kind != NB_FURN) continue; n++;
          static uint8_t to[NB_H][NB_W]; memset(to, 0, sizeof to);
          for (int y = t->y - 2; y <= t->y + 2; y++) for (int x = t->x - 2; x <= t->x + 2; x++) if (pf_in(p, x, y, 0) && !p->c[0][y][x].room && pf_walkable(p, x, y, 0)) to[y][x] = 1;
          if (!nb_box_reach(p, 3, road, 1, to, 0)) bad++; }
      s.can[PG_SILOS] = n && !bad; if (!s.can[PG_SILOS]) { snprintf(m, sizeof m, n ? "%d silos the feed truck can't fill from outside" : "no feed silos", bad); nb_note(NF_NORM, m); } }
    // SPACE
    { int bad = 0;
      for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; if (!pg_pen(k) || !p->room[r].cells || !pigs[r]) continue;
          double need = k == RK_SOWPEN ? 2.25 : k == RK_WEANERPEN ? 0.3 : 0.8;
          if (p->room[r].cells < need * pigs[r]) bad++; }
      s.can[PG_SPACE] = !bad; if (bad) { snprintf(m, sizeof m, "%d pens too full (2.25 m2 a sow, 0.3 a weaner, 0.8 a finisher)", bad); nb_note(NF_NORM, m); } }
    // MANURE
    { int unslat = 0, outlet = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r || !pg_pen(p->room[r].kind)) continue;
          if (!(p->c[0][y][x].flags & NB_FLOOR) || p->c[0][y][x].floorMat != NKP_MAT_SLATS) unslat++; }
      for (int i = 0; i < p->nthing && !outlet; i++) { const NbThing *t = &p->thing[i]; if (t->type != NKP_FURN_MANURE_OUTLET || t->kind != NB_FURN) continue;
          static uint8_t to[NB_H][NB_W]; memset(to, 0, sizeof to); to[t->y][t->x] = 1;
          for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, 0)) to[y][x] = 1; }
          if (nb_box_reach(p, 3, road, 1, to, 0)) outlet = 1; }
      s.can[PG_MANURE] = !unslat && outlet;
      if (unslat) { snprintf(m, sizeof m, "%d m2 of pen not on slats over the pit", unslat); nb_note(NF_NORM, m); }
      if (!outlet) nb_note(NF_NORM, "the manure truck can't get to the manure outlet"); }
    // AIR: the aisle each pen's gate opens onto has a door to a scrubber
    { static uint8_t vented[NB_MAXROOM]; memset(vented, 0, sizeof vented);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR) continue;
          int sc = 0, other = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue; int q = p->c[0][ny][nx].room; if (!q) continue;
              if (p->room[q].kind == RK_SCRUBBER) sc = 1; else other = q; }
          if (sc && other) vented[other] = 1; }
      int bad = 0;
      for (int r = 1; r < p->nroom; r++) { if (!pg_pen(p->room[r].kind) || !p->room[r].cells) continue;
          int ok = 0; for (int y = 0; y < p->h && !ok; y++) for (int x = 0; x < p->w && !ok; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR || !nb_door_of(p, r, x, y, 0)) continue;
              for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue; int q = p->c[0][ny][nx].room; if (q && q != r && vented[q]) ok = 1; } }
          if (!ok) bad++; }
      s.can[PG_AIR] = !bad; if (bad) { snprintf(m, sizeof m, "%d pens whose air isn't scrubbed", bad); nb_note(NF_NORM, m); } }
    return s;
}
#endif
