// nkbuild/nightshop.h — a NIGHT SHOP (a Dutch avondwinkel; an off-licence): a narrow shop house, the shop
// open 16:00-01:00 when the supermarkets are shut, the shopkeeper's family living above. NOT shelf.
// Checks: norms.h nb_nightshop, access.h (sell, show, deliveries, the queue), caps.h (the flat above).
//
// Ground floor, back to front: the alley | the STOCKROOM (the back door for the crates; the stair up to
// the flat) | behind the counter: the SPIRITS AND TOBACCO cabinets, only ever handed over the counter |
// the COUNTER: a line of counters with a till, wall to wall, a flap the shopkeeper lifts | the customers'
// side: open fridges of beer and soft drinks, shelves of crisps and sweets | the shop window, the door.
// Above: the living room over the shop, the kitchen at the back; the bedroom and the bathroom above that.
#ifndef NKBUILD_NIGHTSHOP_H
#define NKBUILD_NIGHTSHOP_H
#include <stdio.h>
#include "row.h"

typedef struct { int width; uint32_t seed; } NightLot;
static int ns_x0, ns_a, ns_b, ns_door, ns_flap;   // (for tests)
enum { NS_YB = 2, NS_S0 = 3, NS_S1 = 7, NS_W1 = 8, NS_C0 = 9, NS_C1 = 10, NS_CTR = 11, NS_F0 = 12, NS_F1 = 16, NS_YF = 17, NS_H = 21 };

static void night_build(Prefab *p, const NightLot *L) {
    NbRng rng = { L->seed * 2654435761u + 103 }; NbRng *rg = &rng;
    int w = L->width < 8 ? 8 : L->width > 11 ? 11 : L->width;
    const int mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mW = NK_MAT_PINE;
    nb_gen_reset();
    // VARIATION: mirrored (the stair and the flap on either side), the street door's place, a gondola down the middle
    int mirror = nb_pick(rg, 2), dpos = nb_pick(rg, 3), gond = w >= 9 && nb_pick(rg, 2);
    int x0 = 1, a = x0 + 1, b = a + w - 1, x1 = b + 1, W = x1 + 2;
    pf_clear(p, W, NS_H, 4);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    ns_x0 = x0; ns_a = a; ns_b = b;
    int u = ++p->nunit; p->unitPeople[u] = 2 + nb_rnd(rg, 2); p->unitShop[u] = SHOP_NIGHTSHOP + 1;
    for (int z = 0; z < 3; z++) { gal_hwall(p, x0, x1, NS_YB, z, mB); gal_hwall(p, x0, x1, NS_YF, z, mB); gal_vwall(p, x0, NS_YB, NS_YF, z, mB); gal_vwall(p, x1, NS_YB, NS_YF, z, mB); gal_hwall(p, x0, x1, NS_W1, z, mB); }
    // ---- ground floor: the stockroom (the stair up at its side), the shop ----
    int st = pf_room(p, RK_STOCK, u, 0), sh = pf_room(p, RK_SHOP, u, 0); p->room[sh].pub = 1;
    for (int y = NS_S0; y <= NS_S1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, mC, st);
    for (int y = NS_C0; y <= NS_F1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, mW, sh);
    pf_door(p, a + 1, NS_YB, 0, u, 0);                     // the back door: crates of beer off the van
    pf_door(p, a + 1, NS_W1, 0, u, 0);                     // stock -> behind the counter
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ a, NS_S0, 0, b - 4 - a + 1, 2 };
    // the counter: wall to wall, the flap at the stair's end (the shopkeeper comes through from the back)
    int flap = b; ns_flap = flap;
    for (int x = a; x <= b; x++) if (x != flap) pf_thing(p, NB_FURN, NKP_FURN_CHECKOUT, x, NS_CTR, 0);
    pf_door(p, flap, NS_CTR, 0, u, 0);
    for (int x = a; x <= b; x++) if (x != a + 1) pf_thing(p, NB_FURN, NKP_FURN_SPIRITS, x, NS_C0, 0);   // behind it: spirits, tobacco
    // the customers' side: fridges down one wall, shelves down the other, a gondola if it's wide
    for (int y = NS_F0 + 1; y <= NS_F1 - 1; y++) { pf_thing(p, NB_FURN, NKP_FURN_CHILLER, a, y, 0); pf_thing(p, NB_FURN, NKP_FURN_SHELF, b, y, 0); }
    int dx = dpos == 0 ? (a + b) / 2 : dpos == 1 ? a + 2 : b - 2; ns_door = dx;
    if (gond) { int gx = (a + b) / 2; if (abs(gx - dx) <= 1) gx = dx < (a + b) / 2 ? b - 3 : a + 3;
        for (int y = NS_F0 + 2; y <= NS_F1 - 2; y++) pf_thing(p, NB_FURN, NKP_FURN_SHELF, gx, y, 0); }
    for (int x = a; x <= b; x++) gal_window(p, x, NS_YF, 0);
    pf_door(p, dx, NS_YF, 0, u, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ dx, NS_YF, 0, 16, 1 };
    // ---- the stair: in the stockroom's side, up to the flat (two floors) ----
    int sx = b - 2;
    for (int z = 0; z < 3; z++) {
        if (z) { int hall = pf_room(p, RK_HALL, u, z); for (int y = NS_S0; y <= NS_S1; y++) for (int x = sx; x <= b; x++) pf_floor(p, x, y, z, mW, hall);
                 pf_stair(p, sx, NS_S0, 0, z, 2, hall); }
        else pf_stair(p, sx, NS_S0, 0, 0, 2, st);
    }
    for (int y = NS_S0; y <= NS_S1; y++) pf_wall(p, sx - 1, y, 0, mB);   // (the stair walled off from the crates)
    pf_door(p, sx - 1, NS_S1, 0, 0, 0);
    // ---- first floor: the kitchen at the back, the living room over the shop ----
    { int kit = pf_room(p, RK_KITCHEN, u, 1), liv = pf_room(p, RK_LIVING, u, 1);
      for (int y = NS_S0; y <= NS_S1; y++) { for (int x = a; x <= sx - 2; x++) pf_floor(p, x, y, 1, mW, kit); pf_wall(p, sx - 1, y, 1, mB); }
      pf_door(p, sx - 1, NS_S1 - 1, 1, 0, 0);
      for (int y = NS_C0; y <= NS_F1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 1, mW, liv);
      pf_door(p, b - 1, NS_W1, 1, 0, 0);
      gal_windows(p, a, sx - 2, NS_YB, 1, 1); gal_windows(p, a, b, NS_YF, 1, 2);
      row_kitchen(p, rg, kit, 1, a, NS_S0, sx - 2, NS_S1);
      row_living(p, rg, liv, 1, a, NS_C0, b, NS_F1, p->unitPeople[u]); }
    // ---- second floor: the bathroom at the back, the bedroom at the front ----
    { int bath = pf_room(p, RK_BATH, u, 2), bed = pf_room(p, RK_BEDROOM, u, 2);
      for (int y = NS_S0; y <= NS_S1; y++) { for (int x = a; x <= sx - 2; x++) pf_floor(p, x, y, 2, mC, bath); pf_wall(p, sx - 1, y, 2, mB); }
      pf_door(p, sx - 1, NS_S1 - 1, 2, 0, 0);
      for (int y = NS_C0; y <= NS_F1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 2, mW, bed);
      pf_door(p, b - 1, NS_W1, 2, 0, 0);
      gal_windows(p, a, b, NS_YF, 2, 2);
      row_bath(p, rg, bath, 2, a, NS_S0, sx - 2, NS_S1);
      row_bedroom(p, rg, bed, 2, a, NS_C0, b, NS_F1, 1, p->unitPeople[u] - 2, 0); }
    for (int y = NS_YB; y <= NS_YF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 3); c->flags |= NB_FLOOR; c->floorMat = mC; }
    p->entX = dx; p->entY = NS_YF + 1;
    NB_GEN("%d m wide; the stair and the flap %s, the door %s%s", w, mirror ? "left" : "right", dpos == 0 ? "in the middle" : dpos == 1 ? "to the left" : "to the right", gond ? ", a gondola down the middle" : "");
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}
#endif
