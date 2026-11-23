// nkbuild/polder.h — a POLDER: land below the water, kept dry. NOT shelf. The land cart's second kind (nk-land).
// Checks: nb_polder (below), access.h.
//
// North to south: the BOEZEM (the storage canal, water high, 7/7) | the DIKE (earth, its crown a path, the
// POLDERMOLEN on it, a windmill kept turning by volunteers) with the GEMAAL (the pumping station) built into it |
// the polder: long STRIPS (pasture or arable) between SLOTEN (ditches, 5/7) running into the TOCHT (the main
// drain, 4 m) that runs to the gemaal; a farm track each side of the tocht, the ditches passing under it in
// CULVERTS (a proposed thing: navkit can't put water under a path) | the ditch along the road | the polder road.
// The pump lifts the polder's water over the dike into the boezem: every ditch must reach it, and the dike must
// keep the two waters apart. Two farmers hold the strips west and east of the tocht, the water board (the
// waterschap) the gemaal, the tocht's banks and the mill; all three hold the key of the tracks' gates.
#ifndef NKBUILD_POLDER_H
#define NKBUILD_POLDER_H
#include <stdio.h>
#include "park.h"
#include "norms.h"
#include "stolp.h"   // nb_farmable: navkit's IsFarmableSoil

typedef struct { int strips; uint32_t seed; } PolderLot;
static int pd_tc, pd_mx, pd_my, pd_strips, pd_arable, pd_willows, pd_summer;   // (for tests)
enum { PD_W = 120, PD_H = 92, PD_Y0 = 15 };   // (rows 13-14: the kwelsloot at the dike's foot)

static void pd_water(Prefab *p, int x0, int y0, int x1, int y1, int lvl) {
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { if (!pf_in(p, x, y, 0)) continue; NbCell *c = pf_at(p, x, y, 0);
        c->cell = NK_CELL_AIR; c->flags &= ~NB_FLOOR; c->room = 0; c->water = lvl; c->farm = 0; }
}
static void polder_build(Prefab *p, const PolderLot *L) {
    NbRng rng = { L->seed * 2654435761u + 223 }; NbRng *rg = &rng;
    const int W = PD_W, H = PD_H, Y0 = PD_Y0, mD = NK_MAT_DIRT, mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE;
    nb_gen_reset();
    // VARIATION: the soil (clay or peat), the season (the herd out or in), which strips are arable and what
    // they grow, the strips' width (so how many), the mill's place along the dike
    int peat = nb_pick(rg, 2), summer = nb_pick(rg, 2);
    int ns = L->strips < 4 ? 4 : L->strips > 6 ? 6 : L->strips, sh = (PD_H - 7 - PD_Y0 + 2) / ns - 2;   // strip depth: 4 strips of 16 .. 6 of 10 (a sloot of 2 between)
    int soil = peat ? NK_MAT_PEAT : NK_MAT_CLAY;
    pf_clear(p, W, H, 5);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) pf_at(p, x, y, 0)->floorMat = soil;
    int fA = ++p->nunit, fB = ++p->nunit, ws = ++p->nunit, g = 1;   // the two farmers, the water board
    p->unitGroup[fA] = p->unitGroup[fB] = p->unitGroup[ws] = g;
    int tc = W / 2 - 2, yR = H - 7;   // the tocht x tc..tc+3; the road ditch at yR..yR+1, the road below
    pd_tc = tc; pd_summer = summer;
    // ---- the boezem, the dike ----
    pd_water(p, 0, 0, W - 1, 6, 7);
    for (int y = 7; y <= 12; y++) for (int x = 0; x < W; x++) pf_wall(p, x, y, 0, mD);   // the dike: earth; its crown (z 1) walkable on it
    // ---- the polder road, its ditch, the edges ----
    for (int y = yR + 2; y <= yR + 5; y++) for (int x = 0; x < W; x++) pf_floor(p, x, y, 0, mC, 0);
    pd_water(p, 1, yR, W - 2, yR + 1, 5);
    pd_water(p, 1, Y0, 2, yR + 1, 5); pd_water(p, W - 3, Y0, W - 2, yR + 1, 5);
    // ---- the kwelsloot at the dike's foot (the seepage under the dike), the tocht, its banks, the tracks ----
    pd_water(p, 1, 13, W - 2, 14, 5);
    pd_water(p, tc, 13, tc + 3, yR - 1, 5);
    int trW = pf_room(p, RK_PATH, 0, 0), trE = pf_room(p, RK_PATH, 0, 0); p->room[trW].grp = p->room[trE].grp = g;
    for (int y = 13; y < yR; y++) { for (int x = tc - 4; x <= tc - 2; x++) { pf_at(p, x, y, 0)->water = 0; pf_floor(p, x, y, 0, NK_MAT_GRAVEL, trW); } for (int x = tc + 5; x <= tc + 7; x++) { pf_at(p, x, y, 0)->water = 0; pf_floor(p, x, y, 0, NK_MAT_GRAVEL, trE); } }
    for (int y = 13; y <= 14; y++) { for (int x = tc - 4; x <= tc - 2; x++) pf_thing(p, NB_FURN, NKP_FURN_CULVERT, x, y, 0); for (int x = tc + 5; x <= tc + 7; x++) pf_thing(p, NB_FURN, NKP_FURN_CULVERT, x, y, 0); }
    // the gates where the tracks meet the road: a dam over the road ditch, culverts under it, the gate
    for (int side = 0; side < 2; side++) { int x0 = side ? tc + 5 : tc - 4;
        for (int x = x0; x <= x0 + 2; x++) { NbCell *c = pf_at(p, x, yR, 0); c->water = 0; pf_floor(p, x, yR, 0, NK_MAT_GRAVEL, side ? trE : trW); pf_thing(p, NB_FURN, NKP_FURN_CULVERT, x, yR, 0);
            pf_at(p, x, yR + 1, 0)->water = 0; pf_door(p, x, yR + 1, 0, NB_BLDKEY + g, 0); } }
    // ---- the strips, the sloten between them, the culverts under the tracks ----
    int nstrip = 0, yS[8], arable = 0, cowsOut = summer;
    for (int y = Y0; y + sh <= yR && nstrip < 8; y += sh + 2) { yS[nstrip++] = y; }
    pd_strips = nstrip;
    int pastures[16], np = 0;
    for (int k = 0; k < nstrip; k++) {
        int y0 = yS[k], y1 = (k == nstrip - 1) ? yR - 1 : y0 + sh - 1;
        if (k < nstrip - 1) {   // the sloot below this strip, across both halves, through culverts under the tracks into the tocht
            int sy = y1 + 1;
            pd_water(p, 3, sy, tc - 5, sy + 1, 5); pd_water(p, tc + 8, sy, W - 4, sy + 1, 5);
            pd_water(p, tc - 1, sy, tc - 1, sy + 1, 5); pd_water(p, tc + 4, sy, tc + 4, sy + 1, 5);
            for (int yy = sy; yy <= sy + 1; yy++) for (int x = tc - 4; x <= tc - 2; x++) pf_thing(p, NB_FURN, NKP_FURN_CULVERT, x, yy, 0);
            for (int yy = sy; yy <= sy + 1; yy++) for (int x = tc + 5; x <= tc + 7; x++) pf_thing(p, NB_FURN, NKP_FURN_CULVERT, x, yy, 0);
        }
        for (int side = 0; side < 2; side++) {
            int x0 = side ? tc + 9 : 3, x1 = side ? W - 4 : tc - 6, fx = side ? tc + 8 : tc - 5, u = side ? fB : fA;
            int ar = nb_vary ? nb_rnd(rg, 3) == 0 : (k == 1 && !side);
            int r = pf_room(p, ar ? RK_ARABLE : RK_PASTURE, u, 0);
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 0); if (!c->water) c->room = r; }
            for (int y = y0; y <= y1; y++) pf_set(p, fx, y, 0, NKP_CELL_RAILING, NK_MAT_PINE);   // the strip's fence along the track
            int gy = (y0 + y1) / 2; pf_door(p, fx, gy, 0, u, 0);
            if (ar) { int cr = nb_rnd(rg, 3) + 1; arable++;
                for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (pf_at(p, x, y, 0)->room == r) pf_at(p, x, y, 0)->farm = NB_TILLED | cr; }
            else { pf_thing(p, NB_FURN, NKP_FURN_TROUGH, side ? x0 + 1 : x1 - 1, y0 + 1, 0); pastures[np++] = r; }
        }
    }
    pd_arable = arable;
    // ---- the gemaal in the dike: its intake on the tocht, its outlet on the boezem ----
    int ga = tc - 2, gb = tc + 5;
    for (int y = 7; y <= 12; y++) for (int x = ga; x <= gb; x++) { NbCell *c = pf_at(p, x, y, 0); c->cell = NK_CELL_AIR; c->wallMat = 0; }
    gal_hwall(p, ga, gb, 7, 0, mB); gal_hwall(p, ga, gb, 12, 0, mB); gal_vwall(p, ga, 7, 12, 0, mB); gal_vwall(p, gb, 7, 12, 0, mB);
    int gm = pf_room(p, RK_PUMPHOUSE, ws, 0);
    for (int y = 8; y <= 11; y++) for (int x = ga + 1; x <= gb - 1; x++) pf_floor(p, x, y, 0, mC, gm);
    pf_thing(p, NB_FURN, NKP_FURN_PUMP, tc + 1, 9, 0); pf_thing(p, NB_FURN, NKP_FURN_PUMP, tc + 2, 9, 0);
    pf_thing(p, NB_FURN, NKP_FURN_DESK, gb - 1, 8, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, gb - 1, 9, 0);   // the keeper's log
    pf_door(p, tc - 1, 12, 0, ws, 0);                                      // the keeper's door, onto the tocht's bank
    for (int y = 13; y <= 14; y++) { NbCell *c = pf_at(p, tc - 1, y, 0); c->water = 0; pf_floor(p, tc - 1, y, 0, NK_MAT_GRAVEL, trW); pf_thing(p, NB_FURN, NKP_FURN_CULVERT, tc - 1, y, 0); }   // the bank in front of it, over the kwelsloot
    for (int y = 7; y <= 12; y++) for (int x = ga; x <= gb; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mC; }   // the dike's crown runs over its roof
    for (int y = 14; y <= Y0; y++) { NbCell *c = pf_at(p, tc + 4, y, 0); c->water = 0; pf_floor(p, tc + 4, y, 0, NK_MAT_GRAVEL, trE); if (y == 14) pf_thing(p, NB_FURN, NKP_FURN_CULVERT, tc + 4, y, 0); }
    pf_set(p, tc + 4, 13, 0, NK_CELL_RAMP_N, mD); pf_at(p, tc + 4, 13, 0)->water = 0; pf_thing(p, NB_FURN, NKP_FURN_CULVERT, tc + 4, 13, 0);   // up onto the dike, from the east bank
    // ---- the poldermolen on the dike: three floors, ladders, the cap; the wind kept free round it ----
    int mx = W - 26 + (nb_vary ? nb_rnd(rg, 14) : 0), my = 7;   // its 6 x 6 base on the crown
    pd_mx = mx + 3; pd_my = my + 3;
    for (int z = 1; z <= 3; z++) {
        int mr = pf_room(p, RK_MILL, ws, z);
        for (int y = my; y <= my + 5; y++) for (int x = mx; x <= mx + 5; x++) {
            int corner = (x == mx || x == mx + 5) && (y == my || y == my + 5);
            if (corner) continue;
            int edge = x == mx || x == mx + 5 || y == my || y == my + 5 || (x == mx + 1 && (y == my || y == my + 5)) || (y == my + 1 && (x == mx || x == mx + 5));
            if (edge) pf_wall(p, x, y, z, NK_MAT_OAK); else pf_floor(p, x, y, z, NK_MAT_OAK, mr);
        }
        for (int x = mx; x <= mx + 5; x++) for (int y = my; y <= my + 5; y++) if (((x == mx + 1 || x == mx + 4) && (y == my || y == my + 5)) || ((y == my + 1 || y == my + 4) && (x == mx || x == mx + 5))) pf_wall(p, x, y, z, NK_MAT_OAK);
    }
    pf_set(p, mx + 2, my + 2, 1, NK_CELL_LADDER_UP, NK_MAT_OAK); pf_set(p, mx + 2, my + 2, 2, NK_CELL_LADDER_BOTH, NK_MAT_OAK); pf_set(p, mx + 2, my + 2, 3, NK_CELL_LADDER_DOWN, NK_MAT_OAK);
    for (int y = my; y <= my + 5; y++) for (int x = mx; x <= mx + 5; x++) { NbCell *c = pf_at(p, x, y, 4); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_OAK; }   // the cap
    pf_door(p, mx, my + 2, 1, ws, 0);                                      // the door, sideways onto the crown
    pf_thing(p, NB_FURN, NKP_FURN_SHELF, mx + 3, my + 2, 1); pf_thing(p, NB_FURN, NK_FURN_CHAIR, mx + 3, my + 3, 2);
    // ---- knotwilgen (pollard willows) along the road ditch: never in the mill's wind ----
    pd_willows = 0;
    for (int x = 6; x < W - 6; x += 9) { int y = yR - 2;
        if (abs(x - (tc + 1)) < 10) continue;
        int dxm = x - pd_mx, dym = y - pd_my; if (dxm * dxm + dym * dym <= 18 * 18) continue;   // the molenbiotoop (and a margin)
        NbCell *c = pf_at(p, x, y, 0); if (c->water || pf_thing_at(p, x, y, 0) >= 0) continue;
        pk_tree(p, x, y); pd_willows++; }
    // ---- the herd ----
    int cows = 2 * np;
    for (int k = 0; k < cows && cowsOut; k++) { int r = pastures[k % np], placed = 0;
        for (int t = 0; t < 400 && !placed; t++) { int x = 3 + nb_rnd(rg, W - 6), y = Y0 + nb_rnd(rg, yR - Y0);
            if (pf_at(p, x, y, 0)->room == r && pf_thing_at(p, x, y, 0) < 0 && pf_walkable(p, x, y, 0) && pf_at(p, x, y, 1)->cell == NK_CELL_AIR) { pf_thing(p, NB_ANIMAL, NK_ANIMAL_GRAZER, x, y, 0); placed = 1; } } }
    p->entX = tc - 3; p->entY = yR + 2;
    NB_GEN("a %s polder, %s; %d strips of %d m, %d arable; the mill %d m along the dike, %d willows", peat ? "peat" : "clay", summer ? "summer" : "winter", nstrip, sh, arable, mx, pd_willows);
    pf_finish(p);
}

// ---------- POLDER norms (a polder: a PUMPING STATION) ----------
//   DIKE     the polder's water and the boezem's never meet (the dike holds; only the pump lifts one into the other)
//   DRAIN    every ditch, sloot and tocht in the polder is one water that reaches the gemaal's intake (through the
//            culverts under the tracks): no ditch drains nowhere
//   OUTLET   the gemaal lets out into the boezem
//   DRAINED  no field more than 10 m from a ditch (our rule: a strip is 20-30 m between two sloten)
//   FIELDS   every arable cell farmable by navkit's rule, tilled and sown
//   REACH    each farmer gets from the road to every strip of his; the keeper to the pump
//   WIND     the molenbiotoop: no tree, hedge or other building within 15 m of the mill (our scale; the Dutch rule
//            runs out to 400 m, with a height that rises with the distance)
enum { PD_DIKE, PD_DRAIN, PD_OUTLET, PD_DRAINED, PD_FIELDS, PD_REACH, PD_WIND, PD_COUNT };
static const char *pdn_name(int c) { static const char *n[] = { "dike", "drain", "outlet", "drained", "fields", "reach", "wind" }; return n[c]; }
typedef struct { int polders, components, far, can[PD_COUNT], need[PD_COUNT]; } NbPolderScore;
static int pd_wet(const Prefab *p, int x, int y) {   // water may stand or pass here (a culvert passes it under the path)
    const NbCell *c = &p->c[0][y][x];
    if (c->water && (c->cell == NK_CELL_AIR || c->cell == NK_CELL_DOOR)) return 1;
    int t = pf_thing_at(p, x, y, 0); return t >= 0 && p->thing[t].type == NKP_FURN_CULVERT;
}
static NbPolderScore nb_polder(const Prefab *p) {
    NbPolderScore s = { 0 };
    char m[96];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int gm = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_PUMPHOUSE && p->room[r].cells) gm = r;
    if (!gm) return s;
    s.polders = 1; for (int c = 0; c < PD_COUNT; c++) s.need[c] = 1;
    // the waters: components of wet cells; for each, does it hold boezem water (7) or polder water (< 7), does it touch the gemaal's walls
    static int16_t comp[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H];
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) comp[y][x] = -1;
    int nc = 0, mixed = 0, strayed = 0, outlet = 0, intake = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        if (comp[y][x] >= 0 || !pd_wet(p, x, y)) continue;
        int h = 0, t = 0, high = 0, low = 0, gem = 0; comp[y][x] = nc; qx[t] = x; qy[t++] = y;
        while (h < t) { int cx = qx[h], cy = qy[h++]; const NbCell *c = &p->c[0][cy][cx];
            if (c->water >= 7) high = 1; else low = 1;
            for (int d = 0; d < 4; d++) { int nx = cx + dx[d], ny = cy + dy[d]; if (!pf_in(p, nx, ny, 0)) continue;
                if (p->c[0][ny][nx].cell == NK_CELL_WALL) for (int e = 0; e < 4; e++) { int ex = nx + dx[e], ey = ny + dy[e]; if (pf_in(p, ex, ey, 0) && p->c[0][ey][ex].room == gm) gem = 1; }
                if (comp[ny][nx] < 0 && pd_wet(p, nx, ny)) { comp[ny][nx] = nc; qx[t] = nx; qy[t++] = ny; } } }
        if (high && low) mixed = 1;
        if (high && gem) outlet = 1;
        if (!high && gem) intake = 1;
        if (!high && !gem) strayed++;
        nc++;
    }
    s.components = nc;
    s.can[PD_DIKE] = !mixed; if (mixed) nb_note(NF_NORM, "the polder's water runs into the boezem: the dike leaks");
    s.can[PD_DRAIN] = intake && !strayed; if (!s.can[PD_DRAIN]) { snprintf(m, sizeof m, intake ? "%d ditches that drain nowhere" : "no ditch reaches the gemaal", strayed); nb_note(NF_NORM, m); }
    s.can[PD_OUTLET] = outlet; if (!outlet) nb_note(NF_NORM, "the gemaal has no outlet on the boezem");
    // DRAINED: distance from every field cell to the polder's water
    { static int16_t dist[NB_H][NB_W]; int h = 0, t = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { dist[y][x] = -1; if (pd_wet(p, x, y) && p->c[0][y][x].water < 7) { dist[y][x] = 0; qx[t] = x; qy[t++] = y; } }
      while (h < t) { int x = qx[h], y = qy[h++]; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0) || dist[ny][nx] >= 0) continue; dist[ny][nx] = dist[y][x] + 1; qx[t] = nx; qy[t++] = ny; } }
      int far = 0; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r || (p->room[r].kind != RK_PASTURE && p->room[r].kind != RK_ARABLE)) continue; if (dist[y][x] < 0 || dist[y][x] > 10) far++; }
      s.far = far; s.can[PD_DRAINED] = !far; if (far) { snprintf(m, sizeof m, "%d m2 of field more than 10 m from a ditch", far); nb_note(NF_NORM, m); } }
    // FIELDS
    { int bad = 0; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r || p->room[r].kind != RK_ARABLE) continue;
          if (!nb_farmable(p, x, y) || !(p->c[0][y][x].farm & NB_TILLED) || !(p->c[0][y][x].farm & 0x7f)) bad++; }
      s.can[PD_FIELDS] = !bad; if (bad) { snprintf(m, sizeof m, "%d m2 of arable field navkit can't farm (or not sown)", bad); nb_note(NF_NORM, m); } }
    // REACH: each owner from the road (the edges) with his keys
    { int miss = 0, pump = 0; int ws = p->room[gm].unit;
      for (int u = 1; u <= p->nunit && u < 512; u++) {
          int any = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].cells) any = 1;
          if (!any) continue;
          memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_walk(p, u, WALK_ALL_EDGES);
          for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; if (p->room[r].unit == u && p->room[r].cells && (k == RK_PASTURE || k == RK_ARABLE) && !of_room_reached(p, r)) miss++; }
          if (u == ws) for (int i = 0; i < p->nthing; i++) if (p->thing[i].type == NKP_FURN_PUMP && nb_walk_reaches_thing(&p->thing[i])) pump = 1; }
      s.can[PD_REACH] = !miss && pump;
      if (miss) { snprintf(m, sizeof m, "%d strips their farmer can't reach", miss); nb_note(NF_NORM, m); }
      if (!pump) nb_note(NF_NORM, "the keeper can't get to the pump"); }
    // WIND: the molenbiotoop
    { int mill = 0, mx = 0, my = 0, n = 0;
      for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_MILL && p->room[r].cells) mill = 1;
      if (mill) for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && p->room[r].kind == RK_MILL) { mx += x; my += y; n++; } }
      s.need[PD_WIND] = mill;
      if (mill) { mx /= n; my /= n; int block = 0;
          for (int z = 0; z < p->d; z++) for (int y = my - 15; y <= my + 15; y++) for (int x = mx - 15; x <= mx + 15; x++) {
              if (!pf_in(p, x, y, z) || (x - mx) * (x - mx) + (y - my) * (y - my) > 225) continue;
              const NbCell *c = &p->c[z][y][x]; int k = c->cell;
              int tree = k == NK_CELL_TREE_TRUNK || k == NK_CELL_TREE_LEAVES || k == NK_CELL_TREE_BRANCH || k == NK_CELL_BUSH;
              int bld = z > 0 && (k == NK_CELL_WALL || k == NK_CELL_WINDOW) && !(abs(x - mx) <= 3 && abs(y - my) <= 3);   // (above the dike: anything built that isn't the mill)
              if (tree || bld) block++; }
          s.can[PD_WIND] = !block; if (block) nb_note(NF_NORM, "trees or a building in the mill's wind (the molenbiotoop)"); }
      else s.can[PD_WIND] = 0; }
    return s;
}
#endif
