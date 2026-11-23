// nkbuild/castle.h — a late-medieval CASTLE: a Dutch water castle (like Muiderslot), or with a stone
// KEEP (the British keep-and-bailey). NOT shelf. Checks: norms.h nb_castle.
//
// navkit has its own castle (terrain.c GenerateCastle, scenario 13): a square curtain wall with corner
// and stair towers climbed by ladders, a wall walk with merlons, a gate. This one is rules-generated in
// the prefab vocabulary and judged. Unlike the 1999 buildings it mostly needs vocabulary navkit already
// has (a hearth, plank beds, tables and chairs, stockpiles, ladders); what it adds is WATER (a moat:
// navkit's own water level 0..7 per cell), a drawbridge, a well, an altar, a trough.
//
// The plan (street at the bottom): a MOAT all round, a BRIDGE from the street whose last span is a
// DRAWBRIDGE, the GATE in the front wall (a gate passage, open 07:00-19:00), a brick CURTAIN WALL 2 m
// thick and two storeys high, a TOWER at every corner (one a great tower), a WALL WALK on top with
// merlons that runs round from tower to tower, and RANGES built against the inside of the walls round
// a COURTYARD with a WELL: the great hall + kitchen + stores, the lord's rooms, the garrison's barracks
// + armoury, the chapel (public by day), the stables, the guard room by the gate. Every tower is
// climbed by a ladder (navkit's castle does the same; a spiral stair is a ladder to navkit).
// KEEP variant: granite walls, and the lord lives in a freestanding keep in the courtyard: a cellar
// with its own well and stores, a hall entered only on the first floor up an outside stair, the
// lord's chamber above, a roof with battlements.
//
// VARIATION (the seed decides; castle_genome says what it chose): moat width, range depth, where the
// gate sits, which corner has the great tower, which wall each range stands against and the order of
// its rooms, where the well and the keep stand.
#ifndef NKBUILD_CASTLE_H
#define NKBUILD_CASTLE_H
#include <stdio.h>
#include "row.h"

typedef struct { int width, height, keep; uint32_t seed; } CastleLot;
static char castle_genome[256];
static int castle_beds;
enum { CSG_HALL, CSG_LORD, CSG_GARRISON, CSG_STORES, CSG_CHAPEL, CSG_STABLES };
static const char *CSG_NAME[] = { "hall", "lord", "garrison", "stores", "chapel", "stables" };
static int cs_x0, cs_x1, cs_y0, cs_y1, cs_D;

// a range's cell (t along the wall, d away from it into the courtyard); side 0 back, 1 front, 2 left, 3 right
static void cs_xy(int side, int t, int d, int *x, int *y) {
    if (side == 0) { *x = t; *y = cs_y0 + 2 + d; } else if (side == 1) { *x = t; *y = cs_y1 - 2 - d; }
    else if (side == 2) { *x = cs_x0 + 2 + d; *y = t; } else { *x = cs_x1 - 2 - d; *y = t; }
}
static int cs_thing(Prefab *p, int side, int t, int d, int kind, int type) { int x, y; cs_xy(side, t, d, &x, &y); return pf_thing(p, kind, type, x, y, 0); }
static void cs_pile(Prefab *p, int side, int ta, int tb, int da, int db, int n, const int *items) {
    int xa, ya, xb, yb; cs_xy(side, ta, da, &xa, &ya); cs_xy(side, tb, db, &xb, &yb);
    int x = xa < xb ? xa : xb, y = ya < yb ? ya : yb, w = abs(xb - xa) + 1, h = abs(yb - ya) + 1;
    if (p->npile >= NB_MAXPILE) return;
    NbPile *P = &p->pile[p->npile++]; *P = (NbPile){ x, y, 0, w, h, n };
    for (int i = 0; i < n && i < 4; i++) P->item[i] = items[i];
}
static void cs_hearth(Prefab *p, int side, int ta, int da) {   // navkit's 2x2 hearth, no bill: the fire
    int xa, ya, xb, yb; cs_xy(side, ta, da, &xa, &ya); cs_xy(side, ta + 1, da + 1, &xb, &yb);
    if (p->nworks < 64) p->works[p->nworks++] = (NbWorks){ NK_WS_HEARTH, xa < xb ? xa : xb, ya < yb ? ya : yb, 0, -1, -1 };
}
static void cs_door(Prefab *p, int side, int t, int d, int lock, int pub) {
    int x, y; cs_xy(side, t, d, &x, &y); pf_door(p, x, y, 0, lock, pub);
    if (pub && p->nhours < 64) p->hours[p->nhours++] = (NbHours){ x, y, 0, 7, 19 };
}

// one range: rooms along t0..t1, D deep, against the curtain; its courtyard face at d = D
static void cs_range(Prefab *p, NbRng *rg, int u, int side, int t0, int t1, int group, int mW, int *beds) {
    int D = cs_D, len = t1 - t0 + 1, x, y;
    if (len < 5) return;
    for (int t = t0 - 1; t <= t1 + 1; t++) for (int d = 0; d <= D; d++) {
        cs_xy(side, t, d, &x, &y);
        if (t == t0 - 1 || t == t1 + 1 || d == D) pf_wall(p, x, y, 0, mW); else pf_floor(p, x, y, 0, NK_MAT_OAK, 0);
        NbCell *r = pf_at(p, x, y, 1); r->flags |= NB_FLOOR; r->floorMat = NK_MAT_SLATE;   // the roof
    }
    // the rooms of this group, in order along t (the seed may flip the order)
    int kinds[4], lens[4], n = 0;
    if (group == CSG_HALL) {
        if (len >= 24) { kinds[n] = RK_STORAGE; lens[n++] = 5; }
        kinds[n] = RK_KITCHEN; lens[n++] = 6; kinds[n] = RK_GREATHALL; lens[n++] = len - 6 - 1 - (len >= 24 ? 6 : 0);
    } else if (group == CSG_LORD) { int b = len >= 20; kinds[n] = RK_LIVING; lens[n++] = len - 7 - (b ? 5 : 0); kinds[n] = RK_BEDROOM; lens[n++] = 6; if (b) { kinds[n] = RK_BEDROOM; lens[n++] = 4; } }
    else if (group == CSG_GARRISON) { kinds[n] = RK_DORM; lens[n++] = len - 6; kinds[n] = RK_STORAGE; lens[n++] = 5; }
    else if (group == CSG_STORES) { int k = len / 7 < 1 ? 1 : len / 7 > 4 ? 4 : len / 7, l = (len - (k - 1)) / k;
        for (int i = 0; i < k; i++) { kinds[n] = RK_STORAGE; lens[n++] = i == k - 1 ? len - (k - 1) - l * (k - 1) : l; } }
    else if (group == CSG_CHAPEL) { if (len >= 13) { kinds[n] = RK_CHAPEL; lens[n++] = len - 6; kinds[n] = RK_GUARD; lens[n++] = 5; } else { kinds[n] = RK_CHAPEL; lens[n++] = len; } }
    else { kinds[n] = RK_STABLE; lens[n++] = len; }
    int flip = nb_rnd(rg, 2), towardGate = side == 1;
    if (towardGate) flip = (t0 > cs_x0 + (cs_x1 - cs_x0) / 2);   // the guard room ends up by the gate
    if (flip) for (int i = 0; i < n / 2; i++) { int a = kinds[i]; kinds[i] = kinds[n - 1 - i]; kinds[n - 1 - i] = a; a = lens[i]; lens[i] = lens[n - 1 - i]; lens[n - 1 - i] = a; }
    int t = t0, prevKitchen = -1, prevHall = -1, wallAt[4] = { 0 };
    for (int i = 0; i < n; i++) {
        int a = t, b = i == n - 1 ? t1 : t + lens[i] - 1, k = kinds[i], pub = k == RK_CHAPEL;
        int r = pf_room(p, k, u, 0); p->room[r].pub = pub;
        for (int tt = a; tt <= b; tt++) for (int d = 0; d < D; d++) { cs_xy(side, tt, d, &x, &y); pf_at(p, x, y, 0)->room = r; }
        wallAt[i] = b + 1;
        if (i < n - 1) for (int d = 0; d < D; d++) { cs_xy(side, b + 1, d, &x, &y); pf_wall(p, x, y, 0, mW); }
        int mid = (a + b) / 2;
        // doors onto the courtyard; windows for the hall, the lord and the chapel
        if (k == RK_GREATHALL) { cs_door(p, side, a + 1, D, u, 0); cs_door(p, side, b - 1, D, u, 0); }
        else cs_door(p, side, k == RK_GUARD ? (flip ? a : b) : mid, D, u, pub);
        if (k == RK_STABLE && b - a >= 6) cs_door(p, side, mid + 2, D, u, 0);
        if (k == RK_GREATHALL || k == RK_LIVING || k == RK_BEDROOM || k == RK_CHAPEL)
            for (int tt = a + 2; tt <= b - 2; tt += 3) { cs_xy(side, tt, D, &x, &y); if (pf_at(p, x, y, 0)->cell == NK_CELL_WALL) gal_window(p, x, y, 0); }
        // furnish (d 0 = against the curtain, D-1 = by the courtyard)
        static const int FOOD[] = { NK_ITEM_WHEAT, NK_ITEM_FLOUR, NK_ITEM_DRIED_BERRIES, NK_ITEM_DRIED_ROOT };
        static const int HAY[] = { NK_ITEM_DRIED_GRASS };
        if (k == RK_GREATHALL) {
            int ta = a + 1, tb = b - 1, md = D / 2;   // one long table (the fire is for warmth: navkit's hearth would make it a kitchen)
            for (int tt = ta; tt <= tb; tt++) { cs_thing(p, side, tt, md, NB_FURN, NK_FURN_TABLE);
                cs_thing(p, side, tt, md - 1, NB_FURN, NK_FURN_CHAIR); cs_thing(p, side, tt, md + 1, NB_FURN, NK_FURN_CHAIR); }
            prevHall = i;
        } else if (k == RK_KITCHEN) {
            cs_hearth(p, side, a, 0);
            cs_thing(p, side, a + 3, 0, NB_WS, NK_WS_COUNTER); cs_thing(p, side, a + 4, 0, NB_WS, NK_WS_BUTCHER);
            cs_pile(p, side, a, a + 1, D - 2, D - 1, 4, FOOD);
            prevKitchen = i;
        } else if (k == RK_STORAGE) {
            cs_pile(p, side, a, b, 0, D - 3, 4, FOOD);
        } else if (k == RK_LIVING) {   // the solar
            cs_thing(p, side, mid, D / 2, NB_FURN, NK_FURN_TABLE);
            cs_thing(p, side, mid - 1, D / 2, NB_FURN, NK_FURN_CHAIR); cs_thing(p, side, mid + 1, D / 2, NB_FURN, NK_FURN_CHAIR);
            cs_thing(p, side, a, 0, NB_FURN, NKP_FURN_WARDROBE);
        } else if (k == RK_BEDROOM) {
            if (b - a >= 5) { cs_thing(p, side, a + 1, 0, NB_FURN, NKP_FURN_DOUBLE_BED); *beds += 2; cs_thing(p, side, b, 0, NB_FURN, NKP_FURN_WARDROBE); }
            else { cs_thing(p, side, a + 1, 0, NB_FURN, NK_FURN_PLANK_BED); *beds += 1; cs_thing(p, side, b, 0, NB_FURN, NK_FURN_CHAIR); }
        } else if (k == RK_DORM) {
            for (int tt = a; tt <= b; tt++) for (int d = 0; d <= 2; d += 2) { if (d == 2 && (tt == a || tt == b)) continue; cs_thing(p, side, tt, d, NB_FURN, NK_FURN_PLANK_BED); *beds += 1; }
        } else if (k == RK_CHAPEL) {
            cs_thing(p, side, a, D / 2, NB_FURN, NKP_FURN_ALTAR);
            for (int tt = a + 2; tt <= b - 1; tt += 2) for (int d = 1; d < D - 1; d += 2) cs_thing(p, side, tt, d, NB_FURN, NKP_FURN_BENCH);
        } else if (k == RK_GUARD) {
            cs_thing(p, side, mid, 1, NB_FURN, NK_FURN_TABLE); cs_thing(p, side, mid, 2, NB_FURN, NK_FURN_CHAIR); cs_thing(p, side, mid - 1, 1, NB_FURN, NK_FURN_CHAIR);
            cs_pile(p, side, a, a, 0, 1, 0, NULL);   // the weapons
        } else if (k == RK_STABLE) {
            for (int tt = a; tt <= b; tt += 2) cs_thing(p, side, tt, 0, NB_FURN, NKP_FURN_TROUGH);
            cs_pile(p, side, b - 1, b, 2, 3, 1, HAY);
        }
        t = b + 2;
    }
    // the kitchen opens into the hall (food goes in, not across the courtyard)
    if (prevKitchen >= 0 && prevHall >= 0 && abs(prevKitchen - prevHall) == 1) {
        cs_door(p, side, wallAt[prevKitchen < prevHall ? prevKitchen : prevHall], D - 2, 0, 0);
    }
}

static void castle_build(Prefab *p, const CastleLot *L) {
    NbRng rng = { L->seed * 2246822519u + 3 }; NbRng *rg = &rng;
    int W = L->width < 64 ? 64 : L->width > 124 ? 124 : L->width, H = L->height < 46 ? 46 : L->height > 62 ? 62 : L->height;
    int keep = L->keep, mW = keep ? NK_MAT_GRANITE : NK_MAT_BRICK;
    pf_clear(p, W, H, 4);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    castle_beds = 0;
    char *G = castle_genome; int gn = 0; G[0] = 0;
#define GEN(...) gn += snprintf(G + gn, sizeof castle_genome - gn > 0 ? sizeof castle_genome - gn : 0, __VA_ARGS__)
    int u = ++p->nunit; p->unitShop[u] = SHOP_CASTLE + 1;
    int m = 3 + nb_rnd(rg, 3);
    int x0 = m + 1, x1 = W - 2 - m, y0 = m + 1, y1 = H - 4 - m;
    cs_x0 = x0; cs_x1 = x1; cs_y0 = y0; cs_y1 = y1;
    cs_D = 5 + nb_rnd(rg, 2); int D = cs_D;
    GEN("moat %d m, ranges %d m", m, D);
    // ---- the moat, the bridge ----
    for (int y = y0 - m; y <= y1 + m; y++) for (int x = x0 - m; x <= x1 + m; x++)
        if (x < x0 || x > x1 || y < y0 || y > y1) pf_at(p, x, y, 0)->water = 7;
    int off = nb_rnd(rg, 3) - 1, gx = (x0 + x1) / 2 + off * ((x1 - x0) / 6);
    GEN(", gate %s", off < 0 ? "left" : off > 0 ? "right" : "central");
    for (int y = y1 + 1; y <= y1 + m; y++) for (int x = gx; x <= gx + 1; x++) {
        NbCell *c = pf_at(p, x, y, 0); c->water = 0; c->flags |= NB_FLOOR; c->floorMat = NK_MAT_OAK;
        if (y <= y1 + 2) c->flags |= NB_DRAWBRIDGE;
    }
    // ---- the curtain wall, two storeys; the wall walk on top ----
    int walk = pf_room(p, RK_WALLWALK, u, 2);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        int ring = x - x0 < y - y0 ? x - x0 : y - y0; if (x1 - x < ring) ring = x1 - x; if (y1 - y < ring) ring = y1 - y;
        if (ring > 1) continue;
        for (int z = 0; z < 2; z++) pf_wall(p, x, y, z, mW);
        if (ring == 1 || (x + y) % 2) pf_floor(p, x, y, 2, mW, walk);   // the walk, and the crenels between merlons
        else pf_wall(p, x, y, 2, mW);                                    // a merlon
    }
    // ---- the corner towers, three storeys, a ladder up the middle ----
    int T[4] = { 5, 5, 5, 5 }, big = keep ? -1 : nb_rnd(rg, 4);
    static const char *CORNER[] = { "NW", "NE", "SW", "SE" };
    if (big >= 0) { T[big] = 7; GEN(", great tower %s", CORNER[big]); }
    for (int c = 0; c < 4; c++) {
        int t = T[c], tx = c & 1 ? x1 - t + 1 : x0, ty = c & 2 ? y1 - t + 1 : y0, west = !(c & 1), north = !(c & 2);
        for (int z = 0; z < 3; z++) {
            int r = pf_room(p, RK_TOWER, u, z);
            for (int y = ty; y < ty + t; y++) for (int x = tx; x < tx + t; x++) {
                if (x == tx || y == ty || x == tx + t - 1 || y == ty + t - 1) pf_wall(p, x, y, z, mW);
                else { NbCell *cc = pf_at(p, x, y, z); cc->flags &= ~NB_FLOOR; pf_floor(p, x, y, z, NK_MAT_OAK, r); }
            }
            int lx = tx + t / 2, ly = ty + t / 2;
            pf_set(p, lx, ly, z, z == 0 ? NK_CELL_LADDER_UP : z == 2 ? NK_CELL_LADDER_DOWN : NK_CELL_LADDER_BOTH, NK_MAT_OAK);
            if (z == 1 && t >= 7 && p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ tx + 1, ty + 1, 1, 2, 2 };   // the great tower's treasury
        }
        for (int y = ty; y < ty + t; y++) for (int x = tx; x < tx + t; x++) { NbCell *cc = pf_at(p, x, y, 3); cc->flags |= NB_FLOOR; cc->floorMat = NK_MAT_SLATE; }
        int dx = west ? tx + t - 1 : tx;
        pf_door(p, dx, north ? y0 + 2 : y1 - 2, 0, u, 0);                                    // into the courtyard
        pf_door(p, dx, north ? y0 + 1 : y1 - 1, 2, 0, 0);                                    // onto the front / back walk
        pf_door(p, west ? x0 + 1 : x1 - 1, north ? ty + t - 1 : ty, 2, 0, 0);               // onto the side walk
    }
    // ---- the gate: a passage through the front wall ----
    int pass = pf_room(p, RK_GATEHOUSE, u, 0); p->room[pass].pub = 1;
    for (int x = gx; x <= gx + 1; x++) {
        pf_door(p, x, y1, 0, u, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ x, y1, 0, 7, 19 };
        pf_floor(p, x, y1 - 1, 0, NK_MAT_GRANITE, pass);
    }
    // ---- the courtyard ----
    int yard = pf_room(p, RK_YARD, u, 0); p->room[yard].pub = 1;
    for (int y = y0 + 2; y <= y1 - 2; y++) for (int x = x0 + 2; x <= x1 - 2; x++) { NbCell *c = pf_at(p, x, y, 0); if (c->cell == NK_CELL_AIR && !c->room) c->room = yard; }
    // ---- the ranges: the seed decides which wall stands behind which ----
    int big3[3] = { CSG_HALL, keep ? CSG_STORES : CSG_LORD, CSG_GARRISON };
    for (int i = 2; i > 0; i--) { int j = nb_rnd(rg, i + 1), a = big3[i]; big3[i] = big3[j]; big3[j] = a; }
    int fr = nb_rnd(rg, 2);   // chapel front-left or front-right
    GEN(", %s back, %s left, %s right, chapel front %s", CSG_NAME[big3[0]], CSG_NAME[big3[1]], CSG_NAME[big3[2]], fr ? "right" : "left");
    cs_range(p, rg, u, 0, x0 + T[0] + 3, x1 - T[1] - 3, big3[0], mW, &castle_beds);
    // the side ranges keep clear of the back and front ranges' faces: a lane round every corner tower
    int sy0 = y0 + 2 + D + 3, sy1 = y1 - 2 - D - 3;
    cs_range(p, rg, u, 2, sy0 > y0 + T[0] + 3 ? sy0 : y0 + T[0] + 3, sy1 < y1 - T[2] - 3 ? sy1 : y1 - T[2] - 3, big3[1], mW, &castle_beds);
    cs_range(p, rg, u, 3, sy0 > y0 + T[1] + 3 ? sy0 : y0 + T[1] + 3, sy1 < y1 - T[3] - 3 ? sy1 : y1 - T[3] - 3, big3[2], mW, &castle_beds);
    cs_range(p, rg, u, 1, x0 + T[2] + 3, gx - 2, fr ? CSG_STABLES : CSG_CHAPEL, mW, &castle_beds);
    cs_range(p, rg, u, 1, gx + 3, x1 - T[3] - 3, fr ? CSG_CHAPEL : CSG_STABLES, mW, &castle_beds);
    // ---- the keep (variant): freestanding in the courtyard, entered on the first floor ----
    int kcx0 = x0 + 2 + D + 4, kcx1 = x1 - 2 - D - 4, kcy0 = y0 + 2 + D + 3, kcy1 = y1 - 2 - D - 4;
    if (keep) {
        int K = 11; if (kcy1 - 2 - kcy0 + 1 < K) K = 9;
        if (kcy1 - 2 - kcy0 + 1 < K || kcx1 - kcx0 + 1 < K) { GEN(", no room for a keep"); keep = 0; }
        else {
            int where = nb_rnd(rg, 3), kx0 = where == 0 ? kcx0 : where == 2 ? kcx1 - K + 1 : (kcx0 + kcx1 - K + 1) / 2, ky0 = kcy0;
            int kx1 = kx0 + K - 1, ky1 = ky0 + K - 1, kx = (kx0 + kx1) / 2;
            static const char *WH[] = { "left", "centre", "right" };
            GEN(", keep %d m %s", K, WH[where]);
            int rk[4] = { RK_STORAGE, RK_GREATHALL, RK_BEDROOM, RK_ROOF };
            for (int z = 0; z < 4; z++) {
                int r = pf_room(p, rk[z], u, z);
                for (int y = ky0; y <= ky1; y++) for (int x = kx0; x <= kx1; x++) {
                    int edge = x == kx0 || y == ky0 || x == kx1 || y == ky1;
                    NbCell *c = pf_at(p, x, y, z); c->room = 0;
                    if (z < 3) { if (edge) pf_wall(p, x, y, z, NK_MAT_GRANITE); else pf_floor(p, x, y, z, NK_MAT_OAK, r); }
                    else if (edge && (x + y) % 2 == 0) pf_wall(p, x, y, z, NK_MAT_GRANITE);
                    else pf_floor(p, x, y, z, NK_MAT_GRANITE, r);
                }
                pf_set(p, kx0 + 1, ky0 + 1, z, z == 0 ? NK_CELL_LADDER_UP : z == 3 ? NK_CELL_LADDER_DOWN : NK_CELL_LADDER_BOTH, NK_MAT_OAK);
                if (z == 1 || z == 2) for (int x = kx0 + 2; x < kx1; x += 3) { gal_window(p, x, ky0, z); if (x != kx) gal_window(p, x, ky1, z); }
            }
            pf_door(p, kx, ky1, 1, u, 0);                                                     // the only door, a storey up
            pf_set(p, kx, ky1 + 1, 0, NK_CELL_RAMP_N, NK_MAT_GRANITE); pf_at(p, kx, ky1 + 1, 0)->room = yard;   // the outside stair
            // the cellar: a well and the stores; the hall; the lord's chamber
            pf_thing(p, NB_FURN, NKP_FURN_WELL, kx1 - 1, ky1 - 1, 0);
            if (p->npile < NB_MAXPILE) { p->pile[p->npile] = (NbPile){ kx0 + 3, ky0 + 1, 0, K - 5, 3, 4 }; memcpy(p->pile[p->npile].item, (int8_t[]){ NK_ITEM_WHEAT, NK_ITEM_FLOUR, NK_ITEM_DRIED_BERRIES, NK_ITEM_DRIED_ROOT }, 4); p->npile++; }
            for (int x = kx0 + 3; x <= kx1 - 3; x++) { pf_thing(p, NB_FURN, NK_FURN_TABLE, x, ky0 + 4, 1); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, ky0 + 3, 1); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, ky0 + 5, 1); }
            pf_thing(p, NB_FURN, NKP_FURN_DOUBLE_BED, kx1 - 2, ky0 + 1, 2); pf_thing(p, NB_FURN, NK_FURN_PLANK_BED, kx0 + 3, ky1 - 1, 2); castle_beds += 3;
            pf_thing(p, NB_FURN, NKP_FURN_WARDROBE, kx1 - 1, ky1 - 1, 2);
        }
    }
    // ---- the well, somewhere in the open courtyard ----
    for (int tries = 0; tries < 200; tries++) {
        int x = kcx0 - 2 + nb_rnd(rg, kcx1 - kcx0 + 5), y = kcy0 - 1 + nb_rnd(rg, kcy1 - kcy0 + 3), ok = 1;
        for (int yy = y - 2; yy <= y + 2 && ok; yy++) for (int xx = x - 2; xx <= x + 2 && ok; xx++)
            if (!pf_in(p, xx, yy, 0) || pf_at(p, xx, yy, 0)->room != yard || pf_at(p, xx, yy, 0)->cell != NK_CELL_AIR) ok = 0;
        if (abs(x - gx) <= 2) ok = 0;
        if (ok) { pf_thing(p, NB_FURN, NKP_FURN_WELL, x, y, 0); (void)0; break; }
    }
    // the garrison is as big as the hall can feed in two sittings: barracks beds beyond that stay out
    {
        int seats = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            if (r && p->room[r].kind == RK_GREATHALL && t->type == NK_FURN_CHAIR && t->kind == NB_FURN) seats++; }
        for (int i = p->nthing - 1; i >= 0 && castle_beds > 2 * seats; i--) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            if (r && p->room[r].kind == RK_DORM && t->type == NK_FURN_PLANK_BED) { p->thing[i] = p->thing[--p->nthing]; castle_beds--; } }
        gn += snprintf(G + gn, sizeof castle_genome - gn > 0 ? sizeof castle_genome - gn : 0, ", %d people", castle_beds);
    }
    p->unitPeople[u] = castle_beds > 255 ? 255 : castle_beds;
    p->entX = gx; p->entY = H - 1;
#undef GEN
    pf_finish(p);
}
#endif
