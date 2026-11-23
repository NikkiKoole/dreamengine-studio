// nkbuild/public.h — PUBLIC SPACE: the small public things a city leaves between its buildings, the ones a
// rough sleeper reads as shelter and a robber as cover: a bus shelter, a plantsoen with its bosjes and
// hedges, a tunneltje under the railway dike, a parking lot with lock-up garages and the alley behind them,
// a parade of shops with recessed doorways (portiekjes). NOT shelf. Checks: nb_public (below: the Dutch
// police's rules for designing public space safely, after the Politiekeurmerk and "Veilig Ontwerp en
// Beheer"), dark.h (the night: where you can sleep, hide, who sees you), and the usual checks for the
// houses opposite.
//
// Three DESIGNS of the same street, from the same seed:
//   0 AS BUILT   (a 1970s street): an advertising panel for the bus shelter's back wall, bushes right up to
//                the paths and a hollow clump under a tree, a hedge round the parking, a narrow dogleg
//                tunnel with no light, deep doorway recesses, the garages' back alley open, two lamps
//   1 SAFE       the rules applied: glass all round, planting kept back from the paths, a see-through fence,
//                a wide straight lit tunnel, flush doorways, the alleys gated, lamps along every way
//   2 HOSTILE    safe, and then the measures against the people who sleep there: benches with armrests,
//                night grilles across the doorway recesses
// Plan, north to south: the row of houses (a street row, its fronts and living rooms facing the road: the
// eyes on the street) | the road | the pavement with the bus shelter | the plantsoen, the parking with the
// garages at its back, the shop parade | the railway dike (the tunneltje through it) | the path beyond.
#ifndef NKBUILD_PUBLIC_H
#define NKBUILD_PUBLIC_H
#include <stdio.h>
#include "park.h"
#include "norms.h"
#include "dark.h"

typedef struct { int mode; uint32_t seed; } PubLot;
static int pu_mode, pu_W, pu_Y0, pu_Z0, pu_Z1, pu_D0, pu_D1, pu_P1, pu_Q1, pu_s0, pu_tx, pu_tw, pu_px;   // the zones (the cart's table, the tests)
static Prefab pu_row;
static const char *pu_mode_name(int m) { return m == 0 ? "as built" : m == 1 ? "safe design" : "hostile"; }

static void pu_lamp(Prefab *p, int x, int y) { for (int k = 0; k < 3; k++, x++) if (pf_in(p, x, y, 0) && pf_thing_at(p, x, y, 0) < 0 && p->c[0][y][x].cell == NK_CELL_AIR) { pf_thing(p, NB_FURN, NKP_FURN_LAMP, x, y, 0); return; } }   // (a step along if the spot is taken)
// light every way: the lamps' reach (as dark.h reckons it); a lamp more wherever a way is still dark
static void pu_light_fill(Prefab *p) {
    static uint8_t lit[NB_H][NB_W];
    for (int round = 0; round < 40; round++) {
        memset(lit, 0, sizeof lit);
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->type != NKP_FURN_LAMP || t->z) continue;
            for (int ty = t->y - 5; ty <= t->y + 5; ty++) for (int tx = t->x - 5; tx <= t->x + 5; tx++) {
                if (!pf_in(p, tx, ty, 0) || (tx - t->x) * (tx - t->x) + (ty - t->y) * (ty - t->y) > 25) continue;
                int n = abs(tx - t->x) > abs(ty - t->y) ? abs(tx - t->x) : abs(ty - t->y), clear = 1;
                for (int k = 1; k < n && clear; k++) { int x = t->x + (tx - t->x) * k / n, y = t->y + (ty - t->y) * k / n; if (dk_blinds(p, x, y, 0)) clear = 0; }
                if (clear) lit[ty][tx] = 1; } }
        int fx = -1, fy = -1;
        for (int y = 0; y < p->h && fx < 0; y++) for (int x = 0; x < p->w && fx < 0; x++) { int r = p->c[0][y][x].room;
            if (r && (p->room[r].kind == RK_PATH || p->room[r].kind == RK_PAVEMENT || p->room[r].kind == RK_UNDERPASS || p->room[r].kind == RK_PARKING) && pf_walkable(p, x, y, 0) && !lit[y][x]) { fx = x; fy = y; } }
        if (fx < 0) return;
        int before = p->nthing; pu_lamp(p, fx, fy);
        if (p->nthing == before) return;   // (nowhere to stand a lamp: the norm will say so)
    }
}
static int pu_room(Prefab *p, int kind) { int r = pf_room(p, kind, 0, 0); p->room[r].pub = 1; return r; }
static void pu_ground(Prefab *p, int x, int y, int r, int mat) { if (pf_in(p, x, y, 0)) { pf_floor(p, x, y, 0, mat, r); } }

static void public_build(Prefab *p, const PubLot *L) {
    NbRng rng = { L->seed * 2654435761u + 171 }; NbRng *rg = &rng;
    int mode = L->mode < 0 ? 0 : L->mode > 2 ? 2 : L->mode, careless = mode == 0, hostile = mode == 2;
    const int mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mG = NK_MAT_GRAVEL, mD = NK_MAT_DIRT;
    // ---- the houses opposite: a street row, copied in as it is ----
    { RowLot R = { 13, 0, L->seed * 7 + 5 }; row_build(&pu_row, &R); }
    int W = pu_row.w < 96 ? 96 : pu_row.w, RH = pu_row.h;
    int Y0 = RH, Z0 = Y0 + 8, Z1 = Z0 + 25, D0 = Z1 + 1, D1 = D0 + 7, H = D1 + 4;
    int P1 = W * 33 / 100, Q1 = W * 64 / 100;
    pf_clear(p, W, H, 4);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    pf_blit(p, &pu_row, 0, 0, 0);
    nb_gen_reset();
    // VARIATION: where the tunnel goes through the dike (so the park's path), how full the parking is, where
    // the bus stops, the number of shops in the parade (2 or 3)
    int tx = 4 + nb_rnd(rg, P1 / 2 - 4), px = P1 / 2 + 2 + nb_rnd(rg, P1 / 3), shops = 2 + nb_pick(rg, 2), fill = 40 + nb_rnd(rg, 50);
    int tw = careless ? 2 : 4, s0 = P1 + 6 + nb_rnd(rg, Q1 - P1 - 14);
    pu_mode = mode; pu_W = W; pu_Y0 = Y0; pu_Z0 = Z0; pu_Z1 = Z1; pu_D0 = D0; pu_D1 = D1; pu_P1 = P1; pu_Q1 = Q1; pu_s0 = s0; pu_tx = tx; pu_tw = tw; pu_px = px;
    // ---- the road and the pavement ----
    int pave = pu_room(p, RK_PAVEMENT);
    for (int y = Y0; y <= Y0 + 4; y++) for (int x = 0; x < W; x++) pu_ground(p, x, y, 0, mC);
    for (int y = Y0 + 5; y <= Y0 + 7; y++) for (int x = 0; x < W; x++) pu_ground(p, x, y, pave, mC);
    // ---- the bus shelter: interior x s0..s0+3 on the pavement's back row, the roof over it and the kerb ----
    { int yb = Y0 + 7, yi = Y0 + 6;
      for (int x = s0 - 1; x <= s0 + 4; x++) { if (careless && x >= s0 && x <= s0 + 3) pf_wall(p, x, yb, 0, mC); else gal_window(p, x, yb, 0); }   // an advertising panel, or glass
      gal_window(p, s0 - 1, yi, 0); gal_window(p, s0 + 4, yi, 0);
      for (int y = Y0 + 5; y <= yb; y++) for (int x = s0 - 1; x <= s0 + 4; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_GLASS; }
      for (int x = s0 + 1; x <= s0 + 2; x++) pf_thing(p, NB_FURN, hostile ? NKP_FURN_BENCH_ARMS : NKP_FURN_BENCH, x, yi, 0);
      pf_thing(p, NB_FURN, NKP_FURN_BUS_STOP, s0 - 2, Y0 + 5, 0);
      pu_lamp(p, s0 + 5, Y0 + 5); }
    // ---- the plantsoen (x 1..P1+1): lawn, the path from the pavement to the tunnel, trees, bushes ----
    int lawn = pu_room(p, RK_LAWN), path = pu_room(p, RK_PATH);
    for (int y = Z0; y <= Z1; y++) for (int x = 1; x <= P1 + 1; x++) pf_at(p, x, y, 0)->room = lawn;
    int ym = Z0 + 9 + nb_rnd(rg, 6);
    for (int y = Z0; y <= ym + 1; y++) for (int x = px; x <= px + 1; x++) pu_ground(p, x, y, path, mG);
    { int xa = tx < px ? tx : px, xb = tx < px ? px + 1 : tx + tw - 1; for (int y = ym; y <= ym + 1; y++) for (int x = xa; x <= xb; x++) pu_ground(p, x, y, path, mG); }
    for (int y = ym; y < D0; y++) for (int x = tx; x < tx + tw; x++) pu_ground(p, x, y, path, mG);
    if (careless) {   // the hedge along the pavement, the bushes up to the path, a hollow clump under a tree
        for (int x = 1; x <= P1 + 1; x++) if (x < px || x > px + 1) pf_set(p, x, Z0, 0, NK_CELL_BUSH, 0);
        for (int y = Z0 + 3; y <= Z0 + 5; y++) for (int x = px + 2; x <= px + 4; x++) pf_set(p, x, y, 0, NK_CELL_BUSH, 0);
        for (int y = ym + 3; y <= ym + 5; y++) for (int x = tx + tw; x <= tx + tw + 2; x++) pf_set(p, x, y, 0, NK_CELL_BUSH, 0);
        int hx = P1 - 3, hy = Z1 - 6;   // the hollow: a ring of bushes round a tree, a way in on the far side
        for (int y = hy - 2; y <= hy + 2; y++) for (int x = hx - 2; x <= hx + 2; x++) if (abs(x - hx) == 2 || abs(y - hy) == 2) if (!(x == hx + 2 && y == hy)) pf_set(p, x, y, 0, NK_CELL_BUSH, 0);
        pk_tree(p, hx, hy);
    } else {          // planting kept two metres back from every path
        for (int k = 0; k < 2; k++) { int bx = k ? P1 - 4 : 3, by = k ? Z1 - 6 : Z0 + 4, ok = 1;
            for (int y = by - 3; y <= by + 5 && ok; y++) for (int x = bx - 3; x <= bx + 5 && ok; x++) if (pf_in(p, x, y, 0) && p->c[0][y][x].room == path) ok = 0;
            if (ok) for (int y = by; y <= by + 2; y++) for (int x = bx; x <= bx + 2; x++) if (p->c[0][y][x].room == lawn) pf_set(p, x, y, 0, NK_CELL_BUSH, 0); }
    }
    for (int k = 0, n = 0; k < 200 && n < 4; k++) {   // trees on the lawn, clear of the path and the bushes
        int x = 3 + nb_rnd(rg, P1 - 4), y = Z0 + 3 + nb_rnd(rg, Z1 - Z0 - 5), ok = 1;
        for (int yy = y - 2; yy <= y + 2 && ok; yy++) for (int xx = x - 2; xx <= x + 2 && ok; xx++) { const NbCell *c = &p->c[0][yy][xx];
            if (c->room != lawn || c->cell != NK_CELL_AIR || p->c[1][yy][xx].cell != NK_CELL_AIR) ok = 0; }
        if (ok) { pk_tree(p, x, y); n++; }
    }
    { int benches = 0; for (int y = Z0 + 3; y < ym - 1 && benches < 2; y += 5) if (p->c[0][y][px - 1].room == lawn && p->c[0][y][px - 1].cell == NK_CELL_AIR) { pf_thing(p, NB_FURN, hostile ? NKP_FURN_BENCH_ARMS : NKP_FURN_BENCH, px - 1, y, 0); benches++; } }
    // ---- the parking (x P1+2..Q1, the garages at its back) ----
    int park = pu_room(p, RK_PARKING), lx0 = P1 + 3, lx1 = Q1 - 1, gy = Z1 - 8;
    for (int y = Z0 + 1; y < gy; y++) for (int x = lx0; x <= lx1; x++) pu_ground(p, x, y, park, mC);
    { int ex0 = (lx0 + lx1) / 2 - 2, ex1;   // the boundary: a hedge, or a fence you see through; the entrance from the street (clear of the bus shelter)
      if (ex0 + 3 >= s0 - 2 && ex0 <= s0 + 5) ex0 = s0 - 2 - 4 - 1 >= lx0 + 1 ? s0 - 2 - 4 - 1 : s0 + 7;
      if (ex0 + 3 > lx1 - 1) ex0 = lx1 - 4;
      ex1 = ex0 + 3;
      for (int y = Z0; y < gy; y++) { int fx[2] = { P1 + 2, Q1 }; for (int k = 0; k < 2; k++) { if (careless) pf_set(p, fx[k], y, 0, NK_CELL_BUSH, 0); else pf_set(p, fx[k], y, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_at(p, fx[k], y, 0)->room = 0; } }
      for (int x = P1 + 2; x <= Q1; x++) if (x < ex0 || x > ex1) { if (careless) pf_set(p, x, Z0, 0, NK_CELL_BUSH, 0); else pf_set(p, x, Z0, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_at(p, x, Z0, 0)->room = 0; } else pu_ground(p, x, Z0, park, mC);
      pu_lamp(p, ex0 - 1, Z0 + 1);
      // the cars: two double rows, an aisle between
      int rows[4] = { Z0 + 3, Z0 + 4, Z0 + 9, Z0 + 10 };
      for (int k = 0; k < 4; k++) for (int x = lx0 + 1; x <= lx1 - 1; x += 2) if (nb_rnd(rg, 100) < fill) pf_thing(p, NB_FURN, NKP_FURN_CAR, x, rows[k], 0);
      if (!careless) for (int x = lx0 + 2; x <= lx1; x += 8) for (int y = Z0 + 2; y < gy; y += 7) pu_lamp(p, x, y); }
    // the lock-up garages: boxes 3 m wide, doors onto the parking; the alley behind them
    { int k = 0;
      gal_hwall(p, P1 + 2, Q1, gy, 0, mB); gal_hwall(p, P1 + 2, Q1, Z1 - 2, 0, mB);
      for (int x = lx0; x + 2 <= lx1; x += 4, k++) {
          int g = pf_room(p, RK_GARAGE, 0, 0);
          for (int y = gy + 1; y <= Z1 - 3; y++) for (int xx = x; xx <= x + 2; xx++) pf_floor(p, xx, y, 0, mC, g);
          if (x + 3 <= lx1) gal_vwall(p, x + 3, gy, Z1 - 2, 0, mB);
          pf_door(p, x + 1, gy, 0, NB_BLDKEY + 7, 0);   // the renters' key: nobody's here at night
      }
      for (int y = gy; y <= Z1 - 2; y++) { pf_wall(p, P1 + 2, y, 0, mB); pf_wall(p, Q1, y, 0, mB); }
      for (int x = lx0; x <= lx1; x++) { int top = 0; for (int y = gy + 1; y <= Z1 - 3; y++) if (p->c[0][y][x].room) top = 1; if (!top) for (int y = gy + 1; y <= Z1 - 3; y++) pf_wall(p, x, y, 0, mB); }
      for (int y = gy; y <= Z1 - 2; y++) for (int x = lx0; x <= lx1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mC; }
      int back = pu_room(p, RK_PATH);   // the alley behind the garages, and the one-metre gap down beside the parade
      for (int y = Z1 - 1; y <= Z1; y++) for (int x = P1 + 2; x <= Q1 + 1; x++) pu_ground(p, x, y, back, mD);
      for (int y = Z0; y < Z1 - 1; y++) pu_ground(p, Q1 + 1, y, back, mD);
      if (!careless) {   // gated at both ends
          for (int y = Z1 - 1; y <= Z1; y++) { pf_set(p, P1 + 2, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_at(p, P1 + 2, y, 0)->room = 0; }
          pf_door(p, P1 + 2, Z1, 0, NB_BLDKEY + 7, 0);
          pf_set(p, Q1 + 1, Z0, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_at(p, Q1 + 1, Z0, 0)->room = 0; pf_door(p, Q1 + 1, Z0, 0, NB_BLDKEY + 7, 0);
      } }
    // ---- the shop parade (x Q1+2..W-2): shut at night, a doorway recess or a flush door ----
    { int x0 = Q1 + 2, x1 = W - 2, rd = careless || hostile ? 3 : 0;
      gal_hwall(p, x0, x1, Z0, 0, mB); gal_hwall(p, x0, x1, Z1, 0, mB); gal_vwall(p, x0, Z0, Z1, 0, mB); gal_vwall(p, x1, Z0, Z1, 0, mB);
      int sw = (x1 - x0 - 1 - (shops - 1)) / shops;
      for (int k = 0; k < shops; k++) {
          int a = x0 + 1 + k * (sw + 1), b = k == shops - 1 ? x1 - 1 : a + sw - 1;
          int sr = pf_room(p, RK_SHOP, 0, 0);
          for (int y = Z0 + 1; y < Z1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, sr);
          if (k < shops - 1) gal_vwall(p, b + 1, Z0, Z1, 0, mB);
          int d = (a + b) / 2;
          for (int x = a; x <= b; x++) if (x < d - 1 || x > d + 2) gal_window(p, x, Z0, 0);
          if (rd) {   // the recess: two metres wide, rd deep, walls either side, the door at its back
              for (int y = Z0; y < Z0 + rd; y++) { for (int x = d; x <= d + 1; x++) pu_ground(p, x, y, pave, mC); pf_wall(p, d - 1, y, 0, mB); pf_wall(p, d + 2, y, 0, mB); }
              for (int x = d; x <= d + 1; x++) { pf_door(p, x, Z0 + rd, 0, NB_BLDKEY + 8, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ (int8_t)x, (int8_t)(Z0 + rd), 0, 9, 18 }; }
              if (hostile) for (int x = d; x <= d + 1; x++) { pf_door(p, x, Z0, 0, NB_BLDKEY + 8, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ (int8_t)x, (int8_t)Z0, 0, 9, 18 }; }   // the night grille
          } else for (int x = d; x <= d + 1; x++) { pf_door(p, x, Z0, 0, NB_BLDKEY + 8, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ (int8_t)x, (int8_t)Z0, 0, 9, 18 }; }
          pf_thing(p, NB_FURN, NKP_FURN_SHELF, a, Z1 - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_SHELF, b, Z1 - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_TILL, d, Z0 + rd + 3, 0);
      }
      for (int y = Z0; y <= Z1; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mC; } }
    // ---- the railway dike and the tunneltje ----
    { int tun = pu_room(p, RK_UNDERPASS);
      for (int y = D0; y <= D1; y++) for (int x = 0; x < W; x++) { pf_wall(p, x, y, 0, mD); NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mG; }
      if (careless) {   // narrow, and a dogleg halfway: you can't see the other end; a niche off the bend
          int dm = D0 + 3;
          for (int y = D0; y <= dm + 1; y++) for (int x = tx; x < tx + 2; x++) pu_ground(p, x, y, tun, mC);
          for (int y = dm; y <= dm + 1; y++) for (int x = tx; x <= tx + 4; x++) pu_ground(p, x, y, tun, mC);
          for (int y = dm; y <= D1; y++) for (int x = tx + 3; x <= tx + 4; x++) pu_ground(p, x, y, tun, mC);
          pu_ground(p, tx + 5, dm, tun, mC);
          for (int y = D1 + 1; y < H; y++) for (int x = tx + 3; x <= tx + 4; x++) pu_ground(p, x, y, path, mG);
      } else {
          for (int y = D0; y <= D1; y++) for (int x = tx; x < tx + tw; x++) pu_ground(p, x, y, tun, mC);
          for (int y = D1 + 1; y < H; y++) for (int x = tx; x < tx + tw; x++) pu_ground(p, x, y, path, mG);
          pu_lamp(p, tx, D0 + 2); pu_lamp(p, tx + tw - 1, D0 + 6);
      } }
    // ---- the lamps along the ways (safe and hostile): every 8 m on the pavement, along the path ----
    if (!careless) {
        for (int x = 3; x < W - 2; x += 8) pu_lamp(p, x, Y0 + 5);
        for (int y = Z0 + 2; y <= ym; y += 7) pu_lamp(p, px + 1, y);
        { int xa = tx < px ? tx : px, xb = tx < px ? px + 1 : tx + tw - 1; for (int x = xa; x <= xb; x += 7) pu_lamp(p, x, ym); }
        for (int y = ym + 6; y < D0; y += 7) pu_lamp(p, tx, y);
        pu_lamp(p, tx + 1, D1 + 2);
        for (int x = P1 + 4; x <= Q1; x += 6) pu_lamp(p, x, Z1 - 1);
    }
    pf_finish(p);   // (the parked cars block: the lamps go between them)
    if (!careless) pu_light_fill(p);
    p->entX = s0; p->entY = Y0 + 5;
    NB_GEN("%s; the tunnel at x %d, %d%% of the parking full, %d shops in the parade", pu_mode_name(mode), tx, fill, shops);
    pf_finish(p);
}

// ---------- PUBLIC SPACE norms: designing public space against crime, after the Dutch police's Politiekeurmerk
// and the guidance that grew from it (Veilig Ontwerp en Beheer): see and be seen, light, no hiding places ----------
//   BUS STOP  the shelter has a roof and a seat, and its walls are glass: who waits is seen
//   TUNNEL    from each end you see out of the other (a straight line through), 3 m wide or more, lit end to end
//   RECESSES  no doorway recess open at night (a covered niche off the pavement, walls on two sides)
//   PLANTING  no shrub or hedge right beside a path
//   LIGHT     every path, pavement, parking and tunnel cell open at night is lit
//   PARKING   no hedge round the parking, and some window overlooks it
//   HIDING    no hiding place (unwatched, unlit, boxed in) on or beside a way
enum { PU_STOP, PU_TUNNEL, PU_RECESS, PU_PLANT, PU_LIGHT, PU_PARKING, PU_HIDING, PU_COUNT };
static const char *pu_name(int c) { static const char *n[] = { "bus stop", "tunnel", "recesses", "planting", "light", "parking", "hiding" }; return n[c]; }
typedef struct { int places, sleeps, hides, can[PU_COUNT], need[PU_COUNT]; } NbPublicScore;
static int pu_way(const Prefab *p, int r) { if (!r) return 0; int k = p->room[r].kind; return k == RK_PATH || k == RK_PAVEMENT || k == RK_UNDERPASS || k == RK_PARKING; }
static NbPublicScore nb_public(const Prefab *p) {
    NbPublicScore s = { 0 };
    char m[96];
    static const int dx[] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy[] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    int sign = -1; for (int i = 0; i < p->nthing; i++) if (p->thing[i].type == NKP_FURN_BUS_STOP) sign = i;
    int anyTun = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_UNDERPASS && p->room[r].cells) anyTun = 1;
    if (sign < 0 && !anyTun) return s;
    s.places = 1; for (int c = 0; c < PU_COUNT; c++) s.need[c] = 1;
    NbDarkScore d = nb_dark(p); s.sleeps = d.sleeps; s.hides = d.hides;
    // BUS STOP: the roofed cells near the sign
    { int roof = 0, seat = 0, blind = 0;
      if (sign >= 0) { const NbThing *t = &p->thing[sign];
          for (int y = t->y - 6; y <= t->y + 6; y++) for (int x = t->x - 6; x <= t->x + 6; x++) {
              if (!pf_in(p, x, y, 0) || !pf_walkable(p, x, y, 0) || !(p->d > 1 && (p->c[1][y][x].flags & NB_FLOOR))) continue;
              int r = p->c[0][y][x].room; if (r && !rk_outdoor(p->room[r].kind)) continue;
              roof = 1;
              int th = pf_thing_at(p, x, y, 0); if (th >= 0 && nb_has_cap(&p->thing[th], NK_CAP_SEATING)) seat = 1;
              for (int k = 0; k < 4; k++) if (pf_in(p, x + dx[k], y + dy[k], 0) && p->c[0][y + dy[k]][x + dx[k]].cell == NK_CELL_WALL) blind = 1; } }
      s.need[PU_STOP] = sign >= 0;
      s.can[PU_STOP] = roof && seat && !blind;
      if (sign >= 0 && !s.can[PU_STOP]) nb_note(NF_NORM, !roof ? "a bus stop without a shelter" : !seat ? "a bus shelter without a seat" : "the bus shelter has a blind wall: who waits isn't seen"); }
    // TUNNEL
    { int y0 = p->h, y1 = -1, narrow = 99, dark = 0;
      static int8_t rowN[NB_H]; memset(rowN, 0, sizeof rowN);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r || p->room[r].kind != RK_UNDERPASS) continue;
          if (y < y0) y0 = y; if (y > y1) y1 = y; rowN[y]++; if (!(nb_darkmap[0][y][x] & DK_LIT)) dark = 1; }
      int see = 0;
      if (y1 >= 0) { for (int y = y0; y <= y1; y++) if (rowN[y] < narrow) narrow = rowN[y];
          for (int ax = 0; ax < p->w && !see; ax++) { int r = p->c[0][y0][ax].room; if (!r || p->room[r].kind != RK_UNDERPASS) continue;
              for (int bx = 0; bx < p->w && !see; bx++) { int r2 = p->c[0][y1][bx].room; if (!r2 || p->room[r2].kind != RK_UNDERPASS) continue;
                  if (nb_sight(p, 0, ax, y0 - 1, bx, y1 + 1)) see = 1; } } }
      s.need[PU_TUNNEL] = y1 >= 0;
      s.can[PU_TUNNEL] = y1 < 0 || (see && narrow >= 3 && !dark);
      if (y1 >= 0 && !s.can[PU_TUNNEL]) { snprintf(m, sizeof m, "the tunnel: %s", !see ? "you can't see the other end" : narrow < 3 ? "narrower than 3 m" : "dark inside"); nb_note(NF_NORM, m); } }
    // RECESSES: a covered cell off the pavement (not the bus shelter, not the tunnel), boxed in, open at night
    { int rec = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
          int r = p->c[0][y][x].room; if (!(nb_darkmap[0][y][x] & DK_NIGHT) || !r || p->room[r].kind != RK_PAVEMENT) continue;
          if (!(p->d > 1 && (p->c[1][y][x].flags & NB_FLOOR))) continue;
          if (sign >= 0 && abs(x - p->thing[sign].x) <= 6 && abs(y - p->thing[sign].y) <= 6) continue;
          int walls = 0; for (int k = 0; k < 4; k++) walls += dk_solid(p, x + dx[k], y + dy[k], 0);
          if (walls >= 2) rec++; }
      s.can[PU_RECESS] = !rec; if (rec) { snprintf(m, sizeof m, "%d m2 of doorway recess open at night", rec); nb_note(NF_NORM, m); } }
    // PLANTING
    { int near = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_BUSH) continue;
          for (int k = 0; k < 8; k++) { int nx = x + dx[k], ny = y + dy[k]; if (!pf_in(p, nx, ny, 0)) continue; int r = p->c[0][ny][nx].room; if (r && (p->room[r].kind == RK_PATH || p->room[r].kind == RK_PAVEMENT)) { near++; break; } } }
      s.can[PU_PLANT] = !near; if (near) { snprintf(m, sizeof m, "%d m of shrubs and hedges right beside a path", near); nb_note(NF_NORM, m); } }
    // LIGHT
    { int dark = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room;
          if (pu_way(p, r) && (nb_darkmap[0][y][x] & DK_NIGHT) && !(nb_darkmap[0][y][x] & DK_LIT) && pf_walkable(p, x, y, 0)) dark++; }
      s.can[PU_LIGHT] = !dark; if (dark) { snprintf(m, sizeof m, "%d m2 of path, pavement and parking unlit at night", dark); nb_note(NF_NORM, m); } }
    // PARKING
    { int lot = 0, hedge = 0, seen = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r || p->room[r].kind != RK_PARKING) continue; lot = 1;
          if (nb_darkmap[0][y][x] & DK_WATCHED) seen = 1;
          for (int k = 0; k < 4; k++) if (pf_in(p, x + dx[k], y + dy[k], 0) && p->c[0][y + dy[k]][x + dx[k]].cell == NK_CELL_BUSH) hedge = 1; }
      s.need[PU_PARKING] = lot; s.can[PU_PARKING] = !lot || (!hedge && seen);
      if (lot && !s.can[PU_PARKING]) nb_note(NF_NORM, hedge ? "a hedge round the parking" : "no window overlooks the parking"); }
    // HIDING: on or beside a way
    { int h = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (!(nb_darkmap[0][y][x] & DK_HIDE)) continue;
          int by = pu_way(p, p->c[0][y][x].room);
          for (int k = 0; k < 8 && !by; k++) { int nx = x + dx[k], ny = y + dy[k]; if (pf_in(p, nx, ny, 0) && pu_way(p, p->c[0][ny][nx].room) && (nb_darkmap[0][ny][nx] & DK_NIGHT)) by = 1; }
          h += by; }
      s.can[PU_HIDING] = !h; if (h) { snprintf(m, sizeof m, "%d hiding places on or beside a way", h); nb_note(NF_NORM, m); } }
    return s;
}

// the night, piece by piece (after nb_dark): sleeping spots and hiding places in each of the six pieces
enum { PZ_STOP, PZ_PARK, PZ_PARKING, PZ_ALLEY, PZ_DOORS, PZ_TUNNEL, PZ_COUNT };
static const char *pz_name(int z) { static const char *n[] = { "bus shelter", "plantsoen", "parking", "garage alley", "doorways", "tunnel" }; return n[z]; }
static int pu_zone(int x, int y) {
    if (y >= pu_Y0 + 5 && y <= pu_Y0 + 7) return x >= pu_s0 - 1 && x <= pu_s0 + 4 ? PZ_STOP : x > pu_Q1 + 1 ? PZ_DOORS : -1;
    if (y >= pu_D0 && y <= pu_D1) return PZ_TUNNEL;
    if (y < pu_Z0 || y > pu_Z1) return -1;
    if (x <= pu_P1 + 1) return PZ_PARK;
    if ((y >= pu_Z1 - 1 && x <= pu_Q1 + 1) || x == pu_Q1 + 1) return PZ_ALLEY;
    if (x <= pu_Q1) return PZ_PARKING;
    return y <= pu_Z0 + 3 ? PZ_DOORS : -1;
}
static void pu_tally(const Prefab *p, int sleep[PZ_COUNT], int hide[PZ_COUNT]) {
    for (int z = 0; z < PZ_COUNT; z++) sleep[z] = hide[z] = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int zn = pu_zone(x, y); if (zn < 0) continue;
        if (nb_darkmap[0][y][x] & DK_SLEEP) sleep[zn]++; if (nb_darkmap[0][y][x] & DK_HIDE) hide[zn]++; }
}
#endif
