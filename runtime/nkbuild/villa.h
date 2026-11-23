// nkbuild/villa.h — a VILLA: a detached family house in its own garden (a Dutch 1930s villa, or a modern
// one). NOT shelf. Checks: norms.h nb_villa (the car, the terrace, the garden's privacy, the doorbell, the
// en-suite, the groceries), caps.h (the household) and access.h.
//
// The lot, street at the bottom: a FENCE all round with a hedge inside it; the FRONT GARDEN behind a gate
// anyone may open (to ring the bell) and the gravel DRIVE behind its own gate up to the GARAGE beside the
// house; side gates (locked) into the BACK GARDEN with the TERRACE off the living room and the trees.
// Ground floor: the HALL with the stair (the front door), the STUDY at the front, the KITCHEN at the front
// with a door into the garage, the LIVING ROOM (french doors to the terrace) and the DINING ROOM at the back.
// Upstairs: the landing, the MASTER BEDROOM with its EN-SUITE bathroom, two more bedrooms, the family bathroom.
// 1930s: brick, a separate kitchen; modern: concrete and glass, the kitchen open to the dining room.
#ifndef NKBUILD_VILLA_H
#define NKBUILD_VILLA_H
#include <stdio.h>
#include "park.h"

typedef struct { int width, depth; uint32_t seed; } VillaLot;
static int vl_hx0, vl_hx1, vl_yB, vl_yF, vl_W, vl_H, vl_modern;   // (for tests)

static void villa_build(Prefab *p, const VillaLot *L) {
    NbRng rng = { L->seed * 2654435761u + 113 }; NbRng *rg = &rng;
    int W = L->width < 40 ? 40 : L->width > 64 ? 64 : L->width, H = L->depth < 48 ? 48 : L->depth > 72 ? 72 : L->depth;
    nb_gen_reset();
    // VARIATION: 1930s or modern, mirrored (the garage on either side), the house's place on the lot, trees
    int modern = nb_pick(rg, 2), mirror = nb_pick(rg, 2), shift = nb_vary ? nb_rnd(rg, 7) - 3 : 0;
    int mW = modern ? NKP_MAT_CONCRETE : NK_MAT_BRICK, mF = NK_MAT_OAK;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    int u = ++p->nunit; p->unitPeople[u] = 3 + nb_rnd(rg, 2);
    const int fy0 = 1, fyS = H - 3, fx0 = 1, fx1 = W - 2;          // the fence: back, street, sides
    int hx0 = (W - 20) / 2 + shift, hx1 = hx0 + 14, yF = fyS - 10, yB = yF - 12, gx1 = hx1 + 6;
    vl_hx0 = hx0; vl_hx1 = hx1; vl_yB = yB; vl_yF = yF; vl_W = W; vl_H = H; vl_modern = modern;
    // ---- the gardens: front (open to callers) and back (the family's) ----
    int front = pf_room(p, RK_GARDEN, u, 0), back = pf_room(p, RK_GARDEN, u, 0); p->room[front].pub = 1;
    for (int y = fy0 + 1; y < fyS; y++) for (int x = fx0 + 1; x < fx1; x++) pf_at(p, x, y, 0)->room = y > yF ? front : back;
    for (int x = fx0; x <= fx1; x++) { pf_set(p, x, fy0, 0, NKP_CELL_RAILING, NK_MAT_PINE); pf_set(p, x, fyS, 0, NKP_CELL_RAILING, NK_MAT_PINE); }
    for (int y = fy0; y <= fyS; y++) { pf_set(p, fx0, y, 0, NKP_CELL_RAILING, NK_MAT_PINE); pf_set(p, fx1, y, 0, NKP_CELL_RAILING, NK_MAT_PINE); }
    for (int x = fx0 + 1; x < fx1; x++) pf_set(p, x, fy0 + 1, 0, NK_CELL_BUSH, 0);
    for (int y = fy0 + 1; y < fyS; y++) { pf_set(p, fx0 + 1, y, 0, NK_CELL_BUSH, 0); pf_set(p, fx1 - 1, y, 0, NK_CELL_BUSH, 0); }
    // the side fences between the front and the back garden, each with a locked gate
    for (int x = fx0 + 1; x < hx0; x++) pf_set(p, x, yF, 0, NKP_CELL_RAILING, NK_MAT_PINE);
    for (int x = gx1 + 1; x < fx1; x++) pf_set(p, x, yF, 0, NKP_CELL_RAILING, NK_MAT_PINE);
    pf_door(p, hx0 - 2, yF, 0, u, 0); pf_door(p, gx1 + 2, yF, 0, u, 0);
    // the street: a gate for callers (never locked), the drive's gate (the family's key)
    int pg = hx0 + 8, dg = hx1 + 2;
    pf_door(p, pg, fyS, 0, 0, 0);
    for (int k = 0; k < 3; k++) pf_door(p, dg + k, fyS, 0, u, 0);
    for (int y = yF + 1; y < fyS; y++) { pf_floor(p, pg, y, 0, NK_MAT_GRAVEL, front); for (int k = 0; k < 3; k++) pf_floor(p, dg + k, y, 0, NK_MAT_GRAVEL, front); }
    // ---- the house: two storeys ----
    for (int z = 0; z < 2; z++) { gal_hwall(p, hx0, hx1, yB, z, mW); gal_hwall(p, hx0, hx1, yF, z, mW); gal_vwall(p, hx0, yB, yF, z, mW); gal_vwall(p, hx1, yB, yF, z, mW); gal_hwall(p, hx0, hx1, yB + 6, z, mW); }
    int hall = pf_room(p, RK_HALL, u, 0), study = pf_room(p, RK_STUDY, u, 0), kit = pf_room(p, RK_KITCHEN, u, 0), liv = pf_room(p, RK_LIVING, u, 0), din = pf_room(p, RK_DINING, u, 0);
    for (int y = yB + 7; y < yF; y++) { for (int x = hx0 + 6; x <= hx0 + 8; x++) pf_floor(p, x, y, 0, mF, hall); for (int x = hx0 + 1; x <= hx0 + 4; x++) pf_floor(p, x, y, 0, mF, study); for (int x = hx0 + 10; x <= hx1 - 1; x++) pf_floor(p, x, y, 0, NKP_MAT_CONCRETE, kit);
        pf_wall(p, hx0 + 5, y, 0, mW); pf_wall(p, hx0 + 9, y, 0, mW); }
    for (int y = yB + 1; y <= yB + 5; y++) { for (int x = hx0 + 1; x <= hx0 + 8; x++) pf_floor(p, x, y, 0, mF, liv); for (int x = hx0 + 10; x <= hx1 - 1; x++) pf_floor(p, x, y, 0, mF, din); pf_wall(p, hx0 + 9, y, 0, mW); }
    pf_stair(p, hx0 + 6, yB + 7, 0, 0, 1, hall);
    pf_door(p, hx0 + 8, yF, 0, u, 0);                     // the front door (the bell)
    pf_door(p, hx0 + 8, yB + 6, 0, 0, 0);                 // hall -> living room
    pf_door(p, hx0 + 5, yB + 10, 0, 0, 0);                // hall -> study
    pf_door(p, hx0 + 9, yB + 10, 0, 0, 0);                // hall -> kitchen
    pf_door(p, hx0 + 9, yB + 3, 0, 0, 0);                 // living <-> dining
    if (modern) { for (int x = hx0 + 10; x <= hx1 - 1; x++) { pf_wall(p, x, yB + 6, 0, mW); } pf_door(p, hx0 + 11, yB + 6, 0, 0, 0); pf_door(p, hx0 + 12, yB + 6, 0, 0, 0); }   // modern: the kitchen open to the dining room through a wide double door
    else pf_door(p, hx0 + 11, yB + 6, 0, 0, 0);
    // windows: big at the back (the french doors onto the terrace), the street side
    for (int x = hx0 + 1; x <= hx1 - 1; x++) { if (x != hx0 + 5 && x != hx0 + 9) { gal_window(p, x, yB, 0); gal_window(p, x, yB, 1); }
        if (x != hx0 + 8 && x != hx0 + 5 && x != hx0 + 9 && (modern || x % 2)) gal_window(p, x, yF, 0); if (x != hx0 + 5 && x != hx0 + 9) gal_window(p, x, yF, 1); }
    pf_door(p, hx0 + 4, yB, 0, u, 0); pf_door(p, hx0 + 5, yB, 0, u, 0);   // the french doors (locked when nobody is home)
    // the garage: beside the kitchen, its door on the drive, a door into the kitchen
    { int gar = pf_room(p, RK_GARAGE, u, 0);
      for (int y = yB + 5; y < yF; y++) for (int x = hx1 + 1; x < gx1; x++) pf_floor(p, x, y, 0, NKP_MAT_CONCRETE, gar);
      gal_hwall(p, hx1, gx1, yB + 4, 0, mW); gal_vwall(p, gx1, yB + 4, yF, 0, mW); gal_hwall(p, hx1, gx1, yF, 0, mW);
      for (int k = 0; k < 3; k++) pf_door(p, dg + k, yF, 0, u, 0);   // the up-and-over door
      pf_door(p, hx1, yB + 10, 0, 0, 0);                                     // into the kitchen: the groceries
      pf_door(p, gx1 - 2, yB + 4, 0, u, 0);                                  // out the back to the garden
      pf_thing(p, NB_FURN, NKP_FURN_BIKE_RACK, gx1 - 1, yB + 6, 0); pf_thing(p, NB_FURN, NKP_FURN_SHELF, hx1 + 1, yF - 1, 0);
      for (int y = yB + 4; y <= yF; y++) for (int x = hx1; x <= gx1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = NKP_MAT_CONCRETE; } }
    // the terrace off the living room
    { int ter = pf_room(p, RK_TERRACE, u, 0);
      for (int y = yB - 4; y < yB; y++) for (int x = hx0 + 1; x <= hx0 + 8; x++) pf_floor(p, x, y, 0, modern ? NKP_MAT_CONCRETE : NK_MAT_SLATE, ter);
      pf_thing(p, NB_FURN, NK_FURN_TABLE, hx0 + 6, yB - 2, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, hx0 + 5, yB - 2, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, hx0 + 7, yB - 2, 0);
      pf_thing(p, NB_FURN, NK_FURN_CHAIR, hx0 + 6, yB - 3, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, hx0 + 2, yB - 3, 0); }
    // furnish the ground floor
    row_living(p, rg, liv, 0, hx0 + 1, yB + 1, hx0 + 8, yB + 5, 0);   // (0: the sofa and the tv; the table is in the dining room)
    row_table(p, rg, din, 0, hx0 + 10, yB + 1, hx1 - 1, yB + 5, p->unitPeople[u]);
    row_kitchen(p, rg, kit, 0, hx0 + 10, yB + 7, hx1 - 1, yF - 1);
    pf_thing(p, NB_FURN, NKP_FURN_DESK, hx0 + 1, yB + 8, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, hx0 + 2, yB + 8, 0); pf_thing(p, NB_FURN, NKP_FURN_SHELF, hx0 + 1, yF - 1, 0);
    // ---- upstairs ----
    { int land = pf_room(p, RK_HALL, u, 1), fb = pf_room(p, RK_BATH, u, 1), mb = pf_room(p, RK_BEDROOM, u, 1), en = pf_room(p, RK_BATH, u, 1), b2 = pf_room(p, RK_BEDROOM, u, 1), b3 = pf_room(p, RK_BEDROOM, u, 1);
      for (int y = yB + 1; y < yF; y++) { for (int x = hx0 + 6; x <= hx0 + 8; x++) pf_floor(p, x, y, 1, mF, y <= yB + 3 ? fb : land); pf_wall(p, hx0 + 5, y, 1, mW); pf_wall(p, hx0 + 9, y, 1, mW); }
      for (int x = hx0 + 6; x <= hx0 + 8; x++) pf_wall(p, x, yB + 4, 1, mW);
      for (int x = hx0 + 6; x <= hx0 + 8; x++) pf_floor(p, x, yB + 6, 1, mF, land);
      pf_stair(p, hx0 + 6, yB + 7, 0, 1, 1, land);
      pf_door(p, hx0 + 7, yB + 4, 1, 0, 0);                                   // the family bathroom
      for (int y = yB + 1; y <= yB + 5; y++) for (int x = hx0 + 1; x <= hx0 + 4; x++) pf_floor(p, x, y, 1, mF, mb);
      for (int y = yB + 7; y < yF; y++) for (int x = hx0 + 1; x <= hx0 + 4; x++) pf_floor(p, x, y, 1, NKP_MAT_CONCRETE, en);
      for (int y = yB + 1; y <= yB + 5; y++) for (int x = hx0 + 10; x <= hx1 - 1; x++) pf_floor(p, x, y, 1, mF, b2);
      for (int y = yB + 7; y < yF; y++) for (int x = hx0 + 10; x <= hx1 - 1; x++) pf_floor(p, x, y, 1, mF, b3);
      pf_door(p, hx0 + 5, yB + 5, 1, 0, 0); pf_door(p, hx0 + 2, yB + 6, 1, 0, 0);   // the master bedroom; its en-suite through it
      pf_door(p, hx0 + 9, yB + 5, 1, 0, 0); pf_door(p, hx0 + 9, yB + 9, 1, 0, 0);
      row_bedroom(p, rg, mb, 1, hx0 + 1, yB + 1, hx0 + 4, yB + 5, 1, 0, 0);
      row_bath(p, rg, en, 1, hx0 + 1, yB + 7, hx0 + 4, yF - 1);
      row_bath(p, rg, fb, 1, hx0 + 6, yB + 1, hx0 + 8, yB + 3);
      row_bedroom(p, rg, b2, 1, hx0 + 10, yB + 1, hx1 - 1, yB + 5, 0, p->unitPeople[u] >= 4 ? 2 : 1, 1);
      row_bedroom(p, rg, b3, 1, hx0 + 10, yB + 7, hx1 - 1, yF - 1, 0, 1, 1); }
    for (int y = yB; y <= yF; y++) for (int x = hx0; x <= hx1; x++) { NbCell *c = pf_at(p, x, y, 2); c->flags |= NB_FLOOR; c->floorMat = modern ? NKP_MAT_CONCRETE : NK_MAT_SLATE; }
    // ---- trees in the gardens (2 m clear of the house, the paths, the fences) ----
    for (int k = 0, n = 0; k < 400 && n < 6; k++) {
        int x = fx0 + 3 + nb_rnd(rg, fx1 - fx0 - 5), y = fy0 + 3 + nb_rnd(rg, fyS - fy0 - 5), ok = 1;
        for (int yy = y - 2; yy <= y + 2 && ok; yy++) for (int xx = x - 2; xx <= x + 2 && ok; xx++) { const NbCell *c = &p->c[0][yy][xx];
            if (!c->room || (c->room != back && c->room != front) || c->cell != NK_CELL_AIR || (c->flags & NB_FLOOR) || pf_thing_at(p, xx, yy, 0) >= 0 || p->c[1][yy][xx].cell != NK_CELL_AIR || (p->c[1][yy][xx].flags & NB_FLOOR)) ok = 0; }
        if (!ok) continue;
        int far = 1; for (int yy = y - 5; yy <= y + 5 && far; yy++) for (int xx = x - 5; xx <= x + 5; xx++) if (pf_in(p, xx, yy, 0) && p->c[0][yy][xx].cell == NK_CELL_TREE_TRUNK) { far = 0; break; }
        if (!far) continue;
        pk_tree(p, x, y); n++;
    }
    p->ndwell = 1;
    p->entX = pg; p->entY = fyS + 1;
    NB_GEN("%s; the garage %s, %d people", modern ? "modern" : "1930s", mirror ? "left" : "right", p->unitPeople[u]);
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}
#endif
