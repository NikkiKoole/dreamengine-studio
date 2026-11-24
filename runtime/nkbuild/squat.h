// nkbuild/squat.h — VACANCY: any building, aged. NOT shelf. Not a generator: a transform applied to a prefab
// any generator made, in five stages, so the second reading (dark.h) can say what each does to the street.
//   IN USE       as built
//   VACANT       leegstand: everyone gone, the loose furniture and the cars out (the fittings stay: toilets,
//                sinks, baths, taps, the stoves, counters, shelves and desks, nobody behind them), the shops
//                shut, the ground floor's outer windows boarded
//   BROKEN INTO  the door nobody watches forced (the night reading picks it, as a burglar would: unwatched,
//                unlit, round the back), the doors inside kicked open, two boards torn off at the back
//   SQUATTED     kraak: squatters take the rooms nearest the forced door, put their own lock on it, live in
//                one room (its boards off: a lit window again) and bring what made a squat a home in Dutch law
//                from 1971 until squatting became a crime in 2010: a bed, a table and a chair
//   ANTI-KRAAK   the owner's answer: a guardian lives in one room by the entrance (a mattress, a table, a
//                chair, its window unboarded), the building stays locked
// Checks: nb_squat (the squat holds: bed, table, chair, their own lock, their way in) and the usual ones;
// what changes is the night: the lit windows, who can get in, where you can sleep and hide.
#ifndef NKBUILD_SQUAT_H
#define NKBUILD_SQUAT_H
#include "row.h"
#include "norms.h"
#include "dark.h"

enum { VC_IN_USE, VC_VACANT, VC_BROKEN, VC_SQUAT, VC_ANTIKRAAK, VC_COUNT };
static const char *vc_name(int v) { static const char *n[] = { "in use", "vacant", "broken into", "squatted", "anti-kraak" }; return v >= 0 && v < VC_COUNT ? n[v] : "?"; }
static int vc_stage, vc_fx = -1, vc_fy = -1, vc_unit, vc_room, vc_boarded;   // (the cart's panel, the tests)

static int vc_fixture(int type) { return type == NK_FURN_TOILET || type == NK_FURN_SINK || type == NK_FURN_BATH || type == NK_FURN_SHOWER || type == NK_FURN_TAP ||
                                         type == NKP_FURN_WATER_MAIN ||   // the meter stays: the water company shuts it, a squatter opens it
                                         (nb_blocking(NB_FURN, type) && type != NKP_FURN_CAR && type != NKP_FURN_TENT && type != NKP_FURN_CRATE); }   // (a counter, a shelf: built in; they can split a room from the next)
static int vc_outside(const Prefab *p, int x, int y, int z) {   // open air: off the plan, or ground no room claims, or an open-air room
    if (!pf_in(p, x, y, z)) return 1;
    const NbCell *c = &p->c[z][y][x]; if (c->cell != NK_CELL_AIR) return 0;
    return !c->room || rk_outdoor(p->room[c->room].kind);
}
static int vc_exterior(const Prefab *p, int x, int y, int z, int *ox, int *oy) {   // a door or window with open air on one side and a room on the other
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int out = -1, in = 0;
    for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
        if (vc_outside(p, nx, ny, z)) { if (out < 0) out = d; }
        else if (pf_in(p, nx, ny, z) && p->c[z][ny][nx].room && p->c[z][ny][nx].cell == NK_CELL_AIR) in = 1; }
    if (out < 0 || !in) return 0;
    if (ox) { *ox = x + dx[out]; *oy = y + dy[out]; }
    return 1;
}
static void vc_unboard(Prefab *p, int r) {   // the boards off this room's windows
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int z = p->room[r].z;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { NbCell *c = &p->c[z][y][x];
        if (c->cell != NK_CELL_WALL || c->wallMat != NKP_MAT_BOARDS) continue;
        for (int d = 0; d < 4; d++) if (pf_in(p, x + dx[d], y + dy[d], z) && p->c[z][y + dy[d]][x + dx[d]].room == r) { c->wallMat = NK_MAT_GLASS; c->cell = NK_CELL_WINDOW; break; } }
}
// the room someone moves into: one with a window (boarded or not), 9 m2 or more, that `key` reaches from the
// street at night (any storey); the nearest to (x0, y0) on the ground, then the bigger. Falls back to any room.
static int vc_pick_room(Prefab *p, int key, int x0, int y0) {
    static int dist[NB_MAXROOM], area[NB_MAXROOM]; static uint8_t win[NB_MAXROOM], got[NB_MAXROOM];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int r = 0; r < p->nroom; r++) { dist[r] = 1 << 30; area[r] = 0; win[r] = got[r] = 0; }
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 23; nb_walk(p, key, WALK_ALL_EDGES); nb_hour = -1;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        const NbCell *c = &p->c[z][y][x];
        if ((c->cell == NK_CELL_WINDOW) || (c->cell == NK_CELL_WALL && c->wallMat == NKP_MAT_BOARDS))
            for (int d = 0; d < 4; d++) if (pf_in(p, x + dx[d], y + dy[d], z)) win[p->c[z][y + dy[d]][x + dx[d]].room] = 1;
        int r = c->room; if (!r) continue; area[r]++; if (nb_walked[z][y][x]) got[r] = 1;
        int k = abs(x - x0) + abs(y - y0) + 30 * z; if (k < dist[r]) dist[r] = k; }
    int best = 0, bd = 1 << 30;
    for (int pass = 0; pass < 2 && !best; pass++) for (int r = 1; r < p->nroom; r++) {
        const NbRoom *R = &p->room[r]; if (!got[r] || rk_outdoor(R->kind) || R->kind == RK_STAIR || R->kind == RK_WC || R->kind == RK_BATH || R->kind == RK_HALL || R->kind == RK_LOBBY) continue;
        if (!pass && (area[r] < 9 || !win[r])) continue;
        if (pass && area[r] < 4) continue;
        int d = dist[r] * 64 - (area[r] < 63 ? area[r] : 63);
        if (d < bd) { bd = d; best = r; } }
    return best;
}
static void vc_furnish(Prefab *p, int r, int beds) {   // a bed, a table, a chair (and the squat's camp stove)
    int z = p->room[r].z, x0 = p->w, y0 = p->h, x1 = 0, y1 = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[z][y][x].room == r) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    NbRng rng = { 977u * (unsigned)r + 13 };
    for (int k = 0; k < beds; k++) if (gal_place(p, &rng, r, z, x0, y0, x1, y1, NB_FURN, NKP_FURN_MATTRESS, PL_WALL, 0, 0) < 0) gal_place(p, &rng, r, z, x0, y0, x1, y1, NB_FURN, NKP_FURN_MATTRESS, PL_ANY, 0, 0);
    int mark = p->nthing; row_table(p, &rng, r, z, x0, y0, x1, y1, beds);
    int tab = 0, ch = 0; for (int i = mark; i < p->nthing; i++) { tab |= p->thing[i].type == NK_FURN_TABLE; ch |= p->thing[i].type == NK_FURN_CHAIR; }
    if (!tab || !ch) {   // a tight room: a table and a chair side by side wherever two free cells are, else wherever one is
        p->nthing = mark; tab = ch = 0;
        for (int y = y0; y <= y1 && !(tab && ch); y++) for (int x = x0; x < x1 && !(tab && ch); x++)
            if (gal_free(p, x, y, z, r) && gal_free(p, x + 1, y, z, r)) { pf_thing(p, NB_FURN, NK_FURN_TABLE, x, y, z); pf_thing(p, NB_FURN, NK_FURN_CHAIR, x + 1, y, z); tab = ch = 1; }
        for (int y = y0; y <= y1 && !(tab && ch); y++) for (int x = x0; x <= x1 && !(tab && ch); x++)
            if (gal_free(p, x, y, z, r)) { pf_thing(p, NB_FURN, tab ? NK_FURN_CHAIR : NK_FURN_TABLE, x, y, z); if (tab) ch = 1; else tab = 1; } }
    { int bed = 0; for (int i = 0; i < p->nthing; i++) if (p->thing[i].type == NKP_FURN_MATTRESS && p->c[p->thing[i].z][p->thing[i].y][p->thing[i].x].room == r) bed = 1;
      for (int y = y0; y <= y1 && !bed; y++) for (int x = x0; x <= x1 && !bed; x++) if (gal_free(p, x, y, z, r)) { pf_thing(p, NB_FURN, NKP_FURN_MATTRESS, x, y, z); bed = 1; } }
    if (beds > 1) gal_place(p, &rng, r, z, x0, y0, x1, y1, NB_FURN, NKP_FURN_CAMP_STOVE, PL_ANY, 0, 0);   // the gas is cut off
}

static void nb_vacate(Prefab *p, int stage) {
    vc_stage = stage; vc_fx = vc_fy = -1; vc_unit = vc_room = 0; vc_boarded = 0; nb_nobody = 0;
    if (stage <= VC_IN_USE || stage >= VC_COUNT) return;
    nb_nobody = 1;
    // ---- VACANT ----
    for (int u = 1; u <= p->nunit && u < 512; u++) p->unitPeople[u] = 0;
    for (int r = 1; r < p->nroom; r++) if (!rk_outdoor(p->room[r].kind)) p->room[r].pub = 0;   // nothing indoors is open to anyone (dark.h: an open room is a staffed one)
    { int n = 0; for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->kind != NB_FURN || vc_fixture(t->type)) p->thing[n++] = *t; } p->nthing = n; }
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        NbCell *c = &p->c[z][y][x];
        if (c->cell == NK_CELL_DOOR) c->flags &= ~NB_PUBLIC_HOURS;   // shut: the shop, the hall, the park gate
        if (z == 0 && c->cell == NK_CELL_WINDOW && vc_exterior(p, x, y, 0, 0, 0)) { c->cell = NK_CELL_WALL; c->wallMat = NKP_MAT_BOARDS; vc_boarded++; } }
    pf_finish(p);
    if (stage == VC_ANTIKRAAK) {
        int r = vc_pick_room(p, -3, p->entX, p->entY); if (!r) return;   // (-3: the owner's keys, every door)
        int u = p->room[r].unit; if (u <= 0) { u = ++p->nunit; p->room[r].unit = u; }
        p->unitPeople[u] = 1; p->unitShop[u] = 0; p->room[r].kind = RK_LIVING; p->room[r].pub = 0;
        vc_unit = u; vc_room = r; vc_unboard(p, r); vc_furnish(p, r, 1); pf_finish(p);
        return;
    }
    if (stage == VC_VACANT) return;
    // ---- BROKEN INTO: the burglar reads the night ----
    nb_dark(p);
    { int bx = -1, by = -1, bscore = 1 << 30;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR) continue;
          int ox, oy; if (!vc_exterior(p, x, y, 0, &ox, &oy)) continue;
          if (!(nb_darkmap[0][oy][ox] & DK_NIGHT)) continue;   // a door you can get to at night
          uint8_t f = nb_darkmap[0][oy][ox];
          int score = ((f & DK_WATCHED) ? 100000 : 0) + ((f & DK_LIT) ? 10000 : 0) + y;   // unwatched, unlit, round the back
          if (score < bscore) { bscore = score; bx = x; by = y; } }
      if (bx >= 0) { NbCell *c = &p->c[0][by][bx]; c->lock = 0; c->flags = 0; vc_fx = bx; vc_fy = by; } }
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {   // the doors inside kicked open
        NbCell *c = &p->c[z][y][x]; if (c->cell != NK_CELL_DOOR) continue;
        int out = 0; static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) if (vc_outside(p, x + dx[d], y + dy[d], z)) out = 1;
        if (!out) { c->lock = 0; c->flags &= ~NB_PUBLIC_HOURS; } }   // (a gate between two gardens isn't inside)
    { int torn = 0;   // two boards off, round the back
      for (int y = 0; y < p->h && torn < 2; y++) for (int x = 0; x < p->w && torn < 2; x++) { NbCell *c = &p->c[0][y][x];
          if (c->cell == NK_CELL_WALL && c->wallMat == NKP_MAT_BOARDS) { c->cell = NK_CELL_WINDOW; c->wallMat = NK_MAT_GLASS; c->flags = 0; torn++; } } }
    pf_finish(p);
    if (stage != VC_SQUAT || vc_fx < 0) return;
    // ---- SQUATTED ----
    int r = vc_pick_room(p, 0, vc_fx, vc_fy); if (!r) return;   // what a stranger reaches through the forced door
    int u = p->room[r].unit; if (u <= 0) { u = ++p->nunit; p->room[r].unit = u; }
    p->unitPeople[u] = 3; p->unitShop[u] = 0; p->room[r].kind = RK_LIVING; p->room[r].pub = 0;
    vc_unit = u; vc_room = r;
    p->c[0][vc_fy][vc_fx].lock = u;   // their own lock on the door they forced
    vc_unboard(p, r); vc_furnish(p, r, 3); pf_finish(p);
}

// ---------- SQUAT norms (a squatted building): does the squat hold? From 1971 (the Hoge Raad) a squat with a
// bed, a table and a chair in it was a home: no eviction without a court. Squatting is a crime since 2010. ----------
//   BED, TABLE, CHAIR  in the room they live in;   LOCK  their own lock on the door they came in by;
//   IN                 they reach their room from the street with their key
enum { SQ_BED, SQ_TABLE, SQ_CHAIR, SQ_LOCK, SQ_IN, SQ_COUNT };
static const char *sq_name(int c) { static const char *n[] = { "bed", "table", "chair", "own lock", "way in" }; return n[c]; }
typedef struct { int squats, can[SQ_COUNT], need[SQ_COUNT]; } NbSquatScore;
static NbSquatScore nb_squat(const Prefab *p) {
    NbSquatScore s = { 0 };
    if (vc_stage != VC_SQUAT || !vc_room) return s;
    s.squats = 1; for (int c = 0; c < SQ_COUNT; c++) s.need[c] = 1;
    int r = vc_room, u = vc_unit;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (p->c[t->z][t->y][t->x].room != r) continue;
        if (t->type == NKP_FURN_MATTRESS || t->type == NK_FURN_PLANK_BED || t->type == NK_FURN_DOUBLE_BED) s.can[SQ_BED] = 1;
        if (t->type == NK_FURN_TABLE) s.can[SQ_TABLE] = 1; if (t->type == NK_FURN_CHAIR) s.can[SQ_CHAIR] = 1; }
    s.can[SQ_LOCK] = vc_fx >= 0 && p->c[0][vc_fy][vc_fx].lock == u;
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 23; nb_walk(p, u, WALK_ALL_EDGES); nb_hour = -1;
    s.can[SQ_IN] = of_room_reached(p, r);
    for (int c = 0; c < SQ_COUNT; c++) if (!s.can[c]) { char m[64]; snprintf(m, sizeof m, "the squat: no %s", sq_name(c)); nb_note(NF_NORM, m); }
    return s;
}
#endif
