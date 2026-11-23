// nkbuild/market.h — a 1999 neighbourhood SUPERMARKET, one storey. Lot in, Prefab out.
// NOT shelf (nk-build bench only). Reuses galerij.h (walls, doors, placement) and row.h (furnishing).
//
// The shop vocabulary of row.h at the scale of a hall, plus what makes a supermarket a supermarket:
// SELF-SERVICE. You come in through a one-way TURNSTILE, take what you want from the shelves, and the
// only way back out with it is through a CHECKOUT lane. Plan, back (service yard, low y) to front
// (street, high y):
//
//   yard x3 | back wall | BACK OF HOUSE x6 (staff room, wc, office | stockroom | cold store) |
//   staff-only wall | SALES FLOOR (chillers on the back wall, back cross-aisle, shelf gondolas with
//   2 m aisles, front cross-aisle; wall shelves on one side, produce crates on the other) |
//   CHECKOUT BAND x3 (lane | belt + checkout | closed cashier box, repeated; turnstiles at the
//   entrance end; railings everywhere else) | FRONT ZONE x4 (cart bay, bottle machine) | front wall |
//   pavement (bike racks)
//
// Owned by a business (a unit with 0 people: not a home). Doors: entrance + exit public in opening
// hours; staff-only doors and the double loading door take the business's key.
#ifndef NKBUILD_MARKET_H
#define NKBUILD_MARKET_H
#include "row.h"

typedef struct {
    int lotW, lotH;      // 34..90 x 32..40
    int entranceRight;   // entrance at the right end (else the plan is mirrored)
    uint32_t seed;
} MarketLot;
static int market_checkouts, market_gondolas;

static void market_build(Prefab *p, const MarketLot *L) {
    NbRng rng = { L->seed * 3266489917u + 7 };
    NbRng *rg = &rng;
    int W = L->lotW < 34 ? 34 : L->lotW > NB_W ? NB_W : L->lotW;
    int H = L->lotH < 32 ? 32 : L->lotH > NB_H ? NB_H : L->lotH;
    pf_clear(p, W, H, 2);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    const int mBrick = NK_MAT_BRICK, mCon = NKP_MAT_CONCRETE, m = 1, z = 0;
    int x0 = m, x1 = W - 1 - m, xa = x0 + 1, xb = x1 - 1;
    int yB = 3, yF = H - 4, yW = yB + 7, yC = yF - 5;
    int sy0 = yW + 1, sy1 = yC - 3;                       // sales floor rows
    int u = ++p->nunit;
    p->unitPeople[u] = 0; p->unitShop[u] = SHOP_SUPERMARKET + 1;
    // VARIATION: how many checkouts, the aisles' width, produce by the entrance or along the far wall,
    // a bottle machine or not, the order of the small back rooms
    nb_gen_reset();
    int maxCo = 8 - nb_pick(rg, 5), aisleW = 2 + nb_pick(rg, 2), produceFar = nb_pick(rg, 2), bottles = !nb_pick(rg, 3), order = nb_pick(rg, 6);
    static const char *ORD[6] = { "staff room, wc, office", "staff room, office, wc", "wc, staff room, office", "wc, office, staff room", "office, staff room, wc", "office, wc, staff room" };
    NB_GEN("up to %d checkouts, aisles %d m, produce %s, %s, back rooms %s", maxCo, aisleW, produceFar ? "on the far wall" : "by the entrance",
           bottles ? "a bottle machine" : "no bottle machine", ORD[order]);

    // shell + floors
    gal_hwall(p, x0, x1, yB, z, mBrick); gal_hwall(p, x0, x1, yF, z, mBrick);
    gal_vwall(p, x0, yB, yF, z, mBrick); gal_vwall(p, x1, yB, yF, z, mBrick);
    int shop = pf_room(p, RK_SHOP, u, z); p->room[shop].pub = 1;
    for (int y = yB + 1; y < yF; y++) for (int x = xa; x <= xb; x++) pf_floor(p, x, y, z, mCon, y > yW ? shop : 0);
    gal_hwall(p, xa, xb, yW, z, mBrick);

    // ===== back of house =====
    int stock = pf_room(p, RK_STOCK, u, z), cold = pf_room(p, RK_STOCK, u, z);
    int staff = pf_room(p, RK_STAFF, u, z), wc = pf_room(p, RK_WC, u, z), office = pf_room(p, RK_OFFICE, u, z);
    for (int y = yB + 1; y <= yB + 6; y++) for (int x = xa; x <= xb; x++) pf_at(p, x, y, z)->room = stock;
    // small rooms along the left: staff room 6, wc 2, office 3, each with a door onto the corridor row
    struct { int room, w; } small[3] = { { staff, 6 }, { wc, 2 }, { office, 3 } }, sm0[3];
    { static const int PERM[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
      memcpy(sm0, small, sizeof small); for (int i = 0; i < 3; i++) small[i] = sm0[PERM[order][i]]; }
    int sxOf[3] = { 0 };
    int sx = xa;
    for (int i = 0; i < 3; i++) {
        for (int y = yB + 1; y <= yB + 4; y++) for (int x = sx; x < sx + small[i].w; x++) pf_at(p, x, y, z)->room = small[i].room;
        gal_vwall(p, sx + small[i].w, yB + 1, yB + 5, z, mBrick);
        gal_hwall(p, sx, sx + small[i].w - 1, yB + 5, z, mBrick);
        gal_door(p, sx + nb_rnd(rg, small[i].w), yB + 5, z);
        sxOf[i] = sx;
        sx += small[i].w + 1;
    }
    // the cold store at the right
    int cx0 = xb - 4;
    for (int y = yB + 1; y <= yB + 4; y++) for (int x = cx0; x <= xb; x++) pf_at(p, x, y, z)->room = cold;
    gal_vwall(p, cx0 - 1, yB + 1, yB + 5, z, mBrick);
    gal_hwall(p, cx0, xb, yB + 5, z, mBrick);
    gal_door(p, cx0 + 2, yB + 5, z);
    // windows for the staff room and office; the double loading door; staff-only doors to the floor
    for (int i = 0; i < 3; i++) if (small[i].room != wc) gal_windows(p, sxOf[i], sxOf[i] + small[i].w - 1, yB, z, small[i].room == staff ? 2 : 1);
    int ld = (sx + cx0 - 1) / 2;
    pf_door(p, ld, yB, z, u, 0); pf_door(p, ld + 1, yB, z, u, 0);
    int sd1 = sx + 1, sd2 = cx0 - 3;
    pf_door(p, sd1, yW, z, u, 0); pf_door(p, sd2, yW, z, u, 0);
    // furnish: staff room (no stove: a kitchenette), wc, office, cold store, stock on pallets (piles)
    for (int i = 0; i < 3; i++) {
        int a = sxOf[i], b = sxOf[i] + small[i].w - 1, r = small[i].room;
        if (r == staff) { row_table(p, rg, staff, z, a, yB + 1, b, yB + 4, 4);
            gal_place(p, rg, staff, z, a, yB + 1, b, yB + 4, NB_WS, NK_WS_COUNTER, PL_WALL, 0, 0);
            gal_place(p, rg, staff, z, a, yB + 1, b, yB + 4, NB_FURN, NK_FURN_TAP, PL_WALL, 0, 0);
            gal_place(p, rg, staff, z, a, yB + 1, b, yB + 4, NB_FURN, NKP_FURN_FRIDGE, PL_WALL, 0, 0); }
        else if (r == wc) { gal_place(p, rg, wc, z, a, yB + 1, b, yB + 4, NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);
            gal_place(p, rg, wc, z, a, yB + 1, b, yB + 4, NB_FURN, NKP_FURN_SINK, PL_WALL, 0, 0); }
        else { gal_place(p, rg, office, z, a, yB + 1, b, yB + 4, NB_FURN, NKP_FURN_DESK, PL_WALL, 0, 0);
            gal_place(p, rg, office, z, a, yB + 1, b, yB + 4, NB_FURN, NK_FURN_CHAIR, PL_ANY, 0, 0); }
    }
    for (int i = 0; i < 3; i++) gal_place(p, rg, cold, z, cx0, yB + 1, xb, yB + 4, NB_FURN, NKP_FURN_FRIDGE, PL_WALL, 0, 0);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ cx0 + 1, yB + 2, z, 2, 2 };
    for (int x = sx; x + 1 < cx0 - 1; x += 3)
        if ((x + 1 < ld || x > ld + 1) && p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ x, yB + 1, z, 2, 2 };

    // ===== sales floor =====
    for (int x = xa; x <= xb; x++)                     // chillers along the back wall, clear of the staff doors
        if (abs(x - sd1) > 1 && abs(x - sd2) > 1) pf_thing(p, NB_FURN, NKP_FURN_CHILLER, x, sy0, z);
    int gy0 = sy0 + 3, gy1 = sy1 - 3;
    market_gondolas = 0;
    if (gy1 >= gy0 + 2) {
        for (int y = gy0; y <= gy1; y++) {
            pf_thing(p, NB_FURN, produceFar ? NKP_FURN_CRATE : NKP_FURN_SHELF, xa, y, z);   // the far side
            pf_thing(p, NB_FURN, produceFar ? NKP_FURN_SHELF : NKP_FURN_CRATE, xb, y, z);   // the entrance side
        }
        if (p->npile + 2 < NB_MAXPILE) { p->pile[p->npile++] = (NbPile){ xa, gy0, z, 1, gy1 - gy0 + 1 };
                                          p->pile[p->npile++] = (NbPile){ xb, gy0, z, 1, gy1 - gy0 + 1 }; }
        int wm = (xb - 1) - (xa + 1) + 1, k = (wm - aisleW) / (aisleW + 2), extra = wm - aisleW - (aisleW + 2) * k;
        int x = xa + 1;
        for (int g = 0; g <= k; g++) {
            int aisle = aisleW + (extra > 0 ? 1 : 0); if (extra > 0) extra--;
            x += aisle;
            if (g == k) break;
            for (int y = gy0; y <= gy1; y++) { pf_thing(p, NB_FURN, NKP_FURN_SHELF, x, y, z); pf_thing(p, NB_FURN, NKP_FURN_SHELF, x + 1, y, z); }
            if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ x, gy0, z, 2, gy1 - gy0 + 1 };
            market_gondolas++;
            x += 2;
        }
    }

    // ===== checkout band: lanes, belts, closed cashier boxes, turnstiles at the entrance end =====
    int gx = xb - 1;                                   // two turnstiles: gx, gx+1 (= xb)
    pf_set(p, gx, yC - 1, z, NKP_CELL_TURNSTILE, NK_MAT_IRON); pf_at(p, gx, yC - 1, z)->room = shop;
    pf_set(p, xb, yC - 1, z, NKP_CELL_TURNSTILE, NK_MAT_IRON); pf_at(p, xb, yC - 1, z)->room = shop;
    for (int y = yC - 2; y <= yC; y++) pf_set(p, gx - 1, y, z, NKP_CELL_RAILING, NK_MAT_IRON);
    market_checkouts = 0;
    int bx = xa;
    for (; bx + 2 <= gx - 2 && market_checkouts < maxCo; bx += 3) {
        pf_thing(p, NB_FURN, NKP_FURN_BELT, bx + 1, yC - 2, z);
        pf_thing(p, NB_FURN, NKP_FURN_BELT, bx + 1, yC - 1, z);
        pf_thing(p, NB_FURN, NKP_FURN_CHECKOUT, bx + 1, yC, z);
        pf_set(p, bx + 2, yC - 2, z, NKP_CELL_RAILING, NK_MAT_IRON);
        pf_set(p, bx + 2, yC - 1, z, NKP_CELL_RAILING, NK_MAT_IRON);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, bx + 2, yC, z);    // the cashier's seat, reached from the front
        market_checkouts++;
    }
    for (; bx <= gx - 2; bx++) for (int y = yC - 2; y <= yC; y++) pf_set(p, bx, y, z, NKP_CELL_RAILING, NK_MAT_IRON);

    // ===== front zone + facade =====
    for (int x = xa; x <= xb; x++) gal_window(p, x, yF, z);
    pf_door(p, gx, yF, z, u, 1);                       // entrance, right under the turnstiles
    pf_door(p, xa + 1, yF, z, u, 1);                   // exit, at the far end of the checkouts
    for (int i = 0; i < 3; i++) pf_thing(p, NB_FURN, NKP_FURN_CART_BAY, gx - 3 - i, yF - 1, z);
    if (bottles) pf_thing(p, NB_FURN, NKP_FURN_BOTTLE_MACHINE, xb, yC + 2, z);
    for (int x = xa + 4; x < gx - 6; x += 2) pf_thing(p, NB_FURN, NKP_FURN_BIKE_RACK, x, yF + 2, z);   // on the pavement
    // roof
    for (int y = yB; y <= yF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mCon; }
    p->entX = gx; p->entY = yF + 1;
    if (!L->entranceRight) gal_mirror_x(p);
    pf_finish(p);
}
#endif
