// nkbuild/portiek.h — a PORTIEKFLAT: the Dutch walk-up of 1920-1965, 3 to 5 storeys, no lift.
// NOT shelf (nk-build bench only). Reuses galerij.h's flat planner (gal_unit) and placement.
//
// A row of PORTIEKEN (stairwells) side by side. Each portiek has its own street door in a stair bay
// that sticks out of the facade; on every landing one flat to the left and one to the right, their
// front doors facing the stair; each flat's storage box sits at the back of the stairwell on its own
// landing. Flats on the ground floor too (with a terrace at the back instead of a balcony).
//
//   [ flat A | party wall | CORE (5 wide) | party wall | flat B ] [ flat A | ... ] ...
//
// Core section, back to front (low y to high y), per level:
//   back wall | box A | wall | box B  (4 deep, rows yB+1..yB+4) | wall with the box doors (yB+5) |
//   stair: switchback ramps in a 2x3 well (cols c0,c0+1, rows yB+6..yB+8) + the stair hall |
//   (no front wall: the hall opens into the bay) | the landing row in the bay, the flats' doors |
//   bay front wall (the street door on the ground floor, windows above)
//
// ACCESS: the street door of portiek g takes group key NB_BLDKEY+g, held only by its own households
// (unitGroup = g). A neighbour from the next portiek can't get in: access.h checks it.
#ifndef NKBUILD_PORTIEK_H
#define NKBUILD_PORTIEK_H
#include "galerij.h"
#include "plumb.h"

typedef struct {
    int portieken;       // stairwells side by side (1..4; fewer if they don't fit the 128 m prefab)
    int floors;          // storeys incl. the ground floor (2..5)
    int mix;             // 0 = small flats, 1 = mixed, 2 = family flats
    uint32_t seed;
} PortLot;
static int port_n;       // portieken actually built

static void port_household(GalUnit *u, NbRng *rng) {   // the galerijflat's rule: flat size picks the household
    int r = nb_rnd(rng, 10);
    u->household = u->beds == 1 ? (r < 5 ? HH_SINGLE : r < 8 ? HH_ELDERLY : HH_COUPLE)
                 : u->beds == 2 ? (r < 5 ? HH_COUPLE : r < 7 ? HH_ELDERLY : HH_FAMILY) : HH_FAMILY;
    u->kids = u->household == HH_FAMILY ? (u->beds == 3 ? 2 : 1) : 0;
}

// PLUMBING (design/nk-plumbing.md). Two networks, two topologies, as in a real portiek:
//   drain   a soil stack per flat column in the wall between its bathroom and its WC, straight down every storey (the
//           layout repeats, so the wet rooms stack), the sewer at its foot; a floor run from each fixture to it.
//   supply  a riser per flat column in the party wall beside the stairwell, the water main (meter cupboard) beside its foot in
//           the stair hall; on each landing a stopcock where it branches into the flat's hall by the front door, then a
//           floor run from there to each fixture.
// The kitchen tap goes on the wet wall: the free kitchen spot nearest the soil stack (far off, its drain has no fall).
static int port_plumb_misfit;   // flats with no bathroom/WC wall to put the stack in (should stay 0)
// BFS a floor run inside the front band (x0..x1, rows y0..y1) from (fx,fy) to a cell that `done` accepts; lay bits on it
static void port_run(Prefab *p, int z, int x0, int x1, int y0, int y1, int fx, int fy, int bits, int tx, int ty, int adj, int nx_, int ny_) {
    static int8_t px[NB_H][NB_W], py[NB_H][NB_W]; static int16_t qx[NB_H * NB_W], qy[NB_H * NB_W];
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) px[y][x] = -2;
    int head = 0, tail = 0, ex = -1, ey = -1;
    px[fy][fx] = -1; qx[tail] = fx; qy[tail++] = fy;
    while (head < tail) {
        int x = qx[head], y = qy[head++];
        if (adj ? abs(x - tx) + abs(y - ty) == 1 : (x == tx && y == ty)) { ex = x; ey = y; break; }
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) {
            int X = x + dx[d], Y = y + dy[d];
            if (X < x0 || X > x1 || Y < y0 || Y > y1 || px[Y][X] != -2 || (X == nx_ && Y == ny_)) continue;
            px[Y][X] = (int8_t)x; py[Y][X] = (int8_t)y; qx[tail] = X; qy[tail++] = Y;
        }
    }
    for (int x = ex, y = ey; x >= 0; ) {
        pl_lay(p, x, y, z, bits);
        int nx = px[y][x], ny = py[y][x]; if (nx < 0) break; x = nx; y = ny;
    }
}
// x0..x1 the flat's interior, hx its hall column by the core, rx the riser's wall column, mx the stair-hall cell for the main
static void port_plumb(Prefab *p, int x0, int x1, int F, int bandF0, int bandF1, int hx, int rx, int mx) {
    int sx = -1;
    for (int x = x0 + 1; x < x1 && sx < 0; x++) {
        if (p->c[0][bandF0][x].cell != NK_CELL_WALL) continue;
        int l = p->c[0][bandF0][x - 1].room, r = p->c[0][bandF0][x + 1].room;
        if (!l || !r) continue;
        int kl = p->room[l].kind, kr = p->room[r].kind;
        if ((kl == RK_BATH && kr == RK_WC) || (kl == RK_WC && kr == RK_BATH)) sx = x;
    }
    if (sx < 0) { port_plumb_misfit++; return; }
    pf_thing(p, NB_FURN, NKP_FURN_WATER_MAIN, mx, bandF1, 0);   // the meter cupboard under the stairs
    for (int z = 0; z < F; z++) {
        pl_lay(p, sx, bandF0, z, NKP_PIPE_WALL_DRAIN | NKP_PIPE_STACK | (z == 0 ? NKP_PIPE_END : 0));                   // the soil stack
        pl_lay(p, rx, bandF1, z, NKP_PIPE_WALL_SUPPLY | NKP_PIPE_STACK | NKP_PIPE_VALVE | (z == 0 ? NKP_PIPE_END : 0));  // the riser
        for (int i = 0; i < p->nthing; i++) {   // the kitchen tap on the wet wall
            NbThing *t = &p->thing[i];
            if (t->kind != NB_FURN || t->type != NK_FURN_TAP || t->z != z || t->x < x0 || t->x > x1 || t->y < bandF0 || t->y > bandF1) continue;
            int r = p->c[z][t->y][t->x].room, bx = t->x, by = t->y, bd = abs(t->x - sx) + abs(t->y - bandF0);
            for (int y = bandF0; y <= bandF1; y++) for (int x = x0; x <= x1; x++) {
                int d = abs(x - sx) + abs(y - bandF0);
                if (d < bd && gal_free(p, x, y, z, r)) { bd = d; bx = x; by = y; }
            }
            t->x = (int8_t)bx; t->y = (int8_t)by;
        }
        for (int i = 0; i < p->nthing; i++) {
            const NbThing *t = &p->thing[i];
            if (!pl_fixture(t) || t->z != z || t->x < x0 || t->x > x1 || t->y < bandF0 || t->y > bandF1) continue;
            port_run(p, z, x0, x1, bandF0, bandF1, t->x, t->y, NKP_PIPE_FLOOR_DRAIN, sx, bandF0, 1, sx, bandF0);    // to the soil stack
            port_run(p, z, x0, x1, bandF0, bandF1, t->x, t->y, NKP_PIPE_FLOOR_SUPPLY, hx, bandF1, 0, sx, bandF0);   // from the branch by the door
        }
    }
}

static void port_build(Prefab *p, const PortLot *L) {
    NbRng rng = { L->seed * 2654435761u + 977 };
    int F = L->floors < 2 ? 2 : L->floors > 5 ? 5 : L->floors;
    int n = L->portieken < 1 ? 1 : L->portieken > 4 ? 4 : L->portieken;
    const int m = 1, mBrick = NK_MAT_BRICK, mCon = NK_MAT_CONCRETE;
    // flat widths per portiek (both flats of a stairwell the same, mirrored), shrunk until the row fits
    // VARIATION: the two flats of a landing may differ (a one-bed beside a three-bed)
    nb_gen_reset();
    int beds[4], width[4], bedsB[4], widthB[4], W, unequal = 0;
    for (;;) {
        W = m + 1; unequal = 0;
        for (int i = 0; i < n; i++) {
            int r = nb_rnd(&rng, 10);
            beds[i] = L->mix == 0 ? (r < 7 ? 1 : 2) : L->mix == 2 ? (r < 5 ? 3 : 2) : (r < 3 ? 1 : r < 7 ? 2 : 3);
            width[i] = gal_unit_width(beds[i]) + nb_rnd(&rng, 2);
            bedsB[i] = beds[i]; widthB[i] = width[i];
            if (nb_pick(&rng, 2)) { int r2 = nb_rnd(&rng, 10);
                bedsB[i] = L->mix == 0 ? (r2 < 7 ? 1 : 2) : L->mix == 2 ? (r2 < 5 ? 3 : 2) : (r2 < 3 ? 1 : r2 < 7 ? 2 : 3);
                widthB[i] = gal_unit_width(bedsB[i]) + nb_rnd(&rng, 2); unequal += bedsB[i] != beds[i]; }
            W += width[i] + 1 + 5 + 1 + widthB[i] + 1;
        }
        W += m;
        if (W <= NB_W || n == 1) break;
        n--;
    }
    port_n = n;
    int H = 22, yB = m + 3, yF = yB + 11;
    pf_clear(p, W, H, F + 1);
    gal_nunits = 0; gal_misfit = 0; port_plumb_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    int x = m + 1;
    for (int g = 0; g < n; g++) {
        int a0 = x, a1 = a0 + width[g] - 1;        // flat A interior
        int c0 = a1 + 2;                           // core interior c0..c0+4
        int b0 = c0 + 6, b1 = b0 + widthB[g] - 1;  // flat B interior
        x = b1 + 2;
        int s0 = yB + 6, s1 = yB + 7;              // the stair well: rows s0..s0+2, cols c0 (a), c0+1 (b)
        for (int z = 0; z < F; z++) {
            // shell: end/party walls, back + front walls across the whole portiek
            gal_vwall(p, a0 - 1, yB, yF, z, mBrick); gal_vwall(p, b1 + 1, yB, yF, z, mBrick);
            gal_vwall(p, a1 + 1, yB, yF, z, mCon); gal_vwall(p, b0 - 1, yB, yF, z, mCon);
            gal_hwall(p, a0 - 1, b1 + 1, yB, z, mBrick); gal_hwall(p, a0 - 1, b1 + 1, yF, z, mBrick);
            // the two flats of this landing
            for (int side = 0; side < 2; side++) {
                GalUnit *u = &gal_units[gal_nunits++];
                u->z = z; u->beds = side ? bedsB[g] : beds[g]; u->entryFirst = 1;
                u->x0 = side ? b0 : a0; u->x1 = side ? b1 : a1;
                u->mirrored = side == 0;           // A: its local x 0 (the entry) is at its right edge, by the core
                port_household(u, &rng);
                gal_unit(p, &rng, u, yB, yF);
                p->unitGroup[u->id] = g;
            }
            int uA = gal_units[gal_nunits - 2].id, uB = gal_units[gal_nunits - 1].id;
            // the core: stair hall (shared by this portiek: unit 0, group g)
            int hall = pf_room(p, RK_LOBBY, 0, z); p->room[hall].grp = g;
            for (int y = s0; y < yF; y++) for (int cx = c0; cx <= c0 + 4; cx++) pf_floor(p, cx, y, z, mCon, hall);
            for (int cx = c0; cx <= c0 + 4; cx++) pf_floor(p, cx, yF, z, mCon, hall);          // open to the bay
            // storage boxes at the back, one per flat on this landing, locked with its key
            int boxA = pf_room(p, RK_STORAGE, uA, z), boxB = pf_room(p, RK_STORAGE, uB, z);
            for (int y = yB + 1; y <= yB + 4; y++) {
                pf_floor(p, c0, y, z, mCon, boxA); pf_floor(p, c0 + 1, y, z, mCon, boxA);
                pf_wall(p, c0 + 2, y, z, mBrick);
                pf_floor(p, c0 + 3, y, z, mCon, boxB); pf_floor(p, c0 + 4, y, z, mCon, boxB);
            }
            gal_hwall(p, c0, c0 + 4, yB + 5, z, mBrick);
            pf_door(p, c0 + 1, yB + 5, z, uA, 0);
            pf_door(p, c0 + 3, yB + 5, z, uB, 0);
            if (p->npile + 2 < NB_MAXPILE) { p->pile[p->npile++] = (NbPile){ c0, yB + 1, z, 2, 2 };
                                              p->pile[p->npile++] = (NbPile){ c0 + 3, yB + 1, z, 2, 2 }; }
            // the switchback stair (the galerijflat's: ramp N on even storeys, ramp S on odd ones)
            if (z >= 1) { NbCell *c = pf_at(p, (z - 1) % 2 == 0 ? c0 : c0 + 1, s1, z); c->flags &= ~NB_FLOOR; c->room = 0; }
            if (z < F - 1) pf_set(p, z % 2 == 0 ? c0 : c0 + 1, s1, z, z % 2 == 0 ? NK_CELL_RAMP_N : NK_CELL_RAMP_S, mCon);
            // the bay: a landing row in front of both flats' doors, walled in, street door below
            for (int bx = a1; bx <= b0; bx++) pf_floor(p, bx, yF + 1, z, mCon, hall);
            gal_hwall(p, a1 - 1, b0 + 1, yF + 2, z, mBrick);
            pf_wall(p, a1 - 1, yF + 1, z, mBrick); pf_wall(p, b0 + 1, yF + 1, z, mBrick);
            if (z == 0) {
                pf_door(p, c0 + 2, yF + 2, z, NB_BLDKEY + g, 0);                               // the portiek's street door
                pf_thing(p, NB_FURN, NKP_FURN_MAILBOX, c0 + 4, yF + 1, z);
            } else gal_windows(p, c0, c0 + 4, yF + 2, z, 3);                                 // the stair window
        }
        port_plumb(p, a0, a1, F, yB + 8, yB + 10, a1, a1 + 1, c0); port_plumb(p, b0, b1, F, yB + 8, yB + 10, b0, b0 - 1, c0 + 4);
        p->entX = c0 + 2; p->entY = yF + 3;
        // roof over the whole portiek
        for (int y = yB; y <= yF + 2; y++) for (int rx = a0 - 1; rx <= b1 + 1; rx++) {
            NbCell *c = pf_at(p, rx, y, F); c->flags |= NB_FLOOR; c->floorMat = mCon;
        }
    }
    p->ndwell = p->nunit;
    { int f = 0; for (int g = 0; g < n; g++) f += 2; NB_GEN("%d flats a floor, %d stairwell%s with unequal flats", f, unequal, unequal == 1 ? "" : "s"); }
    pf_finish(p);
}
#endif
