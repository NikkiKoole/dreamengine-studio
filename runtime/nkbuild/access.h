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
enum { WALK_ALL_EDGES, WALK_FROM_BACK };   // FROM_BACK also keeps out of public rooms (no stock through the customers)

static int nb_door_open_for(const NbCell *c, int key) {
    if (c->cell != NK_CELL_DOOR) return 1;
    if (c->lock == 0 || (c->flags & NB_PUBLIC_HOURS)) return 1;
    if (key <= 0) return 0;
    return c->lock == key || c->lock == NB_BLDKEY;
}
// key: 0 = stranger, else a unit id (holds its own key + the building key)
static void nb_walk(const Prefab *p, int key, int from) {
    static int16_t qx[NB_W * NB_H * NB_Z], qy[NB_W * NB_H * NB_Z]; static int8_t qz[NB_W * NB_H * NB_Z];
    memset(nb_walked, 0, sizeof nb_walked);
    int head = 0, tail = 0;
#define NW_PUSH(X, Y, Z) do { if (pf_in(p, X, Y, Z) && !nb_walked[Z][Y][X] && pf_walkable(p, X, Y, Z) && \
        nb_door_open_for(&p->c[Z][Y][X], key) && !(from == WALK_FROM_BACK && p->c[Z][Y][X].room && p->room[p->c[Z][Y][X].room].pub)) { nb_walked[Z][Y][X] = 1; qx[tail] = X; qy[tail] = Y; qz[tail++] = Z; } } while (0)
    if (from == WALK_FROM_BACK) for (int x = 0; x < p->w; x++) NW_PUSH(x, 0, 0);   // the alley
    else {
        for (int x = 0; x < p->w; x++) { NW_PUSH(x, p->h - 1, 0); NW_PUSH(x, 0, 0); }
        for (int y = 0; y < p->h; y++) { NW_PUSH(0, y, 0); NW_PUSH(p->w - 1, y, 0); }
    }
    while (head < tail) {
        int x = qx[head], y = qy[head], z = qz[head++];
        int c = p->c[z][y][x].cell;
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) NW_PUSH(x + dx[d], y + dy[d], z);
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

enum { SC_SELL, SC_DISPLAY, SC_DELIVER, SC_MAKE, SC_COUNT };
static const char *sc_name(int c) { static const char *n[] = { "sell", "display", "deliveries", "make" }; return n[c]; }
typedef struct {
    int strangerRooms;            // private rooms a stranger can walk into (should be 0)
    int units, unitsHome;         // households that reach every room they own
    int shops, can[SC_COUNT], needMake;
} NbAccessScore;
static uint8_t nb_shop_can[512][SC_COUNT];

// run AFTER nb_judge() and nb_homes() (needs detected rooms; adds findings)
static NbAccessScore nb_access(const Prefab *p) {
    NbAccessScore s = { 0 };
    char m[96];
    static uint8_t seen[NB_MAXROOM];
    // 1. the stranger
    nb_walk(p, 0, WALK_ALL_EDGES);
    memset(seen, 0, sizeof seen);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room;
        if (!r || seen[r] || !nb_walked[z][y][x]) continue;
        const NbRoom *R = &p->room[r];
        if (R->unit > 0 && !R->pub) {
            seen[r] = 1; s.strangerRooms++;
            snprintf(m, sizeof m, "a stranger can walk into a %s", rk_name(R->kind)); nb_note(NF_BUG, m);
        }
    }
    // shops: SELL needs a stranger at the till (checked now, while the stranger's walk is in nb_walked)
    int nu = p->nunit < 511 ? p->nunit : 511;
    memset(nb_shop_can, 0, sizeof nb_shop_can);
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i];
        int r = p->c[t->z][t->y][t->x].room;
        if (r && p->room[r].pub && nb_has_cap(t, NKP_CAP_SELLING) && nb_walk_reaches_thing(t)) nb_shop_can[p->room[r].unit][SC_SELL] = 1;
    }
    // 2. each household, from the street
    for (int u = 1; u <= nu; u++) {
        nb_walk(p, u, WALK_ALL_EDGES);
        s.units++;
        int all = 1;
        for (int r = 1; r < p->nroom; r++) {
            if (p->room[r].unit != u || !p->room[r].cells) continue;
            int reached = 0;
            for (int z = 0; z < p->d && !reached; z++) for (int y = 0; y < p->h && !reached; y++) for (int x = 0; x < p->w && !reached; x++)
                if (p->c[z][y][x].room == r && nb_walked[z][y][x]) reached = 1;
            if (!reached) { all = 0; snprintf(m, sizeof m, "a household can't get into its own %s", rk_name(p->room[r].kind)); nb_note(NF_BUG, m); }
        }
        s.unitsHome += all;
        if (!p->unitShop[u]) continue;
        // the shopkeeper must reach the till too (and its DISPLAY goods are out where customers are)
        int tillOk = 0, display = 0;
        for (int i = 0; i < p->nthing; i++) {
            const NbThing *t = &p->thing[i];
            int r = p->c[t->z][t->y][t->x].room;
            if (!r || p->room[r].unit != u || !p->room[r].pub) continue;
            if (nb_has_cap(t, NKP_CAP_SELLING) && nb_walk_reaches_thing(t)) tillOk = 1;
            if (nb_has_cap(t, NKP_CAP_DISPLAY)) display = 1;
        }
        nb_shop_can[u][SC_SELL] &= tillOk;
        nb_shop_can[u][SC_DISPLAY] = display;
        // MAKE: anything that heats must stand in a room with a work surface (oven + table, fryer + counter)
        int heats = 0, makes = 0;
        for (int i = 0; i < p->nthing; i++) {
            const NbThing *t = &p->thing[i];
            int r = p->c[t->z][t->y][t->x].room;
            if (!r || p->room[r].unit != u || !(rk_work(p->room[r].kind) || p->room[r].pub) || !nb_has_cap(t, NK_CAP_HEAT_SOURCE)) continue;
            heats = 1;
            int room = nb_det[t->z][t->y][t->x];
            if (room && nb_cap_in_room(p, NK_CAP_FLAT_SURFACE, t->z, room)) makes = 1;
        }
        nb_shop_can[u][SC_MAKE] = heats ? makes : 1;
        // 3. deliveries: the shopkeeper's keys, from the alley at the back, to a stockroom/bakehouse
        nb_walk(p, u, WALK_FROM_BACK);
        int deliver = 0;
        for (int r = 1; r < p->nroom && !deliver; r++) {
            if (p->room[r].unit != u || !(p->room[r].kind == RK_STOCK || p->room[r].kind == RK_BAKEHOUSE)) continue;
            for (int z = 0; z < p->d && !deliver; z++) for (int y = 0; y < p->h && !deliver; y++) for (int x = 0; x < p->w && !deliver; x++)
                if (p->c[z][y][x].room == r && nb_walked[z][y][x]) deliver = 1;
        }
        nb_shop_can[u][SC_DELIVER] = deliver;
        s.shops++; s.needMake += heats;
        for (int c = 0; c < SC_COUNT; c++) {
            s.can[c] += nb_shop_can[u][c];
            if (!nb_shop_can[u][c]) {
                snprintf(m, sizeof m, "a %s can't %s", shop_name(p->unitShop[u] - 1),
                         c == SC_SELL ? "sell (no till both sides reach)" : c == SC_DISPLAY ? "show its goods" :
                         c == SC_DELIVER ? "take deliveries at the back" : "make its goods (heat + surface)");
                nb_note(NF_BUG, m);
            }
        }
    }
    return s;
}
#endif
