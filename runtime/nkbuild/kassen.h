// nkbuild/kassen.h — a GLASSHOUSE NURSERY in the Westland (a tomato grower, now). NOT shelf. The land cart's sixth
// kind (nk-land). Checks: nb_kassen (below), access.h (the crew: a wc, water, a table), caps.h (the workers' house).
//
// One Venlo glasshouse, glass walls and a glass roof, 74 x 59 m: the MIDDLE PATH (middenpad) across it, and either
// side of it the crop: rows of hanging GUTTERS (the tomato plants), and between every two rows a PIPE RAIL, the
// heating pipes the picking trolleys run on, each rail running out onto the middle path. The HEATING: the boiler
// house (a CHP boiler, its heat buffer outside) feeds a header along both edges of the middle path, which feeds
// every rail. In winter the crop is LIT (grow lamps over the rails) and at night the SCREENS are drawn over the
// roof and the walls. West of the glasshouse the grower's block: the office, the canteen, the toilets, the
// changing room and the HYGIENE room (hand wash, boot bath) that is the crew's only way into the glass; the
// PACKING HALL the trolleys come into from the middle path (a door no person uses), the COLD STORE, and its dock
// for the auction's truck. East: the RAINWATER BASIN the gutters fill. The seed picks lit or not, the basin's
// size, and whether the grower houses his seasonal pickers on the nursery (a house for eight).
#ifndef NKBUILD_KASSEN_H
#define NKBUILD_KASSEN_H
#include <stdio.h>
#include "stolp.h"   // nb_box_reach

typedef struct { int lit; uint32_t seed; } KsLot;   // lit: 1 lit (winter), 0 not (-1: the seed picks)
static int ks_lit, ks_gutters, ks_lamps, ks_house, ks_basin;   // (for tests and the panel)
enum { KS_W = 120, KS_H = 92, KS_GX0 = 23, KS_GX1 = 97, KS_GY0 = 4, KS_GY1 = 62 };

static void kassen_build(Prefab *p, const KsLot *L) {
    NbRng rng = { L->seed * 2654435761u + 613 }; NbRng *rg = &rng;
    const int W = KS_W, H = KS_H, X0 = KS_GX0, X1 = KS_GX1, Y0 = KS_GY0, Y1 = KS_GY1, mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE;
    nb_gen_reset();
    // VARIATION: lit or not, the basin, the pickers' house
    int lit = L->lit >= 0 ? !!L->lit : nb_pick(rg, 2), bw = 10 + nb_pick(rg, 5), bh = 8 + nb_pick(rg, 3), house = nb_pick(rg, 2);
    int glass = lit ? NKP_MAT_SCREENED : NK_MAT_GLASS;
    ks_lit = lit; ks_gutters = 0; ks_lamps = 0; ks_house = house; ks_basin = bw * bh;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) pf_at(p, x, y, 0)->floorMat = NK_MAT_SAND;
    int u = ++p->nunit; p->unitShop[u] = SHOP_GROWER + 1;
    // ---- the road, the truck yard ----
    for (int y = H - 4; y < H; y++) for (int x = 0; x < W; x++) pf_floor(p, x, y, 0, mC, 0);
    for (int y = 54; y < H - 4; y++) for (int x = 2; x <= 22; x++) pf_floor(p, x, y, 0, mC, 0);
    // ---- the glasshouse: glass walls, glass roof ----
    int gh = pf_room(p, RK_GLASSHOUSE, u, 0);
    for (int x = X0; x <= X1; x++) { pf_set(p, x, Y0, 0, NK_CELL_WINDOW, glass); pf_set(p, x, Y1, 0, NK_CELL_WINDOW, glass); }
    for (int y = Y0; y <= Y1; y++) { pf_set(p, X1, y, 0, NK_CELL_WINDOW, glass); pf_set(p, X0, y, 0, y <= 42 ? NK_CELL_WALL : NK_CELL_WINDOW, y <= 42 ? mB : glass); }
    for (int y = Y0; y <= Y1; y++) for (int x = X0; x <= X1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = glass; }
    for (int y = Y0 + 1; y < Y1; y++) for (int x = X0 + 1; x < X1; x++) pf_at(p, x, y, 0)->room = gh;
    for (int y = 32; y <= 34; y++) for (int x = X0 + 1; x < X1; x++) pf_floor(p, x, y, 0, mC, gh);   // the middle path
    // the crop: gutters on the odd columns, pipe rails between them; a headland round the edges
    for (int x = X0 + 2; x <= X1 - 2; x++) {
        int rail = (x - X0) % 2 == 1;
        for (int y = Y0 + 2; y <= Y1 - 2; y++) { if (y >= 31 && y <= 35) continue;
            if (rail) pf_floor(p, x, y, 0, NKP_MAT_PIPERAIL, gh);
            else { pf_thing(p, NB_FURN, NKP_FURN_GUTTER, x, y, 0); ks_gutters++; } }
        if (rail) { pf_floor(p, x, 31, 0, NKP_MAT_PIPERAIL, gh); pf_floor(p, x, 35, 0, NKP_MAT_PIPERAIL, gh); }
    }
    if (lit) for (int x = X0 + 3; x <= X1 - 3; x += 2) for (int y = Y0 + 3; y <= Y1 - 3; y += 4) if (y < 31 || y > 35) { pf_thing(p, NB_FURN, NKP_FURN_GROW_LAMP, x, y, 0); ks_lamps++; }
    // ---- the heating: the header along both edges of the middle path, to the boiler house ----
    for (int x = X0 + 1; x < X1; x++) { pf_thing(p, NB_FURN, NKP_FURN_HEAT_PIPE, x, 32, 0); pf_thing(p, NB_FURN, NKP_FURN_HEAT_PIPE, x, 34, 0); }
    pf_thing(p, NB_FURN, NKP_FURN_HEAT_PIPE, X1 - 1, 33, 0);
    { int bo = pf_room(p, RK_BOILER, u, 0);
      gal_hwall(p, 98, 109, 27, 0, mB); gal_hwall(p, 98, 109, 39, 0, mB); gal_vwall(p, 98, 27, 39, 0, mB); gal_vwall(p, 109, 27, 39, 0, mB);
      for (int y = 28; y <= 38; y++) for (int x = 99; x <= 108; x++) pf_floor(p, x, y, 0, mC, bo);
      pf_door(p, 103, 39, 0, u, 0);
      pf_thing(p, NB_FURN, NKP_FURN_HEAT_PIPE, X1, 33, 0); pf_thing(p, NB_FURN, NKP_FURN_HEAT_PIPE, 98, 33, 0);
      for (int x = 99; x <= 101; x++) pf_thing(p, NB_FURN, NKP_FURN_HEAT_PIPE, x, 33, 0);
      for (int y = 32; y <= 34; y++) for (int x = 102; x <= 104; x++) pf_thing(p, NB_FURN, NKP_FURN_BOILER, x, y, 0);
      for (int y = 41; y <= 43; y++) for (int x = 102; x <= 104; x++) pf_thing(p, NB_FURN, NKP_FURN_BUFFER_TANK, x, y, 0);
      for (int y = 27; y <= 39; y++) for (int x = 98; x <= 109; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_IRON; } }
    // ---- the rainwater basin ----
    for (int y = 46; y < 46 + bh; y++) for (int x = 100; x < 100 + bw; x++) { NbCell *c = pf_at(p, x, y, 0); c->cell = NK_CELL_AIR; c->flags &= ~NB_FLOOR; c->room = 0; c->water = 7; }
    // ---- the grower's block: office, canteen, toilets, changing, the hygiene room ----
    { int of = pf_room(p, RK_OFFICE, u, 0), ca = pf_room(p, RK_STAFF, u, 0), cor = pf_room(p, RK_HALL, u, 0), wc = pf_room(p, RK_TOILETS, u, 0), ch = pf_room(p, RK_CHANGING, u, 0), hy = pf_room(p, RK_HYGIENE, u, 0);
      gal_hwall(p, 2, X0, 4, 0, mB); gal_hwall(p, 2, X0, 12, 0, mB); gal_hwall(p, 2, X0, 15, 0, mB); gal_hwall(p, 2, X0, 24, 0, mB);
      gal_vwall(p, 2, 4, 24, 0, mB); gal_vwall(p, 9, 4, 12, 0, mB); gal_vwall(p, 7, 15, 24, 0, mB); gal_vwall(p, 16, 15, 24, 0, mB);
      for (int y = 5; y <= 11; y++) { for (int x = 3; x <= 8; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, of); for (int x = 10; x <= 22; x++) pf_floor(p, x, y, 0, mC, ca); }
      for (int y = 13; y <= 14; y++) for (int x = 3; x <= 22; x++) pf_floor(p, x, y, 0, mC, cor);
      for (int y = 16; y <= 23; y++) { for (int x = 3; x <= 6; x++) pf_floor(p, x, y, 0, mC, wc); for (int x = 8; x <= 15; x++) pf_floor(p, x, y, 0, mC, ch); for (int x = 17; x <= 22; x++) pf_floor(p, x, y, 0, mC, hy); }
      pf_door(p, 2, 13, 0, u, 0);                                                   // the front door
      pf_door(p, 5, 12, 0, 0, 0); pf_door(p, 15, 12, 0, 0, 0); pf_door(p, 5, 15, 0, 0, 0); pf_door(p, 11, 15, 0, 0, 0);
      pf_door(p, 16, 20, 0, 0, 0); pf_door(p, X0, 20, 0, 0, 0);                     // changing, the wash, the glass
      gal_window(p, 2, 8, 0); gal_window(p, 6, 4, 0); gal_window(p, 16, 4, 0);
      pf_thing(p, NB_FURN, NKP_FURN_DESK, 3, 5, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 4, 5, 0);
      pf_thing(p, NB_FURN, NK_FURN_TAP, 22, 5, 0); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, 22, 6, 0);
      row_table(p, rg, ca, 0, 10, 6, 21, 11, 12);
      pf_thing(p, NB_FURN, NK_FURN_TOILET, 3, 16, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, 3, 19, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, 6, 23, 0);
      for (int y = 16; y <= 23; y++) pf_thing(p, NB_FURN, NKP_FURN_LOCKER, 8, y, 0);
      pf_thing(p, NB_FURN, NKP_FURN_SINK, 22, 16, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, 22, 23, 0);   // the hand wash (the boot bath at the door)
      for (int y = 4; y <= 24; y++) for (int x = 2; x <= X0; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_IRON; } }
    // ---- the packing hall (the trolleys' door: no person uses it), the cold store, the dock ----
    { int pk = pf_room(p, RK_PACKING, u, 0), cs = pf_room(p, RK_COLD, u, 0);
      gal_hwall(p, 2, X0, 25, 0, mB); gal_hwall(p, 2, X0, 42, 0, mB); gal_hwall(p, 2, 13, 53, 0, mB); gal_vwall(p, 2, 25, 53, 0, mB); gal_vwall(p, 13, 42, 53, 0, mB);
      for (int y = 26; y <= 41; y++) for (int x = 3; x <= 22; x++) pf_floor(p, x, y, 0, mC, pk);
      for (int y = 43; y <= 52; y++) for (int x = 3; x <= 12; x++) pf_floor(p, x, y, 0, mC, cs);
      for (int y = 32; y <= 33; y++) pf_door(p, X0, y, 0, NB_BLDKEY + 9, 0);       // the trolleys in from the middle path
      pf_door(p, 2, 37, 0, u, 0);                                                    // the packers' door
      for (int x = 7; x <= 8; x++) { pf_door(p, x, 42, 0, 0, 0); pf_door(p, x, 53, 0, u, 0); }   // to the cold store; the dock
      for (int x = 5; x <= 16; x++) pf_thing(p, NB_FURN, NKP_FURN_BELT, x, 29, 0);
      for (int x = 5; x <= 16; x += 3) pf_thing(p, NB_FURN, NKP_FURN_CUTTING_TABLE, x, 39, 0);
      for (int y = 45; y <= 51; y += 2) { pf_thing(p, NB_FURN, NKP_FURN_CRATE, 3, y, 0); pf_thing(p, NB_FURN, NKP_FURN_CRATE, 12, y, 0); }
      for (int y = 25; y <= 53; y++) for (int x = 2; x <= X0; x++) { NbCell *c = pf_at(p, x, y, 1); if (y <= 42 || x <= 13) { c->flags |= NB_FLOOR; c->floorMat = NK_MAT_IRON; } } }
    // ---- the pickers' house: eight seasonal workers ----
    if (house) { int hu = ++p->nunit; p->unitPeople[hu] = 8;
      int liv = pf_room(p, RK_LIVING, hu, 0), kit = pf_room(p, RK_KITCHEN, hu, 0), hall = pf_room(p, RK_HALL, hu, 0), bath = pf_room(p, RK_BATH, hu, 0);
      const int hx0 = 30, hx1 = 60, hy0 = 68, hy1 = 84;
      gal_hwall(p, hx0, hx1, hy0, 0, mB); gal_hwall(p, hx0, hx1, hy1, 0, mB); gal_vwall(p, hx0, hy0, hy1, 0, mB); gal_vwall(p, hx1, hy0, hy1, 0, mB);
      gal_hwall(p, hx0, hx1, 75, 0, mB); gal_hwall(p, hx0, hx1, 78, 0, mB); gal_vwall(p, 45, hy0, 75, 0, mB);
      for (int y = 69; y <= 74; y++) { for (int x = 31; x <= 44; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, liv); for (int x = 46; x <= 59; x++) pf_floor(p, x, y, 0, mC, kit); }
      for (int y = 76; y <= 77; y++) for (int x = 31; x <= 59; x++) pf_floor(p, x, y, 0, mC, hall);
      static const int bx[5] = { 31, 37, 43, 49, 55 };
      for (int i = 0; i < 5; i++) { if (i) gal_vwall(p, bx[i] - 1, 78, hy1, 0, mB);
          int r = i ? pf_room(p, RK_BEDROOM, hu, 0) : bath;
          for (int y = 79; y <= 83; y++) for (int x = bx[i]; x <= bx[i] + 4; x++) pf_floor(p, x, y, 0, i ? NK_MAT_OAK : mC, r);
          pf_door(p, bx[i] + 2, 78, 0, 0, 0);
          if (i) { row_bedroom(p, rg, r, 0, bx[i], 79, bx[i] + 4, 83, 0, 2, 0); gal_window(p, bx[i] + 2, hy1, 0); } }
      row_bath(p, rg, bath, 0, 31, 79, 35, 83);
      pf_door(p, 35, 75, 0, 0, 0); pf_door(p, 52, 75, 0, 0, 0); pf_door(p, hx0, 76, 0, hu, 0);
      row_kitchen(p, rg, kit, 0, 46, 69, 59, 74); row_table(p, rg, liv, 0, 31, 69, 37, 74, 4); row_table(p, rg, liv, 0, 38, 69, 44, 74, 4);   // two tables, eight seats
      for (int x = 34; x <= 56; x += 6) gal_window(p, x, hy0, 0);
      for (int y = hy0; y <= hy1; y++) for (int x = hx0; x <= hx1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_SLATE; } }
    p->entX = 10; p->entY = H - 5;
    NB_GEN("%s, %d m of gutter, a basin of %d m2%s", lit ? "lit, the screens drawn" : "unlit (summer)", ks_gutters, ks_basin, house ? ", a house for eight pickers" : ", the pickers live in town");
    pf_finish(p);
}

// ---------- GLASSHOUSE norms (unitShop SHOP_GROWER) ----------
//   GLASS    every gutter is under glass
//   TROLLEY  every gutter has a pipe rail beside it that runs out onto the middle path, and the picking trolley
//            (2 x 2) gets from the middle path into the packing hall
//   HEAT     every pipe rail is joined to a boiler by the heating pipes
//   SCREENS  a lit glasshouse has its screens drawn over all its glass, roof and walls, at night (the Dutch rule
//            for lit glasshouses: the light stays in)
//   BASIN    a rainwater basin of 500 m3 a hectare of glass (our rule, after what the Westland asks of its
//            growers; navkit's water is one level deep, so the basin is counted 3 m deep)
//   DOCK     the packing hall reaches the cold store (a pallet, 2 x 2), and the auction's truck (3 x 3) gets from the
//            road to the cold store's dock
//   HYGIENE  nobody gets from outside into the glass without passing the hygiene room
enum { KS_GLASS, KS_TROLLEY, KS_HEAT, KS_SCREENS, KS_BASIN, KS_DOCK, KS_HYGIENE, KS_COUNT };
static const char *ks_name(int c) { static const char *n[] = { "glass", "trolley", "heat", "screens", "basin", "dock", "hygiene" }; return n[c]; }
typedef struct { int growers, gutters, lamps, glassM2, basinM3, can[KS_COUNT], need[KS_COUNT]; } NbKassenScore;
static NbKassenScore nb_kassen(const Prefab *p) {
    NbKassenScore s = { 0 };
    char m[112];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_GROWER + 1) u = k;
    if (!u) return s;
    s.growers = 1; for (int c = 0; c < KS_COUNT; c++) s.need[c] = 1;
    #define KIND(X, Y) (p->c[0][Y][X].room ? p->room[p->c[0][Y][X].room].kind : 0)
    #define RAIL(X, Y) ((p->c[0][Y][X].flags & NB_FLOOR) && p->c[0][Y][X].floorMat == NKP_MAT_PIPERAIL)
    #define MIDDLE(X, Y) (KIND(X, Y) == RK_GLASSHOUSE && (p->c[0][Y][X].flags & NB_FLOOR) && p->c[0][Y][X].floorMat == NKP_MAT_CONCRETE)
    static uint8_t pipe[NB_H][NB_W], boiler[NB_H][NB_W];
    memset(pipe, 0, sizeof pipe); memset(boiler, 0, sizeof boiler);
    int notGlass = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->kind != NB_FURN || t->z) continue;
        if (t->type == NKP_FURN_HEAT_PIPE) pipe[t->y][t->x] = 1;
        if (t->type == NKP_FURN_BOILER) boiler[t->y][t->x] = 1;
        if (t->type == NKP_FURN_GROW_LAMP) s.lamps++;
        if (t->type == NKP_FURN_GUTTER) { s.gutters++;
            const NbCell *r = &p->c[1][t->y][t->x];
            if (KIND(t->x, t->y) != RK_GLASSHOUSE || p->d < 2 || !(r->flags & NB_FLOOR) || (r->floorMat != NK_MAT_GLASS && r->floorMat != NKP_MAT_SCREENED)) notGlass++; } }
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (KIND(x, y) == RK_GLASSHOUSE) s.glassM2++;
    s.can[KS_GLASS] = s.gutters && !notGlass;
    if (!s.gutters) nb_note(NF_NORM, "no crop");
    if (notGlass) { snprintf(m, sizeof m, "%d m of gutter not under glass", notGlass); nb_note(NF_NORM, m); }
    // TROLLEY: rails that reach the middle path; every gutter beside one; the trolley into the packing hall
    { static uint8_t out[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, t = 0;
      memset(out, 0, sizeof out);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (RAIL(x, y)) for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
          if (pf_in(p, nx, ny, 0) && MIDDLE(nx, ny) && !out[y][x]) { out[y][x] = 1; qx[t] = x; qy[t++] = y; } }
      while (h < t) { int x = qx[h], y = qy[h++]; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
          if (pf_in(p, nx, ny, 0) && !out[ny][nx] && RAIL(nx, ny) && dx[d] == 0) { out[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } } }   // (a trolley runs along its rail, not across)
      int stranded = 0;
      for (int i = 0; i < p->nthing; i++) { const NbThing *g = &p->thing[i]; if (g->kind != NB_FURN || g->type != NKP_FURN_GUTTER || g->z) continue;
          int ok = 0; for (int d = 0; d < 2; d++) { int nx = g->x + dx[d]; if (pf_in(p, nx, g->y, 0) && out[g->y][nx]) ok = 1; }
          if (!ok) stranded++; }
      static uint8_t from[NB_H][NB_W], to[NB_H][NB_W];
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { from[y][x] = MIDDLE(x, y); to[y][x] = KIND(x, y) == RK_PACKING; }
      int pack = nb_box_reach(p, 2, from, 1, to, 0);
      s.can[KS_TROLLEY] = !stranded && pack;
      if (stranded) { snprintf(m, sizeof m, "%d m of gutter no trolley rail serves", stranded); nb_note(NF_NORM, m); }
      if (!pack) nb_note(NF_NORM, "the trolleys can't get from the middle path to the packing hall"); }
    // HEAT: pipes and rails, from the boilers
    { static uint8_t warm[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, t = 0;
      memset(warm, 0, sizeof warm);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (boiler[y][x]) { warm[y][x] = 1; qx[t] = x; qy[t++] = y; }
      while (h < t) { int x = qx[h], y = qy[h++]; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
          if (pf_in(p, nx, ny, 0) && !warm[ny][nx] && (pipe[ny][nx] || RAIL(nx, ny) || boiler[ny][nx])) { warm[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } } }
      int cold = 0; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (RAIL(x, y) && !warm[y][x]) cold++;
      s.can[KS_HEAT] = t > 0 && !cold;
      if (!t) nb_note(NF_NORM, "no boiler");
      else if (cold) { snprintf(m, sizeof m, "%d m of pipe rail not joined to the boiler", cold); nb_note(NF_NORM, m); } }
    // SCREENS
    { s.need[KS_SCREENS] = s.lamps > 0;
      int open = 0;
      if (s.lamps) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
          int inGlass = KIND(x, y) == RK_GLASSHOUSE, edge = 0;
          if (!inGlass && p->c[0][y][x].cell == NK_CELL_WINDOW) for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && KIND(nx, ny) == RK_GLASSHOUSE) edge = 1; }
          if (edge && p->c[0][y][x].wallMat != NKP_MAT_SCREENED) open++;
          if (inGlass && p->d > 1) { const NbCell *r = &p->c[1][y][x]; if ((r->flags & NB_FLOOR) && r->floorMat == NK_MAT_GLASS) open++; } }
      s.can[KS_SCREENS] = s.lamps && !open;
      if (s.lamps && open) { snprintf(m, sizeof m, "%d m2 of glass with the screen open: the light gets out", open); nb_note(NF_NORM, m); } }
    // BASIN
    { int wet = 0; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (!p->c[0][y][x].room && p->c[0][y][x].water >= NB_WATER_BLOCKS) wet++;
      s.basinM3 = wet * 3;
      s.can[KS_BASIN] = s.basinM3 * 10000 >= 500 * s.glassM2;
      if (!s.can[KS_BASIN]) { snprintf(m, sizeof m, "a basin of %d m3, not 500 a hectare (%d)", s.basinM3, 500 * s.glassM2 / 10000); nb_note(NF_NORM, m); } }
    // DOCK
    { static uint8_t from[NB_H][NB_W], to[NB_H][NB_W];
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { from[y][x] = KIND(x, y) == RK_PACKING; to[y][x] = KIND(x, y) == RK_COLD; }
      int pallet = nb_box_reach(p, 2, from, 1, to, 0);
      memset(to, 0, sizeof to);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR) continue;
          int cold = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && KIND(nx, ny) == RK_COLD) cold = 1; }
          if (cold) for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && !p->c[0][ny][nx].room && pf_walkable(p, nx, ny, 0)) to[ny][nx] = 1; } }
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) from[y][x] = y >= p->h - 4 && !p->c[0][y][x].room;
      int truck = nb_box_reach(p, 3, from, 1, to, 0);
      s.can[KS_DOCK] = pallet && truck;
      if (!pallet) nb_note(NF_NORM, "the packing hall doesn't reach the cold store");
      if (!truck) nb_note(NF_NORM, "the auction's truck can't get to the cold store's dock"); }
    // HYGIENE
    { memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (KIND(x, y) == RK_HYGIENE) nb_avoid[0][y][x] = 1;
      memset(nb_seed, 0, sizeof nb_seed[0] * p->d);
      for (int x = 0; x < p->w; x++) nb_seed[0][p->h - 1][x] = 1;
      nb_walk(p, u, WALK_SEEDED);
      int in = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_GLASSHOUSE && p->room[r].cells && of_room_reached(p, r)) in = 1;
      s.can[KS_HYGIENE] = !in; if (in) nb_note(NF_NORM, "a way into the glass that skips the hygiene room"); }
    #undef KIND
    #undef RAIL
    #undef MIDDLE
    return s;
}
#endif
