// nkbuild/restaurant.h — a RESTAURANT, plain or LUXE (fine dining). NOT shelf. Checks: norms.h
// nb_restaurant (covers, space, the kitchen's share, the waiters' walk, escape; and for the luxe one the
// cloakroom and no guest seeing into the kitchen) and access.h (sell, make, serve, seats, guest toilets, the staff).
//
// Back (the alley) to front (the street):
//   the back-of-house strip: the COLD STORE, the DRY STORE (the back door: deliveries), (luxe: the WINE
//   room), the staff's CHANGING ROOM (their own door; lockers, the staff table), the staff wc
//   the KITCHEN: the cooking line as an island (stoves, counters), the dish wash, the fridges, the PASS
//   (a counter at the service door)
//   the DINING ROOM: the BAR (the beer tap, the till, stools) with the waiters coming out behind it, the
//   guest toilets in a corner, tables in a grid (plain: tables of four, close; luxe: twos and fours, wide)
//   plain: the terrace on the pavement; luxe: the ENTRANCE with the maitre d's desk and the CLOAKROOM, and
//   between the kitchen and the dining room a SERVICE LOBBY with its doors round a corner: no guest ever
//   sees into the kitchen
#ifndef NKBUILD_RESTAURANT_H
#define NKBUILD_RESTAURANT_H
#include <stdio.h>
#include "row.h"

typedef struct { int width, luxe; uint32_t seed; } RestLot;
static int rs_covers, rs_a, rs_b, rs_yK, rs_yF, rs_sd, rs_D0;   // (for tests)

static int rs_room(Prefab *p, int kind, int u, int pub) { int r = pf_room(p, kind, u, 0); p->room[r].pub = pub; return r; }
static void rs_fill(Prefab *p, int r, int a, int y0, int b, int y1, int mat) { for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, mat, r); }
static int rs_free(const Prefab *p, int x, int y, int r) {
    if (!pf_in(p, x, y, 0) || p->c[0][y][x].room != r || p->c[0][y][x].cell != NK_CELL_AIR || pf_thing_at(p, x, y, 0) >= 0) return 0;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].cell == NK_CELL_DOOR) return 0; }   // never in a doorway
    return 1;
}

static void rest_build(Prefab *p, const RestLot *L) {
    NbRng rng = { L->seed * 2654435761u + 107 }; NbRng *rg = &rng;
    int luxe = L->luxe ? 1 : 0, w = L->width < 16 ? 16 : L->width > 28 ? 28 : L->width;
    if (luxe && w < 20) w = 20;
    const int mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mW = NK_MAT_OAK;
    nb_gen_reset();
    // VARIATION: mirrored (the bar and the toilets on either side), the terrace (plain), the tables' grid offset
    int mirror = nb_pick(rg, 2), terrace = !luxe && !nb_pick(rg, 3) ? 0 : !luxe, off = nb_pick(rg, 2);
    int KD = luxe ? 7 : 5, DD = luxe ? 14 : 10;
    int x0 = 1, a = x0 + 1, b = a + w - 1, x1 = b + 1, W = x1 + 2;
    const int yB = 2, S0 = 3, S1 = 5, K0 = 7, K1 = K0 + KD - 1, yK = K1 + 1, D0 = yK + 1, yF = D0 + DD, D1 = yF - 1, H = yF + 5;
    pf_clear(p, W, H, 2);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    rs_covers = 0; rs_a = a; rs_b = b; rs_yK = yK; rs_yF = yF; rs_D0 = D0;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_RESTAURANT + 1;
    gal_hwall(p, x0, x1, yB, 0, mB); gal_hwall(p, x0, x1, yF, 0, mB); gal_vwall(p, x0, yB, yF, 0, mB); gal_vwall(p, x1, yB, yF, 0, mB);
    gal_hwall(p, x0, x1, 6, 0, mB); gal_hwall(p, x0, x1, yK, 0, mB);
    // ---- the back-of-house strip ----
    int ws[5] = { 4, 3, luxe ? 3 : 0, 0, 2 }, kinds[5] = { RK_COLD, RK_STOCK, RK_STORAGE, RK_CHANGING, RK_WC };
    ws[3] = w - (ws[0] + ws[1] + ws[2] + ws[4]) - (luxe ? 4 : 3);
    int sx = a, chA = 0, chB = 0, wcx = 0;
    for (int i = 0; i < 5; i++) {
        if (!ws[i]) continue;
        int ra = sx, rb = sx + ws[i] - 1, r = rs_room(p, kinds[i], u, 0);
        rs_fill(p, r, ra, S0, rb, S1, mC);
        if (rb + 1 < x1) for (int y = S0; y <= S1; y++) pf_wall(p, rb + 1, y, 0, mB);
        int m = (ra + rb) / 2;
        if (kinds[i] == RK_WC) { pf_door(p, ra - 1, S0 + 1, 0, 0, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, rb, S0, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, rb, S1, 0); wcx = ra; }
        else pf_door(p, m, 6, 0, 0, 0);                                                                            // into the kitchen
        if (kinds[i] == RK_COLD) { for (int x = ra; x <= rb; x++) pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, x, S0, 0); if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ ra, S1, 0, ws[i], 1 }; }
        if (kinds[i] == RK_STOCK) { pf_door(p, m, yB, 0, u, 0); for (int y = S0; y <= S1; y++) pf_thing(p, NB_FURN, NKP_FURN_SHELF, ra, y, 0); if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ ra + 1, S0, 0, ws[i] - 1, 1 }; }
        if (kinds[i] == RK_STORAGE) for (int x = ra; x <= rb; x++) pf_thing(p, NB_FURN, NKP_FURN_SHELF, x, S0, 0);   // the wine
        if (kinds[i] == RK_CHANGING) { chA = ra; chB = rb; pf_door(p, rb - 1, yB, 0, u, 0);                          // the staff's own door
            for (int x = ra; x <= rb - 2; x++) pf_thing(p, NB_FURN, NKP_FURN_LOCKER, x, S0, 0);
            pf_thing(p, NB_FURN, NK_FURN_TABLE, rb, S1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, rb - 1, S1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, rb, S0 + 1, 0); }
        sx = rb + 2;
    }
    (void)chA; (void)chB; (void)wcx;
    // ---- the kitchen ----
    int kit = rs_room(p, RK_PROKITCHEN, u, 0);
    rs_fill(p, kit, a, K0, b, K1, mC);
    int covers = luxe ? (w * DD) / 3 : (w * DD) / 2, stoves = covers / 14 + 1, ly = K0 + 2;
    for (int i = 0; i < stoves && a + 2 + i <= b - 3; i++) pf_thing(p, NB_WS, NK_WS_STOVE, a + 2 + i, ly, 0);
    for (int x = a + 2 + stoves; x <= b - 3 && x <= a + 2 + stoves + 2; x++) pf_thing(p, NB_WS, NK_WS_COUNTER, x, ly, 0);
    pf_thing(p, NB_FURN, NKP_FURN_OVEN, a + 2, ly + 2, 0);
    if (!luxe) pf_thing(p, NB_FURN, NKP_FURN_FRYER, a + 3, ly + 2, 0);
    pf_thing(p, NB_FURN, NKP_FURN_SINK, b, K0 + 1, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, b, K0 + 2, 0);   // the dish wash
    pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, a, K0 + 1, 0); pf_thing(p, NB_FURN, NK_FURN_TAP, a, K0 + 2, 0);
    // ---- the service door (the pass beside it); luxe: through a service lobby round a corner ----
    int bx = b - 1;                                   // the bar's side: east (mirrored later)
    int sd = a + w / 2 + 1; rs_sd = sd;   // near the middle: no table far from the kitchen
    pf_thing(p, NB_WS, NK_WS_COUNTER, sd - 1, K1, 0);  // the pass
    int din = rs_room(p, RK_DINING, u, 1);
    rs_fill(p, din, a, D0, b, D1, mW);
    if (luxe) {   // the service lobby: x sd-2..sd, rows D0..D0+1; the kitchen's door at its west end, the dining room's on its south side at the east end
        int sl = rs_room(p, RK_SERVICE, u, 0);
        rs_fill(p, sl, sd - 2, D0, sd, D0 + 1, mC);
        for (int x = sd - 3; x <= sd + 1; x++) pf_wall(p, x, D0 + 2, 0, mB);
        for (int y = D0; y <= D0 + 2; y++) { pf_wall(p, sd - 3, y, 0, mB); pf_wall(p, sd + 1, y, 0, mB); }
        pf_door(p, sd - 2, yK, 0, u, 0); pf_door(p, sd, D0 + 2, 0, u, 0);
        pf_thing(p, NB_FURN, NKP_FURN_SHELF, sd - 1, D0 + 1, 0);   // a sideboard: the view through stops here
    } else pf_door(p, sd, yK, 0, u, 0);
    // ---- the bar: along the east wall at the front, the bartender behind it ----
    int barTop = luxe ? D1 - 7 : D1 - 6, barBot = D1 - 2;
    for (int y = barTop; y <= barBot; y++) pf_thing(p, NB_WS, NK_WS_COUNTER, bx - 1, y, 0);
    pf_thing(p, NB_FURN, NKP_FURN_TILL, bx - 1, barBot + 1, 0);
    pf_thing(p, NB_FURN, NKP_FURN_BEER_TAP, b, barTop + 1, 0);
    for (int y = barTop; y <= barTop + 2; y++) pf_thing(p, NB_FURN, NK_FURN_CHAIR, bx - 2, y, 0);   // stools
    // ---- the guest toilets: the far corner at the back (west) ----
    { int ta = a, tb = a + 5, lob = rs_room(p, RK_TOILETS, u, 1), c1 = rs_room(p, RK_WC, u, 1), c2 = rs_room(p, RK_WC, u, 1);
      rs_fill(p, c1, ta, D0, ta + 1, D0 + 1, mC); rs_fill(p, c2, ta + 3, D0, tb, D0 + 1, mC); pf_wall(p, ta + 2, D0, 0, mB); pf_wall(p, ta + 2, D0 + 1, 0, mB);
      for (int x = ta; x <= tb; x++) pf_wall(p, x, D0 + 2, 0, mB);
      pf_door(p, ta + 1, D0 + 2, 0, 0, 0); pf_door(p, ta + 3, D0 + 2, 0, 0, 0);
      rs_fill(p, lob, ta, D0 + 3, tb, D0 + 4, mC);
      for (int x = ta; x <= tb + 1; x++) pf_wall(p, x, D0 + 5, 0, mB); for (int y = D0; y <= D0 + 5; y++) pf_wall(p, tb + 1, y, 0, mB);
      pf_door(p, tb - 1, D0 + 5, 0, 0, 0);
      pf_thing(p, NB_FURN, NK_FURN_TOILET, ta, D0, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, tb, D0, 0);
      pf_thing(p, NB_FURN, NKP_FURN_SINK, ta, D0 + 4, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, ta + 2, D0 + 4, 0);
      if (luxe) { pf_thing(p, NB_FURN, NK_FURN_TOILET, ta + 4, D0, 0); } }
    // ---- luxe: the entrance (the maitre d's desk), the cloakroom ----
    int ea = a, eb = a + 6;
    if (luxe) {
        int ent = rs_room(p, RK_LOBBY, u, 1), clk = rs_room(p, RK_CLOAK, u, 0);
        rs_fill(p, ent, ea, D1 - 2, eb, D1, mW); rs_fill(p, clk, eb + 2, D1 - 2, eb + 4, D1, mC);
        for (int x = ea; x <= eb + 5; x++) pf_wall(p, x, D1 - 3, 0, mB);
        for (int y = D1 - 3; y <= D1; y++) { pf_wall(p, eb + 1, y, 0, mB); pf_wall(p, eb + 5, y, 0, mB); }
        pf_door(p, ea + 3, D1 - 3, 0, 0, 0);                 // into the dining room, past the desk
        pf_door(p, eb + 1, D1 - 1, 0, u, 0);                 // the cloakroom: the staff take the coats
        pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, ea + 1, D1 - 2, 0);
        for (int y = D1 - 2; y <= D1; y++) pf_thing(p, NB_FURN, NKP_FURN_CLOTHES_RACK, eb + 4, y, 0);
        pf_door(p, ea + 3, yF, 0, u, 1); pf_at(p, ea + 3, yF, 0)->flags |= NB_ESCAPE;   // the street door, 18-24
        if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ ea + 3, yF, 0, 18, 24 };
        for (int x = a; x <= b; x++) if (x != ea + 3) gal_window(p, x, yF, 0);
    } else {
        int fd = a + 3;
        for (int x = a; x <= b; x++) gal_window(p, x, yF, 0);
        pf_door(p, fd, yF, 0, u, 1); pf_at(p, fd, yF, 0)->flags |= NB_ESCAPE; if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ fd, yF, 0, 11, 23 };
    }
    pf_door(p, x0, D1 - (luxe ? 5 : 1), 0, u, 0); pf_at(p, x0, D1 - (luxe ? 5 : 1), 0)->flags |= NB_ESCAPE;   // the emergency door to the side passage
    // ---- the tables: a grid over the dining room's free floor ----
    int stepX = luxe ? 4 : 3, stepY = luxe ? 4 : 3;
    for (int ty = D0 + 1 + (luxe ? 3 : 0); ty <= D1 - 1; ty += stepY) for (int tx = a + 1 + off; tx <= b - 4; tx += stepX) {
        int two = luxe && ((tx + ty) / stepX) % 2;   // luxe: tables for two between the fours
        int ok = rs_free(p, tx, ty, din) && rs_free(p, tx - 1, ty, din) && rs_free(p, tx + 1, ty, din) && (two || (rs_free(p, tx, ty - 1, din) && rs_free(p, tx, ty + 1, din)));
        if (!ok) continue;
        pf_thing(p, NB_FURN, NK_FURN_TABLE, tx, ty, 0);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx - 1, ty, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx + 1, ty, 0); rs_covers += 2;
        if (!two) { pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx, ty - 1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx, ty + 1, 0); rs_covers += 2; }
    }
    // the terrace (plain): on the pavement
    if (terrace) { int ter = rs_room(p, RK_TERRACE, u, 1);
        for (int y = yF + 1; y <= yF + 3; y++) for (int x = a + 5; x <= b; x++) pf_floor(p, x, y, 0, mC, ter);
        for (int tx = a + 6; tx <= b - 1; tx += 3) { pf_thing(p, NB_FURN, NK_FURN_TABLE, tx, yF + 2, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx - 1, yF + 2, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx + 1, yF + 2, 0); } }
    // more than 50 guest seats (tables, stools, the terrace): a third toilet
    { int seats = 0; for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[0][t->y][t->x].room; if (r && p->room[r].pub && t->kind == NB_FURN && t->type == NK_FURN_CHAIR) seats++; }
      if (seats > 50 && !luxe) pf_thing(p, NB_FURN, NK_FURN_TOILET, a + 4, D0, 0); }
    for (int y = yB; y <= yF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mC; }
    p->entX = a + 3; p->entY = yF + 1;
    NB_GEN("%s, %d m wide: %d covers, %d stoves; the bar %s%s", luxe ? "luxe" : "plain", w, rs_covers, stoves, mirror ? "west" : "east", terrace ? ", a terrace" : "");
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}
#endif
