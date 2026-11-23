// nkbuild/brownstone.h — a row of New York BROWNSTONES (1870s-1890s rowhouses, faced in brown sandstone).
// NOT shelf. Checks: norms.h nb_brownstone (stoops, two ways out of every flat above the garden level, daylight),
// caps.h (each household's flat) and access.h (keys: a household never into another's).
//
// Each house is 8 m wide, four storeys: the GARDEN LEVEL half a storey below the street (here: the ground
// floor, entered under the stoop from the areaway), the PARLOR FLOOR up the STOOP (a stair from the
// sidewalk to the front door), two bedroom floors. Inside, along one party wall, the stair HALL the full
// depth (a bathroom behind the stair on every floor); beside it a FRONT and a REAR room joined by a wide
// door (the double parlor). Behind the house the YARD, fenced, a gate at the back.
// The seed makes each house one of three:
//   SINGLE     one family, the whole house
//   CONVERTED  a garden apartment below, the owners' triplex above (the stair from the garden level closed off)
//   FLATS      a flat a floor off the common stair hall (the stoop door on the house's key)
// A house of more than one household gets a FIRE ESCAPE on the back: an iron balcony off each upper
// household's rear room, ladders down to the yard (the city's second way out).
#ifndef NKBUILD_BROWNSTONE_H
#define NKBUILD_BROWNSTONE_H
#include <stdio.h>
#include "row.h"

typedef struct { int houses; uint32_t seed; } BrownLot;
enum { BS_SINGLE, BS_CONVERTED, BS_FLATS };
static int bs_mode[8], bs_left[8], bs_n, bs_flats;
enum { BS_YR = 1, BS_YB = 10, BS_R0 = 11, BS_R1 = 16, BS_MW = 17, BS_F0 = 18, BS_F1 = 23, BS_YF = 24, BS_H = 30, BS_PITCH = 9 };
static const char *BS_MODE[3] = { "single", "converted", "flats" };

static void bs_stair(Prefab *p, int sx, int sy, int z, int zlo, int top, int st) {   // pf_stair, but it may start above the ground
    int ry = sy + 2;
    if (z > zlo) { int e = (z - 1) % 2 == 0; NbCell *c = pf_at(p, e ? sx : sx + 1, ry, z); c->flags &= ~NB_FLOOR; c->room = 0; }
    if (z < top) { int e = z % 2 == 0, rx = e ? sx : sx + 1; pf_set(p, rx, ry, z, e ? NK_CELL_RAMP_N : NK_CELL_RAMP_S, NKP_MAT_CONCRETE); pf_at(p, rx, ry, z)->room = st; }
}

static void brown_build(Prefab *p, const BrownLot *L) {
    NbRng rng = { L->seed * 2654435761u + 109 }; NbRng *rg = &rng;
    int n = L->houses < 3 ? 3 : L->houses > 6 ? 6 : L->houses;
    const int mS = NK_MAT_SANDSTONE, mB = NK_MAT_BRICK, mW = NK_MAT_OAK, mC = NKP_MAT_CONCRETE;
    nb_gen_reset();
    int W = 1 + n * BS_PITCH + 2;
    pf_clear(p, W, BS_H, 5);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    bs_n = n; bs_flats = 0;
    NB_GEN("%d houses:", n);
    for (int i = 0; i < n; i++) {
        // VARIATION: each house single, converted or flats; its hall on the left or the right
        int mode = nb_vary ? nb_rnd(rg, 3) : i % 3, left = nb_vary ? nb_rnd(rg, 2) : 1, g = i + 1, G = NB_BLDKEY + g;
        bs_mode[i] = mode; bs_left[i] = left;
        int X = 1 + i * BS_PITCH, a = X + 1;
#define LX(k) (left ? a + (k) : a + 7 - (k))
        int sx = left ? a : a + 6;                     // the stair's two ramp columns sx, sx+1 (the landing column LX(2))
        // the households
        int unitZ[4] = { 0 };
        if (mode == BS_SINGLE) { int u = ++p->nunit; p->unitPeople[u] = 4 + nb_rnd(rg, 2); p->unitGroup[u] = g; for (int z = 0; z < 4; z++) unitZ[z] = u; }
        else if (mode == BS_CONVERTED) { int A = ++p->nunit, B = ++p->nunit; p->unitPeople[A] = 1 + nb_rnd(rg, 2); p->unitPeople[B] = 3 + nb_rnd(rg, 2); p->unitGroup[A] = p->unitGroup[B] = g;
            unitZ[0] = A; unitZ[1] = unitZ[2] = unitZ[3] = B; }
        else for (int z = 0; z < 4; z++) { int u = ++p->nunit; p->unitPeople[u] = 1 + nb_rnd(rg, 2); p->unitGroup[u] = g; unitZ[z] = u; }
        bs_flats += mode == BS_SINGLE ? 1 : mode == BS_CONVERTED ? 2 : 4;
        NB_GEN(" %s", BS_MODE[mode]);
        int multi = mode != BS_SINGLE;
        for (int z = 0; z < 4; z++) {
            int u = unitZ[z];
            // the shell: sandstone front, brick party walls and back
            gal_hwall(p, X, X + BS_PITCH, BS_YB, z, mB); gal_hwall(p, X, X + BS_PITCH, BS_YF, z, mS);
            gal_vwall(p, X, BS_YB, BS_YF, z, mB); gal_vwall(p, X + BS_PITCH, BS_YB, BS_YF, z, mB);
            for (int y = BS_YB + 1; y < BS_YF; y++) pf_wall(p, LX(3), y, z, mB);
            for (int k = 4; k <= 7; k++) pf_wall(p, LX(k), BS_MW, z, mB);
            for (int k = 0; k <= 2; k++) pf_wall(p, LX(k), BS_R0 + 3, z, mB);
            // the hall (the house's own, the owner's, or common), the stair in it
            int hallU = multi && mode == BS_FLATS ? 0 : (mode == BS_CONVERTED && z == 0 ? unitZ[0] : u);
            int hall = pf_room(p, RK_HALL, hallU, z); p->room[hall].grp = g;
            for (int y = BS_R0 + 4; y <= BS_F1; y++) for (int k = 0; k <= 2; k++) pf_floor(p, LX(k), y, z, mW, hall);
            int zlo = mode == BS_CONVERTED ? 1 : 0;
            if (z >= zlo) bs_stair(p, sx, BS_R0 + 5, z, zlo, 3, hall);
            // the bathroom behind the stair (its door from the rear room)
            int bath = pf_room(p, RK_BATH, u, z);
            for (int y = BS_R0; y <= BS_R0 + 2; y++) for (int k = 0; k <= 2; k++) pf_floor(p, LX(k), y, z, mC, bath);
            pf_door(p, LX(3), BS_R0 + 1, z, 0, 0);
            pf_thing(p, NB_FURN, NKP_FURN_BATH, LX(0), BS_R0, z); pf_thing(p, NB_FURN, NK_FURN_TOILET, LX(2), BS_R0, z); pf_thing(p, NB_FURN, NKP_FURN_SINK, LX(0), BS_R0 + 2, z);
            gal_window(p, LX(1), BS_YB, z);
            // the front and the rear room, the wide door between them
            int fk = z == 1 ? RK_LIVING : z == 0 ? (mode == BS_SINGLE ? RK_DINING : RK_LIVING) : (mode == BS_FLATS ? RK_LIVING : RK_BEDROOM);
            int rk = z == 0 ? (mode == BS_SINGLE ? RK_KITCHEN : RK_BEDROOM) : z == 1 ? (mode == BS_FLATS ? RK_BEDROOM : RK_KITCHEN) : RK_BEDROOM;
            int fr = pf_room(p, fk, u, z), rr = pf_room(p, rk, u, z);
            for (int k = 4; k <= 7; k++) { for (int y = BS_F0; y <= BS_F1; y++) pf_floor(p, LX(k), y, z, mW, fr); for (int y = BS_R0; y <= BS_R1; y++) pf_floor(p, LX(k), y, z, mW, rr); }
            pf_door(p, LX(5), BS_MW, z, 0, 0);
            int lockF = mode == BS_FLATS || (mode == BS_CONVERTED && z == 0) ? u : 0;
            pf_door(p, LX(3), BS_F0 + 3, z, lockF, 0); if (lockF) pf_at(p, LX(3), BS_F0 + 3, z)->flags |= NB_ESCAPE;   // into the flat
            if (mode != BS_FLATS) pf_door(p, LX(3), BS_R1, z, 0, 0);
            for (int k = 4; k <= 7; k++) if (k != 6 || z == 0 || !multi) gal_window(p, LX(k), BS_YB, z);
            for (int k = 4; k <= 7; k++) gal_window(p, LX(k), BS_YF, z);
            if (z) { gal_window(p, LX(0), BS_YF, z); if (z > 1) gal_window(p, LX(1), BS_YF, z); }
            // furnishing: what each room is
            int people = p->unitPeople[u], fx0 = left ? LX(4) : LX(7), fx1 = left ? LX(7) : LX(4);
            if (fk == RK_LIVING) { row_living(p, rg, fr, z, fx0, BS_F0, fx1, BS_F1, people);
                if (mode == BS_FLATS || (mode == BS_CONVERTED && z == 0)) row_kitchen(p, rg, fr, z, fx0, BS_F0, fx1, BS_F1); }
            else if (fk == RK_DINING) row_table(p, rg, fr, z, fx0, BS_F0, fx1, BS_F1, people);
            else row_bedroom(p, rg, fr, z, fx0, BS_F0, fx1, BS_F1, 1, 0, 0);
            if (rk == RK_KITCHEN) { row_kitchen(p, rg, rr, z, fx0, BS_R0, fx1, BS_R1); row_table(p, rg, rr, z, fx0, BS_R0, fx1, BS_R1, people); }   // (a big family: the dining room's table and the kitchen's)
            else {   // the rear bedroom: a flat's double; the children's in a family house
                int dbl = mode == BS_FLATS || (mode == BS_CONVERTED && z != 3), singles = mode == BS_SINGLE ? (z == 2 ? 2 : 1) : (mode == BS_CONVERTED && z == 3 ? 1 : 0);
                row_bedroom(p, rg, rr, z, fx0, BS_R0, fx1, BS_R1, dbl, singles, z == 3 && mode != BS_FLATS); }
            // the fire escape: a balcony off the rear room of every household above the garden level
            if (multi && z >= 1) {
                pf_door(p, LX(6), BS_YB, z, u, 0); pf_at(p, LX(6), BS_YB, z)->flags |= NB_ESCAPE;
                int fe = pf_room(p, RK_FIREESC, 0, z); p->room[fe].grp = g;
                for (int k = 4; k <= 7; k++) { pf_floor(p, LX(k), BS_YB - 1, z, NK_MAT_IRON, fe); pf_set(p, LX(k), BS_YB - 2, z, NKP_CELL_RAILING, NK_MAT_IRON); }
                pf_set(p, LX(3), BS_YB - 1, z, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, LX(8), BS_YB - 1, z, NKP_CELL_RAILING, NK_MAT_IRON);
            }
        }
        // the ladders of the fire escape, down into the yard
        if (multi) for (int z = 0; z < 4; z++) { pf_set(p, LX(4), BS_YB - 1, z, z == 0 ? NK_CELL_LADDER_UP : z == 3 ? NK_CELL_LADDER_DOWN : NK_CELL_LADDER_BOTH, NK_MAT_IRON); if (z == 0) pf_at(p, LX(4), BS_YB - 1, z)->flags |= NB_FLOOR; }
        // the yard: the house's own, or common (unit 0) when the fire escape comes down into it
        { int yd = pf_room(p, RK_GARDEN, multi ? 0 : unitZ[0], 0); p->room[yd].grp = g;
          for (int y = BS_YR + 1; y < BS_YB; y++) for (int k = 0; k <= 7; k++) { NbCell *c = pf_at(p, LX(k), y, 0); if (c->cell == NK_CELL_AIR || nk_is_ladder(c->cell)) c->room = yd; }
          for (int y = BS_YR; y < BS_YB; y++) { pf_set(p, X, y, 0, NKP_CELL_RAILING, NK_MAT_PINE); pf_set(p, X + BS_PITCH, y, 0, NKP_CELL_RAILING, NK_MAT_PINE); }
          for (int x = X; x <= X + BS_PITCH; x++) pf_set(p, x, BS_YR, 0, NKP_CELL_RAILING, NK_MAT_PINE);
          pf_door(p, LX(1), BS_YR, 0, multi ? G : unitZ[0], 0); pf_at(p, LX(1), BS_YR, 0)->flags |= NB_ESCAPE;   // the back gate
          pf_door(p, LX(5), BS_YB, 0, unitZ[0], 0);                                                           // the garden level's back door
          pf_thing(p, NB_FURN, NKP_FURN_BENCH, LX(6), BS_YR + 2, 0); }
        // the stoop: from the sidewalk up to the parlor floor's door; under it the garden level's door
        { int s1 = LX(1), st = pf_room(p, RK_STOOP, 0, 1); p->room[st].pub = 1;
          pf_set(p, s1, BS_YF + 2, 0, NK_CELL_RAMP_N, mS); pf_at(p, s1, BS_YF + 2, 0)->room = st;
          pf_floor(p, s1, BS_YF + 1, 1, mS, st);
          pf_set(p, LX(0), BS_YF + 1, 1, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, LX(2), BS_YF + 1, 1, NKP_CELL_RAILING, NK_MAT_IRON);
          int parlorLock = mode == BS_SINGLE ? unitZ[1] : mode == BS_CONVERTED ? unitZ[1] : G;
          pf_door(p, s1, BS_YF, 1, parlorLock, 0); pf_at(p, s1, BS_YF, 1)->flags |= NB_ESCAPE;
          int gardenLock = mode == BS_FLATS ? G : unitZ[0];
          pf_door(p, s1, BS_YF, 0, gardenLock, 0); pf_at(p, s1, BS_YF, 0)->flags |= NB_ESCAPE;
          pf_thing(p, NB_FURN, NKP_FURN_BIN, LX(0), BS_YF + 1, 0); }
        // the roof
        for (int y = BS_YB; y <= BS_YF; y++) for (int x = X; x <= X + BS_PITCH; x++) { NbCell *c = pf_at(p, x, y, 4); c->flags |= NB_FLOOR; c->floorMat = mC; }
#undef LX
    }
    p->ndwell = p->nunit;
    p->entX = 2 + 1; p->entY = BS_YF + 3;
    NB_GEN("; %d households", bs_flats);
    pf_finish(p);
}
#endif
