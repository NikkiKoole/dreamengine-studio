// nkbuild/row.h — a STREET ROW: narrow lots side by side, row houses and shops with a flat above.
// NOT shelf (nk-build bench only). Reuses galerij.h's walls/doors/furniture placement.
//
// The Dutch street of 1999 (city-1999's first hand-built block): a row of 6-7 m wide lots sharing
// party walls, a back garden behind a wooden fence with a gate onto an alley (the achterpad, where
// bins and deliveries go), the pavement in front. Each lot is a ROW HOUSE (2 storeys) or a SHOP with
// a flat above (3 storeys: shop + stockroom, then living + kitchen, then bedrooms).
//
// Section of one lot, back (alley, low y) to front (street, high y), local rows ly in the house:
//
//   alley x2 | fence + gate | garden x4 | back wall | BACK BAND ly 0-4 | wall 5 | MIDDLE 6 | wall 7 |
//   FRONT BAND ly 8-10 | front wall | stoep | street x2
//
// A side column e (left or right, alternating lot to lot) carries the hall and the STAIR: a steep
// straight Dutch stair is one navkit ramp per storey, each one row further back (z0 at ly 8, z1 at
// ly 7), with the open well above each ramp left without a floor.
//
// Access (nav.h): the front door, back door and gate take the household's key; a shop door is
// public in opening hours; the door from the flat's hall into the shop and from the shop into the
// stockroom are the shopkeeper's (a customer must not wander into the stockroom).
#ifndef NKBUILD_ROW_H
#define NKBUILD_ROW_H
#include "galerij.h"

typedef struct {
    int lots;            // 2..11
    int mix;             // 0 = all houses, 1 = corner shops + houses, 2 = shopping street
    uint32_t seed;
    int force;           // SHOP_* + 1: lot 0 is that shop, the rest houses (the cafe on its own); 0 = by mix
    int corner;          // 1 = a CORNER block: a second row turns up the east street (row_corner_build)
} RowLot;
// the shops a street-row lot can be (a supermarket has its own building)
static const int ROW_SHOPS[] = { SHOP_GROCER, SHOP_BAKER, SHOP_GREENGROCER, SHOP_SNACKBAR, SHOP_CAFE };
#define ROW_NSHOPS 5

enum { LOT_HOUSE, LOT_SHOP };
typedef struct { int kind, shop, x0, x1, e, unit, household, kids, people, tall; } RowLotInfo;
static RowLotInfo row_lots[16]; static int row_nlots, row_yF;   // row_yF: the front wall's row of the last row built

// one lot's walls on one level (party walls are shared with the neighbours: both sides draw them)
static void row_shell(Prefab *p, RowLotInfo *L, int z, int yB, int yF) {
    gal_vwall(p, L->x0 - 1, yB, yF, z, NK_MAT_BRICK);
    gal_vwall(p, L->x1 + 1, yB, yF, z, NK_MAT_BRICK);
    gal_hwall(p, L->x0 - 1, L->x1 + 1, yB, z, NK_MAT_BRICK);
    gal_hwall(p, L->x0 - 1, L->x1 + 1, yF, z, NK_MAT_BRICK);
}

// furnish a room rect with a list (shared by houses and flats)
#define RPUT(R, X0, Y0, X1, Y1, K, T, RULE) gal_place(p, rng, R, z, X0, Y0, X1, Y1, K, T, RULE, 0, 0)
static void row_table(Prefab *p, NbRng *rng, int r, int z, int a, int y0, int b, int y1, int people) {
    int seats = people < 4 ? people : 4, mark = p->nthing, miss = gal_misfit, seated = 0;
    for (int attempt = 0; attempt < 16 && seated < seats; attempt++) {
        p->nthing = mark; seated = 0;
        int t = RPUT(r, a, y0, b, y1, NB_FURN, NK_FURN_TABLE, attempt < 8 ? PL_OPEN : PL_ANY);
        if (t < 0) continue;
        for (int c = 0; c < seats; c++)
            seated += gal_place(p, rng, r, z, a, y0, b, y1, NB_FURN, NK_FURN_CHAIR, PL_NEXT, p->thing[t].x, p->thing[t].y) >= 0;
    }
    // the random tries can miss in a tight room: then every spot in turn (a table where all fit, if one exists)
    for (int ty = y0; ty <= y1 && seated < seats; ty++) for (int tx = a; tx <= b && seated < seats; tx++) {
        p->nthing = mark; seated = 0;
        if (!gal_free(p, tx, ty, z, r) || pf_thing(p, NB_FURN, NK_FURN_TABLE, tx, ty, z) < 0) continue;
        if (!gal_room_ok(p, r, z, a, y0, b, y1)) continue;
        int t = p->nthing - 1;
        for (int c = 0; c < seats; c++)
            seated += gal_place(p, rng, r, z, a, y0, b, y1, NB_FURN, NK_FURN_CHAIR, PL_NEXT, p->thing[t].x, p->thing[t].y) >= 0;
    }
    if (seated == seats) gal_misfit = miss;
}
static void row_kitchen(Prefab *p, NbRng *rng, int r, int z, int a, int y0, int b, int y1) {
    RPUT(r, a, y0, b, y1, NB_WS, NK_WS_STOVE, PL_WALL); RPUT(r, a, y0, b, y1, NB_WS, NK_WS_COUNTER, PL_WALL);
    RPUT(r, a, y0, b, y1, NB_FURN, NK_FURN_TAP, PL_WALL); RPUT(r, a, y0, b, y1, NB_FURN, NKP_FURN_FRIDGE, PL_WALL);
}
static void row_bath(Prefab *p, NbRng *rng, int r, int z, int a, int y0, int b, int y1) {
    RPUT(r, a, y0, b, y1, NB_FURN, NKP_FURN_BATH, PL_WALL); RPUT(r, a, y0, b, y1, NB_FURN, NKP_FURN_SINK, PL_WALL);
    RPUT(r, a, y0, b, y1, NB_FURN, NK_FURN_TOILET, PL_WALL);
}
static void row_bedroom(Prefab *p, NbRng *rng, int r, int z, int a, int y0, int b, int y1, int dbl, int singles, int desk) {
    if (dbl) RPUT(r, a, y0, b, y1, NB_FURN, NKP_FURN_DOUBLE_BED, PL_WALL);
    for (int i = 0; i < singles; i++) RPUT(r, a, y0, b, y1, NB_FURN, NK_FURN_PLANK_BED, PL_WALL);
    RPUT(r, a, y0, b, y1, NB_FURN, NKP_FURN_WARDROBE, PL_WALL);
    if (desk) RPUT(r, a, y0, b, y1, NB_FURN, NKP_FURN_DESK, PL_WALL);
}
static void row_living(Prefab *p, NbRng *rng, int r, int z, int a, int y0, int b, int y1, int people) {
    row_table(p, rng, r, z, a, y0, b, y1, people);
    RPUT(r, a, y0, b, y1, NB_FURN, NKP_FURN_SOFA, PL_WALL);
    RPUT(r, a, y0, b, y1, NB_FURN, NKP_FURN_TV, PL_WALL);
}

// ---------- the cafe's ground floor (a double-width corner lot) ----------
// The front room is the cafe: the bar along the far wall (staff behind it, the beer tap, the till at
// its street end, stools on the guest side), tables in the rest. The back band, from the stair side:
// the stockroom (back door for the crates), the public toilets (a lobby with sinks, two cubicles),
// the cafe kitchen (its door opens behind the bar: food goes out past the taps, never past the wc).
static void row_cafe_ground(Prefab *p, NbRng *rng, RowLotInfo *L, int yB, int front) {
    const int z = 0, mBrick = NK_MAT_BRICK;
    int u = L->unit, x0 = L->x0, x1 = L->x1, e = L->e, ep = e == x0 ? e + 1 : e - 1;
    int fa = e == x0 ? ep + 1 : x0, fb = e == x0 ? x1 : ep - 1;
#define Y(ly) (yB + 1 + (ly))
#define LX(i) (e == x0 ? x0 + (i) : x1 - (i))     // local x measured from the stair side
    int far = e == x0 ? fb : fa, s = far == fb ? -1 : 1;
    int xF = far, xBar = far + s, xSt = far + 2 * s;
    // the bar
    pf_thing(p, NB_WS, NK_WS_COUNTER, xBar, Y(7), z); pf_thing(p, NB_WS, NK_WS_COUNTER, xBar, Y(8), z);
    pf_thing(p, NB_WS, NK_WS_COUNTER, xBar, Y(9), z); pf_thing(p, NB_FURN, NKP_FURN_TILL, xBar, Y(10), z);
    pf_thing(p, NB_FURN, NKP_FURN_BEER_TAP, xF, Y(8), z);
    for (int ly = 7; ly <= 9; ly++) pf_thing(p, NB_FURN, NK_FURN_CHAIR, xSt, Y(ly), z);    // bar stools
    // back band: stock | wall | toilets (5) | wall | kitchen
    int stock = pf_room(p, RK_STOCK, u, z), kit = pf_room(p, RK_PROKITCHEN, u, z);
    int lobby = pf_room(p, RK_TOILETS, u, z), wcA = pf_room(p, RK_WC, u, z), wcB = pf_room(p, RK_WC, u, z);
    p->room[lobby].pub = p->room[wcA].pub = p->room[wcB].pub = 1;
    for (int ly = 0; ly <= 4; ly++) for (int i = 0; i <= x1 - x0; i++)
        pf_at(p, LX(i), Y(ly), z)->room = i <= 2 ? stock : i >= 10 ? kit : (i >= 4 && i <= 8) ? (ly >= 3 ? lobby : i <= 5 ? wcA : i >= 7 ? wcB : 0) : 0;
    gal_vwall(p, LX(3), Y(0), Y(4), z, mBrick); gal_vwall(p, LX(9), Y(0), Y(4), z, mBrick);
    pf_wall(p, LX(6), Y(0), z, mBrick); pf_wall(p, LX(6), Y(1), z, mBrick);
    for (int i = 4; i <= 8; i++) pf_wall(p, LX(i), Y(2), z, mBrick);
    gal_door(p, LX(5), Y(2), z); gal_door(p, LX(7), Y(2), z);
    pf_door(p, LX(1), Y(5), z, u, 0);                     // stock <-> cafe: staff only
    pf_door(p, LX(6), Y(5), z, 0, 0);                     // the toilets, open to the guests
    pf_door(p, xF, Y(5), z, u, 0);                        // kitchen -> behind the bar: staff only
    gal_windows(p, LX(10) < LX(x1 - x0) ? LX(10) : LX(x1 - x0), LX(10) < LX(x1 - x0) ? LX(x1 - x0) : LX(10), yB, z, 1);
    pf_door(p, LX(1), yB, z, u, 0);                       // the back door for deliveries
    // furnish: kitchen, toilets, stock
    int ka = LX(10) < LX(x1 - x0) ? LX(10) : LX(x1 - x0), kb = LX(10) < LX(x1 - x0) ? LX(x1 - x0) : LX(10);
    RPUT(kit, ka, Y(0), kb, Y(4), NB_WS, NK_WS_STOVE, PL_WALL); RPUT(kit, ka, Y(0), kb, Y(4), NB_FURN, NKP_FURN_FRYER, PL_WALL);
    RPUT(kit, ka, Y(0), kb, Y(4), NB_WS, NK_WS_COUNTER, PL_WALL); RPUT(kit, ka, Y(0), kb, Y(4), NB_WS, NK_WS_COUNTER, PL_WALL);
    RPUT(kit, ka, Y(0), kb, Y(4), NB_FURN, NK_FURN_TAP, PL_WALL); RPUT(kit, ka, Y(0), kb, Y(4), NB_FURN, NKP_FURN_FRIDGE, PL_WALL);
    int la = LX(4) < LX(8) ? LX(4) : LX(8), lb = LX(4) < LX(8) ? LX(8) : LX(4);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, LX(4), Y(0), z); pf_thing(p, NB_FURN, NK_FURN_TOILET, LX(8), Y(0), z);
    RPUT(lobby, la, Y(3), lb, Y(4), NB_FURN, NKP_FURN_SINK, PL_WALL); RPUT(lobby, la, Y(3), lb, Y(4), NB_FURN, NKP_FURN_SINK, PL_WALL);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ LX(0) < LX(1) ? LX(0) : LX(1), Y(0), z, 2, 2 };
    // tables: as many as fit, 4 and 2 seats in turn, the room staying walkable from all its doors
    int ga = s < 0 ? fa : xSt + 1, gb = s < 0 ? xSt - 1 : fb;
    for (int k = 0; k < 10; k++) {
        int mark = p->nthing, miss = gal_misfit, seats = (k & 1) ? 2 : 4;
        static int mb[2][256]; memcpy(mb, gal_misfit_by, sizeof mb);
        row_table(p, rng, front, z, ga, Y(6), gb, Y(10), seats);
        if (p->nthing - mark != seats + 1) { p->nthing = mark; gal_misfit = miss; memcpy(gal_misfit_by, mb, sizeof mb); if (seats == 2) break; }
    }
#undef LX
#undef Y
}

// ---------- one lot ----------
static void row_lot(Prefab *p, NbRng *rng, RowLotInfo *L, int yB, int yF) {
    const int mBrick = NK_MAT_BRICK, mCon = NKP_MAT_CONCRETE, mWood = NK_MAT_PINE;
    int u = L->unit, w = L->x1 - L->x0 + 1, e = L->e, ep = e == L->x0 ? e + 1 : e - 1;
    int top = L->kind == LOT_SHOP || L->tall ? 2 : 1;   // highest storey with rooms (a tall house has a second floor)
#define Y(ly) (yB + 1 + (ly))
    // the band rooms span x0..x1 except the side column (and its wall) where marked
    int fa = e == L->x0 ? ep + 1 : L->x0, fb = e == L->x0 ? L->x1 : ep - 1;   // front rooms' x range
    for (int z = 0; z <= top; z++) {
        row_shell(p, L, z, yB, yF);
        int fm = z == 0 ? mCon : mWood;
        for (int y = Y(0); y <= Y(10); y++) for (int x = L->x0; x <= L->x1; x++) pf_floor(p, x, y, z, fm, 0);
        gal_hwall(p, L->x0, L->x1, Y(5), z, mBrick);
        // the stair: ramp N at ly 8 up to a landing; a shop's second flight turns back (ramp S in the column
        // beside it): navkit enters and leaves a ramp only at its ends, so a straight stack of ramps would
        // carry you past the middle storey with no way off. The well above each ramp stays open.
        if (z == 0) pf_set(p, e, Y(8), z, NK_CELL_RAMP_N, mWood);
        if (z == 1) { NbCell *c = pf_at(p, e, Y(8), z); c->flags &= ~NB_FLOOR; c->room = 0; }
    }

    // ===== ground floor =====
    {
        int z = 0;
        int hall = pf_room(p, RK_HALL, u, z);
        for (int ly = 8; ly <= 10; ly++) pf_at(p, e, Y(ly), z)->room = hall;
        gal_vwall(p, ep, Y(7), Y(10), z, mBrick);
        pf_wall(p, e, Y(7), z, mBrick);
        pf_door(p, e, yF, z, u, 0);                                   // the household's front door
        int shop = L->kind == LOT_SHOP;
        int cafe = shop && L->shop == SHOP_CAFE;
        int front = pf_room(p, cafe ? RK_CAFE : shop ? RK_SHOP : RK_LIVING, u, z);
        if (shop) p->room[front].pub = 1;
        for (int ly = 6; ly <= 10; ly++) for (int x = fa; x <= fb; x++) pf_at(p, x, Y(ly), z)->room = front;
        pf_at(p, e, Y(6), z)->room = front; pf_at(p, ep, Y(6), z)->room = front;
        pf_door(p, ep, Y(9), z, shop ? u : 0, 0);                    // hall -> living (house) / into the shop (keeper only)
        if (cafe) {
            row_cafe_ground(p, rng, L, yB, front);
            int sd = (fa + fb + 1) / 2;   // the cafe front: big windows, the door public in opening hours
            for (int x = fa; x <= fb; x++) if (x != sd) gal_window(p, x, yF, z);
            pf_door(p, sd, yF, z, u, 1);
            // the terrace on the pavement: public, outdoors, a few small tables
            int ter = pf_room(p, RK_TERRACE, u, z); p->room[ter].pub = 1;
            for (int y = yF + 1; y <= yF + 2; y++) for (int x = fa; x <= fb; x++) pf_floor(p, x, y, z, NKP_MAT_CONCRETE, ter);
            for (int k = 0; k < 2; k++) {
                int mark = p->nthing, miss = gal_misfit; static int mb[2][256]; memcpy(mb, gal_misfit_by, sizeof mb);
                row_table(p, rng, ter, z, fa, yF + 1, fb, yF + 2, 2);
                if (p->nthing - mark != 3) { p->nthing = mark; gal_misfit = miss; memcpy(gal_misfit_by, mb, sizeof mb); break; }
            }
        } else {
        // back band: a small wc against the side, the rest kitchen / stockroom / bakehouse
        int backKind = !shop ? RK_KITCHEN : L->shop == SHOP_BAKER ? RK_BAKEHOUSE : RK_STOCK;
        int back = pf_room(p, backKind, u, z), wc = pf_room(p, RK_WC, u, z);
        for (int ly = 0; ly <= 4; ly++) for (int x = L->x0; x <= L->x1; x++) pf_at(p, x, Y(ly), z)->room = back;
        for (int ly = 0; ly <= 1; ly++) pf_at(p, e, Y(ly), z)->room = wc;
        gal_vwall(p, ep, Y(0), Y(1), z, mBrick);
        gal_door(p, e, Y(2), z);
        pf_at(p, e, Y(2), z)->room = 0;
        int dx = fa + nb_rnd(rng, fb - fa + 1);
        pf_door(p, dx, Y(5), z, shop ? u : 0, 0);                    // front <-> back (the stockroom is private)
        gal_windows(p, fa, fb, yB, z, 2);                             // windows first: the door goes over one
        int bx = fa + nb_rnd(rng, fb - fa + 1);
        pf_door(p, bx, yB, z, u, 0);                                  // back door to the garden
        if (shop) {   // a shop window the width of the shop, the door in it, public in opening hours
            int sd = (fa + fb + 1) / 2;
            for (int x = fa; x <= fb; x++) if (x != sd) gal_window(p, x, yF, z);
            pf_door(p, sd, yF, z, u, 1);
        } else gal_windows(p, fa, fb, yF, z, 2);
        // furnish
        int bk0 = L->x0, bk1 = L->x1;
        if (!shop) {
            row_living(p, rng, front, z, fa, Y(6), fb, Y(10), L->people);
            row_kitchen(p, rng, back, z, bk0, Y(0), bk1, Y(4));
        } else {
            // the counter line across the shop at ly 7, with a gap at the side for the shopkeeper;
            // customers stand in front (ly 8-10), the keeper behind (ly 6)
            int gap = e == L->x0 ? fa : fb;
            int till = e == L->x0 ? fa + 1 : fb - 1;
            for (int x = fa; x <= fb; x++) {
                if (x == gap) continue;
                if (x == till) pf_thing(p, NB_FURN, NKP_FURN_TILL, x, Y(7), z);
                else pf_thing(p, NB_WS, NK_WS_COUNTER, x, Y(7), z);
            }
            int far = e == L->x0 ? fb : fa;   // goods along the far wall, where customers are
            int goods = L->shop == SHOP_GREENGROCER ? NKP_FURN_CRATE : NKP_FURN_SHELF;
            if (L->shop == SHOP_SNACKBAR) {
                pf_thing(p, NB_FURN, NKP_FURN_FRYER, till, Y(6), z);
                pf_thing(p, NB_FURN, NKP_FURN_SHELF, far, Y(10), z);                       // the menu / drinks
                if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ far, Y(10), z, 1, 1 };
                row_table(p, rng, front, z, fa, Y(8), fb, Y(10), 2);                       // a table for customers
            } else {
                for (int ly = 8; ly <= 10; ly++) {
                    int g = (L->shop == SHOP_GROCER && ly == 8) ? NKP_FURN_FRIDGE : goods;
                    pf_thing(p, NB_FURN, g, far, Y(ly), z);
                }
                if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ far, Y(8), z, 1, 3 };
            }
            // the back: stock on a 2x2 pile; a baker's oven, work table and tap
            int px = e == L->x0 ? L->x1 - 1 : L->x0;
            if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ px, Y(0), z, 2, 2 };
            if (L->shop == SHOP_BAKER) {
                RPUT(back, bk0, Y(0), bk1, Y(4), NB_FURN, NKP_FURN_OVEN, PL_WALL);
                RPUT(back, bk0, Y(0), bk1, Y(4), NB_WS, NK_WS_COUNTER, PL_WALL);
                RPUT(back, bk0, Y(0), bk1, Y(4), NB_FURN, NK_FURN_TAP, PL_WALL);
            }
        }
        pf_thing(p, NB_FURN, NK_FURN_TOILET, e, Y(0), z);
        }   // not a cafe
    }

    // ===== upstairs =====
    int fa0 = fa, fb0 = fb, sw = top == 2, ep2 = e == L->x0 ? ep + 1 : ep - 1;   // sw: the switchback takes column ep too
    for (int z = 1; z <= top; z++) {
        int fa = sw && e == L->x0 ? fa0 + 1 : fa0, fb = sw && e != L->x0 ? fb0 - 1 : fb0;
        // the landing: the middle row across the lot, plus the stair cell you arrive on
        int land = pf_room(p, RK_HALL, u, z);
        for (int x = L->x0; x <= L->x1; x++) pf_at(p, x, Y(6), z)->room = land;
        gal_hwall(p, fa, fb, Y(7), z, mBrick);
        for (int ly = 7; ly <= 10; ly++) { pf_wall(p, ep, Y(ly), z, mBrick); if (sw) pf_wall(p, ep2, Y(ly), z, mBrick); }
        // the stair column(s): the open well above the ramp below, the arrival floors, the rest wall
        for (int ly = 7; ly <= 10; ly++) {
            NbCell *c = pf_at(p, e, Y(ly), z);
            if (z == 1 && ly == 8) { c->cell = NK_CELL_AIR; c->flags &= ~NB_FLOOR; c->room = 0; }   // the well
            else if (ly == 7 || (z == 2 && ly <= 9)) { pf_floor(p, e, Y(ly), z, mWood, land); }      // arrival / landing
            else pf_wall(p, e, Y(ly), z, mBrick);
        }
        if (sw && z == 1) {   // the second flight: off the landing at ly 7, ramp S at ly 8, arriving at ly 9 above
            pf_floor(p, ep, Y(7), z, mWood, land);
            pf_set(p, ep, Y(8), z, NK_CELL_RAMP_S, mWood); pf_at(p, ep, Y(8), z)->room = land;
        }
        if (sw && z == 2) {
            NbCell *c = pf_at(p, ep, Y(8), z); c->cell = NK_CELL_AIR; c->flags &= ~NB_FLOOR; c->room = 0;   // the well
            pf_floor(p, ep, Y(9), z, mWood, land);
        }
        // front room
        int frontKind = L->kind == LOT_HOUSE ? RK_BEDROOM : z == 1 ? RK_LIVING : RK_BEDROOM;
        int front = pf_room(p, frontKind, u, z);
        for (int ly = 8; ly <= 10; ly++) for (int x = fa; x <= fb; x++) pf_at(p, x, Y(ly), z)->room = front;
        gal_door(p, fa + nb_rnd(rng, fb - fa + 1), Y(7), z);
        gal_windows(p, fa, fb, yF, z, fb - fa + 1 >= 4 ? 3 : 2);
        // back band: two rooms side by side, the narrow one (bath / storage) at the stair side
        int narrow = w >= 7 ? 3 : 2, na0, na1, wa0, wa1;
        if (e == L->x0) { na0 = L->x0; na1 = L->x0 + narrow - 1; wa0 = na1 + 2; wa1 = L->x1; }
        else            { na1 = L->x1; na0 = L->x1 - narrow + 1; wa1 = na0 - 2; wa0 = L->x0; }
        int sep = e == L->x0 ? na1 + 1 : na0 - 1;
        gal_vwall(p, sep, Y(0), Y(4), z, mBrick);
        int wideKind = L->kind == LOT_HOUSE ? RK_BEDROOM : z == 1 ? RK_KITCHEN : RK_BEDROOM;
        int narrowKind = z == 2 ? RK_STORAGE : RK_BATH;   // the second floor's narrow room: the box room
        int wide = pf_room(p, wideKind, u, z), nar = pf_room(p, narrowKind, u, z);
        for (int ly = 0; ly <= 4; ly++) {
            for (int x = wa0; x <= wa1; x++) pf_at(p, x, Y(ly), z)->room = wide;
            for (int x = na0; x <= na1; x++) pf_at(p, x, Y(ly), z)->room = nar;
        }
        gal_door(p, wa0 + nb_rnd(rng, wa1 - wa0 + 1), Y(5), z);
        gal_door(p, na0 + nb_rnd(rng, na1 - na0 + 1), Y(5), z);
        gal_windows(p, wa0, wa1, yB, z, 2);
        gal_windows(p, na0, na1, yB, z, 1);
        // the household moves in
        int couple = L->household != HH_SINGLE;
        if (frontKind == RK_BEDROOM) row_bedroom(p, rng, front, z, fa, Y(8), fb, Y(10), couple, couple ? 0 : 1, 0);
        else row_living(p, rng, front, z, fa, Y(8), fb, Y(10), L->people);
        if (wideKind == RK_KITCHEN) row_kitchen(p, rng, wide, z, wa0, Y(0), wa1, Y(4));
        else row_bedroom(p, rng, wide, z, wa0, Y(0), wa1, Y(4), 0, L->kids ? L->kids : 1, L->kids > 0);
        if (narrowKind == RK_BATH) row_bath(p, rng, nar, z, na0, Y(0), na1, Y(4));
        else if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ na0, Y(0), z, 1, 2 };   // the attic box room
    }
    // roof over the top storey (no room: navkit has no pitched roof, see the doc)
    for (int y = yB; y <= yF; y++) for (int x = L->x0 - 1; x <= L->x1 + 1; x++) {
        NbCell *c = pf_at(p, x, y, top + 1);
        if (c->cell != NK_CELL_AIR || c->room) continue;   // a taller neighbour's wall or room: the roof stops at it
        c->flags |= NB_FLOOR; c->floorMat = mWood;
    }
#undef Y
}
#undef RPUT

// ---------- the row ----------
static void row_build(Prefab *p, const RowLot *R) {
    NbRng rng = { R->seed * 2246822519u + 101 };
    int n = R->lots < (R->force ? 1 : 2) ? (R->force ? 1 : 2) : R->lots > 11 ? 11 : R->lots;
    // which lots are shops
    int shopN = 0;
    for (int i = 0; i < n; i++) {
        RowLotInfo *L = &row_lots[i];
        int corner = i == 0 || i == n - 1;
        L->kind = R->mix == 2 ? LOT_SHOP : R->mix == 1 && corner && n >= 3 ? LOT_SHOP : LOT_HOUSE;
        if (R->mix == 1 && !corner && n >= 5 && i == n / 2) L->kind = LOT_SHOP;   // one in the middle, too
        L->shop = L->kind == LOT_SHOP ? ROW_SHOPS[(R->seed + shopN++) % ROW_NSHOPS] : -1;
        if (R->force) { L->kind = i == 0 ? LOT_SHOP : LOT_HOUSE; L->shop = i == 0 ? R->force - 1 : -1; }
    }
    // lot widths, to size the prefab: a cafe takes a double lot
    // VARIATION: stairs mirrored in pairs or all on one side, the gardens' depth, houses 6-8 m wide,
    // some houses a storey taller
    nb_gen_reset();
    int same = nb_pick(&rng, 2), gardenX = nb_pick(&rng, 3), tallOdds = nb_pick(&rng, 3), ntall = 0, nhouse = 0;
    int widths[16], total = 0;
    for (int i = 0; i < n; i++) {
        widths[i] = row_lots[i].shop == SHOP_CAFE ? 13 + nb_rnd(&rng, 3) : 6 + nb_rnd(&rng, nb_vary ? 3 : 2);
        total += widths[i] + 1;
        row_lots[i].tall = row_lots[i].kind == LOT_HOUSE && tallOdds && nb_rnd(&rng, 4) < tallOdds;
        ntall += row_lots[i].tall; nhouse += row_lots[i].kind == LOT_HOUSE;
    }
    const int m = 1, yB = 7 + gardenX, H = yB + 17;
    NB_GEN("stairs %s, gardens %d m, %d of %d houses a storey taller", same ? "all on one side" : "mirrored in pairs", yB - 3, ntall, nhouse);
    int W = m + 1 + total + m;
    if (W > NB_W) W = NB_W;
    pf_clear(p, W, H, 4);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    row_nlots = n;
    const int yFence = 2, yF = yB + 12; row_yF = yF;
    int x = m + 1;
    for (int i = 0; i < n; i++) {
        RowLotInfo *L = &row_lots[i];
        L->x0 = x; L->x1 = x + widths[i] - 1; x = L->x1 + 2;
        if (L->x1 + 1 >= W) { row_nlots = i; break; }
        L->e = (i & 1) && !same ? L->x1 : L->x0;
        L->unit = ++p->nunit;
        int r = nb_rnd(&rng, 10);
        if (L->kind == LOT_SHOP) L->household = r < 3 ? HH_SINGLE : r < 7 ? HH_COUPLE : HH_FAMILY;
        else L->household = r < 1 ? HH_SINGLE : r < 4 ? HH_COUPLE : r < 6 ? HH_ELDERLY : HH_FAMILY;
        L->kids = L->household == HH_FAMILY ? 1 + (L->kind == LOT_HOUSE && nb_rnd(&rng, 2)) : 0;
        L->people = L->household == HH_SINGLE ? 1 : 2 + L->kids;
        p->unitPeople[L->unit] = L->people;
        p->unitShop[L->unit] = L->kind == LOT_SHOP ? L->shop + 1 : 0;
        row_lot(p, &rng, L, yB, yF);
        // the back garden: fenced (a wooden wall), with a gate onto the alley
        int g = pf_room(p, RK_GARDEN, L->unit, 0);
        for (int y = yFence + 1; y < yB; y++) for (int gx = L->x0; gx <= L->x1; gx++) pf_floor(p, gx, y, 0, NK_MAT_DIRT, g);
        for (int y = yFence; y < yB; y++) { pf_wall(p, L->x0 - 1, y, 0, NK_MAT_PINE); pf_wall(p, L->x1 + 1, y, 0, NK_MAT_PINE); }
        gal_hwall(p, L->x0 - 1, L->x1 + 1, yFence, 0, NK_MAT_PINE);
        pf_door(p, L->x0 + nb_rnd(&rng, L->x1 - L->x0 + 1), yFence, 0, L->unit, 0);
    }
    p->ndwell = p->nunit;
    p->entX = row_lots[0].e; p->entY = yF + 1;
    pf_finish(p);
}

// A CORNER block (an irregular lot): the row along the south street (leg A, its corner lots shops when
// the mix has them), and a second row turned a quarter to face the east street (leg B), continuing north
// from leg A's corner. Their gardens back onto the inner block, open ground the alleys reach.
static Prefab row_legA, row_legB;
static int row_corner_a, row_corner_b;
static void row_corner_build(Prefab *p, const RowLot *R) {
    RowLot A = *R; A.corner = 0;
    int xEndA;
    for (;;) {   // leg A gives up lots until leg B's pavement still fits east of it (the prefab is 128 m)
        row_build(&row_legA, &A); row_corner_a = row_nlots;
        xEndA = row_lots[row_nlots - 1].x1 + 1;   // leg A's east end wall
        if (xEndA <= NB_W - 9 || A.lots <= 2) break;
        A.lots--;
    }
    char ga[256]; snprintf(ga, sizeof ga, "%s", nb_genome);
    // leg B: as many lots as fit north of leg A (its length runs up the east street)
    RowLot B = *R; B.corner = 0; B.force = 0; B.seed = R->seed * 7 + 3;
    int room = NB_H - row_legA.h;
    for (B.lots = R->lots; B.lots >= 2; B.lots--) { row_build(&row_legB, &B); if (row_legB.w <= room) break; }
    if (B.lots < 2) { *p = row_legA; snprintf(nb_genome, sizeof nb_genome, "%s, no room to turn the corner", ga); return; }
    row_corner_b = row_nlots;
    // leg B's front wall flush with leg A's end wall; its pavement runs on past it as the east street
    int ox = xEndA - row_yF; if (ox < 8) ox = 8;
    int W = ox + row_legB.h > row_legA.w ? ox + row_legB.h : row_legA.w, H = row_legB.w + row_legA.h;
    if (W > NB_W) W = NB_W;
    pf_clear(p, W, H, row_legA.d > row_legB.d ? row_legA.d : row_legB.d);
    pf_blit(p, &row_legB, ox, 0, 1);
    pf_blit(p, &row_legA, 0, H - row_legA.h, 0);
    for (int y = 0; y < H; y++) for (int x = ox + row_yF + 1; x < W; x++) { NbCell *c = pf_at(p, x, y, 0);   // the east street's pavement
        if (c->cell == NK_CELL_AIR && !c->room && !(c->flags & NB_FLOOR)) { c->flags |= NB_FLOOR; c->floorMat = NKP_MAT_CONCRETE; } }
    p->entX = row_legA.entX; p->entY = H - row_legA.h + row_legA.entY;
    nb_gen_reset(); NB_GEN("a corner: %d lots on the south street, %d on the east street; %s", row_corner_a, row_corner_b, ga);
    pf_finish(p);
}
#endif
