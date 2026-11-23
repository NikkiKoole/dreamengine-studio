// nkbuild/office.h — a BUSINESS BUILDING (bedrijfsverzamelgebouw), after Rotterdam's Groot Handelsgebouw
// (Maaskant and Van Tijen, opened 1953: then the largest collective business building in the Netherlands,
// built for the wholesalers bombed out in 1940). NOT shelf. Checks: norms.h nb_office (the building) and
// nb_norms (every firm's office floor is a workplace), access.h (per firm: its showroom, its staff).
//
// What it takes from the GHG: many FIRMS under one landlord, each an office, a showroom for the buyers
// and a storeroom; lorries driving INTO the building (here through the inner court, in at one end and
// out at the other); GALLERIES round the inner court on every floor; a hall on the station square with
// a PORTER that every visitor passes; the roof as a terrace (with the staff canteen on it).
//
// Plan (y: north facade low, the station square south, high y):
//   north wing  facade | OFFICE x5 (desks by the windows) | wall | SHOWROOM + STOREROOM x3 | inner wall
//   north gallery x2 (z1+; on the ground floor the yard) |  COURT (open to the sky; on the ground floor
//   the lorries' YARD) | south gallery x2 | south wing (the same, mirrored) | the station square
// The two ends (x): an end CORE between the wings: a stair, the shared toilets (on the ground floor the
// lorries' PASSAGE through the building instead), the goods lift. The galleries run round the court as a ring.
// The HALL sits in the middle of the south wing: the street doors, the porter's desk at the one gap in
// the wall to the LIFT LOBBY (two lifts and the main stair); upstairs the lift lobby opens onto the
// gallery, with the landlord's meeting room behind it.
#ifndef NKBUILD_OFFICE_H
#define NKBUILD_OFFICE_H
#include <stdio.h>
#include "row.h"

typedef struct { int width, floors; uint32_t seed; } OfficeLot;
static int of_firms, of_desks, of_seats, of_toilets;
static int of_deskZ[NB_Z];
static int of_lx0, of_lx1, of_yS, of_yF, of_g0, of_x0, of_x1;   // the hall's x, the south wing's inner wall, the facade, the north gallery, the end walls (for tests)
static const char *OF_TRADE[] = { "textiles", "shoes", "radios", "paper", "tobacco", "toys" };

// one level of a switchback stair in a stair room st: vertical (horiz 0) cols sx, sx+1 at row sy+2; or
// horizontal (horiz 1) rows sy, sy+1 at col sx+2. z < top climbs to z+1; z >= 1 opens the hole above the last ramp
static void of_stair(Prefab *p, int sx, int sy, int horiz, int z, int top, int st) {
    int ax = horiz ? sx + 2 : sx, ay = horiz ? sy : sy + 2, bx = horiz ? sx + 2 : sx + 1, by = horiz ? sy + 1 : sy + 2;
    if (z >= 1) { int e = (z - 1) % 2 == 0; NbCell *c = pf_at(p, e ? ax : bx, e ? ay : by, z); c->flags &= ~NB_FLOOR; c->room = 0; }
    if (z < top) {
        int e = z % 2 == 0, rx = e ? ax : bx, ry = e ? ay : by;
        pf_set(p, rx, ry, z, horiz ? (e ? NK_CELL_RAMP_E : NK_CELL_RAMP_W) : (e ? NK_CELL_RAMP_N : NK_CELL_RAMP_S), NKP_MAT_CONCRETE);
        pf_at(p, rx, ry, z)->room = st;
    }
}
static int of_room(Prefab *p, int kind, int unit, int z, int pub) { int r = pf_room(p, kind, unit, z); p->room[r].pub = pub; p->room[r].grp = 1; return r; }

// one firm on one floor: x a..b, its front (showroom + storeroom, doors onto the gallery) only fa..fb;
// outside fa..fb the front rows are part of the office (a corner office at the end of a wing)
#define OF_R(d) (yFac + dir * (d))
static void of_firm(Prefab *p, NbRng *rg, int z, int yFac, int dir, int a, int b, int fa, int fb) {
    const int mB = NK_MAT_BRICK;
    int u = ++p->nunit; p->unitShop[u] = SHOP_FIRM + 1; p->unitGroup[u] = 1; p->unitPeople[u] = 0; of_firms++;
    int off = pf_room(p, RK_BUREAU, u, z), show = pf_room(p, RK_SHOWROOM, u, z), stock = pf_room(p, RK_STOCK, u, z);
    p->room[show].pub = 1;
    int storeLeft = nb_pick(rg, 2), sh0, sh1, st0, st1, wx;
    if (storeLeft) { st0 = fa; st1 = fa + 1; wx = fa + 2; sh0 = fa + 3; sh1 = fb; } else { sh0 = fa; sh1 = fb - 3; wx = fb - 2; st0 = fb - 1; st1 = fb; }
    for (int x = a; x <= b; x++) {
        for (int d = 1; d <= 5; d++) pf_floor(p, x, OF_R(d), z, NK_MAT_PINE, off);
        gal_window(p, x, OF_R(0), z);
        if (x < fa || x > fb) {   // the corner office, walled off from the end core's side of the gallery
            for (int d = 6; d <= 9; d++) { if (x == fa - 1 || x == fb + 1) pf_wall(p, x, OF_R(d), z, mB); else pf_floor(p, x, OF_R(d), z, NK_MAT_PINE, off); }
            continue;
        }
        pf_wall(p, x, OF_R(6), z, mB);
        for (int d = 7; d <= 9; d++) { if (x == wx) pf_wall(p, x, OF_R(d), z, mB); else pf_floor(p, x, OF_R(d), z, NK_MAT_PINE, x >= st0 && x <= st1 ? stock : show); }
        if (x >= sh0 && x <= sh1) gal_window(p, x, OF_R(10), z);   // the shop window onto the gallery
    }
    int ds = (sh0 + sh1) / 2, dso = storeLeft ? sh1 - 1 : sh0 + 1, dst = storeLeft ? st0 : st1, dsi = storeLeft ? st1 : st0;
    pf_door(p, ds, OF_R(10), z, u, 1);      // the showroom: buyers in office hours
    pf_door(p, dst, OF_R(10), z, u, 0);     // the storeroom: goods off the gallery
    pf_door(p, dso, OF_R(6), z, u, 0);      // office <-> showroom (the buyers stay out of the office)
    pf_door(p, dsi, OF_R(6), z, 0, 0);      // office <-> storeroom
    // desks in two rows by the windows, a chair at each
    for (int x = a + 1; x <= b - 1; x += 3) {
        pf_thing(p, NB_FURN, NKP_FURN_DESK, x, OF_R(1), z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, OF_R(2), z);
        pf_thing(p, NB_FURN, NKP_FURN_DESK, x, OF_R(4), z);
        if (x != dso && x != dsi) pf_thing(p, NB_FURN, NK_FURN_CHAIR, x, OF_R(5), z);
        of_desks += 2; of_deskZ[z] += 2;
    }
    // the showroom: the samples along the back wall (racks for textiles, shelves for the rest)
    int trade = nb_rnd(rg, 6);
    for (int x = sh0; x <= sh1; x++) if (x != dso) pf_thing(p, NB_FURN, trade == 0 ? NKP_FURN_CLOTHES_RACK : NKP_FURN_SHELF, x, OF_R(7), z);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ st0, OF_R(8), z, 2, 1 };
}
// split the front range a..b into firms of about tw (a wall between); the first firm reaches back to
// extA, the last on to extB (0 = no corner)
static void of_wing(Prefab *p, NbRng *rg, int z, int yFac, int dir, int a, int b, int extA, int extB, int tw) {
    int len = b - a + 1, n = (len + 1) / (tw + 1); if (n < 1) n = 1; if (n > 24) n = 24;
    int inside = len - (n - 1), base = inside / n, extra = inside % n, x = a;
    for (int i = 0; i < n; i++) {
        int w = base + (i < extra), s0 = x, s1 = x + w - 1;
        of_firm(p, rg, z, yFac, dir, i == 0 && extA ? extA : s0, i == n - 1 && extB ? extB : s1, s0, s1);
        if (i + 1 < n) for (int d = 1; d <= 9; d++) pf_wall(p, s1 + 1, OF_R(d), z, NK_MAT_BRICK);
        x += w + 1;
    }
}
#undef OF_R

static void office_build(Prefab *p, const OfficeLot *L) {
    NbRng rng = { L->seed * 2654435761u + 79 }; NbRng *rg = &rng;
    int W = L->width < 72 ? 72 : L->width > 124 ? 124 : L->width, F = L->floors < 2 ? 2 : L->floors > 6 ? 6 : L->floors;
    const int mC = NKP_MAT_CONCRETE, mB = NK_MAT_BRICK, G = NB_BLDKEY + 1;
    nb_gen_reset();
    // VARIATION: the court's depth, the firms' width, the hall off centre, the canteen's side
    int CW = 10 + nb_pick(rg, 3) * 2, tw = nb_vary ? 8 + nb_rnd(rg, 5) : 10;
    int shift = nb_vary ? nb_rnd(rg, 2 * (W / 8) + 1) - W / 8 : 0;
    const int yN = 2, nIn = yN + 10, g0 = yN + 11, c0 = g0 + 2, c1 = c0 + CW - 1, gs = c1 + 1, sIn = gs + 2, yF = sIn + 10, H = yF + 5;
    pf_clear(p, W, H, F + 2);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    of_firms = of_desks = of_seats = of_toilets = 0; memset(of_deskZ, 0, sizeof of_deskZ);
    int x0 = 2, x1 = W - 3, xa = x0 + 1, xb = x1 - 1, pr0 = g0 + 6;   // the passage rows pr0..pr0+3
    int lx0 = W / 2 - 6 + shift, lx1 = lx0 + 11;
    of_lx0 = lx0; of_lx1 = lx1; of_yS = sIn; of_yF = yF; of_g0 = g0; of_x0 = x0; of_x1 = x1;
    int land = ++p->nunit; p->unitPeople[land] = 0; p->unitShop[land] = SHOP_OFFICES + 1; p->unitGroup[land] = 1;
    int yard = of_room(p, RK_YARD, 0, 0, 0);
    for (int z = 0; z < F; z++) {
        // ---- the shell: facades, the wings' inner walls, the cores' walls ----
        gal_hwall(p, x0, x1, yN, z, mC); gal_hwall(p, x0, x1, yF, z, mC);
        for (int y = yN; y <= yF; y++) { int pass = z == 0 && y >= pr0 && y <= pr0 + 3;
            if (!pass) { pf_wall(p, x0, y, z, mC); pf_wall(p, x1, y, z, mC); } }
        gal_hwall(p, x0, x1, nIn, z, mC); gal_hwall(p, x0, x1, sIn, z, mC);
        for (int y = nIn; y <= sIn; y++) if (!(z == 0 && y >= pr0 && y <= pr0 + 3)) { pf_wall(p, x0 + 7, y, z, mC); pf_wall(p, x1 - 7, y, z, mC); }
        // ---- the firms ----
        of_wing(p, rg, z, yN, 1, x0 + 8, x1 - 8, xa, xb, tw);
        of_wing(p, rg, z, yF, -1, x0 + 8, lx0 - 2, xa, 0, tw);
        of_wing(p, rg, z, yF, -1, lx1 + 2, x1 - 8, 0, xb, tw);
        for (int d = 1; d <= 9; d++) { pf_wall(p, lx0 - 1, yF - d, z, mB); pf_wall(p, lx1 + 1, yF - d, z, mB); }
        // ---- the hall block ----
        int lob = of_room(p, RK_HALL, land, z, 1);
        for (int y = sIn + 1; y <= sIn + 3; y++) for (int x = lx0; x <= lx1; x++) pf_floor(p, x, y, z, mC, lob);
        of_stair(p, lx0, sIn + 1, 1, z, F, lob);
        pf_set(p, lx1, sIn + 1, z, NK_CELL_ELEVATOR, NK_MAT_IRON); pf_set(p, lx1 - 1, sIn + 1, z, NK_CELL_ELEVATOR, NK_MAT_IRON);
        gal_hwall(p, lx0, lx1, yF - 6, z, mB);
        if (z == 0) {   // the hall: street doors, the porter at the one gap through to the lifts
            int hall = of_room(p, RK_LOBBY, land, 0, 1);
            for (int y = yF - 5; y <= yF - 1; y++) for (int x = lx0; x <= lx1; x++) pf_floor(p, x, y, 0, mC, hall);
            for (int x = lx0; x <= lx1; x++) gal_window(p, x, yF, 0);
            int fd[2] = { lx0 + 3, lx1 - 3 };
            for (int k = 0; k < 2; k++) { pf_door(p, fd[k], yF, 0, land, 1); pf_at(p, fd[k], yF, 0)->flags |= NB_ESCAPE; }
            pf_door(p, lx0 + 6, yF - 6, 0, 0, 0);   // the one way through, right beside the porter
            pf_thing(p, NB_FURN, NKP_FURN_PORTER_DESK, lx0 + 5, yF - 5, 0);
            pf_thing(p, NB_FURN, NKP_FURN_BENCH, lx0 + 1, yF - 3, 0); pf_thing(p, NB_FURN, NKP_FURN_BENCH, lx1 - 1, yF - 3, 0);
        } else {        // upstairs: onto the gallery; the landlord's meeting room behind
            pf_door(p, lx0 + 7, sIn, z, 0, 0); pf_door(p, lx1 - 2, sIn, z, 0, 0);
            int meet = of_room(p, RK_OFFICE, land, z, 0);
            for (int y = yF - 5; y <= yF - 1; y++) for (int x = lx0; x <= lx1; x++) pf_floor(p, x, y, z, NK_MAT_PINE, meet);
            for (int x = lx0; x <= lx1; x++) gal_window(p, x, yF, z);
            pf_door(p, lx0 + 8, yF - 6, z, land, 0);
            int tx = (lx0 + lx1) / 2, ty = yF - 3;
            for (int k = -2; k <= 2; k++) { pf_thing(p, NB_FURN, NK_FURN_TABLE, tx + k, ty, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx + k, ty - 1, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx + k, ty + 1, z); }
        }
        // ---- the end cores (k = 0 west, 1 east) ----
        for (int k = 0; k < 2; k++) {
#define X(i) (k ? x1 - (i) : x0 + (i))
            int st = of_room(p, RK_STAIR, 0, z, 0);
            for (int y = g0; y <= g0 + 4; y++) for (int i = 1; i <= 6; i++) pf_floor(p, X(i), y, z, mC, st);
            for (int i = 1; i <= 6; i++) { pf_wall(p, X(i), g0 + 5, z, mC); pf_wall(p, X(i), g0 + 10, z, mC); }
            of_stair(p, k ? x1 - 4 : x0 + 3, g0, 0, z, F, st);
            pf_door(p, X(7), g0 + 2, z, G, 0); pf_at(p, X(7), g0 + 2, z)->flags |= NB_ESCAPE;
            if (z == 0) {   // the passage: the lorries' way in (or out), the stair's second door onto it
                for (int y = pr0; y <= pr0 + 3; y++) for (int i = 0; i <= 7; i++) pf_floor(p, X(i), y, 0, mC, yard);
                pf_door(p, X(6), g0 + 5, 0, G, 0); pf_at(p, X(6), g0 + 5, 0)->flags |= NB_ESCAPE;
            } else {        // the shared toilets: enough for this floor's desks (a toilet per 15), and a sink
                int wc = of_room(p, RK_WC, 0, z, 0);
                for (int y = pr0; y <= pr0 + 3; y++) for (int i = 1; i <= 6; i++) pf_floor(p, X(i), y, z, mC, wc);
                pf_door(p, X(7), pr0 + 1, z, G, 0);
                int need = (of_deskZ[z] + 14) / 15, mine = (need + 1 - k) / 2, n = 0;
                static const int ti[9] = { 1, 1, 1, 1, 2, 3, 4, 5, 6 }, tj[9] = { 0, 1, 2, 3, 0, 0, 0, 0, 0 };
                for (int t = 0; t < 9 && n < mine; t++) { if (ti[t] == 6 && tj[t] == 0) continue; pf_thing(p, NB_FURN, NK_FURN_TOILET, X(ti[t]), pr0 + tj[t], z); n++; }
                pf_thing(p, NB_FURN, NKP_FURN_SINK, X(5), pr0 + 3, z); pf_thing(p, NB_FURN, NKP_FURN_SINK, X(4), pr0 + 3, z);
                of_toilets += n;
            }
            // the goods lift, on the tenants' key (on the ground floor: the dock onto the yard)
            int gl = of_room(p, RK_SERVICE, 0, z, 0);
            for (int y = g0 + 11; y <= sIn - 1; y++) for (int i = 1; i <= 6; i++) pf_floor(p, X(i), y, z, mC, gl);
            pf_set(p, X(5), g0 + 12, z, NK_CELL_ELEVATOR, NK_MAT_IRON);
            pf_door(p, X(7), g0 + 12, z, G, 0);
            if (z == 0) {   // the ground floor's toilets (the passage took their place): off the dock
                int wc = of_room(p, RK_WC, 0, 0, 0);
                for (int y = g0 + 11; y <= sIn - 1; y++) { pf_wall(p, X(4), y, 0, mC); for (int i = 1; i <= 3; i++) pf_floor(p, X(i), y, 0, mC, wc); }
                pf_door(p, X(4), g0 + 11, 0, G, 0);
                int need = (of_deskZ[0] + 14) / 15, mine = (need + 1 - k) / 2, n = 0;
                for (int y = sIn - 1; y >= g0 + 11 && n < mine; y--) { pf_thing(p, NB_FURN, NK_FURN_TOILET, X(1), y, 0); n++; }
                for (int i = 2; i <= 3 && n < mine; i++) { pf_thing(p, NB_FURN, NK_FURN_TOILET, X(i), sIn - 1, 0); n++; }
                for (int y = sIn - 2; y > g0 + 11 && n < mine; y--) { pf_thing(p, NB_FURN, NK_FURN_TOILET, X(3), y, 0); n++; }
                pf_thing(p, NB_FURN, NKP_FURN_SINK, X(2), g0 + 11, 0);
                of_toilets += n;
            }
#undef X
        }
        // ---- the galleries (z1+) or the yard (z0), round the court ----
        int gal = z ? of_room(p, RK_GALLERY, 0, z, 1) : yard;
        for (int y = g0; y <= sIn - 1; y++) for (int x = x0 + 8; x <= x1 - 8; x++) {
            int inCourt = x >= x0 + 10 && x <= x1 - 10 && y >= c0 && y <= c1;
            if (z == 0) { pf_floor(p, x, y, 0, mC, yard); continue; }
            if (!inCourt) { pf_floor(p, x, y, z, mC, gal); continue; }
            if (x == x0 + 10 || x == x1 - 10 || y == c0 || y == c1) pf_set(p, x, y, z, NKP_CELL_RAILING, NK_MAT_IRON);
        }
    }
    // ---- the roof (z = F): a terrace round the court, the stairs' and lifts' heads, the canteen pavilion ----
    int ter = of_room(p, RK_TERRACE, land, F, 1);
    int z = F;
    for (int k = 0; k < 2; k++) {
#define X(i) (k ? x1 - (i) : x0 + (i))
        int st = of_room(p, RK_STAIR, 0, z, 0);
        for (int y = g0; y <= g0 + 4; y++) for (int i = 1; i <= 6; i++) pf_floor(p, X(i), y, z, mC, st);
        for (int i = 0; i <= 7; i++) { pf_wall(p, X(i), nIn, z, mC); pf_wall(p, X(i), g0 + 5, z, mC); }
        for (int y = nIn; y <= g0 + 5; y++) { pf_wall(p, X(0), y, z, mC); pf_wall(p, X(7), y, z, mC); }
        of_stair(p, k ? x1 - 4 : x0 + 3, g0, 0, z, F, st);
        pf_door(p, X(7), g0 + 2, z, G, 0); pf_at(p, X(7), g0 + 2, z)->flags |= NB_ESCAPE;
        for (int y = nIn; y <= g0 + 5; y++) for (int i = 0; i <= 7; i++) { NbCell *c = pf_at(p, X(i), y, z + 1); c->flags |= NB_FLOOR; c->floorMat = mC; }
#undef X
    }
    { int lob = of_room(p, RK_HALL, land, z, 1);
      for (int y = sIn + 1; y <= sIn + 3; y++) for (int x = lx0; x <= lx1; x++) pf_floor(p, x, y, z, mC, lob);
      of_stair(p, lx0, sIn + 1, 1, z, F, lob);
      pf_set(p, lx1, sIn + 1, z, NK_CELL_ELEVATOR, NK_MAT_IRON); pf_set(p, lx1 - 1, sIn + 1, z, NK_CELL_ELEVATOR, NK_MAT_IRON);
      gal_hwall(p, lx0 - 1, lx1 + 1, sIn, z, mC); gal_hwall(p, lx0 - 1, lx1 + 1, yF - 6, z, mC);
      for (int y = sIn; y <= yF - 6; y++) { pf_wall(p, lx0 - 1, y, z, mC); pf_wall(p, lx1 + 1, y, z, mC); }
      pf_door(p, lx0 + 7, sIn, z, 0, 0);
      for (int y = sIn; y <= yF - 6; y++) for (int x = lx0 - 1; x <= lx1 + 1; x++) { NbCell *c = pf_at(p, x, y, z + 1); c->flags |= NB_FLOOR; c->floorMat = mC; } }
    // the canteen: seats for an eighth of the desks (a quarter of the staff eat in, two sittings), tables of
    // four, the coffee counter at the end; on the wider side of the hall (the seed picks when both fit)
    int needSeats = (of_desks + 7) / 8, tables = (needSeats + 3) / 4, cols = (tables + 2) / 3, cw = cols * 4 + 2;
    int roomE = (x1 - 1) - (lx1 + 2) + 1, roomW = (lx0 - 2) - (x0 + 1) + 1;
    int east = roomE >= cw && roomW >= cw ? !nb_pick(rg, 2) : roomE >= roomW;
    int room_ = east ? roomE : roomW; if (cw > room_) { cw = room_; cols = (cw - 2) / 4; }
    int cx0 = east ? lx1 + 2 : lx0 - 1 - cw, cx1 = cx0 + cw - 1;
    { int can = of_room(p, RK_DINING, 0, z, 0);
      for (int y = sIn + 1; y <= yF - 1; y++) for (int x = cx0; x <= cx1; x++) pf_floor(p, x, y, z, NK_MAT_PINE, can);
      gal_hwall(p, cx0 - 1, cx1 + 1, sIn, z, mC);
      for (int y = sIn; y <= yF; y++) { pf_wall(p, cx0 - 1, y, z, mC); pf_wall(p, cx1 + 1, y, z, mC); }
      int d1 = east ? cx0 + 1 : cx1 - 1, d2 = east ? cx1 - 1 : cx0 + 1;
      pf_door(p, d1, sIn, z, G, 0); pf_door(p, d2, sIn, z, G, 0);
      pf_at(p, d1, sIn, z)->flags |= NB_ESCAPE; pf_at(p, d2, sIn, z)->flags |= NB_ESCAPE;
      int n = 0, xs = east ? cx0 + 1 : cx0 + 2;   // the tables from the hall's side; the counter at the far end
      for (int c = 0; c < cols; c++) for (int r = 0; r < 3 && n < tables; r++, n++) {
          int tx = xs + c * 4, ty = sIn + 2 + r * 3;
          pf_thing(p, NB_FURN, NK_FURN_TABLE, tx, ty, z);
          pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx - 1, ty, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx + 1, ty, z);
          pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx, ty - 1, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, tx, ty + 1, z);
          of_seats += 4;
      }
      int kx = east ? cx1 : cx0;
      pf_thing(p, NB_WS, NK_WS_COUNTER, kx, sIn + 4, z); pf_thing(p, NB_FURN, NK_FURN_TAP, kx, sIn + 6, z); pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, kx, sIn + 8, z);
      for (int x = cx0; x <= cx1; x++) gal_window(p, x, yF, z);
      for (int y = sIn; y <= yF; y++) for (int x = cx0 - 1; x <= cx1 + 1; x++) { NbCell *c = pf_at(p, x, y, z + 1); c->flags |= NB_FLOOR; c->floorMat = mC; } }
    // the parapet, the court's railing, the terrace over everything else
    for (int x = x0; x <= x1; x++) { if (pf_at(p, x, yN, z)->cell == NK_CELL_AIR) pf_wall(p, x, yN, z, mC); if (pf_at(p, x, yF, z)->cell == NK_CELL_AIR) pf_wall(p, x, yF, z, mC); }
    for (int y = yN; y <= yF; y++) { if (pf_at(p, x0, y, z)->cell == NK_CELL_AIR) pf_wall(p, x0, y, z, mC); if (pf_at(p, x1, y, z)->cell == NK_CELL_AIR) pf_wall(p, x1, y, z, mC); }
    for (int y = yN + 1; y <= yF - 1; y++) for (int x = x0 + 1; x <= x1 - 1; x++) {
        NbCell *c = pf_at(p, x, y, z);
        int inCourt = x >= x0 + 10 && x <= x1 - 10 && y >= c0 && y <= c1;
        if (c->cell != NK_CELL_AIR || c->room) continue;
        if (!inCourt) pf_floor(p, x, y, z, mC, ter);
        else if (x == x0 + 10 || x == x1 - 10 || y == c0 || y == c1) pf_set(p, x, y, z, NKP_CELL_RAILING, NK_MAT_IRON);
    }
    p->entX = lx0 + 3; p->entY = yF + 1;
    NB_GEN("court %d m, firms about %d m, the hall %s, the canteen %s of it; %d firms, %d desks, %d canteen seats",
           CW, tw, shift < -2 ? "left of centre" : shift > 2 ? "right of centre" : "central", east ? "east" : "west", of_firms, of_desks, of_seats);
    pf_finish(p);
}
#endif
