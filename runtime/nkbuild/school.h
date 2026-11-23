// nkbuild/school.h — a 1990s Dutch PRIMARY SCHOOL (basisschool, groups 1-8, ages 4-12). NOT shelf.
// Checks: norms.h nb_school (the school's own norms) and access.h (the staff: wc, water, a seat).
//
// One school (SHOP_SCHOOL): the teachers hold its key; the pupils are the public of school hours.
// A stream is eight groups: groups 1-2 (the kleuters, the infants) share two rooms, groups 3-8 have a
// classroom each. One stream builds one storey; two streams build two (and two stairs).
//
// Plan (y: the schoolyard north, the street south):
//   the SCHOOLYARD, fenced: the infants' own yard (fenced apart) | the big playground (a gate in the fence)
//   north row: the INFANTS' wing (two rooms a pair, their toilets between, each a door onto their yard) |
//     a PASSAGE to the playground door | CLASSROOMS (windows onto the yard, tables of the class in rows)
//   the HALL: a corridor that widens into the AULA at the front door
//   south row: the infants' MOTOR-PLAY ROOM (speellokaal) | the teachers' room, the head's office, the
//     staff wc | the AULA | the pupils' toilets, the caretaker's store | the LIBRARY
//   east: the GYM (single storey) with two changing rooms (showers), its own door for the evening clubs
// Hours: the front door 8-16, the playground's gate only 8-9 (fenced in at break), the doors out to
// the yards 8-16.
#ifndef NKBUILD_SCHOOL_H
#define NKBUILD_SCHOOL_H
#include <stdio.h>
#include "galerij.h"

typedef struct { int streams; uint32_t seed; } SchoolLot;
static int sc_spare, sc_classes, sc_nurseries, sc_pupils, sc_kleuters, sc_toilets, sc_teachers;
static int sc_yN, sc_yS, sc_gx0, sc_x0, sc_x1, sc_ax0, sc_ax1, sc_kEnd, sc_px0, sc_gateX, sc_gateY;   // (for tests)

static void sc_hours(Prefab *p, int x, int y, int z, int o, int c) { if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ x, y, z, o, c }; }
static int sc_room(Prefab *p, int kind, int u, int z, int pub) { int r = pf_room(p, kind, u, z); p->room[r].pub = pub; return r; }
static void sc_fill(Prefab *p, int r, int z, int a, int y0, int b, int y1, int mat) { for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, z, mat, r); }

// a classroom x a..b, its window wall on row yw, the room running dir (+1 / -1) from it for 7 rows, its door
// in the corridor wall (row yw + 8 dir). Tables in two rows, a chair on either side: 28 pupils (a nursery 24),
// the teacher's desk at the far end. A nursery has its door out to the infants' yard.
#define SC_R(d) (yw + dir * (d))
static int sc_class(Prefab *p, int u, int z, int a, int b, int yw, int dir, int nursery) {
    int r = sc_room(p, nursery ? RK_NURSERY : RK_CLASSROOM, u, z, 1);
    for (int d = 1; d <= 7; d++) for (int x = a; x <= b; x++) pf_floor(p, x, SC_R(d), z, NK_MAT_OAK, r);
    for (int x = a; x <= b; x++) gal_window(p, x, SC_R(0), z);
    pf_door(p, a + 4, SC_R(8), z, 0, 0);
    int n = nursery ? 6 : 7;
    for (int i = 0; i < n; i++) {
        int x = a + 1 + i;
        pf_thing(p, NB_FURN, NK_FURN_TABLE, x, SC_R(2), z); pf_thing(p, NB_FURN, NK_FURN_TABLE, x, SC_R(5), z);
        for (int d = 1; d <= 6; d += (d == 1 || d == 4) ? 2 : 1) if (d != 2 && d != 5) pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, SC_R(d), z);
    }
    pf_thing(p, NB_FURN, NKP_FURN_DESK, b, SC_R(4), z);   // the teacher's (a chair by a desk would read as a guest seat at no table)
    if (nursery) { pf_door(p, b, SC_R(0), z, u, 1); pf_at(p, b, SC_R(0), z)->flags |= NB_ESCAPE; sc_hours(p, b, SC_R(0), z, 8, 16); sc_nurseries++; sc_kleuters += 24; }
    else { sc_classes++; sc_pupils += 28; }
    return r;
}

static void school_build(Prefab *p, const SchoolLot *L) {
    NbRng rng = { L->seed * 2654435761u + 83 }; NbRng *rg = &rng;
    int s = L->streams < 1 ? 1 : L->streams > 2 ? 2 : L->streams, F = s;
    const int mB = NK_MAT_BRICK;
    nb_gen_reset();
    // VARIATION: the yard's depth, the aula off centre, the staff on the west or the east side of it, the gate's place
    int pdx = nb_pick(rg, 3) * 2, staffEast = nb_pick(rg, 2), gateTop = nb_pick(rg, 2);
    // ---- the ground floor's north row decides the width ----
    int x0 = 1, x = x0 + 1, nG = s == 1 ? 6 : 5;
    int kA[2], kB[2];
    for (int k = 0; k < s; k++) { kA[k] = x; kB[k] = x + 13; x += 23; }
    int kEnd = x - 1, px0 = x, px1 = x + 2; x += 4;
    int cA[8]; for (int i = 0; i < nG; i++) { cA[i] = x; x += 10; }
    int gx0 = x, x1 = gx0 + 16, W = x1 + 2;
    // ... and the classrooms the yard's depth: 3 m2 a pupil on the playground, 3 a kleuter in theirs
    int rooms = nG + (s == 2 ? (gx0 - 2 - 8 - (x0 + 1)) / 10 + 1 + 1 : 0);
    int dPl = (3 * 28 * rooms + (x1 - 1 - kEnd) - 1) / (x1 - 1 - kEnd), dKl = (3 * 24 * 2 * s + (kEnd - 1 - x0) - 1) / (kEnd - 1 - x0);
    int PD = (dPl > dKl ? dPl : dKl); if (PD < 12) PD = 12; PD += pdx;
    const int yF0 = 1, yN = yF0 + PD + 1, yC0 = yN + 9, yC1 = yN + 11, ySo = yN + 12, yS = yN + 20, H = yS + 5;
    pf_clear(p, W, H, F + 1);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    sc_spare = 0; sc_classes = sc_nurseries = sc_pupils = sc_kleuters = sc_toilets = 0;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_SCHOOL + 1;
    int shift = nb_vary ? nb_rnd(rg, 13) - 6 : 0, ax0 = (x0 + 1 + gx0 - 2) / 2 - 7 + shift, ax1 = ax0 + 13;
    sc_yN = yN; sc_yS = yS; sc_gx0 = gx0; sc_x0 = x0; sc_x1 = x1; sc_ax0 = ax0; sc_ax1 = ax1; sc_kEnd = kEnd; sc_px0 = px0;
    sc_teachers = 8 * s + 2;
    for (int z = 0; z < F; z++) {
        int xe = z == 0 ? x1 : gx0 - 1;   // the gym is one storey
        gal_hwall(p, x0, xe, yN, z, mB); gal_hwall(p, x0, xe, yS, z, mB);
        gal_vwall(p, x0, yN, yS, z, mB); gal_vwall(p, xe, yN, yS, z, mB);
        gal_hwall(p, x0, gx0 - 1, yN + 8, z, mB); gal_hwall(p, x0, gx0 - 1, ySo, z, mB);
        // the hall: the corridor (+ the passage and the aula on the ground floor)
        int hall = sc_room(p, RK_HALL, u, z, 1);
        sc_fill(p, hall, z, x0 + 1, yC0, gx0 - 2, yC1, NKP_MAT_CONCRETE);
        // ---- the north row ----
        if (z == 0) {
            for (int k = 0; k < s; k++) {   // an infants' pair: two rooms, their toilets between
                sc_class(p, u, 0, kA[k], kA[k] + 8, yN, 1, 1); sc_class(p, u, 0, kB[k], kB[k] + 8, yN, 1, 1);
                int t0 = kA[k] + 10, wc = sc_room(p, RK_WC, u, 0, 1);
                for (int d = 1; d <= 7; d++) { pf_wall(p, kA[k] + 9, yN + d, 0, mB); pf_wall(p, kA[k] + 12, yN + d, 0, mB); pf_wall(p, kB[k] + 9, yN + d, 0, mB); }
                sc_fill(p, wc, 0, t0, yN + 1, t0 + 1, yN + 7, NKP_MAT_CONCRETE);
                pf_door(p, kA[k] + 9, yN + 6, 0, 0, 0); pf_door(p, kA[k] + 12, yN + 6, 0, 0, 0);
                pf_thing(p, NB_FURN, NK_FURN_TOILET, t0, yN + 1, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, t0, yN + 2, 0);
                pf_thing(p, NB_FURN, NK_FURN_TOILET, t0, yN + 3, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, t0 + 1, yN + 1, 0);
                pf_thing(p, NB_FURN, NKP_FURN_SINK, t0 + 1, yN + 3, 0); sc_toilets += 4;
            }
            sc_fill(p, hall, 0, px0, yN + 1, px1, yN + 8, NKP_MAT_CONCRETE);   // the passage, open to the corridor
            pf_wall(p, px1 + 1, yN + 1, 0, mB); for (int d = 1; d <= 7; d++) pf_wall(p, px1 + 1, yN + d, 0, mB);
            pf_door(p, px0 + 1, yN, 0, u, 1); pf_at(p, px0 + 1, yN, 0)->flags |= NB_ESCAPE; sc_hours(p, px0 + 1, yN, 0, 8, 16);
            for (int i = 0; i < nG; i++) { sc_class(p, u, 0, cA[i], cA[i] + 8, yN, 1, 0); for (int d = 1; d <= 7; d++) pf_wall(p, cA[i] + 9, yN + d, 0, mB); }
        } else {    // upstairs: the rest of the classrooms, then the library rooms
            int need = 6 * s - nG - 1;   // (the room over the aula takes one)
            for (int a = x0 + 1; a + 8 <= gx0 - 2; a += 10) {
                sc_class(p, u, z, a, a + 8, yN, 1, 0);   // past the groups: spare classrooms (falling rolls in the 1990s)
                if (need > 0) need--; else sc_spare++;
                for (int d = 1; d <= 7; d++) pf_wall(p, a + 9, yN + d, z, mB);
            }
        }
        // ---- the south row: outward from the aula ----
        if (z == 0) {
            sc_fill(p, hall, 0, ax0, ySo, ax1, yS - 1, NKP_MAT_CONCRETE);
            for (int y = ySo; y <= yS; y++) { pf_wall(p, ax0 - 1, y, 0, mB); pf_wall(p, ax1 + 1, y, 0, mB); }
            for (int xx = ax0; xx <= ax1; xx++) gal_window(p, xx, yS, 0);
            int fd = (ax0 + ax1) / 2; pf_door(p, fd, yS, 0, u, 1); pf_at(p, fd, yS, 0)->flags |= NB_ESCAPE; sc_hours(p, fd, yS, 0, 8, 16);
            pf_thing(p, NB_FURN, NKP_FURN_BENCH, ax0 + 1, yS - 2, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, ax1 - 1, yS - 2, 0);
        } else {    // over the aula: a classroom, a wide one
            for (int y = ySo; y <= yS; y++) { pf_wall(p, ax0 - 1, y, z, mB); pf_wall(p, ax1 + 1, y, z, mB); }
            sc_class(p, u, z, ax0, ax1, yS, -1, 0);
        }
        for (int side = 0; side < 2; side++) {   // 0 = west of the aula, 1 = east
            int c = side ? ax1 + 1 : ax0 - 1, end = side ? gx0 - 2 : x0 + 1;
            int staffHere = (side == 1) == staffEast;
            int a_, b_;
            int kinds[6], ws[6], n = 0;
            if (s == 2) { kinds[n] = RK_STAIR; ws[n++] = 3; }
            if (z == 0 && staffHere) { kinds[n] = RK_OFFICE; ws[n++] = 4; kinds[n] = RK_STAFF; ws[n++] = 12; kinds[n] = -RK_WC; ws[n++] = 3; }
            int pupilsZ = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].z == z && p->room[r].kind == RK_CLASSROOM) pupilsZ += 28;
            int bw = ((pupilsZ + 14) / 15 + 1) / 2; if (bw < 3) bw = 3;
            if (z == 0 ? !staffHere : side == 1) { kinds[n] = RK_WC; ws[n++] = bw; kinds[n] = RK_WC; ws[n++] = bw; if (z == 0) { kinds[n] = RK_STORAGE; ws[n++] = 4; } }
            for (int i = 0; i <= n; i++) {
                int k = i < n ? kinds[i] : (z == 0 && side == staffEast ? RK_GYM : RK_LIBRARY);   // the leftover: the motor-play room on the staff side
                if (i < n) { if (side) { a_ = c + 1; b_ = c + ws[i]; c = b_ + 1; } else { b_ = c - 1; a_ = c - ws[i]; c = a_ - 1; } } else { if (side) { a_ = c + 1; b_ = end; } else { a_ = end; b_ = c - 1; } }
                if (b_ < a_) break;
                int pub = k == RK_WC || k == RK_GYM || k == RK_LIBRARY || k == RK_STAIR, kk = k < 0 ? -k : k;
                int r = sc_room(p, kk, u, z, pub && k > 0);
                sc_fill(p, r, z, a_, ySo + 1, b_, yS - 1, kk == RK_STAIR || kk == RK_WC || kk == RK_STORAGE ? NKP_MAT_CONCRETE : NK_MAT_OAK);
                if (i < n) for (int y = ySo; y <= yS; y++) pf_wall(p, side ? b_ + 1 : a_ - 1, y, z, mB);
                int dx = kk == RK_STAIR ? a_ + 2 : (a_ + b_) / 2, lock = (kk == RK_OFFICE || kk == RK_STAFF || k == -RK_WC || kk == RK_STORAGE) ? u : 0;
                pf_door(p, dx, ySo, z, lock, 0);
                if (kk != RK_STAIR && kk != RK_WC && kk != RK_STORAGE) for (int xx = a_; xx <= b_; xx++) gal_window(p, xx, yS, z);
                if (kk == RK_STAIR) pf_stair(p, a_, ySo + 1, 0, z, F - 1, r);
                else if (kk == RK_OFFICE) { pf_thing(p, NB_FURN, NKP_FURN_DESK, a_ + 1, yS - 2, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a_ + 1, yS - 3, z); pf_thing(p, NB_FURN, NKP_FURN_SHELF, b_, ySo + 1, z); }
                else if (kk == RK_STAFF) {   // a seat at the table for every teacher, the coffee corner
                    int t = (sc_teachers + 1) / 2;
                    for (int j = 0; j < t; j++) { int tx = a_ + 1 + j; pf_thing(p, NB_FURN, NK_FURN_TABLE, tx, ySo + 4, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx, ySo + 3, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx, ySo + 5, z); }
                    pf_thing(p, NB_WS, NK_WS_COUNTER, b_, yS - 1, z); pf_thing(p, NB_FURN, NK_FURN_TAP, b_ - 1, yS - 1, z); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, a_, yS - 1, z);
                }
                else if (k == -RK_WC) { pf_thing(p, NB_FURN, NK_FURN_TOILET, a_, yS - 1, z); pf_thing(p, NB_FURN, NKP_FURN_SINK, b_, yS - 1, z); }
                else if (kk == RK_WC) {      // the pupils' toilets: a row along the back wall, two sinks
                    for (int xx = a_; xx <= b_; xx++) { pf_thing(p, NB_FURN, NK_FURN_TOILET, xx, yS - 1, z); sc_toilets++; }
                    pf_thing(p, NB_FURN, NKP_FURN_SINK, a_, ySo + 3, z); if (b_ > a_) pf_thing(p, NB_FURN, NKP_FURN_SINK, b_, ySo + 3, z);
                }
                else if (kk == RK_STORAGE) { if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ a_, yS - 2, z, b_ - a_ + 1, 1 }; }
                else if (kk == RK_GYM) { pf_thing(p, NB_FURN, NKP_FURN_BENCH, a_, yS - 1, z); pf_thing(p, NB_FURN, NKP_FURN_BENCH, b_, yS - 1, z); }
                else if (kk == RK_LIBRARY) {
                    for (int xx = a_; xx <= b_; xx++) if (xx != dx) pf_thing(p, NB_FURN, NKP_FURN_SHELF, xx, ySo + 1, z);
                    for (int j = 0; j + 1 < (b_ - a_) / 2 && j < 4; j++) { int tx = a_ + 1 + j * 2; pf_thing(p, NB_FURN, NK_FURN_TABLE, tx, yS - 3, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx, yS - 2, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx, yS - 4, z); }
                }
            }
        }
    }
    // ---- the gym (ground floor, east) ----
    { int g = sc_room(p, RK_GYM, u, 0, 1);
      gal_vwall(p, gx0 - 1, yN, yS, 0, mB);
      sc_fill(p, g, 0, gx0, yN + 1, x1 - 1, yN + 12, NK_MAT_OAK);
      gal_hwall(p, gx0, x1 - 1, yN + 13, 0, mB);
      for (int xx = gx0; xx <= x1 - 1; xx++) gal_window(p, xx, yN, 0);
      pf_door(p, gx0 - 1, yN + 10, 0, 0, 0);                                              // from the corridor
      pf_door(p, x1, yN + 6, 0, u, 0); pf_at(p, x1, yN + 6, 0)->flags |= NB_ESCAPE;      // the clubs' door (evenings)
      for (int k = 0; k < 2; k++) {
          int a = k ? gx0 + 8 : gx0, b = k ? x1 - 1 : gx0 + 6, cr = sc_room(p, RK_CHANGING, u, 0, 1);
          sc_fill(p, cr, 0, a, yN + 14, b, yS - 1, NKP_MAT_CONCRETE);
          pf_door(p, a + 3, yN + 13, 0, 0, 0);
          pf_thing(p, NB_FURN, NKP_FURN_SHOWER, a, yS - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_SHOWER, a + 1, yS - 1, 0);
          pf_thing(p, NB_FURN, NK_FURN_TOILET, b, yS - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, b, yS - 3, 0);
          pf_thing(p, NB_FURN, NKP_FURN_BENCH, a, yN + 15, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, a + 1, yN + 15, 0);
      }
      gal_vwall(p, gx0 + 7, yN + 14, yS - 1, 0, mB);
      pf_thing(p, NB_FURN, NKP_FURN_BENCH, gx0 + 1, yN + 2, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, x1 - 2, yN + 2, 0); }
    // ---- the schoolyard: fenced; the infants' yard fenced apart; the gate ----
    { int ky = sc_room(p, RK_PLAYGROUND, u, 0, 1), pl = sc_room(p, RK_PLAYGROUND, u, 0, 1);
      for (int y = yF0 + 1; y < yN; y++) for (int xx = x0 + 1; xx < x1; xx++) if (xx != kEnd) pf_at(p, xx, y, 0)->room = xx < kEnd ? ky : pl;
      for (int xx = x0; xx <= x1; xx++) pf_set(p, xx, yF0, 0, NKP_CELL_RAILING, NK_MAT_IRON);
      for (int y = yF0; y < yN; y++) { pf_set(p, x0, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, x1, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, kEnd, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); }
      int gxx = gateTop ? x1 - 6 : x1, gyy = gateTop ? yF0 : yF0 + PD / 2;
      pf_door(p, gxx, gyy, 0, u, 1); sc_hours(p, gxx, gyy, 0, 8, 9); sc_gateX = gxx; sc_gateY = gyy;
      if (p->npile < NB_MAXPILE) { p->pile[p->npile] = (NbPile){ x0 + 3, yF0 + 2, 0, 4, 3, 1 }; p->pile[p->npile].item[0] = NK_ITEM_SAND; p->npile++; }   // the infants' sandpit
      pf_thing(p, NB_FURN, NKP_FURN_BENCH, x0 + 2, yN - 2, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, kEnd + 2, yN - 2, 0);
      for (int xx = kEnd + 4; xx < x1 - 2; xx += 12) pf_thing(p, NB_FURN, NKP_FURN_BENCH, xx, yF0 + 1, 0); }
    // the bikes on the forecourt, the roofs
    for (int xx = x0 + 2; xx < x1 - 1; xx += 2) if (xx < ax0 - 1 || xx > ax1 + 1) pf_thing(p, NB_FURN, NKP_FURN_BIKE_RACK, xx, yS + 2, 0);
    for (int y = yN; y <= yS; y++) for (int xx = x0; xx <= x1; xx++) { int zr = xx >= gx0 - 1 ? 1 : F; NbCell *c = pf_at(p, xx, y, zr); if (c->cell == NK_CELL_AIR) { c->flags |= NB_FLOOR; c->floorMat = NKP_MAT_CONCRETE; } }
    p->entX = (ax0 + ax1) / 2; p->entY = yS + 1;
    NB_GEN("%d stream%s: %d infants' rooms, %d classrooms (%d spare); the yard %d m deep, the aula %s, the staff %s of it, the gate %s; %d pupils",
           s, s == 1 ? "" : "s", sc_nurseries, sc_classes, sc_spare, PD, shift < -2 ? "left of centre" : shift > 2 ? "right of centre" : "central", staffEast ? "east" : "west", gateTop ? "at the back" : "at the side", sc_pupils + sc_kleuters);
    pf_finish(p);
}
#undef SC_R
#endif
