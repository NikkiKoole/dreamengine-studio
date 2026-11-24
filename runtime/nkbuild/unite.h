// nkbuild/unite.h — a BRUTALIST slab after Le Corbusier's Unité d'Habitation (Marseille 1952, and its
// 1960s offspring): flats + a shopping street + a roof terrace in one concrete block. NOT shelf.
// Checks: norms.h nb_unite (+ the household, access and shop checks for every flat and shop).
//
// SECTION (z, bottom to top): z0 PILOTIS (the slab on concrete legs; only the cores touch the ground) |
// DUPLEX BANDS of three floors | a SHOPPING STREET floor between two bands | the ROOF TERRACE.
// In a band the middle floor carries the residents' CORRIDOR (the "rue intérieure") down the slab's
// spine. Each slot along the corridor holds two interlocking duplexes:
//   UP flat    entered from the corridor on the north side: kitchen + living at corridor level, its own
//              stair UP to a full-depth floor (over the corridor): two bedrooms (one per facade), bath
//   DOWN flat  entered on the south side: kitchen + living, its own stair DOWN to a full-depth floor
// so every flat has windows on both facades. Plan rows (y, yB = the north facade):
//   +1..+3 living (up) / bedroom | +4 wall | +5..+7 kitchen (up) | +8 wall | +9..+10 CORRIDOR |
//   +11 wall | +12..+14 kitchen (down) | +15 wall | +16..+18 living (down) / bedroom | +19 south facade
// CORES: a central core (stair + lift) and an escape stair at each end, full depth, every floor; their
// doors open only onto the corridors, the street, the ground and the roof (the lift reaches every floor
// but opens nowhere else). The shopping street: small shops both sides (stockroom at the facade, a
// shared staff room), public 08-20 through the central core. The roof: a terrace with railings all
// round, a nursery, a paddling pool.
// KEYS: residents hold the building key (NB_BLDKEY: corridors, roof, the entrance after hours);
// shopkeepers hold group key 1 (the street doors out of hours, the service door at the core's foot:
// they stock the shops up the lift before the street opens). nb_unite judges that delivery route.
#ifndef NKBUILD_UNITE_H
#define NKBUILD_UNITE_H
#include <stdio.h>
#include "row.h"

typedef struct { int length, bands; uint32_t seed; } UniteLot;
static int uni_flats, uni_shops, uni_zStreet, uni_zRoof;

static void uni_rect(Prefab *p, int z, int a, int y0, int b, int y1, int r) {
    for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, z, NK_MAT_CONCRETE, r);
}
static void uni_hole(Prefab *p, int x, int y, int z) { NbCell *c = pf_at(p, x, y, z); c->cell = NK_CELL_AIR; c->flags &= ~NB_FLOOR; c->room = 0; }
// a stair core interior xa..xb (full depth), every floor: lobby, switchback ramps in cols xa, xa+1
static void uni_core(Prefab *p, int xa, int xb, int yB, int top, int lift) {
    int s1 = yB + 9;
    for (int z = 0; z <= top; z++) {
        int r = pf_room(p, lift ? RK_LOBBY : RK_STAIR, 0, z); p->room[r].pub = lift;   // the central core is the public way up
        gal_vwall(p, xa - 1, yB, yB + 19, z, NK_MAT_CONCRETE); gal_vwall(p, xb + 1, yB, yB + 19, z, NK_MAT_CONCRETE);
        gal_hwall(p, xa - 1, xb + 1, yB, z, NK_MAT_CONCRETE); gal_hwall(p, xa - 1, xb + 1, yB + 19, z, NK_MAT_CONCRETE);
        uni_rect(p, z, xa, yB + 1, xb, yB + 18, r);
        if (z >= 1) uni_hole(p, (z - 1) % 2 == 0 ? xa : xa + 1, s1, z);
        if (z < top) { int col = z % 2 == 0 ? xa : xa + 1; pf_set(p, col, s1, z, z % 2 == 0 ? NK_CELL_RAMP_N : NK_CELL_RAMP_S, NK_MAT_CONCRETE); pf_at(p, col, s1, z)->room = r; }
        if (lift) pf_set(p, xb, yB + 6, z, NK_CELL_ELEVATOR, NK_MAT_IRON), pf_at(p, xb, yB + 6, z)->room = r;
    }
}
// a LOGGIA: an outdoor room recessed into the facade in front of room-row `y` (the facade row), depth
// `ld`, side walls shared with the neighbours, a parapet (railing) at the outer edge, a door from inside
static void uni_loggia(Prefab *p, int a, int bb, int z, int facadeY, int dir, int ld, int unit) {
    int r = pf_room(p, RK_BALCONY, unit, z);
    for (int k = 1; k <= ld; k++) {
        int y = facadeY + dir * k;
        for (int x = a; x <= bb; x++) pf_floor(p, x, y, z, NK_MAT_CONCRETE, r);
        pf_wall(p, a - 1, y, z, NK_MAT_CONCRETE); pf_wall(p, bb + 1, y, z, NK_MAT_CONCRETE);
    }
    int py = facadeY + dir * (ld + 1);
    for (int x = a; x <= bb; x++) pf_set(p, x, py, z, NK_CELL_RAILING, NK_MAT_IRON);
    pf_set(p, a - 1, py, z, NK_CELL_RAILING, NK_MAT_IRON); pf_set(p, bb + 1, py, z, NK_CELL_RAILING, NK_MAT_IRON);
    pf_door(p, a + 1, facadeY, z, 0, 0);   // from the room behind (the flat's own: no lock)
}
static void uni_household(NbRng *rg, int *people, int *dbl, int *kids) {
    int r = nb_rnd(rg, 10);
    *kids = r >= 7 ? 1 + nb_rnd(rg, 2) : 0; *dbl = r >= 2; *people = r < 2 ? 1 : 2 + *kids;
}

static void unite_build(Prefab *p, const UniteLot *L) {
    NbRng rng = { L->seed * 2654435761u + 41 }; NbRng *rg = &rng;
    int nb = L->bands < 1 ? 1 : L->bands > 4 ? 4 : L->bands;
    int W = L->length < 50 ? 50 : L->length > 124 ? 124 : L->length;
    const int yB = 6, yF = yB + 19, H = yF + 7, mC = NK_MAT_CONCRETE;   // 2 m each side for the loggias
    // VARIATION: the slots' width, which band the street sits over, the central core's place, a pool or not
    nb_gen_reset();
    int ld = 2 - nb_pick(rg, 2), w = 5 + nb_pick(rg, 2), sb = nb >= 2 ? 1 + nb_pick(rg, nb - 1) : 1, coff = nb_vary ? nb_rnd(rg, 7) - 3 : 0, pool = !nb_pick(rg, 3);
    // the floors: z0 pilotis, bands of 3 with the street after band sb, the roof
    int zc[4], z = 1, zs = -1;
    for (int b = 0; b < nb; b++) { if (b == sb) zs = z++; zc[b] = z + 1; z += 3; }
    if (zs < 0) zs = z++;
    int top = z;
    uni_zStreet = zs; uni_zRoof = top; uni_flats = 0; uni_shops = 0;
    pf_clear(p, W, H, top + 2);   // + the roof over the top storey
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    p->upDeliver = 1;
    int xL = 2, xR = W - 3, cc = W / 2 - 2 + coff;   // the slab's end walls; the central core cc..cc+3
    NB_GEN("%d duplex bands, the street on floor %d, flats %d m wide, loggias %d m deep, central core %s, %s", nb, zs, w, ld, coff < -1 ? "left of centre" : coff > 1 ? "right of centre" : "central", pool ? "a paddling pool" : "no pool");
    // ---- the shell: facades + end walls on every floor above the pilotis; floors everywhere ----
    for (int k = 1; k < top; k++) {
        gal_hwall(p, xL, xR, yB, k, mC); gal_hwall(p, xL, xR, yF, k, mC);
        gal_vwall(p, xL, yB, yF, k, mC); gal_vwall(p, xR, yB, yF, k, mC);
        for (int y = yB + 1; y < yF; y++) for (int x = xL + 1; x < xR; x++) pf_floor(p, x, y, k, mC, 0);
    }
    for (int y = yB; y <= yF; y++) for (int x = xL; x <= xR; x++) pf_floor(p, x, y, top, mC, 0);   // the roof slab
    // ---- the cores ----
    uni_core(p, xL + 1, xL + 3, yB, top, 0); uni_core(p, xR - 3, xR - 1, yB, top, 0); uni_core(p, cc, cc + 3, yB, top, 1);
    const int G1 = NB_BLDKEY + 1, RES = NB_BLDKEY;
    // the slots: two runs, end stair .. core .. end stair
    int runA[2] = { xL + 5, cc + 5 }, runB[2] = { cc - 2, xR - 5 }, sa[40], sbx[40], ns = 0;
    for (int r = 0; r < 2; r++) {
        int len = runB[r] - runA[r] + 1, n = (len + 1) / (w + 1); if (n < 1) continue;
        int inside = len - (n - 1), base = inside / n, extra = inside % n, x = runA[r];
        for (int i = 0; i < n && ns < 40; i++) { sa[ns] = x; sbx[ns] = x + base + (i < extra) - 1; x = sbx[ns] + 2; ns++; }
    }
#define R(n) (yB + (n))
    // ---- the duplex bands ----
    for (int b = 0; b < nb; b++) {
        int zl = zc[b] - 1, zm = zc[b], zu = zc[b] + 1;
        for (int k = 0; k < 2; k++) {   // the corridor, both runs
            int corr = pf_room(p, RK_HALL, 0, zm);
            uni_rect(p, zm, runA[k], R(9), runB[k], R(10), corr);
            gal_hwall(p, runA[k], runB[k], R(8), zm, mC); gal_hwall(p, runA[k], runB[k], R(11), zm, mC);
        }
        pf_door(p, xL + 4, R(10), zm, RES, 0); pf_door(p, xR - 4, R(10), zm, RES, 0);   // the end stairs (panic bars)
        pf_door(p, cc - 1, R(10), zm, RES, 0); pf_door(p, cc + 4, R(10), zm, RES, 0);   // the central core
        pf_at(p, xL + 4, R(10), zm)->flags |= NB_ESCAPE; pf_at(p, xR - 4, R(10), zm)->flags |= NB_ESCAPE;
        pf_at(p, cc - 1, R(10), zm)->flags |= NB_ESCAPE; pf_at(p, cc + 4, R(10), zm)->flags |= NB_ESCAPE;
        for (int i = 0; i < ns; i++) {
            int a = sa[i], bb = sbx[i];
            if (bb + 1 < runB[0] + 1 || (bb + 1 > cc + 4 && bb + 1 < xR - 4)) for (int zz = zl; zz <= zu; zz++) {   // party walls (the corridor runs through)
                if (zz == zm) { gal_vwall(p, bb + 1, yB, R(8), zz, mC); gal_vwall(p, bb + 1, R(11), yF, zz, mC); }
                else gal_vwall(p, bb + 1, yB, yF, zz, mC); }
            // ---- the UP flat: kitchen + living at corridor level (north), bedrooms + bath upstairs ----
            {
                int u = ++p->nunit, people, dbl, kids; uni_household(rg, &people, &dbl, &kids);
                p->unitPeople[u] = people; uni_flats++;
                int liv = pf_room(p, RK_LIVING, u, zm), kit = pf_room(p, RK_KITCHEN, u, zm);
                int bn = pf_room(p, RK_BEDROOM, u, zu), hall = pf_room(p, RK_HALL, u, zu), bath = pf_room(p, RK_BATH, u, zu), bs = pf_room(p, RK_BEDROOM, u, zu);
                uni_rect(p, zm, a, R(1), bb, R(3), liv); gal_hwall(p, a, bb, R(4), zm, mC); uni_rect(p, zm, a, R(5), bb, R(7), kit);
                gal_door(p, a + 3, R(4), zm); pf_door(p, a + 2, R(8), zm, u, 0);                 // living <-> kitchen; the front door
                pf_set(p, a, R(6), zm, NK_CELL_RAMP_S, mC); pf_at(p, a, R(6), zm)->room = kit;    // the stair up (from the kitchen side)
                uni_rect(p, zu, a, R(1), bb, R(3), bn); gal_hwall(p, a, bb, R(4), zu, mC);
                uni_rect(p, zu, a, R(5), a + 1, R(11), hall); gal_vwall(p, a + 2, R(5), R(11), zu, mC); uni_rect(p, zu, a + 3, R(5), bb, R(11), bath);
                gal_hwall(p, a, bb, R(12), zu, mC); uni_rect(p, zu, a, R(13), bb, R(18), bs);
                uni_hole(p, a, R(6), zu);
                gal_door(p, a + 1, R(4), zu); gal_door(p, a + 1, R(12), zu); gal_door(p, a + 2, R(7), zu);
                gal_windows(p, a, bb, yB, zm, 2); gal_windows(p, a, bb, yB, zu, 2); gal_windows(p, a, bb, yF, zu, 2);
                uni_loggia(p, a, bb, zm, yB, -1, ld, u); uni_loggia(p, a, bb, zu, yB, -1, ld, u); uni_loggia(p, a, bb, zu, yF, 1, ld, u);
                row_kitchen(p, rg, kit, zm, a + 1, R(5), bb, R(7)); row_living(p, rg, liv, zm, a, R(1), bb, R(3), people);
                row_bedroom(p, rg, bn, zu, a, R(1), bb, R(3), dbl, !dbl, 0); row_bath(p, rg, bath, zu, a + 3, R(5), bb, R(11));
                row_bedroom(p, rg, bs, zu, a, R(13), bb, R(18), 0, kids ? kids : 1, 1);
            }
            // ---- the DOWN flat: kitchen + living at corridor level (south), bedrooms + bath downstairs ----
            {
                int u = ++p->nunit, people, dbl, kids; uni_household(rg, &people, &dbl, &kids);
                p->unitPeople[u] = people; uni_flats++;
                int kit = pf_room(p, RK_KITCHEN, u, zm), liv = pf_room(p, RK_LIVING, u, zm);
                int bn = pf_room(p, RK_BEDROOM, u, zl), hall = pf_room(p, RK_HALL, u, zl), bath = pf_room(p, RK_BATH, u, zl), bs = pf_room(p, RK_BEDROOM, u, zl);
                uni_rect(p, zm, a, R(12), bb, R(14), kit); gal_hwall(p, a, bb, R(15), zm, mC); uni_rect(p, zm, a, R(16), bb, R(18), liv);
                pf_door(p, a + 2, R(11), zm, u, 0); gal_door(p, a + 3, R(15), zm);
                uni_hole(p, a, R(13), zm);
                uni_rect(p, zl, a, R(1), bb, R(6), bn); gal_hwall(p, a, bb, R(7), zl, mC);
                uni_rect(p, zl, a, R(8), a + 1, R(14), hall); gal_vwall(p, a + 2, R(8), R(14), zl, mC); uni_rect(p, zl, a + 3, R(8), bb, R(14), bath);
                gal_hwall(p, a, bb, R(15), zl, mC); uni_rect(p, zl, a, R(16), bb, R(18), bs);
                pf_set(p, a, R(13), zl, NK_CELL_RAMP_N, mC); pf_at(p, a, R(13), zl)->room = hall;  // the stair down (up from here)
                gal_door(p, a + 1, R(7), zl); gal_door(p, a + 1, R(15), zl); gal_door(p, a + 2, R(10), zl);
                gal_windows(p, a, bb, yF, zm, 2); gal_windows(p, a, bb, yB, zl, 2); gal_windows(p, a, bb, yF, zl, 2);
                uni_loggia(p, a, bb, zm, yF, 1, ld, u); uni_loggia(p, a, bb, zl, yB, -1, ld, u); uni_loggia(p, a, bb, zl, yF, 1, ld, u);
                row_kitchen(p, rg, kit, zm, a + 1, R(12), bb, R(14)); row_living(p, rg, liv, zm, a, R(16), bb, R(18), people);
                row_bedroom(p, rg, bn, zl, a, R(1), bb, R(6), dbl, !dbl, 0); row_bath(p, rg, bath, zl, a + 3, R(8), bb, R(14));
                row_bedroom(p, rg, bs, zl, a, R(16), bb, R(18), 0, kids ? kids : 1, 1);
            }
        }
    }
    // ---- the shopping street ----
    {
        static const int KINDS[] = { SHOP_GROCER, SHOP_GREENGROCER, SHOP_DRUGSTORE, SHOP_BOOKS, SHOP_SHOES };
        for (int k = 0; k < 2; k++) {
            int st = pf_room(p, RK_STREET, 0, zs); p->room[st].pub = 1;
            uni_rect(p, zs, runA[k], R(8), runB[k], R(11), st);
            gal_hwall(p, runA[k], runB[k], R(7), zs, mC); gal_hwall(p, runA[k], runB[k], R(12), zs, mC);
        }
        for (int k = 0; k < 2; k++) {   // the street doors of the central core: public 08-20, the shopkeepers' key out of hours
            int dx = k ? cc + 4 : cc - 1; pf_door(p, dx, R(10), zs, G1, 1); pf_at(p, dx, R(10), zs)->flags |= NB_ESCAPE;
            if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ dx, R(10), zs, 8, 20 }; }
        pf_door(p, xL + 4, R(10), zs, RES, 0); pf_door(p, xR - 4, R(10), zs, RES, 0);
        pf_at(p, xL + 4, R(10), zs)->flags |= NB_ESCAPE; pf_at(p, xR - 4, R(10), zs)->flags |= NB_ESCAPE;
        for (int i = 0; i < ns; i++) {
            int a = sa[i], bb = sbx[i];
            if (bb + 1 < runB[0] + 1 || (bb + 1 > cc + 4 && bb + 1 < xR - 4)) { gal_vwall(p, bb + 1, yB, R(7), zs, mC); gal_vwall(p, bb + 1, R(12), yF, zs, mC); }
            for (int side = 0; side < 2; side++) {
                if (i == 0 && side == 0) {   // the shopkeepers' shared staff room
                    int sr = pf_room(p, RK_STAFF, 0, zs); p->room[sr].grp = 1;
                    uni_rect(p, zs, a, R(1), bb, R(6), sr); pf_door(p, a + 2, R(7), zs, G1, 0);
                    row_table(p, rg, sr, zs, a, R(1), bb, R(5), 4);
                    gal_place(p, rg, sr, zs, a, R(1), bb, R(6), NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);
                    gal_place(p, rg, sr, zs, a, R(1), bb, R(6), NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
                    gal_windows(p, a, bb, yB, zs, 1);
                    continue;
                }
                int u = ++p->nunit; uni_shops++;
                p->unitPeople[u] = 0; p->unitShop[u] = KINDS[nb_rnd(rg, 5)] + 1; p->unitGroup[u] = 1;
                int stock = pf_room(p, RK_STOCK, u, zs), shop = pf_room(p, RK_SHOP, u, zs); p->room[shop].pub = 1;
                int s0 = side ? R(17) : R(1), s1 = side ? R(18) : R(2), wy = side ? R(16) : R(3), f0 = side ? R(13) : R(4), f1 = side ? R(15) : R(6), fy = side ? R(12) : R(7);
                uni_rect(p, zs, a, s0, bb, s1, stock); gal_hwall(p, a, bb, wy, zs, mC); uni_rect(p, zs, a, f0, bb, f1, shop);
                pf_door(p, a + 1, wy, zs, u, 0);
                for (int x = a; x <= bb; x++) if (x != a + 2) gal_window(p, x, fy, zs);
                pf_door(p, a + 2, fy, zs, u, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ a + 2, fy, zs, 9, 18 };
                gal_windows(p, a, bb, side ? yF : yB, zs, 2);
                int goods = p->unitShop[u] - 1 == SHOP_GREENGROCER ? NKP_FURN_CRATE : NK_FURN_SHELF;
                for (int y = f0; y <= f1; y++) if (y != (side ? f0 : f1)) { pf_thing(p, NB_FURN, goods, a, y, zs); pf_thing(p, NB_FURN, goods, bb, y, zs); }
                int ty = side ? f0 + 1 : f1 - 1;
                pf_thing(p, NB_WS, NK_WS_COUNTER, bb - 1, side ? f1 : f0, zs); pf_thing(p, NB_FURN, NK_FURN_TILL, bb - 1, ty, zs);
                if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ a + 2, s0, zs, bb - a - 1 > 1 ? bb - a - 1 : 1, 2 };
            }
        }
    }
    // ---- the ground: pilotis, the entrance (public 08-20) and the service door into the central core ----
    for (int x = xL + 2; x <= xR - 2; x += 6) if (x < cc - 2 || x > cc + 5) for (int k = 0; k < 2; k++) pf_wall(p, x, k ? R(16) : R(3), 0, mC);
    pf_door(p, cc + 1, yF, 0, RES, 1); pf_at(p, cc + 1, yF, 0)->flags |= NB_ESCAPE;
    if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ cc + 1, yF, 0, 8, 20 };
    pf_door(p, cc + 2, yB, 0, G1, 0);                                                     // the service door (goods)
    pf_door(p, xL + 2, yF, 0, RES, 0); pf_at(p, xL + 2, yF, 0)->flags |= NB_ESCAPE;       // the end stairs' ways out
    pf_door(p, xR - 2, yF, 0, RES, 0); pf_at(p, xR - 2, yF, 0)->flags |= NB_ESCAPE;
    pf_thing(p, NB_FURN, NKP_FURN_MAILBOX, cc, yF - 1, 0);
    // ---- the roof terrace: railings all round, a nursery, a paddling pool ----
    for (int k = 0; k < 2; k++) {
        int tr = pf_room(p, RK_TERRACE, 0, top);
        for (int y = yB; y <= yF; y++) for (int x = runA[k] - 1; x <= runB[k] + 1; x++) {
            NbCell *c = pf_at(p, x, y, top); if (c->cell != NK_CELL_AIR) continue;
            if (y == yB || y == yF || x == xL || x == xR) pf_set(p, x, y, top, NK_CELL_RAILING, NK_MAT_IRON);
            else c->room = tr;
        }
    }
    for (int k = 0; k < 2; k++) { int dx = k ? cc + 4 : cc - 1; pf_door(p, dx, R(10), top, RES, 0); }
    pf_door(p, xL + 4, R(10), top, RES, 0); pf_door(p, xR - 4, R(10), top, RES, 0);
    {   // the nursery: west of the central core, against the north railing
        int n0 = runA[0] + 1, n1 = n0 + 9 < cc - 3 ? n0 + 9 : cc - 3;
        if (n1 - n0 >= 5) {
            int nr = pf_room(p, RK_NURSERY, 0, top);
            for (int x = n0; x <= n1; x++) pf_wall(p, x, yB, top, mC);   // its north wall on the parapet line (not the railing)
            for (int y = R(1); y <= R(7); y++) for (int x = n0; x <= n1; x++) {
                if (x == n0 || x == n1 || y == R(7)) pf_wall(p, x, y, top, mC); else pf_floor(p, x, y, top, mC, nr); }
            pf_door(p, (n0 + n1) / 2, R(7), top, RES, 0);
            for (int x = n0 + 2; x < n1; x += 3) gal_window(p, x, R(7), top);
            row_table(p, rg, nr, top, n0 + 1, R(1), n1 - 1, R(6), 4);
            gal_place(p, rg, nr, top, n0 + 1, R(1), n1 - 1, R(6), NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);
            gal_place(p, rg, nr, top, n0 + 1, R(1), n1 - 1, R(6), NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
            for (int k = 0; k < 3; k++) gal_place(p, rg, nr, top, n0 + 1, R(1), n1 - 1, R(6), NB_FURN, NKP_FURN_MATTRESS, PL_WALL, 0, 0);
        }
    }
    if (pool) {   // a paddling pool east of the central core: 0.3 m of water (navkit level 2)
        int p0 = cc + 7, p1 = p0 + 7 < xR - 6 ? p0 + 7 : xR - 6;
        for (int y = R(13); y <= R(16); y++) for (int x = p0; x <= p1; x++) pf_at(p, x, y, top)->water = 2;
    }
    // the cores' and the roof's floors above the top (a lid over the cores)
#undef R
    p->entX = cc + 1; p->entY = yF + 1;
    pf_roof_indoor(p, NK_MAT_CONCRETE);
    pf_finish(p);
}
#endif
