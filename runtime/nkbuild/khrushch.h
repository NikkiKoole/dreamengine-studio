// nkbuild/khrushch.h — a KHRUSHCHYOVKA (the Soviet mass panel block, 1958-1970s; the GDR's Plattenbau
// is its cousin). NOT shelf. Checks: norms.h nb_khrushch (+ the household and access checks).
//
// Built the way they were DESIGNED: from a CATALOGUE. The plan sits on a 4 m axis grid (a 3 m room and
// a bearing cross wall, the panel factory's module); the catalogue holds three FLAT PLANS, 2, 3 and 4
// modules wide, and the typical SECTIONS that pair them round a stair. A building is a row of sections
// picked from the catalogue. Inside a flat the partitions (thin, non-bearing) go where the plan says;
// the bearing walls (between flats, round the stairs) stand on the axes, and the norms check that.
// The flat plans (row 0 = the back facade, the stair to the right; mirrored for the flat on its left):
//   1K  the room doubles as bedroom and living; kitchen, hall, the COMBINED bathroom (bath, wc, sink)
//   2K  the living room is WALK-THROUGH (the bedroom is reached through it; the parents sleep in it)
//   3K  living walk-through to one bedroom, the other off the hall; two box rooms
// Five storeys: no lift (the Soviet rule: a lift from six storeys up). Each section has its own street
// door and its own key (the portiekflat's group key).
#ifndef NKBUILD_KHRUSHCH_H
#define NKBUILD_KHRUSHCH_H
#include <stdio.h>
#include "row.h"

typedef struct { int sections, floors; uint32_t seed; } KhrLot;
enum { KH_1K, KH_2K, KH_3K };
static const char *KH_PLAN[3][10] = {
    { "LLLLLLL", "LLLLLLL", "LLLLLLL", "LLLLLLL", "LLLLLLL", "#####+#", "KKK+HHH", "KKK#HHH", "KKK##+#", "KKK#WWW" },
    { "LLLLL#BBBBB", "LLLLL#BBBBB", "LLLLL+BBBBB", "LLLLL#BBBBB", "LLLLL#BBBBB", "####+######", "KKK+HHHHHHH", "KKK#HHHHHHH", "KKK##+##+##", "KKK#PPP#WWW" },
    { "LLLLL#BBBB#CCCC", "LLLLL#BBBB#CCCC", "LLLLL+BBBB#CCCC", "LLLLL#BBBB#CCCC", "LLLLL#BBBB#CCCC", "####+######+###", "KKK+HHHHHHHHHHH", "KKK#HHHHHHHHHHH", "KKK##+##+###+##", "KKK#PPP#WWW#QQQ" },
};
static const int KH_W[3] = { 7, 11, 15 };
// the typical sections: (flat left of the stair, flat right of it)
static const int KH_SECTIONS[][2] = { { KH_1K, KH_2K }, { KH_2K, KH_2K }, { KH_1K, KH_3K }, { KH_2K, KH_3K }, { KH_3K, KH_3K }, { KH_2K, KH_1K } };
#define KH_NSEC ((int)(sizeof KH_SECTIONS / sizeof KH_SECTIONS[0]))
static int kh_axis0, kh_flats, kh_people;

// stamp one flat plan at interior x a (w wide), rows y0.., floor z; mirror = the stair is on its left
static void kh_flat(Prefab *p, NbRng *rg, int type, int a, int y0, int z, int mirror, int entX, int grp) {
    int w = KH_W[type], u = ++p->nunit, room[128] = { 0 };
    int people = type == KH_1K ? 1 + nb_rnd(rg, 2) : type == KH_2K ? 2 + nb_rnd(rg, 2) : 3 + nb_rnd(rg, 2);
    p->unitPeople[u] = people; p->unitGroup[u] = grp; kh_flats++; kh_people += people;
    for (int r = 0; r < 10; r++) for (int c = 0; c < w; c++) {
        char ch = KH_PLAN[type][r][c]; int x = mirror ? a + w - 1 - c : a + c, y = y0 + r;
        if (ch == '#') { pf_wall(p, x, y, z, NKP_MAT_CONCRETE); continue; }
        if (ch == '+') { gal_door(p, x, y, z); continue; }
        if (!room[(int)ch]) {
            int kind = ch == 'L' ? RK_LIVING : ch == 'B' || ch == 'C' ? RK_BEDROOM : ch == 'K' ? RK_KITCHEN : ch == 'H' ? RK_HALL : ch == 'W' ? RK_BATH : RK_STORAGE;
            room[(int)ch] = pf_room(p, kind, u, z);
        }
        pf_floor(p, x, y, z, NK_MAT_PINE, room[(int)ch]);
    }
    pf_door(p, entX, y0 + 7, z, u, 0);   // the front door, off the stair landing
    // furnish each room of the plan in its own rectangle
    for (int ch = 'A'; ch <= 'Z'; ch++) {
        if (!room[ch]) continue;
        int xa = 999, xb = -1, ya = 999, yb = -1;
        for (int r = 0; r < 10; r++) for (int c = 0; c < w; c++) if (KH_PLAN[type][r][c] == ch) {
            int x = mirror ? a + w - 1 - c : a + c; if (x < xa) xa = x; if (x > xb) xb = x; if (y0 + r < ya) ya = y0 + r; if (y0 + r > yb) yb = y0 + r; }
        int r_ = room[ch];
        if (ch == 'L') {   // the living room: the table; in a 1K and a 2K the parents' bed too
            row_living(p, rg, r_, z, xa, ya, xb, yb, people);
            if (type != KH_3K) row_bedroom(p, rg, r_, z, xa, ya, xb, yb, people >= 2, people == 1, 0);
            gal_windows(p, xa, xb, y0 - 1, z, 2);
        } else if (ch == 'B') {
            int kids = type == KH_3K ? 0 : people - 2; if (kids < 0) kids = 0;
            if (type == KH_3K) row_bedroom(p, rg, r_, z, xa, ya, xb, yb, 1, 0, 0);
            else row_bedroom(p, rg, r_, z, xa, ya, xb, yb, 0, kids ? kids : 1, 1);
            gal_windows(p, xa, xb, y0 - 1, z, 1);
        } else if (ch == 'C') { row_bedroom(p, rg, r_, z, xa, ya, xb, yb, 0, people - 2 > 0 ? people - 2 : 1, 1); gal_windows(p, xa, xb, y0 - 1, z, 1); }
        else if (ch == 'K') { row_kitchen(p, rg, r_, z, xa, ya, xb, yb); gal_windows(p, xa, xb, y0 + 10, z, 1); }
        else if (ch == 'W') {   // the combined bathroom: a bath, the wc, a sink in a row
            pf_thing(p, NB_FURN, NKP_FURN_BATH, xa, ya, z); pf_thing(p, NB_FURN, NK_FURN_TOILET, xa + 1, ya, z); pf_thing(p, NB_FURN, NKP_FURN_SINK, xa + 2, ya, z); }
        else if (ch == 'P' || ch == 'Q') { if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ xa, ya, z, xb - xa + 1, 1 }; }
    }
}

static void khr_build(Prefab *p, const KhrLot *L) {
    NbRng rng = { L->seed * 2654435761u + 63 }; NbRng *rg = &rng;
    int ns = L->sections < 1 ? 1 : L->sections > 6 ? 6 : L->sections, F = L->floors < 2 ? 2 : L->floors > 5 ? 5 : L->floors;
    const int yB = 4, yF = yB + 11, H = yF + 5;
    // VARIATION: which typical sections from the catalogue, in which order
    nb_gen_reset();
    int sec[8], W = 2 + 1;
    for (int i = 0; i < ns; i++) { sec[i] = nb_vary ? nb_rnd(rg, KH_NSEC) : (i % KH_NSEC); W += KH_W[KH_SECTIONS[sec[i]][0]] + 1 + 3 + 1 + KH_W[KH_SECTIONS[sec[i]][1]] + 1; }
    W += 2;
    while (W > NB_W && ns > 1) { ns--; W = 3; for (int i = 0; i < ns; i++) W += KH_W[KH_SECTIONS[sec[i]][0]] + 5 + KH_W[KH_SECTIONS[sec[i]][1]] + 1; W += 2; }
    pf_clear(p, W, H, F + 1);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    kh_flats = kh_people = 0;
    int x0 = 2, x = x0 + 1; kh_axis0 = x0;
    static const char *FN[3] = { "1", "2", "3" };
    NB_GEN("%d sections:", ns);
    for (int i = 0; i < ns; i++) NB_GEN(" %s+%s", FN[KH_SECTIONS[sec[i]][0]], FN[KH_SECTIONS[sec[i]][1]]);
    NB_GEN(" (rooms a flat), %d storeys, no lift", F);
    for (int i = 0; i < ns; i++) {
        int tA = KH_SECTIONS[sec[i]][0], tB = KH_SECTIONS[sec[i]][1], grp = i;
        int aA = x, sx = aA + KH_W[tA] + 1, aB = sx + 4, end = aB + KH_W[tB];
        for (int z = 0; z < F; z++) {
            // the bearing walls: the facades, the section's ends, the stair's two sides (all on the axes)
            gal_hwall(p, aA - 1, end, yB, z, NKP_MAT_CONCRETE); gal_hwall(p, aA - 1, end, yF, z, NKP_MAT_CONCRETE);
            gal_vwall(p, aA - 1, yB, yF, z, NKP_MAT_CONCRETE); gal_vwall(p, end, yB, yF, z, NKP_MAT_CONCRETE);
            gal_vwall(p, sx - 1, yB, yF, z, NKP_MAT_CONCRETE); gal_vwall(p, sx + 3, yB, yF, z, NKP_MAT_CONCRETE);
            // the stair: switchback ramps, the landing doors at row +8
            int st = pf_room(p, RK_STAIR, 0, z); p->room[st].grp = grp;
            for (int y = yB + 1; y < yF; y++) for (int k = 0; k < 3; k++) pf_floor(p, sx + k, y, z, NKP_MAT_CONCRETE, st);
            if (z >= 1) { NbCell *c = pf_at(p, (z - 1) % 2 == 0 ? sx : sx + 1, yB + 5, z); c->flags &= ~NB_FLOOR; c->room = 0; }
            if (z < F - 1) { int col = z % 2 == 0 ? sx : sx + 1; pf_set(p, col, yB + 5, z, z % 2 == 0 ? NK_CELL_RAMP_N : NK_CELL_RAMP_S, NKP_MAT_CONCRETE); pf_at(p, col, yB + 5, z)->room = st; }
            gal_window(p, sx + 1, yB, z);
            kh_flat(p, rg, tA, aA, yB + 1, z, 0, sx - 1, grp);
            kh_flat(p, rg, tB, aB, yB + 1, z, 1, sx + 3, grp);
        }
        pf_door(p, sx + 1, yF, 0, NB_BLDKEY + grp, 0);   // the section's street door: its own key
        pf_thing(p, NB_FURN, NKP_FURN_MAILBOX, sx + 2, yF - 1, 0);
        x = end + 1;
    }
    for (int y = yB; y <= yF; y++) for (int xx = x0; xx < x; xx++) { NbCell *c = pf_at(p, xx, y, F); c->flags |= NB_FLOOR; c->floorMat = NKP_MAT_CONCRETE; }   // the flat roof
    p->ndwell = p->nunit;
    NB_GEN(", %d flats, %d people", kh_flats, kh_people);
    p->entX = x0 + KH_W[KH_SECTIONS[sec[0]][0]] + 3; p->entY = yF + 1;
    pf_finish(p);
}
#endif
