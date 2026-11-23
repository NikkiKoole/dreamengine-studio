// nkbuild/fkitchen.h — a FABRIKA-KUKHNYA (factory-kitchen), Leningrad / Samara 1929-31: an industrial
// kitchen cooking for a whole district, with a big public canteen upstairs. NOT shelf.
// Checks: flow.h (the lines), access.h (the canteen sells, seats, guest toilets; staff), norms.h nb_norms
// (the kitchen hall is a workplace) and nb_fkitchen (serving and dispatch).
//
// Ground floor: the KITCHEN HALL, three production LINES in navkit's own terms, side by side: a raw store
// at the west wall (its loading door), a belt into a hopper, a HEARTH with its bill (navkit's "Bake
// Bread", "Cook Lentils", "Cook Meat"), a belt from its output tile to a finished-food store at the east
// wall (its DISPATCH door: the thermos containers go out to the district's canteens). The quern has no
// output tile (navkit drops its flour on its own work tile, where no belt can start), so flour comes in
// ready milled. A DUMBWAITER (a small goods lift) beside the finished stores takes food up to the
// SERVERY. South: the staff annex (changing room, wc, office, a staff room).
// Upstairs: the public CANTEEN over everything (tables of four, guest toilets), its own stair from the
// street, open 11-20; the servery behind a counter with the till.
#ifndef NKBUILD_FKITCHEN_H
#define NKBUILD_FKITCHEN_H
#include <stdio.h>
#include "factory.h"

typedef struct { int width; uint32_t seed; } FkLot;
static int fk_lines, fk_routeFail, fk_seats;
static const int FK_LINE[3] = { 2, 3, 1 };   // the hearth's bills: Bake Bread, Cook Lentils, Cook Meat
static const char *FK_LINE_NAME[3] = { "bread", "lentil soup", "meat" };

static void fk_build(Prefab *p, const FkLot *L) {
    NbRng rng = { L->seed * 2654435761u + 71 }; NbRng *rg = &rng;
    int W = L->width < 48 ? 48 : L->width > 124 ? 124 : L->width;
    const int BAND = 7, NL = 3, yB = 4, yS = yB + NL * BAND + 1, yF = yS + 8, H = yF + 5, mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    memset(fac_clear, 0, sizeof fac_clear);
    fk_lines = 0; fk_routeFail = 0; fk_seats = 0;
    int x0 = 2, x1 = W - 3, xa = x0 + 1, xb = x1 - 1;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_FKITCHEN + 1;
    // VARIATION: the lines' order, how far into the hall the hearths stand
    nb_gen_reset();
    int order[3] = { 0, 1, 2 }; for (int i = 2; i > 0; i--) { int j = nb_pick(rg, i + 1), t = order[i]; order[i] = order[j]; order[j] = t; }
    int inset = nb_pick(rg, 3) * 2;
    NB_GEN("lines (north to south): %s, %s, %s; the hearths %d m further in", FK_LINE_NAME[order[0]], FK_LINE_NAME[order[1]], FK_LINE_NAME[order[2]], inset);
    // ---- the shell, both floors ----
    for (int z = 0; z < 2; z++) {
        gal_hwall(p, x0, x1, yB, z, mB); gal_hwall(p, x0, x1, yF, z, mB);
        gal_vwall(p, x0, yB, yF, z, mB); gal_vwall(p, x1, yB, yF, z, mB);
    }
    for (int y = yB; y <= yF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 2); c->flags |= NB_FLOOR; c->floorMat = mC; }   // the roof
    // ---- the kitchen hall ----
    int hall = pf_room(p, RK_WORKHALL, u, 0);
    for (int y = yB + 1; y < yS; y++) for (int x = xa; x <= xb; x++) pf_floor(p, x, y, 0, mC, hall);
    gal_hwall(p, xa, xb, yS, 0, mB);
    for (int x = xa + 2; x <= xb - 2; x += 4) gal_window(p, x, yB, 0);   // high windows on the north wall
    // the dumbwaiter, by the east end of the southern line
    int lx = xb - 5, ly = yS - 1;
    pf_set(p, lx, ly, 0, NK_CELL_ELEVATOR, NK_MAT_IRON); pf_at(p, lx, ly, 0)->room = hall; fac_clear[ly][lx] = 1;
    for (int k = 0; k < NL; k++) {
        int line = order[k], b0 = yB + 1 + k * BAND, b1 = b0 + BAND - 1, mid = b0 + 3;
        const NkRecipe *R = nk_recipe(NK_WS_HEARTH, FK_LINE[line]);
        int inPile = p->npile; p->pile[p->npile++] = (NbPile){ xa, mid - 1, 0, 3, 3, 1, { R->in } };
        int outPile = p->npile; p->pile[p->npile++] = (NbPile){ xb - 2, mid - 1, 0, 3, 3, 1, { R->out } };
        pf_door(p, x0, mid, 0, u, 0); pf_door(p, x1, mid, 0, u, 0);   // the loading door (west), the dispatch door (east)
        fac_clear[mid][xa] = fac_clear[mid][xb] = 1;
        int sx = xa + 6 + inset, hop = p->npile; p->pile[p->npile++] = (NbPile){ sx, mid + 1, 0, 2, 2, 1, { R->in } };
        int wx = sx + 3, wy = mid - 1, wk = p->nworks++;
        p->works[wk] = (NbWorks){ NK_WS_HEARTH, wx, wy, 0, FK_LINE[line], hop };
        // keep the hearth's fuel tile and work tile approachable: the row above stays free of belts
        for (int tx = 0; tx < 2; tx++) fac_clear[wy - 1][wx + tx] = 1;
        pf_finish(p);
        if (!fac_route(p, inPile, 0, 0, hop, xa, b0, xb, b1)) fk_routeFail++;
        int ox = -1, oy = -1;
        for (int ty = 0; ty < 2; ty++) for (int tx = 0; tx < 2; tx++) if (nk_ws_tile(NK_WS_HEARTH, tx, ty) == 'O') { ox = wx + tx; oy = wy + ty; }
        pf_finish(p);
        if (!fac_route(p, -1, ox, oy, outPile, xa, b0, xb, b1)) fk_routeFail++;
        fk_lines++;
    }
    // ---- the staff annex (ground floor, south) ----
    int corr = pf_room(p, RK_HALL, u, 0);
    for (int x = xa + 4; x <= xb; x++) pf_floor(p, x, yS + 1, 0, mC, corr);
    gal_hwall(p, xa + 4, xb, yS + 2, 0, mB); pf_floor(p, xb - 1, yS + 2, 0, mC, corr);
    gal_door(p, xa + 8, yS, 0);                                            // hall <-> corridor
    pf_door(p, xb - 1, yF, 0, u, 0);                                       // the staff's street door, at the corridor's end
    for (int y = yS + 3; y < yF; y++) pf_floor(p, xb - 1, y, 0, mC, corr); // (a passage down to it)
    gal_vwall(p, xb - 2, yS + 2, yF, 0, mB); gal_vwall(p, xb, yS + 2, yF, 0, mB);
    struct { int kind, w; } rooms[] = { { RK_CHANGING, 6 }, { RK_WC, 3 }, { RK_OFFICE, 5 }, { RK_STAFF, 8 } };
    int rx = xa + 4;
    for (int i = 0; i < 4 && rx + rooms[i].w <= xb - 3; i++) {
        int a = rx, b = rx + rooms[i].w - 1, r = pf_room(p, rooms[i].kind, u, 0);
        for (int y = yS + 3; y < yF; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, mC, r);
        gal_vwall(p, b + 1, yS + 2, yF, 0, mB); gal_door(p, a + 1, yS + 2, 0);
        if (rooms[i].kind == RK_CHANGING) for (int k = 0; k < 3; k++) gal_place(p, rg, r, 0, a, yS + 3, b, yF - 1, NB_FURN, NKP_FURN_LOCKER, PL_WALL, 0, 0);
        if (rooms[i].kind == RK_WC) { pf_thing(p, NB_FURN, NK_FURN_TOILET, a, yF - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, b, yF - 1, 0); }
        if (rooms[i].kind == RK_OFFICE) { gal_place(p, rg, r, 0, a, yS + 3, b, yF - 1, NB_FURN, NKP_FURN_DESK, PL_WALL, 0, 0); gal_windows(p, a, b, yF, 0, 1); }
        if (rooms[i].kind == RK_STAFF) { row_table(p, rg, r, 0, a, yS + 3, b, yF - 1, 4); gal_place(p, rg, r, 0, a, yS + 3, b, yF - 1, NB_FURN, NK_FURN_TAP, PL_WALL, 0, 0); gal_windows(p, a, b, yF, 0, 2); }
        rx = b + 2;
    }
    // ---- the public stair (south-west corner), both floors ----
    for (int z = 0; z < 2; z++) {
        int st = pf_room(p, RK_STAIR, u, z); p->room[st].pub = 1;
        for (int y = yS + 1; y < yF; y++) for (int x = xa; x <= xa + 2; x++) pf_floor(p, x, y, z, mC, st);
        gal_vwall(p, xa + 3, yS, yF, z, mB); if (z == 0) gal_hwall(p, xa, xa + 2, yS, 0, mB);
        if (z == 0) { pf_set(p, xa, yS + 4, 0, NK_CELL_RAMP_N, mC); pf_at(p, xa, yS + 4, 0)->room = st; }
        else { NbCell *c = pf_at(p, xa, yS + 4, 1); c->flags &= ~NB_FLOOR; c->room = 0; }
    }
    pf_door(p, xa + 1, yF, 0, u, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ xa + 1, yF, 0, 11, 20 };
    // ---- upstairs: the canteen, the servery over the dumbwaiter, the guest toilets ----
    int can = pf_room(p, RK_CAFE, u, 1); p->room[can].pub = 1;
    for (int y = yB + 1; y < yF; y++) for (int x = xa; x <= xb; x++) { NbCell *c = pf_at(p, x, y, 1); if (c->cell == NK_CELL_AIR && !c->room && (c->flags & NB_FLOOR || 1)) pf_floor(p, x, y, 1, NK_MAT_OAK, can); }
    // re-draw the stair over the canteen fill
    for (int y = yS + 1; y < yF; y++) for (int x = xa; x <= xa + 2; x++) { NbCell *c = pf_at(p, x, y, 1); int st = 0;
        for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_STAIR && p->room[r].z == 1) st = r;
        if (x == xa && y == yS + 4) { c->flags &= ~NB_FLOOR; c->room = 0; } else c->room = st; }
    gal_vwall(p, xa + 3, yS, yF, 1, mB); gal_hwall(p, xa, xa + 2, yS, 1, mB);
    gal_door(p, xa + 3, yS + 1, 1);                                       // the stair into the canteen
    int sv = pf_room(p, RK_PROKITCHEN, u, 1);
    for (int y = ly - 2; y <= ly; y++) for (int x = lx - 2; x <= xb; x++) pf_floor(p, x, y, 1, mC, sv);
    gal_hwall(p, lx - 3, xb, ly - 3, 1, mB); gal_vwall(p, lx - 3, ly - 3, ly + 1, 1, mB); gal_hwall(p, lx - 3, xb, ly + 1, 1, mB);
    pf_set(p, lx, ly, 1, NK_CELL_ELEVATOR, NK_MAT_IRON); pf_at(p, lx, ly, 1)->room = sv;
    pf_door(p, lx - 3, ly - 1, 1, u, 0);                                   // servery -> canteen: staff
    pf_thing(p, NB_WS, NK_WS_COUNTER, lx - 4, ly - 2, 1); pf_thing(p, NB_FURN, NKP_FURN_TILL, lx - 4, ly, 1);   // the counter and the till, canteen side
    // guest toilets: beside the stair
    int gwc = pf_room(p, RK_TOILETS, u, 1); p->room[gwc].pub = 1;
    for (int y = yS + 3; y < yF; y++) for (int x = xa + 4; x <= xa + 9; x++) pf_floor(p, x, y, 1, mC, gwc);
    gal_hwall(p, xa + 4, xa + 9, yS + 2, 1, mB); gal_vwall(p, xa + 10, yS + 2, yF, 1, mB); gal_door(p, xa + 6, yS + 2, 1);
    for (int k = 0; k < 3; k++) pf_thing(p, NB_FURN, NK_FURN_TOILET, xa + 4 + k * 2, yF - 1, 1);
    pf_thing(p, NB_FURN, NKP_FURN_SINK, xa + 9, yS + 3, 1);
    // tables of four over the rest of the canteen
    for (int y = yB + 2; y <= yF - 3; y += 3) for (int x = xa + 2; x <= xb - 2; x += 4) {
        int ok = 1;
        for (int yy = y - 1; yy <= y + 1 && ok; yy++) for (int xx = x - 1; xx <= x + 1 && ok; xx++) { NbCell *c = pf_at(p, xx, yy, 1);
            if (c->room != can || c->cell != NK_CELL_AIR || pf_thing_at(p, xx, yy, 1) >= 0) ok = 0;
            for (int d = 0; d < 4 && ok; d++) { int nx = xx + (d == 0) - (d == 1), ny = yy + (d == 2) - (d == 3); if (pf_at(p, nx, ny, 1)->cell == NK_CELL_DOOR) ok = 0; } }
        if (abs(x - (lx - 4)) <= 3 && abs(y - (ly - 1)) <= 3) ok = 0;    // the queue at the counter
        if (!ok) continue;
        pf_thing(p, NB_FURN, NK_FURN_TABLE, x, y, 1);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, x - 1, y, 1); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x + 1, y, 1);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, y - 1, 1); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, y + 1, 1);
        fk_seats += 4;
    }
    for (int x = xa + 2; x <= xb - 2; x += 3) { gal_window(p, x, yB, 1); gal_window(p, x, yF, 1); }
    p->entX = xa + 1; p->entY = yF + 1;
    NB_GEN(", %d canteen seats", fk_seats);
    pf_finish(p);
}
#endif
