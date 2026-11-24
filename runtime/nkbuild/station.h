// nkbuild/station.h — a 1999 Dutch RAILWAY STATION on a through line. NOT shelf.
// Checks: norms.h nb_station (a port of navkit's own stop detection, trains.c RebuildStations).
//
// navkit has trains: a STOP is a CELL_TRACK cell with a CELL_PLATFORM next to it, claiming up to 8
// contiguous platform cells along the track; each connected stretch of track is a LINE. So this
// building is 1:1 with a navkit system that already runs. Back (low y) to front (street, high y):
//   fence | (4 tracks) back platform, track 4, track 3 | ISLAND PLATFORM | track 2, track 1 |
//   PLATFORM 1 | the STATION HALL (paid side: the stair and lift up to the footbridge, benches,
//   departures | the barrier line: ticket barriers when gated, open floor when not (Dutch stations had
//   no gates in 1999: the OV-chipkaart gates came around 2009) | unpaid side: ticket office windows,
//   ticket machines, the kiosk, toilets, luggage lockers, the entrance, open 05:00-01:00) | the
//   street with bike parking
// A FOOTBRIDGE at the upper level crosses over the tracks; stairs AND lifts at every platform.
// Tracks run the full width of the lot (a line through); platforms are fenced at their ends; the
// stairs and lifts stand in the platforms' middle rows, so the edges stay unbroken CELL_PLATFORM
// (a navkit stop only follows contiguous platform cells along the track).
#ifndef NKBUILD_STATION_H
#define NKBUILD_STATION_H
#include "row.h"

typedef struct { int width, tracks, gated; uint32_t seed; } StationLot;
static int stn_platforms;

static int stn_room(Prefab *p, int kind, int unit, int pub) { int r = pf_room(p, kind, unit, 0); p->room[r].pub = pub; return r; }

static void station_build(Prefab *p, const StationLot *L) {
    NbRng rng = { L->seed * 3141592653u + 7 }; NbRng *rg = &rng;
    int W = L->width < 60 ? 60 : L->width > 124 ? 124 : L->width, four = L->tracks >= 4;
    const int mCon = NK_MAT_CONCRETE, mBrick = NK_MAT_BRICK, z0 = 0, z1 = 1;
    int H = four ? 33 : 27;
    pf_clear(p, W, H, 3);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    stn_platforms = 0; nb_gen_reset();
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_STATION + 1;
    // VARIATION: the hall's width and where it stands along the line, how far the platforms run,
    // which side the ticket office is on (mirror), how many street doors, the benches' spacing
    int hw = 15 - nb_pick(rg, 4), at = nb_pick(rg, 3), cx = at == 1 ? hw + 4 : at == 2 ? W - 1 - hw - 4 : W / 2;
    int bx = cx - 2, hxa = cx - hw - 1, hxb = cx + hw + 1;            // the footbridge band bx..bx+3; the hall's outer walls
    int px0 = 4 + nb_pick(rg, hxa - 6 > 1 ? hxa - 6 : 1), px1 = W - 5 - nb_pick(rg, W - 5 - hxb - 2 > 1 ? W - 5 - hxb - 2 : 1);
    int mirror = nb_pick(rg, 2), ndoor = 1 + (nb_vary ? 1 + nb_rnd(rg, 2) : 1) - (nb_vary && nb_rnd(rg, 3) == 0), bstep = 7 + nb_pick(rg, 5);
    if (ndoor < 1) ndoor = 1;
    if (ndoor == 3 && hw < 14) ndoor = 2;   // three doors need the wider hall (between the kiosk and the office)
    NB_GEN("hall %s, %d m wide, platforms %d m, ticket office %s, %d street door%s, benches every %d m",
           at == 0 ? "central" : (at == 1) != (mirror != 0) ? "left" : "right",   /* as built, after the mirror */ 2 * hw + 1, px1 - px0 + 1, mirror ? "left" : "right", ndoor, ndoor > 1 ? "s" : "", bstep);
    // ---- the rows, from the back ----
    int y = 1;
    for (int x = 0; x < W; x++) pf_set(p, x, y, z0, NK_CELL_RAILING, NK_MAT_IRON);   // the back fence
    y = 2;
    typedef struct { int y0, y1, kind; } StnPlat;   // kind: 0 back, 1 island, 2 platform 1
    StnPlat plat[3]; int np = 0, tracks[4], nt = 0;
    plat[np++] = (StnPlat){ y, y + 2, 0 }; y += 3;                              // the back platform
    if (four) { tracks[nt++] = y++; tracks[nt++] = y++; plat[np++] = (StnPlat){ y, y + 3, 1 }; y += 4; }   // island
    tracks[nt++] = y++; tracks[nt++] = y++;
    plat[np++] = (StnPlat){ y, y + 2, 2 }; y += 3;                               // platform 1, against the hall
    int hallWall = y, hallTop = y + 1, hallBot = hallTop + 9, yF = hallBot + 1;
    // tracks: the full width
    for (int t = 0; t < nt; t++) for (int x = 0; x < W; x++) pf_set(p, x, tracks[t], z0, NK_CELL_TRACK, NK_MAT_GRAVEL);
    // platforms: navkit CELL_PLATFORM, fenced at both ends
    int platRoom[3];
    for (int i = 0; i < np; i++) {
        platRoom[i] = stn_room(p, RK_PLATFORM, u, 1);
        for (int yy = plat[i].y0; yy <= plat[i].y1; yy++) {
            for (int x = px0; x <= px1; x++) { pf_set(p, x, yy, z0, NK_CELL_PLATFORM, mCon); pf_at(p, x, yy, z0)->room = platRoom[i]; }
            pf_set(p, px0 - 1, yy, z0, NK_CELL_RAILING, NK_MAT_IRON); pf_set(p, px1 + 1, yy, z0, NK_CELL_RAILING, NK_MAT_IRON);
        }
        stn_platforms++;
    }
    // ---- the footbridge (z1): from the hall's paid side over to the back platform ----
    int bTop = plat[0].y0, bBot = hallTop + 2;
    int bridge = pf_room(p, RK_BRIDGE, u, z1); p->room[bridge].pub = 1;
    for (int yy = bTop; yy <= bBot; yy++) {
        pf_wall(p, bx, yy, z1, mBrick); pf_wall(p, bx + 3, yy, z1, mBrick);
        for (int x = bx + 1; x <= bx + 2; x++) pf_floor(p, x, yy, z1, mCon, bridge);
        if ((yy - bTop) % 3 == 1) { gal_window(p, bx, yy, z1); gal_window(p, bx + 3, yy, z1); }
    }
    gal_hwall(p, bx, bx + 3, bTop - 1, z1, mBrick); gal_hwall(p, bx, bx + 3, bBot + 1, z1, mBrick);
    // a stair (ramp N: enter from the south at z0, arrive one row north at z1) + a lift at every
    // platform but platform 1 (that one opens straight onto the hall), and in the hall
    for (int i = 0; i < np; i++) {
        if (plat[i].kind == 2) continue;
        int ry = plat[i].kind == 1 ? plat[i].y0 + 2 : plat[i].y0 + 1;    // the middle rows, never the edge
        pf_set(p, bx + 1, ry, z0, NK_CELL_RAMP_N, mCon); pf_at(p, bx + 1, ry, z0)->room = platRoom[i];
        { NbCell *c = pf_at(p, bx + 1, ry, z1); c->flags &= ~NB_FLOOR; c->room = 0; }          // the stairwell
        pf_set(p, bx + 2, ry - 1, z0, NK_CELL_ELEVATOR, NK_MAT_IRON); pf_at(p, bx + 2, ry - 1, z0)->room = platRoom[i];
        pf_set(p, bx + 2, ry - 1, z1, NK_CELL_ELEVATOR, NK_MAT_IRON); pf_at(p, bx + 2, ry - 1, z1)->room = bridge;
        if (plat[i].kind == 0) pf_thing(p, NB_FURN, NKP_FURN_DEPARTURES, bx + 2, plat[i].y0 + 1, z0);
    }
    // ---- the station hall ----
    int hx0 = cx - hw < 2 ? 2 : cx - hw, hx1 = cx + hw > W - 3 ? W - 3 : cx + hw;
    gal_hwall(p, hx0 - 1, hx1 + 1, hallWall, z0, mBrick); gal_hwall(p, hx0 - 1, hx1 + 1, yF, z0, mBrick);
    gal_vwall(p, hx0 - 1, hallWall, yF, z0, mBrick); gal_vwall(p, hx1 + 1, hallWall, yF, z0, mBrick);
    // platform 1 is wider than the hall: fence the rest of its back edge, or the pavement beside the
    // hall would be a way onto the platform that skips the hall (and its barriers)
    for (int x = px0 - 1; x <= px1 + 1; x++) if (x < hx0 - 1 || x > hx1 + 1) pf_set(p, x, hallWall, z0, NK_CELL_RAILING, NK_MAT_IRON);
    int hall = stn_room(p, RK_CONCOURSE, u, 1);
    for (int yy = hallTop; yy <= hallBot; yy++) for (int x = hx0; x <= hx1; x++) pf_floor(p, x, yy, z0, mCon, hall);
    for (int x = hx0 + 3; x <= hx1 - 3; x += 6) if (x < bx - 1 || x > bx + 4) gal_door(p, x, hallWall, z0);   // onto platform 1
    gal_door(p, bx - 2, hallWall, z0);
    // the hall stair + lift up to the footbridge (paid side)
    pf_set(p, bx + 1, hallTop + 3, z0, NK_CELL_RAMP_N, mCon); pf_at(p, bx + 1, hallTop + 3, z0)->room = hall;
    { NbCell *c = pf_at(p, bx + 1, hallTop + 3, z1); c->flags &= ~NB_FLOOR; c->room = 0; }
    pf_set(p, bx + 2, hallTop + 2, z0, NK_CELL_ELEVATOR, NK_MAT_IRON); pf_at(p, bx + 2, hallTop + 2, z0)->room = hall;
    pf_set(p, bx + 2, hallTop + 2, z1, NK_CELL_ELEVATOR, NK_MAT_IRON); pf_at(p, bx + 2, hallTop + 2, z1)->room = bridge;
    // the barrier line (hallTop + 4): turnstiles behind railings when gated
    int barY = hallTop + 4;
    int ox0 = hx1 - 7, kx1 = hx0 + 6;
    // the office and the kiosk get their own wall on the barrier line, gated or not
    for (int x = hx0; x <= kx1 + 1; x++) pf_wall(p, x, barY, z0, mBrick);
    for (int x = ox0 - 1; x <= hx1; x++) pf_wall(p, x, barY, z0, mBrick);
    if (L->gated) {
        for (int x = kx1 + 2; x <= ox0 - 2; x++) pf_set(p, x, barY, z0, NK_CELL_RAILING, NK_MAT_IRON);
        for (int x = cx - 3; x <= cx + 3; x += 2) { pf_set(p, x, barY, z0, NKP_CELL_TURNSTILE, NK_MAT_IRON); pf_at(p, x, barY, z0)->room = hall; }
    }
    // unpaid side: the ticket office on the right (staff only; its windows face the hall), the kiosk and
    // the toilets on the left, ticket machines, lockers, the entrance
    int office = stn_room(p, RK_TICKETS, u, 0), kiosk = stn_room(p, RK_SHOP, u, 1), wc = stn_room(p, RK_WC, u, 1);
    int ky0 = barY + 1;
    gal_vwall(p, ox0 - 1, ky0, hallBot, z0, mBrick);
    for (int yy = ky0; yy <= hallBot; yy++) for (int x = ox0; x <= hx1; x++) pf_at(p, x, yy, z0)->room = office;
    for (int k = 0; k < 2; k++) {   // two ticket windows: a desk in the wall, the till in front of it
        int wy = ky0 + 1 + k * 2;
        pf_floor(p, ox0 - 1, wy, z0, mCon, office); pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, ox0 - 1, wy, z0);
        pf_set(p, ox0 - 1, wy, z0, NK_CELL_WINDOW, NK_MAT_GLASS);   // the loket: glass with the counter under it
        pf_thing(p, NB_FURN, NK_FURN_TILL, ox0 - 2, wy, z0);
    }
    pf_door(p, ox0 - 1, hallBot, z0, u, 0);                                   // the office door: staff
    row_table(p, rg, office, z0, ox0, ky0, hx1, hallBot, 2);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, hx1, ky0, z0); pf_thing(p, NB_FURN, NK_FURN_SINK, hx1, ky0 + 1, z0);
    // the kiosk (2 rows) over the public toilets (2 rows), both opening onto the hall
    gal_vwall(p, kx1 + 1, ky0, hallBot, z0, mBrick); gal_hwall(p, hx0, kx1, ky0 + 2, z0, mBrick);
    for (int yy = ky0; yy <= ky0 + 1; yy++) for (int x = hx0; x <= kx1; x++) pf_at(p, x, yy, z0)->room = kiosk;
    for (int yy = ky0 + 3; yy <= hallBot; yy++) for (int x = hx0; x <= kx1; x++) pf_at(p, x, yy, z0)->room = wc;
    gal_door(p, kx1 + 1, ky0, z0); gal_door(p, kx1 + 1, hallBot, z0);
    pf_thing(p, NB_FURN, NK_FURN_TILL, kx1 - 1, ky0 + 1, z0); pf_thing(p, NB_WS, NK_WS_COUNTER, kx1 - 1, ky0, z0);
    pf_thing(p, NB_FURN, NK_FURN_SHELF, hx0, ky0, z0); pf_thing(p, NB_FURN, NK_FURN_SHELF, hx0 + 1, ky0, z0);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ hx0, ky0, z0, 2, 1 };
    pf_thing(p, NB_FURN, NK_FURN_TOILET, hx0, hallBot, z0); pf_thing(p, NB_FURN, NK_FURN_TOILET, hx0 + 2, hallBot, z0);
    pf_thing(p, NB_FURN, NK_FURN_SINK, kx1, ky0 + 3, z0);
    for (int k = 0; k < 3; k++) pf_thing(p, NB_FURN, NKP_FURN_TICKET_MACHINE, kx1 + 3 + k * 2, hallBot, z0);
    for (int k = 0; k < 4; k++) pf_thing(p, NB_FURN, NKP_FURN_LOCKER, hx1 - 1 - k, hallTop + 1, z0);   // luggage lockers, paid side
    // the entrance: one to three doors, open 05:00-01:00, panic bars
    static const int DOFF[3][3] = { { 0 }, { -3, 3 }, { -4, 0, 4 } };
    for (int k = 0; k < ndoor; k++) {
        int dx = cx + DOFF[ndoor - 1][k];
        pf_door(p, dx, yF, z0, u, 1); pf_at(p, dx, yF, z0)->flags |= NB_ESCAPE;
        if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ dx, yF, z0, 5, 1 };
    }
    for (int x = hx0 + 1; x <= hx1 - 1; x += 3) if (pf_at(p, x, yF, z0)->cell == NK_CELL_WALL) gal_window(p, x, yF, z0);
    // benches + bins: the hall's paid side and every platform (on the platform's back rows, off the edge)
    for (int k = 0; k < 3; k++) pf_thing(p, NB_FURN, NKP_FURN_BENCH, hx0 + 2 + k * 3, hallTop + 1, z0);
    pf_thing(p, NB_FURN, NKP_FURN_BIN, hx0 + 11, hallTop + 1, z0); pf_thing(p, NB_FURN, NKP_FURN_BIN, cx + 1, hallBot - 1, z0);
    pf_thing(p, NB_FURN, NKP_FURN_DEPARTURES, cx + 5, hallTop + 1, z0);
    for (int i = 0; i < np; i++) {
        int by = plat[i].kind == 2 ? plat[i].y1 : plat[i].kind == 1 ? plat[i].y0 + 1 : plat[i].y0;   // the row away from the tracks
        if (plat[i].kind == 1) by = plat[i].y0 + 2;
        for (int x = px0 + 4; x <= px1 - 4; x += bstep) {
            if (x >= bx - 1 && x <= bx + 4) continue;
            pf_thing(p, NB_FURN, NKP_FURN_BENCH, x, by, z0);
            pf_thing(p, NB_FURN, NKP_FURN_BIN, x + 2, by, z0);
        }
    }
    // bike parking along the street (a Dutch station's real front)
    for (int yy = yF + 2; yy <= yF + 3 && yy < H - 1; yy++) for (int x = 2; x < W - 2; x += 2)
        { int clear = 1; for (int k = 0; k < ndoor; k++) if (abs(x - (cx + DOFF[ndoor - 1][k])) <= 1) clear = 0;
          if (clear) pf_thing(p, NB_FURN, NKP_FURN_BIKE_RACK, x, yy, z0); }
    // the hall's roof
    for (int yy = hallWall; yy <= yF; yy++) for (int x = hx0 - 1; x <= hx1 + 1; x++) {
        NbCell *c = pf_at(p, x, yy, z1); if (c->room == bridge || c->cell != NK_CELL_AIR) continue;
        if (yy == hallTop + 3 && x == bx + 1) continue;
        c->flags |= NB_FLOOR; c->floorMat = mCon; }
    p->entX = cx + DOFF[ndoor - 1][0]; p->entY = yF + 1;
    if (mirror) gal_mirror_x(p);
    pf_roof_indoor(p, NK_MAT_GLASS);   // the footbridge is covered
    pf_finish(p);
}
#endif
