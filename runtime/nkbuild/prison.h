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
#include <math.h>
#include "row.h"

typedef struct { int width; uint32_t seed; int koepel; } PrisonLot;   // koepel: the round panopticon (koepel_build)
static int prs_cells[3];

static int prs_room(Prefab *p, int kind, int unit, int who, int pub) { int r = pf_room(p, kind, unit, 0); p->room[r].who = who; p->room[r].pub = pub; return r; }
static void prs_rect(Prefab *p, int x0, int y0, int x1, int y1, int r, int mat) {
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) pf_floor(p, x, y, 0, mat, r);
}
static void prs_door(Prefab *p, int x, int y, int lock, int flags) { pf_door(p, x, y, 0, lock, 0); pf_at(p, x, y, 0)->flags |= flags; pf_at(p, x, y, 0)->room = 0; }

// the staff block (kitchen, staff room, wc), the front corridor and the GATEHOUSE (sally port, control room,
// the visitors' side) along the street wall yP; o shifts it down (the prison's own rows: o = 0)
static int prs_entX;
static void prs_front(Prefab *p, NbRng *rg, int u, int cx, int o, int yP, int corr, int mCon, int mBrick) {
    gal_hwall(p, cx - 15, cx + 15, (23 + o), 0, mBrick); gal_hwall(p, cx - 15, cx + 15, (29 + o), 0, mBrick);
    prs_rect(p, cx - 1, (23 + o), cx + 1, (23 + o), corr, mCon);                          // the central corridor runs on through the staff block's wall
    for (int y = 24 + o; y <= 28 + o; y++) { pf_wall(p, cx - 15, y, 0, mBrick); pf_wall(p, cx + 15, y, 0, mBrick); }
    int kit = prs_room(p, RK_KITCHEN, u, WHO_ANY, 0), staff = prs_room(p, RK_STAFF, u, WHO_ANY, 0), swc = prs_room(p, RK_WC, u, WHO_ANY, 0);
    prs_rect(p, cx - 14, (24 + o), cx - 3, (28 + o), kit, mCon);
    prs_rect(p, cx + 3, (24 + o), cx + 11, (28 + o), staff, mCon);
    gal_vwall(p, cx + 12, (24 + o), (28 + o), 0, mBrick); prs_rect(p, cx + 13, (24 + o), cx + 14, (28 + o), swc, mCon);
    gal_vwall(p, cx - 2, (24 + o), (28 + o), 0, mCon); gal_vwall(p, cx + 2, (24 + o), (28 + o), 0, mCon);
    prs_door(p, cx - 2, (26 + o), u, 0); prs_door(p, cx + 2, (26 + o), u, 0); gal_door(p, cx + 12, (25 + o), 0);
    for (int x = cx - 12; x <= cx - 4; x += 4) gal_window(p, x, (23 + o), 0);
    gal_place(p, rg, kit, 0, cx - 14, (24 + o), cx - 3, (28 + o), NB_WS, NK_WS_STOVE, PL_WALL, 0, 0);
    gal_place(p, rg, kit, 0, cx - 14, (24 + o), cx - 3, (28 + o), NB_WS, NK_WS_COUNTER, PL_WALL, 0, 0);
    gal_place(p, rg, kit, 0, cx - 14, (24 + o), cx - 3, (28 + o), NB_FURN, NK_FURN_TAP, PL_WALL, 0, 0);
    gal_place(p, rg, kit, 0, cx - 14, (24 + o), cx - 3, (28 + o), NB_FURN, NK_FURN_FRIDGE, PL_WALL, 0, 0);
    row_table(p, rg, staff, 0, cx + 3, (24 + o), cx + 11, (28 + o), 4);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, cx + 14, (24 + o), 0); pf_thing(p, NB_FURN, NK_FURN_SINK, cx + 13, (24 + o), 0);
    // ---- the front corridor (row (30 + o)) and the gatehouse (rows 32..40, walls 31 and 41) ----
    int gx0 = cx - 12, gx1 = cx + 12;
    prs_rect(p, gx0, (30 + o), gx1, (30 + o), corr, mCon);
    gal_hwall(p, gx0 - 1, gx1 + 1, (29 + o), 0, mBrick); prs_rect(p, cx - 1, (29 + o), cx + 1, (29 + o), corr, mCon);
    gal_vwall(p, gx0 - 1, (29 + o), yP, 0, mBrick); gal_vwall(p, gx1 + 1, (29 + o), yP, 0, mBrick);
    gal_hwall(p, gx0 - 1, gx1 + 1, (31 + o), 0, mBrick);
    // the staff sally port (cx-1..cx+1), outer and inner door
    int sl = prs_room(p, RK_SLUIS, u, WHO_ANY, 0);
    prs_rect(p, cx - 1, (32 + o), cx + 1, (40 + o), sl, mCon);
    gal_vwall(p, cx - 2, (32 + o), (40 + o), 0, mBrick); gal_vwall(p, cx + 2, (32 + o), (40 + o), 0, mBrick);
    prs_door(p, cx, (31 + o), u, 0); prs_door(p, cx, yP, u, 0);
    // the control room (right)
    int ctl = prs_room(p, RK_CONTROL, u, WHO_ANY, 0);
    prs_rect(p, cx + 3, (32 + o), gx1, (40 + o), ctl, mCon);
    prs_door(p, cx + 2, (36 + o), u, 0);
    gal_window(p, gx1 - 3, yP, 0); gal_window(p, cx + 4, (31 + o), 0);
    gal_place(p, rg, ctl, 0, cx + 3, (32 + o), gx1, (40 + o), NB_FURN, NK_FURN_DESK, PL_WALL, 0, 0);
    gal_place(p, rg, ctl, 0, cx + 3, (32 + o), gx1, (40 + o), NB_FURN, NK_FURN_CHAIR, PL_ANY, 0, 0);
    // the visitors (left): visiting room 32..34, wall (35 + o), visitor airlock 36..37, wall (38 + o), hall 39..40
    int vis = prs_room(p, RK_VISIT, u, WHO_ANY, 1), vsl = prs_room(p, RK_SLUIS, u, WHO_ANY, 1), vh = prs_room(p, RK_LOBBY, u, WHO_ANY, 1);
    prs_rect(p, gx0, (32 + o), cx - 3, (34 + o), vis, mCon);
    gal_hwall(p, gx0, cx - 3, (35 + o), 0, mBrick);
    prs_rect(p, gx0, (36 + o), cx - 3, (37 + o), vsl, mCon);
    gal_hwall(p, gx0, cx - 3, (38 + o), 0, mBrick);
    prs_rect(p, gx0, (39 + o), cx - 3, (40 + o), vh, mCon);
    int dvx = gx0 + 4;
    prs_door(p, dvx, yP, u, 0); pf_at(p, dvx, yP, 0)->flags |= NB_PUBLIC_HOURS;
    prs_door(p, dvx, (38 + o), u, 0); pf_at(p, dvx, (38 + o), 0)->flags |= NB_PUBLIC_HOURS;
    prs_door(p, dvx, (35 + o), u, 0); pf_at(p, dvx, (35 + o), 0)->flags |= NB_PUBLIC_HOURS;
    if (p->nhours + 3 <= 64) { p->hours[p->nhours++] = (NbHours){ dvx, yP, 0, 13, 17 }; p->hours[p->nhours++] = (NbHours){ dvx, (38 + o), 0, 13, 17 };
                               p->hours[p->nhours++] = (NbHours){ dvx, (35 + o), 0, 13, 17 }; }
    prs_door(p, gx0 + 6, (31 + o), u, 0);                                            // the inmates' door into the visiting room
    for (int k = 0; k < 2; k++) row_table(p, rg, vis, 0, gx0, (32 + o), cx - 3, (34 + o), 2);
    gal_window(p, gx0 + 2, yP, 0);
    prs_entX = dvx;
}

static void koepel_build(Prefab *p, const PrisonLot *L);
static void prison_build(Prefab *p, const PrisonLot *L) {
    if (L->koepel) { koepel_build(p, L); return; }
    NbRng rng = { L->seed * 747796405u + 2891336453u }; NbRng *rg = &rng;
    int W = L->width < 70 ? 70 : L->width > 120 ? 120 : L->width;
    const int H = 45, yP = 41, cx = W / 2, mCon = NK_MAT_CONCRETE, mBrick = NK_MAT_BRICK;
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
                pf_thing(p, NB_FURN, NK_FURN_SINK, c1, y0 + 1, 0);
                pf_thing(p, NB_FURN, NK_FURN_DESK, c0, y0 + 1, 0);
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
    prs_front(p, rg, u, cx, 0, yP, corr, mCon, mBrick);
    p->entX = prs_entX; p->entY = yP + 1;
    if (mirror) gal_mirror_x(p);
    pf_roof_indoor(p, NK_MAT_CONCRETE);
    pf_finish(p);
}

// ================= the KOEPELGEVANGENIS (Breda and Arnhem 1886, Haarlem 1901) =================
// A round domed cell house after Bentham's panopticon: the cells in rings along the outer wall, three or
// four storeys of them, their doors on ring GALLERIES round an open hall; in the middle of the hall floor
// the GUARD POST, glass all round, from which one warder sees every cell door on every gallery. Two stairs
// (east, west) in the cell ring; a shower room on every gallery; on the ground floor a passage north to the
// walled AIRING YARD and one south, along a covered corridor across the field, to the front building (the
// kitchen and staff block, the gatehouse with the sally port and the visitors' side: prs_front). Men only.
static int kp_R, kp_cx, kp_cy, kp_floors, kp_cells, kp_sectors;   // (kp_*: for tests)
enum { KP_OUT, KP_OWALL, KP_CELLS, KP_IWALL, KP_GALLERY, KP_RAIL, KP_VOID };
static double kp_d(int x, int y) { double dx = x + 0.5 - kp_cx, dy = y + 0.5 - kp_cy; return sqrt(dx * dx + dy * dy); }
static int kp_band(int x, int y) { double d = kp_d(x, y); int R = kp_R;
    return d >= R ? KP_OUT : d >= R - 1 ? KP_OWALL : d >= R - 5 ? KP_CELLS : d >= R - 6 ? KP_IWALL : d >= R - 8 ? KP_GALLERY : d >= R - 9 ? KP_RAIL : KP_VOID; }
static double kp_ang(int x, int y) { double a = atan2(y + 0.5 - kp_cy, x + 0.5 - kp_cx); return a < 0 ? a + 2 * M_PI : a; }
enum { KO_STAIR_E = -2, KO_STAIR_W = -3, KO_PASS_N = -4, KO_PASS_S = -5 };
static int kp_owner(int x, int y, int z, int N) {   // which room of the cell ring this cell belongs to (a sector, or a special)
    if (y >= kp_cy - 3 && y <= kp_cy + 3) return x >= kp_cx ? KO_STAIR_E : KO_STAIR_W;
    if (z == 0 && x >= kp_cx - 1 && x <= kp_cx + 1) return y < kp_cy ? KO_PASS_N : KO_PASS_S;
    return (int)(kp_ang(x, y) / (2 * M_PI / N)) % N;
}
// a door in the inner (or outer) wall ring between room r and band `to`, nearest the angle a
static int kp_door_at(Prefab *p, int z, int r, int wallBand, int toBand, int toRoom, double a, int *ox, int *oy) {
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    double best = 1e9; int bx = -1, by = -1;
    for (int y = 1; y < p->h - 1; y++) for (int x = 1; x < p->w - 1; x++) {
        if (kp_band(x, y) != wallBand) continue;
        int in = 0, out = 0, third = 0;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; const NbCell *c = pf_at(p, nx, ny, z);
            if (c->room == r && pf_walkable(p, nx, ny, z) && !nk_is_ramp(c->cell)) in = 1;
            else if (kp_band(nx, ny) == toBand && (toRoom < 0 || c->room == toRoom) && c->cell == NK_CELL_AIR) out = 1;
            else if (c->room && c->room != r) third = 1;   // a door into two rooms at once: a sector's corner
            if (c->cell == NK_CELL_DOOR) third = 1; }
        if (!in || !out || third) continue;
        double da = fabs(kp_ang(x, y) - a); if (da > M_PI) da = 2 * M_PI - da;
        if (da < best) { best = da; bx = x; by = y; }
    }
    if (bx < 0) return 0;
    *ox = bx; *oy = by; return 1;
}
static void kp_door(Prefab *p, int x, int y, int z, int lock, int flags) { pf_door(p, x, y, z, lock, 0); pf_at(p, x, y, z)->flags |= flags; pf_at(p, x, y, z)->room = 0; }
static int kp_room(Prefab *p, int kind, int unit, int who, int z) { int r = pf_room(p, kind, unit, z); p->room[r].who = who; return r; }
static void koepel_build(Prefab *p, const PrisonLot *L) {
    NbRng rng = { L->seed * 747796405u + 977 }; NbRng *rg = &rng;
    int W = L->width < 56 ? 56 : L->width > 64 ? 64 : L->width;
    const int mCon = NK_MAT_CONCRETE, mBrick = NK_MAT_BRICK;
    nb_gen_reset();
    // VARIATION: three or four storeys, the dome's size (the lot's width), mirrored (the visitors' side)
    int F = 3 + nb_pick(rg, 2), mirror = nb_pick(rg, 2), R = (W - 16) / 2;
    int cx = W / 2, cy = 11 + R, yG = cy + R + 3, yP = yG + 18, H = yP + 4;
    kp_R = R; kp_cx = cx; kp_cy = cy; kp_floors = F; kp_cells = 0;
    pf_clear(p, W, H, F + 1);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    memset(prs_cells, 0, sizeof prs_cells);
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_PRISON + 1;
    const int REL = NB_STAFFREL, ASC = NB_ASSOC | NB_STAFFREL;
    // ---- the perimeter wall ----
    gal_hwall(p, 1, W - 2, 1, 0, mCon); gal_hwall(p, 1, W - 2, yP, 0, mCon);
    gal_vwall(p, 1, 1, yP, 0, mCon); gal_vwall(p, W - 2, 1, yP, 0, mCon);
    // ---- how many cells a ring: a cell with its share of the radial walls about 14 m2 (9 m2 clear) ----
    int ring = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (kp_band(x, y) == KP_CELLS) ring++;
    int N = ring / 14; kp_sectors = N;
    // ---- the dome, storey by storey ----
    int hall = 0, gal[NB_Z] = { 0 };
    for (int z = 0; z < F; z++) {
        int rid[64] = { 0 }, special[6] = { 0 };   // sector rooms; specials by -owner
        // walls between owners: the sector side takes the wall (a stair or a passage keeps its cells)
        for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) {
            int b = kp_band(x, y);
            if (b == KP_OWALL || b == KP_IWALL) { pf_wall(p, x, y, z, mBrick); continue; }
            if (b != KP_CELLS) continue;
            int o = kp_owner(x, y, z, N), wall = 0;
            static const int dx[] = { 1, 0, -1, 0 }, dy[] = { 0, 1, 0, -1 };
            for (int d = 0; d < 4 && !wall; d++) { int nx = x + dx[d], ny = y + dy[d]; if (kp_band(nx, ny) != KP_CELLS) continue;
                int o2 = kp_owner(nx, ny, z, N); if (o2 == o) continue;
                if (o >= 0 && o2 < 0) wall = 1;                    // a sector next to a special: the sector walls
                else if (o >= 0 && o2 >= 0 && d < 2) wall = 1;     // two sectors: the lower-left one walls (right, down)
            }
            if (wall) { pf_wall(p, x, y, z, mBrick); continue; }
            int r;
            if (o < 0) { if (!special[-o]) { int k = o == KO_STAIR_E || o == KO_STAIR_W ? RK_STAIR : RK_HALL; special[-o] = kp_room(p, k, u, WHO_MEN, z); } r = special[-o]; }
            else { if (!rid[o]) rid[o] = kp_room(p, RK_CELL, u, WHO_MEN, z); r = rid[o]; }
            pf_floor(p, x, y, z, mCon, r);
        }
        // the gallery (z0: the hall floor, the guard post in its middle), the railing, the void
        if (z == 0) { hall = prs_room(p, RK_HALL, u, WHO_MEN, 0); gal[0] = hall; }
        else gal[z] = kp_room(p, RK_HALL, u, WHO_MEN, z);
        int post = 0;
        for (int y = 1; y < H - 1; y++) for (int x = 1; x < W - 1; x++) {
            int b = kp_band(x, y); double d = kp_d(x, y);
            if (z == 0 && b >= KP_GALLERY) {
                if (d < 2) { if (!post) post = prs_room(p, RK_POST, u, WHO_ANY, 0); pf_floor(p, x, y, 0, mCon, post); }
                else if (d < 3) gal_window(p, x, y, 0);
                else pf_floor(p, x, y, 0, mCon, hall);
            } else if (b == KP_GALLERY) pf_floor(p, x, y, z, mCon, gal[z]);
            else if (b == KP_RAIL) pf_set(p, x, y, z, NK_CELL_RAILING, NK_MAT_IRON);
        }
        if (post) { prs_door(p, cx, cy + 2, u, 0); pf_thing(p, NB_FURN, NK_FURN_DESK, cx, cy, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, cx - 1, cy, 0); }
        // the stairs: east and west, a switchback in each
        pf_stair(p, cx + R - 4, cy - 2, 0, z, F - 1, special[-KO_STAIR_E]);
        pf_stair(p, cx - R + 2, cy - 2, 0, z, F - 1, special[-KO_STAIR_W]);
        int dx0, dy0;
        if (kp_door_at(p, z, special[-KO_STAIR_E], KP_IWALL, KP_GALLERY, -1, 0, &dx0, &dy0)) pf_door(p, dx0, dy0, z, 0, 0);
        if (kp_door_at(p, z, special[-KO_STAIR_W], KP_IWALL, KP_GALLERY, -1, M_PI, &dx0, &dy0)) pf_door(p, dx0, dy0, z, 0, 0);
        // the passages (ground floor): north to the airing yard, south to the front
        if (z == 0) {
            if (kp_door_at(p, 0, special[-KO_PASS_N], KP_IWALL, KP_GALLERY, -1, 1.5 * M_PI, &dx0, &dy0)) prs_door(p, dx0, dy0, u, ASC);
            if (kp_door_at(p, 0, special[-KO_PASS_S], KP_IWALL, KP_GALLERY, -1, 0.5 * M_PI, &dx0, &dy0)) prs_door(p, dx0, dy0, u, REL);
        }
        // the cells: a door onto the gallery, a window in the outer wall, bed, toilet, sink, desk; the
        // sector beside the east stair is the gallery's shower room, a sliver too small for a cell a store
        int nCellsZ = 0, showerR = 0;
        for (int s = 0; s < N; s++) { int r = rid[s]; if (!r) continue;
            int n = 0, x0 = W, y0 = H, x1 = 0, y1 = 0;
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (pf_at(p, x, y, z)->room == r) { n++; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
            double mid = (s + 0.5) * 2 * M_PI / N;
            if (!kp_door_at(p, z, r, KP_IWALL, KP_GALLERY, -1, mid, &dx0, &dy0)) { for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (pf_at(p, x, y, z)->room == r) pf_wall(p, x, y, z, mBrick); continue; }
            if (!showerR && n >= 9 && mid < 0.5 * M_PI && mid > 0.15) { p->room[r].kind = RK_BATH; showerR = r; pf_door(p, dx0, dy0, z, 0, 0); continue; }
            if (n < 9) { p->room[r].kind = RK_STORAGE; kp_door(p, dx0, dy0, z, u, 0); continue; }
            kp_door(p, dx0, dy0, z, u, ASC);
            int wx, wy; if (kp_door_at(p, z, r, KP_OWALL, KP_OUT, -1, mid, &wx, &wy)) gal_window(p, wx, wy, z);
            gal_place(p, rg, r, z, x0, y0, x1, y1, NB_FURN, NK_FURN_PLANK_BED, PL_WALL, 0, 0);
            gal_place(p, rg, r, z, x0, y0, x1, y1, NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);
            gal_place(p, rg, r, z, x0, y0, x1, y1, NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
            gal_place(p, rg, r, z, x0, y0, x1, y1, NB_FURN, NK_FURN_DESK, PL_WALL, 0, 0);
            nCellsZ++; prs_cells[WHO_MEN]++;
        }
        if (showerR) { int x0 = W, y0 = H, x1 = 0, y1 = 0;
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (pf_at(p, x, y, z)->room == showerR) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
            for (int k = 0; k < (nCellsZ + 9) / 10; k++) gal_place(p, rg, showerR, z, x0, y0, x1, y1, NB_FURN, NKP_FURN_SHOWER, PL_ANY, 0, 0); }
        kp_cells += nCellsZ;
    }
    // ---- the dome over it all ----
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (kp_band(x, y) != KP_OUT) { NbCell *c = pf_at(p, x, y, F); c->flags |= NB_FLOOR; c->floorMat = NK_MAT_SLATE; }
    // ---- the airing yard (north, inside the perimeter, walled off from the field) ----
    int yard = prs_room(p, RK_YARD, u, WHO_MEN, 0);
    for (int y = 2; y < cy; y++) for (int x = cx - 6; x <= cx + 6; x++) if (kp_band(x, y) == KP_OUT) pf_at(p, x, y, 0)->room = yard;
    for (int y = 2; y < cy; y++) { if (kp_band(cx - 7, y) == KP_OUT) pf_wall(p, cx - 7, y, 0, mCon); if (kp_band(cx + 7, y) == KP_OUT) pf_wall(p, cx + 7, y, 0, mCon); }
    pf_thing(p, NB_FURN, NKP_FURN_BENCH, cx - 5, 3, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, cx + 5, 3, 0);
    { // the north passage's outer door: the outer-wall cell between the passage and the yard
      int pn = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_HALL && p->room[r].z == 0 && r != hall) { int hit = 0;
          for (int y = 0; y < cy && !hit; y++) for (int x = cx - 1; x <= cx + 1; x++) if (pf_at(p, x, y, 0)->room == r) hit = 1; if (hit) { pn = r; break; } }
      int dx0, dy0; if (pn && kp_door_at(p, 0, pn, KP_OWALL, KP_OUT, yard, 1.5 * M_PI, &dx0, &dy0)) prs_door(p, dx0, dy0, u, ASC); }
    // ---- the corridor south across the field to the front building; the field door ----
    int corr = prs_room(p, RK_HALL, u, WHO_ANY, 0), yTop = cy;
    while (kp_band(cx, yTop) != KP_OUT) yTop++;
    prs_rect(p, cx - 1, yTop, cx + 1, yG - 1, corr, mCon);
    gal_vwall(p, cx - 2, yTop, yG - 1, 0, mBrick); gal_vwall(p, cx + 2, yTop, yG - 1, 0, mBrick);
    prs_door(p, cx, yTop - 1, u, REL);
    prs_door(p, cx + 2, yTop + 1, u, REL);
    for (int y = yTop; y < yG; y++) for (int x = cx - 1; x <= cx + 1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mCon; }
    prs_front(p, rg, u, cx, yG - 23, yP, corr, mCon, mBrick);
    // ---- the field: the open ground inside the wall ----
    int field = prs_room(p, RK_FIELD, u, WHO_ANY, 0);
    for (int y = 2; y < yP; y++) for (int x = 2; x < W - 2; x++) { NbCell *c = pf_at(p, x, y, 0); if (c->cell == NK_CELL_AIR && !c->room && kp_band(x, y) == KP_OUT) c->room = field; }
    p->entX = prs_entX; p->entY = yP + 1;
    NB_GEN("%d storeys, %d cells (%d a ring), a dome of %d m, the visitors %s", F, kp_cells, N, 2 * R, mirror ? "right" : "left");
    if (mirror) gal_mirror_x(p);
    pf_roof_indoor(p, NK_MAT_CONCRETE);
    pf_finish(p);
}
#endif
