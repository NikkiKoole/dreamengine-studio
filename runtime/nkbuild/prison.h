// nkbuild/prison.h — a 1999 Dutch remand PRISON (huis van bewaring), one storey. NOT shelf.
// Checks: norms.h nb_prison. The night shelter turned inside out: the walls keep people IN.
//
// A perimeter wall round the site. Back (low y) to front (street, high y):
//   the SPORTS FIELD | wall (one staff-release door from the central corridor) |
//   two CELL WINGS, men (left) and women (right), either side of the secure CENTRAL CORRIDOR; each
//   wing: its own enclosed YARD on the outside, the DAY ROOM at its outer end, a corridor with single
//   CELLS above and below (bed, toilet, sink, desk, a window), a shower room, the wing door to the
//   central corridor at its inner end | a light strip (the bottom cells' windows) | the kitchen and
//   the staff room off the central corridor | the front corridor | the GATEHOUSE on the perimeter:
//   the VISITING ROOM behind a VISITOR AIRLOCK and the visitors' hall (street door open 13-17), the
//   staff SALLY PORT (two staff doors in series) in the middle, the CONTROL ROOM.
// Doors: cell, day-room and yard doors are ASSOCIATION doors (inmates pass them in association hours)
// and STAFF-RELEASE doors (opened centrally in a fire); the wing doors and the field door are staff
// release only; the sally port's doors are neither (they stay shut in a fire: you evacuate to the
// yards and the field, inside the wall).
#ifndef NKBUILD_PRISON_H
#define NKBUILD_PRISON_H
#include "row.h"

typedef struct { int width; uint32_t seed; } PrisonLot;
static int prs_cells[3];

static int prs_room(Prefab *p, int kind, int unit, int who, int pub) { int r = pf_room(p, kind, unit, 0); p->room[r].who = who; p->room[r].pub = pub; return r; }
static void prs_rect(Prefab *p, int x0, int y0, int x1, int y1, int r, int mat) {
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) pf_floor(p, x, y, 0, mat, r);
}
static void prs_door(Prefab *p, int x, int y, int lock, int flags) { pf_door(p, x, y, 0, lock, 0); pf_at(p, x, y, 0)->flags |= flags; pf_at(p, x, y, 0)->room = 0; }

static void prison_build(Prefab *p, const PrisonLot *L) {
    NbRng rng = { L->seed * 747796405u + 2891336453u }; NbRng *rg = &rng;
    int W = L->width < 70 ? 70 : L->width > 120 ? 120 : L->width;
    const int H = 45, yP = 41, cx = W / 2, mCon = NKP_MAT_CONCRETE, mBrick = NK_MAT_BRICK;
    pf_clear(p, W, H, 2);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    memset(prs_cells, 0, sizeof prs_cells);
    // VARIATION: mirrored (the visitors' side, which wing is the men's), the yards' and day rooms' width,
    // single cells 3 or 4 m wide
    nb_gen_reset();
    int mirror = nb_pick(rg, 2), yw = 8 + (nb_vary ? nb_rnd(rg, 4) - 1 : 0), dw = 6 + (nb_vary ? nb_rnd(rg, 4) - 1 : 0), cw = 3 + nb_pick(rg, 2), P = cw + 1;
    NB_GEN("visitors %s, men's wing %s, yards %d m, day rooms %d m, cells %dx3 m", mirror ? "right" : "left", mirror ? "right" : "left", yw, dw, cw);
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_PRISON + 1;
    const int REL = NB_STAFFREL, ASC = NB_ASSOC | NB_STAFFREL;
    // ---- the perimeter wall ----
    gal_hwall(p, 1, W - 2, 1, 0, mCon); gal_hwall(p, 1, W - 2, yP, 0, mCon);
    gal_vwall(p, 1, 1, yP, 0, mCon); gal_vwall(p, W - 2, 1, yP, 0, mCon);
    // ---- the sports field, and the wall under it ----
    int field = prs_room(p, RK_FIELD, u, WHO_ANY, 0);
    for (int y = 2; y <= 9; y++) for (int x = 2; x <= W - 3; x++) pf_at(p, x, y, 0)->room = field;
    gal_hwall(p, 2, W - 3, 10, 0, mCon); gal_hwall(p, 2, W - 3, 21, 0, mCon);
    // ---- the central corridor (rows 11..30) and the field door ----
    int corr = prs_room(p, RK_HALL, u, WHO_ANY, 0);
    prs_rect(p, cx - 1, 11, cx + 1, 30, corr, mCon);
    gal_vwall(p, cx - 2, 11, 29, 0, mCon); gal_vwall(p, cx + 2, 11, 29, 0, mCon);
    prs_door(p, cx, 10, u, REL);
    // ---- the two wings ----
    for (int side = 0; side < 2; side++) {
        int who = side ? WHO_WOMEN : WHO_MEN;
        int out0 = side ? cx + 3 : yw + 3, out1 = side ? W - yw - 4 : cx - 3;   // the wing's x range
        int yard0 = side ? W - 2 - yw : 2, yard1 = side ? W - 3 : 1 + yw;       // its yard
        int dir = side ? -1 : 1;                                               // from the outer end inwards
        int outer = side ? out1 : out0, inner = side ? out0 : out1;
        int yard = prs_room(p, RK_YARD, u, who, 0);
        for (int y = 11; y <= 20; y++) for (int x = yard0; x <= yard1; x++) pf_at(p, x, y, 0)->room = yard;
        gal_vwall(p, side ? yard0 - 1 : yard1 + 1, 11, 20, 0, mCon);
        // the day room at the outer end (6 wide, the wing's full depth), its yard door
        int dr = prs_room(p, RK_DAYROOM, u, who, 0);
        int da = side ? outer - (dw - 1) : outer, db = side ? outer : outer + dw - 1;
        prs_rect(p, da, 11, db, 20, dr, mCon);
        int dwall = side ? da - 1 : db + 1;
        gal_vwall(p, dwall, 11, 20, 0, mBrick);
        prs_door(p, side ? yard0 - 1 : yard1 + 1, 15, u, ASC);                // day room -> yard
        prs_door(p, dwall, 15, u, ASC);                                        // day room -> wing corridor
        // the wing corridor (rows 15..16), the cells above (11..13) and below (18..20)
        int wc = prs_room(p, RK_HALL, u, who, 0);
        int ca = side ? inner : dwall + 1, cb = side ? dwall - 1 : inner;
        prs_rect(p, ca, 15, cb, 16, wc, mCon);
        gal_hwall(p, ca, cb, 14, 0, mBrick); gal_hwall(p, ca, cb, 17, 0, mBrick);
        prs_door(p, side ? inner - 1 : inner + 1, 15, u, REL);                // the wing door: staff only
        int showers = 0, showerRoom = 0;
        for (int row = 0; row < 2; row++) {
            int y0 = row ? 18 : 11, y1 = y0 + 2, doorY = row ? 17 : 14, front = row ? 18 : 13, back = row ? 21 : 10;
            for (int k = 0; ; k++) {
                int c1 = side ? cb - k * P : ca + k * P + cw - 1, c0 = c1 - cw + 1;   // walk the cells from the day room inwards
                if (side ? c0 < ca : c1 > cb) break;
                if (side ? c0 - 1 >= ca : c1 + 1 <= cb) gal_vwall(p, side ? c0 - 1 : c1 + 1, y0, y1, 0, mBrick);
                int last = side ? c0 - P < ca : c1 + P > cb;
                if (row == 0 && last && !showerRoom) {   // the last top slot, by the wing door: the showers
                    showerRoom = prs_room(p, RK_BATH, u, who, 0);
                    prs_rect(p, c0, y0, c1, y1, showerRoom, mCon);
                    gal_door(p, c0 + 1, doorY, 0);
                    continue;
                }
                int r = prs_room(p, RK_CELL, u, who, 0);
                prs_rect(p, c0, y0, c1, y1, r, mCon);
                prs_door(p, c0 + 1, doorY, u, ASC);
                gal_window(p, c0 + 1, back, 0);
                pf_thing(p, NB_FURN, NK_FURN_PLANK_BED, c0, back == 10 ? y0 : y1, 0);
                pf_thing(p, NB_FURN, NK_FURN_TOILET, c1, back == 10 ? y0 : y1, 0);
                pf_thing(p, NB_FURN, NKP_FURN_SINK, c1, y0 + 1, 0);
                pf_thing(p, NB_FURN, NKP_FURN_DESK, c0, y0 + 1, 0);
                (void)front;
                prs_cells[who]++;
            }
        }
        // showers: one per 10 inmates (the room holds up to 6)
        if (showerRoom) { int need = (prs_cells[who] + 9) / 10; int x0r = 0, x1r = 0;
            for (int x = 2; x < W - 2; x++) if (pf_at(p, x, 12, 0)->room == showerRoom) { if (!x0r) x0r = x; x1r = x; }
            for (int k = 0; k < need; k++) gal_place(p, rg, showerRoom, 0, x0r, 11, x1r, 13, NB_FURN, NKP_FURN_SHOWER, PL_ANY, 0, 0);
            showers = need; }
        (void)showers; (void)dir;
        // a sliver left over where the cells don't divide the wing evenly: brick it up
        for (int y = 11; y <= 20; y++) for (int x = ca; x <= cb; x++) { NbCell *c = pf_at(p, x, y, 0); if (c->cell == NK_CELL_AIR && !c->room) pf_wall(p, x, y, 0, mBrick); }
        // the day room: tables, a TV
        for (int k = 0; k < 4; k++) row_table(p, rg, dr, 0, da, 11, db, 20, 4);
        gal_place(p, rg, dr, 0, da, 11, db, 20, NB_FURN, NKP_FURN_TV, PL_WALL, 0, 0);
        gal_window(p, side ? yard0 - 1 : yard1 + 1, 13, 0); gal_window(p, side ? yard0 - 1 : yard1 + 1, 18, 0);
    }
    // ---- the light strip (row 22: ground), the staff block (rows 24..28) ----
    gal_vwall(p, cx - 2, 22, 23, 0, mCon); gal_vwall(p, cx + 2, 22, 23, 0, mCon);
    gal_hwall(p, cx - 15, cx + 15, 23, 0, mBrick); gal_hwall(p, cx - 15, cx + 15, 29, 0, mBrick);
    prs_rect(p, cx - 1, 23, cx + 1, 23, corr, mCon);                          // the central corridor runs on through the staff block's wall
    for (int y = 24; y <= 28; y++) { pf_wall(p, cx - 15, y, 0, mBrick); pf_wall(p, cx + 15, y, 0, mBrick); }
    int kit = prs_room(p, RK_KITCHEN, u, WHO_ANY, 0), staff = prs_room(p, RK_STAFF, u, WHO_ANY, 0), swc = prs_room(p, RK_WC, u, WHO_ANY, 0);
    prs_rect(p, cx - 14, 24, cx - 3, 28, kit, mCon);
    prs_rect(p, cx + 3, 24, cx + 11, 28, staff, mCon);
    gal_vwall(p, cx + 12, 24, 28, 0, mBrick); prs_rect(p, cx + 13, 24, cx + 14, 28, swc, mCon);
    gal_vwall(p, cx - 2, 24, 28, 0, mCon); gal_vwall(p, cx + 2, 24, 28, 0, mCon);
    prs_door(p, cx - 2, 26, u, 0); prs_door(p, cx + 2, 26, u, 0); gal_door(p, cx + 12, 25, 0);
    for (int x = cx - 12; x <= cx - 4; x += 4) gal_window(p, x, 23, 0);
    gal_place(p, rg, kit, 0, cx - 14, 24, cx - 3, 28, NB_WS, NK_WS_STOVE, PL_WALL, 0, 0);
    gal_place(p, rg, kit, 0, cx - 14, 24, cx - 3, 28, NB_WS, NK_WS_COUNTER, PL_WALL, 0, 0);
    gal_place(p, rg, kit, 0, cx - 14, 24, cx - 3, 28, NB_FURN, NK_FURN_TAP, PL_WALL, 0, 0);
    gal_place(p, rg, kit, 0, cx - 14, 24, cx - 3, 28, NB_FURN, NKP_FURN_FRIDGE, PL_WALL, 0, 0);
    row_table(p, rg, staff, 0, cx + 3, 24, cx + 11, 28, 4);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, cx + 14, 24, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, cx + 13, 24, 0);
    // ---- the front corridor (row 30) and the gatehouse (rows 32..40, walls 31 and 41) ----
    int gx0 = cx - 12, gx1 = cx + 12;
    prs_rect(p, gx0, 30, gx1, 30, corr, mCon);
    gal_hwall(p, gx0 - 1, gx1 + 1, 29, 0, mBrick); prs_rect(p, cx - 1, 29, cx + 1, 29, corr, mCon);
    gal_vwall(p, gx0 - 1, 29, yP, 0, mBrick); gal_vwall(p, gx1 + 1, 29, yP, 0, mBrick);
    gal_hwall(p, gx0 - 1, gx1 + 1, 31, 0, mBrick);
    // the staff sally port (cx-1..cx+1), outer and inner door
    int sl = prs_room(p, RK_SLUIS, u, WHO_ANY, 0);
    prs_rect(p, cx - 1, 32, cx + 1, 40, sl, mCon);
    gal_vwall(p, cx - 2, 32, 40, 0, mBrick); gal_vwall(p, cx + 2, 32, 40, 0, mBrick);
    prs_door(p, cx, 31, u, 0); prs_door(p, cx, yP, u, 0);
    // the control room (right)
    int ctl = prs_room(p, RK_CONTROL, u, WHO_ANY, 0);
    prs_rect(p, cx + 3, 32, gx1, 40, ctl, mCon);
    prs_door(p, cx + 2, 36, u, 0);
    gal_window(p, gx1 - 3, yP, 0); gal_window(p, cx + 4, 31, 0);
    gal_place(p, rg, ctl, 0, cx + 3, 32, gx1, 40, NB_FURN, NKP_FURN_DESK, PL_WALL, 0, 0);
    gal_place(p, rg, ctl, 0, cx + 3, 32, gx1, 40, NB_FURN, NK_FURN_CHAIR, PL_ANY, 0, 0);
    // the visitors (left): visiting room 32..34, wall 35, visitor airlock 36..37, wall 38, hall 39..40
    int vis = prs_room(p, RK_VISIT, u, WHO_ANY, 1), vsl = prs_room(p, RK_SLUIS, u, WHO_ANY, 1), vh = prs_room(p, RK_LOBBY, u, WHO_ANY, 1);
    prs_rect(p, gx0, 32, cx - 3, 34, vis, mCon);
    gal_hwall(p, gx0, cx - 3, 35, 0, mBrick);
    prs_rect(p, gx0, 36, cx - 3, 37, vsl, mCon);
    gal_hwall(p, gx0, cx - 3, 38, 0, mBrick);
    prs_rect(p, gx0, 39, cx - 3, 40, vh, mCon);
    int dvx = gx0 + 4;
    prs_door(p, dvx, yP, u, 0); pf_at(p, dvx, yP, 0)->flags |= NB_PUBLIC_HOURS;
    prs_door(p, dvx, 38, u, 0); pf_at(p, dvx, 38, 0)->flags |= NB_PUBLIC_HOURS;
    prs_door(p, dvx, 35, u, 0); pf_at(p, dvx, 35, 0)->flags |= NB_PUBLIC_HOURS;
    if (p->nhours + 3 <= 64) { p->hours[p->nhours++] = (NbHours){ dvx, yP, 0, 13, 17 }; p->hours[p->nhours++] = (NbHours){ dvx, 38, 0, 13, 17 };
                               p->hours[p->nhours++] = (NbHours){ dvx, 35, 0, 13, 17 }; }
    prs_door(p, gx0 + 6, 31, u, 0);                                            // the inmates' door into the visiting room
    for (int k = 0; k < 2; k++) row_table(p, rg, vis, 0, gx0, 32, cx - 3, 34, 2);
    gal_window(p, gx0 + 2, yP, 0);
    p->entX = dvx; p->entY = yP + 1;
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}
#endif
