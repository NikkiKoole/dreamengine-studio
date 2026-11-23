// nkbuild/nightlife.h — the city at night: a BAR (a Dutch kroeg with flats above, or a CLUB) and a
// COFFEESHOP (the tolerated front door, the illegal back door). NOT shelf.
// Checks: norms.h nb_bar and nb_coffeeshop, access.h (sell, seats, toilets, deliveries, the staff),
// caps.h (the neighbours upstairs).
//
// Both are a shop house on the street, the alley behind. Back to front:
//   the alley | the BACK BAND (the stockroom with the back door, the guest toilets, the bar's smoking room
//   or the coffeeshop's office) | the main room (the BAR ROOM, a club's DANCE FLOOR, the coffeeshop's
//   LOUNGE) with the counter along one wall | the VESTIBULE: two doors in series (a sound lock) and the
//   doorman's desk (a door policy; at the coffeeshop the ID check: no one under 18) | the street.
// A bar and a coffeeshop have NEIGHBOURS: two flats above, one a storey, reached by their own street door
// and stair in the front corner (the overlast is theirs). A club is a wide hall with no one above: a
// cloakroom off the vestibule, a DJ booth, a fire exit down a corridor to the alley.
#ifndef NKBUILD_NIGHTLIFE_H
#define NKBUILD_NIGHTLIFE_H
#include <stdio.h>
#include "row.h"

typedef struct { int width, club; uint32_t seed; } BarLot;
typedef struct { int width; uint32_t seed; } CoffeeLot;
enum { NL_YB = 2, NL_K0 = 3, NL_K1 = 7, NL_W1 = 8, NL_R0 = 9, NL_R1 = 17, NL_W2 = 18, NL_V0 = 19, NL_V1 = 20, NL_YF = 21, NL_H = 26 };
static int nl_a, nl_b, nl_sb, nl_x1, nl_club, nl_grams, nl_backX;   // (for tests)

static int nl_room(Prefab *p, int kind, int u, int z, int pub) { int r = pf_room(p, kind, u, z); p->room[r].pub = pub; return r; }
static void nl_door(Prefab *p, int x, int y, int lock, int flags) { pf_door(p, x, y, 0, lock, 0); pf_at(p, x, y, 0)->flags |= flags; }
static void nl_fill(Prefab *p, int r, int a, int y0, int b, int y1, int z, int mat) { for (int y = y0; y <= y1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, z, mat, r); }

// the neighbours: a stair hall in the front corner (x sb..b, rows 15..20) with its own street door, and a
// flat on each of the two storeys above (kitchen, bath, bedroom at the back; the living room at the front)
static void nl_flats_above(Prefab *p, NbRng *rg, int a, int b, int sb, int mB) {
    const int mW = NK_MAT_PINE, mC = NKP_MAT_CONCRETE, g = 1;
    gal_vwall(p, sb - 1, 14, NL_YF, 0, mB); gal_hwall(p, sb - 1, b, 14, 0, mB);
    int h0 = nl_room(p, RK_STAIR, 0, 0, 0); p->room[h0].grp = g; nl_fill(p, h0, sb, 15, b, 20, 0, mC);
    pf_stair(p, sb, 15, 0, 0, 2, h0);
    pf_door(p, b, NL_YF, 0, NB_BLDKEY + g, 0); gal_window(p, sb, NL_YF, 0);
    for (int z = 1; z <= 2; z++) {
        int u = ++p->nunit; p->unitPeople[u] = 2; p->unitGroup[u] = g;
        gal_hwall(p, a - 1, b + 1, NL_YB, z, mB); gal_hwall(p, a - 1, b + 1, NL_YF, z, mB); gal_vwall(p, a - 1, NL_YB, NL_YF, z, mB); gal_vwall(p, b + 1, NL_YB, NL_YF, z, mB);
        gal_hwall(p, a, b, NL_W1, z, mB); gal_vwall(p, sb - 1, 14, NL_YF, z, mB); gal_hwall(p, sb - 1, b, 14, z, mB);
        int hz = nl_room(p, RK_STAIR, 0, z, 0); p->room[hz].grp = g; nl_fill(p, hz, sb, 15, b, 20, z, mC); pf_stair(p, sb, 15, 0, z, 2, hz);
        int kit = nl_room(p, RK_KITCHEN, u, z, 0), bath = nl_room(p, RK_BATH, u, z, 0), bed = nl_room(p, RK_BEDROOM, u, z, 0), liv = nl_room(p, RK_LIVING, u, z, 0);
        int k1 = a + 4, b0 = a + 6, b1 = a + 8, d0 = a + 10;
        nl_fill(p, kit, a, NL_K0, k1, NL_K1, z, mW); nl_fill(p, bath, b0, NL_K0, b1, NL_K1, z, mC); nl_fill(p, bed, d0, NL_K0, b, NL_K1, z, mW);
        gal_vwall(p, k1 + 1, NL_K0, NL_K1, z, mB); gal_vwall(p, b1 + 1, NL_K0, NL_K1, z, mB);
        nl_fill(p, liv, a, NL_R0, b, 13, z, mW); nl_fill(p, liv, a, 14, sb - 2, 20, z, mW);
        pf_door(p, a + 2, NL_W1, z, 0, 0); pf_door(p, b0 + 1, NL_W1, z, 0, 0); pf_door(p, d0 + 1, NL_W1, z, 0, 0);
        pf_door(p, sb - 1, 19, z, u, 0);                                        // the flat's front door off the landing
        gal_windows(p, a, k1, NL_YB, z, 1); gal_windows(p, d0, b, NL_YB, z, 1); gal_windows(p, a, sb - 2, NL_YF, z, 2);
        row_kitchen(p, rg, kit, z, a, NL_K0, k1, NL_K1); row_bath(p, rg, bath, z, b0, NL_K0, b1, NL_K1);
        row_bedroom(p, rg, bed, z, d0, NL_K0, b, NL_K1, 1, 0, 0); row_living(p, rg, liv, z, a, NL_R0, sb - 2, 20, 2);
    }
}

// ================= the BAR =================
static void bar_build(Prefab *p, const BarLot *L) {
    NbRng rng = { L->seed * 2654435761u + 131 }; NbRng *rg = &rng;
    int club = L->club != 0;
    int w = club ? (L->width < 22 ? 22 : L->width > 28 ? 28 : L->width) : (L->width < 16 ? 16 : L->width > 18 ? 18 : L->width);
    const int mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mW = NK_MAT_OAK;
    nb_gen_reset();
    // VARIATION: mirrored (the bar counter on either side), the street door's place, the club's DJ at the front or the side
    int mirror = nb_pick(rg, 2), dpos = nb_pick(rg, 2), djSide = club && nb_pick(rg, 2);
    int x0 = 1, a = x0 + 1, b = a + w - 1, x1 = b + 1, W = x1 + 2, sb = club ? b + 3 : b - 2;
    pf_clear(p, W, NL_H, club ? 2 : 4);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    nl_a = a; nl_b = b; nl_sb = sb; nl_x1 = x1; nl_club = club;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_BAR + 1;
    gal_hwall(p, x0, x1, NL_YB, 0, mB); gal_hwall(p, x0, x1, NL_YF, 0, mB); gal_vwall(p, x0, NL_YB, NL_YF, 0, mB); gal_vwall(p, x1, NL_YB, NL_YF, 0, mB);
    gal_hwall(p, x0, x1, NL_W1, 0, mB);
    int fr = club ? b : sb - 2;   // the guests' front edge (the neighbours' stair hall beside it)
    // ---- the back band: stock | fire-exit corridor | toilets | smoking room ----
    int st = nl_room(p, RK_STOCK, u, 0, 0), fe = nl_room(p, RK_HALL, u, 0, 0), tl = nl_room(p, RK_TOILETS, u, 0, 1), sm = nl_room(p, RK_SMOKING, u, 0, 1);
    // the toilets: one per 100 guests, at least two (guests: 1 a m2 of bar room, 1.5 a m2 of dance floor; nb_bar)
    int area = w * 5 + (club ? w : w - 3) * 4, cap = club ? area * 3 / 2 : area, nwc = (cap + 99) / 100 < 2 ? 2 : (cap + 99) / 100;
    int t0 = a + 7, t1 = t0 + 3 * nwc - 2, s0 = t1 + 2;
    nl_fill(p, st, a, NL_K0, a + 2, NL_K1, 0, mC); nl_fill(p, fe, a + 4, NL_K0, a + 5, NL_K1, 0, mC);
    nl_fill(p, tl, t0, 6, t1, NL_K1, 0, mC); nl_fill(p, sm, s0, NL_K0, b, NL_K1, 0, mW);
    gal_vwall(p, a + 3, NL_K0, NL_K1, 0, mB); gal_vwall(p, a + 6, NL_K0, NL_K1, 0, mB); gal_vwall(p, t1 + 1, NL_K0, NL_K1, 0, mB);
    gal_hwall(p, t0, t1, 5, 0, mB);
    for (int k = 0; k < nwc; k++) { int c0 = t0 + 3 * k, wc = nl_room(p, RK_WC, u, 0, 1);
        nl_fill(p, wc, c0, NL_K0, c0 + 1, 4, 0, mC); if (k < nwc - 1) gal_vwall(p, c0 + 2, NL_K0, 4, 0, mB);
        pf_door(p, c0, 5, 0, 0, 0); pf_thing(p, NB_FURN, NK_FURN_TOILET, c0 + 1, NL_K0, 0); }
    for (int k = 0; k < (nwc + 1) / 2; k++) pf_thing(p, NB_FURN, NKP_FURN_SINK, t0 + 3 * k + 1, NL_K1, 0);
    pf_door(p, a + 2, NL_YB, 0, u, 0);                                        // the back door: the kegs come in here
    nl_door(p, a + 5, NL_YB, u, NB_ESCAPE);                                   // the fire exit to the alley
    pf_door(p, a, NL_W1, 0, u, 0);                                            // stock -> behind the bar
    nl_door(p, a + 4, NL_W1, u, NB_ESCAPE);                                   // the bar room -> the fire exit (alarmed)
    // the staff's corner of the stock: a wc, a tap, a table to sit at
    { int sw = nl_room(p, RK_WC, u, 0, 0); pf_at(p, a, NL_K0, 0)->room = sw; pf_at(p, a, NL_K0 + 1, 0)->room = sw;
      pf_wall(p, a + 1, NL_K0, 0, mB); pf_wall(p, a + 1, NL_K0 + 1, 0, mB); pf_wall(p, a + 1, NL_K0 + 2, 0, mB); pf_door(p, a, NL_K0 + 2, 0, 0, 0);
      pf_thing(p, NB_FURN, NK_FURN_TOILET, a, NL_K0, 0); pf_thing(p, NB_FURN, NK_FURN_TAP, a, NL_K0 + 3, 0);
      pf_thing(p, NB_FURN, NK_FURN_TABLE, a + 1, NL_K1, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 2, NL_K1, 0); }
    pf_door(p, (t0 + t1) / 2, NL_W1, 0, 0, 0);                                // the toilets
    pf_door(p, s0 + 1, NL_W1, 0, 0, 0);                                       // the smoking room: a self-closing door
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ a + 2, NL_K0, 0, 1, 3 };   // the kegs
    row_table(p, rg, sm, 0, s0, NL_K0, b, NL_K1, 3); pf_thing(p, NB_FURN, NKP_FURN_BENCH, b, NL_K0, 0);
    // ---- the main room: the bar along the stock side, stools, tables (a club: the dance floor, the DJ) ----
    int mr = nl_room(p, club ? RK_DANCE : RK_BAR, u, 0, 1);
    nl_fill(p, mr, a, NL_R0, b, 13, 0, mW); nl_fill(p, mr, a, 14, fr, NL_R1, 0, mW);
    for (int y = NL_R0; y <= NL_R0 + 4; y++) pf_thing(p, NB_FURN, NKP_FURN_BAR_COUNTER, a + 1, y, 0);   // the bar counter
    pf_thing(p, NB_FURN, NKP_FURN_CHECKOUT, a + 1, NL_R0 + 5, 0);                                        // its end: where you order and pay
    pf_thing(p, NB_FURN, NKP_FURN_BEER_TAP, a, NL_R0 + 1, 0); pf_thing(p, NB_FURN, NKP_FURN_BEER_TAP, a, NL_R0 + 3, 0); pf_thing(p, NB_FURN, NK_FURN_TAP, a, NL_R0 + 4, 0);
    pf_door(p, a, NL_R0 + 6, 0, u, 0); pf_wall(p, a + 1, NL_R0 + 6, 0, mB);   // the flap at the counter's end: staff only
    for (int y = NL_R0; y <= NL_R0 + 3; y++) pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 2, y, 0);            // bar stools (the end kept clear: the queue)
    if (club) {
        int dx = djSide ? b : (a + b) / 2 + 2, dy = djSide ? 12 : NL_R1;
        pf_thing(p, NB_FURN, NKP_FURN_DJ_BOOTH, dx, dy, 0);
        for (int k = 0; k < 3; k++) row_table(p, rg, mr, 0, a + 4, NL_R0, a + 9, 12, 4);   // a few tables by the bar; the rest is dance floor
    } else for (int k = 0; k < 4; k++) row_table(p, rg, mr, 0, a + 4, NL_R0, fr, NL_R1, 4);
    // ---- the vestibule: the sound lock and the doorman; a club's cloakroom beside it ----
    gal_hwall(p, a, fr, NL_W2, 0, mB);
    int vb = club ? a + 6 : fr, ve = nl_room(p, RK_LOBBY, u, 0, 1);
    nl_fill(p, ve, a, NL_V0, vb, NL_V1, 0, mC);
    int din = a + 2, dout = dpos ? vb - 1 : a + 4;
    pf_door(p, din, NL_W2, 0, u, 1); pf_door(p, dout, NL_YF, 0, u, 1);
    int open = club ? 22 : 16, shut = club ? 5 : 2;
    if (p->nhours + 2 <= 64) { p->hours[p->nhours++] = (NbHours){ (int8_t)din, NL_W2, 0, (int8_t)open, (int8_t)shut }; p->hours[p->nhours++] = (NbHours){ (int8_t)dout, NL_YF, 0, (int8_t)open, (int8_t)shut }; }
    pf_at(p, dout, NL_YF, 0)->flags |= NB_ESCAPE; pf_at(p, din, NL_W2, 0)->flags |= NB_ESCAPE;
    pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, a, NL_V0, 0);                   // the doorman
    if (club) {
        int ck = nl_room(p, RK_CLOAK, u, 0, 1);
        gal_vwall(p, vb + 1, NL_V0, NL_V1, 0, mB); nl_fill(p, ck, vb + 2, NL_V0, b, NL_V1, 0, mC);
        pf_door(p, vb + 1, NL_V1, 0, 0, 0);
        for (int x = vb + 4; x <= b; x++) pf_thing(p, NB_FURN, NKP_FURN_CLOTHES_RACK, x, NL_V0, 0);
        pf_thing(p, NB_FURN, NKP_FURN_CHECKOUT, vb + 3, NL_V0, 0);
        nl_door(p, b - 1, NL_YF, u, NB_ESCAPE);                               // a second way out, through the cloakroom
    }
    for (int x = a; x <= vb; x++) if (x != dout && abs(x - dout) > 1) gal_window(p, x, NL_YF, 0);
    for (int x = a + 4; x <= fr; x++) if (x != din && (x - a) % 3 == 0) gal_window(p, x, NL_W2, 0);   // (glass between the vestibule and the room)
    // ---- above: the neighbours (a club: the roof) ----
    if (!club) nl_flats_above(p, rg, a, b, sb, mB);
    int top = club ? 1 : 3;
    for (int y = NL_YB; y <= NL_YF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, top); c->flags |= NB_FLOOR; c->floorMat = mC; }
    p->entX = dout; p->entY = NL_YF + 1;
    NB_GEN("%s, %d m wide; the bar %s, the door %s%s", club ? "a club" : "a bar with two flats above", w, mirror ? "right" : "left", dpos ? "to the side" : "near the bar",
           club ? (djSide ? ", the DJ on the side wall" : ", the DJ at the front") : "");
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}

// ================= the COFFEESHOP =================
// The tolerated front door: open 10-23, no one under 18 (the ID check in the vestibule), no alcohol, never
// more than 500 g in the house (each SAFE in the stockroom holds 100 g), smoked inside in the lounge (no
// queue or smoke in the street: no overlast). The back door: the stock comes in from the alley, where the
// law doesn't look (the AHOJ-G criteria tolerate selling, not buying in).
static void coffee_build(Prefab *p, const CoffeeLot *L) {
    NbRng rng = { L->seed * 2246822519u + 151 }; NbRng *rg = &rng;
    int w = L->width < 14 ? 14 : L->width > 16 ? 16 : L->width;
    const int mB = NK_MAT_BRICK, mC = NKP_MAT_CONCRETE, mW = NK_MAT_PINE;
    nb_gen_reset();
    // VARIATION: mirrored, the street door's place, how much is in the safe (300-500 g), the hours (10-23 or 12-01)
    int mirror = nb_pick(rg, 2), dpos = nb_pick(rg, 2), safes = 3 + nb_rnd(rg, 3), late = nb_pick(rg, 2);
    int x0 = 1, a = x0 + 1, b = a + w - 1, x1 = b + 1, W = x1 + 2, sb = b - 2, fr = sb - 2;
    pf_clear(p, W, NL_H, 4);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    nl_a = a; nl_b = b; nl_sb = sb; nl_x1 = x1; nl_club = 0; nl_grams = 100 * safes; nl_backX = a + 1;
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_COFFEESHOP + 1;
    gal_hwall(p, x0, x1, NL_YB, 0, mB); gal_hwall(p, x0, x1, NL_YF, 0, mB); gal_vwall(p, x0, NL_YB, NL_YF, 0, mB); gal_vwall(p, x1, NL_YB, NL_YF, 0, mB);
    gal_hwall(p, x0, x1, NL_W1, 0, mB);
    // ---- the back band: stock (the safe, the back door) | wc | wc ----
    int st = nl_room(p, RK_STOCK, u, 0, 0), w1 = nl_room(p, RK_WC, u, 0, 1), w2 = nl_room(p, RK_WC, u, 0, 1);
    nl_fill(p, st, a, NL_K0, a + 5, NL_K1, 0, mC); nl_fill(p, w1, a + 7, NL_K0, a + 9, NL_K1, 0, mC); nl_fill(p, w2, a + 11, NL_K0, b, NL_K1, 0, mC);
    gal_vwall(p, a + 6, NL_K0, NL_K1, 0, mB); gal_vwall(p, a + 10, NL_K0, NL_K1, 0, mB);
    nl_door(p, a + 1, NL_YB, u, NB_ESCAPE);                                   // THE BACK DOOR (a panic bar)
    pf_door(p, a, NL_W1, 0, u, 0);                                            // stock -> behind the counter
    pf_door(p, a + 8, NL_W1, 0, 0, 0); pf_door(p, a + 12, NL_W1, 0, 0, 0);
    static const int sx[] = { 2, 3, 2, 3, 5 }, sy[] = { 6, 6, 7, 7, 6 };
    for (int k = 0; k < safes; k++) pf_thing(p, NB_FURN, NKP_FURN_SAFE, a + sx[k], sy[k], 0);
    // the staff's corner: a wc, a tap, the table where the books are kept
    { int sw = nl_room(p, RK_WC, u, 0, 0); for (int y = NL_K0; y <= NL_K0 + 1; y++) for (int x = a + 4; x <= a + 5; x++) pf_at(p, x, y, 0)->room = sw;
      pf_wall(p, a + 3, NL_K0, 0, mB); pf_wall(p, a + 3, NL_K0 + 1, 0, mB); gal_hwall(p, a + 3, a + 5, NL_K0 + 2, 0, mB); pf_door(p, a + 4, NL_K0 + 2, 0, 0, 0);
      pf_thing(p, NB_FURN, NK_FURN_TOILET, a + 5, NL_K0, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, a + 4, NL_K0, 0);
      pf_thing(p, NB_FURN, NK_FURN_TABLE, a + 2, NL_K0, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, a + 2, NL_K0 + 1, 0); pf_thing(p, NB_FURN, NK_FURN_TAP, a, NL_K0, 0); }
    pf_thing(p, NB_FURN, NK_FURN_TOILET, a + 9, NL_K0, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, a + 7, NL_K1, 0);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, b, NL_K0, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, a + 11, NL_K1, 0);
    // ---- the lounge: the counter (the menu, the scales) along the stock side, tables, soft drinks ----
    int lo = nl_room(p, RK_LOUNGE, u, 0, 1);
    nl_fill(p, lo, a, NL_R0, b, 13, 0, mW); nl_fill(p, lo, a, 14, fr, NL_R1, 0, mW);
    for (int y = NL_R0; y <= NL_R0 + 4; y++) pf_thing(p, NB_FURN, NKP_FURN_BAR_COUNTER, a + 1, y, 0);
    pf_thing(p, NB_FURN, NKP_FURN_CHECKOUT, a + 1, NL_R0 + 5, 0);              // the menu and the scales: where you buy
    pf_door(p, a, NL_R0 + 6, 0, u, 0); pf_wall(p, a + 1, NL_R0 + 6, 0, mB);  // the flap
    pf_thing(p, NB_FURN, NKP_FURN_FRIDGE, b, NL_R0, 0);                         // soft drinks, no alcohol
    for (int k = 0; k < 3; k++) row_table(p, rg, lo, 0, a + 3, NL_R0, fr, NL_R1, 4);
    // ---- the vestibule: the ID check ----
    gal_hwall(p, a, fr, NL_W2, 0, mB);
    int ve = nl_room(p, RK_LOBBY, u, 0, 1); nl_fill(p, ve, a, NL_V0, fr, NL_V1, 0, mC);
    int din = a + 2, dout = dpos ? fr - 1 : a + 4, open = late ? 12 : 10, shut = late ? 1 : 23;
    pf_door(p, din, NL_W2, 0, u, 1); pf_door(p, dout, NL_YF, 0, u, 1);
    pf_at(p, dout, NL_YF, 0)->flags |= NB_ESCAPE; pf_at(p, din, NL_W2, 0)->flags |= NB_ESCAPE;
    if (p->nhours + 2 <= 64) { p->hours[p->nhours++] = (NbHours){ (int8_t)din, NL_W2, 0, (int8_t)open, (int8_t)shut }; p->hours[p->nhours++] = (NbHours){ (int8_t)dout, NL_YF, 0, (int8_t)open, (int8_t)shut }; }
    pf_thing(p, NB_FURN, NKP_FURN_INTAKE_DESK, a, NL_V0, 0);                   // the doorman checks your ID (he stands)
    for (int x = a; x <= fr; x++) if (abs(x - dout) > 1) gal_window(p, x, NL_YF, 0);   // (frosted: nothing on show)
    nl_door(p, a + 5, NL_W1, u, NB_ESCAPE);                                   // a fire door through the stock to the back
    nl_flats_above(p, rg, a, b, sb, mB);
    for (int y = NL_YB; y <= NL_YF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 3); c->flags |= NB_FLOOR; c->floorMat = mC; }
    p->entX = dout; p->entY = NL_YF + 1;
    NB_GEN("%d m wide; %d g in the safe; open %d-%d; the counter %s, the door %s", w, 100 * safes, open, shut, mirror ? "right" : "left", dpos ? "to the side" : "by the counter");
    if (mirror) gal_mirror_x(p);
    pf_finish(p);
}
#endif
