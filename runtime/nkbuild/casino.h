// nkbuild/casino.h — a CASINO (a 1990s Holland Casino), and the EYE IN THE SKY: watching through one-way glass.
// NOT shelf. Checks: nb_casino (below), access.h (the guests' seats and toilets, the bar, the staff), dark.h
// (EYE: seen without seeing who sees you).
//
// A box with no windows onto the street from the gaming floor (no daylight, no clocks: nothing tells you the
// time). Back (low y) to front (the street):
//   the BACK OF HOUSE: the security CONTROL room, the staff stair up to the catwalk, the staff room, the staff
//   wc, the COUNT ROOM, the CAGE (the cashiers: a hatch onto the floor), the bar's stock; a staff corridor
//   with the back door where the cash van stops | the GAMING FLOOR: gaming tables in rows, banks of slot
//   machines along the walls and down the middle, the bar along one side, a fire exit in the side wall |
//   the FOYER with the reception (ID: everyone registers, no one under 18), the cloakroom, the guest toilets
//   off the floor | the street.
// Above the gaming floor: a false ceiling (solid), and through it the CATWALK, a spine along the back with
// strips running out over the floor every 9 m, floored with ONE-WAY GLASS: from the catwalk an observer sees
// everything 4 m round a panel below; from the floor the panels are mirrors. Guests never reach it.
#ifndef NKBUILD_CASINO_H
#define NKBUILD_CASINO_H
#include <stdio.h>
#include "row.h"
#include "norms.h"
#include "dark.h"

typedef struct { int width; uint32_t seed; } CasinoLot;
static int cs_x1, cs_tables, cs_slots, cs_strips;   // (for tests)
enum { CS_YB = 1, CS_R0 = 2, CS_R1 = 5, CS_C0 = 7, CS_C1 = 8, CS_W9 = 9, CS_F0 = 10, CS_F1 = 29, CS_W30 = 30, CS_V0 = 31, CS_V1 = 36, CS_YF = 37, CS_H = 40 };

static int cs_room(Prefab *p, int kind, int u, int z, int pub) { int r = pf_room(p, kind, u, z); p->room[r].pub = pub; return r; }
static void cs_fill(Prefab *p, int r, int a, int y0, int b, int y1, int z, int mat) { for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, z, mat, r); }
static int cs_free(Prefab *p, int x, int y) { return pf_in(p, x, y, 0) && p->c[0][y][x].cell == NK_CELL_AIR && pf_thing_at(p, x, y, 0) < 0; }

static void casino_build(Prefab *p, const CasinoLot *L) {
    NbRng rng = { L->seed * 2654435761u + 191 }; NbRng *rg = &rng;
    int W = L->width < 50 ? 50 : L->width > 64 ? 64 : L->width, x1 = W - 2;
    const int mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mW = NK_MAT_OAK;
    nb_gen_reset();
    // VARIATION: mirrored (the cage and the bar on either side), the table rows' spacing, an island of slots
    int mirror = nb_pick(rg, 2), dy = 5 + nb_pick(rg, 2), island = nb_pick(rg, 2);
    pf_clear(p, W, CS_H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    cs_x1 = x1; cs_tables = cs_slots = cs_strips = 0;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_CASINO + 1;
    // ---- the shell (no windows from the floor), both storeys ----
    for (int z = 0; z < 2; z++) { gal_hwall(p, 1, x1, CS_YB, z, mB); gal_hwall(p, 1, x1, CS_YF, z, mB); gal_vwall(p, 1, CS_YB, CS_YF, z, mB); gal_vwall(p, x1, CS_YB, CS_YF, z, mB); }
    gal_hwall(p, 2, x1 - 1, CS_W9, 0, mB); gal_hwall(p, 2, x1 - 1, CS_W30, 0, mB);
    // ---- the back of house: rooms (rows 2..5), the staff corridor (7..8) ----
    int cageA = x1 - 17, cageB = x1 - 10, stA = x1 - 8;   // the cage touches the floor; the bar's stock beyond it
    gal_hwall(p, 2, cageA - 2, 6, 0, mB);
    int ctl = cs_room(p, RK_CONTROL, u, 0, 0), st0 = cs_room(p, RK_STAIR, u, 0, 0), sr = cs_room(p, RK_STAFF, u, 0, 0), swc = cs_room(p, RK_WC, u, 0, 0), cnt = cs_room(p, RK_COUNTROOM, u, 0, 0);
    int cage = cs_room(p, RK_CAGE, u, 0, 0), bst = cs_room(p, RK_STOCK, u, 0, 0), cor = cs_room(p, RK_HALL, u, 0, 0);
    cs_fill(p, ctl, 2, CS_R0, 9, CS_R1, 0, mC); cs_fill(p, st0, 11, CS_R0, 13, CS_R1, 0, mC); cs_fill(p, sr, 15, CS_R0, 22, CS_R1, 0, mW);
    cs_fill(p, swc, 24, CS_R0, 26, CS_R1, 0, mC); cs_fill(p, cnt, 28, CS_R0, cageA - 2, CS_R1, 0, mC);
    cs_fill(p, cage, cageA, CS_R0, cageB, CS_C1, 0, mC); cs_fill(p, bst, stA, CS_R0, x1 - 1, CS_C1, 0, mC);
    cs_fill(p, cor, 2, CS_C0, cageA - 2, CS_C1, 0, mC);
    for (int y = CS_R0; y <= CS_R1; y++) { pf_wall(p, 10, y, 0, mB); pf_wall(p, 14, y, 0, mB); pf_wall(p, 23, y, 0, mB); pf_wall(p, 27, y, 0, mB); }
    gal_vwall(p, cageA - 1, CS_R0, CS_C1, 0, mB); gal_vwall(p, cageB + 1, CS_R0, CS_C1, 0, mB);
    pf_door(p, 5, 6, 0, u, 0); pf_door(p, 12, 6, 0, u, 0); pf_door(p, 18, 6, 0, 0, 0); pf_door(p, 25, 6, 0, 0, 0);
    pf_door(p, (28 + cageA - 2) / 2, 6, 0, u, 0);                 // the count room: staff with the key
    pf_door(p, cageA - 1, 4, 0, u, 0);                            // count room <-> cage
    pf_door(p, 1, CS_C0, 0, u, 0);                                // the back door: the cash van, the staff
    pf_door(p, 20, CS_W9, 0, u, 0);                               // the dealers onto the floor
    pf_door(p, stA + 2, CS_YB, 0, u, 0);                          // the bar's deliveries
    gal_window(p, cageA + 3, CS_W9, 0); gal_window(p, cageA + 4, CS_W9, 0);   // the cage's hatch onto the floor
    pf_stair(p, 11, CS_R0, 0, 0, 1, st0);
    pf_thing(p, NB_FURN, NKP_FURN_DESK, 3, CS_R0, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 3, CS_R0 + 1, 0); pf_thing(p, NB_FURN, NKP_FURN_DESK, 6, CS_R0, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 6, CS_R0 + 1, 0);
    row_table(p, rg, sr, 0, 15, CS_R0, 22, CS_R1, 4); pf_thing(p, NB_FURN, NK_FURN_TAP, 22, CS_R0, 0); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, 21, CS_R0, 0);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, 24, CS_R0, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, 26, CS_R0, 0);
    pf_thing(p, NB_FURN, NKP_FURN_SAFE, 28, CS_R0, 0); pf_thing(p, NB_FURN, NK_FURN_TABLE, 28, CS_R0 + 2, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 28, CS_R0 + 3, 0);
    pf_thing(p, NB_FURN, NKP_FURN_SAFE, cageA, CS_R0, 0); pf_thing(p, NB_FURN, NKP_FURN_DESK, cageA + 3, CS_C1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, cageA + 3, CS_C1 - 1, 0);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ stA, CS_R0, 0, 3, 2 };
    pf_door(p, stA + 1, CS_W9, 0, u, 0);                          // the bar's stock -> behind the bar
    // ---- the gaming floor ----
    int fl = cs_room(p, RK_GAMING, u, 0, 1);
    cs_fill(p, fl, 2, CS_F0, x1 - 1, CS_F1, 0, mW);
    // the bar: the strip behind it (row 10, from the stock door to the wall), the counter in front, a flap
    for (int x = stA; x <= x1 - 2; x++) pf_thing(p, NB_FURN, NKP_FURN_BAR_COUNTER, x, CS_F0 + 1, 0);
    pf_thing(p, NB_FURN, NKP_FURN_CHECKOUT, x1 - 1, CS_F0 + 1, 0);
    pf_wall(p, stA - 1, CS_F0 + 1, 0, mB); pf_door(p, stA - 1, CS_F0, 0, u, 0);
    pf_thing(p, NB_FURN, NKP_FURN_BEER_TAP, stA + 2, CS_F0, 0); pf_thing(p, NB_FURN, NK_FURN_TAP, stA + 4, CS_F0, 0);
    for (int x = stA; x <= x1 - 3; x += 2) pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, CS_F0 + 2, 0);
    // slot banks: down the west wall, and (sometimes) an island
    for (int y = CS_F0 + 1; y <= CS_F1 - 1; y++) if (y != CS_F0 + 9) { pf_thing(p, NB_FURN, NKP_FURN_SLOT_MACHINE, 2, y, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 3, y, 0); cs_slots++; }
    if (island) for (int x = 8; x <= 17; x++) { pf_thing(p, NB_FURN, NKP_FURN_SLOT_MACHINE, x, CS_F1 - 3, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, CS_F1 - 2, 0); cs_slots++; }
    // the tables: rows across the middle, a dealer's side and three players
    for (int y = CS_F0 + 4; y <= CS_F1 - 5; y += dy) for (int x = island ? 22 : 8; x <= x1 - 6; x += 6) {
        if (!cs_free(p, x, y) || !cs_free(p, x, y - 1) || !cs_free(p, x - 1, y) || !cs_free(p, x + 1, y) || !cs_free(p, x, y + 1)) continue;
        pf_thing(p, NB_FURN, NKP_FURN_GAMING_TABLE, x, y, 0);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, y - 1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x - 1, y, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x + 1, y, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, y + 1, 0);
        cs_tables++; }
    pf_door(p, x1, (CS_F0 + CS_F1) / 2, 0, u, 0); pf_at(p, x1, (CS_F0 + CS_F1) / 2, 0)->flags |= NB_ESCAPE;   // the fire exit, alarmed
    // ---- the front: the foyer with the reception, the cloakroom, the guest toilets ----
    int fo = cs_room(p, RK_FOYER, u, 0, 1), ck = cs_room(p, RK_CLOAK, u, 0, 1), tl = cs_room(p, RK_TOILETS, u, 0, 1);
    int tA = x1 - 13;
    cs_fill(p, ck, 2, CS_V0, 12, CS_V1, 0, mC); cs_fill(p, fo, 14, CS_V0, tA - 2, CS_V1, 0, mC); cs_fill(p, tl, tA, CS_V0 + 3, x1 - 1, CS_V1, 0, mC);
    gal_vwall(p, 13, CS_W30, CS_YF, 0, mB); gal_vwall(p, tA - 1, CS_W30, CS_YF, 0, mB); gal_hwall(p, tA, x1 - 1, CS_V0 + 2, 0, mB);
    for (int k = 0; k < 4; k++) { int c0 = tA + 3 * k, wc = cs_room(p, RK_WC, u, 0, 1);
        cs_fill(p, wc, c0, CS_V0, c0 + 1, CS_V0 + 1, 0, mC); if (c0 + 2 <= x1 - 1) gal_vwall(p, c0 + 2, CS_V0, CS_V0 + 1, 0, mB);
        pf_door(p, c0, CS_V0 + 2, 0, 0, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, c0 + 1, CS_V0, 0); }
    for (int y = CS_V0; y <= CS_V0 + 1; y++) for (int x = tA + 12; x <= x1 - 1; x++) pf_wall(p, x, y, 0, mB);   // past the last cubicle
    for (int k = 0; k < 2; k++) pf_thing(p, NB_FURN, NKP_FURN_SINK, tA + 1 + 4 * k, CS_V1, 0);
    pf_door(p, tA + 6, CS_W30, 0, 0, 0);                          // the toilets, off the floor
    int dm = (14 + tA - 2) / 2;
    for (int k = 0; k < 2; k++) { pf_door(p, dm + k, CS_W30, 0, u, 1); pf_door(p, dm + k, CS_YF, 0, u, 1); pf_at(p, dm + k, CS_YF, 0)->flags |= NB_ESCAPE; pf_at(p, dm + k, CS_W30, 0)->flags |= NB_ESCAPE;
        if (p->nhours + 2 <= 64) { p->hours[p->nhours++] = (NbHours){ (int8_t)(dm + k), CS_W30, 0, 12, 3 }; p->hours[p->nhours++] = (NbHours){ (int8_t)(dm + k), CS_YF, 0, 12, 3 }; } }
    pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, dm - 3, CS_V0 + 1, 0);   // reception: show your ID (she stands)
    pf_door(p, 13, CS_V0 + 3, 0, 0, 0);                           // the cloakroom
    for (int y = CS_V0; y <= CS_V1; y++) pf_thing(p, NB_FURN, NKP_FURN_CLOTHES_RACK, 2, y, 0);
    pf_thing(p, NB_FURN, NKP_FURN_CHECKOUT, 6, CS_V0 + 3, 0);
    for (int x = 14; x <= tA - 2; x++) if (x < dm - 1 || x > dm + 2) gal_window(p, x, CS_YF, 0);   // the foyer's glass front
    // ---- above: the false ceiling, the catwalk with its one-way floor, the stair up ----
    int st1 = cs_room(p, RK_STAIR, u, 1, 0), cw = cs_room(p, RK_CATWALK, u, 1, 0);
    cs_fill(p, st1, 11, CS_R0, 13, CS_R1, 1, mC); pf_stair(p, 11, CS_R0, 0, 1, 1, st1);
    for (int y = CS_R0; y <= CS_R1; y++) { pf_wall(p, 10, y, 1, mB); pf_wall(p, 14, y, 1, mB); }
    gal_hwall(p, 2, x1 - 1, 6, 1, mB); pf_door(p, 12, 6, 1, u, 0);
    cs_fill(p, cw, 2, CS_C0, x1 - 1, CS_C1, 1, mC);                // the spine, along the back
    for (int y = CS_W9; y <= CS_F1; y++) for (int x = 2; x <= x1 - 1; x++) pf_wall(p, x, y, 1, mC);   // the false ceiling
    for (int c = 5; c <= x1 - 3; c += 9) {                          // the strips out over the floor, every 9 m, glass floored
        for (int y = CS_W9; y <= CS_F1; y++) for (int x = c; x <= c + 1; x++) { NbCell *k = pf_at(p, x, y, 1); k->cell = NK_CELL_AIR; pf_floor(p, x, y, 1, NKP_MAT_ONEWAY, cw); }
        pf_thing(p, NB_FURN, NKP_FURN_OBSERVER, c, CS_C1, 1); cs_strips++; }
    for (int y = CS_YB; y <= CS_YF; y++) for (int x = 1; x <= x1; x++) { NbCell *k = pf_at(p, x, y, 2); k->flags |= NB_FLOOR; k->floorMat = mC; }
    for (int y = CS_W30; y <= CS_YF; y++) for (int x = 2; x <= x1 - 1; x++) { NbCell *k = pf_at(p, x, y, 1); if (k->cell == NK_CELL_AIR) { k->flags |= NB_FLOOR; k->floorMat = mC; } }
    for (int y = CS_R0; y <= CS_R1; y++) for (int x = 2; x <= x1 - 1; x++) { NbCell *k = pf_at(p, x, y, 1); if (k->cell == NK_CELL_AIR && !k->room) { k->flags |= NB_FLOOR; k->floorMat = mC; } }
    for (int y = CS_R0; y <= CS_C1; y++) for (int x = cageA - 1; x <= x1 - 1; x++) { NbCell *k = pf_at(p, x, y, 1); if (k->cell == NK_CELL_AIR && !k->room) { k->flags |= NB_FLOOR; k->floorMat = mC; } }
    p->entX = dm; p->entY = CS_YF + 1;
    NB_GEN("%d tables, %d slots, %d catwalk strips; the cage %s%s", cs_tables, cs_slots, cs_strips, mirror ? "left" : "right", island ? ", an island of slots" : "");
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}

// ---------- CASINO norms (unitShop SHOP_CASINO) ----------
//   EYE        every gaming table and slot machine watched from the eye: through one-way glass (dark.h EYE)
//   UNSEEN     the eye out of the guests' reach (no guest reaches the catwalk or the control room) and out of
//              their sight (no ordinary window between a guest room and the catwalk, the control room or the
//              count room)
//   ID         every way onto the gaming floor passes the reception (everyone registers; no one under 18)
//   CAGE       guests reach the cage's hatch, never the cage or the count room
//   MONEY      from the count room the cash reaches the back door without crossing a guest room
//   NO DAY     no window from the gaming floor to the outside: no daylight, nothing tells the time (the
//              casino's own rule, the workplace norms' turned round)
//   ESCAPE     two independent ways out of the gaming floor
enum { CN_EYE, CN_UNSEEN, CN_ID, CN_CAGE, CN_MONEY, CN_NODAY, CN_ESCAPE, CN_COUNT };
static const char *cn_name(int c) { static const char *n[] = { "eye", "unseen", "ID", "cage", "money", "no daylight", "escape" }; return n[c]; }
typedef struct { int casinos, tables, slots, blind, can[CN_COUNT], need[CN_COUNT]; } NbCasinoScore;
static NbCasinoScore nb_casino(const Prefab *p) {
    NbCasinoScore s = { 0 };
    char m[96];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_CASINO + 1) u = k;
    if (!u) return s;
    s.casinos = 1; for (int c = 0; c < CN_COUNT; c++) s.need[c] = 1;
    int floor = 0, cage = 0, count = 0, recep = 0;
    for (int r = 1; r < p->nroom; r++) { if (p->room[r].unit != u) continue; int k = p->room[r].kind;
        if (k == RK_GAMING) floor = r; if (k == RK_CAGE) cage = r; if (k == RK_COUNTROOM) count = r; }
    for (int i = 0; i < p->nthing; i++) if (p->thing[i].type == NKP_FURN_INTAKE_DESK) { int r = p->c[p->thing[i].z][p->thing[i].y][p->thing[i].x].room; if (r && p->room[r].unit == u) recep = r; }
    // EYE
    nb_dark(p);
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->type != NKP_FURN_GAMING_TABLE && t->type != NKP_FURN_SLOT_MACHINE) continue;
        int seen = 0; for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, t->z) && (nb_darkmap[t->z][y][x] & DK_EYE)) seen = 1; }
        if (t->type == NKP_FURN_GAMING_TABLE) s.tables++; else s.slots++;
        if (!seen) s.blind++; }
    s.can[CN_EYE] = s.tables + s.slots > 0 && !s.blind;
    if (!s.can[CN_EYE]) { snprintf(m, sizeof m, "%d tables and machines out of the eye's sight", s.blind); nb_note(NF_NORM, m); }
    // UNSEEN: the guests (in opening hours) never reach the eye's rooms; no clear glass joins a guest room to them
    { memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 22; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
      int reach = 0, glass = 0;
      for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; if (p->room[r].unit != u || !(k == RK_CATWALK || k == RK_CONTROL || k == RK_COUNTROOM)) continue; if (of_room_reached(p, r)) reach = 1; }
      for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
          const NbCell *c = &p->c[z][y][x]; if (c->cell != NK_CELL_WINDOW || c->wallMat == NKP_MAT_ONEWAY) continue;
          int guest = 0, eye = 0; for (int d = 0; d < 4; d++) { if (!pf_in(p, x + dx[d], y + dy[d], z)) continue; int r = p->c[z][y + dy[d]][x + dx[d]].room; if (!r) continue; int k = p->room[r].kind;
              if (p->room[r].pub) guest = 1; if (k == RK_CATWALK || k == RK_CONTROL || k == RK_COUNTROOM) eye = 1; }
          if (guest && eye) glass = 1; }
      s.can[CN_UNSEEN] = !reach && !glass; if (!s.can[CN_UNSEEN]) nb_note(NF_NORM, reach ? "a guest can get to the eye" : "a clear window between the floor and the eye"); }
    // ID
    { int open = 0, past = 1;
      memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 22; nb_walk(p, 0, WALK_NO_PAY); open = floor && of_room_reached(p, floor);
      if (recep) { for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[z][y][x].room == recep) nb_avoid[z][y][x] = 1;
          nb_walk(p, 0, WALK_NO_PAY); past = of_room_reached(p, floor); }
      nb_hour = -1;
      s.can[CN_ID] = open && recep && !past; if (!s.can[CN_ID]) nb_note(NF_NORM, !open ? "the gaming floor shut at 22:00" : !recep ? "no reception" : "a way onto the floor past the reception"); }
    // CAGE: the hatch (a window of the cage onto the floor) reached, the cage and the count room not
    { memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 22; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
      int hatch = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_WINDOW || !nb_door_of(p, cage, x, y, 0)) continue;
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room == floor && nb_walked[0][ny][nx]) hatch = 1; } }
      int inside = (cage && of_room_reached(p, cage)) || (count && of_room_reached(p, count));
      s.can[CN_CAGE] = cage && hatch && !inside; if (!s.can[CN_CAGE]) nb_note(NF_NORM, !cage ? "no cage" : !hatch ? "no hatch from the floor to the cage" : "a guest can get into the cage or the count room"); }
    // MONEY: from the count room to the outside, staff key, no guest room crossed
    { int ok = 0;
      if (count) { memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
              if (r == count && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1; if (r && p->room[r].pub) nb_avoid[z][y][x] = 1; }
          nb_walk(p, u, WALK_SEEDED);
          for (int y = 0; y < p->h && !ok; y++) for (int x = 0; x < p->w && !ok; x++) if (nb_walked[0][y][x] && !p->c[0][y][x].room && p->c[0][y][x].cell == NK_CELL_AIR && (x == 0 || y == 0 || x == p->w - 1 || y == p->h - 1)) ok = 1; }
      s.can[CN_MONEY] = ok; if (!ok) nb_note(NF_NORM, "the cash leaves only across the gaming floor"); }
    // NO DAY: no glass from the floor to the open air
    { int day = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_WINDOW) continue;
          int fl = 0, out = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) { out = 1; continue; } int r = p->c[0][ny][nx].room;
              if (r == floor) fl = 1; if (!r && p->c[0][ny][nx].cell == NK_CELL_AIR) out = 1; }
          if (fl && out) day = 1; }
      s.can[CN_NODAY] = !day; if (day) nb_note(NF_NORM, "daylight on the gaming floor"); }
    // ESCAPE
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want); if (floor) want[floor] = 1;
      int why, n, bad = nb_escape_rooms(p, want, 1, 0, &why, &n); s.can[CN_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "the gaming floor: %d way%s out in a fire (2 needed)", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) nb_note(NF_NORM, "the gaming floor: both ways out pass the same door"); }
    return s;
}
#endif
