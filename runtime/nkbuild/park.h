// nkbuild/park.h — a public PARK (a Dutch stadspark): lawns and trees, a pond, gravel paths, a fenced
// playground, a tea house. NOT shelf. Checks: norms.h nb_park (the park), access.h + caps.h (the tea house
// is the street row's CAFE, copied in with pf_blit, its keeper's flat above it).
//
// The plan: an iron FENCE with a hedge inside it, GATES (the main one on the street, 3 m: the park's van
// comes in there; two or three more on the other sides), open 7-23; a RING path (3 m gravel) round the
// inside; a CENTRAL path from the main gate north through the park that crosses the POND on a footbridge
// (railings both sides); the pond: deep water inside a shallow, reedy edge; LAWNS with TREES (a trunk
// and its crown: navkit's own tree cells); BENCHES along the paths; a fenced PLAYGROUND well away from the
// water; the TEA HOUSE on the ring path, its terrace on the path, its yard onto the central path (the
// deliveries come that way).
#ifndef NKBUILD_PARK_H
#define NKBUILD_PARK_H
#include <stdio.h>
#include "row.h"

typedef struct { int width, depth; uint32_t seed; } ParkLot;
static int pk_benches, pk_trees, pk_gates, pk_mx, pk_fx0, pk_fy0, pk_fx1, pk_fy1, pk_qx0, pk_qy0, pk_qx1, pk_qy1, pk_cx0, pk_cy0, pk_pcx, pk_pcy;   // (for tests)
static Prefab pk_cafe;

static void pk_path(Prefab *p, int x, int y, int r) { if (!pf_in(p, x, y, 0)) return; NbCell *c = pf_at(p, x, y, 0); c->cell = NK_CELL_AIR; c->flags |= NB_FLOOR; c->floorMat = NK_MAT_GRAVEL; c->room = r; c->water = 0; }
static void pk_tree(Prefab *p, int x, int y) {
    pf_set(p, x, y, 0, NK_CELL_TREE_TRUNK, NK_MAT_OAK); pf_at(p, x, y, 0)->room = 0;
    pf_set(p, x, y, 1, NK_CELL_TREE_TRUNK, NK_MAT_OAK);
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { pf_set(p, x + dx, y + dy, 2, NK_CELL_TREE_LEAVES, NK_MAT_OAK); if (dx || dy) pf_set(p, x + dx, y + dy, 1, NK_CELL_TREE_LEAVES, NK_MAT_OAK); }
}

static void park_build(Prefab *p, const ParkLot *L) {
    NbRng rng = { L->seed * 2654435761u + 101 }; NbRng *rg = &rng;
    int W = L->width < 88 ? 88 : L->width > 124 ? 124 : L->width, H = L->depth < 64 ? 64 : L->depth > 92 ? 92 : L->depth;
    nb_gen_reset();
    // VARIATION: the tea house east or west of the central path (the playground opposite), which other
    // sides have a gate and where, the pond's size and place, how many trees
    int cafeWest = nb_pick(rg, 2), gset = nb_pick(rg, 4), dense = nb_pick(rg, 3);
    pf_clear(p, W, H, 4);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    pk_benches = pk_trees = pk_gates = 0;
    int park = ++p->nunit; p->unitPeople[park] = 0; p->unitShop[park] = SHOP_PARK + 1;
    const int fx0 = 2, fy0 = 2, fx1 = W - 3, fy1 = H - 3, rx0 = fx0 + 3, ry0 = fy0 + 3, rx1 = fx1 - 3, ry1 = fy1 - 3, mx = W / 2;
    pk_mx = mx; pk_fx0 = fx0; pk_fy0 = fy0; pk_fx1 = fx1; pk_fy1 = fy1;
    int lawn = pf_room(p, RK_LAWN, park, 0), path = pf_room(p, RK_PATH, park, 0), pond = pf_room(p, RK_POND, park, 0);
    p->room[lawn].pub = p->room[path].pub = p->room[pond].pub = 1;
    for (int y = fy0 + 1; y < fy1; y++) for (int x = fx0 + 1; x < fx1; x++) pf_at(p, x, y, 0)->room = lawn;
    // ---- the fence, the hedge inside it ----
    for (int x = fx0; x <= fx1; x++) { pf_set(p, x, fy0, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, x, fy1, 0, NKP_CELL_RAILING, NK_MAT_IRON); }
    for (int y = fy0; y <= fy1; y++) { pf_set(p, fx0, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, fx1, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); }
    for (int x = fx0 + 1; x < fx1; x++) { pf_set(p, x, fy0 + 1, 0, NK_CELL_BUSH, 0); pf_set(p, x, fy1 - 1, 0, NK_CELL_BUSH, 0); }
    for (int y = fy0 + 1; y < fy1; y++) { pf_set(p, fx0 + 1, y, 0, NK_CELL_BUSH, 0); pf_set(p, fx1 - 1, y, 0, NK_CELL_BUSH, 0); }
    // ---- the ring path, the central path ----
    for (int y = ry0; y <= ry1; y++) for (int x = rx0; x <= rx1; x++) {
        int band = x <= rx0 + 2 || x >= rx1 - 2 || y <= ry0 + 2 || y >= ry1 - 2;
        int ox = x < rx0 + 2 ? rx0 + 2 - x : x > rx1 - 2 ? x - (rx1 - 2) : 0, oy = y < ry0 + 2 ? ry0 + 2 - y : y > ry1 - 2 ? y - (ry1 - 2) : 0;
        if (band && ox + oy <= 2) pk_path(p, x, y, path);   // (the corners rounded off)
    }
    for (int y = ry0 + 3; y <= ry1 - 3; y++) for (int x = mx - 1; x <= mx + 1; x++) pk_path(p, x, y, path);
    // ---- the gates: the main one on the street (3 m), and two or three more ----
    static const int GS[4][3] = { { 1, 1, 1 }, { 1, 1, 0 }, { 1, 0, 1 }, { 0, 1, 1 } };   // north, west, east
    int gn = rx0 + 6 + (nb_vary ? nb_rnd(rg, rx1 - rx0 - 14) : (rx1 - rx0 - 14) / 3), gw = ry0 + 6 + (nb_vary ? nb_rnd(rg, ry1 - ry0 - 14) : 4), ge = ry0 + 6 + (nb_vary ? nb_rnd(rg, ry1 - ry0 - 14) : 8);
    for (int k = -1; k <= 1; k++) { int x = mx + k; pf_door(p, x, fy1, 0, NB_BLDKEY, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ x, fy1, 0, 7, 23 };
        for (int y = ry1 + 1; y < fy1; y++) pk_path(p, x, y, path); }
    pk_gates = 1;
    for (int g = 0; g < 3; g++) if (GS[gset][g]) {
        for (int k = 0; k < 2; k++) {
            int gx = g == 0 ? gn + k : g == 1 ? fx0 : fx1, gy = g == 0 ? fy0 : (g == 1 ? gw : ge) + k;
            pf_door(p, gx, gy, 0, NB_BLDKEY, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ gx, gy, 0, 7, 23 };
            if (g == 0) for (int y = fy0 + 1; y < ry0; y++) pk_path(p, gx, y, path);
            else if (g == 1) for (int x = fx0 + 1; x < rx0; x++) pk_path(p, x, gy, path);
            else for (int x = rx1 + 1; x < fx1; x++) pk_path(p, x, gy, path);
        }
        pk_gates++;
    }
    // ---- the tea house (the street row's cafe), and the playground opposite ----
    int cx0 = cafeWest ? mx - 2 - 18 : mx + 2, cy0 = ry1 - 3 - 23;
    pk_cx0 = cx0; pk_cy0 = cy0;
    { RowLot R = { 1, 0, L->seed * 7 + 3, SHOP_CAFE + 1 }; row_build(&pk_cafe, &R);
      for (int y = 0; y < pk_cafe.h; y++) for (int x = 0; x < pk_cafe.w; x++) pf_at(p, cx0 + x, cy0 + y, 0)->room = 0;
      pf_blit(p, &pk_cafe, cx0, cy0, 0); nb_gen_reset();   // (the row wrote its own genome)
      for (int y = cy0; y < cy0 + pk_cafe.h; y++) for (int x = cx0; x < cx0 + pk_cafe.w; x++) {   // its alley and pavement: park paths
          NbCell *c = pf_at(p, x, y, 0); if (!c->room && c->cell == NK_CELL_AIR) pk_path(p, x, y, path); } }
    int qx0 = cafeWest ? mx + 4 : mx - 4 - 15, qx1 = qx0 + 15, qy1 = ry1 - 3, qy0 = qy1 - 11;
    pk_qx0 = qx0; pk_qy0 = qy0; pk_qx1 = qx1; pk_qy1 = qy1;
    { int pg = pf_room(p, RK_PLAYGROUND, park, 0); p->room[pg].pub = 1;
      for (int y = qy0 + 1; y < qy1; y++) for (int x = qx0 + 1; x < qx1; x++) { NbCell *c = pf_at(p, x, y, 0); c->room = pg; c->cell = NK_CELL_AIR; }
      for (int x = qx0; x <= qx1; x++) { pf_set(p, x, qy0, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, x, qy1, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_at(p, x, qy0, 0)->room = 0; pf_at(p, x, qy1, 0)->room = 0; }
      for (int y = qy0; y <= qy1; y++) { pf_set(p, qx0, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, qx1, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_at(p, qx0, y, 0)->room = 0; pf_at(p, qx1, y, 0)->room = 0; }
      int gx = (qx0 + qx1) / 2; pf_door(p, gx, qy1, 0, 0, 0);      // its gate onto the ring path (a latch at toddler height)
      if (p->npile < NB_MAXPILE) { p->pile[p->npile] = (NbPile){ qx0 + 2, qy0 + 2, 0, 4, 3, 1 }; p->pile[p->npile].item[0] = NK_ITEM_SAND; p->npile++; }
      pf_thing(p, NB_FURN, NKP_FURN_BENCH, qx1 - 2, qy1 - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, qx0 + 1, qy1 - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_BIN, qx1 - 1, qy1 - 1, 0); pk_benches += 2; }
    // ---- the pond: north of the tea house and the playground, the central path crossing it ----
    int top = ry0 + 4, bot = qy0 - 22;   // deep water stays 20 m from the playground, and clear of the tea house
    if (bot > cy0 - 4) bot = cy0 - 4;
    if (bot < top + 8) bot = top + 8;
    int pry = (bot - top) / 2 - (nb_vary ? nb_rnd(rg, 3) : 0), pcy = (top + bot) / 2;
    int prx = (rx1 - rx0) / 3 - (nb_vary ? nb_rnd(rg, 6) : 0), pcx = mx + (nb_vary ? nb_rnd(rg, 9) - 4 : 0);
    if (pry < 4) pry = 4; if (prx < 8) prx = 8;
    pk_pcx = pcx; pk_pcy = pcy;
    for (int y = pcy - pry - 1; y <= pcy + pry + 1; y++) for (int x = pcx - prx - 1; x <= pcx + prx + 1; x++) {
        if (!pf_in(p, x, y, 0)) continue;
        float e = (float)(x - pcx) * (x - pcx) / (prx * prx) + (float)(y - pcy) * (y - pcy) / (pry * pry);
        if (e > 1.0f) continue;
        NbCell *c = pf_at(p, x, y, 0);
        if (x >= mx - 1 && x <= mx + 1) {   // the footbridge: planks over the water, railings either side
            c->cell = NK_CELL_AIR; c->flags |= NB_FLOOR; c->floorMat = NK_MAT_OAK; c->room = path; c->water = 0;
            continue; }
        if (x == mx - 2 || x == mx + 2) { pf_set(p, x, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); c->room = 0; c->water = e > 0.55f ? 2 : 6; continue; }
        c->cell = NK_CELL_AIR; c->flags &= ~NB_FLOOR; c->room = pond; c->water = e > 0.55f ? 2 : 6;   // the reedy edge, the deep middle
    }
    // ---- benches along the paths (on the lawn beside them), every ~12 m ----
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int y = fy0 + 2; y < fy1 - 1; y++) for (int x = fx0 + 2; x < fx1 - 1; x++) {
        NbCell *c = pf_at(p, x, y, 0);
        if (c->room != lawn || c->cell != NK_CELL_AIR || pf_thing_at(p, x, y, 0) >= 0) continue;
        if (x < rx0 || x > rx1 || y < ry0 || y > ry1) continue;   // inside the ring, facing in (the strip by the hedge has no room for shade)
        int byPath = 0, near = 0;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room == path && !(p->c[0][ny][nx].floorMat == NK_MAT_OAK)) byPath = 1; }
        if (!byPath) continue;
        for (int i = 0; i < p->nthing && !near; i++) if (p->thing[i].type == NKP_FURN_BENCH && p->thing[i].z == 0 && abs(p->thing[i].x - x) + abs(p->thing[i].y - y) < 12) near = 1;
        for (int yy = y - 1; yy <= y + 1 && !near; yy++) for (int xx = x - 1; xx <= x + 1; xx++) if (pf_in(p, xx, yy, 0) && (p->c[0][yy][xx].cell == NK_CELL_DOOR || p->c[0][yy][xx].water)) near = 1;
        if (near) continue;
        pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, y, 0); pk_benches++;
        if (nb_rnd(rg, 3) == 0) { for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room == lawn && pf_thing_at(p, nx, ny, 0) < 0) { pf_thing(p, NB_FURN, NKP_FURN_BIN, nx, ny, 0); break; } } }
    }
    // ---- then: wherever a stretch of path is still more than 25 m from a bench, one beside it (the norm, reasoned from) ----
    for (int it = 0; it < 24; it++) {
        static int16_t dist[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, n = 0, fx = -1, fy = -1, fd = 25;
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) dist[y][x] = -1;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->z || t->type != NKP_FURN_BENCH) continue;
            for (int d = 0; d < 4; d++) { int nx = t->x + dx[d], ny = t->y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room == path && dist[ny][nx] < 0) { dist[ny][nx] = 0; qx[n] = nx; qy[n++] = ny; } } }
        while (h < n) { int x = qx[h], y = qy[h++]; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room == path && dist[ny][nx] < 0) { dist[ny][nx] = dist[y][x] + 1; qx[n] = nx; qy[n++] = ny; } } }
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == path && (dist[y][x] < 0 || dist[y][x] > fd)) { fd = dist[y][x] < 0 ? 999 : dist[y][x]; fx = x; fy = y; }
        if (fx < 0) break;
        int done = 0;   // a free lawn cell beside the path, nearest the far spot
        for (int rr = 0; rr <= 6 && !done; rr++) for (int y = fy - rr; y <= fy + rr && !done; y++) for (int x = fx - rr; x <= fx + rr && !done; x++) {
            if (!pf_in(p, x, y, 0) || p->c[0][y][x].room != lawn || p->c[0][y][x].cell != NK_CELL_AIR || p->c[0][y][x].water || pf_thing_at(p, x, y, 0) >= 0) continue;
            int by = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room == path && p->c[0][ny][nx].floorMat != NK_MAT_OAK) by = 1; }
            if (by) { pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, y, 0); pk_benches++; done = 1; } }
        if (!done) break;
    }
    // ---- trees on the lawns: 2 m clear of paths, water, buildings and the fence; 4 m apart (or 6, 8); first
    // one behind each bench where it fits (a bench in the shade), then scattered ----
    int gap = dense == 0 ? 4 : dense == 1 ? 6 : 8, nb0 = 0, bx[256], by[256];
    for (int i = 0; i < p->nthing && nb0 < 256; i++) if (p->thing[i].type == NKP_FURN_BENCH && p->thing[i].z == 0) { bx[nb0] = p->thing[i].x; by[nb0++] = p->thing[i].y; }
    for (int k = 0; k < 4000 + nb0 * 8; k++) {
        int x, y;
        if (k < nb0 * 8) { int b = k / 8, o = k % 8; static const int ox[8] = { 0, 0, 3, -3, 2, -2, 2, -2 }, oy[8] = { 3, -3, 0, 0, 2, 2, -2, -2 }; x = bx[b] + ox[o]; y = by[b] + oy[o]; }
        else { x = fx0 + 3 + nb_rnd(rg, fx1 - fx0 - 5); y = fy0 + 3 + nb_rnd(rg, fy1 - fy0 - 5); }
        int ok = 1;
        for (int yy = y - 2; yy <= y + 2 && ok; yy++) for (int xx = x - 2; xx <= x + 2 && ok; xx++) {
            if (!pf_in(p, xx, yy, 0)) { ok = 0; break; } const NbCell *c = &p->c[0][yy][xx];
            if (c->room != lawn || c->cell != NK_CELL_AIR || c->water || pf_at(p, xx, yy, 1)->cell != NK_CELL_AIR) ok = 0; }
        for (int i = 0; i < p->nthing && ok; i++) if (p->thing[i].z == 0 && abs(p->thing[i].x - x) <= 1 && abs(p->thing[i].y - y) <= 1) ok = 0;
        if (!ok) continue;
        int g = k < nb0 * 8 ? (gap < 4 ? gap : 4) : gap;   // (the tree behind a bench may stand closer to the next one)
        int far = 1; for (int yy = y - g; yy <= y + g && far; yy++) for (int xx = x - g; xx <= x + g; xx++) if (pf_in(p, xx, yy, 0) && p->c[0][yy][xx].cell == NK_CELL_TREE_TRUNK) { far = 0; break; }
        if (!far) continue;
        pk_tree(p, x, y); pk_trees++;
    }
    p->entX = mx; p->entY = fy1 + 1;
    NB_GEN("%d gates, the tea house %s of the central path, the pond %dx%d m, %d trees, %d benches",
           pk_gates, cafeWest ? "west" : "east", 2 * prx + 1, 2 * pry + 1, pk_trees, pk_benches);
    pf_finish(p);
}
#endif
