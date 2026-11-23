// nkbuild/gp.h — a 1990s Dutch GP PRACTICE (a huisartsenpraktijk of 2-5 doctors, a group practice) with a
// PHARMACY next door. NOT shelf. Checks: norms.h nb_gp (the practice), access.h (the pharmacy is a shop:
// sell, show, deliveries; both look after their staff).
//
// Two ROUTES that must not cross where it matters: the PATIENTS from the street (the hall with the intake
// desk, the waiting room, the patients' corridor, a consulting room when called) and the STAFF from the
// back alley (the back door, the staff corridor behind the consulting rooms). Each doctor has a
// CONSULTING ROOM (a desk, the doctor across from the patient) with a door from each corridor, and behind
// it a TREATMENT ROOM (the couch, a sink) entered only through it: nobody walks through someone else's
// consultation.
//
// Plan (y: the back alley north, the street south):
//   alley | back wall (the staff's door) | STAFF CORRIDOR |
//   the staff block (staff room, staff wc, the files) | a staff passage | CONSULTING + TREATMENT pairs |
//   PATIENTS' CORRIDOR | front row: the assistants' treatment room, the patients' wc, the WAITING ROOM, the
//   assistants' room, the HALL (intake desk) | street.   The PHARMACY: full depth at one end (its
//   dispensary + stock at the back, onto the alley; the shop on the street).
#ifndef NKBUILD_GP_H
#define NKBUILD_GP_H
#include <stdio.h>
#include "galerij.h"

typedef struct { int doctors; uint32_t seed; } GpLot;
static int gp_doctors, gp_benches, gp_x1, gp_xp, gp_hall0;   // (gp_*: for tests)
enum { GP_YA = 2, GP_SC0 = 3, GP_SC1 = 4, GP_K0 = 6, GP_K1 = 10, GP_PC0 = 12, GP_PC1 = 13, GP_F0 = 15, GP_F1 = 20, GP_YF = 21, GP_H = 26 };

static int gp_room(Prefab *p, int kind, int u, int pub) { int r = pf_room(p, kind, u, 0); p->room[r].pub = pub; return r; }
static void gp_fill(Prefab *p, int r, int a, int y0, int b, int y1, int mat) { for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, mat, r); }

static void gp_build(Prefab *p, const GpLot *L) {
    NbRng rng = { L->seed * 2654435761u + 89 }; NbRng *rg = &rng;
    int n = L->doctors < 2 ? 2 : L->doctors > 5 ? 5 : L->doctors;
    const int mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mW = NK_MAT_OAK;
    nb_gen_reset();
    // VARIATION: mirrored (the pharmacy at either end), each treatment room left or right of its
    // consulting room, the front row's order (wc and treatment room by the hall or at the far end)
    int mirror = nb_pick(rg, 2), farEnd = nb_pick(rg, 2);
    int x0 = 1, kx = x0 + 17, xp = kx + 9 * n, x1 = xp + 9, W = x1 + 2;
    pf_clear(p, W, GP_H, 2);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    gp_doctors = n; gp_benches = 0; gp_x1 = x1; gp_xp = xp;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_GP + 1;
    int ph = ++p->nunit; p->unitPeople[ph] = 0; p->unitShop[ph] = SHOP_PHARMACY + 1;
    // ---- the shell ----
    gal_hwall(p, x0, x1, GP_YA, 0, mB); gal_hwall(p, x0, x1, GP_YF, 0, mB);
    gal_vwall(p, x0, GP_YA, GP_YF, 0, mB); gal_vwall(p, x1, GP_YA, GP_YF, 0, mB); gal_vwall(p, xp - 1, GP_YA, GP_YF, 0, mB);
    gal_hwall(p, x0, xp - 1, 5, 0, mB); gal_hwall(p, x0, xp - 1, 11, 0, mB); gal_hwall(p, x0, xp - 1, 14, 0, mB);
    // ---- the staff corridor, the back door ----
    int sc = gp_room(p, RK_HALL, u, 0);
    gp_fill(p, sc, x0 + 1, GP_SC0, xp - 2, GP_SC1, mC);
    pf_door(p, x0 + 3, GP_YA, 0, u, 0); pf_at(p, x0 + 3, GP_YA, 0)->flags |= NB_ESCAPE;
    // the staff block: staff room, staff wc, the files
    { int sr = gp_room(p, RK_STAFF, u, 0), wc = gp_room(p, RK_WC, u, 0), fl = gp_room(p, RK_STORAGE, u, 0);
      gp_fill(p, sr, x0 + 1, GP_K0, x0 + 5, GP_K1, mW); gp_fill(p, wc, x0 + 7, GP_K0, x0 + 8, GP_K1, mC); gp_fill(p, fl, x0 + 10, GP_K0, x0 + 12, GP_K1, mC);
      for (int y = GP_K0; y <= GP_K1; y++) { pf_wall(p, x0 + 6, y, 0, mB); pf_wall(p, x0 + 9, y, 0, mB); pf_wall(p, x0 + 13, y, 0, mB); pf_wall(p, x0 + 16, y, 0, mB); }
      pf_door(p, x0 + 3, 5, 0, 0, 0); pf_door(p, x0 + 7, 5, 0, 0, 0); pf_door(p, x0 + 11, 5, 0, 0, 0);
      int seats = n + 3, t = (seats + 1) / 2;   // the doctors and the assistants
      for (int j = 0; j < t && j < 3; j++) { pf_thing(p, NB_FURN, NK_FURN_TABLE, x0 + 2 + j, GP_K0 + 2, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x0 + 2 + j, GP_K0 + 1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x0 + 2 + j, GP_K0 + 3, 0); }
      pf_thing(p, NB_WS, NK_WS_COUNTER, x0 + 5, GP_K1, 0); pf_thing(p, NB_FURN, NK_FURN_TAP, x0 + 4, GP_K1, 0); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, x0 + 3, GP_K1, 0);
      pf_thing(p, NB_FURN, NK_FURN_TOILET, x0 + 7, GP_K1, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, x0 + 8, GP_K1, 0);
      for (int y = GP_K0 + 1; y <= GP_K1; y++) { pf_thing(p, NB_FURN, NKP_FURN_SHELF, x0 + 10, y, 0); pf_thing(p, NB_FURN, NKP_FURN_SHELF, x0 + 12, y, 0); }
      // the staff passage through to the patients' corridor (the assistants go to the front this way)
      gp_fill(p, sc, x0 + 14, 5, x0 + 15, 10, mC); pf_door(p, x0 + 14, 11, 0, u, 0); }
    // ---- the consulting rooms, each with its treatment room ----
    for (int i = 0; i < n; i++) {
        int a = kx + 9 * i, examLeft = nb_pick(rg, 2);
        int ka = examLeft ? a + 4 : a, kb = ka + 3, ea = examLeft ? a : a + 5, eb = ea + 2, wx = examLeft ? a + 3 : a + 4;
        int k = gp_room(p, RK_CONSULT, u, 1), e = gp_room(p, RK_EXAM, u, 1);
        gp_fill(p, k, ka, GP_K0, kb, GP_K1, mW); gp_fill(p, e, ea, GP_K0, eb, GP_K1, mC);
        for (int y = GP_K0; y <= GP_K1; y++) { pf_wall(p, wx, y, 0, mB); pf_wall(p, a + 8, y, 0, mB); }
        pf_door(p, ka + 1, 11, 0, 0, 0);                                                   // from the patients' corridor (called in)
        pf_door(p, ka + 2, 5, 0, u, 0); pf_at(p, ka + 2, 5, 0)->flags |= NB_ESCAPE;       // from the staff corridor
        pf_door(p, wx, GP_K0 + 2, 0, 0, 0);                                                // into its own treatment room only
        int dx = examLeft ? kb - 1 : ka + 1;                                               // the desk, the doctor behind it, the patient across
        pf_thing(p, NB_FURN, NKP_FURN_DESK, dx, GP_K0 + 3, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, dx, GP_K0 + 2, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, dx, GP_K0 + 4, 0);
        pf_thing(p, NB_FURN, NKP_FURN_SHELF, examLeft ? kb : ka, GP_K1, 0);
        pf_thing(p, NB_FURN, NKP_FURN_COUCH, examLeft ? ea : eb, GP_K0 + 1, 0); pf_thing(p, NB_FURN, NKP_FURN_COUCH, examLeft ? ea : eb, GP_K0 + 2, 0);
        pf_thing(p, NB_FURN, NKP_FURN_SINK, examLeft ? eb : ea, GP_K1, 0); pf_thing(p, NB_FURN, NKP_FURN_SHELF, examLeft ? ea : eb, GP_K1, 0);
    }
    // ---- the patients' corridor ----
    int pc = gp_room(p, RK_HALL, u, 1);
    gp_fill(p, pc, x0 + 1, GP_PC0, xp - 2, GP_PC1, mC);
    // ---- the front row: (treatment room, wc) | waiting room | assistants' room | hall ----
    int hb = xp - 2, ha = hb - 5, ab = ha - 2, aa = ab - 4;          // hall ha..hb, assistants aa..ab
    int t0, t1, w0, w1, wa, wb;                                      // the treatment room, the wc, the waiting room
    if (farEnd) { t0 = x0 + 1; t1 = t0 + 3; w0 = t1 + 2; w1 = w0 + 2; wa = w1 + 2; wb = aa - 2; }
    else { wa = x0 + 1; wb = aa - 11; t0 = wb + 2; t1 = t0 + 3; w0 = t1 + 2; w1 = w0 + 2; }
    gp_hall0 = ha;
    int hall = gp_room(p, RK_LOBBY, u, 1), ass = gp_room(p, RK_OFFICE, u, 0), wr = gp_room(p, RK_WAITING, u, 1), lab = gp_room(p, RK_EXAM, u, 1), pwc = gp_room(p, RK_WC, u, 1);
    gp_fill(p, hall, ha, GP_F0, hb, GP_F1, mC); gp_fill(p, ass, aa, GP_F0, ab, GP_F1, mW);
    gp_fill(p, wr, wa, GP_F0, wb, GP_F1, mW); gp_fill(p, lab, t0, GP_F0, t1, GP_F1, mC); gp_fill(p, pwc, w0, GP_F0, w1, GP_F1, mC);
    int walls[4] = { aa - 1, ha - 1, farEnd ? t1 + 1 : wb + 1, farEnd ? w1 + 1 : t1 + 1 };
    for (int k = 0; k < 4; k++) for (int y = GP_F0; y <= GP_F1; y++) pf_wall(p, walls[k], y, 0, mB);
    for (int x = x0 + 1; x <= hb; x++) if (pf_at(p, x, GP_F1, 0)->room && x != w0 && x != w1) gal_window(p, x, GP_YF, 0);
    // the hall: the street door (8-17), the intake desk against the assistants' room, a hatch to it
    int fd = (ha + hb) / 2 + 1;
    pf_door(p, fd, GP_YF, 0, u, 1); pf_at(p, fd, GP_YF, 0)->flags |= NB_ESCAPE; if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ fd, GP_YF, 0, 8, 17 };
    pf_door(p, ha + 2, 14, 0, 0, 0);                                         // the hall -> the patients' corridor
    pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, ha, GP_F0 + 2, 0); gal_window(p, ha - 1, GP_F0 + 2, 0);
    pf_door(p, ha - 1, GP_F0 + 4, 0, u, 0);                                  // the assistants' door behind the desk
    // the assistants' room: two desks, the phone; its door to the corridor
    pf_door(p, aa + 2, 14, 0, u, 0);
    for (int k = 0; k < 2; k++) { pf_thing(p, NB_FURN, NKP_FURN_DESK, aa + 1 + 2 * k, GP_F1 - 1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, aa + 1 + 2 * k, GP_F1 - 2, 0); }
    pf_thing(p, NB_FURN, NKP_FURN_SHELF, aa, GP_F0, 0);
    // the waiting room: two doors to the corridor, benches round the walls (4 places a doctor), toys
    pf_door(p, wa + 1, 14, 0, 0, 0); pf_door(p, wb - 1, 14, 0, 0, 0);
    int want = (4 * n + 2) / 3 + 1;
    for (int x = wa; x <= wb && gp_benches < want; x += 2) { pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, GP_F1, 0); gp_benches++; }
    for (int y = GP_F0 + 1; y < GP_F1 && gp_benches < want; y += 2) { pf_thing(p, NB_FURN, NKP_FURN_BENCH, farEnd ? wb : wa, y, 0); gp_benches++; }
    pf_thing(p, NB_FURN, NKP_FURN_CRATE, (wa + wb) / 2, GP_F0 + 2, 0);   // the toy box (goods on show: a crate)
    // the patients' wc, the assistants' treatment room (blood tests, dressings)
    pf_door(p, w0 + 1, 14, 0, 0, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, w0, GP_F1, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, w1, GP_F0 + 1, 0);
    pf_door(p, t0 + 1, 14, 0, 0, 0); pf_thing(p, NB_FURN, NKP_FURN_COUCH, t0, GP_F1 - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_COUCH, t0, GP_F1, 0);
    pf_thing(p, NB_FURN, NKP_FURN_SINK, t1, GP_F0, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, t1 - 1, GP_F1 - 1, 0); pf_thing(p, NB_FURN, NKP_FURN_DESK, t1, GP_F1 - 1, 0);
    // ---- the pharmacy: dispensary + stock at the back, the shop on the street ----
    { int st = gp_room(p, RK_STOCK, ph, 0), sh = gp_room(p, RK_SHOP, ph, 1);
      gp_fill(p, st, xp, GP_SC0, x1 - 1, 10, mC); gal_hwall(p, xp, x1 - 1, 11, 0, mB); gp_fill(p, sh, xp, 12, x1 - 1, GP_F1, mW);
      pf_door(p, xp + 4, GP_YA, 0, ph, 0); pf_door(p, xp + 1, 11, 0, ph, 0);
      int sd = xp + 5; pf_door(p, sd, GP_YF, 0, ph, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ sd, GP_YF, 0, 8, 18 };
      for (int x = xp; x <= x1 - 1; x++) if (x != sd) gal_window(p, x, GP_YF, 0);
      for (int y = 13; y <= GP_F1 - 1; y++) { pf_thing(p, NB_FURN, NKP_FURN_SHELF, xp, y, 0); pf_thing(p, NB_FURN, NKP_FURN_SHELF, x1 - 1, y, 0); }
      for (int x = xp + 3; x <= x1 - 2; x++) pf_thing(p, NB_FURN, NKP_FURN_SHELF, x, 12, 0);   // the medicines behind the counter
      pf_thing(p, NB_WS, NK_WS_COUNTER, xp + 3, 14, 0); pf_thing(p, NB_WS, NK_WS_COUNTER, xp + 4, 14, 0); pf_thing(p, NB_FURN, NKP_FURN_TILL, xp + 5, 14, 0);
      if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ xp + 1, GP_SC0, 0, 7, 2 };
      pf_thing(p, NB_FURN, NK_FURN_TABLE, xp + 2, 8, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, xp + 2, 7, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, xp + 2, 9, 0);
      pf_thing(p, NB_FURN, NK_FURN_TOILET, x1 - 1, 10, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, x1 - 1, 8, 0); }
    // the roof, the street
    for (int y = GP_YA; y <= GP_YF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mC; }
    for (int x = x0 + 1; x < x1; x += 3) if (abs(x - fd) > 1 && abs(x - (xp + 5)) > 1) pf_thing(p, NB_FURN, NKP_FURN_BIKE_RACK, x, GP_YF + 2, 0);
    p->entX = fd; p->entY = GP_YF + 1;
    NB_GEN("%d doctors; the pharmacy %s, the treatment room and the patients' wc %s, %d benches in the waiting room",
           n, mirror ? "west" : "east", farEnd ? "at the far end" : "by the waiting room", gp_benches);
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}
#endif
