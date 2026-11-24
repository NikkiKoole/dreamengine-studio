// nkbuild/access.h — who can go where, and can each shop work. NOT shelf (nk-build bench only).
//
// city-1999's core shift: "in a city everything belongs to someone". The prefab says it with a LOCK
// per door (nav.h ACCESS) and a PUB flag per room. This walks the building as three kinds of people,
// each with the keys they would hold, using navkit's movement rules (walk, ramps, ladders, lifts):
//
//   a STRANGER   no keys; unlocked doors + shop doors in opening hours. Must never reach a private
//                room (one that belongs to a household and isn't public).
//   a RESIDENT   their own key + the building key. Must reach every room their household owns.
//   a DELIVERY   the shopkeeper's keys, starting from the alley at the back and never crossing a public
//                room: stock must reach the stockroom without being carried through the customers
//                (walking round the row and in through the shop doesn't count).
//
// Shops (Prefab.unitShop) are then judged by what they can do: SELL (a till in a public room that a
// stranger and the shopkeeper both reach), DISPLAY (goods out where customers are), and for a baker
// or a snack bar MAKE (heat + a work surface in one room: oven heat 3, fryer heat 2).
#ifndef NKBUILD_ACCESS_H
#define NKBUILD_ACCESS_H
#include "nav.h"
#include "check.h"
#include "caps.h"

static uint8_t nb_walked[NB_Z][NB_H][NB_W];
static uint8_t nb_avoid[NB_Z][NB_H][NB_W];   // WALK_NO_PAY / WALK_SEEDED: cells this walker can't use
static uint8_t nb_seed[NB_Z][NB_H][NB_W];    // WALK_SEEDED: where the walk starts
enum { WALK_ALL_EDGES, WALK_FROM_BACK,       // FROM_BACK: a delivery: only outdoors and goods rooms (rk_goods), never public
       WALK_NO_PAY,                          // a stranger who never passes a till or goes the wrong way through a turnstile
       WALK_SEEDED };                        // from the nb_seed cells, avoiding nb_avoid (food from the kitchen)

static int nb_door_open_for(const Prefab *p, int x, int y, int z, int key) {
    const NbCell *c = &p->c[z][y][x];
    if (c->cell != NK_CELL_DOOR) return 1;
    if (key == -1) return c->lock == 0 || (c->flags & (NB_ESCAPE | NB_STAFFREL));   // fleeing a fire: no keys; staff release the secure doors
    if (key == -2) return c->lock == 0 || (c->flags & NB_ASSOC);    // an inmate in association hours: no keys at all
    if (key == -3) return 1;                                            // the owner, with every key (squat.h: the anti-kraak guardian moves in)
    if (c->lock == 0) return 1;
    if ((c->flags & NB_PUBLIC_HOURS) && pf_public_open(p, x, y, z)) return 1;   // open to all, if it's open now
    if (key <= 0) return 0;
    return c->lock == key || c->lock == NB_BLDKEY + p->unitGroup[key < 512 ? key : 0];
}
// key: 0 = stranger, else a unit id (holds its own key + the building key)
static void nb_walk(const Prefab *p, int key, int from) {
    static int16_t qx[NB_W * NB_H * NB_Z], qy[NB_W * NB_H * NB_Z]; static int8_t qz[NB_W * NB_H * NB_Z];
    memset(nb_walked, 0, sizeof nb_walked[0] * p->d);
    int head = 0, tail = 0;
#define NW_OK(X, Y, Z) (pf_in(p, X, Y, Z) && !nb_walked[Z][Y][X] && pf_walkable(p, X, Y, Z) && nb_door_open_for(p, X, Y, Z, key) && \
        !(from == WALK_FROM_BACK && p->c[Z][Y][X].room && ((p->room[p->c[Z][Y][X].room].pub && !(rk_outdoor(p->room[p->c[Z][Y][X].room].kind) && rk_goods(p->room[p->c[Z][Y][X].room].kind))) || !rk_goods(p->room[p->c[Z][Y][X].room].kind))) && !((from == WALK_NO_PAY || from == WALK_SEEDED) && nb_avoid[Z][Y][X]))
#define NW_PUSH(X, Y, Z) do { if (NW_OK(X, Y, Z)) { nb_walked[Z][Y][X] = 1; qx[tail] = X; qy[tail] = Y; qz[tail++] = Z; } } while (0)
    if (from == WALK_FROM_BACK) for (int x = 0; x < p->w; x++) NW_PUSH(x, 0, 0);   // the alley / service yard
    else if (from == WALK_SEEDED) { for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_seed[z][y][x]) NW_PUSH(x, y, z); }
    else {
        for (int x = 0; x < p->w; x++) { NW_PUSH(x, p->h - 1, 0); NW_PUSH(x, 0, 0); }
        for (int y = 0; y < p->h; y++) { NW_PUSH(0, y, 0); NW_PUSH(p->w - 1, y, 0); }
    }
    while (head < tail) {
        int x = qx[head], y = qy[head], z = qz[head++];
        int c = p->c[z][y][x].cell;
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) if (pf_step_ok(p, x, y, z, x + dx[d], y + dy[d])) NW_PUSH(x + dx[d], y + dy[d], z);
        if (nk_is_ramp(c)) {
            int ex = x + (c == NK_CELL_RAMP_E) - (c == NK_CELL_RAMP_W), ey = y + (c == NK_CELL_RAMP_S) - (c == NK_CELL_RAMP_N);
            NW_PUSH(ex, ey, z + 1);
        }
        if (z > 0) for (int d = 0; d < 4; d++) {
            int rx = x - dx[d], ry = y - dy[d];
            if (!pf_in(p, rx, ry, z - 1)) continue;
            int rc = p->c[z - 1][ry][rx].cell;
            int ex = rx + (rc == NK_CELL_RAMP_E) - (rc == NK_CELL_RAMP_W), ey = ry + (rc == NK_CELL_RAMP_S) - (rc == NK_CELL_RAMP_N);
            if (nk_is_ramp(rc) && ex == x && ey == y) NW_PUSH(rx, ry, z - 1);
        }
        if (c == NK_CELL_ELEVATOR || nk_is_ladder(c)) {
            int same = c == NK_CELL_ELEVATOR;
            if (z + 1 < p->d) { int u = p->c[z + 1][y][x].cell; if (same ? u == NK_CELL_ELEVATOR : nk_is_ladder(u)) NW_PUSH(x, y, z + 1); }
            if (z > 0)        { int u = p->c[z - 1][y][x].cell; if (same ? u == NK_CELL_ELEVATOR : nk_is_ladder(u)) NW_PUSH(x, y, z - 1); }
        }
    }
#undef NW_PUSH
#undef NW_OK
}
// does the walk reach this thing (its own cell, or a cell next to it on the same level)?
static int nb_walk_reaches_thing(const NbThing *t) {
    static const int dx[] = { 0, 1, -1, 0, 0 }, dy[] = { 0, 0, 0, 1, -1 };
    for (int d = 0; d < 5; d++) {
        int x = t->x + dx[d], y = t->y + dy[d];
        if (x >= 0 && y >= 0 && x < NB_W && y < NB_H && nb_walked[t->z][y][x]) return 1;
    }
    return 0;
}
static int nb_free_public(const Prefab *p, int x, int y, int z) {
    if (!pf_in(p, x, y, z) || !pf_walkable(p, x, y, z) || p->c[z][y][x].cell == NK_CELL_DOOR) return 0;
    int r = p->c[z][y][x].room;
    return r && p->room[r].pub;
}
static int nb_avoid_door(const Prefab *p, int x, int y, int z);
// a queue: at least 3 free public cells within 3 steps of the till, none of them in a doorway's way
static int nb_queue_ok(const Prefab *p, const NbThing *t) {
    static int8_t dist[NB_H][NB_W]; int16_t qx[256], qy[256]; int h = 0, n = 0, z = t->z;
    memset(dist, -1, sizeof dist);
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
#define QFREE(X, Y) (nb_free_public(p, X, Y, z) && pf_thing_at(p, X, Y, z) < 0 && !nb_avoid_door(p, X, Y, z))
    for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d];
        if (QFREE(x, y) && dist[y][x] < 0) { dist[y][x] = 1; qx[n] = x; qy[n++] = y; } }
    while (h < n && n < 250) {
        int x = qx[h], y = qy[h++];
        if (dist[y][x] >= 3) continue;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
            if (QFREE(nx, ny) && dist[ny][nx] < 0) { dist[ny][nx] = dist[y][x] + 1; qx[n] = nx; qy[n++] = ny; } }
    }
#undef QFREE
    return n >= 3;
}
// is this cell right in front of a public door or a turnstile (where a queue must not stand)?
static int nb_avoid_door(const Prefab *p, int x, int y, int z) {
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    if (p->c[z][y][x].cell == NKP_CELL_FAREGATE || pf_oneway_door(&p->c[z][y][x])) return 1;
    for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
        if (!pf_in(p, nx, ny, z)) continue;
        const NbCell *c = &p->c[z][ny][nx];
        if ((c->cell == NK_CELL_DOOR && (c->flags & NB_PUBLIC_HOURS)) || c->cell == NKP_CELL_FAREGATE || pf_oneway_door(c)) return 1; }
    return 0;
}
// cart room: a free public cell that sits in a free 2x2 block (two carts can pass)
static int nb_cart_cell(const Prefab *p, int x, int y, int z) {
    for (int oy = -1; oy <= 0; oy++) for (int ox = -1; ox <= 0; ox++) {
        int ok = 1;
        for (int k = 0; k < 4 && ok; k++) { int cx = x + ox + (k & 1), cy = y + oy + (k >> 1);
            ok = nb_free_public(p, cx, cy, z) && pf_thing_at(p, cx, cy, z) < 0; }
        if (ok) return 1;
    }
    return 0;
}

enum { SC_SELL, SC_DISPLAY, SC_DELIVER, SC_MAKE, SC_QUEUE, SC_PAY, SC_AISLES, SC_STAFF, SC_BOTTLES,
       SC_SEATS, SC_WC, SC_SERVE, SC_ENTER, SC_COUNT };
static const char *sc_name(int c) { static const char *n[] = { "sell", "display", "deliveries", "make", "queue", "pay", "aisles", "staff", "bottles",
    "seats", "guest wc", "serve", "enter" }; return n[c]; }
static const char *sc_fail(int c) {
    static const char *n[] = { "sell (no till both sides reach)", "show all its goods to customers", "take deliveries at the back",
        "make its goods (heat + surface)", "fit a queue at a till", "stop goods leaving without a till",
        "let two carts pass at the shelves", "look after its staff (wc, water, a seat at a table)", "take back bottles",
        "seat every guest (a chair at a table or the bar, reachable)", "give its guests toilets (enough, with a sink)",
        "serve every table from the kitchen (not past the wc) and pour drinks",
        "let customers in past the turnstiles (not back through the tills)" };
    return n[c];
}
typedef struct {
    int strangerRooms;            // private rooms a stranger can walk into (should be 0)
    int units, unitsHome;         // households/businesses that reach every room they own
    int groupLeaks;               // shared rooms of another entrance a household can walk into (should be 0)
    int neighbourRooms;           // another household's private rooms a household can walk into (should be 0)
    int shops, can[SC_COUNT], need[SC_COUNT];
    int seats, guestWcs;          // public seats and public toilets, all shops together
} NbAccessScore;
static uint8_t nb_shop_can[512][SC_COUNT], nb_shop_need[512][SC_COUNT];

// run AFTER nb_judge() and nb_homes() (needs detected rooms; adds findings)
static NbAccessScore nb_access(const Prefab *p) {
    NbAccessScore s = { 0 };
    char m[96];
    static uint8_t seen[NB_MAXROOM];
    int nu = p->nunit < 511 ? p->nunit : 511;
    memset(nb_shop_can, 0, sizeof nb_shop_can); memset(nb_shop_need, 0, sizeof nb_shop_need);
#define SHOP_THINGS(u, ...) for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; \
        int r_ = p->c[t->z][t->y][t->x].room; if (!r_ || p->room[r_].unit != (u) || !p->room[r_].pub) continue; __VA_ARGS__ }
    // a thing standing on a blocked cell has no room id there in some layouts: look at its free neighbours
    // ---- 1. the stranger ----
    nb_walk(p, 0, WALK_ALL_EDGES);
    memset(seen, 0, sizeof seen);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room;
        if (!r || seen[r] || !nb_walked[z][y][x]) continue;
        const NbRoom *R = &p->room[r];
        if (R->unit > 0 && !R->pub && !rk_open(R->kind)) {
            seen[r] = 1; s.strangerRooms++;
            snprintf(m, sizeof m, "a stranger can walk into a %s", rk_name(R->kind)); nb_note(NF_BUG, m);
        }
    }
    // what a customer can do in each shop (uses the stranger's walk)
    for (int u = 1; u <= nu; u++) {
        if (!p->unitShop[u]) continue;
        int sell = 0, disp = 0, dispLost = 0, queueBad = 0, tills = 0, selfService = 0, cartBad = 0, bottles = 0, bottlesOk = 1;
        int seats = 0, seatsBad = 0, wcs = 0, washing = 0;
        SHOP_THINGS(u,
            if (nb_has_cap(t, NKP_CAP_SELLING)) { tills++; if (nb_walk_reaches_thing(t)) sell = 1; if (!nb_queue_ok(p, t)) queueBad++; }
            if (nb_has_cap(t, NKP_CAP_DISPLAY)) { disp++; if (!nb_walk_reaches_thing(t)) dispLost++; }
            if (nb_has_cap(t, NKP_CAP_EXCHANGE)) { bottles = 1; if (!nb_walk_reaches_thing(t)) bottlesOk = 0; }
            if (nb_has_cap(t, NKP_CAP_TOILET) && nb_walk_reaches_thing(t)) wcs++;
            if (nb_has_cap(t, NKP_CAP_WASHING) && nb_walk_reaches_thing(t)) washing = 1;
            if (t->kind == NB_FURN && t->type == NK_FURN_CHAIR) {   // a guest seat: usable at a table or the bar
                int at = 0, staffSeat = 0; static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
                for (int d = 0; d < 4; d++) { int j = pf_thing_at(p, t->x + dx[d], t->y + dy[d], t->z);
                    if (j < 0) continue;
                    if ((p->thing[j].kind == NB_FURN && (p->thing[j].type == NK_FURN_TABLE || p->thing[j].type == NK_FURN_DESK || p->thing[j].type == NKP_FURN_BAR_COUNTER || p->thing[j].type == NKP_FURN_GAMING_TABLE || p->thing[j].type == NKP_FURN_SLOT_MACHINE)) || (p->thing[j].kind == NB_WS && p->thing[j].type == NK_WS_COUNTER)) at = 1;   // (a desk: across from the doctor)
                    if (nb_has_cap(&p->thing[j], NKP_CAP_SELLING)) staffSeat = 1; }   // the cashier's chair, not a guest's
                if (!staffSeat) { seats++; if (!at || !nb_walk_reaches_thing(t)) seatsBad++; }
            }
        )
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            int r = p->c[z][y][x].room;
            if (pf_oneway_door(&p->c[z][y][x]) && r && p->room[r].unit == u && p->unitShop[u] - 1 != SHOP_STATION) selfService = 1;   // a station's barriers aren't a self-service shop
        }
        if (selfService) SHOP_THINGS(u,
            if (!nb_has_cap(t, NKP_CAP_DISPLAY)) continue;
            int okc = 0; static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
            for (int d = 0; d < 4; d++) if (nb_cart_cell(p, t->x + dx[d], t->y + dy[d], t->z)) okc = 1;
            if (!okc) cartBad++;
        )
        int horeca = shop_horeca(p->unitShop[u] - 1), factory = p->unitShop[u] - 1 == SHOP_FACTORY || p->unitShop[u] - 1 == SHOP_ATELIER || p->unitShop[u] - 1 == SHOP_PRISON;
        int station = p->unitShop[u] - 1 == SHOP_STATION;
        nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DELIVER] = !factory;   // a factory: flow.h judges goods in/out
        if (shop_sleeps(p->unitShop[u] - 1)) nb_shop_need[u][SC_SELL] = 0;    // a shelter gives, it doesn't sell
        if (station) nb_shop_need[u][SC_DELIVER] = 0;                       // a station's kiosk is stocked through the hall at night
        nb_shop_need[u][SC_DISPLAY] = !horeca && !factory;   // a cafe serves; it doesn't show goods to take away
        if (p->upDeliver) nb_shop_need[u][SC_DELIVER] = 0;   // stocked up the goods lift: norms.h nb_unite judges that route
        if (p->unitShop[u] - 1 == SHOP_FKITCHEN) { nb_shop_need[u][SC_SELL] = 1; nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0; }   // its canteen sells; flow.h judges the goods
        if (p->unitShop[u] - 1 == SHOP_KINDERGARTEN) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // it minds children
        if (p->unitShop[u] - 1 == SHOP_PARK) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // the city's park (norms.h nb_park)
        if (p->unitShop[u] - 1 == SHOP_HOSPITAL) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // it heals (norms.h nb_hospital)
        if (p->unitShop[u] - 1 == SHOP_PIGFARM) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // it raises pigs (norms in pigfarm.h)
        if (p->unitShop[u] - 1 == SHOP_SLAUGHTER) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // it kills pigs (norms in slaughter.h)
        if (p->unitShop[u] - 1 == SHOP_GROWER) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // it grows tomatoes for the auction (norms in kassen.h)
        if (p->unitShop[u] - 1 == SHOP_CASINO) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // it takes bets (norms in casino.h)
        if (p->unitShop[u] - 1 == SHOP_COFFEESHOP) nb_shop_need[u][SC_DISPLAY] = 0;   // nothing on show: no advertising (norms.h nb_coffeeshop)
        if (p->unitShop[u] - 1 == SHOP_POLICE) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // it keeps the peace (norms.h nb_police)
        if (p->unitShop[u] - 1 == SHOP_GP) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // it cures (norms.h nb_gp)
        if (p->unitShop[u] - 1 == SHOP_SCHOOL) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // it teaches (norms.h nb_school)
        if (p->unitShop[u] - 1 == SHOP_CASTLE) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // a castle keeps, it doesn't sell
        if (p->unitShop[u] - 1 == SHOP_MALL) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // the landlord sells nothing
        if (p->unitShop[u] - 1 == SHOP_OFFICES) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DISPLAY] = nb_shop_need[u][SC_DELIVER] = 0;   // the building's landlord
        if (p->unitShop[u] - 1 == SHOP_FIRM) nb_shop_need[u][SC_SELL] = nb_shop_need[u][SC_DELIVER] = 0;   // a wholesaler shows samples, takes orders; nb_office judges the goods route
        nb_shop_can[u][SC_SELL] = sell;
        nb_shop_need[u][SC_SEATS] = seats > 0; nb_shop_can[u][SC_SEATS] = seats > 0 && !seatsBad;
        if (seatsBad) for (int k = 0; k < seatsBad; k++) nb_note(NF_BUG, "a guest seat no one can use");
        // guest toilets: more than 10 seats needs two (gents, ladies), more than 50 a third, and a sink
        nb_shop_need[u][SC_WC] = seats > 10;
        if (p->unitShop[u] - 1 == SHOP_GP) nb_shop_need[u][SC_WC] = 0;
        if (p->unitShop[u] - 1 == SHOP_POLICE) nb_shop_need[u][SC_WC] = 0;   // a victim's chair in a report room is not a guest's
        if (p->unitShop[u] - 1 == SHOP_HOSPITAL) nb_shop_need[u][SC_WC] = 0;   // (nb_hospital judges its toilets per ward)   // a patient's chair is not a guest's: nb_gp judges the patients' toilet
        nb_shop_can[u][SC_WC] = wcs >= (seats > 50 ? 3 : 2) && washing;
        s.seats += seats; s.guestWcs += wcs;
        nb_shop_can[u][SC_DISPLAY] = disp > 0 && !dispLost;
        for (int k = 0; k < dispLost; k++) nb_note(NF_BUG, "goods customers can't reach");
        nb_shop_need[u][SC_QUEUE] = tills > 0; nb_shop_can[u][SC_QUEUE] = tills > 0 && !queueBad;
        nb_shop_need[u][SC_AISLES] = selfService; nb_shop_can[u][SC_AISLES] = !cartBad;
        for (int k = 0; k < cartBad; k++) nb_note(NF_BUG, "a shelf with no room for two carts");
        nb_shop_need[u][SC_PAY] = selfService; nb_shop_need[u][SC_ENTER] = selfService;
        nb_shop_need[u][SC_BOTTLES] = bottles; nb_shop_can[u][SC_BOTTLES] = bottles && bottlesOk;
    }
    // ---- 2. each household / business, from the street ----
    for (int u = 1; u <= nu; u++) {
        nb_walk(p, u, WALK_ALL_EDGES);
        s.units++;
        int all = 1;
        for (int r = 1; r < p->nroom; r++) {
            if (p->room[r].unit != u || !p->room[r].cells) continue;
            int reached = 0;
            for (int z = 0; z < p->d && !reached; z++) for (int y = 0; y < p->h && !reached; y++) for (int x = 0; x < p->w && !reached; x++)
                if (p->c[z][y][x].room == r && nb_walked[z][y][x]) reached = 1;
            if (!reached) { all = 0; snprintf(m, sizeof m, "%s can't get into its own %s", p->unitPeople[u] ? "a household" : "the staff", rk_name(p->room[r].kind)); nb_note(NF_BUG, m); }
        }
        s.unitsHome += all;
        // a neighbour from another stairwell / group must not get into this group's shared parts
        memset(seen, 0, sizeof seen);
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            int r = p->c[z][y][x].room;
            if (!r || seen[r] || !nb_walked[z][y][x]) continue;
            const NbRoom *R = &p->room[r];
            if (R->unit == 0 && !R->pub && R->grp != p->unitGroup[u]) {
                seen[r] = 1; s.groupLeaks++;
                snprintf(m, sizeof m, "a neighbour from another entrance can get into a %s", rk_name(R->kind)); nb_note(NF_BUG, m);
            }
            if (R->unit > 0 && R->unit != u && !R->pub && !rk_open(R->kind)) {   // the neighbours' own rooms: their key, not ours
                seen[r] = 1; s.neighbourRooms++;
                snprintf(m, sizeof m, "a household can walk into the neighbours' %s", rk_name(R->kind)); nb_note(NF_BUG, m);
            }
        }
        if (!p->unitShop[u]) continue;
        int tillOk = 0;
        SHOP_THINGS(u, if (nb_has_cap(t, NKP_CAP_SELLING) && nb_walk_reaches_thing(t)) tillOk = 1; )
        nb_shop_can[u][SC_SELL] &= tillOk;
        // MAKE: anything that heats must stand in a room with a work surface (oven + table, fryer + counter)
        int heats = 0, makes = 0;
        for (int i = 0; i < p->nthing; i++) {
            const NbThing *t = &p->thing[i];
            int r = p->c[t->z][t->y][t->x].room;
            int k_ = r ? p->room[r].kind : 0;   // goods are made in the shop, the stockroom or the bakehouse (not the staff room)
            if (!r || p->room[r].unit != u || !(k_ == RK_STOCK || k_ == RK_BAKEHOUSE || k_ == RK_PROKITCHEN || p->room[r].pub) || !nb_has_cap(t, NK_CAP_HEAT_SOURCE)) continue;
            heats = 1;
            int room = nb_det[t->z][t->y][t->x];
            if (room && nb_cap_in_room(p, NK_CAP_FLAT_SURFACE, t->z, room)) makes = 1;
        }
        nb_shop_need[u][SC_MAKE] = heats; nb_shop_can[u][SC_MAKE] = makes;
        // STAFF: a business with no household living on top needs its own wc, water and a seat at a table
        if (!p->unitPeople[u]) {
            int wc = 0, water = 0, seat = 0;
            for (int i = 0; i < p->nthing; i++) {
                const NbThing *t = &p->thing[i];
                int r = p->c[t->z][t->y][t->x].room;
                int shared = r && p->room[r].unit == 0 && p->room[r].grp && p->room[r].grp == p->unitGroup[u];   // a mall's shared staff room
                if (!r || (p->room[r].unit != u && !shared) || p->room[r].pub || !nb_walk_reaches_thing(t)) continue;
                if (nb_has_cap(t, NKP_CAP_TOILET)) wc = 1;
                if (nb_has_cap(t, NK_CAP_WATER_SOURCE)) water = 1;
                if (t->kind == NB_FURN && t->type == NK_FURN_TABLE) {
                    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
                    for (int d = 0; d < 4; d++) { int j = pf_thing_at(p, t->x + dx[d], t->y + dy[d], t->z);
                        if (j >= 0 && p->thing[j].kind == NB_FURN && p->thing[j].type == NK_FURN_CHAIR) seat = 1; }
                }
            }
            nb_shop_need[u][SC_STAFF] = 1; nb_shop_can[u][SC_STAFF] = wc && water && seat;
            if (p->unitShop[u] - 1 == SHOP_PARK) nb_shop_need[u][SC_STAFF] = 0;   // nobody works there all day (the gardeners come from the depot)
        }
        // SERVE (a shop with guest seats and a kitchen): drinks on tap the keeper reaches, and food from
        // the kitchen to every guest table without passing through the toilets
        int drinks = 0, tables = 0, kitchenHeat = 0;
        for (int i = 0; i < p->nthing; i++) {
            const NbThing *t = &p->thing[i];
            int r = p->c[t->z][t->y][t->x].room;
            if (!r || p->room[r].unit != u) continue;
            if (p->room[r].pub && nb_has_cap(t, NKP_CAP_DRINKS) && nb_walk_reaches_thing(t)) drinks = 1;
            if (p->room[r].pub && t->kind == NB_FURN && t->type == NK_FURN_TABLE) tables++;
            if (p->room[r].kind == RK_PROKITCHEN && nb_has_cap(t, NK_CAP_HEAT_SOURCE)) kitchenHeat = 1;
        }
        if (tables && kitchenHeat) {
            memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
            for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
                int r = p->c[z][y][x].room;
                if (r && (p->room[r].kind == RK_WC || p->room[r].kind == RK_TOILETS)) nb_avoid[z][y][x] = 1;
            }
            for (int i = 0; i < p->nthing; i++) {
                const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
                if (!r || p->room[r].unit != u || p->room[r].kind != RK_PROKITCHEN || !nb_has_cap(t, NK_CAP_HEAT_SOURCE)) continue;
                static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
                for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, t->z)) nb_seed[t->z][y][x] = 1; }
            }
            nb_walk(p, u, WALK_SEEDED);
            int served = 0;
            SHOP_THINGS(u, if (t->kind == NB_FURN && t->type == NK_FURN_TABLE && nb_walk_reaches_thing(t)) served++; )
            nb_shop_need[u][SC_SERVE] = 1; nb_shop_can[u][SC_SERVE] = served == tables && drinks;
            if (served < tables) for (int k = 0; k < tables - served; k++) nb_note(NF_BUG, "a guest table the kitchen can't reach (without passing the wc)");
        }
        // ---- 3. deliveries: the shopkeeper's keys, from the back, never through the shop ----
        nb_walk(p, u, WALK_FROM_BACK);
        int deliver = 0;
        for (int r = 1; r < p->nroom && !deliver; r++) {
            if (p->room[r].unit != u || !(p->room[r].kind == RK_STOCK || p->room[r].kind == RK_BAKEHOUSE)) continue;
            for (int z = 0; z < p->d && !deliver; z++) for (int y = 0; y < p->h && !deliver; y++) for (int x = 0; x < p->w && !deliver; x++)
                if (p->c[z][y][x].room == r && nb_walked[z][y][x]) deliver = 1;
        }
        nb_shop_can[u][SC_DELIVER] = deliver;
    }
    // ---- 4. self-service: can goods leave without passing a till? (turnstiles one-way, till lanes closed) ----
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++)
        if (pf_oneway_door(&p->c[z][y][x]) || p->c[z][y][x].cell == NKP_CELL_FAREGATE) nb_avoid[z][y][x] = 1;   // this walk starts outside: a way-in door can't carry goods out
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i];
        if (!nb_has_cap(t, NKP_CAP_SELLING)) continue;
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, t->z)) nb_avoid[t->z][y][x] = 1; }
    }
    nb_walk(p, 0, WALK_NO_PAY);
    for (int u = 1; u <= nu; u++) {
        if (!nb_shop_need[u][SC_PAY]) continue;
        // walk out from the street without paying: reaching any goods = they can go back out the same way
        int leak = 0;
        SHOP_THINGS(u, if (nb_has_cap(t, NKP_CAP_DISPLAY) && nb_walk_reaches_thing(t)) leak++; )
        nb_shop_can[u][SC_PAY] = !leak;
    }
    // ENTER: the way in is the turnstiles, so from the street, with the till lanes shut but every
    // one-way door passable its own way (pf_step_ok), a customer must reach the goods
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i];
        if (!nb_has_cap(t, NKP_CAP_SELLING)) continue;
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, t->z)) nb_avoid[t->z][y][x] = 1; }
    }
    nb_walk(p, 0, WALK_NO_PAY);
    for (int u = 1; u <= nu; u++) {
        if (!nb_shop_need[u][SC_ENTER]) continue;
        int in = 0;
        SHOP_THINGS(u, if (nb_has_cap(t, NKP_CAP_DISPLAY) && nb_walk_reaches_thing(t)) in++; )
        nb_shop_can[u][SC_ENTER] = in > 0;
    }
    // ---- totals + findings ----
    for (int u = 1; u <= nu; u++) {
        if (!p->unitShop[u]) continue;
        s.shops++;
        for (int c = 0; c < SC_COUNT; c++) {
            if (!nb_shop_need[u][c]) continue;
            s.need[c]++; s.can[c] += nb_shop_can[u][c];
            if (!nb_shop_can[u][c]) { snprintf(m, sizeof m, "a %s can't %s", shop_name(p->unitShop[u] - 1), sc_fail(c)); nb_note(c == SC_STAFF ? NF_NORM : NF_BUG, m); }
        }
    }
#undef SHOP_THINGS
    return s;
}
#endif
