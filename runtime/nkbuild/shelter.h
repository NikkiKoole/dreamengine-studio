// nkbuild/shelter.h — a NIGHT SHELTER (nachtopvang), city-1999's own building. NOT shelf.
// Checks: norms.h nb_shelter (+ the cafe's seats / guest wc / serve checks for the soup kitchen).
//
// Two storeys, detached (side walls carry windows), a yard behind. Back (yard, low y) to front (street):
//   GROUND  back band: escape stairwells in both back corners (doors to the yard, panic bars), the
//           staff room + staff wc, the stockroom (yard door: deliveries) | wall |
//           the DINING HALL (soup kitchen: tables, a tea urn; the main stair up; the kitchen and the
//           guest toilets along one side) | the INTAKE LINE: a wall with one INTAKE DESK and one gap
//           beside it, the only way in | the ENTRANCE HALL + the office | the street door, open
//           from 17:00 to 09:00 (opening hours), a panic bar inside
//   UPSTAIRS back rooms | wall | corridor | wall | front rooms, split down the middle into a MEN'S
//           wing and a WOMEN'S wing that meet only on the landing at the top of the main stair: each
//           wing its own corridor, dormitories (navkit plank beds + a locker per bed), a sanitary
//           room (toilets, showers, sinks) and its own escape stair down to the yard
// The guests are strangers (no keys): they get in through the street door in opening hours and past
// the desk; the staff (the business's key) everywhere.
#ifndef NKBUILD_SHELTER_H
#define NKBUILD_SHELTER_H
#include "row.h"

typedef struct { int width, depth; uint32_t seed; } ShelterLot;
static int shl_beds[3];   // [WHO_MEN], [WHO_WOMEN]
static int shl_budget;    // beds the kitchen can feed: twice the dining seats (two sittings)

static int shl_room(Prefab *p, int kind, int unit, int who, int z) { int r = pf_room(p, kind, unit, z); p->room[r].who = who; return r; }
static void shl_rect_room(Prefab *p, int x0, int y0, int x1, int y1, int z, int r) {
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, z); if (c->cell == NK_CELL_AIR) c->room = r; }
}
// fill a dormitory: a bed and its locker in turn, against the walls, as long as both fit
static void shl_dorm(Prefab *p, NbRng *rg, int r, int z, int x0, int y0, int x1, int y1, int who) {
    for (int k = 0; k < 40; k++) {
        int mark = p->nthing, miss = gal_misfit; static int mb[2][256]; memcpy(mb, gal_misfit_by, sizeof mb);
        int b = gal_place(p, rg, r, z, x0, y0, x1, y1, NB_FURN, NK_FURN_PLANK_BED, PL_WALL, 0, 0);
        int l = b >= 0 ? gal_place(p, rg, r, z, x0, y0, x1, y1, NB_FURN, NKP_FURN_LOCKER, PL_WALL, 0, 0) : -1;
        // 5 m2 of dormitory per bed (the norm is 4: leave room to move)
        int beds = 0; for (int i = 0; i < p->nthing; i++) if (p->thing[i].z == z && p->c[z][p->thing[i].y][p->thing[i].x].room == r && p->thing[i].type == NK_FURN_PLANK_BED) beds++;
        if (b < 0 || l < 0 || beds * 5 > (x1 - x0 + 1) * (y1 - y0 + 1) || shl_beds[WHO_MEN] + shl_beds[WHO_WOMEN] >= shl_budget || shl_beds[who] >= 40) {   /* a wing of 40: its washroom fits 4 + 4 */ p->nthing = mark; gal_misfit = miss; memcpy(gal_misfit_by, mb, sizeof mb); break; }
        shl_beds[who]++;
    }
}

static void shelter_build(Prefab *p, const ShelterLot *L) {
    NbRng rng = { L->seed * 2891336453u + 1 }; NbRng *rg = &rng;
    int W = L->width < 26 ? 26 : L->width > 40 ? 40 : L->width, D = L->depth < 20 ? 20 : L->depth > 24 ? 24 : L->depth;
    const int x0 = 2, x1 = x0 + W - 1, yB = 4, yF = yB + D + 1, cx = x0 + W / 2;
    const int mBrick = NK_MAT_BRICK, mCon = NK_MAT_CONCRETE;
    pf_clear(p, x1 + 3, yF + 4, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    memset(shl_beds, 0, sizeof shl_beds);
    // VARIATION: mirrored (kitchen side, which wing is the men's), where the intake desk stands on its
    // line, the washroom by the escape stair or by the landing, one to three dormitories a wing at the front
    nb_gen_reset();
    int mirror = nb_pick(rg, 2), deskOff = nb_vary ? nb_rnd(rg, 7) - 3 : 0, washIn = nb_pick(rg, 2), nd = 2 + (nb_vary ? nb_rnd(rg, 3) - 1 : 0);
    if (W < 30 && nd == 3) nd = 2;
    NB_GEN("kitchen %s, men's wing %s, desk %s, washrooms by the %s, %d front dormitor%s a wing", mirror ? "left" : "right", mirror ? "right" : "left",
           deskOff < 0 ? "left of the door" : deskOff > 0 ? "right of the door" : "by the door", washIn ? "landing" : "escape stairs", nd, nd == 1 ? "y" : "ies");
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_SHELTER + 1;
#define Y(ly) (yB + 1 + (ly))
    for (int z = 0; z <= 1; z++) {
        gal_hwall(p, x0 - 1, x1 + 1, yB, z, mBrick); gal_hwall(p, x0 - 1, x1 + 1, yF, z, mBrick);
        gal_vwall(p, x0 - 1, yB, yF, z, mBrick); gal_vwall(p, x1 + 1, yB, yF, z, mBrick);
        for (int y = Y(0); y <= Y(D - 1); y++) for (int x = x0; x <= x1; x++) pf_floor(p, x, y, z, mCon, 0);
        // the escape stairwells in the back corners (both floors): ramp N, the cell above it open
        for (int side = 0; side < 2; side++) {
            int sx = side ? x1 : x0, inner = side ? x1 - 1 : x0 + 1, wallx = side ? x1 - 2 : x0 + 2;
            int st = shl_room(p, z == 0 ? RK_STAIR : RK_HALL, 0, side ? WHO_WOMEN : WHO_MEN, z);
            shl_rect_room(p, side ? x1 - 1 : x0, Y(0), side ? x1 : x0 + 1, Y(3), z, st);
            gal_vwall(p, wallx, Y(0), Y(3), z, mBrick);
            if (z == 0) { pf_set(p, sx, Y(1), z, NK_CELL_RAMP_N, mCon); pf_at(p, sx, Y(1), z)->room = st;
                          pf_door(p, inner, yB, z, u, 0); pf_at(p, inner, yB, z)->flags |= NB_ESCAPE; }
            else { NbCell *c = pf_at(p, sx, Y(1), z); c->flags &= ~NB_FLOOR; c->room = 0; }
        }
    }
    // ===== ground floor =====
    int z = 0;
    gal_hwall(p, x0, x1, Y(4), z, mBrick);                                   // back band | dining
    int staff = shl_room(p, RK_STAFF, u, 0, z), swc = shl_room(p, RK_WC, u, 0, z), stock = shl_room(p, RK_STOCK, u, 0, z);
    shl_rect_room(p, x0 + 3, Y(0), cx - 2, Y(3), z, staff);
    gal_vwall(p, cx - 1, Y(0), Y(3), z, mBrick); shl_rect_room(p, cx, Y(0), cx + 1, Y(3), z, swc);
    gal_vwall(p, cx + 2, Y(0), Y(3), z, mBrick); shl_rect_room(p, cx + 3, Y(0), x1 - 3, Y(3), z, stock);
    gal_door(p, cx - 1, Y(1), z);                                            // staff room -> staff wc
    pf_door(p, x0 + 5, Y(4), z, u, 0); pf_door(p, cx + 5, Y(4), z, u, 0);    // staff room, stock -> dining (staff)
    gal_window(p, x0 + 5, yB, z); pf_door(p, cx + 5, yB, z, u, 0);           // the stock's yard door: deliveries
    int dining = shl_room(p, RK_DINING, u, 0, z); p->room[dining].pub = 1;
    int kit = shl_room(p, RK_PROKITCHEN, u, 0, z), gwc = shl_room(p, RK_TOILETS, u, 0, z); p->room[gwc].pub = 1;
    int lineY = D - 6;
    shl_rect_room(p, x0, Y(5), x1 - 6, Y(lineY - 1), z, dining);
    gal_vwall(p, x1 - 6, Y(5), Y(lineY - 1), z, mBrick);
    shl_rect_room(p, x1 - 5, Y(5), x1, Y(9), z, kit);
    gal_hwall(p, x1 - 5, x1, Y(10), z, mBrick);
    shl_rect_room(p, x1 - 5, Y(11), x1, Y(lineY - 1), z, gwc);
    pf_door(p, x1 - 6, Y(7), z, u, 0);                                       // kitchen -> dining: staff
    gal_door(p, x1 - 6, Y(12), z);                                           // guest toilets
    pf_set(p, cx, Y(6), z, NK_CELL_RAMP_N, mCon);                            // the main stair up
    // the intake line: a wall, the INTAKE DESK, one gap beside it
    gal_hwall(p, x0, x1, Y(lineY), z, mBrick);
    int deskX = cx - 2 + deskOff;
    int hall = shl_room(p, RK_LOBBY, u, 0, z), office = shl_room(p, RK_OFFICE, u, 0, z); p->room[hall].pub = 1;
    pf_floor(p, deskX, Y(lineY), z, mCon, hall); pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, deskX, Y(lineY), z);
    pf_set(p, deskX, Y(lineY), z, NK_CELL_WINDOW, NK_MAT_GLASS);           // a counter window in the wall, not a gap in it
    pf_door(p, deskX + 1, Y(lineY), z, 0, 0);                                // the way in: a door right beside the desk
    shl_rect_room(p, x0, Y(lineY + 1), x1 - 6, Y(D - 1), z, hall);
    gal_vwall(p, x1 - 6, Y(lineY + 1), Y(D - 1), z, mBrick); shl_rect_room(p, x1 - 5, Y(lineY + 1), x1, Y(D - 1), z, office);
    pf_door(p, x1 - 6, Y(D - 3), z, u, 0);                                   // hall -> office: staff
    for (int x = x0 + 1; x <= x1; x += 3) if (x != cx) gal_window(p, x, yF, z);
    pf_door(p, cx, yF, z, u, 1); pf_at(p, cx, yF, z)->flags |= NB_ESCAPE;    // the street door: public 17-9, panic bar
    if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ cx, yF, z, 17, 9 };
    for (int ly = 6; ly < lineY; ly += 3) { gal_window(p, x0 - 1, Y(ly), z); gal_window(p, x1 + 1, Y(ly), z); }
    // furnish the ground floor
    int seats = 0;
    for (int k = 0; k < 20; k++) {
        int mark = p->nthing, miss = gal_misfit; static int mb[2][256]; memcpy(mb, gal_misfit_by, sizeof mb);
        row_table(p, rg, dining, z, x0, Y(5), x1 - 7, Y(lineY - 1), 4);
        if (p->nthing - mark != 5) { p->nthing = mark; gal_misfit = miss; memcpy(gal_misfit_by, mb, sizeof mb); break; }
        seats += 4;
    }
    shl_budget = 2 * seats;   // a shelter takes the guests it can feed in two sittings
    gal_place(p, rg, dining, z, x0, Y(5), x1 - 7, Y(lineY - 1), NB_FURN, NKP_FURN_TEA_URN, PL_WALL, 0, 0);
    gal_place(p, rg, kit, z, x1 - 5, Y(5), x1, Y(9), NB_WS, NK_WS_STOVE, PL_WALL, 0, 0);
    gal_place(p, rg, kit, z, x1 - 5, Y(5), x1, Y(9), NB_WS, NK_WS_COUNTER, PL_WALL, 0, 0);
    gal_place(p, rg, kit, z, x1 - 5, Y(5), x1, Y(9), NB_WS, NK_WS_COUNTER, PL_WALL, 0, 0);
    gal_place(p, rg, kit, z, x1 - 5, Y(5), x1, Y(9), NB_FURN, NK_FURN_TAP, PL_WALL, 0, 0);
    gal_place(p, rg, kit, z, x1 - 5, Y(5), x1, Y(9), NB_FURN, NK_FURN_FRIDGE, PL_WALL, 0, 0);
    for (int k = 0; k < (seats > 50 ? 3 : 2); k++) gal_place(p, rg, gwc, z, x1 - 5, Y(11), x1, Y(lineY - 1), NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);   // the cafe rule: 2, a 3rd past 50 seats
    gal_place(p, rg, gwc, z, x1 - 5, Y(11), x1, Y(lineY - 1), NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
    row_table(p, rg, staff, z, x0 + 3, Y(0), cx - 2, Y(3), 2);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, cx + 1, Y(0), z); pf_thing(p, NB_FURN, NK_FURN_SINK, cx + 1, Y(2), z);
    gal_place(p, rg, office, z, x1 - 5, Y(lineY + 1), x1, Y(D - 1), NB_FURN, NK_FURN_DESK, PL_WALL, 0, 0);
    gal_place(p, rg, office, z, x1 - 5, Y(lineY + 1), x1, Y(D - 1), NB_FURN, NK_FURN_CHAIR, PL_ANY, 0, 0);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ cx + 4, Y(0), z, 2, 2 };

    // ===== upstairs: the two wings =====
    z = 1;
    gal_hwall(p, x0 + 3, x1 - 3, Y(4), z, mBrick); gal_hwall(p, x0, x1, Y(6), z, mBrick);
    gal_vwall(p, cx, Y(0), Y(4), z, mBrick); gal_vwall(p, cx, Y(6), Y(D - 1), z, mBrick);
    { NbCell *c = pf_at(p, cx, Y(6), z); c->cell = NK_CELL_AIR; c->flags &= ~NB_FLOOR; c->room = 0; }   // the well over the main stair
    int land = shl_room(p, RK_HALL, 0, WHO_ANY, z);
    shl_rect_room(p, cx - 1, Y(5), cx + 1, Y(5), z, land);
    for (int side = 0; side < 2; side++) {
        int who = side ? WHO_WOMEN : WHO_MEN;
        int wa = side ? cx + 1 : x0, wb = side ? x1 : cx - 1;                    // the wing's x range
        int corr = shl_room(p, RK_HALL, 0, who, z);
        shl_rect_room(p, side ? cx + 3 : x0, Y(5), side ? x1 : cx - 3, Y(5), z, corr);
        // the escape-stair landing is part of the wing's corridor (open to it)
        for (int y = Y(0); y <= Y(4); y++) for (int x = (side ? x1 - 1 : x0); x <= (side ? x1 : x0 + 1); x++) {
            NbCell *c = pf_at(p, x, y, z);
            if (y == Y(4)) { c->cell = NK_CELL_AIR; c->flags |= NB_FLOOR; }
            if (c->flags & NB_FLOOR) c->room = corr; }
        gal_door(p, side ? cx + 2 : cx - 2, Y(5), z); pf_at(p, side ? cx + 2 : cx - 2, Y(5), z)->room = 0;   // landing -> this wing
        // back: the sanitary room, then a small dormitory
        int sa = side ? x1 - 8 : x0 + 3, sb = side ? x1 - 3 : x0 + 8;
        if (washIn) { sa = side ? cx + 1 : cx - 6; sb = side ? cx + 6 : cx - 1; }
        int san = shl_room(p, RK_BATH, 0, who, z);
        shl_rect_room(p, sa, Y(0), sb, Y(3), z, san);
        if (washIn) gal_vwall(p, side ? sb + 1 : sa - 1, Y(0), Y(3), z, mBrick); else gal_vwall(p, side ? sa - 1 : sb + 1, Y(0), Y(3), z, mBrick);
        gal_door(p, (sa + sb) / 2, Y(4), z);
        int ba = side ? cx + 1 : sb + 2, bb = side ? sa - 2 : cx - 1;
        if (washIn) { ba = side ? sb + 2 : x0 + 3; bb = side ? x1 - 3 : sa - 2; }
        if (bb - ba >= 2) { int d2 = shl_room(p, RK_DORM, 0, who, z); shl_rect_room(p, ba, Y(0), bb, Y(3), z, d2);
                            gal_door(p, side ? bb : ba, Y(4), z);   // its door away from the middle: never onto the wing's own door
                            shl_dorm(p, rg, d2, z, ba, Y(0), bb, Y(3), who); }
        // front: nd dormitories side by side (a door each, never under the landing)
        int fr[3], fa[3], fb[3], inside = (wb - wa + 1) - (nd - 1), base = inside / nd, extra = inside % nd, fx = wa;
        for (int i = 0; i < nd; i++) {
            fa[i] = fx; fb[i] = fx + base + (i < extra) - 1; fx = fb[i] + 2;
            fr[i] = shl_room(p, RK_DORM, 0, who, z);
            shl_rect_room(p, fa[i], Y(7), fb[i], Y(D - 1), z, fr[i]);
            if (i < nd - 1) gal_vwall(p, fb[i] + 1, Y(7), Y(D - 1), z, mBrick);
            int dx = (fa[i] + fb[i]) / 2; if (abs(dx - cx) <= 2) dx = side ? fb[i] - 1 : fa[i] + 1;
            gal_door(p, dx, Y(6), z);
            for (int x = fa[i] + 1; x <= fb[i]; x += 2) gal_window(p, x, yF, z);
        }
        for (int ly = 8; ly < D; ly += 3) gal_window(p, side ? x1 + 1 : x0 - 1, Y(ly), z);
        gal_window(p, (sa + sb) / 2, yB, z);
        for (int i = 0; i < nd; i++) shl_dorm(p, rg, fr[i], z, fa[i], Y(7), fb[i], Y(D - 1), who);
        int need = (shl_beds[who] + 9) / 10; if (need < 1) need = 1;
        for (int k = 0; k < need; k++) gal_place(p, rg, san, z, sa, Y(0), sb, Y(3), NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);
        for (int k = 0; k < need; k++) gal_place(p, rg, san, z, sa, Y(0), sb, Y(3), NB_FURN, NK_FURN_SHOWER, PL_WALL, 0, 0);
        gal_place(p, rg, san, z, sa, Y(0), sb, Y(3), NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
    }
    // roof
    for (int y = yB; y <= yF; y++) for (int x = x0 - 1; x <= x1 + 1; x++) { NbCell *c = pf_at(p, x, y, 2); c->flags |= NB_FLOOR; c->floorMat = mCon; }
    p->entX = cx; p->entY = yF + 1;
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
#undef Y
}
#endif
