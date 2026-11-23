// nkbuild/hospital.h — a 1990s Dutch GENERAL HOSPITAL (algemeen ziekenhuis), built as a SLAB. NOT shelf.
// Checks: norms.h nb_hospital (beds, the clean zone, wards, visitors, emergency, escape) and access.h.
//
// Every floor is the same skeleton: a BED-WIDE corridor (3 m) with rooms on both sides (6 m deep), a
// stair at each end, and the CORE in the middle: the main stair, two BED LIFTS (2 x 2: a bed and its
// porter) and two visitors' lifts in a lift lobby, double doors into the two wings.
//   ground floor  the ENTRANCE HALL on the street (reception), the OUTPATIENT CLINICS in one wing
//                 (waiting room, consulting rooms), the EMERGENCY DEPARTMENT in the other (its own waiting
//                 room off the hall, treatment rooms, the resuscitation room) with the AMBULANCE BAY at
//                 its end
//   first floor   a ward in one wing; the OPERATING SUITE in the other: a clean zone (theatres, recovery)
//                 entered only through the staff's CHANGING ROOMS or the PATIENT TRANSFER (beds), its
//                 stair door an emergency exit only
//   above         WARDS: each wing a nursing unit: patient rooms (4-bed and single, double doors for the
//                 beds, a sink each), the nurses' station by the lifts, a sluice room, a bathroom, toilets,
//                 a pantry; over the hall the DAY ROOM. Visitors 14-20 (the wing's double doors)
#ifndef NKBUILD_HOSPITAL_H
#define NKBUILD_HOSPITAL_H
#include <stdio.h>
#include "galerij.h"

typedef struct { int width, wards; uint32_t seed; } HospLot;
static int hs_beds, hs_theatres, hs_ca, hs_cb, hs_x0, hs_x1, hs_yN, hs_yS, hs_tx, hs_mirror;   // (for tests)
enum { HZ_WARD, HZ_POLI, HZ_SEH, HZ_OK };
#define HS_ALARM (NB_BLDKEY + 99)   // a lock nobody holds a key to: with a panic bar it is an emergency exit only

static int hs_room(Prefab *p, int kind, int u, int z, int pub) { int r = pf_room(p, kind, u, z); p->room[r].pub = pub; return r; }
static void hs_hours(Prefab *p, int x, int y, int z, int o, int c) { if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ x, y, z, o, c }; }
static void hs_ddoor(Prefab *p, int x, int y, int z, int horiz, int lock, int pub, int esc) {   // a double door (two cells: a bed fits)
    for (int k = 0; k < 2; k++) { int dx = horiz ? x + k : x, dy = horiz ? y : y + k; pf_door(p, dx, dy, z, lock, pub); if (esc) pf_at(p, dx, dy, z)->flags |= NB_ESCAPE; }
}
#define HS_R(d) (yw + dir * (d))
// a room in a row: x a..b, window wall yw, dir +1 (north row) / -1 (south row); its door(s) in the corridor wall
static int hs_slot(Prefab *p, int kind, int u, int z, int yw, int dir, int a, int b, int pub, int lock, int dbl, int windows) {
    int r = hs_room(p, kind, u, z, pub);
    for (int d = 1; d <= 6; d++) for (int x = a; x <= b; x++) pf_floor(p, x, HS_R(d), z, kind == RK_WARD || kind == RK_DAYROOM ? NK_MAT_OAK : NKP_MAT_CONCRETE, r);
    if (windows) for (int x = a; x <= b; x++) gal_window(p, x, HS_R(0), z);
    int m = (a + b) / 2;
    if (dbl && b > a) hs_ddoor(p, m, HS_R(7), z, 1, lock, 0, 0); else pf_door(p, m, HS_R(7), z, lock, 0);
    return r;
}
static int hs_patient(Prefab *p, int u, int z, int yw, int dir, int a, int b) {
    hs_slot(p, RK_WARD, u, z, yw, dir, a, b, 1, 0, 1, 1);
    int w = b - a + 1, beds = w >= 6 ? 4 : w >= 4 ? 2 : 1;
    pf_thing(p, NB_FURN, NKP_FURN_HOSPITAL_BED, a, HS_R(2), z);
    if (beds >= 2) pf_thing(p, NB_FURN, NKP_FURN_HOSPITAL_BED, b, HS_R(2), z);
    if (beds >= 4) { pf_thing(p, NB_FURN, NKP_FURN_HOSPITAL_BED, a, HS_R(4), z); pf_thing(p, NB_FURN, NKP_FURN_HOSPITAL_BED, b, HS_R(4), z); }
    pf_thing(p, NB_FURN, NKP_FURN_SINK, b, HS_R(w >= 6 ? 6 : 5), z);
    hs_beds += beds;
    return beds;
}
// take the next w cells of a row from the core outward (side 0: west, going down; 1: east, going up), its far wall
static int hs_take(Prefab *p, int side, int *c, int w, int lim, int z, int yw, int dir, int *a, int *b) {
    if (side) { *a = *c + 1; *b = *c + w; if (*b > lim) return 0; *c = *b + 1; }
    else { *b = *c - 1; *a = *c - w; if (*a < lim) return 0; *c = *a - 1; }
    for (int d = 1; d <= 6; d++) pf_wall(p, side ? *b + 1 : *a - 1, HS_R(d), z, NK_MAT_BRICK);
    return 1;
}
// what is left of a row: a store (or nothing)
static void hs_rest(Prefab *p, int u, int side, int c, int lim, int z, int yw, int dir) {
    int a = side ? c + 1 : lim, b = side ? lim : c - 1;
    if (b - a + 1 >= 2) { int r = hs_slot(p, RK_STORAGE, u, z, yw, dir, a, b, 0, u, 0, 0); (void)r; }
    else for (int x = a; x <= b; x++) for (int d = 1; d <= 6; d++) pf_wall(p, x, HS_R(d), z, NK_MAT_BRICK);
}

// a nursing unit in one wing: the station and the services from the core, then the patient rooms
static const int HS_PAT[3][3] = { { 6, 6, 3 }, { 6, 3, 0 }, { 6, 0, 0 } };
static void hs_ward(Prefab *p, NbRng *rg, int u, int z, int side, int nlim, int slim, int c0, int yN, int yS, int pat) {
    (void)rg;
    int yw, dir, a, b, c, wcA[2] = { 0 }, wcB[2] = { 0 }, nwc = 0, beds = 0;
    // south row: one nursing unit per ~40 m of wing: patient rooms up to where its station falls in the
    // middle of its stretch, the services (sluice, bathroom, STATION, toilets, pantry), then on
    yw = yS; dir = -1; c = c0;
    int len = side ? slim - c0 : c0 - slim, units = len > 42 ? 2 : 1;
    for (int j = 0; j < units; j++) {
        int target = len * (2 * j + 1) / (2 * units) - 11;
        for (int i = 0; ; i = (i + 1) % 3) { int w = HS_PAT[pat][i]; if (!w) { i = -1; continue; }
            int done = side ? c - c0 : c0 - c; if (done + w + 1 > target) break;
            if (!hs_take(p, side, &c, w, slim, z, yw, dir, &a, &b)) break;
            beds += hs_patient(p, u, z, yw, dir, a, b); }
        if (hs_take(p, side, &c, 3, slim, z, yw, dir, &a, &b)) { hs_slot(p, RK_SLUICE, u, z, yw, dir, a, b, 0, u, 0, 0);
            pf_thing(p, NB_FURN, NKP_FURN_SINK, a, HS_R(1), z); pf_thing(p, NB_FURN, NKP_FURN_SHELF, b, HS_R(1), z); }
        if (hs_take(p, side, &c, 4, slim, z, yw, dir, &a, &b)) { hs_slot(p, RK_BATH, u, z, yw, dir, a, b, 1, 0, 1, 0);
            pf_thing(p, NB_FURN, NKP_FURN_BATH, a, HS_R(1), z); pf_thing(p, NB_FURN, NKP_FURN_SHOWER, b, HS_R(1), z); pf_thing(p, NB_FURN, NKP_FURN_SINK, b, HS_R(4), z); }
        if (hs_take(p, side, &c, 4, slim, z, yw, dir, &a, &b)) { hs_slot(p, RK_OFFICE, u, z, yw, dir, a, b, 0, u, 0, 1);
            pf_thing(p, NB_FURN, NKP_FURN_DESK, a + 1, HS_R(5), z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 1, HS_R(4), z); pf_thing(p, NB_FURN, NKP_FURN_SHELF, a, HS_R(1), z);
            gal_window(p, side ? b : a, HS_R(7), z); }                                         // the nurses look out on the corridor
        if (hs_take(p, side, &c, 4, slim, z, yw, dir, &a, &b)) { hs_slot(p, RK_WC, u, z, yw, dir, a, b, 1, 0, 0, 0); if (nwc < 2) { wcA[nwc] = a; wcB[nwc++] = b; } }
        if (hs_take(p, side, &c, 4, slim, z, yw, dir, &a, &b)) { hs_slot(p, RK_KITCHEN, u, z, yw, dir, a, b, 0, u, 0, 1);
            pf_thing(p, NB_WS, NK_WS_COUNTER, a, HS_R(1), z); pf_thing(p, NB_FURN, NK_FURN_TAP, a + 1, HS_R(1), z); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, b, HS_R(1), z);
            pf_thing(p, NB_FURN, NK_FURN_TABLE, a + 1, HS_R(4), z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a, HS_R(4), z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 2, HS_R(4), z); }
    }
    for (int i = 0; ; i = (i + 1) % 3) { int w = HS_PAT[pat][i]; if (!w) { i = -1; continue; }
        if (!hs_take(p, side, &c, w, slim, z, yw, dir, &a, &b)) { if (w > 3 && hs_take(p, side, &c, 3, slim, z, yw, dir, &a, &b)) beds += hs_patient(p, u, z, yw, dir, a, b); break; }
        beds += hs_patient(p, u, z, yw, dir, a, b); }
    hs_rest(p, u, side, c, slim, z, yw, dir);
    // north row: patients
    yw = yN; dir = 1; c = c0;
    for (int i = 0; ; i = (i + 1) % 3) { int w = HS_PAT[pat][i]; if (!w) { i = -1; continue; }
        if (!hs_take(p, side, &c, w, nlim, z, yw, dir, &a, &b)) { if (w > 3 && hs_take(p, side, &c, 3, nlim, z, yw, dir, &a, &b)) beds += hs_patient(p, u, z, yw, dir, a, b); break; }
        beds += hs_patient(p, u, z, yw, dir, a, b); }
    hs_rest(p, u, side, c, nlim, z, yw, dir);
    // the toilets: one per 6 beds, along the back wall, then down the side
    yw = yS; dir = -1;
    for (int k = 0; k < nwc; k++) { int need = ((beds + 5) / 6 + nwc - 1) / nwc, n = 0;
        for (int x = wcA[k]; x <= wcB[k] && n < need; x++, n++) pf_thing(p, NB_FURN, NK_FURN_TOILET, x, HS_R(1), z);
        for (int d = 2; d <= 5 && n < need; d++, n++) pf_thing(p, NB_FURN, NK_FURN_TOILET, wcB[k], HS_R(d), z);
        pf_thing(p, NB_FURN, NKP_FURN_SINK, wcA[k], HS_R(5), z); }
}

static void hosp_build(Prefab *p, const HospLot *L) {
    NbRng rng = { L->seed * 2654435761u + 97 }; NbRng *rg = &rng;
    int W = L->width < 84 ? 84 : L->width > 124 ? 124 : L->width, NW = L->wards < 1 ? 1 : L->wards > 4 ? 4 : L->wards, F = 2 + NW;
    const int mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE;
    nb_gen_reset();
    // VARIATION: mirrored (the emergency and the operating suite at either end), the core off centre, the
    // wards' room mix (4-bed and single rooms, or 4-bed rooms only)
    int mirror = nb_pick(rg, 2), shift = nb_vary ? nb_rnd(rg, 9) - 4 : 0, pat = nb_pick(rg, 3);
    const int yN = 4, yC0 = yN + 8, yC1 = yN + 10, yS = yN + 18, H = yS + 6;
    int x0 = 1, x1 = W - 8, ca = (x0 + x1) / 2 - 6 + shift, cb = ca + 12, tx = cb + 10;
    pf_clear(p, W, H, F + 1);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    hs_beds = hs_theatres = 0; hs_ca = ca; hs_cb = cb; hs_x0 = x0; hs_x1 = x1; hs_yN = yN; hs_yS = yS; hs_tx = tx; hs_mirror = mirror;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_HOSPITAL + 1;
    for (int z = 0; z < F; z++) {
        int zW = z == 0 ? HZ_POLI : HZ_WARD, zE = z == 0 ? HZ_SEH : z == 1 ? HZ_OK : HZ_WARD;
        // ---- the shell ----
        gal_hwall(p, x0, x1, yN, z, mC); gal_hwall(p, x0, x1, yS, z, mC);
        gal_hwall(p, x0, x1, yN + 7, z, mB); gal_hwall(p, x0, x1, yN + 11, z, mB);
        gal_vwall(p, x0, yN, yS, z, mC); gal_vwall(p, x1, yN, yS, z, mC);
        gal_vwall(p, ca - 1, yN, yS, z, mB); gal_vwall(p, cb + 1, yN, yS, z, mB);
        // ---- the core: the lift lobby (the main stair, two bed lifts, two visitors' lifts) ----
        int lob = hs_room(p, RK_LOBBY, u, z, 1);
        for (int y = yN + 1; y <= yC1; y++) for (int x = ca; x <= cb; x++) if (y >= yN + 6 || x >= ca + 4) pf_floor(p, x, y, z, mC, lob);
        int st = hs_room(p, RK_STAIR, u, z, 1);
        for (int y = yN + 1; y <= yN + 5; y++) for (int x = ca; x <= ca + 2; x++) pf_floor(p, x, y, z, mC, st);
        for (int y = yN + 1; y <= yN + 6; y++) pf_wall(p, ca + 3, y, z, mB);
        for (int x = ca; x <= ca + 2; x++) pf_wall(p, x, yN + 6, z, mB);
        pf_door(p, ca + 2, yN + 6, z, 0, 0);
        pf_stair(p, ca, yN + 1, 0, z, F - 1, st);
        for (int k = 0; k < 2; k++) for (int y = yN + 1; y <= yN + 2; y++) for (int x = ca + 4 + 3 * k; x <= ca + 5 + 3 * k; x++) pf_set(p, x, y, z, NK_CELL_ELEVATOR, NK_MAT_IRON);
        pf_set(p, ca + 10, yN + 1, z, NK_CELL_ELEVATOR, NK_MAT_IRON); pf_set(p, ca + 11, yN + 1, z, NK_CELL_ELEVATOR, NK_MAT_IRON);
        // the wings' double doors: wards open to visitors 14-20, the clinics 8-17; emergency and theatres staff only
        for (int s = 0; s < 2; s++) {
            int zz = s ? zE : zW, x = s ? cb + 1 : ca - 1, pub = zz == HZ_WARD || zz == HZ_POLI;
            hs_ddoor(p, x, yC0, z, 0, u, pub, 1);
            if (pub) for (int k = 0; k < 2; k++) hs_hours(p, x, yC0 + k, z, zz == HZ_WARD ? 14 : 8, zz == HZ_WARD ? 20 : 17);
        }
        // the core's south side: the entrance hall (ground floor), the day room above it
        if (z == 0) {
            int fo = hs_room(p, RK_FOYER, u, 0, 1);
            for (int y = yN + 12; y <= yS - 1; y++) for (int x = ca; x <= cb; x++) pf_floor(p, x, y, 0, mC, fo);
            hs_ddoor(p, ca + 5, yN + 11, 0, 1, 0, 0, 0);
            for (int x = ca; x <= cb; x++) gal_window(p, x, yS, 0);
            hs_ddoor(p, ca + 5, yS, 0, 1, u, 1, 1); hs_hours(p, ca + 5, yS, 0, 7, 21); hs_hours(p, ca + 6, yS, 0, 7, 21);
            pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, ca + 1, yN + 14, 0); pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, ca + 1, yN + 15, 0);
            for (int x = ca + 9; x <= cb; x += 2) pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, yS - 1, 0);
        } else {
            int dr = hs_room(p, RK_DAYROOM, u, z, 1);
            for (int y = yN + 12; y <= yS - 1; y++) for (int x = ca; x <= cb; x++) pf_floor(p, x, y, z, NK_MAT_OAK, dr);
            pf_door(p, ca + 6, yN + 11, z, 0, 0);
            for (int x = ca; x <= cb; x++) gal_window(p, x, yS, z);
            for (int k = 0; k < 2; k++) { int tx2 = ca + 2 + 6 * k, ty = yN + 15; pf_thing(p, NB_FURN, NK_FURN_TABLE, tx2, ty, z); pf_thing(p, NB_FURN, NK_FURN_TABLE, tx2 + 1, ty, z);
                pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx2, ty - 1, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx2 + 1, ty - 1, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx2, ty + 1, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx2 + 1, ty + 1, z); }
            pf_thing(p, NB_FURN, NKP_FURN_SOFA, ca, yS - 1, z); pf_thing(p, NB_FURN, NKP_FURN_TV, cb, yS - 1, z);
        }
        // ---- the end stairs ----
        for (int s = 0; s < 2; s++) {
            int zz = s ? zE : zW, sa = s ? x1 - 3 : x0 + 1, land = s ? x1 - 1 : x0 + 3;
            int es = hs_room(p, RK_STAIR, u, z, 1);
            for (int y = yN + 1; y <= yN + 6; y++) for (int x = sa; x <= sa + 2; x++) pf_floor(p, x, y, z, mC, es);
            for (int y = yN + 1; y <= yN + 6; y++) pf_wall(p, s ? x1 - 4 : x0 + 4, y, z, mB);
            pf_stair(p, s ? x1 - 3 : x0 + 1, yN + 1, 0, z, F - 1, es);
            int lock = zz == HZ_SEH ? u : zz == HZ_OK ? HS_ALARM : 0;
            pf_door(p, land, yN + 7, z, lock, 0); if (lock) pf_at(p, land, yN + 7, z)->flags |= NB_ESCAPE;
            if (z == 0) { pf_door(p, s ? x1 : x0, yN + 5, 0, u, 0); pf_at(p, s ? x1 : x0, yN + 5, 0)->flags |= NB_ESCAPE; }
        }
        // ---- the wings ----
        for (int s = 0; s < 2; s++) {
            int zz = s ? zE : zW, c0 = s ? cb + 1 : ca - 1;
            int nlim = s ? x1 - 5 : x0 + 5, slim = s ? x1 - 1 : x0 + 1, ca0 = s ? cb + 2 : x0 + 1, cb0 = s ? x1 - 1 : ca - 2;
            int yw, dir, a, b, c;
            if (zz == HZ_OK) {    // ---- the operating suite ----
                int oc = hs_room(p, RK_HALL, u, z, 0), tr = hs_room(p, RK_TRANSFER, u, z, 0), cc = hs_room(p, RK_HALL, u, z, 0);
                for (int y = yC0; y <= yC1; y++) { for (int x = cb + 2; x <= tx - 2; x++) pf_floor(p, x, y, z, mC, oc); for (int x = tx; x <= tx + 2; x++) pf_floor(p, x, y, z, mC, tr); for (int x = tx + 4; x <= x1 - 1; x++) pf_floor(p, x, y, z, mC, cc);
                    pf_wall(p, tx - 1, y, z, mB); pf_wall(p, tx + 3, y, z, mB); }
                hs_ddoor(p, tx - 1, yC0, z, 0, u, 0, 1); hs_ddoor(p, tx + 3, yC0, z, 0, u, 0, 1);
                yw = yN; dir = 1; hs_slot(p, RK_OFFICE, u, z, yw, dir, cb + 2, tx - 5, 0, u, 0, 1);
                pf_thing(p, NB_FURN, NKP_FURN_DESK, cb + 3, HS_R(3), z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, cb + 3, HS_R(2), z);
                yw = yS; dir = -1; hs_slot(p, RK_STORAGE, u, z, yw, dir, cb + 2, tx - 5, 0, u, 0, 0);
                for (int x = cb + 2; x <= tx - 5; x++) pf_thing(p, NB_FURN, NKP_FURN_SHELF, x, HS_R(1), z);
                for (int k = 0; k < 2; k++) {    // the changing rooms: in from the outer corridor, out into the clean corridor
                    yw = k ? yS : yN; dir = k ? -1 : 1;
                    int r = hs_room(p, RK_CHANGING, u, z, 0);
                    for (int d = 1; d <= 6; d++) { for (int x = tx - 3; x <= tx + 4; x++) pf_floor(p, x, HS_R(d), z, mC, r); pf_wall(p, tx - 4, HS_R(d), z, mB); pf_wall(p, tx + 5, HS_R(d), z, mB); }
                    pf_door(p, tx - 2, HS_R(7), z, u, 0); pf_door(p, tx + 4, HS_R(7), z, u, 0);
                    pf_at(p, tx - 2, HS_R(7), z)->flags |= NB_ESCAPE; pf_at(p, tx + 4, HS_R(7), z)->flags |= NB_ESCAPE;
                    pf_thing(p, NB_FURN, NKP_FURN_SHOWER, tx - 3, HS_R(1), z); pf_thing(p, NB_FURN, NK_FURN_TOILET, tx + 4, HS_R(1), z); pf_thing(p, NB_FURN, NKP_FURN_SINK, tx + 1, HS_R(1), z);
                    for (int x = tx - 1; x <= tx + 2; x++) pf_thing(p, NB_FURN, NKP_FURN_LOCKER, x, HS_R(1), z);
                    pf_thing(p, NB_FURN, NKP_FURN_BENCH, tx, HS_R(4), z);
                }
                // the theatres (north) and the recovery (south), off the clean corridor
                yw = yN; dir = 1; c = tx + 5;
                int nT = (x1 - 5 - (tx + 6) + 2) / 8; if (nT < 1) nT = 1;
                for (int i = 0; i < nT; i++) {
                    int ta = c + 1, tb = i == nT - 1 ? x1 - 5 : ta + 6;
                    hs_slot(p, RK_THEATRE, u, z, yw, dir, ta, tb, 0, u, 1, 0);
                    if (i + 1 < nT) for (int d = 1; d <= 6; d++) pf_wall(p, tb + 1, HS_R(d), z, mB);
                    pf_thing(p, NB_FURN, NKP_FURN_OP_TABLE, (ta + tb) / 2, HS_R(3), z); pf_thing(p, NB_FURN, NKP_FURN_SINK, ta, HS_R(6), z); pf_thing(p, NB_FURN, NKP_FURN_SHELF, tb, HS_R(1), z);
                    hs_theatres++; c = tb + 1;
                }
                yw = yS; dir = -1;
                hs_slot(p, RK_RECOVERY, u, z, yw, dir, tx + 6, x1 - 1, 0, u, 1, 1);
                for (int x = tx + 6; x <= x1 - 1; x += 2) pf_thing(p, NB_FURN, NKP_FURN_HOSPITAL_BED, x, HS_R(1), z);
                pf_thing(p, NB_FURN, NKP_FURN_DESK, tx + 7, HS_R(5), z);
                continue;
            }
            int hall = hs_room(p, RK_HALL, u, z, zz != HZ_SEH);
            for (int y = yC0; y <= yC1; y++) for (int x = ca0; x <= cb0; x++) pf_floor(p, x, y, z, mC, hall);
            if (zz == HZ_WARD) { hs_ward(p, rg, u, z, s, nlim, slim, c0, yN, yS, pat); continue; }
            if (zz == HZ_POLI) {  // ---- the outpatient clinics ----
                yw = yN; dir = 1; c = c0;
                if (hs_take(p, s, &c, 8, nlim, z, yw, dir, &a, &b)) { hs_slot(p, RK_WAITING, u, z, yw, dir, a, b, 1, 0, 1, 1);
                    for (int x = a; x <= b; x += 2) pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, HS_R(1), z); }
                for (int k = 0; k < 2; k++) {
                    yw = k ? yS : yN; dir = k ? -1 : 1; int lim = k ? slim : nlim; if (k) c = c0;
                    while (hs_take(p, s, &c, 4, lim, z, yw, dir, &a, &b)) {
                        hs_slot(p, RK_CONSULT, u, z, yw, dir, a, b, 1, 0, 0, 1);
                        pf_thing(p, NB_FURN, NKP_FURN_DESK, a + 1, HS_R(3), z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 1, HS_R(2), z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 1, HS_R(4), z);
                        pf_thing(p, NB_FURN, NKP_FURN_COUCH, b, HS_R(1), z); pf_thing(p, NB_FURN, NKP_FURN_SINK, b, HS_R(6), z);
                    }
                    hs_rest(p, u, s, c, lim, z, yw, dir);
                }
                continue;
            }
            // ---- the emergency department ----
            yw = yS; dir = -1; c = c0;
            if (hs_take(p, s, &c, 6, slim, z, yw, dir, &a, &b)) {   // its waiting room: off the entrance hall, the triage door into the department
                int wr = hs_room(p, RK_WAITING, u, z, 1);
                for (int d = 1; d <= 6; d++) for (int x = a; x <= b; x++) pf_floor(p, x, HS_R(d), z, mC, wr);
                for (int x = a; x <= b; x++) gal_window(p, x, HS_R(0), z);
                pf_door(p, s ? cb + 1 : ca - 1, yS - 3, z, 0, 0); pf_door(p, (a + b) / 2, HS_R(7), z, u, 0); pf_at(p, (a + b) / 2, HS_R(7), z)->flags |= NB_ESCAPE;
                for (int x = a; x <= b; x += 2) pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, HS_R(1), z); }
            if (hs_take(p, s, &c, 5, slim, z, yw, dir, &a, &b)) { hs_slot(p, RK_STAFF, u, z, yw, dir, a, b, 0, u, 0, 1);
                pf_thing(p, NB_FURN, NK_FURN_TABLE, a + 2, HS_R(3), z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 1, HS_R(3), z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 3, HS_R(3), z);
                pf_thing(p, NB_FURN, NK_FURN_TAP, a, HS_R(1), z); pf_thing(p, NB_WS, NK_WS_COUNTER, a + 1, HS_R(1), z); }
            if (hs_take(p, s, &c, 2, slim, z, yw, dir, &a, &b)) { hs_slot(p, RK_WC, u, z, yw, dir, a, b, 0, u, 0, 0);
                pf_thing(p, NB_FURN, NK_FURN_TOILET, a, HS_R(1), z); pf_thing(p, NB_FURN, NKP_FURN_SINK, b, HS_R(1), z); }
            for (int k = 0; k < 2; k++) {
                if (k) { yw = yN; dir = 1; c = c0; if (hs_take(p, s, &c, 8, nlim, z, yw, dir, &a, &b)) {   // the resuscitation room
                    hs_slot(p, RK_EXAM, u, z, yw, dir, a, b, 0, 0, 1, 1);
                    pf_thing(p, NB_FURN, NKP_FURN_COUCH, a + 2, HS_R(2), z); pf_thing(p, NB_FURN, NKP_FURN_COUCH, b - 2, HS_R(2), z); pf_thing(p, NB_FURN, NKP_FURN_SINK, b, HS_R(6), z); } }
                int lim = k ? nlim : slim;
                while (hs_take(p, s, &c, 5, lim, z, yw, dir, &a, &b)) {
                    hs_slot(p, RK_EXAM, u, z, yw, dir, a, b, 0, 0, 1, 1);
                    pf_thing(p, NB_FURN, NKP_FURN_COUCH, a, HS_R(2), z); pf_thing(p, NB_FURN, NKP_FURN_COUCH, a, HS_R(3), z); pf_thing(p, NB_FURN, NKP_FURN_SINK, b, HS_R(6), z);
                }
                hs_rest(p, u, s, c, lim, z, yw, dir);
            }
            // the ambulance door at the corridor's end, the bay outside
            hs_ddoor(p, s ? x1 : x0, yC0, 0, 0, u, 0, 1);
        }
    }
    // the ambulance bay (on the emergency side), the roof
    for (int y = yN + 2; y <= yS - 2; y++) for (int x = x1 + 1; x < W; x++) { NbCell *c = pf_at(p, x, y, 0); c->flags |= NB_FLOOR; c->floorMat = mC; }
    for (int y = yN; y <= yS; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, F); if (c->cell == NK_CELL_AIR) { c->flags |= NB_FLOOR; c->floorMat = mC; } }
    for (int x = x0 + 1; x < x1; x += 3) if (x < ca + 3 || x > ca + 8) pf_thing(p, NB_FURN, NKP_FURN_BIKE_RACK, x, yS + 2, 0);
    p->entX = ca + 5; p->entY = yS + 1;
    NB_GEN("%d ward floors, %d beds, %d theatres; the emergency %s, the core %s, %s",
           NW, hs_beds, hs_theatres, mirror ? "west" : "east", shift < -1 ? "left of centre" : shift > 1 ? "right of centre" : "central",
           pat == 0 ? "4-bed and single rooms" : pat == 1 ? "4-bed rooms and singles between" : "4-bed rooms");
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}
#undef HS_R
#endif
