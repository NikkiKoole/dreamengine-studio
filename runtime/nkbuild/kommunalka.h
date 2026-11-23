// nkbuild/kommunalka.h — a KOMMUNALKA: a pre-revolution apartment house (a dokhodny dom) whose big
// flats were each divided among several families (Soviet cities, 1920s-1990s). NOT shelf.
// Checks: norms.h nb_kommunalka (+ the household and access checks: shared rooms count for their group).
//
// The building: several storeys, the PARADNAYA (the grand front stair) from the street, the CHORNY KHOD
// (the back service stair) down to the courtyard. One communal apartment per floor:
//   back (courtyard) band: family rooms | the shared KITCHEN (a stove for every two families, a
//                          kitchen table per family, a sink) | the back stair
//   the long CORRIDOR (the apartment's front door from the paradnaya, its back door through the kitchen)
//   front (street) band:   family rooms | the paradnaya | family rooms | the TOILET | the BATHROOM
// The old rooms are big; some are split by a PARTITION into two family rooms. Each family room is
// everything at once (beds, a table, a wardrobe, its own fridge) behind the family's own key; the
// kitchen, bathroom, toilet and corridor are SHARED (unit 0, the apartment's group): the household
// checks count them for every family of the floor.
// CROWDED (a lot setting, like the sweatshop): more families than the 9 m2 sanitary norm allows and too
// few stoves: the norms name exactly what breaks.
#ifndef NKBUILD_KOMMUNALKA_H
#define NKBUILD_KOMMUNALKA_H
#include <stdio.h>
#include "row.h"

typedef struct { int width, floors, crowded; uint32_t seed; } KommLot;
static int komm_families, komm_people;

static void komm_rect(Prefab *p, int z, int a, int y0, int b, int y1, int r) {
    for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, z, NK_MAT_OAK, r);
}
// a stair core interior xa..xa+2, rows y0..y1, every floor 0..F-1: switchback ramps in cols xa, xa+1 at row s1
static void komm_stair(Prefab *p, int xa, int y0, int y1, int s1, int F, int *room) {
    for (int z = 0; z < F; z++) {
        int r = pf_room(p, RK_STAIR, 0, z); p->room[r].pub = 1; room[z] = r;   // the stairs are the building's, open to all
        for (int y = y0; y <= y1; y++) for (int x = xa; x <= xa + 2; x++) pf_floor(p, x, y, z, NK_MAT_GRANITE, r);
        gal_vwall(p, xa - 1, y0 - 1, y1 + 1, z, NK_MAT_BRICK); gal_vwall(p, xa + 3, y0 - 1, y1 + 1, z, NK_MAT_BRICK);
        if (z >= 1) { NbCell *c = pf_at(p, (z - 1) % 2 == 0 ? xa : xa + 1, s1, z); c->flags &= ~NB_FLOOR; c->room = 0; }
        if (z < F - 1) { int col = z % 2 == 0 ? xa : xa + 1; pf_set(p, col, s1, z, z % 2 == 0 ? NK_CELL_RAMP_N : NK_CELL_RAMP_S, NK_MAT_GRANITE); pf_at(p, col, s1, z)->room = r; }
    }
}
// a family room x a..b, rows y0..y1, door at (dx, dy): the family moves in (the room is everything at once)
static void komm_family(Prefab *p, NbRng *rg, int z, int a, int y0, int b, int y1, int dx, int dy, int crowded, int grp) {
    int u = ++p->nunit, area = (b - a + 1) * (y1 - y0 + 1);
    int people = area / (crowded ? 5 : 9); if (people < 1) people = 1; if (people > 4) people = 4;   // a family of up to four (one table seats four)
    p->unitPeople[u] = people; p->unitGroup[u] = grp; komm_families++; komm_people += people;
    int r = pf_room(p, RK_LIVING, u, z);
    komm_rect(p, z, a, y0, b, y1, r);
    pf_door(p, dx, dy, z, u, 0);
    int dbl = people >= 2, singles = people - (dbl ? 2 : 0);
    gal_place(p, rg, r, z, a, y0, b, y1, NB_FURN, NKP_FURN_FRIDGE, PL_WALL, 0, 0);   // the small things first: the beds go round them
    row_table(p, rg, r, z, a, y0, b, y1, people);
    row_bedroom(p, rg, r, z, a, y0, b, y1, dbl, singles, 0);
}

static void komm_build(Prefab *p, const KommLot *L) {
    NbRng rng = { L->seed * 2654435761u + 77 }; NbRng *rg = &rng;
    int W = L->width < 30 ? 30 : L->width > 64 ? 64 : L->width, F = L->floors < 2 ? 2 : L->floors > 6 ? 6 : L->floors;
    int crowded = L->crowded;
    const int yB = 4, yF = yB + 17, H = yF + 4, mB = NK_MAT_BRICK;
    pf_clear(p, W, H, F + 1);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    komm_families = 0; komm_people = 0;
    int x0 = 2, x1 = W - 3;
    // VARIATION: where the paradnaya stands along the front, how many old rooms are split by a partition,
    // the kitchen's size, the rooms' widths
    nb_gen_reset();
    int span = x1 - 1 - (x0 + 1), mc = x0 + 1 + span / 3 + (nb_vary ? nb_rnd(rg, span / 3 > 1 ? span / 3 : 1) : 0);
    int splitOdds = 1 + nb_pick(rg, 3), KW = 6 + nb_pick(rg, 2) + (span > 30 ? (span - 30) / 4 : 0);   // a wider flat, a bigger kitchen
    NB_GEN("the paradnaya %d m from the corner, partitions in %s of the rooms, a kitchen %d m long%s", mc - x0,
           splitOdds == 1 ? "a quarter" : splitOdds == 2 ? "half" : "three quarters", KW, crowded ? ", CROWDED" : "");
    const int bb0 = yB + 1, bb1 = yB + 6, cw = yB + 7, c0 = yB + 8, c1 = yB + 9, fw = yB + 10, fb0 = yB + 11, fb1 = yB + 16;
    int frontStair[8], backStair[8];
    komm_stair(p, mc, fb0, fb1, yB + 13, F, frontStair);                 // the paradnaya (front band)
    komm_stair(p, x1 - 3, bb0, bb1, yB + 3, F, backStair);               // the chorny khod (back band, east end)
    int kx1 = x1 - 5, kx0 = kx1 - KW + 1;                                // the kitchen, beside the back stair
    for (int z = 0; z < F; z++) {
        int grp = z + 1, G = NB_BLDKEY + grp;
        gal_hwall(p, x0, x1, yB, z, mB); gal_hwall(p, x0, x1, yF, z, mB);
        gal_vwall(p, x0, yB, yF, z, mB); gal_vwall(p, x1, yB, yF, z, mB);
        // the shared parts: corridor, kitchen, toilet, bathroom
        int corr = pf_room(p, RK_HALL, 0, z), kit = pf_room(p, RK_KITCHEN, 0, z), wc = pf_room(p, RK_WC, 0, z), bath = pf_room(p, RK_BATH, 0, z);
        p->room[corr].grp = p->room[kit].grp = p->room[wc].grp = p->room[bath].grp = grp;
        komm_rect(p, z, x0 + 1, c0, x1 - 1, c1, corr);
        gal_hwall(p, x0 + 1, x1 - 1, cw, z, mB); gal_hwall(p, x0 + 1, x1 - 1, fw, z, mB);
        komm_rect(p, z, kx0, bb0, kx1, bb1, kit); gal_vwall(p, kx0 - 1, yB, cw, z, mB);
        gal_door(p, kx0 + 2, cw, z);
        pf_door(p, kx1 + 1, yB + 5, z, G, 0); pf_at(p, kx1 + 1, yB + 5, z)->flags |= NB_ESCAPE;   // the back door, onto the back stair
        gal_vwall(p, x1 - 6, fw, yF, z, mB); komm_rect(p, z, x1 - 5, fb0, x1 - 4, fb1, wc);
        gal_vwall(p, x1 - 3, fw, yF, z, mB); komm_rect(p, z, x1 - 2, fb0, x1 - 1, fb1, bath);
        gal_door(p, x1 - 5, fw, z); gal_door(p, x1 - 2, fw, z);
        pf_door(p, mc + 2, fw, z, G, 0); pf_at(p, mc + 2, fw, z)->flags |= NB_ESCAPE;              // the front door, onto the paradnaya
        // the kitchen: a stove for every two families, a table each, a sink (furnished once the families are in)
        // the family rooms: back band west of the kitchen; front band either side of the paradnaya
        // plan the family rooms first: back band west of the kitchen; front band either side of the paradnaya
        struct { int a, b, y0, y1, doorY; } bands[3] = { { x0 + 1, kx0 - 2, bb0, bb1, cw }, { x0 + 1, mc - 2, fb0, fb1, fw }, { mc + 4, x1 - 7, fb0, fb1, fw } };
        struct { int ra, rb, band, split; } plan[32]; int np = 0, fams = 0;
        for (int k = 0; k < 3; k++) {
            int a = bands[k].a, b = bands[k].b; if (b - a < 3) continue;
            int len = b - a + 1, n = (len + 1) / 7; if (n < 1) n = 1;
            int inside = len - (n - 1), base = inside / n, extra = inside % n, x = a;
            for (int i = 0; i < n && np < 32; i++) {
                int ra = x, rb = x + base + (i < extra) - 1; x = rb + 2;
                int split = rb - ra >= 5 && (crowded || nb_rnd(rg, 4) < splitOdds);   // a partition across the old room: two families
                plan[np++] = (typeof(plan[0])){ ra, rb, k, split }; fams += 1 + split;
            }
        }
        // a kitchen holds a stove for every two families and a table each: un-split rooms until they fit
        // the kitchen's fixed arrangement (below): stoves on the window line after the servants' closet (KW-3
        // places, two families a stove); tables along the corridor wall (KW-3, beside the door, the sink and
        // the counter) and an island row (KW-2)
        int capFam = 2 * (KW - 3) < 2 * KW - 7 ? 2 * (KW - 3) : 2 * KW - 7;   // (the island starts past the closet)
        for (int i = np - 1; i >= 0 && !crowded && fams > capFam; i--) if (plan[i].split) { plan[i].split = 0; fams--; }
        int fam0 = komm_families, ppl0 = komm_people;
        for (int i = 0; i < np; i++) {
            int k = plan[i].band, ra = plan[i].ra, rb = plan[i].rb, y0 = bands[k].y0, y1 = bands[k].y1, dy = bands[k].doorY;
            if (ra > bands[k].a) gal_vwall(p, ra - 1, y0, y1, z, mB);
            if (plan[i].split) {
                int m = (ra + rb) / 2;
                gal_vwall(p, m, y0, y1, z, NK_MAT_PINE);   // the partition: thin boards
                komm_family(p, rg, z, ra, y0, m - 1, y1, ra + 1, dy, crowded, grp);
                komm_family(p, rg, z, m + 1, y0, rb, y1, m + 1, dy, crowded, grp);
            } else komm_family(p, rg, z, ra, y0, rb, y1, (ra + rb) / 2, dy, crowded, grp);
            gal_windows(p, ra, rb, dy == cw ? yB : yF, z, 2);
        }
        fams = komm_families - fam0; int ppl = komm_people - ppl0;
        // the servants' toilet off the kitchen, when one toilet can't take the morning (more than 30 people)
        int ka = kx0;
        if (ppl > 30) {
            int w2 = pf_room(p, RK_WC, 0, z); p->room[w2].grp = grp;
            komm_rect(p, z, kx0, bb0, kx0 + 1, bb0 + 2, w2);
            gal_vwall(p, kx0 + 2, bb0, bb0 + 3, z, mB); gal_hwall(p, kx0, kx0 + 1, bb0 + 3, z, mB);
            gal_door(p, kx0 + 2, bb0 + 1, z);
            pf_thing(p, NB_FURN, NK_FURN_TOILET, kx0, bb0, z); pf_thing(p, NB_FURN, NKP_FURN_SINK, kx0 + 1, bb0, z);
            ka = kx0;   // (the kitchen keeps its full width below the closet)
        }
        (void)ka;
        int stoves = crowded ? (fams + 3) / 4 : (fams + 1) / 2, tables = crowded ? fams / 2 : fams;
        // rows: bb0 the stove line | +1, +2 walkways | +3 the island of tables | +4 walkway (the back door) | bb1
        // tables along the corridor wall, the sink and the counter at its ends
        for (int x = kx0 + 3, k = 0; x <= kx1 && k < stoves; x++, k++) pf_thing(p, NB_WS, NK_WS_STOVE, x, bb0, z);
        pf_thing(p, NB_FURN, NKP_FURN_SINK, kx1, bb1, z); pf_thing(p, NB_WS, NK_WS_COUNTER, kx1 - 1, bb1, z);
        int placed = 0;
        for (int x = kx0; x <= kx1 - 2 && placed < tables; x++) if (x != kx0 + 2) { pf_thing(p, NB_FURN, NK_FURN_TABLE, x, bb1, z); placed++; }
        for (int x = kx0 + (ppl > 30 ? 3 : 1); x <= kx1 - 1 && placed < tables; x++) { pf_thing(p, NB_FURN, NK_FURN_TABLE, x, bb0 + 3, z); placed++; }
        if (placed < tables) { gal_misfit += tables - placed; gal_misfit_by[NB_FURN][NK_FURN_TABLE] += tables - placed; }
        gal_windows(p, kx0, kx1, yB, z, 2);
        pf_thing(p, NB_FURN, NK_FURN_TOILET, x1 - 5, fb1, z); pf_thing(p, NB_FURN, NKP_FURN_SINK, x1 - 4, fb1, z);
        pf_thing(p, NB_FURN, NKP_FURN_BATH, x1 - 2, fb0, z); pf_thing(p, NB_FURN, NKP_FURN_SINK, x1 - 1, fb1, z);
        gal_window(p, x1 - 5, yF, z); gal_window(p, x1 - 2, yF, z);
    }
    // the ground: the paradnaya's street door, the back stair's courtyard door
    pf_door(p, mc + 1, yF, 0, 0, 0);
    pf_door(p, x1 - 2, yB, 0, 0, 0);
    for (int y = yB; y <= yF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, F); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_SLATE; }   // the roof
    p->ndwell = p->nunit;
    NB_GEN(", %d families, %d people on %d floors", komm_families, komm_people, F);
    p->entX = mc + 1; p->entY = yF + 1;
    pf_finish(p);
}
#endif
