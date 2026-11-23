// nkbuild/mall.h — a 1990s Dutch SHOPPING MALL (an overdekt winkelcentrum), two storeys. NOT shelf.
// Checks: access.h (per tenant: sell, display, deliveries, queue, staff), norms.h nb_mall (the mall itself).
//
// A mall is many businesses under one roof, and one LANDLORD who owns what they share. Back (service
// road, low y) to front (street, high y), the same on both floors unless said:
//   service road x3 | back wall (dock doors: the tenants' shared key, panic bars) |
//   SERVICE CORRIDOR x2 (shared by every tenant, with a goods lift; unit 0, group 1) |
//   wall (each shop's back door: its own key) | SHOP ROW x10 (stockroom x2, wall, sales floor x7) |
//   SHOP FRONTS (glass + a shutter door, public in the shop's hours) |
//   z0: the ARCADE x7 (the food court at the left end, benches, the escalators and the lift)
//   z1: the GALLERY x2 along the shops, a railing, then the ATRIUM (open down to the arcade) |
//   glass front (two entrances, 09:00-21:00, panic bars) | the street (bike racks)
// The shop row, left to right: a FIRE STAIR (out to the side street) | ground floor: a shared STAFF
// room + wc behind the PUBLIC TOILETS, two FOOD STALLS | tenants | a second fire stair | the ANCHOR, a
// two-storey department store with its own stair inside. Upstairs: tenants all along.
// Hours: mall doors 09-21, shops 10-18, food stalls 11-20.
#ifndef NKBUILD_MALL_H
#define NKBUILD_MALL_H
#include "row.h"

typedef struct { int width; uint32_t seed; } MallLot;
static int mall_tenants, mall_seats;
static const int MALL_KINDS[] = { SHOP_FASHION, SHOP_SHOES, SHOP_ELECTRONICS, SHOP_BOOKS, SHOP_DRUGSTORE, SHOP_JEWELLER };
enum { MALL_YB = 3, MALL_YW = 6, MALL_ST0 = 7, MALL_ST1 = 8, MALL_YS = 9, MALL_SH0 = 10, MALL_SH1 = 16, MALL_YFR = 17,
       MALL_AR0 = 18, MALL_AR1 = 24, MALL_YF = 25, MALL_H = 30 };

static void mall_hours(Prefab *p, int x, int y, int z, int o, int c) { if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ x, y, z, o, c }; }
static int mall_room(Prefab *p, int kind, int unit, int z, int pub, int grp) { int r = pf_room(p, kind, unit, z); p->room[r].pub = pub; p->room[r].grp = grp; return r; }
static void mall_fill(Prefab *p, int r, int z, int a, int y0, int b, int y1) { for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_at(p, x, y, z)->room = r; }

// a tenant's unit on one floor, inside x a..b: stockroom, sales floor, its doors and its goods
static void mall_shop(Prefab *p, NbRng *rg, int u, int z, int a, int b, int open, int close) {
    (void)rg;
    const int mBrick = NK_MAT_BRICK;
    int kind = p->unitShop[u] - 1, dept = kind == SHOP_DEPT || kind == SHOP_SUPERMARKET, food = kind == SHOP_SNACKBAR, stair = kind == SHOP_DEPT;
    int stock = mall_room(p, RK_STOCK, u, z, 0, 0), shop = mall_room(p, RK_SHOP, u, z, 1, 0);
    mall_fill(p, stock, z, a, MALL_ST0, b, MALL_ST1); mall_fill(p, shop, z, a, MALL_SH0, b, MALL_SH1);
    gal_hwall(p, a, b, MALL_YS, z, mBrick);
    pf_door(p, a + 1, MALL_YS, z, u, 0);                     // stockroom <-> shop: staff only
    pf_door(p, b - 1, MALL_YW, z, u, 0);                     // the back door onto the service corridor
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ a + 2, MALL_ST0, z, (b - 2) - (a + 2) > 0 ? (b - 2) - (a + 2) : 1, 2 };
    // the shop front: glass, with a shutter door (two for the anchor)
    for (int x = a; x <= b; x++) gal_window(p, x, MALL_YFR, z);
    int doors[2] = { (a + b) / 2, -1 };
    if (dept) { doors[0] = a + 5; doors[1] = b - 4; }
    for (int k = 0; k < 2; k++) if (doors[k] >= 0) { pf_door(p, doors[k], MALL_YFR, z, u, 1); mall_hours(p, doors[k], MALL_YFR, z, open, close); }
    // goods: shelves on the side walls, the till by its counter
    if (food) {   // a snack stall: fryer + counter make the food, a till sells it
        pf_thing(p, NB_FURN, NKP_FURN_FRYER, a + 1, MALL_SH0 + 1, z);
        pf_thing(p, NB_WS, NK_WS_COUNTER, a + 2, MALL_SH0 + 1, z);
        pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, a, MALL_SH0 + 1, z);
        pf_thing(p, NB_WS, NK_WS_COUNTER, b - 1, MALL_SH0 + 2, z);
        pf_thing(p, NB_FURN, NKP_FURN_TILL, b - 1, MALL_SH0 + 3, z);
        return;
    }
    for (int y = MALL_SH0 + 1; y <= MALL_SH0 + 4; y++) { pf_thing(p, NB_FURN, NKP_FURN_SHELF, a, y, z); pf_thing(p, NB_FURN, NKP_FURN_SHELF, b, y, z); }
    if (dept) {
        // a stair inside: up from the ground floor's sales floor (ramp N at a+2, row 14; arrive row 13 above)
        if (!stair) ;   // a supermarket: one storey
        else if (z == 0) { pf_set(p, a + 2, MALL_SH0 + 4, 0, NK_CELL_RAMP_N, NKP_MAT_CONCRETE); pf_at(p, a + 2, MALL_SH0 + 4, 0)->room = shop; }
        else { NbCell *c = pf_at(p, a + 2, MALL_SH0 + 4, z); c->flags &= ~NB_FLOOR; c->room = 0; }
        for (int x = a + 5; x + 1 <= b - 3; x += 4)            // gondolas, 2 m aisles
            for (int y = MALL_SH0 + 1; y <= MALL_SH0 + 3; y++) { pf_thing(p, NB_FURN, NKP_FURN_SHELF, x, y, z); pf_thing(p, NB_FURN, NKP_FURN_SHELF, x + 1, y, z); }
        pf_thing(p, NB_WS, NK_WS_COUNTER, b - 1, MALL_SH0 + 4, z); pf_thing(p, NB_FURN, NKP_FURN_TILL, b - 1, MALL_SH0 + 5, z);
        pf_thing(p, NB_WS, NK_WS_COUNTER, a + 1, MALL_SH0 + 5, z); pf_thing(p, NB_FURN, NKP_FURN_TILL, a + 1, MALL_SH0 + 6, z);
        return;
    }
    if (kind == SHOP_FASHION && b - a >= 6) for (int y = MALL_SH0 + 2; y <= MALL_SH0 + 3; y++) pf_thing(p, NB_FURN, NKP_FURN_CLOTHES_RACK, a + 3, y, z);
    if ((kind == SHOP_BOOKS || kind == SHOP_DRUGSTORE) && b - a >= 7) for (int y = MALL_SH0 + 1; y <= MALL_SH0 + 3; y++) pf_thing(p, NB_FURN, NKP_FURN_SHELF, a + 3, y, z);
    pf_thing(p, NB_WS, NK_WS_COUNTER, b - 1, MALL_SH0 + 2, z);
    pf_thing(p, NB_FURN, NKP_FURN_TILL, b - 1, MALL_SH0 + 3, z);
}
// a fire stair x a..a+2 on one floor: doors to the arcade/gallery (shared key, panic bar) and to the
// service corridor; on the ground floor a way out to the side street when it stands at the end
static void mall_stair(Prefab *p, int a, int z, int G, int sideExit) {
    int r = mall_room(p, RK_STAIR, 0, z, 0, 1);
    mall_fill(p, r, z, a, MALL_ST0, a + 2, MALL_SH1);
    if (z == 0) { pf_set(p, a + 1, 13, 0, NK_CELL_RAMP_N, NKP_MAT_CONCRETE); }
    else { NbCell *c = pf_at(p, a + 1, 13, z); c->flags &= ~NB_FLOOR; c->room = 0; }
    pf_door(p, a + 1, MALL_YFR, z, G, 0); pf_at(p, a + 1, MALL_YFR, z)->flags |= NB_ESCAPE;
    pf_door(p, a + 1, MALL_YW, z, 0, 0);
    if (sideExit && z == 0) { pf_door(p, a - 1, 15, 0, G, 0); pf_at(p, a - 1, 15, 0)->flags |= NB_ESCAPE; }
}
// split x a..b into tenant shops 7..9 wide with a wall between; calls back per shop
static int mall_tw = 8;   // the tenants' target width (the seed picks it)
static int mall_split(int a, int b, int *s0, int *s1) {
    int len = b - a + 1, n = (len + 1) / (mall_tw + 1); if (n < 1) return 0; if (n > 16) n = 16;
    int inside = len - (n - 1), base = inside / n, extra = inside % n, x = a;
    for (int i = 0; i < n; i++) { int w = base + (i < extra); s0[i] = x; s1[i] = x + w - 1; x += w + 1; }
    return n;
}

static void mall_build(Prefab *p, const MallLot *L) {
    NbRng rng = { L->seed * 2654435761u + 13 }; NbRng *rg = &rng;
    int W = L->width < 80 ? 80 : L->width > 124 ? 124 : L->width, H = MALL_H;
    const int mBrick = NK_MAT_BRICK, mCon = NKP_MAT_CONCRETE, G = NB_BLDKEY + 1;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    mall_tenants = 0; mall_seats = 0; nb_gen_reset();
    int x0 = 2, x1 = W - 3, xa = x0 + 1, xb = x1 - 1, cx = W / 2;
    int land = ++p->nunit; p->unitPeople[land] = 0; p->unitShop[land] = SHOP_MALL + 1; p->unitGroup[land] = 1;
    // ---- shell + floors, both storeys ----
    for (int z = 0; z < 2; z++) {
        gal_hwall(p, x0, x1, MALL_YB, z, mBrick); gal_hwall(p, x0, x1, MALL_YF, z, mBrick);
        gal_vwall(p, x0, MALL_YB, MALL_YF, z, mBrick); gal_vwall(p, x1, MALL_YB, MALL_YF, z, mBrick);
        int top = z ? MALL_AR0 + 1 : MALL_AR1;
        for (int y = MALL_YB + 1; y <= top; y++) for (int x = xa; x <= xb; x++) pf_floor(p, x, y, z, mCon, 0);
        gal_hwall(p, xa, xb, MALL_YW, z, mBrick); gal_hwall(p, xa, xb, MALL_YFR, z, mBrick);
        int svc = mall_room(p, RK_SERVICE, 0, z, 0, 1);
        mall_fill(p, svc, z, xa, MALL_YB + 1, xb, MALL_YW - 1);
        pf_set(p, cx, MALL_YB + 1, z, NK_CELL_ELEVATOR, NK_MAT_IRON);          // the goods lift
        for (int x = xa + 1; x <= xb - 1; x += 3) if (z == 1 || 1) gal_window(p, x, MALL_YF, z);
    }
    // the dock: a double door onto the service road (the tenants' key; a panic bar from inside)
    for (int k = 0; k < 2; k++) { pf_door(p, cx - 3 + k, MALL_YB, 0, G, 0); pf_at(p, cx - 3 + k, MALL_YB, 0)->flags |= NB_ESCAPE; }
    // ---- the arcade, the gallery, the atrium ----
    int arc = mall_room(p, RK_ARCADE, land, 0, 1, 0), gal = mall_room(p, RK_ARCADE, land, 1, 1, 0);
    mall_fill(p, arc, 0, xa, MALL_AR0, xb, MALL_AR1); mall_fill(p, gal, 1, xa, MALL_AR0, xb, MALL_AR0 + 1);
    // VARIATION: mirrored (the anchor at either end), the anchor's width, where the escalators and the
    // lift stand along the arcade, two or three entrances, the tenants' target width
    int mirror = nb_pick(rg, 2), shift = nb_vary ? nb_rnd(rg, 2 * (W / 10) + 1) - W / 10 : 0, nent = 2 + nb_pick(rg, 2);
    mall_tw = 8 + (nb_vary ? nb_rnd(rg, 5) - 1 : 0);
    int e0 = cx - 4 + shift, lx = e0 + 7;
    for (int x = xa; x <= xb; x++) if (x != e0 && x != e0 + 1) pf_set(p, x, MALL_AR0 + 2, 1, NKP_CELL_RAILING, NK_MAT_IRON);
    for (int k = 0; k < 2; k++) {   // two escalators side by side (up and down; navkit walks a ramp both ways)
        NbCell *c = pf_at(p, e0 + k, MALL_AR0 + 2, 0); c->cell = NK_CELL_RAMP_N; c->flags |= NB_ESCALATOR;
    }
    for (int z = 0; z < 2; z++) { pf_set(p, lx, MALL_AR0 + 1, z, NK_CELL_ELEVATOR, NK_MAT_IRON); }
    // the entrances: two doors, open 09-21, panic bars
    int ent[3] = { xa + (xb - xa) / 3, xa + 2 * (xb - xa) / 3, -99 };
    if (nent == 3) { ent[0] = xa + (xb - xa) / 4; ent[1] = xa + (xb - xa) / 2; ent[2] = xa + 3 * (xb - xa) / 4; }
    for (int k = 0; k < nent; k++) { pf_door(p, ent[k], MALL_YF, 0, land, 1); pf_at(p, ent[k], MALL_YF, 0)->flags |= NB_ESCAPE; mall_hours(p, ent[k], MALL_YF, 0, 9, 21); }
    // ---- the shop row: columns ----
    int AW = 16 + nb_pick(rg, W >= 100 ? 6 : 3), ax0 = xb - AW + 1;     // the anchor
    NB_GEN("anchor %s %d m, escalators %s, %d entrances, shops about %d m", mirror ? "left" : "right", AW,
           shift < -W / 30 ? (mirror ? "right of centre" : "left of centre") : shift > W / 30 ? (mirror ? "left of centre" : "right of centre") : "central", nent, mall_tw);
    int r0 = ax0 - 4;                                                  // the second fire stair r0..r0+2
    // a second anchor (a big mall): a supermarket on the ground floor at the far end, tenants above it
    int two = W >= 104 && nb_pick(rg, 2), A2 = two ? 14 + nb_pick(rg, 3) : 0;
    if (two) NB_GEN(", a supermarket at the far end (%d m)", A2);
    int bx0 = xa + 4 + (two ? A2 + 1 : 0), bx1 = bx0 + 7, c0 = bx1 + 2, d0 = c0 + 7, t0 = d0 + 7;   // staff/wc/toilets, two stalls, tenants from t0
    for (int z = 0; z < 2; z++) {
        mall_stair(p, xa, z, G, 1); mall_stair(p, r0, z, G, 0);
        gal_vwall(p, xa + 3, MALL_ST0, MALL_SH1, z, mBrick); gal_vwall(p, r0 - 1, MALL_ST0, MALL_SH1, z, mBrick); gal_vwall(p, r0 + 3, MALL_ST0, MALL_SH1, z, mBrick);
    }
    // the anchor: one department store on both floors
    int dept = ++p->nunit; p->unitPeople[dept] = 0; p->unitShop[dept] = SHOP_DEPT + 1; p->unitGroup[dept] = 1;
    for (int z = 0; z < 2; z++) mall_shop(p, rg, dept, z, ax0, xb, 10, 18);
    // ground floor, left: staff room + staff wc behind the public toilets
    {
        int staff = mall_room(p, RK_STAFF, 0, 0, 0, 1), swc = mall_room(p, RK_WC, 0, 0, 0, 1), pwc = mall_room(p, RK_TOILETS, land, 0, 1, 0);
        mall_fill(p, staff, 0, bx0, MALL_ST0, bx0 + 4, 10); mall_fill(p, swc, 0, bx0 + 6, MALL_ST0, bx1, 10); mall_fill(p, pwc, 0, bx0, 12, bx1, MALL_SH1);
        gal_vwall(p, bx0 + 5, MALL_ST0, 10, 0, mBrick); gal_hwall(p, bx0, bx1, 11, 0, mBrick); gal_vwall(p, bx1 + 1, MALL_ST0, MALL_SH1, 0, mBrick);
        gal_door(p, bx0 + 5, 9, 0); pf_door(p, bx0 + 1, MALL_YW, 0, G, 0); gal_door(p, bx0 + 3, MALL_YFR, 0);
        row_table(p, rg, staff, 0, bx0, MALL_ST0, bx0 + 4, 10, 4);
        gal_place(p, rg, staff, 0, bx0, MALL_ST0, bx0 + 4, 10, NB_FURN, NK_FURN_TAP, PL_WALL, 0, 0);
        gal_place(p, rg, staff, 0, bx0, MALL_ST0, bx0 + 4, 10, NB_FURN, NKP_FURN_FRIDGE, PL_WALL, 0, 0);
        pf_thing(p, NB_FURN, NK_FURN_TOILET, bx1, MALL_ST0, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, bx1, 10, 0);
        for (int k = 0; k < 3; k++) pf_thing(p, NB_FURN, NK_FURN_TOILET, bx0 + 1 + k * 3, 12, 0);
        pf_thing(p, NB_FURN, NKP_FURN_SINK, bx0, 15, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, bx1, 15, 0);
        for (int x = bx0; x <= bx1; x++) if (x != bx0 + 3) gal_window(p, x, MALL_YFR, 0), pf_set(p, x, MALL_YFR, 0, NK_CELL_WALL, mBrick);
    }
    // two food stalls
    for (int k = 0; k < 2; k++) {
        int a = k ? d0 : c0, b = a + 5;
        int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_SNACKBAR + 1; p->unitGroup[u] = 1;
        mall_shop(p, rg, u, 0, a, b, 11, 20); gal_vwall(p, b + 1, MALL_ST0, MALL_SH1, 0, mBrick);
        mall_tenants++;
    }
    if (two) {   // the supermarket: shelves, gondolas, two tills, open 08-20
        int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_SUPERMARKET + 1; p->unitGroup[u] = 1;
        mall_shop(p, rg, u, 0, xa + 4, xa + 3 + A2, 8, 20); gal_vwall(p, xa + 4 + A2, MALL_ST0, MALL_SH1, 0, mBrick);
        mall_tenants++;
    }
    // tenants: ground floor from t0, upstairs from the first fire stair, both up to the second one
    for (int z = 0; z < 2; z++) {
        int s0[16], s1[16], n = mall_split(z ? xa + 4 : t0, r0 - 2, s0, s1);
        for (int i = 0; i < n; i++) {
            int u = ++p->nunit; p->unitPeople[u] = 0; p->unitGroup[u] = 1;
            p->unitShop[u] = MALL_KINDS[nb_rnd(rg, (int)(sizeof MALL_KINDS / sizeof MALL_KINDS[0]))] + 1;
            mall_shop(p, rg, u, z, s0[i], s1[i], 10, 18);
            if (i + 1 < n) gal_vwall(p, s1[i] + 1, MALL_ST0, MALL_SH1, z, mBrick);
            mall_tenants++;
        }
    }
    // ---- the arcade's furniture: the food court at the left, benches and bins further on ----
    for (int x = bx0 + 2; x + 2 < e0 - 3 && x <= bx0 + 22; x += 5) {
        int ty = MALL_AR0 + 4;
        pf_thing(p, NB_FURN, NK_FURN_TABLE, x, ty, 0);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, x - 1, ty, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x + 1, ty, 0);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, ty - 1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, ty + 1, 0);
        mall_seats += 4;
    }
    pf_thing(p, NB_FURN, NKP_FURN_BIN, xa + 3, MALL_AR0 + 2, 0);
    for (int x = lx + 4; x <= xb - 3; x += 8) {
        int byDoor = 0; for (int k = 0; k < nent; k++) if (abs(x - ent[k]) <= 1 || abs(x + 1 - ent[k]) <= 1) byDoor = 1;
        if (byDoor) continue;
        pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, MALL_AR1 - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_BIN, x + 1, MALL_AR1 - 1, 0);
    }
    pf_thing(p, NB_FURN, NKP_FURN_BENCH, lx + 2, MALL_AR0, 1);
    // bike racks on the street
    for (int x = xa + 1; x <= xb - 1; x += 2) { int clear = 1; for (int k = 0; k < nent; k++) if (abs(x - ent[k]) <= 1) clear = 0;
        if (clear) pf_thing(p, NB_FURN, NKP_FURN_BIKE_RACK, x, MALL_YF + 2, 0); }
    // the roof (a glass roof over the atrium)
    for (int y = MALL_YB; y <= MALL_YF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 2); c->flags |= NB_FLOOR; c->floorMat = y > MALL_AR0 + 1 ? NK_MAT_GLASS : mCon; }
    p->entX = ent[0]; p->entY = MALL_YF + 1;
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}
#endif
