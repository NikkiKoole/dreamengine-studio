// nkbuild/norms.h — WORKPLACE NORMS: is this a decent place to work? NOT shelf (nk-build bench only).
//
// A BUG is the generator's mistake; a NORM is the building breaking a rule on purpose or by neglect
// (the sweatshop is built to break them). Applied to every room where people work all day
// (rk_workplace: the sewing room, the cutting room, a factory's work hall). Close to the Dutch
// Arbobesluit / Bouwbesluit of the 1990s, simplified:
//   SPACE    at least 5 m2 of room per worker (the rule here, simplified: not the letter of the law)
//   WC       a toilet for every 15 workers, that they can reach
//   LIGHT    workers near daylight: a glass window for every 4 workers in the room (boarded ones don't count)
//   ESCAPE   10 or more workers in a building: every workroom reaches 2 different exits to outside
//            fleeing a fire (no keys: only unlocked doors and panic bars, NB_ESCAPE), and no single
//            door whose blocking leaves it with no way out (two INDEPENDENT routes)
//   SLEEP    nobody sleeps at the workplace (no bed or mattress in a business's rooms)
// (A place to eat is access.h's STAFF check, which counts as a norm too.)
// Workers = the places of the work stations in the room: a sewing machine 1, a cutting table 2, an
// iron 1, a navkit workshop 1 (its crafter).
#ifndef NKBUILD_NORMS_H
#define NKBUILD_NORMS_H
#include "access.h"

enum { NC_SPACE, NC_WC, NC_LIGHT, NC_ESCAPE, NC_SLEEP, NC_COUNT };
static const char *nc_name(int c) { static const char *n[] = { "space", "toilets", "daylight", "escape", "no sleeping" }; return n[c]; }
typedef struct { int rooms, workers, can[NC_COUNT], need[NC_COUNT]; } NbNormScore;

static int nb_station_places(const NbThing *t) {
    if (t->kind != NB_FURN) return 0;
    return t->type == NKP_FURN_SEWING_MACHINE ? 1 : t->type == NKP_FURN_CUTTING_TABLE ? 2 : t->type == NKP_FURN_IRON ? 1 : 0;
}
// is this door an exit to the outside (one side is open ground outside the building)?
static int nb_is_exit(const Prefab *p, int x, int y, int z) {
    if (p->c[z][y][x].cell != NK_CELL_DOOR || z != 0) return 0;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
        if (!pf_in(p, nx, ny, z)) return 1;
        const NbCell *c = &p->c[z][ny][nx];
        if (c->cell == NK_CELL_AIR && (!c->room || rk_outdoor(p->room[c->room].kind))) return 1; }
    return 0;
}
// flee from room r with door (bx,by,bz) blocked (bx < 0: none); count the exits reached
static int nb_escape_exits(const Prefab *p, int r, int bx, int by, int bz) {
    memset(nb_seed, 0, sizeof nb_seed); memset(nb_avoid, 0, sizeof nb_avoid);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++)
        if (p->c[z][y][x].room == r && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1;
    if (bx >= 0) nb_avoid[bz][by][bx] = 1;
    nb_walk(p, -1, WALK_SEEDED);
    int n = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_walked[0][y][x] && nb_is_exit(p, x, y, 0)) n++;
    return n;
}

static NbNormScore nb_norms(const Prefab *p) {
    NbNormScore s = { 0 };
    char m[96];
    // the businesses' workers, all their workrooms together (for the toilets and the escape threshold)
    static int places[NB_MAXROOM], area[NB_MAXROOM], light[NB_MAXROOM];
    memset(places, 0, sizeof places); memset(area, 0, sizeof area); memset(light, 0, sizeof light);
    for (int i = 0; i < p->nthing; i++) { int r = p->c[p->thing[i].z][p->thing[i].y][p->thing[i].x].room; if (r) places[r] += nb_station_places(&p->thing[i]); }
    for (int i = 0; i < p->nworks; i++) { int r = p->c[p->works[i].z][p->works[i].y][p->works[i].x].room;
        if (!r) { char t; (void)t; const NkWsTemplate *T = &NK_WS_TEMPLATE[p->works[i].type];
            for (int ty = 0; ty < T->h && !r; ty++) for (int tx = 0; tx < T->w && !r; tx++) r = p->c[p->works[i].z][p->works[i].y + ty][p->works[i].x + tx].room; }
        if (r) places[r]++; }
    static uint8_t winSeen[NB_Z][NB_H][NB_W]; memset(winSeen, 0, sizeof winSeen);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room; if (!r) continue;
        area[r]++;
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
            if (pf_in(p, nx, ny, z) && p->c[z][ny][nx].cell == NK_CELL_WINDOW && p->c[z][ny][nx].wallMat == NK_MAT_GLASS && !winSeen[z][ny][nx]) { winSeen[z][ny][nx] = 1; light[r]++; } }
    }
    int nu = p->nunit < 511 ? p->nunit : 511;
    for (int u = 1; u <= nu; u++) {
        if (p->unitPeople[u]) continue;   // homes are judged by caps.h
        int workers = 0, rooms = 0;
        for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && rk_workplace(p->room[r].kind) && p->room[r].cells) { workers += places[r]; rooms++; }
        if (!rooms || !workers) continue;
        s.workers += workers; s.rooms += rooms;
        // SPACE, LIGHT per workroom
        int spaceOk = 1, lightOk = 1;
        for (int r = 1; r < p->nroom; r++) {
            if (p->room[r].unit != u || !rk_workplace(p->room[r].kind) || !places[r]) continue;
            if (area[r] < 5 * places[r]) { spaceOk = 0; snprintf(m, sizeof m, "%s: %d workers in %d m2 (5 m2 each)", rk_name(p->room[r].kind), places[r], area[r]); nb_note(NF_NORM, m); }
            int want = (places[r] + 3) / 4;
            if (light[r] < want) { lightOk = 0; snprintf(m, sizeof m, "%s: %d windows for %d workers (%d needed)", rk_name(p->room[r].kind), light[r], places[r], want); nb_note(NF_NORM, m); }
        }
        s.need[NC_SPACE]++; s.can[NC_SPACE] += spaceOk;
        s.need[NC_LIGHT]++; s.can[NC_LIGHT] += lightOk;
        // WC: the business's toilets its staff reach
        nb_walk(p, u, WALK_ALL_EDGES);
        int wcs = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            if (r && p->room[r].unit == u && nb_has_cap(t, NKP_CAP_TOILET) && nb_walk_reaches_thing(t)) wcs++; }
        int wcNeed = (workers + 14) / 15;
        s.need[NC_WC]++; s.can[NC_WC] += wcs >= wcNeed;
        if (wcs < wcNeed) { snprintf(m, sizeof m, "%d toilet%s for %d workers (%d needed)", wcs, wcs == 1 ? "" : "s", workers, wcNeed); nb_note(NF_NORM, m); }
        // SLEEP: a bed or mattress anywhere in the business's rooms
        int sleeps = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            if (r && p->room[r].unit == u && nb_has_cap(t, NK_CAP_SLEEPING)) sleeps += nb_has_cap(t, NK_CAP_SLEEPING); }
        s.need[NC_SLEEP]++; s.can[NC_SLEEP] += !sleeps;
        if (sleeps) { snprintf(m, sizeof m, "people sleep at the workplace (%d place%s)", sleeps, sleeps == 1 ? "" : "s"); nb_note(NF_NORM, m); }
        // ESCAPE: 10+ workers -> every workroom has 2 exits, and no single door cuts it off
        if (workers >= 10) {
            int ok = 1;
            for (int r = 1; r < p->nroom && ok; r++) {
                if (p->room[r].unit != u || !rk_workplace(p->room[r].kind) || !p->room[r].cells) continue;
                int exits = nb_escape_exits(p, r, -1, 0, 0);
                if (exits < 2) { ok = 0; snprintf(m, sizeof m, "%s: %d way%s out in a fire (2 needed)", rk_name(p->room[r].kind), exits, exits == 1 ? "" : "s"); nb_note(NF_NORM, m); break; }
                // every inside door on the way: block it, is there still a way out?
                static uint8_t onWay[NB_Z][NB_H][NB_W]; memcpy(onWay, nb_walked, sizeof onWay);
                for (int z = 0; z < p->d && ok; z++) for (int y = 0; y < p->h && ok; y++) for (int x = 0; x < p->w && ok; x++) {
                    if (!onWay[z][y][x] || p->c[z][y][x].cell != NK_CELL_DOOR || nb_is_exit(p, x, y, z)) continue;
                    if (!nb_escape_exits(p, r, x, y, z)) { ok = 0; snprintf(m, sizeof m, "%s: both ways out pass the same door", rk_name(p->room[r].kind)); nb_note(NF_NORM, m); }
                }
            }
            s.need[NC_ESCAPE]++; s.can[NC_ESCAPE] += ok;
        }
    }
    return s;
}
#endif
