// nkbuild/police.h — a 1990s Dutch POLICE STATION (a politiebureau of a basiseenheid), two storeys. NOT shelf.
// Checks: norms.h nb_police (the desk, the report rooms, the back way in, unseen, the cells, the custody
// block, the interviews, the airing yard, escape, the weapons room), access.h (the staff: toilets, water,
// a table) and the workplace norms.
//
// Three people the plan keeps apart: the PUBLIC (a victim reporting a burglary, someone asking the way),
// the ARRESTED (brought in by van, booked at the custody desk, held, questioned) and the STAFF who move
// between them. Back (the alley, low y) to front (the street, high y):
//   the alley | the CUSTODY BLOCK: the GARAGE (the van drives in, the gate shuts: the sally port), the
//   CELLS in a row along the back wall, the CELL CORRIDOR, then the CUSTODY DESK (every way in or out of the
//   block passes it), two INTERVIEW ROOMS either side of the OBSERVATION room (one-way glass into each), the
//   forensic doctor's room (7 cells), the walled AIRING YARD |
//   the STAFF CORRIDOR (a side door) | the CHANGING ROOM with the WEAPONS ROOM behind it, the staff wc, the
//   staff passage with the stair, the FRONT OFFICE (behind the counter window), a second stair |
//   the REPORT ROOMS (a door from the hall for the victim, one from the staff passage for the officer),
//   the HALL with the front desk, benches and a public wc | the street.
// Upstairs: the team room (the briefing), the detectives, the canteen, the archive, the chief, a wc.
// Doors: the cell doors and the custody block's are STAFF-RELEASE (opened centrally in a fire), the staff
// corridor's side door and the hall's front door have panic bars.
#ifndef NKBUILD_POLICE_H
#define NKBUILD_POLICE_H
#include <stdio.h>
#include "row.h"

typedef struct { int cells; uint32_t seed; } PoliceLot;
static int po_x1, po_cells, po_interviews, po_doctor, po_h24, po_ax0;   // (po_*: for tests)

static int po_room(Prefab *p, int kind, int u, int z, int pub) { int r = pf_room(p, kind, u, z); p->room[r].pub = pub; return r; }
static void po_fill(Prefab *p, int r, int a, int y0, int b, int y1, int z, int mat) { for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, z, mat, r); }
static void po_door(Prefab *p, int x, int y, int z, int lock, int flags) { pf_door(p, x, y, z, lock, 0); pf_at(p, x, y, z)->flags |= flags; }

static void police_build(Prefab *p, const PoliceLot *L) {
    NbRng rng = { L->seed * 2246822519u + 61 }; NbRng *rg = &rng;
    int nc = L->cells < 6 ? 6 : L->cells > 7 ? 7 : L->cells;   // an eighth cell would put the far door past the rounds' 30 m (nb_police CELLS)
    const int mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mW = NK_MAT_OAK, H = 40, YB = 3, YF = 36;
    nb_gen_reset();
    // VARIATION: mirrored (the garage left or right), the cells, a 24-hour desk (a district's main station)
    // or 8-22, the front door's place along the hall
    int mirror = nb_pick(rg, 2), h24 = nb_pick(rg, 2), x1 = 8 + 4 * nc, W = x1 + 2, AX0 = x1 - 5;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    po_x1 = x1; po_cells = nc; po_interviews = 0; po_doctor = 0; po_h24 = h24; po_ax0 = AX0;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_POLICE + 1;
    const int REL = NB_STAFFREL;
    // ---- the shell, both storeys ----
    for (int z = 0; z < 2; z++) { gal_hwall(p, 1, x1, YB, z, mB); gal_hwall(p, 1, x1, YF, z, mB); gal_vwall(p, 1, YB, YF, z, mB); gal_vwall(p, x1, YB, YF, z, mB); }
    // ================= the custody block (rows 4..15) =================
    // the garage: the van drives in from the alley, the gate shuts behind it
    int gar = po_room(p, RK_GARAGE, u, 0, 0);
    po_fill(p, gar, 2, 4, 7, 15, 0, mC);
    gal_vwall(p, 8, YB, 16, 0, mB);
    po_door(p, 4, YB, 0, u, REL); po_door(p, 5, YB, 0, u, REL);
    pf_thing(p, NB_FURN, NKP_FURN_CAR, 4, 9, 0);
    // the cells along the back wall, the cell corridor
    for (int i = 0; i < nc; i++) {
        int a = 9 + 4 * i, r = po_room(p, RK_CELL, u, 0, 0);
        po_fill(p, r, a, 4, a + 2, 6, 0, mC);
        if (i < nc - 1) gal_vwall(p, a + 3, 4, 6, 0, mB);
        pf_thing(p, NB_FURN, NK_FURN_PLANK_BED, a, 4, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, a + 2, 4, 0);
    }
    gal_hwall(p, 9, x1 - 1, 7, 0, mB);
    for (int i = 0; i < nc; i++) po_door(p, 10 + 4 * i, 7, 0, u, REL);
    int cc = po_room(p, RK_CELLBLOCK, u, 0, 0);
    po_fill(p, cc, 9, 8, x1 - 1, 9, 0, mC);
    gal_hwall(p, 9, x1 - 1, 10, 0, mB); gal_hwall(p, 1, x1, 16, 0, mB);
    // the custody desk: the garage's inner door, the cell corridor, the staff corridor; all pass the desk
    int cd = po_room(p, RK_CUSTODY, u, 0, 0);
    po_fill(p, cd, 9, 11, 14, 15, 0, mC); gal_vwall(p, 15, 11, 15, 0, mB);
    po_door(p, 8, 13, 0, u, REL); po_door(p, 13, 10, 0, u, REL); po_door(p, 12, 16, 0, u, NB_ESCAPE);
    pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, 11, 12, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 11, 11, 0);
    pf_thing(p, NB_FURN, NKP_FURN_SHELF, 9, 15, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, 14, 15, 0);
    // the interview rooms (a table, the suspect, the lawyer, two detectives), the forensic doctor
    // two interview rooms (3 m) either side of the OBSERVATION room: one-way glass into each, an observer's
    // post behind it (the detectives watch the interview; the suspect sees a mirror)
    int k = 0, wx = 15;
    for (; k < 2; k++) {
        int a = k ? 23 : 16, r = po_room(p, RK_INTERVIEW, u, 0, 0);
        po_fill(p, r, a, 11, a + 2, 15, 0, mC); gal_vwall(p, a + 3, 11, 15, 0, mB); wx = a + 3;
        po_door(p, a + 1, 10, 0, u, REL);
        pf_thing(p, NB_FURN, NK_FURN_TABLE, a + 1, 12, 0); pf_thing(p, NB_FURN, NK_FURN_TABLE, a + 1, 13, 0);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, a, 12, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a, 13, 0);
        pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 2, 12, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 2, 13, 0);
    }
    { int ob = po_room(p, RK_OBSERVATION, u, 0, 0);
      po_fill(p, ob, 20, 11, 21, 15, 0, mC); gal_vwall(p, 22, 11, 15, 0, mB); po_door(p, 20, 10, 0, u, REL);
      for (int y = 12; y <= 13; y++) { pf_set(p, 19, y, 0, NK_CELL_WINDOW, NKP_MAT_ONEWAY); pf_set(p, 22, y, 0, NK_CELL_WINDOW, NKP_MAT_ONEWAY); }
      pf_thing(p, NB_FURN, NKP_FURN_OBSERVER, 20, 12, 0); pf_thing(p, NB_FURN, NKP_FURN_OBSERVER, 21, 13, 0); }
    po_interviews = k;
    if (AX0 - 2 - wx >= 3) {   // the leftover (7 cells): the forensic doctor's room
        int r = po_room(p, RK_EXAM, u, 0, 0); po_doctor = 1;
        po_fill(p, r, wx + 1, 11, AX0 - 2, 15, 0, mC); po_door(p, wx + 2, 10, 0, u, REL);
        pf_thing(p, NB_FURN, NKP_FURN_COUCH, wx + 1, 14, 0); pf_thing(p, NB_FURN, NKP_FURN_COUCH, wx + 1, 15, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, AX0 - 2, 11, 0);
    } else for (int y = 11; y <= 15; y++) for (int x = wx + 1; x <= AX0 - 2; x++) pf_wall(p, x, y, 0, mB);
    // the airing yard: walled, open to the sky
    int ay = po_room(p, RK_YARD, u, 0, 0);
    for (int y = 11; y <= 15; y++) for (int x = AX0; x <= x1 - 1; x++) pf_at(p, x, y, 0)->room = ay;
    gal_vwall(p, AX0 - 1, 10, 16, 0, mB);
    po_door(p, AX0 + 1, 10, 0, u, REL);
    pf_thing(p, NB_FURN, NKP_FURN_BENCH, x1 - 1, 13, 0);
    // ================= the staff corridor (rows 17..18) =================
    int sc = po_room(p, RK_HALL, u, 0, 0);
    po_fill(p, sc, 2, 17, x1 - 1, 18, 0, mC);
    po_door(p, x1, 17, 0, u, NB_ESCAPE);                                   // the staff's side door
    gal_hwall(p, 1, x1, 19, 0, mB);
    // ================= the front (rows 20..35) =================
    // the changing room, the weapons room behind it, the staff wc
    int ch = po_room(p, RK_CHANGING, u, 0, 0), arm = po_room(p, RK_ARMOURY, u, 0, 0), swc = po_room(p, RK_WC, u, 0, 0);
    po_fill(p, ch, 2, 20, 10, 26, 0, mW); po_fill(p, arm, 2, 28, 5, 35, 0, mC); po_fill(p, swc, 7, 28, 10, 35, 0, mC);
    gal_vwall(p, 11, 19, YF, 0, mB); gal_hwall(p, 2, 10, 27, 0, mB); gal_vwall(p, 6, 28, 35, 0, mB);
    pf_door(p, 6, 19, 0, 0, 0); po_door(p, 3, 27, 0, u, 0); pf_door(p, 8, 27, 0, 0, 0);
    for (int y = 21; y <= 25; y++) { pf_thing(p, NB_FURN, NKP_FURN_LOCKER, 2, y, 0); pf_thing(p, NB_FURN, NKP_FURN_LOCKER, 10, y, 0); }
    pf_thing(p, NB_FURN, NKP_FURN_BENCH, 6, 23, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, 6, 24, 0);
    for (int y = 29; y <= 34; y++) { pf_thing(p, NB_FURN, NKP_FURN_LOCKER, 2, y, 0); pf_thing(p, NB_FURN, NKP_FURN_SHELF, 5, y, 0); }
    pf_thing(p, NB_FURN, NK_FURN_TOILET, 7, 35, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, 10, 35, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, 10, 29, 0); pf_thing(p, NB_FURN, NKP_FURN_SHOWER, 7, 30, 0);
    for (int y = 21; y <= 25; y += 2) gal_window(p, 1, y, 0);
    // the staff passage with stair A (rows 20..35, x 12..14)
    int sp = po_room(p, RK_HALL, u, 0, 0);
    po_fill(p, sp, 12, 20, 14, 35, 0, mC); gal_vwall(p, 15, 19, YF, 0, mB);
    pf_door(p, 13, 19, 0, 0, 0);
    pf_stair(p, 12, 20, 0, 0, 1, sp);
    // the front office behind the counter window, stair B
    int fo = po_room(p, RK_OFFICE, u, 0, 0);
    po_fill(p, fo, 16, 20, x1 - 5, 26, 0, mW); gal_vwall(p, x1 - 4, 19, 27, 0, mB); gal_hwall(p, 15, x1 - 1, 27, 0, mB);
    pf_door(p, 15, 23, 0, 0, 0); pf_door(p, 18, 19, 0, 0, 0);
    int sb = po_room(p, RK_STAIR, u, 0, 0);
    po_fill(p, sb, x1 - 3, 20, x1 - 1, 26, 0, mC); pf_door(p, x1 - 2, 19, 0, 0, 0);
    pf_stair(p, x1 - 3, 20, 0, 0, 1, sb);
    for (int x = 17; x + 1 <= x1 - 6; x += 3) { pf_thing(p, NB_FURN, NKP_FURN_DESK, x, 21, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, 22, 0); }
    // the report rooms: the victim from the hall, the officer from the staff passage
    gal_hwall(p, 16, 19, 31, 0, mB); gal_vwall(p, 20, 27, YF, 0, mB);
    for (int j = 0; j < 2; j++) {
        int y0 = j ? 32 : 28, y1 = j ? 35 : 30, r = po_room(p, RK_REPORT, u, 0, 1);
        po_fill(p, r, 16, y0, 19, y1, 0, mW);
        po_door(p, 15, y0 + 1, 0, u, 0); pf_door(p, 20, y0 + 1, 0, 0, 0);
        pf_thing(p, NB_FURN, NK_FURN_TABLE, 17, y0 + 1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 17, y0, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 17, y0 + 2, 0);
    }
    // the hall: the front desk at the counter window, the staff's door beside it, benches, a public wc
    int hall = po_room(p, RK_LOBBY, u, 0, 1), pwc = po_room(p, RK_WC, u, 0, 1);
    po_fill(p, hall, 21, 28, x1 - 1, 35, 0, mC); po_fill(p, pwc, x1 - 3, 32, x1 - 1, 35, 0, mC);
    gal_vwall(p, x1 - 4, 31, 35, 0, mB); gal_hwall(p, x1 - 3, x1 - 1, 31, 0, mB); pf_door(p, x1 - 4, 33, 0, 0, 0);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, x1 - 1, 35, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, x1 - 1, 32, 0);
    int dx = 24; gal_window(p, dx, 27, 0);
    pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, dx, 28, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, dx, 26, 0);
    po_door(p, 22, 27, 0, u, NB_ESCAPE);
    int fx = 22 + nb_rnd(rg, x1 - 30 > 1 ? x1 - 30 : 1);
    if (!nb_vary) fx = 23;
    for (int j = 0; j < 2; j++) { po_door(p, fx + j, YF, 0, u, NB_ESCAPE); pf_at(p, fx + j, YF, 0)->flags |= NB_PUBLIC_HOURS;
        if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ (int8_t)(fx + j), YF, 0, (int8_t)(h24 ? 0 : 8), (int8_t)(h24 ? 0 : 22) }; }
    for (int x = 21; x <= x1 - 1; x++) if (x < fx - 1 || x > fx + 2) gal_window(p, x, YF, 0);
    for (int x = 21; x <= x1 - 5; x += 2) if (x < fx - 1 || x > fx + 2) pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, 35, 0);
    pf_thing(p, NB_FURN, NKP_FURN_BENCH, 21, 31, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, 21, 33, 0);
    // ================= upstairs =================
    // the team room and the detectives over the custody block (none over the airing yard)
    gal_hwall(p, 1, x1, 16, 1, mB); gal_vwall(p, AX0 - 1, 10, 16, 1, mB); gal_hwall(p, AX0 - 1, x1, 10, 1, mB);
    int team = po_room(p, RK_BUREAU, u, 1, 0), det = po_room(p, RK_BUREAU, u, 1, 0);
    po_fill(p, team, 2, 4, 13, 15, 1, mW); gal_vwall(p, 14, YB, 16, 1, mB);
    po_fill(p, det, 15, 4, x1 - 1, 9, 1, mW); po_fill(p, det, 15, 10, AX0 - 2, 15, 1, mW);
    pf_door(p, 3, 16, 1, 0, 0); pf_door(p, 11, 16, 1, 0, 0); pf_door(p, 17, 16, 1, 0, 0); pf_door(p, AX0 - 3, 16, 1, 0, 0);   // two doors each (the workplace norms)
    for (int x = 2; x <= x1 - 1; x++) if (x != 14) gal_window(p, x, YB, 1);
    for (int y = 4; y <= 9; y++) gal_window(p, x1, y, 1);
    for (int k2 = 0; k2 < 3; k2++) row_table(p, rg, team, 1, 2, 5, 13, 15, 6);
    for (int x = 3; x <= 12; x += 3) { pf_thing(p, NB_FURN, NKP_FURN_DESK, x, 4, 1); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, 5, 1); }
    for (int x = 16; x <= x1 - 2; x += 3) { pf_thing(p, NB_FURN, NKP_FURN_DESK, x, 4, 1); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, 5, 1); }
    for (int x = 16; x <= AX0 - 3; x += 3) { pf_thing(p, NB_FURN, NKP_FURN_DESK, x, 8, 1); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, 9, 1); }
    // the corridor (over the staff corridor, and down over the staff passage) with stair A in it
    int uc = po_room(p, RK_HALL, u, 1, 0);
    po_fill(p, uc, 2, 17, x1 - 1, 18, 1, mC); po_fill(p, uc, 12, 19, 14, 35, 1, mC);
    gal_hwall(p, 1, 11, 19, 1, mB); gal_hwall(p, 15, x1, 19, 1, mB);
    gal_vwall(p, 11, 19, YF, 1, mB); gal_vwall(p, 15, 19, YF, 1, mB);
    pf_stair(p, 12, 20, 0, 1, 1, uc);
    // the canteen
    int can = po_room(p, RK_STAFF, u, 1, 0);
    po_fill(p, can, 2, 20, 10, 35, 1, mW); pf_door(p, 11, 27, 1, 0, 0);
    for (int y = 21; y <= 34; y += 2) gal_window(p, 1, y, 1);
    for (int x = 3; x <= 9; x += 2) gal_window(p, x, YF, 1);
    pf_thing(p, NB_WS, NK_WS_COUNTER, 2, 20, 1); pf_thing(p, NB_FURN, NK_FURN_TAP, 3, 20, 1); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, 4, 20, 1); pf_thing(p, NB_WS, NK_WS_STOVE, 5, 20, 1);
    for (int k2 = 0; k2 < 4; k2++) row_table(p, rg, can, 1, 2, 22, 10, 35, 4);
    // the archive, the chief, stair B with the wc behind it
    int arc = po_room(p, RK_STORAGE, u, 1, 0), chief = po_room(p, RK_OFFICE, u, 1, 0), sb1 = po_room(p, RK_STAIR, u, 1, 0), uwc = po_room(p, RK_WC, u, 1, 0);
    po_fill(p, arc, 16, 20, x1 - 5, 26, 1, mC); po_fill(p, chief, 16, 28, x1 - 5, 35, 1, mW);
    po_fill(p, sb1, x1 - 3, 20, x1 - 1, 26, 1, mC); po_fill(p, uwc, x1 - 3, 28, x1 - 1, 35, 1, mC);
    gal_hwall(p, 15, x1, 27, 1, mB); gal_vwall(p, x1 - 4, 19, YF, 1, mB);
    pf_door(p, 15, 23, 1, 0, 0); pf_door(p, 15, 31, 1, 0, 0); pf_door(p, x1 - 2, 19, 1, 0, 0); pf_door(p, x1 - 2, 27, 1, 0, 0);
    pf_stair(p, x1 - 3, 20, 0, 1, 1, sb1);
    for (int y = 21; y <= 25; y++) for (int x = 17; x <= x1 - 6; x += 2) pf_thing(p, NB_FURN, NKP_FURN_SHELF, x, y, 1);
    for (int x = 17; x <= x1 - 5; x += 2) gal_window(p, x, YF, 1);
    pf_thing(p, NB_FURN, NKP_FURN_DESK, 18, 34, 1); pf_thing(p, NB_FURN, NK_FURN_CHAIR, 18, 33, 1);
    row_table(p, rg, chief, 1, 16, 28, x1 - 5, 32, 6);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, x1 - 1, 35, 1); pf_thing(p, NB_FURN, NK_FURN_TOILET, x1 - 3, 35, 1); pf_thing(p, NB_FURN, NKP_FURN_SINK, x1 - 1, 29, 1);
    // ---- the roof: everything but the airing yard ----
    for (int y = YB; y <= YF; y++) for (int x = 1; x <= x1; x++) {
        if (x >= AX0 && x <= x1 - 1 && y >= 11 && y <= 15) continue;
        NbCell *c = pf_at(p, x, y, 2); c->flags |= NB_FLOOR; c->floorMat = mC;
    }
    for (int x = 3; x < x1; x += 3) if (x < fx - 1 || x > fx + 2) pf_thing(p, NB_FURN, NKP_FURN_BIKE_RACK, x, YF + 2, 0);
    p->entX = fx; p->entY = YF + 1;
    NB_GEN("%d cells, %d interview rooms%s; the garage %s; the desk open %s", nc, k, po_doctor ? " and the doctor" : "", mirror ? "right" : "left", h24 ? "day and night" : "8-22");
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}
#endif
