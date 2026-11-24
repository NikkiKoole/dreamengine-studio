// nkbuild/volk.h — a VOLKSTUINCOMPLEX (allotment gardens), as a Dutch volkstuinvereniging keeps one. NOT shelf.
// The land cart's fifth kind (nk-land). Checks: nb_volk (below), access.h, dark.h.
//
// Many small owners behind one fence. The complex is fenced, with ONE GATE from the parking on a lock every member
// holds (the group key). The MAIN PATH runs north from the gate; two CROSS PATHS run east from it, the GARDENS
// either side of them, 11 x 13 m each, between low fences: every garden its own member's, its own gate on its own
// lock. In each garden a SHED (the huisje) at the back with a chair and the tools, the beds tilled and sown with
// navkit's crops (lentils, flax, wheat; in winter tilled and bare), berry bushes, a bench. Standpipes (navkit's
// TAP) along the cross paths. On the west side the vereniging's own: the CLUBHOUSE (the kantine with its bar, the
// toilets, the tool store) and the MANURE HEAP, a navkit stockpile the manure truck tips onto every spring. The lot
// sets how many gardens a row (6 to 8); the seed picks each shed's size and side, the beds, the season.
#ifndef NKBUILD_VOLK_H
#define NKBUILD_VOLK_H
#include <stdio.h>
#include "stolp.h"   // nb_box_reach (the manure truck), nb_farmable

typedef struct { int cols; uint32_t seed; } VtLot;   // gardens a row: 6..8
static int vt_cols, vt_gardens, vt_summer, vt_heap;   // (for tests and the panel)
enum { VT_W = 120, VT_H = 92 };

static void volk_build(Prefab *p, const VtLot *L) {
    NbRng rng = { L->seed * 2654435761u + 911 }; NbRng *rg = &rng;
    const int W = VT_W, H = VT_H, mC = NKP_MAT_CONCRETE, mG = NK_MAT_GRAVEL, mI = NK_MAT_IRON, mW = NK_MAT_PINE, mB = NK_MAT_BRICK;
    nb_gen_reset();
    // VARIATION: the season; each garden's shed (size, side) and beds
    int cols = L->cols < 6 ? 6 : L->cols > 8 ? 8 : L->cols, summer = nb_pick(rg, 2);
    int xe = 20 + 12 * cols, g = 1;   // the east fence; the members' group key
    vt_cols = cols; vt_gardens = 0; vt_summer = summer;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) pf_at(p, x, y, 0)->floorMat = NK_MAT_CLAY;
    // ---- the road, the parking, the fence and the gate ----
    for (int y = H - 4; y < H; y++) for (int x = 0; x < W; x++) pf_floor(p, x, y, 0, mC, 0);
    for (int y = 77; y < H - 4; y++) for (int x = 3; x <= 40; x++) pf_floor(p, x, y, 0, mC, 0);
    for (int x = 2; x <= xe; x++) { pf_set(p, x, 5, 0, NKP_CELL_RAILING, mI); pf_set(p, x, 76, 0, NKP_CELL_RAILING, mI); }
    for (int y = 5; y <= 76; y++) { pf_set(p, 2, y, 0, NKP_CELL_RAILING, mI); pf_set(p, xe, y, 0, NKP_CELL_RAILING, mI); }
    for (int x = 16; x <= 18; x++) pf_door(p, x, 76, 0, NB_BLDKEY + g, 0);
    for (int y = 6; y <= 75; y += 3) pf_set(p, 3, y, 0, NK_CELL_BUSH, 0);   // the hedge along the west fence
    // ---- the paths ----
    int path = pf_room(p, RK_PATH, 0, 0); p->room[path].grp = g;
    for (int y = 6; y <= 75; y++) for (int x = 16; x <= 18; x++) pf_floor(p, x, y, 0, mG, path);
    for (int y = 20; y <= 21; y++) for (int x = 19; x < xe; x++) pf_floor(p, x, y, 0, mG, path);
    for (int y = 51; y <= 52; y++) for (int x = 19; x < xe; x++) pf_floor(p, x, y, 0, mG, path);
    // ---- the gardens: four rows, the cross paths between them in pairs ----
    static const int ry0[4] = { 6, 23, 37, 54 }, gateY[4] = { 19, 22, 50, 53 }, back[4] = { 0, 1, 0, 1 };   // back: 0 north, 1 south
    for (int y = 6; y <= 67; y++) if (y != 20 && y != 21 && y != 51 && y != 52) pf_set(p, 19, y, 0, NKP_CELL_RAILING, mI);
    for (int c = 0; c < cols - 1; c++) for (int y = 6; y <= 67; y++) if (y != 20 && y != 21 && y != 51 && y != 52) pf_set(p, 31 + 12 * c, y, 0, NKP_CELL_RAILING, mI);
    for (int x = 19; x <= xe; x++) { pf_set(p, x, 19, 0, NKP_CELL_RAILING, mI); pf_set(p, x, 22, 0, NKP_CELL_RAILING, mI); pf_set(p, x, 36, 0, NKP_CELL_RAILING, mI); pf_set(p, x, 50, 0, NKP_CELL_RAILING, mI); pf_set(p, x, 53, 0, NKP_CELL_RAILING, mI); pf_set(p, x, 67, 0, NKP_CELL_RAILING, mI); }
    static const int crops[3] = { NK_CROP_LENTILS, NK_CROP_FLAX, NK_CROP_WHEAT };
    for (int r = 0; r < 4; r++) for (int c = 0; c < cols; c++) {
        int a = 20 + 12 * c, b = a + 10, y0 = ry0[r], y1 = y0 + 12, gx = a + 5, gy = gateY[r];
        int u = ++p->nunit; p->unitGroup[u] = g; vt_gardens++;
        int gd = pf_room(p, RK_ALLOTMENT, u, 0);
        for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_at(p, x, y, 0)->room = gd;   // open ground: the clay itself
        pf_door(p, gx, gy, 0, u, 0);
        // the shed at the back: 6, 9 or 12 m2 inside
        static const int iws[3] = { 3, 3, 4 }, ihs[3] = { 2, 3, 3 };
        int sz = nb_pick(rg, 3), iw = iws[sz], ih = ihs[sz], left = nb_pick(rg, 2);
        int sx0 = left ? a : b - iw - 1, sx1 = sx0 + iw + 1, sy0 = back[r] ? y1 - ih - 1 : y0, sy1 = sy0 + ih + 1;
        int sh = pf_room(p, RK_GARDENSHED, u, 0);
        gal_hwall(p, sx0, sx1, sy0, 0, mW); gal_hwall(p, sx0, sx1, sy1, 0, mW); gal_vwall(p, sx0, sy0, sy1, 0, mW); gal_vwall(p, sx1, sy0, sy1, 0, mW);
        for (int y = sy0 + 1; y < sy1; y++) for (int x = sx0 + 1; x < sx1; x++) pf_floor(p, x, y, 0, NK_MAT_PINE, sh);
        int dy = back[r] ? sy0 : sy1, dx = sx0 + 1 + iw / 2;
        pf_door(p, dx, dy, 0, u, 0);
        gal_window(p, left ? sx1 : sx0, sy0 + 1 + ih / 2, 0);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, sx0 + 1, back[r] ? sy1 - 1 : sy0 + 1, 0);
        pf_thing(p, NB_FURN, NKP_FURN_SHELF, sx1 - 1, back[r] ? sy1 - 1 : sy0 + 1, 0);
        for (int y = sy0; y <= sy1; y++) for (int x = sx0; x <= sx1; x++) { NbCell *q = pf_at(p, x, y, 1); q->flags |= NB_FLOOR; q->floorMat = mW; }
        // the path from the gate to the shed, the terrace at its door, the bench
        int ty = back[r] ? sy0 - 1 : sy1 + 1;   // the terrace in front of the shed's door
        static uint8_t keep[NB_H][NB_W]; memset(keep, 0, sizeof keep);
        for (int y = y0; y <= y1; y++) keep[y][gx] = 1;
        for (int x = (dx < gx ? dx : gx); x <= (dx > gx ? dx : gx); x++) keep[ty][x] = 1;
        for (int x = sx0; x <= sx1; x++) keep[ty][x] = 1;
        pf_thing(p, NB_FURN, NKP_FURN_BENCH, left ? sx1 + 1 : sx0 - 1, ty, 0);
        for (int x = sx0 - 1; x <= sx1 + 1; x++) if (x >= a && x <= b) keep[ty][x] = 1;
        // the beds: rows of four, a row's walk between them, berry bushes along the side fence
        int bush = left ? b : a;
        for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) {
            NbCell *q = pf_at(p, x, y, 0);
            if (q->room != gd || keep[y][x] || pf_thing_at(p, x, y, 0) >= 0) continue;
            if (x == bush && y % 3 == 0) { pf_set(p, x, y, 0, NK_CELL_BUSH, 0); q->room = gd; continue; }
            int band = (back[r] ? y - y0 : y1 - y) / 5;   // from the path inward
            if ((back[r] ? y - y0 : y1 - y) % 5 == 4) continue;   // the walk between beds
            q->farm = NB_TILLED | (summer ? crops[(band + c + r + nb_pick(rg, 2)) % 3] : 0);
        }
    }
    // ---- the standpipes along the cross paths ----
    for (int c = 0; c < cols - 1; c += 2) { pf_thing(p, NB_FURN, NK_FURN_TAP, 31 + 12 * c, 20, 0); pf_thing(p, NB_FURN, NK_FURN_TAP, 31 + 12 * c, 52, 0); }
    if (cols % 2) { pf_thing(p, NB_FURN, NK_FURN_TAP, xe - 1, 21, 0); pf_thing(p, NB_FURN, NK_FURN_TAP, xe - 1, 51, 0); }
    // ---- the common strip south of the gardens ----
    { int lawn = pf_room(p, RK_LAWN, 0, 0); p->room[lawn].grp = g;
      for (int y = 68; y <= 75; y++) for (int x = 19; x < xe; x++) pf_floor(p, x, y, 0, NK_MAT_DIRT, lawn);
      for (int x = 26; x < xe - 4; x += 14) pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, 70, 0); }
    // ---- the clubhouse: the kantine, the toilets, the tool store ----
    { int kt = pf_room(p, RK_CLUBHOUSE, 0, 0), wc = pf_room(p, RK_TOILETS, 0, 0), st = pf_room(p, RK_STOCK, 0, 0);
      p->room[kt].grp = p->room[wc].grp = p->room[st].grp = g;
      gal_hwall(p, 3, 14, 55, 0, mB); gal_hwall(p, 3, 14, 66, 0, mB); gal_vwall(p, 3, 55, 66, 0, mB); gal_vwall(p, 14, 55, 66, 0, mB);
      gal_hwall(p, 3, 14, 61, 0, mB); gal_vwall(p, 8, 61, 66, 0, mB);
      for (int y = 56; y <= 60; y++) for (int x = 4; x <= 13; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, kt);
      for (int y = 62; y <= 65; y++) { for (int x = 4; x <= 7; x++) pf_floor(p, x, y, 0, mC, wc); for (int x = 9; x <= 13; x++) pf_floor(p, x, y, 0, mC, st); }
      pf_door(p, 14, 58, 0, NB_BLDKEY + g, 0); pf_door(p, 6, 61, 0, 0, 0); pf_door(p, 11, 61, 0, 0, 0);
      gal_window(p, 14, 56, 0); gal_window(p, 6, 55, 0); gal_window(p, 10, 55, 0);
      for (int x = 4; x <= 7; x++) pf_thing(p, NB_FURN, NKP_FURN_BAR_COUNTER, x, 56, 0);
      pf_thing(p, NB_FURN, NK_FURN_TAP, 4, 57, 0); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, 4, 58, 0);
      row_table(p, rg, kt, 0, 8, 57, 13, 60, 6);
      pf_thing(p, NB_FURN, NK_FURN_TOILET, 4, 65, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, 7, 65, 0);
      for (int x = 9; x <= 13; x++) pf_thing(p, NB_FURN, NKP_FURN_SHELF, x, 65, 0);
      for (int y = 55; y <= 66; y++) for (int x = 3; x <= 14; x++) { NbCell *q = pf_at(p, x, y, 1); q->flags |= NB_FLOOR; q->floorMat = NK_MAT_SLATE; } }
    // ---- the manure heap, by the main path where the truck can tip it ----
    vt_heap = p->npile;
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ 8, 70, 0, 3, 3 };
    p->entX = 17; p->entY = H - 5;
    NB_GEN("%d gardens, %s, sheds of 6 to 12 m2", vt_gardens, summer ? "summer: the beds sown" : "winter: the beds bare");
    pf_finish(p);
}

// ---------- VOLKSTUIN norms (gardens: RK_ALLOTMENT), after a typical huishoudelijk reglement ----------
//   GATES    every member gets from the road to his garden with his own key and the members' key, and into nobody
//            else's
//   WATER    a standpipe within 15 m (walking) of every garden's gate
//   SHEDS    at most one shed a garden, none over 12 m2 inside (our rule; the reglementen run 10 to 15)
//   NIGHTS   no bed in a shed: nobody stays the night
//   BEDS     at least half of every garden outside its shed cultivated, on soil navkit can farm
//   CLUB     every member gets to the clubhouse's toilet and its tap
//   MANURE   the manure truck (3 x 3) gets from the road to the manure heap
enum { VT_GATES, VT_WATER, VT_SHEDS, VT_NIGHTS, VT_BEDS, VT_CLUB, VT_MANURE, VT_COUNT };
static const char *vt_name(int c) { static const char *n[] = { "gates", "water", "sheds", "nights", "beds", "club", "manure" }; return n[c]; }
typedef struct { int complexes, gardens, sheds, tilled, can[VT_COUNT], need[VT_COUNT]; } NbVolkScore;
static NbVolkScore nb_volk(const Prefab *p) {
    NbVolkScore s = { 0 };
    char m[112];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_ALLOTMENT && p->room[r].cells) s.gardens++;
    if (!s.gardens) return s;
    s.complexes = 1; for (int c = 0; c < VT_COUNT; c++) s.need[c] = 1;
    int nu = p->nunit < 511 ? p->nunit : 511;
    // GATES, CLUB: each member's walk from the road
    { int miss = 0, tres = 0, club = 0;
      for (int u = 1; u <= nu; u++) {
          int own = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].kind == RK_ALLOTMENT && p->room[r].cells) own = r;
          if (!own) continue;
          memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_walk(p, u, WALK_ALL_EDGES);
          if (!of_room_reached(p, own)) miss++;
          for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_ALLOTMENT && p->room[r].unit != u && p->room[r].cells && of_room_reached(p, r)) { tres++; break; }
          int wc = 0, tap = 0;
          for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || t->kind != NB_FURN) continue;
              if (t->type == NK_FURN_TOILET && p->room[r].kind == RK_TOILETS && nb_walk_reaches_thing(t)) wc = 1;
              if (t->type == NK_FURN_TAP && p->room[r].kind == RK_CLUBHOUSE && nb_walk_reaches_thing(t)) tap = 1; }
          if (!wc || !tap) club++; }
      s.can[VT_GATES] = !miss && !tres; s.can[VT_CLUB] = !club;
      if (miss) { snprintf(m, sizeof m, "%d members who can't get into their own garden", miss); nb_note(NF_NORM, m); }
      if (tres) { snprintf(m, sizeof m, "%d members who can walk into someone else's garden", tres); nb_note(NF_NORM, m); }
      if (club) { snprintf(m, sizeof m, "%d members who can't get to the clubhouse's toilet and tap", club); nb_note(NF_NORM, m); } }
    // WATER: walking distance from each garden gate (its path side) to a cell beside a standpipe
    { static int16_t dist[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H];
      int h = 0, t = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) dist[y][x] = -1;
      for (int i = 0; i < p->nthing; i++) { const NbThing *th = &p->thing[i]; if (th->kind != NB_FURN || th->type != NK_FURN_TAP || th->z) continue;
          int r = p->c[0][th->y][th->x].room; if (r && p->room[r].kind != RK_PATH) continue;   // the standpipes (not the bar's tap)
          for (int d = 0; d < 4; d++) { int x = th->x + dx[d], y = th->y + dy[d]; if (pf_in(p, x, y, 0) && pf_walkable(p, x, y, 0) && dist[y][x] < 0) { dist[y][x] = 0; qx[t] = x; qy[t++] = y; } } }
      while (h < t) { int x = qx[h], y = qy[h++];
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0) || dist[ny][nx] >= 0 || !pf_walkable(p, nx, ny, 0)) continue;
              if (p->c[0][ny][nx].cell == NK_CELL_DOOR) continue;   // (along the paths: not through the gardens)
              dist[ny][nx] = dist[y][x] + 1; qx[t] = nx; qy[t++] = ny; } }
      int far = 0;
      for (int r = 1; r < p->nroom; r++) { if (p->room[r].kind != RK_ALLOTMENT || !p->room[r].cells) continue;
          int best = 9999;
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR || !nb_door_of(p, r, x, y, 0)) continue;
              for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room != r && dist[ny][nx] >= 0 && dist[ny][nx] < best) best = dist[ny][nx]; } }
          if (best > 15) far++; }
      s.can[VT_WATER] = !far; if (far) { snprintf(m, sizeof m, "%d gardens more than 15 m from a standpipe", far); nb_note(NF_NORM, m); } }
    // SHEDS, NIGHTS
    { int big = 0, two = 0, beds = 0; static int sheds[512]; memset(sheds, 0, sizeof sheds);
      for (int r = 1; r < p->nroom; r++) { if (p->room[r].kind != RK_GARDENSHED || !p->room[r].cells) continue; s.sheds++;
          if (p->room[r].cells > 12) big++;
          int u = p->room[r].unit; if (u > 0 && u < 512 && ++sheds[u] == 2) two++; }
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || p->room[r].kind != RK_GARDENSHED || t->kind != NB_FURN) continue;
          if (t->type == NK_FURN_PLANK_BED || t->type == NKP_FURN_DOUBLE_BED || t->type == NKP_FURN_MATTRESS || t->type == NK_FURN_LEAF_PILE || t->type == NK_FURN_GRASS_PILE) beds++; }
      s.can[VT_SHEDS] = !big && !two; s.can[VT_NIGHTS] = !beds;
      if (big) { snprintf(m, sizeof m, "%d sheds over 12 m2", big); nb_note(NF_NORM, m); }
      if (two) { snprintf(m, sizeof m, "%d gardens with two sheds", two); nb_note(NF_NORM, m); }
      if (beds) { snprintf(m, sizeof m, "%d beds in the sheds: someone stays the night", beds); nb_note(NF_NORM, m); } }
    // BEDS: half of each garden (outside its shed) tilled on farmable soil
    { static int cells[NB_MAXROOM], till[NB_MAXROOM]; memset(cells, 0, sizeof cells); memset(till, 0, sizeof till);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r || p->room[r].kind != RK_ALLOTMENT) continue;
          cells[r]++; if ((p->c[0][y][x].farm & NB_TILLED) && nb_farmable(p, x, y)) { till[r]++; s.tilled++; } }
      int bare = 0; for (int r = 1; r < p->nroom; r++) if (cells[r] && 2 * till[r] < cells[r]) bare++;
      s.can[VT_BEDS] = !bare; if (bare) { snprintf(m, sizeof m, "%d gardens less than half cultivated", bare); nb_note(NF_NORM, m); } }
    // MANURE: the truck to a cell beside a heap
    { int ok = 0; static uint8_t road[NB_H][NB_W], to[NB_H][NB_W];
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) road[y][x] = y >= p->h - 4 && !p->c[0][y][x].room;
      for (int i = 0; i < p->npile && !ok; i++) { const NbPile *P = &p->pile[i]; if (P->z) continue;
          memset(to, 0, sizeof to);
          for (int y = P->y - 1; y <= P->y + P->h; y++) for (int x = P->x - 1; x <= P->x + P->w; x++)
              if (pf_in(p, x, y, 0) && (x < P->x || x >= P->x + P->w || y < P->y || y >= P->y + P->h)) to[y][x] = 1;
          if (nb_box_reach(p, 3, road, 1, to, 0)) ok = 1; }
      s.can[VT_MANURE] = ok; if (!ok) nb_note(NF_NORM, "the manure truck can't get to the manure heap"); }
    return s;
}
#endif
