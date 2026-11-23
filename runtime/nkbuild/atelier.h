// nkbuild/atelier.h — a GARMENT ATELIER (confectie-atelier), legal or a SWEATSHOP. NOT shelf.
//
// The illegal garment workshops of 1990s Amsterdam: an old two-storey workshop on a back street,
// sewing machines upstairs. One generator, two versions, same building:
//   LEGAL      sewing machines in rows with 2 m aisles, two toilets, glass windows, a lunch table,
//              the front door and the back door open from the inside (panic bars), a back stair
//              from the sewing room down to the storeroom: two independent ways out
//   SWEATSHOP  machines packed shoulder to shoulder with 1 m aisles, one toilet, the windows boarded
//              up, no lunch table, mattresses in the storeroom, the doors locked (the boss has the key)
//              and the back stair walled in by clothes racks
// The norms (norms.h) pass for the legal one and name exactly what the sweatshop breaks; nothing here
// is a generator BUG either way.
//
// Plan, back (alley, low y) to front (street, high y), x0..x1 inside, a side alley on the right
// (the right wall carries windows):
//   ground: storeroom (back stair up, back door, wc) | cutting room (cutting tables, irons, cloth,
//           the lunch table) | entrance hall (the steep front stair) + the boss's office
//   upstairs: the sewing room over everything; the front stair arrives by the hall, the back stair
//           by the storeroom; (legal) a second wc in the back corner
#ifndef NKBUILD_ATELIER_H
#define NKBUILD_ATELIER_H
#include "row.h"

typedef struct { int width, depth, sweat; uint32_t seed; } AtelierLot;
static int atl_machines;

static void atelier_build(Prefab *p, const AtelierLot *L) {
    NbRng rng = { L->seed * 2166136261u + 3 }; NbRng *rg = &rng;
    int W = L->width < 10 ? 10 : L->width > 16 ? 16 : L->width, D = L->depth < 16 ? 16 : L->depth > 24 ? 24 : L->depth;
    int sweat = L->sweat;
    nb_gen_reset();
    int mirror = nb_pick(rg, 2);   // VARIATION: the side alley (and its windows) on either side
    NB_GEN("side alley on the %s", mirror ? "left" : "right");
    const int m = 1, x0 = m + 1, x1 = x0 + W - 1, yB = 2, yF = yB + D + 1;
    pf_clear(p, x1 + 4, yF + 3, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    atl_machines = 0;
    const int mBrick = NK_MAT_BRICK, mCon = NKP_MAT_CONCRETE, mWood = NK_MAT_PINE;
#define Y(ly) (yB + 1 + (ly))
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_ATELIER + 1;
    // a window: glass when legal, boarded up (a wooden wall: no light) in the sweatshop, but one
    #define WIN(X, Y_, Z) do { if (sweat && nb_rnd(rg, 6)) pf_wall(p, X, Y_, Z, mWood); else gal_window(p, X, Y_, Z); } while (0)
    for (int z = 0; z <= 1; z++) {
        gal_hwall(p, x0 - 1, x1 + 1, yB, z, mBrick); gal_hwall(p, x0 - 1, x1 + 1, yF, z, mBrick);
        gal_vwall(p, x0 - 1, yB, yF, z, mBrick); gal_vwall(p, x1 + 1, yB, yF, z, mBrick);
        for (int y = Y(0); y <= Y(D - 1); y++) for (int x = x0; x <= x1; x++) pf_floor(p, x, y, z, z ? mWood : mCon, 0);
    }
    // ===== ground floor =====
    int z = 0;
    int hall = pf_room(p, RK_HALL, u, z), office = pf_room(p, RK_OFFICE, u, z), cut = pf_room(p, RK_CUTTING, u, z);
    int store = pf_room(p, RK_STOCK, u, z), wc = pf_room(p, RK_WC, u, z);
    for (int ly = 0; ly < D; ly++) for (int x = x0; x <= x1; x++)
        pf_at(p, x, Y(ly), z)->room = ly >= D - 3 ? (x <= x0 + 2 ? hall : office) : ly >= 4 ? cut : (x >= x1 - 1 ? wc : store);
    gal_vwall(p, x0 + 3, Y(D - 3), Y(D - 1), z, mBrick); gal_door(p, x0 + 3, Y(D - 2), z);   // hall | office
    gal_hwall(p, x0, x1, Y(D - 4), z, mBrick); gal_door(p, x0 + 2, Y(D - 4), z);              // hall -> cutting room
    gal_hwall(p, x0, x1, Y(3), z, mBrick); gal_door(p, x0 + 3, Y(3), z);                     // cutting -> storeroom
    gal_vwall(p, x1 - 2, Y(0), Y(2), z, mBrick); gal_door(p, x1 - 2, Y(1), z);               // storeroom -> wc
    pf_set(p, x0, Y(D - 3), z, NK_CELL_RAMP_N, mWood);                                       // the steep front stair
    pf_set(p, x0, Y(1), z, NK_CELL_RAMP_N, mWood);                                           // the back stair
    for (int x = x0 + 4; x <= x1; x++) if ((x - x0) % 2 == 0) WIN(x, yF, z);                 // office front windows
    for (int ly = 4; ly <= D - 5; ly += 2) WIN(x1 + 1, Y(ly), z);                            // the cutting room's side windows
    pf_door(p, x0 + 1, yF, z, u, 0); pf_door(p, x0 + 1, yB, z, u, 0);                        // front + back door: the boss's key
    if (!sweat) { pf_at(p, x0 + 1, yF, z)->flags |= NB_ESCAPE; pf_at(p, x0 + 1, yB, z)->flags |= NB_ESCAPE; }   // panic bars
    // furnish the ground floor
    gal_place(p, rg, office, z, x0 + 4, Y(D - 3), x1, Y(D - 1), NB_FURN, NKP_FURN_DESK, PL_WALL, 0, 0);
    gal_place(p, rg, office, z, x0 + 4, Y(D - 3), x1, Y(D - 1), NB_FURN, NK_FURN_CHAIR, PL_ANY, 0, 0);
    int tables = sweat ? 3 : 2;
    for (int i = 0; i < tables; i++) gal_place(p, rg, cut, z, x0 + 1, Y(4), x1 - 1, Y(D - 5), NB_FURN, NKP_FURN_CUTTING_TABLE, PL_OPEN, 0, 0);
    for (int i = 0; i < (sweat ? 2 : 1); i++) gal_place(p, rg, cut, z, x0, Y(4), x1, Y(D - 5), NB_FURN, NKP_FURN_IRON, PL_WALL, 0, 0);
    if (!sweat) row_table(p, rg, cut, z, x0, Y(4), x1, Y(D - 5), 4);                       // the lunch table
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ x1 - 1, Y(D - 6), z, 2, 2, 1, { NK_ITEM_CLOTH } };
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ x0 + 2, Y(0), z, 3, 2, 1, { NK_ITEM_GRASS_TUNIC } };
    pf_thing(p, NB_FURN, NK_FURN_TOILET, x1, Y(0), z); pf_thing(p, NB_FURN, NKP_FURN_SINK, x1, Y(2), z);
    if (sweat) for (int i = 0; i < 3; i++) pf_thing(p, NB_FURN, NKP_FURN_MATTRESS, x0 + 5 + i, Y(1), z);   // they sleep here

    // ===== upstairs: the sewing room =====
    z = 1;
    int sew = pf_room(p, RK_SEWING, u, z);
    for (int ly = 0; ly < D; ly++) for (int x = x0; x <= x1; x++) pf_at(p, x, Y(ly), z)->room = sew;
    { NbCell *c = pf_at(p, x0, Y(D - 3), z); c->flags &= ~NB_FLOOR; c->room = 0; }          // the wells above both stairs
    { NbCell *c = pf_at(p, x0, Y(1), z); c->flags &= ~NB_FLOOR; c->room = 0; }
    if (!sweat) {   // a second toilet upstairs, back corner
        int wc2 = pf_room(p, RK_WC, u, z);
        for (int ly = 0; ly <= 1; ly++) for (int x = x1 - 1; x <= x1; x++) pf_at(p, x, Y(ly), z)->room = wc2;
        gal_vwall(p, x1 - 2, Y(0), Y(1), z, mBrick); gal_hwall(p, x1 - 2, x1, Y(2), z, mBrick); gal_door(p, x1 - 1, Y(2), z);
        pf_thing(p, NB_FURN, NK_FURN_TOILET, x1, Y(0), z); pf_thing(p, NB_FURN, NKP_FURN_SINK, x1 - 1, Y(0), z);
    }
    for (int x = x0 + 1; x <= x1; x += 2) WIN(x, yF, z);
    for (int x = x0 + 2; x <= x1 - 3; x += 2) WIN(x, yB, z);
    for (int ly = 2; ly <= D - 2; ly += 2) WIN(x1 + 1, Y(ly), z);
    // rows of machines, the operator's chair behind each (south). Legal: a gap between machines and
    // two aisle rows per line; sweatshop: shoulder to shoulder, one aisle row.
    int step = sweat ? 1 : 2, lineRows = sweat ? 3 : 4, xs = sweat ? x0 + 1 : x0 + 2;
    for (int ly = sweat ? 2 : 4; ly + 1 <= (sweat ? D - 3 : D - 4); ly += lineRows)   // legal: row 3 stays free in front of the upstairs wc door
        for (int x = xs; x <= x1 - (sweat ? 0 : 1); x += step) {
            if (pf_at(p, x, Y(ly), z)->room != sew || pf_at(p, x, Y(ly + 1), z)->room != sew) continue;
            pf_thing(p, NB_FURN, NKP_FURN_SEWING_MACHINE, x, Y(ly), z);
            pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, Y(ly + 1), z);
            atl_machines++;
        }
    gal_place(p, rg, sew, z, x0 + 2, Y(D - 3), x1, Y(D - 1), NB_FURN, NKP_FURN_CLOTHES_RACK, PL_WALL, 0, 0);
    if (!sweat) {   // a legal workshop sizes its toilets to its workforce: one per 15 workers
        int workers = atl_machines + 2 * tables + 1, have = 2;
        if (have < (workers + 14) / 15) { pf_thing(p, NB_FURN, NK_FURN_TOILET, x1 - 1, Y(0), 0); have++; }   // ground wc, second pan
        if (have < (workers + 14) / 15) { pf_thing(p, NB_FURN, NK_FURN_TOILET, x1, Y(1), 1); have++; }       // upstairs, second pan
    }
    if (sweat) {   // racks stacked across the way to the back stair: it might as well not be there
        pf_thing(p, NB_FURN, NKP_FURN_CLOTHES_RACK, x0 + 1, Y(0), z);
        pf_thing(p, NB_FURN, NKP_FURN_CLOTHES_RACK, x0 + 1, Y(1), z);
        pf_thing(p, NB_FURN, NKP_FURN_CLOTHES_RACK, x0, Y(2), z);
    }
    // roof
    for (int y = yB; y <= yF; y++) for (int x = x0 - 1; x <= x1 + 1; x++) { NbCell *c = pf_at(p, x, y, 2); c->flags |= NB_FLOOR; c->floorMat = mWood; }
    p->entX = x0 + 1; p->entY = yF + 1;
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
#undef WIN
#undef Y
}
#endif
