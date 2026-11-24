// nkbuild/narkomfin.h — a DOM-KOMMUNA (house-commune) after the Narkomfin building (Moscow 1928-30,
// Ginzburg and Milinis): the constructivist "social condenser", the Unité's ancestor. NOT shelf.
// Checks: norms.h nb_domkommuna (+ the household, access and escape checks).
//
// Two buildings and a bridge. The LIVING SLAB stands on pilotis, a stair core at each end, and its two
// kinds of flat are both split-level duplexes reached from one-sided corridors along the north facade:
//   K-UNITS  family flats WITH a kitchen: entered from the corridor on floor 2 (kitchen + living), their
//            own stair down to floor 1 (two bedrooms, one under the corridor, a bath)
//   F-UNITS  small flats WITHOUT a kitchen (a fridge and a table, no stove: meals were meant to be
//            communal): entered from the corridor on floor 3, their own stair up to floor 4 (the sleeping
//            floor over the corridor, a shower and a wc)
// The COMMUNAL BLOCK stands behind the slab, joined at floor 2 by a covered BRIDGE: the gym and the
// laundry on the ground floor, the library and the nursery above, the CANTEEN and its kitchen at the
// bridge. The roof: a terrace. Every household holds the commune's key (group 1); the communal rooms are
// shared (unit 0, group 1), so the household check counts the canteen's kitchen for every household:
// an F-unit "can cook" exactly when the communal kitchen serves it.
#ifndef NKBUILD_NARKOMFIN_H
#define NKBUILD_NARKOMFIN_H
#include <stdio.h>
#include "row.h"

typedef struct { int length; uint32_t seed; } NarkLot;
static int nark_k, nark_f, nark_people;

static void nark_rect(Prefab *p, int z, int a, int y0, int b, int y1, int r, int mat) {
    for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, z, mat, r);
}
static void nark_hole(Prefab *p, int x, int y, int z) { NbCell *c = pf_at(p, x, y, z); c->cell = NK_CELL_AIR; c->flags &= ~NB_FLOOR; c->room = 0; }
// a stair core interior xa..xa+2, rows y0..y1, floors 0..top: switchback ramps in cols xa, xa+1 at row s1
static void nark_stair(Prefab *p, int xa, int y0, int y1, int s1, int top) {
    for (int z = 0; z <= top; z++) {
        int r = pf_room(p, RK_STAIR, 0, z); p->room[r].grp = 1;
        nark_rect(p, z, xa, y0, xa + 2, y1, r, NK_MAT_CONCRETE);
        gal_vwall(p, xa - 1, y0 - 1, y1 + 1, z, NK_MAT_CONCRETE); gal_vwall(p, xa + 3, y0 - 1, y1 + 1, z, NK_MAT_CONCRETE);
        gal_hwall(p, xa - 1, xa + 3, y0 - 1, z, NK_MAT_CONCRETE); gal_hwall(p, xa - 1, xa + 3, y1 + 1, z, NK_MAT_CONCRETE);
        if (z >= 1) nark_hole(p, (z - 1) % 2 == 0 ? xa : xa + 1, s1, z);
        if (z < top) { int col = z % 2 == 0 ? xa : xa + 1; pf_set(p, col, s1, z, z % 2 == 0 ? NK_CELL_RAMP_N : NK_CELL_RAMP_S, NK_MAT_CONCRETE); pf_at(p, col, s1, z)->room = r; }
    }
}

static void nark_build(Prefab *p, const NarkLot *L) {
    NbRng rng = { L->seed * 2654435761u + 91 }; NbRng *rg = &rng;
    int W = L->length < 56 ? 56 : L->length > 124 ? 124 : L->length;
    const int mC = NK_MAT_CONCRETE, G = NB_BLDKEY + 1;
    const int yC0 = 2, yC1 = yC0 + 13, yS = yC1 + 5, yE = yS + 13, H = yE + 5, top = 5;   // communal block rows yC0..yC1; the slab yS..yE
    pf_clear(p, W, H, top + 2);   // + the roof over the top storey
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    nark_k = nark_f = nark_people = 0;
    // VARIATION: the K and F flats' widths, the communal block at the west or the east end (mirror), the bridge's place
    nb_gen_reset();
    int wK = 6 + nb_pick(rg, 2), wF = 4 + nb_pick(rg, 2), mirror = nb_pick(rg, 2), bOff = nb_pick(rg, 3);
    int x0 = 2, x1 = W - 3;                       // the slab's end walls
    int CW = 18, cx0 = x0, cx1 = cx0 + CW;        // the communal block (west end before any mirror)
    NB_GEN("K flats %d m wide, F flats %d m wide, the communal block at the %s end, the bridge %s", wK, wF, mirror ? "east" : "west",
           bOff == 0 ? "near the slab's end" : bOff == 1 ? "a little in" : "further in");
#define R(n) (yS + (n))
    // ---- the living slab: shell z1..z4, the roof z5 ----
    for (int z = 1; z <= 4; z++) {
        gal_hwall(p, x0, x1, yS, z, mC); gal_hwall(p, x0, x1, yE, z, mC);
        gal_vwall(p, x0, yS, yE, z, mC); gal_vwall(p, x1, yS, yE, z, mC);
        for (int y = yS + 1; y < yE; y++) for (int x = x0 + 1; x < x1; x++) pf_floor(p, x, y, z, mC, 0);
    }
    nark_stair(p, x0 + 1, R(1), R(12), R(6), top); nark_stair(p, x1 - 3, R(1), R(12), R(6), top);
    int ra = x0 + 5, rb = x1 - 5;                 // the units between the stair cores
    // the corridors: floor 2 (K) and floor 3 (F), one-sided along the north facade (rows +1..+2, glazed)
    for (int z = 2; z <= 3; z++) {
        int corr = pf_room(p, RK_HALL, 0, z); p->room[corr].grp = 1;
        nark_rect(p, z, ra, R(1), rb, R(2), corr, mC); gal_hwall(p, ra, rb, R(3), z, mC);
        for (int x = ra + 1; x < rb; x += 3) gal_window(p, x, yS, z);
        pf_door(p, x0 + 4, R(2), z, G, 0); pf_door(p, x1 - 4, R(2), z, G, 0);
        pf_at(p, x0 + 4, R(2), z)->flags |= NB_ESCAPE; pf_at(p, x1 - 4, R(2), z)->flags |= NB_ESCAPE;
    }
    // slots
    for (int band = 0; band < 2; band++) {
        int w = band ? wF : wK, len = rb - ra + 1, n = (len + 1) / (w + 1); if (n < 1) n = 1;
        int inside = len - (n - 1), base = inside / n, extra = inside % n, x = ra;
        for (int i = 0; i < n; i++) {
            int a = x, b = x + base + (i < extra) - 1; x = b + 2;
            int u = ++p->nunit; p->unitGroup[u] = 1;
            if (band == 0) {   // ---- a K-unit: floor 2 kitchen + living, its stair down to floor 1 ----
                int people = 3 + nb_rnd(rg, 2); p->unitPeople[u] = people; nark_k++; nark_people += people;
                if (i < n - 1) for (int z = 1; z <= 2; z++) { if (z == 2) gal_vwall(p, b + 1, R(3), yE, z, mC); else gal_vwall(p, b + 1, yS, yE, z, mC); }
                int kit = pf_room(p, RK_KITCHEN, u, 2), liv = pf_room(p, RK_LIVING, u, 2);
                nark_rect(p, 2, a, R(4), b, R(6), kit, mC); gal_hwall(p, a, b, R(7), 2, mC); nark_rect(p, 2, a, R(8), b, R(12), liv, mC);
                pf_door(p, a + 2, R(3), 2, u, 0); gal_door(p, a + 3, R(7), 2);
                nark_hole(p, a, R(5), 2);
                int bn = pf_room(p, RK_BEDROOM, u, 1), hall = pf_room(p, RK_HALL, u, 1), bath = pf_room(p, RK_BATH, u, 1), bs = pf_room(p, RK_BEDROOM, u, 1);
                nark_rect(p, 1, a, R(1), b, R(2), bn, mC); gal_hwall(p, a, b, R(3), 1, mC);
                nark_rect(p, 1, a, R(4), a + 1, R(7), hall, mC); gal_vwall(p, a + 2, R(4), R(7), 1, mC); nark_rect(p, 1, a + 3, R(4), b, R(7), bath, mC);
                gal_hwall(p, a, b, R(8), 1, mC); nark_rect(p, 1, a, R(9), b, R(12), bs, mC);
                pf_set(p, a, R(5), 1, NK_CELL_RAMP_N, mC); pf_at(p, a, R(5), 1)->room = hall;   // down from the kitchen (up from the hall)
                gal_door(p, a + 1, R(3), 1); gal_door(p, a + 1, R(8), 1); gal_door(p, a + 2, R(6), 1);
                gal_windows(p, a, b, yE, 2, 2); gal_windows(p, a, b, yS, 1, 1); gal_windows(p, a, b, yE, 1, 2);
                row_kitchen(p, rg, kit, 2, a + 1, R(4), b, R(6)); row_living(p, rg, liv, 2, a, R(8), b, R(12), people);
                row_bedroom(p, rg, bn, 1, a, R(1), b, R(2), 1, 0, 0); row_bath(p, rg, bath, 1, a + 3, R(4), b, R(7));
                row_bedroom(p, rg, bs, 1, a, R(9), b, R(12), 0, people - 2, 0);
            } else {           // ---- an F-unit: floor 3 living (no stove), its stair up to floor 4 ----
                int people = 1 + nb_rnd(rg, 2); p->unitPeople[u] = people; nark_f++; nark_people += people;
                if (i < n - 1) for (int z = 3; z <= 4; z++) { if (z == 3) gal_vwall(p, b + 1, R(3), yE, z, mC); else gal_vwall(p, b + 1, yS, yE, z, mC); }
                int liv = pf_room(p, RK_LIVING, u, 3);
                nark_rect(p, 3, a, R(4), b, R(12), liv, mC);
                pf_door(p, a + 1, R(3), 3, u, 0);
                pf_set(p, a, R(5), 3, NK_CELL_RAMP_N, mC); pf_at(p, a, R(5), 3)->room = liv;     // up to the sleeping floor
                int sl = pf_room(p, RK_BEDROOM, u, 4), sh = pf_room(p, RK_BATH, u, 4);
                nark_rect(p, 4, a, R(1), b, R(8), sl, mC); gal_hwall(p, a, b, R(9), 4, mC); nark_rect(p, 4, a, R(10), b, R(12), sh, mC);
                nark_hole(p, a, R(5), 4); gal_door(p, a + 1, R(9), 4);
                gal_windows(p, a, b, yE, 3, 2); gal_windows(p, a, b, yS, 4, 1);
                row_table(p, rg, liv, 3, a + 1, R(7), b, R(12), people);
                gal_place(p, rg, liv, 3, a, R(4), b, R(12), NB_FURN, NK_FURN_FRIDGE, PL_WALL, 0, 0);   // the "kitchen element": cold, no fire
                row_bedroom(p, rg, sl, 4, a, R(1), b, R(8), people == 2, people == 1, 0);
                gal_place(p, rg, sh, 4, a, R(10), b, R(12), NB_FURN, NKP_FURN_SHOWER, PL_WALL, 0, 0);
                gal_place(p, rg, sh, 4, a, R(10), b, R(12), NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);
                gal_place(p, rg, sh, 4, a, R(10), b, R(12), NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
            }
        }
    }
    // the ground: pilotis, the entrances at the stair cores (the commune's key)
    for (int x = x0 + 6; x <= x1 - 6; x += 6) { pf_wall(p, x, R(3), 0, mC); pf_wall(p, x, R(10), 0, mC); }
    pf_door(p, x0 + 2, yE, 0, G, 0); pf_door(p, x1 - 2, yE, 0, G, 0);
    pf_at(p, x0 + 2, yE, 0)->flags |= NB_ESCAPE; pf_at(p, x1 - 2, yE, 0)->flags |= NB_ESCAPE;
    // the roof terrace (floor 5): over the slab, railings round it, doors from the stair cores
    { int tr = pf_room(p, RK_TERRACE, 0, top); p->room[tr].grp = 1;
      for (int y = yS; y <= yE; y++) for (int x = x0 + 4; x <= x1 - 4; x++) {
          NbCell *c = pf_at(p, x, y, top); if (c->cell != NK_CELL_AIR) continue;
          if (y == yS || y == yE) pf_set(p, x, y, top, NK_CELL_RAILING, NK_MAT_IRON); else pf_floor(p, x, y, top, mC, tr); }
      pf_door(p, x0 + 4, R(6), top, G, 0); pf_door(p, x1 - 4, R(6), top, G, 0); }
#undef R
    // ---- the communal block: gym + laundry | library + nursery | canteen + kitchen (the bridge's floor) ----
    {
        int cy0 = yC0 + 1, cy1 = yC1 - 1;
        // it grows until its canteen (the west half of its top floor) seats half the commune in tables of four
        for (;;) { int ia_ = cx0 + 5, mid_ = ia_ + (cx1 - 1 - ia_) / 2, cols = 0, rows = 0;
            for (int x = ia_ + 1; x <= mid_ - 2; x += 3) cols++; for (int y = cy0 + 1; y <= cy1 - 1; y += 3) rows++;
            if (4 * cols * rows * 2 >= nark_people || cx1 + 2 > x1 - 6) break;
            cx1 += 2; }
        CW = cx1 - cx0;
        for (int z = 0; z <= 2; z++) {
            gal_hwall(p, cx0, cx1, yC0, z, mC); gal_hwall(p, cx0, cx1, yC1, z, mC);
            gal_vwall(p, cx0, yC0, yC1, z, mC); gal_vwall(p, cx1, yC0, yC1, z, mC);
        }
        for (int y = yC0; y <= yC1; y++) for (int x = cx0; x <= cx1; x++) { NbCell *c = pf_at(p, x, y, 3); c->flags |= NB_FLOOR; c->floorMat = mC; }   // its roof
        nark_stair(p, cx0 + 1, cy0, cy1, cy0 + 5, 2);
        int ia = cx0 + 5, ib = cx1 - 1, mid = ia + (ib - ia) / 2;   // the rooms east of its stair; one wall splits each floor
        static const int KINDS[3][2] = { { RK_GYM, RK_LAUNDRY }, { RK_LIBRARY, RK_NURSERY }, { RK_DINING, RK_KITCHEN } };
        int rooms[3][2];
        for (int z = 0; z <= 2; z++) {
            for (int k = 0; k < 2; k++) { int r = pf_room(p, KINDS[z][k], 0, z); p->room[r].grp = 1; rooms[z][k] = r;
                nark_rect(p, z, k ? mid + 1 : ia, cy0, k ? ib : mid - 1, cy1, r, mC); }
            gal_vwall(p, mid, cy0, cy1, z, mC); gal_door(p, mid, cy0 + 6, z);
            pf_door(p, cx0 + 4, cy0 + 8, z, 0, 0);   // from the stair
            gal_windows(p, ia, mid - 1, yC0, z, 3); gal_windows(p, mid + 1, ib, yC0, z, 2);
        }
        pf_door(p, cx0 + 2, yC1, 0, G, 0); pf_at(p, cx0 + 2, yC1, 0)->flags |= NB_ESCAPE;   // its own street door (the commune's key)
        // furnish: the gym (open), the laundry (sinks, baskets), the library (tables, shelves), the nursery
        // (tables, mattresses, a wc), the canteen (tables for half the commune) and its kitchen
        int gy = rooms[0][0], la = rooms[0][1], li = rooms[1][0], nu = rooms[1][1], ca = rooms[2][0], ki = rooms[2][1];
        (void)gy;
        for (int k = 0; k < 3; k++) gal_place(p, rg, la, 0, mid + 1, cy0, ib, cy1, NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
        if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ mid + 2, cy1 - 1, 0, 3, 1 };
        row_table(p, rg, li, 1, ia, cy0, mid - 1, cy1, 4); row_table(p, rg, li, 1, ia, cy0, mid - 1, cy1, 4);
        for (int y = cy0; y <= cy0 + 3; y++) pf_thing(p, NB_FURN, NK_FURN_SHELF, ia, y, 1);
        row_table(p, rg, nu, 1, mid + 1, cy0, ib, cy1, 4);
        gal_place(p, rg, nu, 1, mid + 1, cy0, ib, cy1, NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);
        gal_place(p, rg, nu, 1, mid + 1, cy0, ib, cy1, NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
        for (int k = 0; k < 3; k++) gal_place(p, rg, nu, 1, mid + 1, cy0, ib, cy1, NB_FURN, NKP_FURN_MATTRESS, PL_WALL, 0, 0);
        // the canteen: tables of four in rows, for half the commune (two sittings)
        int seats = 0, need = (nark_people + 1) / 2;
        for (int y = cy0 + 1; y <= cy1 - 1 && seats < need; y += 3) for (int x = ia + 1; x <= mid - 2 && seats < need; x += 3) {
            pf_thing(p, NB_FURN, NK_FURN_TABLE, x, y, 2);
            pf_thing(p, NB_FURN, NK_FURN_CHAIR, x - 1, y, 2); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x + 1, y, 2);
            pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, y - 1, 2); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, y + 1, 2);
            seats += 4;
        }
        for (int k = 0; k < 3; k++) gal_place(p, rg, ki, 2, mid + 1, cy0, ib, cy1, NB_WS, NK_WS_STOVE, PL_WALL, 0, 0);
        for (int k = 0; k < 2; k++) gal_place(p, rg, ki, 2, mid + 1, cy0, ib, cy1, NB_WS, NK_WS_COUNTER, PL_WALL, 0, 0);
        gal_place(p, rg, ki, 2, mid + 1, cy0, ib, cy1, NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
        gal_place(p, rg, ki, 2, mid + 1, cy0, ib, cy1, NB_FURN, NK_FURN_FRIDGE, PL_WALL, 0, 0);
        // the BRIDGE at floor 2: from the K corridor across the garden to the canteen
        int bx = ia + 1 + bOff * 3; if (bx > mid - 3) bx = mid - 3;
        int br = pf_room(p, RK_BRIDGE, 0, 2); p->room[br].grp = 1;
        for (int y = yC1 + 1; y < yS; y++) { pf_floor(p, bx, y, 2, mC, br); pf_floor(p, bx + 1, y, 2, mC, br);
            pf_wall(p, bx - 1, y, 2, mC); pf_wall(p, bx + 2, y, 2, mC);
            NbCell *c = pf_at(p, bx - 1, y, 3); c->flags |= NB_FLOOR; for (int k = 0; k < 4; k++) { NbCell *d = pf_at(p, bx - 1 + k, y, 3); d->flags |= NB_FLOOR; d->floorMat = mC; } }
        gal_door(p, bx, yC1, 2); gal_door(p, bx, yS, 2);
        // the bridge must land on the K corridor: if the slab's units start further east, the corridor
        // already runs from the stair core (x0+5) on
    }
    p->ndwell = p->nunit;
    NB_GEN(", %d K flats, %d F flats (no kitchen), %d people", nark_k, nark_f, nark_people);
    p->entX = x0 + 2; p->entY = yE + 1;
    if (mirror) gal_mirror_x(p);
    pf_roof_indoor(p, NK_MAT_CONCRETE);
    pf_finish(p);
}
#endif
