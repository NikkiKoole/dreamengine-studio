// nkbuild/microrayon.h — a MICRORAYON (micro-district) courtyard: the Soviet planning unit round the panel
// blocks. NOT shelf. Checks: norms.h nb_microrayon (+ every block's own household and access checks).
//
// A real microrayon is 300-500 m across; the bench's site (124 x 96 m) holds one courtyard of it, so the
// school (in the next microrayon over) is left out. Three KHRUSHCHYOVKA blocks from the catalogue
// (khrush.h), copied in with pf_blit: one along the north, one along the south street turned a half (so
// its entrances face the courtyard too: you came in from the yard), one turned a quarter to close the
// west. In the courtyard: a KINDERGARTEN (detsky sad: two group rooms with their own toilets, a kitchen,
// a fenced play yard reached only through the groups), a PLAYGROUND in front of each block, and a
// GASTRONOM (the grocery) on the street corner, stocked from the courtyard side.
// Each block's sections keep their own street doors and keys (pf_blit's group offset keeps the blocks'
// keys apart).
#ifndef NKBUILD_MICRORAYON_H
#define NKBUILD_MICRORAYON_H
#include <stdio.h>
#include "khrushch.h"

typedef struct { int sections; uint32_t seed; } MicroLot;
static Prefab mr_block;
static int mr_blocks, mr_flats;

static void mr_kindergarten(Prefab *p, NbRng *rg, int kx0, int ky0) {
    const int mB = NK_MAT_BRICK;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_KINDERGARTEN + 1;
    int x1 = kx0 + 21, y1 = ky0 + 11;
    gal_hwall(p, kx0, x1, ky0, 0, mB); gal_hwall(p, kx0, x1, y1, 0, mB); gal_vwall(p, kx0, ky0, y1, 0, mB); gal_vwall(p, x1, ky0, y1, 0, mB);
    int hall = pf_room(p, RK_LOBBY, u, 0); p->room[hall].pub = 1;   // where the parents hand the children over
    for (int y = ky0 + 1; y <= ky0 + 2; y++) for (int x = kx0 + 1; x < x1; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, hall);
    gal_hwall(p, kx0 + 1, x1 - 1, ky0 + 3, 0, mB);
    pf_door(p, kx0, ky0 + 1, 0, u, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ kx0, ky0 + 1, 0, 7, 19 };
    // the kitchen, two group rooms (each with its own toilet and sink), their doors to the yard
    int kit = pf_room(p, RK_KITCHEN, u, 0);
    for (int y = ky0 + 4; y < y1; y++) for (int x = kx0 + 1; x <= kx0 + 5; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, kit);
    gal_vwall(p, kx0 + 6, ky0 + 3, y1, 0, mB); pf_door(p, kx0 + 3, ky0 + 3, 0, u, 0);
    pf_thing(p, NB_WS, NK_WS_STOVE, kx0 + 1, ky0 + 4, 0); pf_thing(p, NB_WS, NK_WS_COUNTER, kx0 + 2, ky0 + 4, 0);
    pf_thing(p, NB_FURN, NKP_FURN_SINK, kx0 + 5, ky0 + 4, 0); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, kx0 + 5, ky0 + 5, 0);
    for (int g = 0; g < 2; g++) {
        int a = g ? kx0 + 15 : kx0 + 7, b = g ? x1 - 1 : kx0 + 13;
        int gr = pf_room(p, RK_NURSERY, u, 0);
        for (int y = ky0 + 4; y < y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, NK_MAT_OAK, gr);
        if (!g) gal_vwall(p, b + 1, ky0 + 3, y1, 0, mB);
        pf_door(p, a + 2, ky0 + 3, 0, u, 0);       // from the hall: the staff's key
        gal_windows(p, a, b, y1, 0, 2);
        gal_door(p, a + 3, y1, 0);                 // out to the play yard (after the windows: a window must not take its place)
        row_table(p, rg, gr, 0, a, ky0 + 4, b, y1 - 1, 4); row_table(p, rg, gr, 0, a, ky0 + 4, b, y1 - 1, 4);
        pf_thing(p, NB_FURN, NK_FURN_TOILET, b, ky0 + 4, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, b, ky0 + 5, 0);
        for (int k = 0; k < 3; k++) gal_place(p, rg, gr, 0, a, ky0 + 4, b, y1 - 1, NB_FURN, NKP_FURN_MATTRESS, PL_WALL, 0, 0);
    }
    // the play yard: fenced, reached only through the group rooms
    int yd = pf_room(p, RK_YARD, u, 0);
    for (int y = y1 + 1; y <= y1 + 6; y++) for (int x = kx0 + 1; x < x1; x++) pf_at(p, x, y, 0)->room = yd;
    for (int x = kx0; x <= x1; x++) pf_set(p, x, y1 + 7, 0, NKP_CELL_RAILING, NK_MAT_IRON);
    for (int y = y1 + 1; y <= y1 + 7; y++) { pf_set(p, kx0, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, x1, y, 0, NKP_CELL_RAILING, NK_MAT_IRON); }
    if (p->npile < NB_MAXPILE) { p->pile[p->npile] = (NbPile){ kx0 + 8, y1 + 3, 0, 3, 2, 1 }; p->pile[p->npile].item[0] = NK_ITEM_SAND; p->npile++; }   // the sandpit
    for (int y = ky0; y <= y1; y++) for (int x = kx0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_SLATE; }
}
static void mr_gastronom(Prefab *p, NbRng *rg, int gx0, int gy0) {
    const int mB = NK_MAT_BRICK;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_GROCER + 1;
    int x1 = gx0 + 15, y1 = gy0 + 11;
    gal_hwall(p, gx0, x1, gy0, 0, mB); gal_hwall(p, gx0, x1, y1, 0, mB); gal_vwall(p, gx0, gy0, y1, 0, mB); gal_vwall(p, x1, gy0, y1, 0, mB);
    int stock = pf_room(p, RK_STOCK, u, 0), shop = pf_room(p, RK_SHOP, u, 0); p->room[shop].pub = 1;
    for (int y = gy0 + 1; y <= gy0 + 4; y++) for (int x = gx0 + 1; x < x1; x++) pf_floor(p, x, y, 0, NKP_MAT_CONCRETE, stock);
    gal_hwall(p, gx0 + 1, x1 - 1, gy0 + 5, 0, mB);
    for (int y = gy0 + 6; y < y1; y++) for (int x = gx0 + 1; x < x1; x++) pf_floor(p, x, y, 0, NKP_MAT_CONCRETE, shop);
    pf_door(p, gx0 + 2, gy0 + 5, 0, u, 0);         // the stockroom: staff only
    pf_door(p, x1 - 3, gy0, 0, u, 0);              // the back door, on the courtyard: deliveries
    int dx = (gx0 + x1) / 2; pf_door(p, dx, y1, 0, u, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ dx, y1, 0, 8, 20 };
    for (int x = gx0 + 1; x < x1; x += 3) if (x != dx) gal_window(p, x, y1, 0);
    for (int x = gx0 + 2; x <= x1 - 2; x++) pf_thing(p, NB_FURN, NKP_FURN_SHELF, x, gy0 + 6, 0);   // the shelves behind the counter
    pf_thing(p, NB_WS, NK_WS_COUNTER, gx0 + 4, gy0 + 8, 0); pf_thing(p, NB_FURN, NKP_FURN_TILL, gx0 + 5, gy0 + 8, 0);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, gx0 + 1, gy0 + 1, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, gx0 + 1, gy0 + 2, 0);
    row_table(p, rg, stock, 0, gx0 + 3, gy0 + 1, gx0 + 7, gy0 + 4, 2);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ gx0 + 9, gy0 + 1, 0, 4, 3 };
    for (int y = gy0; y <= y1; y++) for (int x = gx0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NKP_MAT_CONCRETE; }
}
static void mr_playground(Prefab *p, int x0, int y0, int w, int h) {
    int r = pf_room(p, RK_PLAYGROUND, 0, 0); p->room[r].pub = 1;
    for (int y = y0; y < y0 + h; y++) for (int x = x0; x < x0 + w; x++) pf_at(p, x, y, 0)->room = r;
    pf_thing(p, NB_FURN, NKP_FURN_BENCH, x0, y0, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, x0 + w - 1, y0 + h - 1, 0);
    if (p->npile < NB_MAXPILE) { p->pile[p->npile] = (NbPile){ x0 + w / 2 - 1, y0 + 1, 0, 3, 2, 1 }; p->pile[p->npile].item[0] = NK_ITEM_SAND; p->npile++; }   // the sandpit
}
// a block of s sections, fitted to maxW (sections dropped until it fits)
static void mr_make_block(NbRng *rg, int s, int maxW) {
    for (; s >= 1; s--) { KhrLot K = { s, 5, nb_rand(rg) }; khr_build(&mr_block, &K); if (mr_block.w <= maxW) return; }
}
static void mr_build(Prefab *p, const MicroLot *L) {
    NbRng rng = { L->seed * 2654435761u + 51 }; NbRng *rg = &rng;
    const int W = 124, H = 96;
    pf_clear(p, W, H, 6);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    mr_blocks = 0; mr_flats = 0;
    int ns = L->sections < 1 ? 1 : L->sections > 4 ? 4 : L->sections;
    // VARIATION: the blocks' sections (from the catalogue), the kindergarten's place, the shop's corner
    nb_gen_reset();
    int kgx = 44 + (nb_vary ? nb_rnd(rg, 12) : 0), kgy = 34 + (nb_vary ? nb_rnd(rg, 4) : 0);
    // the north block (entrances south, into the courtyard)
    mr_make_block(rg, ns + 1, W - 20); int nW = mr_block.w; mr_flats += kh_flats;
    pf_blit_goff = 0; pf_blit(p, &mr_block, 20, 0, 0); mr_blocks++;
    // the south block, turned a half (entrances north), leaving the street corner for the gastronom
    mr_make_block(rg, ns, W - 20 - 30); int sW = mr_block.w; mr_flats += kh_flats;
    pf_blit_goff = 8; pf_blit(p, &mr_block, 20, H - mr_block.h, 2); mr_blocks++;
    // the west block, turned a quarter (entrances east)
    mr_make_block(rg, ns > 2 ? 2 : ns, H - 40); int wW = mr_block.w; mr_flats += kh_flats;
    pf_blit_goff = 16; pf_blit(p, &mr_block, 0, 20, 1); mr_blocks++;
    // a playground in front of each block, the kindergarten in the middle, the gastronom on the corner
    mr_playground(p, 20 + nW / 2 - 6, 22, 12, 5);
    mr_playground(p, 20 + sW / 2 - 6, H - 20 - 7, 12, 5);
    mr_playground(p, 22, 20 + wW / 2 - 6, 5, 12);
    mr_kindergarten(p, rg, kgx, kgy);
    mr_gastronom(p, rg, W - 22, H - 16);
    p->ndwell = mr_flats;
    nb_gen_reset();   // (each block's build wrote its own)
    NB_GEN("blocks of %d, %d and %d m, the kindergarten at %d,%d, %d flats", nW, sW, wW, kgx, kgy, mr_flats);
    p->entX = 60; p->entY = H - 1;
    pf_finish(p);
}
#endif
