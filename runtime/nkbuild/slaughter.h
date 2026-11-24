// nkbuild/slaughter.h — a SLAUGHTERHOUSE for pigs, a regional Dutch one (around 1999). NOT shelf. The land cart's
// fourth kind (nk-land), the other end of the pig farm's loading bay. Checks: nb_slaughter (below), access.h (the
// staff: a wc, water, a table), dark.h.
//
// One long hall the pig goes through one way, west to east, and comes out as meat. The LIVE side: the livestock
// truck backs up to the UNLOADING ALLEY in its own fenced yard; the LAIRAGE PENS either side of the RACE (water in
// each, a welfare camera on each), the race to STUNNING. The DIRTY side ("black"): the stunner, then the HOOK RAIL
// (a thing on every cell the carcass hangs over) through a hatch into the SCALD HALL (the scald tank, the
// dehairer). Then the wall between dirty and clean: the carcass passes it through a HATCH in the wall (a window
// cell with the rail through it: nothing walks there). The CLEAN side ("white"): the EVISCERATION HALL with the
// VET's stand on the line, the CHILLER (the rail winds through it), the CUTTING HALL (or none: a small plant sells
// half carcasses), DISPATCH and its dock in the second fenced yard. On the road side the STAFF BLOCK: the
// corridor from the front door, the canteen, the office, the vet's office, and two crews that never meet at work:
// the dirty crew's changing room and boot-and-hand wash opening onto the scald hall, the clean crew's onto the
// evisceration hall. The seed picks the lairage (two or three pens a side), the chiller (two or three runs of
// rail) and whether there is a cutting hall.
#ifndef NKBUILD_SLAUGHTER_H
#define NKBUILD_SLAUGHTER_H
#include <stdio.h>
#include "stolp.h"   // nb_box_reach (the trucks)

typedef struct { int cut; uint32_t seed; } SlLot;   // cut: 1 a cutting hall, 0 none (-1: the seed picks)
static int sl_cut, sl_pens, sl_pigs, sl_rail;       // (for tests and the panel)
enum { SL_W = 120, SL_H = 92 };

static void sl_rail_at(Prefab *p, int x, int y) { pf_thing(p, NB_FURN, NKP_FURN_RAIL, x, y, 0); sl_rail++; }
static void sl_hatch(Prefab *p, int x, int y) { pf_set(p, x, y, 0, NK_CELL_WINDOW, NK_MAT_IRON); sl_rail_at(p, x, y); }   // the carcass through the wall, nobody else

static void slaughter_build(Prefab *p, const SlLot *L) {
    NbRng rng = { L->seed * 2654435761u + 377 }; NbRng *rg = &rng;
    const int W = SL_W, H = SL_H, mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mI = NK_MAT_IRON;
    const int HY0 = 36, HY1 = 64, HX0 = 20, HX1 = 104;   // the hall's outer walls
    nb_gen_reset();
    // VARIATION: a cutting hall or none, pens a side, runs of rail in the chiller
    int cut = L->cut >= 0 ? !!L->cut : nb_pick(rg, 2) == 0, pens = 2 + nb_pick(rg, 2), loops = 2 + nb_pick(rg, 2);
    sl_cut = cut; sl_pens = 0; sl_pigs = 0; sl_rail = 0;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) pf_at(p, x, y, 0)->floorMat = NK_MAT_SAND;
    int u = ++p->nunit; p->unitShop[u] = SHOP_SLAUGHTER + 1;
    // ---- the road, the parking in front ----
    for (int y = H - 4; y < H; y++) for (int x = 0; x < W; x++) pf_floor(p, x, y, 0, mC, 0);
    for (int y = 75; y < H - 4; y++) for (int x = HX0 + 1; x < HX1; x++) pf_floor(p, x, y, 0, mC, 0);
    // ---- the two yards, each fenced with its own gate to the road ----
    { int ly = pf_room(p, RK_YARD, u, 0), dy = pf_room(p, RK_YARD, u, 0);
      for (int y = 30; y <= 86; y++) { for (int x = 2; x <= 19; x++) pf_floor(p, x, y, 0, mC, ly); for (int x = 105; x <= 118; x++) pf_floor(p, x, y, 0, mC, dy); }
      for (int y = 29; y <= 87; y++) { pf_set(p, 1, y, 0, NKP_CELL_RAILING, mI); pf_set(p, 119, y, 0, NKP_CELL_RAILING, mI);
          if (y < HY0 || y > HY1) { pf_set(p, HX0, y, 0, NKP_CELL_RAILING, mI); pf_set(p, HX1, y, 0, NKP_CELL_RAILING, mI); } }
      for (int x = 1; x <= 20; x++) { pf_set(p, x, 29, 0, NKP_CELL_RAILING, mI); pf_set(p, x, 87, 0, NKP_CELL_RAILING, mI); }
      for (int x = 104; x <= 119; x++) { pf_set(p, x, 29, 0, NKP_CELL_RAILING, mI); pf_set(p, x, 87, 0, NKP_CELL_RAILING, mI); }
      for (int x = 8; x <= 12; x++) pf_door(p, x, 87, 0, u, 0);       // the livestock gate
      for (int x = 109; x <= 113; x++) pf_door(p, x, 87, 0, u, 0);    // the meat gate
      pf_thing(p, NB_FURN, NKP_FURN_CADAVER_BIN, 17, 38, 0); }        // the pigs dead on arrival, for the rendering truck
    // ---- the hall: outer walls and the walls between the stages ----
    gal_hwall(p, HX0, HX1, HY0, 0, mB); gal_hwall(p, HX0, HX1, HY1, 0, mB); gal_vwall(p, HX0, HY0, HY1, 0, mB); gal_vwall(p, HX1, HY0, HY1, 0, mB);
    static const int wallX[] = { 42, 51, 68, 85, 96 };
    for (int i = 0; i < 5; i++) gal_vwall(p, wallX[i], HY0, HY1, 0, mB);
    // ---- the live side: the unloading alley, the lairage pens either side of the race ----
    { int al = pf_room(p, RK_LOADING, u, 0), race = pf_room(p, RK_HALL, u, 0);
      for (int y = HY0 + 1; y < HY1; y++) for (int x = 21; x <= 23; x++) pf_floor(p, x, y, 0, mC, al);
      for (int y = HY0 + 1; y < HY1; y++) pf_set(p, 24, y, 0, NKP_CELL_RAILING, mI);
      pf_door(p, HX0, 45, 0, u, 0); pf_at(p, HX0, 45, 0)->flags |= NB_ASSOC;   // the truck's ramp
      for (int y = 49; y <= 50; y++) { pf_door(p, 24, y, 0, u, 0); pf_at(p, 24, y, 0)->flags |= NB_ASSOC; }
      pf_thing(p, NB_FURN, NKP_FURN_CAMERA, 21, HY0 + 1, 0);
      for (int y = 49; y <= 50; y++) for (int x = 25; x <= 41; x++) pf_floor(p, x, y, 0, mC, race);
      for (int x = 25; x <= 41; x++) { pf_set(p, x, 48, 0, NKP_CELL_RAILING, mI); pf_set(p, x, 51, 0, NKP_CELL_RAILING, mI); }
      int pw = pens == 3 ? 5 : 8;
      for (int k = 0; k < pens; k++) for (int side = 0; side < 2; side++) {
          int a = 25 + k * (pw + 1), b = a + pw - 1, y0 = side ? 52 : HY0 + 1, y1 = side ? HY1 - 1 : 47, wy = side ? y1 : y0;
          int r = pf_room(p, RK_LAIRAGE, u, 0); sl_pens++;
          for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, mC, r);
          if (k < pens - 1) for (int y = y0; y <= y1; y++) pf_set(p, b + 1, y, 0, NKP_CELL_RAILING, mI);
          int gy = side ? 51 : 48; pf_door(p, a + pw / 2, gy, 0, u, 0); pf_at(p, a + pw / 2, gy, 0)->flags |= NB_ASSOC;
          pf_thing(p, NB_FURN, NKP_FURN_TROUGH, a, wy, 0); pf_thing(p, NB_FURN, NKP_FURN_CAMERA, b, wy, 0);
          for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) if (pf_thing_at(p, x, y, 0) < 0 && (x + 2 * y) % 3) { pf_thing(p, NB_ANIMAL, NK_ANIMAL_GRAZER, x, y, 0); sl_pigs++; }
      }
      for (int x = 25 + pens * (pw + 1) - 1; x <= 41; x++) for (int y = HY0 + 1; y < HY1; y++) if (y < 48 || y > 51) pf_wall(p, x, y, 0, mB);   // (what the pens leave)
    }
    // ---- stunning: the race in, the stunner, the rail starts ----
    int stun = pf_room(p, RK_STUN, u, 0), scald = pf_room(p, RK_SCALD, u, 0), evis = pf_room(p, RK_EVISC, u, 0), chill = pf_room(p, RK_CHILL, u, 0), disp = pf_room(p, RK_DISPATCH, u, 0);
    int chY1 = cut ? 55 : HY1 - 1;
    for (int y = HY0 + 1; y < HY1; y++) {
        for (int x = 43; x <= 50; x++) pf_floor(p, x, y, 0, mC, stun);
        for (int x = 52; x <= 67; x++) pf_floor(p, x, y, 0, mC, scald);
        for (int x = 69; x <= 84; x++) pf_floor(p, x, y, 0, mC, evis);
        if (y <= chY1) for (int x = 86; x <= 95; x++) pf_floor(p, x, y, 0, mC, chill);
        for (int x = 97; x <= 103; x++) pf_floor(p, x, y, 0, mC, disp);
    }
    for (int y = 49; y <= 50; y++) { pf_door(p, 42, y, 0, u, 0); pf_at(p, 42, y, 0)->flags |= NB_ASSOC; }
    for (int y = 49; y <= 50; y++) for (int x = 44; x <= 45; x++) pf_thing(p, NB_FURN, NKP_FURN_STUNNER, x, y, 0);
    pf_thing(p, NB_FURN, NKP_FURN_CAMERA, 43, 47, 0);
    pf_door(p, 51, 58, 0, 0, 0);   // stunning and the scald hall: both dirty, one crew
    pf_door(p, 85, 58, 0, 0, 0);   // evisceration and the chiller: both clean
    // ---- the line: the hook rail from the stunner to the chiller's last run ----
    for (int x = 47; x <= 50; x++) sl_rail_at(p, x, 50);
    sl_hatch(p, 51, 50);
    for (int x = 52; x <= 67; x++) sl_rail_at(p, x, 50);
    for (int x = 54; x <= 58; x++) pf_thing(p, NB_FURN, NKP_FURN_SCALD_TANK, x, 51, 0);
    for (int x = 61; x <= 63; x++) pf_thing(p, NB_FURN, NKP_FURN_DEHAIRER, x, 51, 0);
    sl_hatch(p, 68, 50);                                   // the wall between dirty and clean
    for (int x = 69; x <= 84; x++) sl_rail_at(p, x, 50);
    pf_thing(p, NB_FURN, NKP_FURN_VET_STAND, 78, 51, 0);
    sl_hatch(p, 85, 50);
    for (int run = 0; run < loops; run++) {               // the chiller: runs of rail 4 m apart, east, west, east
        int y = 50 - 4 * run;
        for (int x = run ? 87 : 86; x <= 94; x++) sl_rail_at(p, x, y);
        if (run < loops - 1) for (int k = 1; k <= 3; k++) sl_rail_at(p, run % 2 ? 87 : 94, y - k);
    }
    // ---- the cutting hall, dispatch ----
    if (cut) { int ch = pf_room(p, RK_CUTHALL, u, 0);
        gal_hwall(p, 86, 95, 56, 0, mB);
        for (int y = 57; y < HY1; y++) for (int x = 86; x <= 95; x++) pf_floor(p, x, y, 0, mC, ch);
        pf_door(p, 90, 56, 0, 0, 0); pf_door(p, 96, 60, 0, 0, 0);
        for (int x = 88; x <= 93; x++) pf_thing(p, NB_FURN, NKP_FURN_CUTTING_TABLE, x, 60, 0); }
    pf_door(p, 96, 40, 0, 0, 0);
    for (int y = 50; y <= 51; y++) pf_door(p, HX1, y, 0, u, 0);   // the dock
    for (int y = 40; y <= 60; y += 4) pf_thing(p, NB_FURN, NKP_FURN_CHILLER, 103, y, 0);
    // ---- the staff block: two crews, one corridor ----
    { const int SY = HY1, CY = 71, SY1 = 74;
      gal_vwall(p, 52, SY, SY1, 0, mB); gal_vwall(p, 95, SY, SY1, 0, mB); gal_hwall(p, 52, 95, CY, 0, mB); gal_hwall(p, 52, 95, SY1, 0, mB);
      static const int vx[] = { 58, 62, 71, 75, 82, 88 };
      for (int i = 0; i < 6; i++) gal_vwall(p, vx[i], SY, CY, 0, mB);
      int dc = pf_room(p, RK_CHANGING, u, 0), dh = pf_room(p, RK_HYGIENE, u, 0), cant = pf_room(p, RK_STAFF, u, 0), chg = pf_room(p, RK_HYGIENE, u, 0), cc = pf_room(p, RK_CHANGING, u, 0), of = pf_room(p, RK_OFFICE, u, 0), vet = pf_room(p, RK_OFFICE, u, 0), cor = pf_room(p, RK_HALL, u, 0);
      static const int rx0[] = { 53, 59, 63, 72, 76, 83, 89 }, rx1[] = { 57, 61, 70, 74, 81, 87, 94 };
      int rr[] = { dc, dh, cant, chg, cc, of, vet };
      for (int i = 0; i < 7; i++) for (int y = SY + 1; y < CY; y++) for (int x = rx0[i]; x <= rx1[i]; x++) pf_floor(p, x, y, 0, i == 5 || i == 6 ? NK_MAT_OAK : mC, rr[i]);
      for (int y = CY + 1; y < SY1; y++) for (int x = 53; x <= 94; x++) pf_floor(p, x, y, 0, mC, cor);
      pf_door(p, 56, SY1, 0, u, 0);                                        // the front door
      pf_door(p, 55, CY, 0, 0, 0); pf_door(p, 66, CY, 0, 0, 0); pf_door(p, 78, CY, 0, 0, 0); pf_door(p, 85, CY, 0, u, 0); pf_door(p, 91, CY, 0, u, 0);
      pf_door(p, 58, 67, 0, 0, 0); pf_door(p, 60, SY, 0, 0, 0);            // the dirty crew: changing, the wash, the scald hall
      pf_door(p, 75, 67, 0, 0, 0); pf_door(p, 73, SY, 0, 0, 0);            // the clean crew: changing, the wash, evisceration
      for (int x = 60; x <= 90; x += 10) gal_window(p, x, SY1, 0);
      for (int y = 66; y <= 70; y++) { pf_thing(p, NB_FURN, NKP_FURN_LOCKER, 53, y, 0); pf_thing(p, NB_FURN, NKP_FURN_LOCKER, 81, y, 0); }
      pf_thing(p, NB_FURN, NK_FURN_TOILET, 57, 65, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, 57, 70, 0);
      pf_thing(p, NB_FURN, NK_FURN_TOILET, 76, 65, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, 76, 70, 0);
      pf_thing(p, NB_FURN, NKP_FURN_SHOWER, 59, 66, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, 61, 69, 0);   // the boot and hand wash
      pf_thing(p, NB_FURN, NKP_FURN_SHOWER, 74, 66, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, 72, 69, 0);
      pf_thing(p, NB_FURN, NK_FURN_TAP, 70, 65, 0); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, 70, 66, 0);
      row_table(p, rg, cant, 0, 63, 65, 69, 70, 6);
      pf_thing(p, NB_FURN, NKP_FURN_DESK, 84, 65, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 84, 66, 0);
      pf_thing(p, NB_FURN, NKP_FURN_DESK, 90, 65, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 90, 66, 0); }
    for (int y = HY0; y <= 74; y++) for (int x = HX0; x <= HX1; x++) if (y <= HY1 || (x >= 52 && x <= 95)) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_IRON; }   // the roof
    p->entX = 56; p->entY = H - 5;
    NB_GEN("%s, %d lairage pens (%d pigs), %d runs of rail in the chiller, %d m of rail", cut ? "with a cutting hall" : "half carcasses, no cutting hall", sl_pens, sl_pigs, loops, sl_rail);
    pf_finish(p);
}

// ---------- SLAUGHTERHOUSE norms (unitShop SHOP_SLAUGHTER), after EU hygiene and welfare practice ----------
//   LINE     the hook rail is one unbroken line from stunning to the chiller, and passes the stages in order
//            (stunning, scalding, evisceration, chilling): a carcass never goes back
//   CREWS    inside, nobody gets from the dirty side (the live animals, stunning, scalding) to the clean side
//            (evisceration onward) but through a hygiene room (the boot and hand wash)
//   VET      the vet's stand is on the line in the evisceration hall: every carcass passes the vet before the chiller
//   TRUCKS   the livestock truck (3 x 3) reaches the unloading door and the meat truck the dock, each from the road,
//            and the two yards meet only on the public road
//   LAIRAGE  every pen has water and a way to stunning the pigs can be driven along, and the pens hold two
//            truckloads (2 x 200 pigs at 0.6 m2 a pig: our rule; a pig on the map is one cell, so the room is
//            counted for the trucks, not for the pigs drawn)
//   COLD     from the end of the line the meat reaches dispatch through cold rooms only (the chiller, the cutting
//            hall), and dispatch opens on nothing else inside
//   CAMERAS  a welfare camera in every room where live pigs are kept or stunned
enum { SL_LINE, SL_CREWS, SL_VET, SL_TRUCKS, SL_LAIRAGE, SL_COLD, SL_CAMERAS, SL_COUNT };
static const char *sl_name(int c) { static const char *n[] = { "line", "crews", "vet", "trucks", "lairage", "cold", "cameras" }; return n[c]; }
typedef struct { int plants, pens, pigs, rail, can[SL_COUNT], need[SL_COUNT]; } NbSlaughterScore;
static int sl_dirty(int k) { return k == RK_LAIRAGE || k == RK_LOADING || k == RK_STUN || k == RK_SCALD; }
static int sl_clean(int k) { return k == RK_EVISC || k == RK_CHILL || k == RK_CUTHALL || k == RK_DISPATCH; }
static int sl_stage(int k) { return k == RK_STUN ? 0 : k == RK_SCALD ? 1 : k == RK_EVISC ? 2 : k == RK_CHILL ? 3 : -1; }
static NbSlaughterScore nb_slaughter(const Prefab *p) {
    NbSlaughterScore s = { 0 };
    char m[112];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_SLAUGHTER + 1) u = k;
    if (!u) return s;
    s.plants = 1; for (int c = 0; c < SL_COUNT; c++) s.need[c] = 1;
    static uint8_t rail[NB_H][NB_W]; memset(rail, 0, sizeof rail);
    static int pigs[NB_MAXROOM], water[NB_MAXROOM], cam[NB_MAXROOM], stunner[NB_MAXROOM];
    memset(pigs, 0, sizeof pigs); memset(water, 0, sizeof water); memset(cam, 0, sizeof cam); memset(stunner, 0, sizeof stunner);
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[0][t->y][t->x].room;
        if (t->kind == NB_ANIMAL) { pigs[r]++; s.pigs++; continue; }
        if (t->kind != NB_FURN) continue;
        if (t->type == NKP_FURN_RAIL) { rail[t->y][t->x] = 1; s.rail++; }
        if (t->type == NKP_FURN_TROUGH || t->type == NK_FURN_TAP) water[r]++;
        if (t->type == NKP_FURN_CAMERA) cam[r]++;
        if (t->type == NKP_FURN_STUNNER) stunner[r]++; }
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_LAIRAGE && p->room[r].cells) s.pens++;
    #define RK_AT(X, Y) (p->c[0][Y][X].room ? p->room[p->c[0][Y][X].room].kind : 0)
    // LINE: follow the rail from its end in stunning
    int endX = -1, endY = -1;
    { int starts = 0, sx = 0, sy = 0, fork = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (!rail[y][x]) continue;
          int n = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && rail[ny][nx]) n++; }
          if (n > 2) fork++;
          if (n <= 1 && RK_AT(x, y) == RK_STUN) { starts++; sx = x; sy = y; } }
      int ok = starts == 1 && !fork, len = 0, stage = 0, seen = 0, back = 0;
      if (ok) { int x = sx, y = sy, px = -1, py = -1;
          for (;;) { len++; int st = sl_stage(RK_AT(x, y));
              if (st >= 0) { if (st < stage) back = 1; if (st > stage) stage = st; seen |= 1 << st; }
              else if (p->c[0][y][x].room) back = 1;   // the rail through a room that isn't a stage
              int nx = -1, ny = -1; for (int d = 0; d < 4; d++) { int qx = x + dx[d], qy = y + dy[d]; if (pf_in(p, qx, qy, 0) && rail[qy][qx] && !(qx == px && qy == py)) { nx = qx; ny = qy; } }
              if (nx < 0) break; px = x; py = y; x = nx; y = ny; }
          endX = x; endY = y; }
      s.can[SL_LINE] = ok && len == s.rail && !back && seen == 15 && sl_stage(RK_AT(endX, endY)) == 3;
      if (!s.can[SL_LINE]) { snprintf(m, sizeof m, !ok ? (starts ? "the hook rail forks" : "no hook rail from the stunner") : len < s.rail ? "the hook rail is broken: %d m of it not on the line" : back ? "the line goes back (a stage out of order)" : "the line misses a stage, or doesn't end in the chiller", s.rail - len); nb_note(NF_NORM, m); } }
    // CREWS: from the dirty side, inside, the hygiene rooms shut
    { memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room, k = r ? p->room[r].kind : 0;
          if (r && sl_dirty(k) && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1;
          if (k == RK_HYGIENE || k == RK_YARD || (!r && p->c[0][y][x].cell != NK_CELL_DOOR)) nb_avoid[0][y][x] = 1; }
      nb_walk(p, u, WALK_SEEDED);
      int leak = 0; for (int r = 1; r < p->nroom; r++) if (sl_clean(p->room[r].kind) && p->room[r].cells && of_room_reached(p, r)) leak++;
      s.can[SL_CREWS] = !leak; if (leak) { snprintf(m, sizeof m, "%d clean rooms the dirty crew walks into without washing", leak); nb_note(NF_NORM, m); } }
    // VET: a stand beside the rail, in the evisceration hall
    { int ok = 0;
      for (int i = 0; i < p->nthing && !ok; i++) { const NbThing *t = &p->thing[i]; if (t->kind != NB_FURN || t->type != NKP_FURN_VET_STAND || RK_AT(t->x, t->y) != RK_EVISC) continue;
          for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, 0) && rail[y][x] && RK_AT(x, y) == RK_EVISC) ok = 1; } }
      s.can[SL_VET] = ok; if (!ok) nb_note(NF_NORM, "no vet's stand on the line in the evisceration hall"); }
    // TRUCKS
    { static uint8_t road[NB_H][NB_W], to[NB_H][NB_W];
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) road[y][x] = y >= p->h - 4 && !p->c[0][y][x].room;
      int live = 0, meat = 0, yardL = 0, yardM = 0;
      for (int pass = 0; pass < 2; pass++) { memset(to, 0, sizeof to); int any = 0;
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR) continue;
              int inner = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && RK_AT(nx, ny) == (pass ? RK_DISPATCH : RK_LOADING)) inner = 1; }
              if (!inner) continue;
              for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue; int k = RK_AT(nx, ny);
                  if (k == RK_YARD || !p->c[0][ny][nx].room) { to[ny][nx] = 1; any = 1; if (k == RK_YARD) { if (pass) yardM = p->c[0][ny][nx].room; else yardL = p->c[0][ny][nx].room; } } } }
          int ok = any && nb_box_reach(p, 3, road, 1, to, 0); if (pass) meat = ok; else live = ok; }
      int apart = 1;
      if (yardL && yardM) { memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room;
              if (r == yardL && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1;
              if (y >= p->h - 4 || (r && p->room[r].kind != RK_YARD)) nb_avoid[0][y][x] = 1; }
          nb_walk(p, -3, WALK_SEEDED);
          if (of_room_reached(p, yardM)) apart = 0; }
      else if (yardL && yardL == yardM) apart = 0;
      s.can[SL_TRUCKS] = live && meat && apart;
      if (!live) nb_note(NF_NORM, "the livestock truck can't get to the unloading door");
      if (!meat) nb_note(NF_NORM, "the meat truck can't get to the dock");
      if (!apart) nb_note(NF_NORM, "the livestock yard and the dispatch yard meet off the road"); }
    // LAIRAGE
    { int dry = 0, stuck = 0, floor = 0;
      for (int r = 1; r < p->nroom; r++) { if (p->room[r].kind != RK_LAIRAGE || !p->room[r].cells) continue;
          if (!water[r]) dry++;
          floor += p->room[r].cells;
          memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == r && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1;
          nb_walk(p, -2, WALK_SEEDED);
          int got = 0; for (int q = 1; q < p->nroom; q++) if (p->room[q].kind == RK_STUN && of_room_reached(p, q)) got = 1;
          if (!got) stuck++; }
      int full = floor < 0.6 * 400;
      s.can[SL_LAIRAGE] = s.pens && !dry && !full && !stuck;
      if (!s.pens) nb_note(NF_NORM, "no lairage");
      if (dry) { snprintf(m, sizeof m, "%d lairage pens without water", dry); nb_note(NF_NORM, m); }
      if (full) { snprintf(m, sizeof m, "the lairage holds %d pigs, not two truckloads (400)", (int)(floor / 0.6)); nb_note(NF_NORM, m); }
      if (stuck) { snprintf(m, sizeof m, "%d lairage pens with no way to stunning", stuck); nb_note(NF_NORM, m); } }
    // COLD
    { int ok = 0, bad = 0;
      if (endX >= 0) { memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int k = RK_AT(x, y);
              if (k != RK_CHILL && k != RK_CUTHALL && k != RK_DISPATCH && p->c[0][y][x].cell != NK_CELL_DOOR) nb_avoid[0][y][x] = 1; }
          nb_seed[0][endY][endX] = 1;
          nb_walk(p, u, WALK_SEEDED);
          for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_DISPATCH && of_room_reached(p, r)) ok = 1; }
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR) continue;
          int d0 = 0, other = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue; int k = RK_AT(nx, ny);
              if (k == RK_DISPATCH) d0 = 1; else if (k && k != RK_CHILL && k != RK_CUTHALL && k != RK_YARD) other = 1; }
          if (d0 && other) bad++; }
      s.can[SL_COLD] = ok && !bad;
      if (!ok) nb_note(NF_NORM, "the meat can't get from the line to dispatch through cold rooms");
      if (bad) { snprintf(m, sizeof m, "%d doors from dispatch into a warm room", bad); nb_note(NF_NORM, m); } }
    // CAMERAS
    { int blind = 0;
      for (int r = 1; r < p->nroom; r++) if ((pigs[r] || stunner[r]) && !cam[r]) blind++;
      s.can[SL_CAMERAS] = !blind; if (blind) { snprintf(m, sizeof m, "%d rooms with live pigs and no welfare camera", blind); nb_note(NF_NORM, m); } }
    #undef RK_AT
    return s;
}
#endif
