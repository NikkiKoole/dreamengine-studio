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
// iron 1, a desk 1 (in an office floor), a navkit workshop 1 (its crafter).
// A business building's toilets are shared (unit 0, the tenants' group): they count for every firm of the
// group here, and nb_office checks there are enough of them per floor.
#ifndef NKBUILD_NORMS_H
#define NKBUILD_NORMS_H
#include "access.h"

enum { NC_SPACE, NC_WC, NC_LIGHT, NC_ESCAPE, NC_SLEEP, NC_COUNT };
static const char *nc_name(int c) { static const char *n[] = { "space", "toilets", "daylight", "escape", "no sleeping" }; return n[c]; }
typedef struct { int rooms, workers, can[NC_COUNT], need[NC_COUNT]; } NbNormScore;

static int nb_station_places(const NbThing *t) {
    if (t->kind != NB_FURN) return 0;
    return t->type == NKP_FURN_SEWING_MACHINE ? 1 : t->type == NKP_FURN_CUTTING_TABLE ? 2 : t->type == NKP_FURN_IRON ? 1 : t->type == NKP_FURN_DESK ? 1 : 0;
}
// is this door an exit to the outside (one side is open ground outside the building)?
static int nb_is_exit(const Prefab *p, int x, int y, int z) {
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    if (p->c[z][y][x].cell != NK_CELL_DOOR) return 0;
    if (z != 0) {   // upstairs only a door onto a STOOP (it runs down to the street) is a way out
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, z) && p->c[z][ny][nx].room && p->room[p->c[z][ny][nx].room].kind == RK_STOOP) return 1; }
        return 0;
    }
    for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
        if (!pf_in(p, nx, ny, z)) return 1;
        const NbCell *c = &p->c[z][ny][nx];
        if (c->cell == NK_CELL_AIR && (!c->room || rk_outdoor(p->room[c->room].kind))) return 1; }
    return 0;
}
// is (x,y,z) a door of room r (one of its sides is a cell of r)?
static int nb_door_of(const Prefab *p, int r, int x, int y, int z) {
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, z) && p->c[z][ny][nx].room == r) return 1; }
    return 0;
}
// flee from room r with door (bx,by,bz) blocked (bx < 0: none); count the exits reached
static int nb_escape_exits(const Prefab *p, int r, int bx, int by, int bz) {
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++)
        if (p->c[z][y][x].room == r && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1;
    if (bx >= 0) nb_avoid[bz][by][bx] = 1;
    nb_walk(p, -1, WALK_SEEDED);
    int n = 0;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_walked[z][y][x] && nb_is_exit(p, x, y, z)) n++;
    return n;
}

// TWO INDEPENDENT WAYS OUT for every room r with want[r]: it reaches 2+ exits fleeing a fire (no keys:
// unlocked doors, panic bars, staff release), and no single door cuts it off. Fast: the walk is
// symmetric, so per door on any room's way ONE walk out from the exits (with that door blocked) answers
// for every room at once. skipOwn: a leaf room's own doors are exempt (a cell's door, a dormitory's off its corridor; a corridor's never); shopOpen: a shop's own
// doors count as open (its shutter is up while it trades). Returns the first failing room (0 = none),
// *why 1 = fewer than 2 exits (*n of them), 2 = both ways out pass one door.
// circulation: rooms people pass through on their way out. Never exempt from "two independent ways"
static int rk_circulation(int k) { return k == RK_HALL || k == RK_LOBBY || k == RK_GALLERY || k == RK_STAIR || k == RK_ARCADE || k == RK_CONCOURSE ||
                                          k == RK_BRIDGE || k == RK_FOYER || k == RK_SERVICE || k == RK_STREET || k == RK_WALLWALK || k == RK_CELLBLOCK; }
static int nb_escape_rooms(const Prefab *p, const uint8_t *want, int skipOwn, int shopOpen, int *why, int *n) {
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    static uint8_t onWayAll[NB_Z][NB_H][NB_W]; memset(onWayAll, 0, sizeof onWayAll[0] * p->d);
    static int16_t sx[NB_W * NB_H * 4], sy[NB_W * NB_H * 4], sr[NB_W * NB_H * 4]; static int8_t sz[NB_W * NB_H * 4]; int ns = 0;
    *why = 0; *n = 0;
    for (int r = 1; r < p->nroom; r++) {
        if (!want[r] || !p->room[r].cells) continue;
        int own = shopOpen && p->room[r].kind == RK_SHOP;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            const NbCell *c = &p->c[z][y][x];
            if (c->room == r && pf_walkable(p, x, y, z)) { nb_seed[z][y][x] = 1; if (ns < NB_W * NB_H * 4) { sx[ns] = x; sy[ns] = y; sz[ns] = z; sr[ns++] = r; } }
            if (own && c->cell == NK_CELL_DOOR && nb_door_of(p, r, x, y, z))
                for (int d = 0; d < 4; d++) { int bx = x + dx[d], by = y + dy[d];
                    if (pf_in(p, bx, by, z) && p->c[z][by][bx].room != r && pf_walkable(p, bx, by, z)) { nb_seed[z][by][bx] = 1;
                        if (ns < NB_W * NB_H * 4) { sx[ns] = bx; sy[ns] = by; sz[ns] = z; sr[ns++] = r; } } }
        }
        nb_walk(p, -1, WALK_SEEDED);
        int k = 0; for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_walked[z][y][x] && nb_is_exit(p, x, y, z)) k++;
        if (k < 2) { *why = 1; *n = k; return r; }
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++)
            if (nb_walked[z][y][x] && p->c[z][y][x].cell == NK_CELL_DOOR && !nb_is_exit(p, x, y, z)) onWayAll[z][y][x] = 1;
    }
    // a DEAD-END room (every door of it leads to one and the same place, and it isn't asked about) can't lie on
    // anyone else's way out: blocking its own door cuts off only itself, so that door needs no walk
    static int nbr[NB_MAXROOM][4]; static uint8_t nn[NB_MAXROOM], multi[NB_MAXROOM], leaf[NB_MAXROOM];
    for (int r = 0; r < p->nroom; r++) { nn[r] = 0; multi[r] = 0; leaf[r] = 0; }
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        if (p->c[z][y][x].cell != NK_CELL_DOOR) continue;
        int side[4], ns2 = 0;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_walkable(p, nx, ny, z) || (pf_in(p, nx, ny, z) && p->c[z][ny][nx].cell == NK_CELL_DOOR)) continue;
            int q = pf_in(p, nx, ny, z) ? p->c[z][ny][nx].room : 0;
            if (!q && z > 0) continue;   // a room-less cell upstairs is a gap in the plan, not the way out
            side[ns2++] = q; }
        for (int i = 0; i < ns2; i++) for (int j = 0; j < ns2; j++) { int a = side[i], b = side[j]; if (a == b || !a) continue;
            int seen = 0; for (int k = 0; k < nn[a]; k++) if (nbr[a][k] == b) seen = 1;
            if (!seen && nn[a] < 4) nbr[a][nn[a]++] = b; }
    }
    for (int r = 1; r < p->nroom; r++) multi[r] = nn[r] >= 2;
    for (int r = 1; r < p->nroom; r++) { int onward = 0;   // a LEAF: at most one of the places its doors lead is a way on (the rest are dead ends: its washroom)
        for (int k = 0; k < nn[r]; k++) { int q = nbr[r][k]; if (!q || multi[q]) onward++; }
        leaf[r] = onward <= 1 && !rk_circulation(p->room[r].kind); }
    static uint8_t out[NB_MAXROOM];
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        if (!onWayAll[z][y][x]) continue;
        int deadEnd = 0;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, z)) continue; int r = p->c[z][ny][nx].room;
            if (r && !want[r] && !multi[r] && nn[r] && !rk_circulation(p->room[r].kind)) deadEnd = 1; }   // (a stair goes on by its ramps: never a dead end)
        if (deadEnd) continue;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        for (int ez = 0; ez < p->d; ez++) for (int ey = 0; ey < p->h; ey++) for (int ex = 0; ex < p->w; ex++)
            if (nb_is_exit(p, ex, ey, ez) && nb_door_open_for(p, ex, ey, ez, -1)) nb_seed[ez][ey][ex] = 1;
        nb_avoid[z][y][x] = 1;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];   // the whole doorway: a double door is one way, not two
            for (int k = 0; k < 3 && pf_in(p, nx, ny, z) && p->c[z][ny][nx].cell == NK_CELL_DOOR; k++, nx += dx[d], ny += dy[d]) nb_avoid[z][ny][nx] = 1; }
        nb_walk(p, -1, WALK_SEEDED);
        memset(out, 0, sizeof out);
        for (int i = 0; i < ns; i++) if (nb_walked[sz[i]][sy[i]][sx[i]]) out[sr[i]] = 1;
        for (int r = 1; r < p->nroom; r++) if (want[r] && p->room[r].cells && !out[r] && !(skipOwn && leaf[r] && nb_door_of(p, r, x, y, z))) { *why = 2; return r; }   // (skipOwn: only a leaf room's own door, a cell's; never a corridor's)
    }
    return 0;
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
    static uint8_t winSeen[NB_Z][NB_H][NB_W]; memset(winSeen, 0, sizeof winSeen[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room; if (!r) continue;
        area[r]++;
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
            if (pf_in(p, nx, ny, z) && p->c[z][ny][nx].cell == NK_CELL_WINDOW && p->c[z][ny][nx].wallMat == NK_MAT_GLASS && !winSeen[z][ny][nx]) { winSeen[z][ny][nx] = 1; light[r]++; } }
    }
    int nu = p->nunit < 511 ? p->nunit : 511;
    for (int u = 1; u <= nu; u++) {
        if (p->unitPeople[u] || shop_sleeps(p->unitShop[u] - 1)) continue;   // homes: caps.h; a shelter: nb_shelter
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
        // WC: the business's toilets its staff reach (its own, or its group's shared ones)
        nb_walk(p, u, WALK_ALL_EDGES);
        int wcs = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            int shared = r && p->room[r].unit == 0 && p->room[r].grp && p->room[r].grp == p->unitGroup[u] && !p->room[r].pub;
            if (r && (p->room[r].unit == u || shared) && nb_has_cap(t, NKP_CAP_TOILET) && nb_walk_reaches_thing(t)) wcs++; }
        int wcNeed = (workers + 14) / 15;
        s.need[NC_WC]++; s.can[NC_WC] += wcs >= wcNeed;
        if (wcs < wcNeed) { snprintf(m, sizeof m, "%d toilet%s for %d workers (%d needed)", wcs, wcs == 1 ? "" : "s", workers, wcNeed); nb_note(NF_NORM, m); }
        // SLEEP: a bed or mattress anywhere in the business's rooms (a cell's plank bed is the detainee's, not a worker's)
        int sleeps = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            if (r && p->room[r].unit == u && p->room[r].kind != RK_CELL && nb_has_cap(t, NK_CAP_SLEEPING)) sleeps += nb_has_cap(t, NK_CAP_SLEEPING); }
        s.need[NC_SLEEP]++; s.can[NC_SLEEP] += !sleeps;
        if (sleeps) { snprintf(m, sizeof m, "people sleep at the workplace (%d place%s)", sleeps, sleeps == 1 ? "" : "s"); nb_note(NF_NORM, m); }
        // ESCAPE: 10+ workers -> every workroom has 2 exits, and no single door cuts it off
        if (workers >= 10 && p->unitShop[u] != SHOP_FIRM + 1) {   // (a firm in a business building: nb_office, DOORS + ESCAPE)
            static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
            for (int r = 1; r < p->nroom; r++) want[r] = p->room[r].unit == u && rk_workplace(p->room[r].kind);
            int why, n, bad = nb_escape_rooms(p, want, 0, 0, &why, &n), ok = !bad;
            if (why == 1) { snprintf(m, sizeof m, "%s: %d way%s out in a fire (2 needed)", rk_name(p->room[bad].kind), n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
            if (why == 2) { snprintf(m, sizeof m, "%s: both ways out pass the same door", rk_name(p->room[bad].kind)); nb_note(NF_NORM, m); }
            s.need[NC_ESCAPE]++; s.can[NC_ESCAPE] += ok;
        }
    }
    return s;
}
// ---------- CAMPING norms: for every pitch household (unitCamp), simplified Dutch camping rules ----------
//   SLEEP     the household has its beds (tents sleep 2, caravans their beds)
//   WATER     a tap within 25 m walking from the pitch
//   POWER     a caravan pitch within cable reach (3 m) of an electricity post
//   SANITARY  a sanitary block within 100 m walking, and enough of them: a toilet per 10 pitches, a
//             shower per 15, a washing-up sink per 20 (the whole site)
//   FIRE      3 m of open ground between the tents/caravans of different pitches
//   ENGINE    a fire engine (3 x 3 cells, no hedges, buildings or parked cars) gets from the street to
//             within hose length (20 m walking) of every tent and caravan door
enum { CC_SLEEP, CC_WATER, CC_POWER, CC_SANITARY, CC_FIRE, CC_ENGINE, CC_COUNT };
static const char *cc_name(int c) { static const char *n[] = { "beds", "water", "power", "sanitary", "fire gaps", "fire engine" }; return n[c]; }
typedef struct { int pitches, toilets, showers, sinks, can[CC_COUNT], need[CC_COUNT]; } NbCampScore;

static int16_t nb_dist[NB_H][NB_W];
// walking distance on the ground floor from every cell with seed[y][x], over walkable cells
static void nb_ground_dist(const Prefab *p, uint8_t seed[NB_H][NB_W], int maxd) {
    static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, t = 0;
    for (int y = 0; y < NB_H; y++) for (int x = 0; x < NB_W; x++) nb_dist[y][x] = -1;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (seed[y][x]) { nb_dist[y][x] = 0; qx[t] = x; qy[t++] = y; }
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    while (h < t) {
        int x = qx[h], y = qy[h++];
        if (nb_dist[y][x] >= maxd) continue;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
            if (nx < 0 || ny < 0 || nx >= p->w || ny >= p->h || nb_dist[ny][nx] >= 0 || !pf_walkable(p, nx, ny, 0)) continue;
            nb_dist[ny][nx] = nb_dist[y][x] + 1; qx[t] = nx; qy[t++] = ny; }
    }
}
// the nearest distance from any cell of unit u's pitch (or a cell next to it) in nb_dist; -1 if none
static int nb_pitch_dist(const Prefab *p, int u) {
    int best = -1;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[0][y][x].room; if (!r || p->room[r].unit != u || p->room[r].kind != RK_PITCH) continue;
        static const int dx[] = { 0, 1, -1, 0, 0 }, dy[] = { 0, 0, 0, 1, -1 };
        for (int d = 0; d < 5; d++) { int nx = x + dx[d], ny = y + dy[d];
            if (nx >= 0 && ny >= 0 && nx < p->w && ny < p->h && nb_dist[ny][nx] >= 0 && (best < 0 || nb_dist[ny][nx] < best)) best = nb_dist[ny][nx]; }
    }
    return best;
}
static int nb_engine_ok(const Prefab *p, int x, int y) {   // a 3 x 3 vehicle can stand centred here
    for (int oy = -1; oy <= 1; oy++) for (int ox = -1; ox <= 1; ox++) {
        int cx = x + ox, cy = y + oy;
        if (cx < 0 || cy < 0 || cx >= p->w || cy >= p->h) return 0;
        const NbCell *c = &p->c[0][cy][cx];
        if (!pf_walkable(p, cx, cy, 0) || c->cell == NK_CELL_BUSH || c->cell == NK_CELL_DOOR) return 0;
        if (c->room && !rk_outdoor(p->room[c->room].kind)) return 0;
    }
    return 1;
}

static NbCampScore nb_camp(const Prefab *p) {
    NbCampScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511;
    for (int u = 1; u <= nu; u++) s.pitches += p->unitCamp[u];
    if (!s.pitches) return s;
    static uint8_t seed[NB_H][NB_W];
    // the site's facilities
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[0][t->y][t->x].room;
        if (!r || p->room[r].kind != RK_SANITARY) continue;
        if (t->type == NK_FURN_TOILET) s.toilets++; else if (t->type == NKP_FURN_SHOWER) s.showers++; else if (t->type == NKP_FURN_SINK) s.sinks++; }
    // distances: water taps, power posts, the sanitary blocks
    static int16_t dWater[NB_H][NB_W], dPower[NB_H][NB_W], dSan[NB_H][NB_W];
    memset(seed, 0, sizeof seed);
    for (int i = 0; i < p->nthing; i++) if (p->thing[i].z == 0 && p->thing[i].kind == NB_FURN && p->thing[i].type == NK_FURN_TAP) seed[p->thing[i].y][p->thing[i].x] = 1;
    nb_ground_dist(p, seed, 200); memcpy(dWater, nb_dist, sizeof dWater);
    memset(seed, 0, sizeof seed);
    for (int i = 0; i < p->nthing; i++) if (p->thing[i].z == 0 && nb_has_cap(&p->thing[i], NKP_CAP_POWER)) seed[p->thing[i].y][p->thing[i].x] = 1;
    nb_ground_dist(p, seed, 200); memcpy(dPower, nb_dist, sizeof dPower);
    memset(seed, 0, sizeof seed);
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (r && p->room[r].kind == RK_SANITARY) seed[y][x] = 1; }
    nb_ground_dist(p, seed, 400); memcpy(dSan, nb_dist, sizeof dSan);
    // sleeping-unit footprints: tents, and caravans / mobile homes (their rooms plus their walls)
    static uint16_t foot[NB_H][NB_W]; memset(foot, 0, sizeof foot);
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[0][t->y][t->x].room;
        if (t->z == 0 && t->kind == NB_FURN && t->type == NKP_FURN_TENT && r) foot[t->y][t->x] = p->room[r].unit; }
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[0][y][x].room; if (!r || !p->unitCamp[p->room[r].unit] || p->room[r].kind == RK_PITCH) continue;
        for (int oy = -1; oy <= 1; oy++) for (int ox = -1; ox <= 1; ox++) {
            int nx = x + ox, ny = y + oy;
            if (pf_in(p, nx, ny, 0) && (p->c[0][ny][nx].cell == NK_CELL_WALL || p->c[0][ny][nx].cell == NK_CELL_WINDOW || p->c[0][ny][nx].cell == NK_CELL_DOOR || nx == x && ny == y))
                foot[ny][nx] = p->room[r].unit; }
    }
    // the fire engine: 3 x 3 centres reachable from the street, then a 20 m hose from where it stands
    static uint8_t eng[NB_H][NB_W]; memset(eng, 0, sizeof eng);
    { static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, t = 0;
      for (int x = 0; x < p->w; x++) for (int y = p->h - 2; y < p->h; y++) if (nb_engine_ok(p, x, y)) { eng[y][x] = 1; qx[t] = x; qy[t++] = y; }
      static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
      while (h < t) { int x = qx[h], y = qy[h++];
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
              if (nx < 0 || ny < 0 || nx >= p->w || ny >= p->h || eng[ny][nx] || !nb_engine_ok(p, nx, ny)) continue;
              eng[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } } }
    memset(seed, 0, sizeof seed);
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (eng[y][x])
        for (int oy = -1; oy <= 1; oy++) for (int ox = -1; ox <= 1; ox++) seed[y + oy][x + ox] = 1;
    nb_ground_dist(p, seed, 20);
    static int16_t dEng[NB_H][NB_W]; memcpy(dEng, nb_dist, sizeof dEng);   // its own copy: the loop below reuses nb_dist
    // ---- per pitch ----
    int fireBad = 0;
    for (int u = 1; u <= nu; u++) {
        if (!p->unitCamp[u]) continue;
        int sleeps = 0, caravan = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            if (r && p->room[r].unit == u) sleeps += nb_has_cap(t, NK_CAP_SLEEPING); }
        for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].kind != RK_PITCH && p->room[r].cells) caravan = 1;
        s.need[CC_SLEEP]++; if (sleeps >= p->unitPeople[u]) s.can[CC_SLEEP]++; else nb_note(NF_NORM, "a pitch sleeps fewer than its campers");
        memcpy(nb_dist, dWater, sizeof dWater); int dw = nb_pitch_dist(p, u);
        s.need[CC_WATER]++; if (dw >= 0 && dw <= 25) s.can[CC_WATER]++; else nb_note(NF_NORM, "a pitch more than 25 m from a water tap");
        if (caravan) { memcpy(nb_dist, dPower, sizeof dPower); int dp = nb_pitch_dist(p, u);
            s.need[CC_POWER]++; if (dp >= 0 && dp <= 3) s.can[CC_POWER]++; else nb_note(NF_NORM, "a caravan out of cable reach of a power post"); }
        memcpy(nb_dist, dSan, sizeof dSan); int ds = nb_pitch_dist(p, u);
        s.need[CC_SANITARY]++; if (ds >= 0 && ds <= 100) s.can[CC_SANITARY]++; else nb_note(NF_NORM, "a pitch more than 100 m from a sanitary block");
        // fire gap: another pitch's tent or caravan within 3 m of open ground (Chebyshev distance <= 3)
        int close = 0;
        for (int y = 0; y < p->h && !close; y++) for (int x = 0; x < p->w && !close; x++) {
            if (foot[y][x] != u) continue;
            for (int oy = -3; oy <= 3 && !close; oy++) for (int ox = -3; ox <= 3 && !close; ox++) {
                int nx = x + ox, ny = y + oy;
                if (nx >= 0 && ny >= 0 && nx < p->w && ny < p->h && foot[ny][nx] && foot[ny][nx] != u) close = 1; }
        }
        s.need[CC_FIRE]++; if (!close) s.can[CC_FIRE]++; else fireBad++;
    }
    if (fireBad) { snprintf(m, sizeof m, "%d pitches with a neighbour's tent/caravan closer than 3 m", fireBad); nb_note(NF_NORM, m); }
    // the engine: every tent cell (its neighbours) and every caravan door within hose reach
    { int units = 0, ok = 0; static uint8_t seenU[512]; memset(seenU, 0, sizeof seenU); static uint8_t okU[512]; memset(okU, 0, sizeof okU);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
          int u = foot[y][x]; if (!u) continue;
          if (!seenU[u]) { seenU[u] = 1; units++; }
          static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
              if (nx >= 0 && ny >= 0 && nx < p->w && ny < p->h && dEng[ny][nx] >= 0 && !foot[ny][nx]) okU[u] = 1; }
      }
      for (int u = 0; u < 512; u++) ok += seenU[u] && okU[u];
      s.need[CC_ENGINE] = units; s.can[CC_ENGINE] = ok;
      if (ok < units) { snprintf(m, sizeof m, "%d tents/caravans out of a fire engine's hose reach", units - ok); nb_note(NF_NORM, m); } }
    // the site's ratios
    int needT = (s.pitches + 9) / 10, needS = (s.pitches + 14) / 15, needK = (s.pitches + 19) / 20;
    if (s.toilets < needT || s.showers < needS || s.sinks < needK) {
        snprintf(m, sizeof m, "sanitary for %d pitches: %d/%d toilets, %d/%d showers, %d/%d sinks", s.pitches, s.toilets, needT, s.showers, needS, s.sinks, needK);
        nb_note(NF_NORM, m); s.can[CC_SANITARY] = 0; }
    return s;
}
// ---------- NIGHT SHELTER norms (unitShop SHOP_SHELTER), simplified ----------
//   NIGHT    at 22:00 a guest from the street (no keys; the door open 17-9) reaches every bed, a toilet
//            and a shower of their own side, and a seat in the dining hall
//   DAY      at 12:00 the shelter is closed: no guest reaches a dormitory
//   GATE     with the cells next to the INTAKE DESK closed, no way from the street to a dormitory
//   APART    each side reaches its own toilets + showers without entering the other side's rooms, and no
//            door or opening joins a men's room to a women's room
//   SPACE    4 m2 of dormitory per bed;   LOCKERS  a locker per bed, on the same side
//   WASH     a toilet and a shower per 10 beds, per side
//   ESCAPE   every dormitory reaches 2 exits fleeing a fire (no keys), and no single door other than
//            its own is on both ways out (a small room may share its door; the corridor may not)
//   MEALS    dining seats for half the beds (two sittings)
enum { SH_NIGHT, SH_DAY, SH_GATE, SH_APART, SH_SPACE, SH_LOCKERS, SH_WASH, SH_ESCAPE, SH_MEALS, SH_COUNT };
static const char *sh_name(int c) { static const char *n[] = { "night", "closed by day", "intake", "apart", "space", "lockers", "washing", "escape", "meals" }; return n[c]; }
typedef struct { int shelters, beds[3], can[SH_COUNT], need[SH_COUNT]; } NbShelterScore;

static int nb_count_in(const Prefab *p, int type, int who, int kind) {   // things of a type in rooms of a side (and kind, 0 = any)
    int n = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (t->kind == NB_FURN && t->type == type && r && p->room[r].who == who && (!kind || p->room[r].kind == kind)) n++; }
    return n;
}
static NbShelterScore nb_shelter(const Prefab *p) {
    NbShelterScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, any = 0;
    for (int u = 1; u <= nu; u++) if (p->unitShop[u] == SHOP_SHELTER + 1) any = 1;
    if (!any) return s;
    s.shelters = 1;
    for (int w = WHO_MEN; w <= WHO_WOMEN; w++) s.beds[w] = nb_count_in(p, NK_FURN_PLANK_BED, w, RK_DORM);
    int beds = s.beds[WHO_MEN] + s.beds[WHO_WOMEN];
    for (int c = 0; c < SH_COUNT; c++) s.need[c] = 1;
    // ---- NIGHT: a guest at 22:00 ----
    nb_hour = 22; nb_walk(p, 0, WALK_ALL_EDGES);
    int bedsLost = 0, washOk = 1, seat = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (!r) continue;
        if (t->type == NK_FURN_PLANK_BED && p->room[r].kind == RK_DORM && !nb_walk_reaches_thing(t)) bedsLost++;
        if (t->type == NK_FURN_CHAIR && p->room[r].kind == RK_DINING && nb_walk_reaches_thing(t)) seat = 1; }
    for (int w = WHO_MEN; w <= WHO_WOMEN; w++) {
        int toilet = 0, shower = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            if (!r || p->room[r].who != w || !nb_walk_reaches_thing(t)) continue;
            if (t->type == NK_FURN_TOILET) toilet = 1; if (t->type == NKP_FURN_SHOWER) shower = 1; }
        if (s.beds[w] && (!toilet || !shower)) washOk = 0;
    }
    s.can[SH_NIGHT] = !bedsLost && washOk && seat;
    if (bedsLost) { snprintf(m, sizeof m, "%d beds a guest can't get to at night", bedsLost); nb_note(NF_NORM, m); }
    if (!washOk) nb_note(NF_NORM, "a side's guests can't reach a toilet and a shower at night");
    if (!seat) nb_note(NF_NORM, "no dining seat a guest can reach at night");
    // ---- DAY: closed at 12:00 ----
    nb_hour = 12; nb_walk(p, 0, WALK_ALL_EDGES);
    int dayIn = 0;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room; if (r && p->room[r].kind == RK_DORM && nb_walked[z][y][x]) dayIn = 1; }
    s.can[SH_DAY] = !dayIn; if (dayIn) nb_note(NF_NORM, "the dormitories are open to the street by day");
    // ---- GATE: past the intake desk only ----
    nb_hour = 22;
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->type != NKP_FURN_INTAKE_DESK) continue;
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, t->z)) nb_avoid[t->z][y][x] = 1; } }
    nb_walk(p, 0, WALK_NO_PAY);
    int skip = 0;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room; if (r && p->room[r].kind == RK_DORM && nb_walked[z][y][x]) skip = 1; }
    s.can[SH_GATE] = !skip; if (skip) nb_note(NF_NORM, "a way to the beds that skips the intake desk");
    // ---- APART ----
    int apart = 1;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int sides = 0; static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        int here = p->c[z][y][x].room ? p->room[p->c[z][y][x].room].who : 0;
        if (p->c[z][y][x].cell == NK_CELL_DOOR) {
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, z)) continue;
                int r = p->c[z][ny][nx].room; if (r) sides |= 1 << p->room[r].who; }
            if ((sides & (1 << WHO_MEN)) && (sides & (1 << WHO_WOMEN))) apart = 0;
        } else if (here && pf_walkable(p, x, y, z)) {
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, z)) continue;
                int r = p->c[z][ny][nx].room; if (r && pf_walkable(p, nx, ny, z) && p->room[r].who && p->room[r].who != here) apart = 0; }
        }
    }
    for (int w = WHO_MEN; w <= WHO_WOMEN && apart; w++) {
        if (!s.beds[w]) continue;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            int r = p->c[z][y][x].room; if (!r) continue;
            if (p->room[r].kind == RK_DORM && p->room[r].who == w && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1;
            if (p->room[r].who && p->room[r].who != w) nb_avoid[z][y][x] = 1; }
        nb_walk(p, 0, WALK_SEEDED);
        int toilet = 0, shower = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            if (!r || p->room[r].who != w || !nb_walk_reaches_thing(t)) continue;
            if (t->type == NK_FURN_TOILET) toilet = 1; if (t->type == NKP_FURN_SHOWER) shower = 1; }
        if (!toilet || !shower) apart = 0;
    }
    s.can[SH_APART] = apart; if (!apart) nb_note(NF_NORM, "the men's and women's sides meet or share washrooms");
    nb_hour = -1;
    // ---- SPACE, LOCKERS, WASH ----
    int spaceOk = 1;
    for (int r = 1; r < p->nroom; r++) {
        if (p->room[r].kind != RK_DORM || !p->room[r].cells) continue;
        int b = 0; for (int i = 0; i < p->nthing; i++) if (p->thing[i].type == NK_FURN_PLANK_BED && p->c[p->thing[i].z][p->thing[i].y][p->thing[i].x].room == r) b++;
        if (p->room[r].cells < 4 * b) { spaceOk = 0; snprintf(m, sizeof m, "a dormitory: %d beds in %d m2 (4 m2 each)", b, p->room[r].cells); nb_note(NF_NORM, m); }
    }
    s.can[SH_SPACE] = spaceOk;
    int lockOk = 1, washN = 1;
    for (int w = WHO_MEN; w <= WHO_WOMEN; w++) {
        int lockers = nb_count_in(p, NKP_FURN_LOCKER, w, 0), toilets = nb_count_in(p, NK_FURN_TOILET, w, 0), showers = nb_count_in(p, NKP_FURN_SHOWER, w, 0);
        int need = (s.beds[w] + 9) / 10;
        if (lockers < s.beds[w]) { lockOk = 0; snprintf(m, sizeof m, "%d lockers for %d beds (%s)", lockers, s.beds[w], w == WHO_MEN ? "men" : "women"); nb_note(NF_NORM, m); }
        if (toilets < need || showers < need) { washN = 0; snprintf(m, sizeof m, "%s: %d toilets, %d showers for %d beds (%d each)", w == WHO_MEN ? "men" : "women", toilets, showers, s.beds[w], need); nb_note(NF_NORM, m); }
    }
    s.can[SH_LOCKERS] = lockOk; s.can[SH_WASH] = washN;
    // ---- ESCAPE: every dormitory ----
    int escOk = 1;
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) want[r] = p->room[r].kind == RK_DORM;
      int why, n, bad = nb_escape_rooms(p, want, 1, 0, &why, &n); escOk = !bad;
      if (why == 1) { snprintf(m, sizeof m, "a dormitory: %d way%s out in a fire (2 needed)", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) nb_note(NF_NORM, "a dormitory: both ways out pass the same door"); }
    s.can[SH_ESCAPE] = escOk;
    // ---- MEALS ----
    int seats = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (t->type == NK_FURN_CHAIR && r && p->room[r].kind == RK_DINING) seats++; }
    s.can[SH_MEALS] = seats * 2 >= beds;
    if (!s.can[SH_MEALS]) { snprintf(m, sizeof m, "%d dining seats for %d beds (half needed)", seats, beds); nb_note(NF_NORM, m); }
    return s;
}
// ---------- PRISON norms (unitShop SHOP_PRISON) ----------
//   CONTAIN  in association hours an inmate (no keys; association doors open) from any cell never
//            reaches the street, nor anywhere outside the perimeter
//   APART    the men's and the women's inmates never reach each other's rooms
//   SLUIS    with every airlock (sally port, visitor airlock) closed off, not even the staff get from
//            the cells to the street: every way out runs through an airlock
//   VISIT    visitors (at 15:00) reach the visiting room's tables and no inmate or staff room; the
//            staff can bring an inmate there without crossing a public room
//   ESCAPE   in a fire (staff release the secure doors; the airlocks stay shut) every cell reaches two
//            outdoor places inside the wall (yards, the field), and no door but its own on both ways
//   CELL     a cell: at least 9 m2, a bed, a toilet, a sink, a glass window
//   WASH     a shower per 10 inmates, per wing;   YARD  each wing's inmates reach their own yard
//   SIGHT    (a panopticon: a prison with a GUARD POST) from the post every cell door on every gallery is in
//            plain view: a straight line over the hall floor or the open void, nothing solid between
enum { PR_CONTAIN, PR_APART, PR_SLUIS, PR_VISIT, PR_ESCAPE, PR_CELL, PR_WASH, PR_YARD, PR_SIGHT, PR_COUNT };
static const char *pr_name(int c) { static const char *n[] = { "contain", "apart", "sally port", "visits", "escape", "cells", "showers", "yards", "sight" }; return n[c]; }
typedef struct { int prisons, inmates[3], can[PR_COUNT], need[PR_COUNT]; } NbPrisonScore;

static int nb_outside_perimeter(const Prefab *p, int x, int y) {   // the street side of the front wall, or off the site
    const NbCell *c = &p->c[0][y][x];
    return !c->room && (y >= p->h - 4 || x <= 0 || x >= p->w - 1 || y <= 0);
}
static NbPrisonScore nb_prison(const Prefab *p) {
    NbPrisonScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_PRISON + 1) u = k;
    if (!u) return s;
    s.prisons = 1;
    for (int c = 0; c < PR_COUNT; c++) s.need[c] = c != PR_SIGHT;
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_CELL && p->room[r].cells) s.inmates[p->room[r].who]++;
    // ---- inmates in association, per wing: contain, apart, yard ----
    int contain = 1, apart = 1, yards = 1;
    for (int w = WHO_MEN; w <= WHO_WOMEN; w++) {
        if (!s.inmates[w]) continue;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
            if (r && p->room[r].kind == RK_CELL && p->room[r].who == w && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1; }
        nb_walk(p, -2, WALK_SEEDED);
        int out = 0, other = 0, yard = 0;
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            if (!nb_walked[z][y][x]) continue;
            int r = p->c[z][y][x].room;
            if (z == 0 && nb_outside_perimeter(p, x, y)) out = 1;
            if (r && p->room[r].who && p->room[r].who != w) other = 1;
            if (r && p->room[r].kind == RK_YARD && p->room[r].who == w) yard = 1;
        }
        if (out) { contain = 0; snprintf(m, sizeof m, "the %s's inmates can walk out to the street", w == WHO_MEN ? "men's wing" : "women's wing"); nb_note(NF_NORM, m); }
        if (other) { apart = 0; nb_note(NF_NORM, "the men's and women's inmates can reach each other"); }
        if (!yard) { yards = 0; snprintf(m, sizeof m, "the %s's inmates can't reach their yard", w == WHO_MEN ? "men's wing" : "women's wing"); nb_note(NF_NORM, m); }
    }
    s.can[PR_CONTAIN] = contain; s.can[PR_APART] = apart; s.can[PR_YARD] = yards;
    // ---- SLUIS: the staff from the cells, every airlock closed off ----
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (!r) continue;
        if (p->room[r].kind == RK_CELL && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1;
        if (p->room[r].kind == RK_SLUIS) nb_avoid[z][y][x] = 1; }
    nb_walk(p, u, WALK_SEEDED);
    int bypass = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_walked[0][y][x] && nb_outside_perimeter(p, x, y)) bypass = 1;
    s.can[PR_SLUIS] = !bypass; if (bypass) nb_note(NF_NORM, "a way from the cells to the street that skips every airlock");
    // ---- VISIT ----
    nb_hour = 15; nb_walk(p, 0, WALK_ALL_EDGES);
    int tables = 0, reachT = 0, wrong = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (r && p->room[r].kind == RK_VISIT && t->type == NK_FURN_TABLE) { tables++; reachT += nb_walk_reaches_thing(t); } }
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
        if (nb_walked[z][y][x] && r && !p->room[r].pub) wrong = 1; }
    nb_hour = -1;
    // the escort: staff from the wing corridors, not through any public room but the visiting room itself
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (!r) continue;
        if (p->room[r].kind == RK_CELL && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1;
        if (p->room[r].pub && p->room[r].kind != RK_VISIT) nb_avoid[z][y][x] = 1; }
    nb_walk(p, u, WALK_SEEDED);
    int escort = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (r && p->room[r].kind == RK_VISIT && t->type == NK_FURN_TABLE && nb_walk_reaches_thing(t)) escort = 1; }
    s.can[PR_VISIT] = tables && reachT == tables && !wrong && escort;
    if (!tables || reachT < tables) nb_note(NF_NORM, "visitors can't reach the visiting room's tables");
    if (wrong) nb_note(NF_NORM, "visitors can walk into the secure part");
    if (!escort) nb_note(NF_NORM, "the staff can't bring an inmate to the visiting room");
    // ---- ESCAPE: every cell ----
    int esc = 1;
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) want[r] = p->room[r].kind == RK_CELL;
      int why, n, bad = nb_escape_rooms(p, want, 1, 0, &why, &n); esc = !bad;
      if (why == 1) { snprintf(m, sizeof m, "a cell: %d way%s out in a fire (2 needed)", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) nb_note(NF_NORM, "a cell: both ways out pass the same door"); }
    s.can[PR_ESCAPE] = esc;
    // ---- CELL ----
    int cellsOk = 1;
    for (int r = 1; r < p->nroom; r++) {
        if (p->room[r].kind != RK_CELL || !p->room[r].cells) continue;
        int bed = 0, wc = 0, sink = 0, win = 0;
        int z = p->room[r].z;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (p->c[t->z][t->y][t->x].room != r) continue;
            bed |= t->type == NK_FURN_PLANK_BED; wc |= t->type == NK_FURN_TOILET; sink |= t->type == NKP_FURN_SINK; }
        for (int y = 1; y < p->h - 1 && !win; y++) for (int x = 1; x < p->w - 1 && !win; x++) {
            if (p->c[z][y][x].cell != NK_CELL_WINDOW || p->c[z][y][x].wallMat != NK_MAT_GLASS) continue;
            static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
            for (int d = 0; d < 4; d++) if (p->c[z][y + dy[d]][x + dx[d]].room == r) win = 1; }
        if (p->room[r].cells < 9 || !bed || !wc || !sink || !win) { cellsOk = 0;
            snprintf(m, sizeof m, "a cell short of %s", p->room[r].cells < 9 ? "space" : !bed ? "a bed" : !wc ? "a toilet" : !sink ? "a sink" : "a window"); nb_note(NF_NORM, m); }
    }
    s.can[PR_CELL] = cellsOk;
    // ---- WASH ----
    int wash = 1;
    for (int w = WHO_MEN; w <= WHO_WOMEN; w++) {
        int sh = nb_count_in(p, NKP_FURN_SHOWER, w, 0), need = (s.inmates[w] + 9) / 10;
        if (sh < need) { wash = 0; snprintf(m, sizeof m, "%s: %d showers for %d inmates (%d needed)", w == WHO_MEN ? "men" : "women", sh, s.inmates[w], need); nb_note(NF_NORM, m); }
    }
    s.can[PR_WASH] = wash;
    // ---- SIGHT (a panopticon): every cell door seen from the guard post ----
    { int post = 0, gx = 0, gy = 0, n = 0;
      for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_POST && p->room[r].cells) post = r;
      if (post) {
          s.need[PR_SIGHT] = 1;
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == post) { gx += x; gy += y; n++; }
          gx = (gx + n / 2) / n; gy = (gy + n / 2) / n;
          int blind = 0;
          for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
              if (p->c[z][y][x].cell != NK_CELL_DOOR) continue;
              int isCell = 0; static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
              for (int d = 0; d < 4; d++) { int q = pf_in(p, x + dx[d], y + dy[d], z) ? p->c[z][y + dy[d]][x + dx[d]].room : 0; if (q && p->room[q].kind == RK_CELL) isCell = 1; }
              if (!isCell) continue;
              // the line in plan from the post to the door: over the hall floor (z0) or the void and the gallery
              int ax = gx, ay = gy, ddx = abs(x - ax), ddy = -abs(y - ay), sx = ax < x ? 1 : -1, sy = ay < y ? 1 : -1, err = ddx + ddy, ok = 1;
              while (!(ax == x && ay == y)) {
                  int e2 = 2 * err; if (e2 >= ddy) { err += ddy; ax += sx; } if (e2 <= ddx) { err += ddx; ay += sy; }
                  if (ax == x && ay == y) break;
                  const NbCell *c = &p->c[z][ay][ax];
                  if (c->cell == NK_CELL_WINDOW || c->cell == NKP_CELL_RAILING) continue;   // glass and railings: you see through
                  if (z == 0 && c->cell == NK_CELL_DOOR && nb_door_of(p, post, ax, ay, 0)) continue;   // the post's own glazed door
                  if (c->cell != NK_CELL_AIR || (c->flags & NB_BLOCKED)) { ok = 0; break; }
              }
              if (!ok) blind++;
          }
          s.can[PR_SIGHT] = !blind;
          if (blind) { snprintf(m, sizeof m, "%d cell door%s out of the guard post's sight", blind, blind == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      } }
    return s;
}
// ---------- STATION norms (unitShop SHOP_STATION) ----------
//   STOPS     a port of navkit's RebuildStations (trains.c): a stop = a track cell with a platform cell
//             next to it, claiming up to 8 contiguous platform cells along the track; every platform
//             that borders a track gets at least one stop (a long platform becomes several: a GAP note)
//   LINES     every track runs through the site end to end (one connected line, both edges)
//   REACH     at 08:00 a passenger from the street reaches every platform without stepping on a track
//   STEPFREE  the same with the stairs off limits: the lifts must do it
//   OFF       every platform has two ways off (stairs, lifts, doors into the hall)
//   WIDTH     an island platform at least 4 m deep, a side platform 3
//   TICKETS   a ticket machine or a ticket window reachable before any barrier
//   FARE      (gated stations) with the barriers closed, no way from the street to a platform
//   WAIT      a bench and a bin on every platform; a toilet in the hall
enum { ST_STOPS, ST_LINES, ST_REACH, ST_STEPFREE, ST_OFF, ST_WIDTH, ST_TICKETS, ST_FARE, ST_WAIT, ST_COUNT };
static const char *st_name(int c) { static const char *n[] = { "stops", "lines", "reach", "step-free", "two ways off", "width", "tickets", "fare", "benches" }; return n[c]; }
typedef struct { int stations, platforms, stops, can[ST_COUNT], need[ST_COUNT]; } NbStationScore;

static NbStationScore nb_station(const Prefab *p) {
    NbStationScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, any = 0;
    for (int u = 1; u <= nu; u++) if (p->unitShop[u] == SHOP_STATION + 1) any = 1;
    if (!any) return s;
    s.stations = 1;
    for (int c = 0; c < ST_COUNT; c++) s.need[c] = 1;
    // ---- STOPS: navkit's RebuildStations, cell for cell ----
    static uint8_t claimed[NB_H][NB_W]; memset(claimed, 0, sizeof claimed);
    static int16_t platStops[NB_MAXROOM]; memset(platStops, 0, sizeof platStops);
    int longPlat = 0;
    static const int dx[] = { 0, 1, 0, -1 }, dy[] = { -1, 0, 1, 0 };
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        if (p->c[0][y][x].cell != NK_CELL_TRACK) continue;
        for (int d = 0; d < 4; d++) {
            int px = x + dx[d], py = y + dy[d];
            if (!pf_in(p, px, py, 0) || p->c[0][py][px].cell != NK_CELL_PLATFORM || claimed[py][px]) continue;
            s.stops++; claimed[py][px] = 1; int cells = 1;
            int tx = -(py - y), ty = px - x;   // along the track
            for (int sgn = 1; sgn >= -1; sgn -= 2) {
                int cx = px + sgn * tx, cy = py + sgn * ty;
                while (cells < 8 && pf_in(p, cx, cy, 0) && p->c[0][cy][cx].cell == NK_CELL_PLATFORM && !claimed[cy][cx] /* navkit ac6a0c5b: stop at a claimed cell */) { claimed[cy][cx] = 1; cells++; cx += sgn * tx; cy += sgn * ty; }
            }
            int r = p->c[0][py][px].room; if (r) platStops[r]++;
        }
    }
    int stopsOk = 1, overlap = 0;
    for (int r = 1; r < p->nroom; r++) {
        if (p->room[r].kind != RK_PLATFORM || !p->room[r].cells) continue;
        s.platforms++;
        if (!platStops[r]) { stopsOk = 0; nb_note(NF_NORM, "a platform no train stops at (no platform cell next to a track)"); }
        // the cells of this platform that touch a track: a fair split is one stop per 8 of them
        int edge = 0;
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            if (p->c[0][y][x].room != r || p->c[0][y][x].cell != NK_CELL_PLATFORM) continue;
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].cell == NK_CELL_TRACK) { edge++; break; } } }
        if (platStops[r] > 2) longPlat++;
        if (platStops[r] > 2 * ((edge + 7) / 8)) overlap = 1;
    }
    s.can[ST_STOPS] = stopsOk;
    if (longPlat) nb_note(NF_GAP, "navkit: 8 platform cells per stop");
    // navkit's RebuildStations used to walk back over cells another stop had claimed (nearly every cell a
    // stop); fixed in navkit ac6a0c5b and mirrored above. Overlap now means this port has drifted.
    if (overlap) { snprintf(m, sizeof m, "stops overlap (%d): the port of RebuildStations drifted", s.stops); nb_note(NF_BUG, m); }
    if (s.stops > 64) { snprintf(m, sizeof m, "%d stops (navkit MAX_STATIONS is 64)", s.stops); nb_note(NF_GAP, m); }
    // ---- LINES: every track row reaches both side edges ----
    int linesOk = 1;
    for (int y = 0; y < p->h; y++) {
        int any2 = 0, run = 1;
        for (int x = 0; x < p->w; x++) { int t = p->c[0][y][x].cell == NK_CELL_TRACK; any2 |= t; if (!t) run = 0; }
        if (any2 && !run) { linesOk = 0; nb_note(NF_NORM, "a track that doesn't run through end to end"); }
    }
    s.can[ST_LINES] = linesOk;
    // the passenger walks: tracks never walked on; at 08:00
    #define STN_WALK(AVOID_EXTRA) do { memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); \
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int c_ = p->c[z][y][x].cell; \
            if (c_ == NK_CELL_TRACK || (AVOID_EXTRA)) nb_avoid[z][y][x] = 1; } \
        nb_hour = 8; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1; } while (0)
    #define STN_PLATS_REACHED(OUT) do { OUT = 0; static uint8_t seenR[NB_MAXROOM]; memset(seenR, 0, sizeof seenR); \
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; \
            if (r && p->room[r].kind == RK_PLATFORM && nb_walked[z][y][x] && !seenR[r]) { seenR[r] = 1; OUT++; } } } while (0)
    int got;
    STN_WALK(0); STN_PLATS_REACHED(got);
    s.can[ST_REACH] = got == s.platforms;
    if (got < s.platforms) { snprintf(m, sizeof m, "%d of %d platforms a passenger can't reach without the tracks", s.platforms - got, s.platforms); nb_note(NF_NORM, m); }
    STN_WALK(nk_is_ramp(c_) || nk_is_ladder(c_)); STN_PLATS_REACHED(got);
    s.can[ST_STEPFREE] = got == s.platforms;
    if (got < s.platforms) { snprintf(m, sizeof m, "%d platforms with no step-free way (no lift)", s.platforms - got); nb_note(NF_NORM, m); }
    // TICKETS: a selling station reachable with the barriers (turnstiles) closed
    STN_WALK(c_ == NKP_CELL_TURNSTILE);
    int ticket = 0;
    for (int i = 0; i < p->nthing; i++) if (nb_has_cap(&p->thing[i], NKP_CAP_SELLING) && nb_walk_reaches_thing(&p->thing[i])) ticket = 1;
    s.can[ST_TICKETS] = ticket; if (!ticket) nb_note(NF_NORM, "no ticket machine or window before the barriers");
    // FARE: only where there are barriers
    int gated = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].cell == NKP_CELL_TURNSTILE) gated = 1;
    s.need[ST_FARE] = gated;
    if (gated) { STN_PLATS_REACHED(got); s.can[ST_FARE] = !got; if (got) nb_note(NF_NORM, "a way onto a platform that skips the ticket barriers"); }
    #undef STN_WALK
    #undef STN_PLATS_REACHED
    // ---- OFF, WIDTH, WAIT per platform ----
    int offOk = 1, widthOk = 1, waitOk = 1;
    for (int r = 1; r < p->nroom; r++) {
        if (p->room[r].kind != RK_PLATFORM || !p->room[r].cells) continue;
        int ways = 0, rows = 0, minRow = 999, maxRow = -1, tracksBy = 0, bench = 0, bin = 0;
        static uint8_t countedDoor[NB_H][NB_W]; memset(countedDoor, 0, sizeof countedDoor);
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            const NbCell *c = &p->c[0][y][x]; if (c->room != r) continue;
            if (nk_is_ramp(c->cell) || c->cell == NK_CELL_ELEVATOR) ways++;
            if (y < minRow) minRow = y; if (y > maxRow) maxRow = y;
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue;
                if (p->c[0][ny][nx].cell == NK_CELL_DOOR && !countedDoor[ny][nx]) { countedDoor[ny][nx] = 1; ways++; }
                if (p->c[0][ny][nx].cell == NK_CELL_TRACK && (d == 0 || d == 2)) tracksBy |= d == 0 ? 1 : 2; }
        }
        rows = maxRow - minRow + 1;
        for (int i = 0; i < p->nthing; i++) if (p->c[0][p->thing[i].y][p->thing[i].x].room == r) {
            bench |= p->thing[i].type == NKP_FURN_BENCH; bin |= p->thing[i].type == NKP_FURN_BIN; }
        if (ways < 2) { offOk = 0; nb_note(NF_NORM, "a platform with one way off"); }
        int island = tracksBy == 3;
        if (rows < (island ? 4 : 3)) { widthOk = 0; snprintf(m, sizeof m, "%s platform %d m deep (%d needed)", island ? "an island" : "a side", rows, island ? 4 : 3); nb_note(NF_NORM, m); }
        if (!bench || !bin) { waitOk = 0; nb_note(NF_NORM, "a platform without a bench or a bin"); }
    }
    int hallWc = 0;
    for (int i = 0; i < p->nthing; i++) { int r = p->c[p->thing[i].z][p->thing[i].y][p->thing[i].x].room;
        if (r && p->room[r].pub && p->thing[i].type == NK_FURN_TOILET) hallWc = 1; }
    if (!hallWc) { waitOk = 0; nb_note(NF_NORM, "no public toilet in the station"); }
    s.can[ST_OFF] = offOk; s.can[ST_WIDTH] = widthOk; s.can[ST_WAIT] = waitOk;
    return s;
}

// ---------- MALL norms: the landlord's half of a shopping mall (each tenant is judged by access.h) ----------
//   PUBLIC    at noon the public walks only into public rooms (never the service corridor, a stair, the staff room)
//   HOURS     at noon every tenant's till and goods are in reach; at 19:00 the arcade is open but the
//             non-food shops are shut (food stalls and a supermarket may trade on); at 22:00 nowhere
//   STAIRS    every upstairs shop floor reached on foot by the mall's own stairs and escalators (lifts out of
//             order; a department store's inside stair doesn't count)
//   STEPFREE  every upstairs shop floor reached without a step (a lift)
//   EXITS     the arcade, the gallery and every shop floor reach 2 exits in a fire (no keys: unlocked doors
//             and panic bars; a shop's own front counts as open), and no single door cuts them off
//   TOILETS   public toilets (2 or more) and a sink, reachable at noon
//   FOOD      a food stall, and seats at tables in the arcade
enum { ML_PUBLIC, ML_HOURS, ML_STAIRS, ML_STEPFREE, ML_EXITS, ML_TOILETS, ML_FOOD, ML_COUNT };
static const char *ml_name(int c) { static const char *n[] = { "public", "hours", "stairs", "step-free", "exits", "toilets", "food court" }; return n[c]; }
typedef struct { int malls, tenants, can[ML_COUNT], need[ML_COUNT]; } NbMallScore;
static uint8_t ml_reached[NB_MAXROOM];
static void ml_walk(const Prefab *p, int hour, int noLift, int noSteps) {
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int c = p->c[z][y][x].cell;
        int r = p->c[z][y][x].room, inShop = r && p->room[r].kind == RK_SHOP;   // a shop's own stair isn't the mall's way up
        if ((noLift && (c == NK_CELL_ELEVATOR || (inShop && nk_is_ramp(c)))) || (noSteps && (nk_is_ramp(c) || nk_is_ladder(c)))) nb_avoid[z][y][x] = 1; }
    nb_hour = hour; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    memset(ml_reached, 0, sizeof ml_reached);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_walked[z][y][x] && p->c[z][y][x].room) ml_reached[p->c[z][y][x].room] = 1;
}
static NbMallScore nb_mall(const Prefab *p) {
    NbMallScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, any = 0;
    for (int u = 1; u <= nu; u++) { if (p->unitShop[u] == SHOP_MALL + 1) any = 1; }
    if (!any) return s;
    s.malls = 1;
    for (int u = 1; u <= nu; u++) if (p->unitShop[u] && p->unitShop[u] != SHOP_MALL + 1) s.tenants++;
    for (int c = 0; c < ML_COUNT; c++) s.need[c] = 1;
    // PUBLIC + noon
    ml_walk(p, 12, 0, 0);
    int pubOk = 1;
    for (int r = 1; r < p->nroom; r++) if (ml_reached[r] && !p->room[r].pub && !rk_open(p->room[r].kind)) {
        pubOk = 0; snprintf(m, sizeof m, "the public can walk into a %s", rk_name(p->room[r].kind)); nb_note(NF_NORM, m); }
    s.can[ML_PUBLIC] = pubOk;
    int hoursOk = 1, lost = 0, wcs = 0, sink = 0, seats = 0, stall = 0;
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (!r || !p->room[r].pub) continue;
        int u = p->room[r].unit, tenant = u > 0 && p->unitShop[u] && p->unitShop[u] != SHOP_MALL + 1;
        int reach = nb_walk_reaches_thing(t);
        if (tenant && (nb_has_cap(t, NKP_CAP_SELLING) || nb_has_cap(t, NKP_CAP_DISPLAY)) && !reach) lost++;
        if (nb_has_cap(t, NKP_CAP_TOILET) && reach) wcs++;
        if (nb_has_cap(t, NKP_CAP_WASHING) && reach) sink = 1;
        if (p->room[r].kind == RK_ARCADE && t->kind == NB_FURN && t->type == NK_FURN_CHAIR && reach) {
            static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
            for (int d = 0; d < 4; d++) { int j = pf_thing_at(p, t->x + dx[d], t->y + dy[d], t->z);
                if (j >= 0 && p->thing[j].kind == NB_FURN && p->thing[j].type == NK_FURN_TABLE) { seats++; break; } }
        }
    }
    for (int u = 1; u <= nu; u++) if (p->unitShop[u] == SHOP_SNACKBAR + 1) stall = 1;
    if (lost) { hoursOk = 0; snprintf(m, sizeof m, "%d tills or shelves out of the public's reach at noon", lost); nb_note(NF_NORM, m); }
    s.can[ML_TOILETS] = wcs >= 2 && sink;
    if (!s.can[ML_TOILETS]) { snprintf(m, sizeof m, "%d public toilets%s (2 and a sink needed)", wcs, sink ? "" : ", no sink"); nb_note(NF_NORM, m); }
    s.can[ML_FOOD] = stall && seats >= 8;
    if (!s.can[ML_FOOD]) { snprintf(m, sizeof m, "a food court with %s and %d seats (8 needed)", stall ? "a stall" : "no stall", seats); nb_note(NF_NORM, m); }
    // evening: the arcade open, the shops shut
    ml_walk(p, 19, 0, 0);
    int arcadeOpen = 0, shopOpen = 0;
    for (int r = 1; r < p->nroom; r++) if (ml_reached[r]) {
        if (p->room[r].kind == RK_ARCADE) arcadeOpen = 1;
        int u = p->room[r].unit;
        if (p->room[r].kind == RK_SHOP && u > 0 && p->unitShop[u] != SHOP_SNACKBAR + 1 && p->unitShop[u] != SHOP_SUPERMARKET + 1) shopOpen = 1; }   // food may trade late
    if (!arcadeOpen) { hoursOk = 0; nb_note(NF_NORM, "the arcade shut at 19:00 (the food stalls are still open)"); }
    if (shopOpen) { hoursOk = 0; nb_note(NF_NORM, "a shop still open to the public at 19:00"); }
    ml_walk(p, 22, 0, 0);
    int night = 0; for (int r = 1; r < p->nroom; r++) night += ml_reached[r];
    if (night) { hoursOk = 0; nb_note(NF_NORM, "the public gets into the mall at 22:00"); }
    s.can[ML_HOURS] = hoursOk;
    // STAIRS / STEPFREE: every upstairs shop floor
    for (int k = 0; k < 2; k++) {
        ml_walk(p, 12, k == 0, k == 1);
        int miss = 0;
        for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_SHOP && p->room[r].z > 0 && p->room[r].cells && !ml_reached[r]) miss++;
        s.can[k ? ML_STEPFREE : ML_STAIRS] = !miss;
        if (miss) { snprintf(m, sizeof m, "%d upstairs shops %s", miss, k ? "with no step-free way (a lift)" : "only reached by lift"); nb_note(NF_NORM, m); }
    }
    // EXITS: the arcade, the gallery and every shop floor (a shop's own front counts as open)
    int exitsOk = 1;
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) want[r] = p->room[r].pub && (p->room[r].kind == RK_ARCADE || p->room[r].kind == RK_SHOP);
      int why, n, bad = nb_escape_rooms(p, want, 0, 1, &why, &n); exitsOk = !bad;
      if (why == 1) { snprintf(m, sizeof m, "the %s%s: %d way%s out in a fire (2 needed)", rk_name(p->room[bad].kind), p->room[bad].z ? " upstairs" : "", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) { snprintf(m, sizeof m, "the %s: both ways out pass the same door", rk_name(p->room[bad].kind)); nb_note(NF_NORM, m); } }
    s.can[ML_EXITS] = exitsOk;
    return s;
}

// ---------- CASTLE norms ----------
//   CLOSED    at night (22:00) the shut gate alone keeps everyone out (the drawbridge left down, no
//             swimming): each layer must hold on its own, the raised bridge + moat is MOAT's half
//   MOAT      the moat is unbroken: even with every door open, no dry way to the foot of a wall (the bridge aside)
//   BY DAY    the gate open (12:00, drawbridge down): the public reaches only public rooms (the courtyard, the chapel)
//   WALLS     from the courtyard the defenders reach every metre of the wall walk and every tower, and
//             no single door cuts the walk off (two ways up at least)
//   WELL      water inside the walls: a well the defenders reach
//   FOOD      a kitchen with a fire, stores the defenders reach, and seats at the hall's tables for half the household
//   BEDS      a sleeping place for everyone in the household
//   APART     the lord's chambers reached from the courtyard without passing through the barracks
//   KEEP      (a keep) one door, a storey up; shut in, the keep has its own water, stores and a bed
enum { CS_CLOSED, CS_MOAT, CS_DAY, CS_WALLS, CS_WELL, CS_FOOD, CS_BEDS, CS_APART, CS_KEEP, CS_COUNT };
static const char *cs_name(int c) { static const char *n[] = { "closed", "moat", "by day", "wall walk", "well", "food", "beds", "lord apart", "keep" }; return n[c]; }
typedef struct { int castles, people, beds, seats, walkCells, can[CS_COUNT], need[CS_COUNT]; } NbCastleScore;
// avoid: bit 1 deep water (no swimming), bit 2 the drawbridge (raised), bit 4 barracks, bit 8 doors next to room `room`
static void cs_avoid(const Prefab *p, int bits, int room) {
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        const NbCell *c = &p->c[z][y][x]; int r = c->room;
        if ((bits & 1) && c->water >= 4 && !(c->flags & NB_FLOOR)) nb_avoid[z][y][x] = 1;
        if ((bits & 2) && (c->flags & NB_DRAWBRIDGE)) nb_avoid[z][y][x] = 1;
        if ((bits & 4) && r && p->room[r].kind == RK_DORM) nb_avoid[z][y][x] = 1;
        if ((bits & 8) && c->cell == NK_CELL_DOOR) for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
            if (pf_in(p, nx, ny, z) && p->c[z][ny][nx].room == room) nb_avoid[z][y][x] = 1; }
    }
}
static void cs_seed_kind(const Prefab *p, int kind) {
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
        if (r && p->room[r].kind == kind && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1; }
}
static int cs_walk_cells(const Prefab *p) { int n = 0;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
        if (r && p->room[r].kind == RK_WALLWALK && nb_walked[z][y][x]) n++; } return n; }
static NbCastleScore nb_castle(const Prefab *p) {
    NbCastleScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_CASTLE + 1) u = k;
    if (!u) return s;
    s.castles = 1; s.people = p->unitPeople[u];
    for (int c = 0; c < CS_COUNT; c++) s.need[c] = c != CS_KEEP;
    // CLOSED: night, gate shut, the drawbridge left down, no swimming
    cs_avoid(p, 1, 0); nb_hour = 22; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    int in = 0; for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) in += nb_walked[z][y][x] && p->c[z][y][x].room;
    s.can[CS_CLOSED] = !in; if (in) nb_note(NF_NORM, "at night the gate does not hold: someone walks in");
    // MOAT: every door open, drawbridge up, no swimming: never at the foot of a wall
    cs_avoid(p, 1 | 2, 0); nb_walk(p, u, WALK_NO_PAY);
    int dry = 0; static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int y = 0; y < p->h && !dry; y++) for (int x = 0; x < p->w && !dry; x++) {
        if (!nb_walked[0][y][x] || p->c[0][y][x].room) continue;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && (p->c[0][ny][nx].cell == NK_CELL_WALL || p->c[0][ny][nx].cell == NK_CELL_DOOR)) dry = 1; }
    }
    s.can[CS_MOAT] = !dry; if (dry) nb_note(NF_NORM, "a dry way across the moat to the foot of the walls");
    // BY DAY: the public over the bridge, into public rooms only
    cs_avoid(p, 1, 0); nb_hour = 12; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    int dayOk = 1, yardIn = 0; static uint8_t seenR[NB_MAXROOM]; memset(seenR, 0, sizeof seenR);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
        if (!r || !nb_walked[z][y][x] || seenR[r]) continue; seenR[r] = 1;
        if (p->room[r].kind == RK_YARD) yardIn = 1;
        if (!p->room[r].pub) { dayOk = 0; snprintf(m, sizeof m, "by day the public can walk into the %s", rk_name(p->room[r].kind)); nb_note(NF_NORM, m); } }
    if (!yardIn) { dayOk = 0; nb_note(NF_NORM, "by day the gate keeps everyone out of the courtyard"); }
    s.can[CS_DAY] = dayOk;
    // WALLS: the defenders from the courtyard
    int walkAll = 0, towers = 0, towersIn = 0;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && p->room[r].kind == RK_WALLWALK) walkAll++; }
    cs_avoid(p, 0, 0); cs_seed_kind(p, RK_YARD); nb_walk(p, u, WALK_SEEDED);
    s.walkCells = cs_walk_cells(p);
    memset(seenR, 0, sizeof seenR);
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_TOWER && p->room[r].cells) towers++;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
        if (r && p->room[r].kind == RK_TOWER && nb_walked[z][y][x] && !seenR[r]) { seenR[r] = 1; towersIn++; } }
    // WELL, FOOD (same walk)
    int well = 0, fire = 0, stores = 0, seats = 0, beds = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (t->kind == NB_FURN && t->type == NKP_FURN_WELL && nb_walk_reaches_thing(t)) well = 1;
        NbCap cap[4]; int nc = nb_caps(t->kind, t->type, cap);
        for (int k = 0; k < nc; k++) if (cap[k].cap == NK_CAP_SLEEPING) beds += cap[k].places;
        if (r && p->room[r].kind == RK_GREATHALL && t->kind == NB_FURN && t->type == NK_FURN_CHAIR && nb_walk_reaches_thing(t))
            for (int d = 0; d < 4; d++) { int j = pf_thing_at(p, t->x + dx[d], t->y + dy[d], t->z);
                if (j >= 0 && p->thing[j].kind == NB_FURN && p->thing[j].type == NK_FURN_TABLE) { seats++; break; } } }
    for (int w = 0; w < p->nworks; w++) { const NbWorks *W = &p->works[w]; int r = p->c[W->z][W->y][W->x].room;
        if (W->type == NK_WS_HEARTH && r && p->room[r].kind == RK_KITCHEN)
            for (int ty = 0; ty < 2; ty++) for (int tx = 0; tx < 2; tx++) if (nb_walked[W->z][W->y + ty][W->x + tx]) fire = 1; }
    for (int i = 0; i < p->npile; i++) { const NbPile *P = &p->pile[i]; int r = p->c[P->z][P->y][P->x].room;
        if (r && p->room[r].kind == RK_STORAGE && nb_walked[P->z][P->y][P->x]) stores = 1; }
    s.seats = seats; s.beds = beds;
    s.can[CS_WELL] = well; if (!well) nb_note(NF_NORM, "no well inside the walls");
    s.can[CS_FOOD] = fire && stores && seats * 2 >= s.people;
    if (!s.can[CS_FOOD]) { snprintf(m, sizeof m, "food: %s, %s, %d hall seats for %d (two sittings)", fire ? "a kitchen fire" : "no kitchen fire", stores ? "stores" : "no stores", seats, s.people); nb_note(NF_NORM, m); }
    s.can[CS_BEDS] = beds >= s.people; if (beds < s.people) { snprintf(m, sizeof m, "%d beds for %d people", beds, s.people); nb_note(NF_NORM, m); }
    int wallsOk = s.walkCells == walkAll && towersIn == towers;
    if (s.walkCells < walkAll) { snprintf(m, sizeof m, "%d m of the wall walk out of the defenders' reach", walkAll - s.walkCells); nb_note(NF_NORM, m); }
    if (towersIn < towers) { snprintf(m, sizeof m, "%d tower rooms out of reach", towers - towersIn); nb_note(NF_NORM, m); }
    if (wallsOk) {   // block each door on the way up in turn: the walk must stay whole
        static uint8_t onWay[NB_Z][NB_H][NB_W]; memcpy(onWay, nb_walked, sizeof onWay[0] * p->d);
        for (int z = 0; z < p->d && wallsOk; z++) for (int y = 0; y < p->h && wallsOk; y++) for (int x = 0; x < p->w && wallsOk; x++) {
            if (!onWay[z][y][x] || p->c[z][y][x].cell != NK_CELL_DOOR) continue;
            cs_avoid(p, 0, 0); nb_avoid[z][y][x] = 1; cs_seed_kind(p, RK_YARD); nb_walk(p, u, WALK_SEEDED);
            if (cs_walk_cells(p) < walkAll) { wallsOk = 0; nb_note(NF_NORM, "one door shut cuts the defenders off part of the wall walk"); }
        }
    }
    s.can[CS_WALLS] = wallsOk;
    // APART: to the lord's bedchambers without passing the barracks
    cs_avoid(p, 4, 0); cs_seed_kind(p, RK_YARD); nb_walk(p, u, WALK_SEEDED);
    int apart = 1; memset(seenR, 0, sizeof seenR);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && nb_walked[z][y][x]) seenR[r] = 1; }
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_BEDROOM && p->room[r].cells && !seenR[r]) apart = 0;
    s.can[CS_APART] = apart; if (!apart) nb_note(NF_NORM, "the lord's chamber only through the barracks");
    // KEEP: a great hall above ground is a keep's
    for (int r = 1; r < p->nroom; r++) {
        if (p->room[r].kind != RK_GREATHALL || p->room[r].z < 1 || !p->room[r].cells) continue;
        s.need[CS_KEEP] = 1;
        int doors = 0;
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++)
            if (p->c[z][y][x].cell == NK_CELL_DOOR) for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
                if (pf_in(p, nx, ny, z) && p->c[z][ny][nx].room == r) { doors++; break; } }
        cs_avoid(p, 8, r); cs_seed_kind(p, RK_GREATHALL);
        for (int z = 0; z < 1; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) nb_seed[z][y][x] = 0;   // the keep's hall only
        nb_walk(p, u, WALK_SEEDED);
        int out = 0, kwell = 0, kstore = 0, kbed = 0;
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int q = p->c[z][y][x].room;
            if (nb_walked[z][y][x] && q && (p->room[q].kind == RK_YARD || p->room[q].kind == RK_WALLWALK)) out = 1; }
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (!nb_walk_reaches_thing(t)) continue;
            if (t->type == NKP_FURN_WELL && t->kind == NB_FURN) kwell = 1;
            if (t->kind == NB_FURN && (t->type == NK_FURN_PLANK_BED || t->type == NKP_FURN_DOUBLE_BED)) kbed = 1; }
        for (int i = 0; i < p->npile; i++) if (nb_walked[p->pile[i].z][p->pile[i].y][p->pile[i].x]) kstore = 1;
        int ok = doors == 1 && !out && kwell && kstore && kbed;
        if (doors != 1) { snprintf(m, sizeof m, "the keep has %d doors (one, a storey up)", doors); nb_note(NF_NORM, m); }
        if (out) nb_note(NF_NORM, "the keep can be entered another way than its door");
        if (!kwell || !kstore || !kbed) nb_note(NF_NORM, "shut in, the keep lacks water, stores or a bed");
        s.can[CS_KEEP] = ok;
        break;
    }
    return s;
}

// ---------- UNITE norms: the brutalist slab's own (every flat and shop is judged by the usual checks) ----------
//   STEPFREE  every flat's front door reached from the street without a step (the lift stops at the corridors)
//   STREET    at noon the public reaches the shopping street, step-free
//   PRIVATE   at noon the public reaches no residents' corridor, roof, nursery or escape stair
//   DELIVER   at 07:00 (the street still shut) every shopkeeper gets from the ground to the stockroom with
//             their own keys, up the core, never through the residents' corridors or the roof
//   RAILINGS  the residents reach the roof terrace; nowhere anyone can walk borders a drop (a parapet or a
//             wall at every loggia and roof edge, a stair's own opening aside); the roof pool shallow
//   NURSERY   a toilet and a sink in the nursery
//   ESCAPE    every residents' corridor and the street: two independent ways out in a fire
enum { UN_STEPFREE, UN_STREET, UN_PRIVATE, UN_DELIVER, UN_ROOF, UN_NURSERY, UN_ESCAPE, UN_COUNT };
static const char *un_name(int c) { static const char *n[] = { "step-free", "street", "private", "deliveries", "railings", "nursery", "escape" }; return n[c]; }
typedef struct { int unites, flats, shops, can[UN_COUNT], need[UN_COUNT]; } NbUniteScore;
static int un_resident_corridor(const Prefab *p, int r) { return r && p->room[r].kind == RK_HALL && p->room[r].unit == 0 && !p->room[r].pub; }
static NbUniteScore nb_unite(const Prefab *p) {
    NbUniteScore s = { 0 };
    char m[96];
    int street = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_STREET && p->room[r].cells) street = 1;
    if (!street || !p->upDeliver) return s;
    s.unites = 1;
    int nu = p->nunit < 511 ? p->nunit : 511, res = 0;
    for (int u = 1; u <= nu; u++) { if (p->unitShop[u]) s.shops++; else if (p->unitPeople[u]) { s.flats++; if (!res) res = u; } }
    for (int c = 0; c < UN_COUNT; c++) s.need[c] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    // STEPFREE: a resident, no ramps or ladders; each flat's front door has a walked cell beside it
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int c = p->c[z][y][x].cell; if (nk_is_ramp(c) || nk_is_ladder(c)) nb_avoid[z][y][x] = 1; }
    nb_hour = 12; nb_walk(p, res, WALK_NO_PAY); nb_hour = -1;
    int doorOk = 0;
    for (int u = 1; u <= nu; u++) {
        if (p->unitShop[u] || !p->unitPeople[u]) continue;
        int ok = 0;
        for (int z = 0; z < p->d && !ok; z++) for (int y = 0; y < p->h && !ok; y++) for (int x = 0; x < p->w && !ok; x++) {
            if (p->c[z][y][x].cell != NK_CELL_DOOR || p->c[z][y][x].lock != u) continue;
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, z) && nb_walked[z][ny][nx] && un_resident_corridor(p, p->c[z][ny][nx].room)) ok = 1; }
        }
        doorOk += ok;
    }
    s.can[UN_STEPFREE] = doorOk == s.flats;
    if (doorOk < s.flats) { snprintf(m, sizeof m, "%d flats without a step-free way to the front door", s.flats - doorOk); nb_note(NF_NORM, m); }
    // STREET + PRIVATE: the public at noon (step-free for the street)
    nb_hour = 12; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;   // (nb_avoid still holds the ramps: step-free)
    int streetIn = 0;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && nb_walked[z][y][x] && p->room[r].kind == RK_STREET) streetIn = 1; }
    s.can[UN_STREET] = streetIn; if (!streetIn) nb_note(NF_NORM, "the public can't get to the shopping street step-free at noon");
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    nb_hour = 12; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    static uint8_t seen[NB_MAXROOM]; memset(seen, 0, sizeof seen); int priv = 1;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
        if (!r || !nb_walked[z][y][x] || seen[r] || p->room[r].pub) continue; seen[r] = 1;
        if (p->room[r].unit == 0) { priv = 0; snprintf(m, sizeof m, "the public can walk into the %s", rk_name(p->room[r].kind)); nb_note(NF_NORM, m); } }
    s.can[UN_PRIVATE] = priv;
    // DELIVER: each shopkeeper at 07:00 from the ground, never through a residents' corridor or the roof
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
        if (un_resident_corridor(p, r) || (r && (p->room[r].kind == RK_TERRACE || p->room[r].kind == RK_NURSERY))) nb_avoid[z][y][x] = 1; }
    int delivered = 0;
    for (int u = 1; u <= nu; u++) {
        if (!p->unitShop[u]) continue;
        nb_hour = 7; nb_walk(p, u, WALK_NO_PAY); nb_hour = -1;
        int ok = 0;
        for (int z = 0; z < p->d && !ok; z++) for (int y = 0; y < p->h && !ok; y++) for (int x = 0; x < p->w && !ok; x++) { int r = p->c[z][y][x].room;
            if (r && nb_walked[z][y][x] && p->room[r].unit == u && p->room[r].kind == RK_STOCK) ok = 1; }
        delivered += ok;
    }
    s.can[UN_DELIVER] = delivered == s.shops;
    if (delivered < s.shops) { snprintf(m, sizeof m, "%d shops no shopkeeper can stock before opening", s.shops - delivered); nb_note(NF_NORM, m); }
    // ROOF: the residents reach every terrace; no open edge; the pool shallow
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    nb_walk(p, res, WALK_NO_PAY);
    int roofOk = 1, open = 0, deep = 0;
    memset(seen, 0, sizeof seen);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        const NbCell *c = &p->c[z][y][x]; int r = c->room;
        if (!r || p->room[r].kind != RK_TERRACE) continue;
        if (nb_walked[z][y][x]) seen[r] = 1;
        if (c->water > 2) deep = 1;
    }
    // no edge to fall off: any cell anyone can reach (locks aside: every flat's loggias too) above the
    // ground, next to open air (a stair's opening over its own ramp aside), is a missing railing
    nb_reach(p, 1);
    for (int z = 1; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        if (!nb_reachable[z][y][x] || !pf_walkable(p, x, y, z)) continue;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
            if (!pf_in(p, nx, ny, z)) { open++; continue; }
            const NbCell *n = &p->c[z][ny][nx];
            if (n->cell == NK_CELL_AIR && !(n->flags & NB_FLOOR) && !pf_walkable(p, nx, ny, z) && !nk_is_ramp(p->c[z - 1][ny][nx].cell)) open++; }   // (furniture blocks a floor; a drop has none)
    }
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_TERRACE && p->room[r].cells && !seen[r]) { roofOk = 0; nb_note(NF_NORM, "a roof terrace the residents can't reach"); }
    if (open) { roofOk = 0; snprintf(m, sizeof m, "%d m of edge (a loggia, the roof) with no railing", open); nb_note(NF_NORM, m); }
    if (deep) { roofOk = 0; nb_note(NF_NORM, "the roof pool is too deep for a paddling pool"); }
    s.can[UN_ROOF] = roofOk;
    // NURSERY
    int nursery = 0, nwc = 0, nsink = 0;
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_NURSERY && p->room[r].cells) nursery = 1;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (!r || p->room[r].kind != RK_NURSERY) continue;
        if (nb_has_cap(t, NKP_CAP_TOILET)) nwc = 1; if (nb_has_cap(t, NKP_CAP_WASHING)) nsink = 1; }
    s.need[UN_NURSERY] = nursery; s.can[UN_NURSERY] = nwc && nsink;
    if (nursery && !(nwc && nsink)) nb_note(NF_NORM, "the nursery has no toilet or no sink");
    // ESCAPE
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) want[r] = un_resident_corridor(p, r) || p->room[r].kind == RK_STREET;
      int why, n, bad = nb_escape_rooms(p, want, 0, 0, &why, &n); s.can[UN_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "a %s: %d way%s out in a fire (2 needed)", p->room[bad].kind == RK_STREET ? "shopping street" : "corridor", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) { snprintf(m, sizeof m, "a %s: both ways out pass the same door", p->room[bad].kind == RK_STREET ? "shopping street" : "corridor"); nb_note(NF_NORM, m); } }
    return s;
}

// ---------- KOMMUNALKA norms: per communal apartment (a group: its families and its shared rooms) ----------
//   SPACE    every family room: at least 9 m2 a person (the Soviet sanitary norm)
//   STOVES   a stove for every two families in the shared kitchen
//   TABLES   a kitchen table for every family
//   MORNING  everyone through between 06:00 and 09:00: 10 minutes at a washing place (a bath, a sink,
//            the kitchen sink too) and 6 at a toilet: 18 people a washing place, 30 a toilet
//   ESCAPE   the apartment's corridor: two independent ways out (the paradnaya, the back stair)
enum { KM_SPACE, KM_STOVES, KM_TABLES, KM_MORNING, KM_ESCAPE, KM_COUNT };
static const char *km_name(int c) { static const char *n[] = { "space", "stoves", "kitchen tables", "morning queue", "escape" }; return n[c]; }
typedef struct { int flats, families, people, can[KM_COUNT], need[KM_COUNT]; } NbKommScore;
static NbKommScore nb_kommunalka(const Prefab *p) {
    NbKommScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511;
    // an apartment = a group with a shared KITCHEN (unit 0, grp g) and households of that group
    static int fam[256], ppl[256], stoves[256], tables[256], wash[256], wcs[256], kitchen[256];
    memset(fam, 0, sizeof fam); memset(ppl, 0, sizeof ppl); memset(stoves, 0, sizeof stoves); memset(tables, 0, sizeof tables);
    memset(wash, 0, sizeof wash); memset(wcs, 0, sizeof wcs); memset(kitchen, 0, sizeof kitchen);
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_KITCHEN && p->room[r].unit == 0 && p->room[r].grp && p->room[r].cells) kitchen[p->room[r].grp] = 1;
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_DINING && p->room[r].unit == 0 && p->room[r].grp) kitchen[p->room[r].grp] = 0;   // a canteen: a commune (nb_domkommuna), not a communal flat
    int any = 0; for (int g = 1; g < 256; g++) any |= kitchen[g];
    if (!any) return s;
    for (int u = 1; u <= nu; u++) { int g = p->unitGroup[u]; if (p->unitShop[u] || !p->unitPeople[u] || !kitchen[g]) continue; fam[g]++; ppl[g] += p->unitPeople[u]; s.families++; s.people += p->unitPeople[u]; }
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (!r || p->room[r].unit != 0 || !p->room[r].grp) continue;
        int g = p->room[r].grp;
        if (p->room[r].kind == RK_KITCHEN && nb_has_cap(t, NK_CAP_HEAT_SOURCE)) stoves[g]++;
        if (p->room[r].kind == RK_KITCHEN && t->kind == NB_FURN && t->type == NK_FURN_TABLE) tables[g]++;
        if (nb_has_cap(t, NKP_CAP_WASHING)) wash[g]++;
        if (nb_has_cap(t, NKP_CAP_TOILET)) wcs[g]++;
    }
    for (int c = 0; c < KM_COUNT; c++) s.need[c] = 1;
    int space = 1, st = 1, tb = 1, morn = 1;
    for (int g = 1; g < 256; g++) {
        if (!kitchen[g] || !fam[g]) continue;
        s.flats++;
        if (stoves[g] * 2 < fam[g]) { st = 0; snprintf(m, sizeof m, "%d stoves for %d families (one for every two)", stoves[g], fam[g]); nb_note(NF_NORM, m); }
        if (tables[g] < fam[g]) { tb = 0; snprintf(m, sizeof m, "%d kitchen tables for %d families", tables[g], fam[g]); nb_note(NF_NORM, m); }
        if (ppl[g] > 18 * wash[g]) { morn = 0; snprintf(m, sizeof m, "%d people, %d washing places: the morning queue overruns", ppl[g], wash[g]); nb_note(NF_NORM, m); }
        if (ppl[g] > 30 * wcs[g]) { morn = 0; snprintf(m, sizeof m, "%d people, %d toilet%s: the morning queue overruns", ppl[g], wcs[g], wcs[g] == 1 ? "" : "s"); nb_note(NF_NORM, m); }
    }
    // SPACE: a family's own rooms' area against its people
    static int area[512]; memset(area, 0, sizeof area);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
        if (r && p->room[r].unit > 0 && p->room[r].unit < 512) area[p->room[r].unit]++; }
    int crowdedN = 0;
    for (int u = 1; u <= nu; u++) { int g = p->unitGroup[u]; if (p->unitShop[u] || !p->unitPeople[u] || !kitchen[g]) continue;
        if (area[u] < 9 * p->unitPeople[u]) crowdedN++; }
    if (crowdedN) { space = 0; snprintf(m, sizeof m, "%d families below 9 m2 a person", crowdedN); nb_note(NF_NORM, m); }
    s.can[KM_SPACE] = space; s.can[KM_STOVES] = st; s.can[KM_TABLES] = tb; s.can[KM_MORNING] = morn;
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) want[r] = p->room[r].kind == RK_HALL && p->room[r].unit == 0 && p->room[r].grp && kitchen[p->room[r].grp];
      int why, n, bad = nb_escape_rooms(p, want, 0, 0, &why, &n); s.can[KM_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "an apartment corridor: %d way%s out in a fire (2 needed)", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) nb_note(NF_NORM, "an apartment corridor: both ways out pass the same door"); }
    return s;
}

// ---------- DOM-KOMMUNA norms: the commune's services (households without a kitchen are its point) ----------
//   MEALS     the canteen seats half the commune (two sittings), its kitchen cooks (fire, surface, water),
//             and every residents' corridor reaches it INDOORS (over the bridge: nobody goes out to eat)
//   SERVICES  the laundry (a sink), the library, the gym and the nursery (a wc and a sink): all indoors
//   ESCAPE    every residents' corridor: two independent ways out
enum { DK_MEALS, DK_SERVICES, DK_ESCAPE, DK_COUNT };
static const char *dk_name(int c) { static const char *n[] = { "meals", "services", "escape" }; return n[c]; }
typedef struct { int communes, households, noKitchen, people, seats, can[DK_COUNT], need[DK_COUNT]; } NbDomScore;
static NbDomScore nb_domkommuna(const Prefab *p) {
    NbDomScore s = { 0 };
    char m[96];
    int canteen = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_DINING && p->room[r].unit == 0 && p->room[r].grp && p->room[r].cells) canteen = r;
    if (!canteen) return s;
    int g = p->room[canteen].grp, nu = p->nunit < 511 ? p->nunit : 511, res = 0;
    s.communes = 1; for (int c = 0; c < DK_COUNT; c++) s.need[c] = 1;
    static uint8_t ownFire[512]; memset(ownFire, 0, sizeof ownFire);
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (r && p->room[r].unit > 0 && p->room[r].unit < 512 && nb_has_cap(t, NK_CAP_HEAT_SOURCE)) ownFire[p->room[r].unit] = 1; }
    for (int u = 1; u <= nu; u++) { if (p->unitShop[u] || !p->unitPeople[u] || p->unitGroup[u] != g) continue;
        s.households++; s.people += p->unitPeople[u]; if (!ownFire[u]) s.noKitchen++; if (!res) res = u; }
    if (!s.households) return (NbDomScore){ 0 };   // a shared canteen with no one living here (an office block's): not a commune
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    // seats, and the communal kitchen's fire + surface + water (in one detected room)
    int fire = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (r == canteen && t->kind == NB_FURN && t->type == NK_FURN_CHAIR)
            for (int d = 0; d < 4; d++) { int j = pf_thing_at(p, t->x + dx[d], t->y + dy[d], t->z); if (j >= 0 && p->thing[j].type == NK_FURN_TABLE && p->thing[j].kind == NB_FURN) { s.seats++; break; } }
        if (r && p->room[r].kind == RK_KITCHEN && p->room[r].unit == 0 && p->room[r].grp == g && nb_has_cap(t, NK_CAP_HEAT_SOURCE)) {
            int det = nb_det[t->z][t->y][t->x];
            if (det && nb_cap_in_room(p, NK_CAP_FLAT_SURFACE, t->z, det) && nb_cap_in_room(p, NK_CAP_WATER_SOURCE, t->z, det)) fire = 1; } }
    // INDOORS: a resident from the corridors, never on open ground (z0 without a floor or a room)
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { const NbCell *c = &p->c[z][y][x]; int r = c->room;
        if (r && p->room[r].kind == RK_HALL && p->room[r].unit == 0 && p->room[r].grp == g && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1;
        if (z == 0 && !r && c->cell == NK_CELL_AIR && !(c->flags & NB_FLOOR)) nb_avoid[z][y][x] = 1;
        if (r && rk_outdoor(p->room[r].kind)) nb_avoid[z][y][x] = 1; }
    nb_walk(p, res, WALK_SEEDED);
    static uint8_t in[NB_MAXROOM]; memset(in, 0, sizeof in);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_walked[z][y][x] && p->c[z][y][x].room) in[p->c[z][y][x].room] = 1;
    int meals = 1;
    if (!in[canteen]) { meals = 0; nb_note(NF_NORM, "the canteen can't be reached indoors"); }
    if (!fire) { meals = 0; nb_note(NF_NORM, "the communal kitchen can't cook (fire, a work surface and water in one room)"); }
    if (s.seats * 2 < s.people) { meals = 0; snprintf(m, sizeof m, "%d canteen seats for %d people (two sittings)", s.seats, s.people); nb_note(NF_NORM, m); }
    s.can[DK_MEALS] = meals;
    int svc = 1;
    static const int KIND[4] = { RK_LAUNDRY, RK_LIBRARY, RK_GYM, RK_NURSERY };
    for (int k = 0; k < 4; k++) {
        int found = 0, reach = 0, wc = 0, sink = 0;
        for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == KIND[k] && p->room[r].grp == g && p->room[r].cells) { found = 1; reach |= in[r];
            for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (p->c[t->z][t->y][t->x].room != r) continue;
                if (nb_has_cap(t, NKP_CAP_TOILET)) wc = 1; if (nb_has_cap(t, NKP_CAP_WASHING)) sink = 1; } }
        int ok = found && reach && (KIND[k] != RK_LAUNDRY || sink) && (KIND[k] != RK_NURSERY || (wc && sink));
        if (!ok) { svc = 0; snprintf(m, sizeof m, "the %s: %s", rk_name(KIND[k]), !found ? "missing" : !reach ? "not reached indoors" : "without its wc / sink"); nb_note(NF_NORM, m); }
    }
    s.can[DK_SERVICES] = svc;
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) want[r] = p->room[r].kind == RK_HALL && p->room[r].unit == 0 && p->room[r].grp == g;
      int why, n, bad = nb_escape_rooms(p, want, 0, 0, &why, &n); s.can[DK_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "a corridor: %d way%s out in a fire (2 needed)", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) nb_note(NF_NORM, "a corridor: both ways out pass the same door"); }
    return s;
}

// ---------- PANEL-BLOCK norms (a Khrushchyovka): the Soviet housing rules of 1958 ----------
//   LIFT     more than five storeys needs a lift (the reason they stopped at five)
//   SPACE    every flat: 9 m2 of living area (living room + bedrooms) a person; a kitchen of 5 m2 or more
//   THROUGH  no bedroom is WALK-THROUGH: blocking it leaves every other room of its flat reachable from
//            the front door (a walk-through living room is allowed: counted, it was the type's hallmark)
//   PANELS   every full-depth bearing wall stands on the 4 m axis grid (the panel factory's module)
enum { KN_LIFT, KN_SPACE, KN_THROUGH, KN_PANELS, KN_COUNT };
static const char *kn_name(int c) { static const char *n[] = { "lift", "space", "no bedroom passed through", "panel grid" }; return n[c]; }
typedef struct { int blocks, flats, storeys, throughLiving, can[KN_COUNT], need[KN_COUNT]; } NbKhrScore;
static NbKhrScore nb_khrushch(const Prefab *p, int axis0) {
    NbKhrScore s = { 0 };
    char m[96];
    // a panel block: households in stairwell groups, flats with a walk-through-checkable plan; recognised by
    // its stairs being group-keyed street doors AND no shared kitchens (not a kommunalka) AND no corridor
    int stairs = 0, corridors = 0;
    for (int r = 1; r < p->nroom; r++) { if (p->room[r].kind == RK_STAIR && p->room[r].unit == 0 && p->room[r].cells) stairs = 1;
        if ((p->room[r].kind == RK_HALL || p->room[r].kind == RK_KITCHEN || p->room[r].kind == RK_STREET) && p->room[r].unit == 0 && p->room[r].cells) corridors = 1; }
    if (!stairs || corridors || axis0 < 0) return s;
    int nu = p->nunit < 511 ? p->nunit : 511;
    for (int u = 1; u <= nu; u++) if (p->unitPeople[u] && !p->unitShop[u]) s.flats++;
    if (!s.flats) return s;
    s.blocks = 1; for (int c = 0; c < KN_COUNT; c++) s.need[c] = 1;
    // LIFT
    int lift = 0, top = 0;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[z][y][x].cell == NK_CELL_ELEVATOR) lift = 1;
        int r = p->c[z][y][x].room; if (r && p->room[r].unit > 0 && z + 1 > top) top = z + 1; }
    s.storeys = top; s.can[KN_LIFT] = top <= 5 || lift;
    if (!s.can[KN_LIFT]) { snprintf(m, sizeof m, "%d storeys and no lift (one from six up)", top); nb_note(NF_NORM, m); }
    // SPACE
    static int liv[512], kit[512]; memset(liv, 0, sizeof liv); memset(kit, 0, sizeof kit);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (!r) continue; int u = p->room[r].unit;
        if (u <= 0 || u >= 512) continue;
        if (p->room[r].kind == RK_LIVING || p->room[r].kind == RK_BEDROOM) liv[u]++;
        if (p->room[r].kind == RK_KITCHEN) kit[u]++; }
    int cramped = 0, smallKit = 0;
    for (int u = 1; u <= nu; u++) { if (!p->unitPeople[u] || p->unitShop[u]) continue;
        if (liv[u] < 9 * p->unitPeople[u]) cramped++; if (kit[u] < 5) smallKit++; }
    s.can[KN_SPACE] = !cramped && !smallKit;
    if (cramped) { snprintf(m, sizeof m, "%d flats below 9 m2 of living area a person", cramped); nb_note(NF_NORM, m); }
    if (smallKit) { snprintf(m, sizeof m, "%d kitchens under 5 m2", smallKit); nb_note(NF_NORM, m); }
    // THROUGH: per flat, from its front door (the door locked with its key), block each bedroom in turn
    int through = 0;
    for (int u = 1; u <= nu; u++) {
        if (!p->unitPeople[u] || p->unitShop[u]) continue;
        int dx0 = -1, dy0 = 0, dz0 = 0;
        for (int z = 0; z < p->d && dx0 < 0; z++) for (int y = 0; y < p->h && dx0 < 0; y++) for (int x = 0; x < p->w && dx0 < 0; x++)
            if (p->c[z][y][x].cell == NK_CELL_DOOR && p->c[z][y][x].lock == u) { dx0 = x; dy0 = y; dz0 = z; }
        if (dx0 < 0) continue;
        for (int b = 1; b < p->nroom; b++) {
            if (p->room[b].unit != u || !p->room[b].cells || (p->room[b].kind != RK_BEDROOM && p->room[b].kind != RK_LIVING)) continue;
            memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
            nb_seed[dz0][dy0][dx0] = 1;
            for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
                int r = p->c[z][y][x].room; if (r == b) nb_avoid[z][y][x] = 1;
                if (r && p->room[r].unit != u) nb_avoid[z][y][x] = 1; }   // stay inside the flat
            nb_walk(p, u, WALK_SEEDED);
            static uint8_t got[NB_MAXROOM]; memset(got, 0, sizeof got);
            for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_walked[z][y][x] && p->c[z][y][x].room) got[p->c[z][y][x].room] = 1;
            int cut = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && r != b && p->room[r].cells && !got[r]) cut = 1;
            if (cut) { if (p->room[b].kind == RK_LIVING) s.throughLiving++; else through++; }
        }
    }
    s.can[KN_THROUGH] = !through;
    if (through) { snprintf(m, sizeof m, "%d walk-through bedrooms", through); nb_note(NF_NORM, m); }
    if (s.throughLiving) { snprintf(m, sizeof m, "%d walk-through living rooms (the type's own)", s.throughLiving); nb_note(NF_NOTE, m); }
    // PANELS: a wall column spanning the block's whole depth at a floor is a bearing wall: on the grid?
    int off = 0;
    for (int z = 0; z < p->d; z++) for (int x = 0; x < p->w; x++) {
        int run = 0, best = 0, any = 0;
        for (int y = 0; y < p->h; y++) { int w = p->c[z][y][x].cell == NK_CELL_WALL || p->c[z][y][x].cell == NK_CELL_WINDOW || p->c[z][y][x].cell == NK_CELL_DOOR;
            run = w ? run + 1 : 0; if (run > best) best = run;
            int r = p->c[z][y][x].room; if (r && p->room[r].unit > 0) any = 1; }
        (void)any;
        if (best >= 12 && (x - axis0) % 4 != 0) { off++; break; }
    }
    s.can[KN_PANELS] = !off; if (off) nb_note(NF_NORM, "a bearing wall off the 4 m panel grid");
    return s;
}

// ---------- MICRORAYON norms: the district round the blocks (Soviet planning norms, walking metres) ----------
//   KINDERGARTEN  within 300 m walking of every section's street door
//   SHOP          the gastronom within 500 m
//   PLAYGROUND    one within 60 m (a playground in every yard)
//   SPACING       from every flat's window, straight out, no other block within 30 m (twice the height
//                 of five storeys: sun and privacy)
enum { MR_KINDER, MR_SHOP, MR_PLAY, MR_SPACING, MR_COUNT };
static const char *mr_name(int c) { static const char *n[] = { "kindergarten", "gastronom", "playground", "spacing" }; return n[c]; }
typedef struct { int districts, entrances, worst[MR_COUNT], can[MR_COUNT], need[MR_COUNT]; } NbMicroScore;
static int16_t mr_dist[NB_H][NB_W];
static NbMicroScore nb_microrayon(const Prefab *p) {
    NbMicroScore s = { 0 };
    char m[96];
    int play = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_PLAYGROUND && p->room[r].unit == 0 && p->room[r].cells) play = 1;   // a public playground (a school's yard is the school's)
    if (!play) return s;
    s.districts = 1; for (int c = 0; c < MR_COUNT; c++) s.need[c] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    #define MR_OPEN(X, Y) (pf_in(p, X, Y, 0) && pf_walkable(p, X, Y, 0) && p->c[0][Y][X].cell != NK_CELL_DOOR && \
        (!p->c[0][Y][X].room || rk_outdoor(p->room[p->c[0][Y][X].room].kind)))
    static const int LIMIT[3] = { 300, 500, 60 };
    for (int c = 0; c < 3; c++) s.worst[c] = 0;
    int unreached[3] = { 0 };
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        const NbCell *e = &p->c[0][y][x];
        if (e->cell != NK_CELL_DOOR || e->lock < NB_BLDKEY) continue;   // a section's street door (a group's key)
        s.entrances++;
        // walk the open ground from it
        static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, t = 0;
        for (int yy = 0; yy < p->h; yy++) for (int xx = 0; xx < p->w; xx++) mr_dist[yy][xx] = -1;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (MR_OPEN(nx, ny) && mr_dist[ny][nx] < 0) { mr_dist[ny][nx] = 1; qx[t] = nx; qy[t++] = ny; } }
        while (h < t) { int cx = qx[h], cy = qy[h++];
            for (int d = 0; d < 4; d++) { int nx = cx + dx[d], ny = cy + dy[d]; if (MR_OPEN(nx, ny) && mr_dist[ny][nx] < 0) { mr_dist[ny][nx] = mr_dist[cy][cx] + 1; qx[t] = nx; qy[t++] = ny; } } }
        int best[3] = { -1, -1, -1 };
        for (int yy = 0; yy < p->h; yy++) for (int xx = 0; xx < p->w; xx++) {
            const NbCell *c = &p->c[0][yy][xx];
            if (c->room && p->room[c->room].kind == RK_PLAYGROUND && mr_dist[yy][xx] >= 0 && (best[2] < 0 || mr_dist[yy][xx] < best[2])) best[2] = mr_dist[yy][xx];
            if (c->cell != NK_CELL_DOOR || !(c->flags & NB_PUBLIC_HOURS) || !c->lock || c->lock >= 512) continue;
            int k = p->unitShop[c->lock] == SHOP_KINDERGARTEN + 1 ? 0 : p->unitShop[c->lock] == SHOP_GROCER + 1 ? 1 : -1;
            if (k < 0) continue;
            for (int d = 0; d < 4; d++) { int nx = xx + dx[d], ny = yy + dy[d]; if (pf_in(p, nx, ny, 0) && mr_dist[ny][nx] >= 0 && (best[k] < 0 || mr_dist[ny][nx] + 1 < best[k])) best[k] = mr_dist[ny][nx] + 1; }
        }
        for (int k = 0; k < 3; k++) { if (best[k] < 0) unreached[k]++; else if (best[k] > s.worst[k]) s.worst[k] = best[k]; }
    }
    #undef MR_OPEN
    for (int k = 0; k < 3; k++) {
        s.can[k] = !unreached[k] && s.worst[k] <= LIMIT[k];
        if (unreached[k]) { snprintf(m, sizeof m, "%d entrances with no way to the %s", unreached[k], mr_name(k)); nb_note(NF_NORM, m); }
        else if (s.worst[k] > LIMIT[k]) { snprintf(m, sizeof m, "the %s %d m from an entrance (%d at most)", mr_name(k), s.worst[k], LIMIT[k]); nb_note(NF_NORM, m); }
    }
    // SPACING: from each window of a home, straight out: no other residential building within 30 m
    int close = 0, minGap = 999;
    for (int z = 1; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        if (p->c[z][y][x].cell != NK_CELL_WINDOW) continue;
        for (int d = 0; d < 4; d++) {
            int bx = x - dx[d], by = y - dy[d]; if (!pf_in(p, bx, by, z)) continue;
            int r = p->c[z][by][bx].room; if (!r || p->room[r].unit <= 0 || p->unitShop[p->room[r].unit] || !p->unitPeople[p->room[r].unit]) continue;
            // a home behind it: look out the other way
            for (int k = 1; k <= 30; k++) { int ox = x + dx[d] * k, oy = y + dy[d] * k; if (!pf_in(p, ox, oy, z)) break;
                const NbCell *c = &p->c[z][oy][ox];
                int home = 0;
                if (c->room && p->room[c->room].unit > 0 && !p->unitShop[p->room[c->room].unit] && p->unitPeople[p->room[c->room].unit]) home = 1;
                if ((c->cell == NK_CELL_WALL || c->cell == NK_CELL_WINDOW) && k > 1) home = 1;   // any wall of a block above the ground floor
                if (home && k > 1) { close++; if (k < minGap) minGap = k; break; } }
        }
    }
    s.can[MR_SPACING] = !close; s.worst[MR_SPACING] = minGap == 999 ? 0 : minGap;
    if (close) { snprintf(m, sizeof m, "%d windows see another block %d m away (30 at least)", close, minGap); nb_note(NF_NORM, m); }
    return s;
}

// ---------- FACTORY-KITCHEN norms (the lines themselves: flow.h; the kitchen hall: the workplace norms) ----------
//   SERVE  from every finished-food store the staff reach the servery without crossing the public canteen
//          (up the dumbwaiter: food never goes through the diners)
//   SEATS  the canteen seats at least 40 (a factory-kitchen's hall fed hundreds a sitting)
enum { FKN_SERVE, FKN_SEATS, FKN_COUNT };
static const char *fkn_name(int c) { static const char *n[] = { "serve", "seats" }; return n[c]; }
typedef struct { int kitchens, stores, seats, can[FKN_COUNT], need[FKN_COUNT]; } NbFkScore;
static NbFkScore nb_fkitchen(const Prefab *p) {
    NbFkScore s = { 0 };
    char m[96];
    int u = 0; for (int k = 1; k <= p->nunit && k < 512; k++) if (p->unitShop[k] == SHOP_FKITCHEN + 1) u = k;
    if (!u) return s;
    s.kitchens = 1; for (int c = 0; c < FKN_COUNT; c++) s.need[c] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    // SERVE: one walk per finished store (a pile at the hall's east end holding a cooked item)
    int served = 0;
    for (int i = 0; i < p->npile; i++) {
        const NbPile *P = &p->pile[i]; int r = p->c[P->z][P->y][P->x].room;
        if (!r || p->room[r].unit != u || p->room[r].kind != RK_WORKHALL || P->nitem != 1) continue;
        int it = P->item[0]; if (it != NK_ITEM_BREAD && it != NK_ITEM_COOKED_LENTILS && it != NK_ITEM_COOKED_MEAT) continue;
        s.stores++;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        for (int y = P->y; y < P->y + P->h; y++) for (int x = P->x; x < P->x + P->w; x++) if (pf_walkable(p, x, y, P->z)) nb_seed[P->z][y][x] = 1;
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int q = p->c[z][y][x].room; if (q && p->room[q].pub) nb_avoid[z][y][x] = 1; }
        nb_walk(p, u, WALK_SEEDED);
        int ok = 0;
        for (int z = 0; z < p->d && !ok; z++) for (int y = 0; y < p->h && !ok; y++) for (int x = 0; x < p->w && !ok; x++) { int q = p->c[z][y][x].room;
            if (q && nb_walked[z][y][x] && p->room[q].kind == RK_PROKITCHEN && p->room[q].unit == u) ok = 1; }
        served += ok;
    }
    s.can[FKN_SERVE] = s.stores && served == s.stores;
    if (!s.can[FKN_SERVE]) { snprintf(m, sizeof m, "%d of %d food stores can't reach the servery without crossing the canteen", s.stores - served, s.stores); nb_note(NF_NORM, m); }
    // SEATS
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (!r || p->room[r].unit != u || !p->room[r].pub || t->kind != NB_FURN || t->type != NK_FURN_CHAIR) continue;
        for (int d = 0; d < 4; d++) { int j = pf_thing_at(p, t->x + dx[d], t->y + dy[d], t->z); if (j >= 0 && p->thing[j].type == NK_FURN_TABLE && p->thing[j].kind == NB_FURN) { s.seats++; break; } } }
    s.can[FKN_SEATS] = s.seats >= 40;
    if (s.seats < 40) { snprintf(m, sizeof m, "the canteen seats %d (40 at least)", s.seats); nb_note(NF_NORM, m); }
    return s;
}

// ---------- BUSINESS BUILDING norms (a landlord with unitShop SHOP_OFFICES; its firms are SHOP_FIRM) ----------
//   PORTER    at noon, with the cells beside the PORTER'S DESK closed, no visitor from the street reaches an
//             upper floor (every way up passes the porter)
//   VISITORS  at noon a visitor reaches every showroom, and nothing that isn't public or open air
//   CLOSED    at 22:00 a visitor reaches no room indoors (the yard and the passages stay open)
//   STEP-FREE every upstairs showroom reached without a step (the lifts)
//   GOODS     every firm's storeroom reached from the yard by its own staff with a trolley: no steps, never
//             through the hall, a showroom, a lobby or another firm's rooms (the goods lifts and the galleries)
//   LORRIES   a lorry (3 x 3) drives through the building from one side street to the other, no reversing
//   TWO DOORS an office floor with 10 desks or more has two doors, each leading out (on its own) to the
//             gallery: the firm's escape (the Bouwbesluit: a big room needs two exits)
//   ESCAPE    every gallery, lobby, the hall, the terrace and the canteen reach 2 exits in a fire, and no
//             single door cuts them off
//   DAYLIGHT  every desk within 6 m of a glass window of its own room (why the GHG has an inner court)
//   TOILETS   per floor, the shared toilets: one per 15 desks on that floor, and a sink
//   CANTEEN   seats at tables for an eighth of the desks, that the firms' staff reach
enum { OF_PORTER, OF_VISIT, OF_CLOSED, OF_STEPFREE, OF_GOODS, OF_LORRY, OF_DOORS, OF_ESCAPE, OF_DAYLIGHT, OF_TOILETS, OF_CANTEEN, OF_COUNT };
static const char *of_name(int c) { static const char *n[] = { "porter", "visitors", "closed", "step-free", "goods", "lorries", "two doors", "escape", "daylight", "toilets", "canteen" }; return n[c]; }
typedef struct { int buildings, firms, desks, seats, can[OF_COUNT], need[OF_COUNT]; } NbOfficeScore;
static int of_room_reached(const Prefab *p, int r) {
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[z][y][x].room == r && nb_walked[z][y][x]) return 1;
    return 0;
}
static NbOfficeScore nb_office(const Prefab *p) {
    NbOfficeScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, land = 0;
    for (int u = 1; u <= nu; u++) { if (p->unitShop[u] == SHOP_OFFICES + 1) land = u; if (p->unitShop[u] == SHOP_FIRM + 1) s.firms++; }
    if (!land) return s;
    s.buildings = 1; for (int c = 0; c < OF_COUNT; c++) s.need[c] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    // ---- PORTER ----
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    int desks = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i];
        if (t->kind == NB_FURN && t->type == NKP_FURN_PORTER_DESK) for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, t->z)) nb_avoid[t->z][y][x] = 1; }
        int r = p->c[t->z][t->y][t->x].room; if (r && p->room[r].kind == RK_BUREAU && t->kind == NB_FURN && t->type == NKP_FURN_DESK) desks++; }
    s.desks = desks;
    nb_hour = 12; nb_walk(p, 0, WALK_NO_PAY);
    int up = 0; for (int z = 1; z < p->d && !up; z++) for (int y = 0; y < p->h && !up; y++) for (int x = 0; x < p->w && !up; x++) if (nb_walked[z][y][x]) up = 1;
    s.can[OF_PORTER] = !up; if (up) nb_note(NF_NORM, "a way upstairs that doesn't pass the porter");
    // ---- VISITORS (noon), STEP-FREE ----
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_walk(p, 0, WALK_NO_PAY);
    int lostShow = 0, wrong = 0;
    for (int r = 1; r < p->nroom; r++) { if (!p->room[r].cells) continue;
        int reached = of_room_reached(p, r);
        if (p->room[r].kind == RK_SHOWROOM && !reached) lostShow++;
        if (reached && !p->room[r].pub && !rk_outdoor(p->room[r].kind)) { wrong++; snprintf(m, sizeof m, "a visitor can walk into a %s", rk_name(p->room[r].kind)); nb_note(NF_NORM, m); } }
    if (lostShow) { snprintf(m, sizeof m, "%d showrooms a visitor can't reach at noon", lostShow); nb_note(NF_NORM, m); }
    s.can[OF_VISIT] = !lostShow && !wrong;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int c = p->c[z][y][x].cell; if (nk_is_ramp(c) || nk_is_ladder(c)) nb_avoid[z][y][x] = 1; }
    nb_walk(p, 0, WALK_NO_PAY);
    int noLift = 0;
    for (int r = 1; r < p->nroom; r++) if (p->room[r].cells && p->room[r].kind == RK_SHOWROOM && p->room[r].z > 0 && !of_room_reached(p, r)) noLift++;
    s.can[OF_STEPFREE] = !noLift; if (noLift) { snprintf(m, sizeof m, "%d upstairs showrooms with no step-free way (a lift)", noLift); nb_note(NF_NORM, m); }
    // ---- CLOSED ----
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    nb_hour = 22; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    int night = 0;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
        if (nb_walked[z][y][x] && r && !(rk_outdoor(p->room[r].kind) && z == 0)) night = 1; }
    s.can[OF_CLOSED] = !night; if (night) nb_note(NF_NORM, "a visitor gets into the building at 22:00");
    // ---- GOODS: per firm, from the yard ----
    int goodsBad = 0;
    for (int u = 1; u <= nu; u++) {
        if (p->unitShop[u] != SHOP_FIRM + 1) continue;
        int stock = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].kind == RK_STOCK && p->room[r].cells) stock = r;
        if (!stock) continue;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            const NbCell *c = &p->c[z][y][x]; int r = c->room;
            if (z == 0 && r && p->room[r].kind == RK_YARD) nb_seed[0][y][x] = 1;
            if (nk_is_ramp(c->cell) || nk_is_ladder(c->cell)) nb_avoid[z][y][x] = 1;
            if (r && ((p->room[r].pub && !rk_outdoor(p->room[r].kind)) || (p->room[r].unit > 0 && p->room[r].unit != u))) nb_avoid[z][y][x] = 1;
        }
        nb_walk(p, u, WALK_SEEDED);
        if (!of_room_reached(p, stock)) goodsBad++;
    }
    s.can[OF_GOODS] = !goodsBad; if (goodsBad) { snprintf(m, sizeof m, "%d firms' storerooms a trolley can't reach from the yard", goodsBad); nb_note(NF_NORM, m); }
    // ---- LORRIES: a 3 x 3 vehicle through the building, side street to side street ----
    { static uint8_t ok[NB_H][NB_W], seen[NB_H][NB_W], thing[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H];
      memset(thing, 0, sizeof thing); memset(seen, 0, sizeof seen);
      for (int i = 0; i < p->nthing; i++) if (p->thing[i].z == 0) thing[p->thing[i].y][p->thing[i].x] = 1;
      int ymin = p->h, ymax = -1;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].cell == NK_CELL_WALL) { if (y < ymin) ymin = y; if (y > ymax) ymax = y; }
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { const NbCell *c = &p->c[0][y][x];
          ok[y][x] = c->cell == NK_CELL_AIR && pf_walkable(p, x, y, 0) && !thing[y][x]; }
      int h = 0, n = 0, through = 0;
#define LORRY(X, Y) ((Y) - 1 > ymin && (Y) + 1 < ymax && (X) >= 1 && (X) <= p->w - 2 && ok[(Y)-1][(X)-1] && ok[(Y)-1][X] && ok[(Y)-1][(X)+1] && ok[Y][(X)-1] && ok[Y][X] && ok[Y][(X)+1] && ok[(Y)+1][(X)-1] && ok[(Y)+1][X] && ok[(Y)+1][(X)+1])
      for (int y = 1; y < p->h - 1; y++) if (LORRY(1, y)) { seen[y][1] = 1; qx[n] = 1; qy[n++] = y; }
      while (h < n && !through) { int x = qx[h], y = qy[h++]; if (x == p->w - 2) through = 1;
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (nx >= 0 && ny >= 0 && nx < p->w && ny < p->h && !seen[ny][nx] && LORRY(nx, ny)) { seen[ny][nx] = 1; qx[n] = nx; qy[n++] = ny; } } }
#undef LORRY
      s.can[OF_LORRY] = through; if (!through) nb_note(NF_NORM, "no way for a lorry through the building"); }
    // ---- TWO DOORS: each office floor of 10+ desks, two doors that each lead out on their own ----
    int doorsBad = 0;
    for (int r = 1; r < p->nroom; r++) {
        if (p->room[r].kind != RK_BUREAU || !p->room[r].cells) continue;
        int u = p->room[r].unit, n = 0, good = 0, z = p->room[r].z;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->z == z && t->kind == NB_FURN && t->type == NKP_FURN_DESK && p->c[t->z][t->y][t->x].room == r) n++; }
        if (n < 10) continue;
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            if (p->c[z][y][x].cell != NK_CELL_DOOR || !nb_door_of(p, r, x, y, z)) continue;
            for (int d = 0; d < 4; d++) { int bx = x + dx[d], by = y + dy[d]; if (!pf_in(p, bx, by, z)) continue;
                int r2 = p->c[z][by][bx].room; if (!r2 || r2 == r) continue;
                if (p->room[r2].unit != u) { good++; break; }   // straight onto the common parts
                int out = 0;   // a room of the firm's own: does it have a door of its own out (not back to the office)?
                for (int yy = 0; yy < p->h && !out; yy++) for (int xx = 0; xx < p->w && !out; xx++) {
                    if (p->c[z][yy][xx].cell != NK_CELL_DOOR || !nb_door_of(p, r2, xx, yy, z) || nb_door_of(p, r, xx, yy, z)) continue;
                    for (int e = 0; e < 4; e++) { int cx = xx + dx[e], cy = yy + dy[e]; if (!pf_in(p, cx, cy, z)) continue;
                        int r3 = p->c[z][cy][cx].room; if (r3 && p->room[r3].unit != u) out = 1; } }
                if (out) { good++; break; }
            }
        }
        if (good < 2) { doorsBad++; snprintf(m, sizeof m, "an office of %d desks with %d way%s out", n, good, good == 1 ? "" : "s"); nb_note(NF_NORM, m); }
    }
    s.can[OF_DOORS] = !doorsBad;
    // ---- ESCAPE ----
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind;
          want[r] = (p->room[r].unit == 0 || p->room[r].unit == land) && (k == RK_GALLERY || k == RK_HALL || k == RK_LOBBY || k == RK_TERRACE || k == RK_DINING); }
      int why, n, bad = nb_escape_rooms(p, want, 0, 0, &why, &n);
      s.can[OF_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "the %s (floor %d): %d way%s out in a fire (2 needed)", rk_name(p->room[bad].kind), p->room[bad].z, n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) { snprintf(m, sizeof m, "the %s (floor %d): both ways out pass the same door", rk_name(p->room[bad].kind), p->room[bad].z); nb_note(NF_NORM, m); } }
    // ---- DAYLIGHT ----
    int dark = 0;
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
        if (t->kind != NB_FURN || t->type != NKP_FURN_DESK || !r || p->room[r].kind != RK_BUREAU) continue;
        int lit = 0;
        for (int y = t->y - 6; y <= t->y + 6 && !lit; y++) for (int x = t->x - 6; x <= t->x + 6 && !lit; x++) {
            if (!pf_in(p, x, y, t->z) || (x - t->x) * (x - t->x) + (y - t->y) * (y - t->y) > 36) continue;
            const NbCell *c = &p->c[t->z][y][x];
            if (c->cell != NK_CELL_WINDOW || c->wallMat != NK_MAT_GLASS) continue;
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, t->z) && p->c[t->z][ny][nx].room == r) lit = 1; }
        }
        if (!lit) dark++;
    }
    s.can[OF_DAYLIGHT] = !dark; if (dark) { snprintf(m, sizeof m, "%d desks more than 6 m from a window", dark); nb_note(NF_NORM, m); }
    // ---- TOILETS per floor ----
    int wcBad = 0;
    for (int z = 0; z < p->d; z++) {
        int dz = 0, wc = 0, sink = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->z != z) continue; int r = p->c[t->z][t->y][t->x].room; if (!r) continue;
            if (p->room[r].kind == RK_BUREAU && t->kind == NB_FURN && t->type == NKP_FURN_DESK) dz++;
            if (p->room[r].unit == 0 && p->room[r].grp && !p->room[r].pub) { if (nb_has_cap(t, NKP_CAP_TOILET)) wc++; if (nb_has_cap(t, NKP_CAP_WASHING)) sink = 1; } }
        if (!dz) continue;
        int need = (dz + 14) / 15;
        if (wc < need || !sink) { wcBad++; snprintf(m, sizeof m, "floor %d: %d toilets for %d desks (%d needed)%s", z, wc, dz, need, sink ? "" : ", no sink"); nb_note(NF_NORM, m); }
    }
    s.can[OF_TOILETS] = !wcBad;
    // ---- CANTEEN: seats at tables the firms' staff reach ----
    { int firm = 0; for (int u = 1; u <= nu && !firm; u++) if (p->unitShop[u] == SHOP_FIRM + 1) firm = u;
      if (firm) nb_walk(p, firm, WALK_ALL_EDGES);
      int seats = 0;
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
          if (!r || p->room[r].kind != RK_DINING || p->room[r].unit != 0 || t->kind != NB_FURN || t->type != NK_FURN_CHAIR || !firm || !nb_walk_reaches_thing(t)) continue;
          for (int d = 0; d < 4; d++) { int j = pf_thing_at(p, t->x + dx[d], t->y + dy[d], t->z); if (j >= 0 && p->thing[j].kind == NB_FURN && p->thing[j].type == NK_FURN_TABLE) { seats++; break; } } }
      s.seats = seats; int need = (desks + 7) / 8;
      s.can[OF_CANTEEN] = seats >= need; if (seats < need) { snprintf(m, sizeof m, "the canteen seats %d for %d desks (%d needed)", seats, desks, need); nb_note(NF_NORM, m); } }
    return s;
}

// ---------- PRIMARY SCHOOL norms (unitShop SHOP_SCHOOL), close to Dutch practice of the 1990s, simplified ----------
//   CLASSES   every group a room: a classroom seats a class of 28 at tables (an infants' room 24), with the
//             teacher's desk; three classrooms (groups 3-8) for every two infants' rooms (groups 1-2)
//   SPACE     2 m2 of classroom per pupil
//   DAYLIGHT  every pupil's seat within 6 m of a glass window of its own room
//   TOILETS   per floor, a toilet per 15 pupils (groups 3-8) and a sink, reached from the hall (not through
//             the infants' rooms)
//   INFANTS   every infants' room reaches a toilet, a sink and its own yard without crossing the hall
//   YARD      3 m2 of yard per pupil: the infants' yard for the infants, the playground for the rest (reached
//             from the hall)
//   FENCED    at break (10:00), from each yard, no child gets out to the street or into the other yard
//             without going through the building: the fence holds and the gate is shut
//   TEACHERS  the teachers' room seats a teacher per group (4 a stream of 8 groups... 8) plus 2 at a table,
//             and the staff have their own toilet
//   GYM       a gym of 100 m2 or more reached from the hall indoors, two changing rooms with showers
//   ESCAPE    every classroom, infants' room, gym, library and the hall reach 2 exits in a fire, and no door
//             but a room's own lies on both ways out
//   HOURS     at 8:00 a child from the street reaches every classroom; at 22:00 nothing indoors
enum { SN_CLASSES, SN_SPACE, SN_DAYLIGHT, SN_TOILETS, SN_INFANTS, SN_YARD, SN_FENCED, SN_TEACHERS, SN_GYM, SN_ESCAPE, SN_HOURS, SN_COUNT };
static const char *sn_name(int c) { static const char *n[] = { "classes", "space", "daylight", "toilets", "infants", "yard", "fenced", "teachers", "gym", "escape", "hours" }; return n[c]; }
typedef struct { int schools, classes, nurseries, pupils, kleuters, can[SN_COUNT], need[SN_COUNT]; } NbSchoolScore;
static int sn_at_table(const Prefab *p, const NbThing *t) {   // a chair next to a table
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    if (t->kind != NB_FURN || t->type != NK_FURN_CHAIR) return 0;
    for (int d = 0; d < 4; d++) { int j = pf_thing_at(p, t->x + dx[d], t->y + dy[d], t->z); if (j >= 0 && p->thing[j].kind == NB_FURN && p->thing[j].type == NK_FURN_TABLE) return 1; }
    return 0;
}
static NbSchoolScore nb_school(const Prefab *p) {
    NbSchoolScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, sch = 0;
    for (int u = 1; u <= nu; u++) if (p->unitShop[u] == SHOP_SCHOOL + 1) sch = u;
    if (!sch) return s;
    s.schools = 1; for (int c = 0; c < SN_COUNT; c++) s.need[c] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    static int seats[NB_MAXROOM], desk[NB_MAXROOM], area[NB_MAXROOM];
    memset(seats, 0, sizeof seats); memset(desk, 0, sizeof desk); memset(area, 0, sizeof area);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) area[p->c[z][y][x].room]++;
    int dark = 0, staffSeats = 0, staffWc = 0;
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r) continue;
        int k = p->room[r].kind;
        if ((k == RK_CLASSROOM || k == RK_NURSERY) && t->kind == NB_FURN && t->type == NKP_FURN_DESK) desk[r] = 1;
        if ((k == RK_CLASSROOM || k == RK_NURSERY) && sn_at_table(p, t)) {
            seats[r]++;
            int lit = 0;
            for (int y = t->y - 6; y <= t->y + 6 && !lit; y++) for (int x = t->x - 6; x <= t->x + 6 && !lit; x++) {
                if (!pf_in(p, x, y, t->z) || (x - t->x) * (x - t->x) + (y - t->y) * (y - t->y) > 36) continue;
                const NbCell *c = &p->c[t->z][y][x]; if (c->cell != NK_CELL_WINDOW || c->wallMat != NK_MAT_GLASS) continue;
                for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, t->z) && p->c[t->z][ny][nx].room == r) lit = 1; }
            }
            if (!lit) dark++;
        }
        if (k == RK_STAFF && !p->room[r].pub && sn_at_table(p, t)) staffSeats++;
        if (!p->room[r].pub && p->room[r].unit == sch && nb_has_cap(t, NKP_CAP_TOILET)) staffWc = 1;
    }
    // CLASSES, SPACE
    int classBad = 0, spaceBad = 0;
    for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; if ((k != RK_CLASSROOM && k != RK_NURSERY) || !p->room[r].cells) continue;
        int want = k == RK_NURSERY ? 24 : 28;
        if (k == RK_NURSERY) { s.nurseries++; s.kleuters += seats[r]; } else { s.classes++; s.pupils += seats[r]; }
        if (seats[r] < want || !desk[r]) { classBad++; snprintf(m, sizeof m, "a %s seats %d at tables (%d)%s", rk_name(k), seats[r], want, desk[r] ? "" : ", no teacher's desk"); nb_note(NF_NORM, m); }
        if (area[r] < 2 * seats[r]) { spaceBad++; snprintf(m, sizeof m, "a %s: %d m2 for %d pupils (2 m2 each)", rk_name(k), area[r], seats[r]); nb_note(NF_NORM, m); } }
    if (s.classes * 2 < s.nurseries * 3) { classBad++; snprintf(m, sizeof m, "%d classrooms for %d infants' rooms (3 for every 2)", s.classes, s.nurseries); nb_note(NF_NORM, m); }
    s.can[SN_CLASSES] = !classBad; s.can[SN_SPACE] = !spaceBad;
    s.can[SN_DAYLIGHT] = !dark; if (dark) { snprintf(m, sizeof m, "%d pupils' seats more than 6 m from a window", dark); nb_note(NF_NORM, m); }
    // TOILETS: from the hall, at 11:00, not through the infants' rooms
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (!r) continue;
        if (p->room[r].kind == RK_HALL && p->room[r].unit == sch) nb_seed[z][y][x] = 1;
        if (p->room[r].kind == RK_NURSERY) nb_avoid[z][y][x] = 1; }
    nb_hour = 11; nb_walk(p, 0, WALK_SEEDED);
    int wcBad = 0, plReached = 0;
    static uint8_t plHall[NB_MAXROOM]; memset(plHall, 0, sizeof plHall);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && nb_walked[z][y][x] && p->room[r].kind == RK_PLAYGROUND) plHall[r] = 1; }
    for (int z = 0; z < p->d; z++) {
        int pz = 0, wc = 0, sink = 0;
        for (int r = 1; r < p->nroom; r++) if (p->room[r].z == z && p->room[r].kind == RK_CLASSROOM) pz += seats[r];
        if (!pz) continue;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
            if (t->z != z || !r || !p->room[r].pub || p->room[r].kind != RK_WC || !nb_walk_reaches_thing(t)) continue;
            if (nb_has_cap(t, NKP_CAP_TOILET)) wc++; if (nb_has_cap(t, NKP_CAP_WASHING)) sink = 1; }
        int need = (pz + 14) / 15;
        if (wc < need || !sink) { wcBad++; snprintf(m, sizeof m, "floor %d: %d pupils' toilets for %d pupils (%d needed)%s", z, wc, pz, need, sink ? "" : ", no sink"); nb_note(NF_NORM, m); }
    }
    s.can[SN_TOILETS] = !wcBad;
    // INFANTS: each infants' room, not through the hall
    int infBad = 0;
    static uint8_t kyard[NB_MAXROOM]; memset(kyard, 0, sizeof kyard);
    for (int r = 1; r < p->nroom; r++) {
        if (p->room[r].kind != RK_NURSERY || !p->room[r].cells) continue;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int q = p->c[z][y][x].room;
            if (q == r) nb_seed[z][y][x] = 1; if (q && p->room[q].kind == RK_HALL) nb_avoid[z][y][x] = 1; }
        nb_walk(p, 0, WALK_SEEDED);
        int wc = 0, sink = 0, yard = 0;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int q = p->c[t->z][t->y][t->x].room;
            if (!q || !p->room[q].pub || p->room[q].kind != RK_WC || !nb_walk_reaches_thing(t)) continue;
            if (nb_has_cap(t, NKP_CAP_TOILET)) wc = 1; if (nb_has_cap(t, NKP_CAP_WASHING)) sink = 1; }
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int q = p->c[0][y][x].room; if (q && nb_walked[0][y][x] && p->room[q].kind == RK_PLAYGROUND) { yard = 1; kyard[q] = 1; } }
        if (!wc || !sink || !yard) { infBad++; snprintf(m, sizeof m, "an infants' room without its own %s", !wc ? "toilet" : !sink ? "sink" : "yard"); nb_note(NF_NORM, m); }
    }
    s.can[SN_INFANTS] = !infBad;
    // YARD: areas
    int kArea = 0, pArea = 0;
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_PLAYGROUND && p->room[r].unit == sch) { if (kyard[r]) kArea += area[r]; else if (plHall[r]) pArea += area[r]; }
    s.can[SN_YARD] = kArea >= 3 * s.kleuters && pArea >= 3 * s.pupils;
    if (kArea < 3 * s.kleuters) { snprintf(m, sizeof m, "the infants' yard: %d m2 for %d (3 m2 each)", kArea, s.kleuters); nb_note(NF_NORM, m); }
    if (pArea < 3 * s.pupils) { snprintf(m, sizeof m, "the playground: %d m2 for %d pupils (3 m2 each)", pArea, s.pupils); nb_note(NF_NORM, m); }
    // FENCED: from each yard at 10:00, not through the building
    int leak = 0;
    for (int r = 1; r < p->nroom && !leak; r++) {
        if (p->room[r].kind != RK_PLAYGROUND || p->room[r].unit != sch || !p->room[r].cells) continue;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int q = p->c[0][y][x].room;
            if (q == r) nb_seed[0][y][x] = 1;
            if (q && q != r && !rk_outdoor(p->room[q].kind)) nb_avoid[0][y][x] = 1; }
        nb_hour = 10; nb_walk(p, 0, WALK_SEEDED);
        for (int y = 0; y < p->h && !leak; y++) for (int x = 0; x < p->w && !leak; x++) { if (!nb_walked[0][y][x] || p->c[0][y][x].cell == NK_CELL_DOOR) continue; int q = p->c[0][y][x].room;
            if (!q || (q != r && p->room[q].kind == RK_PLAYGROUND)) leak = 1; }
        if (leak) { snprintf(m, sizeof m, "a child can get out of the %s at break", kyard[r] ? "infants' yard" : "playground"); nb_note(NF_NORM, m); }
    }
    s.can[SN_FENCED] = !leak;
    // TEACHERS
    int teachers = s.nurseries * 4 + 2;
    s.can[SN_TEACHERS] = staffSeats >= teachers && staffWc;
    if (!s.can[SN_TEACHERS]) { snprintf(m, sizeof m, "the teachers' room seats %d for %d teachers%s", staffSeats, teachers, staffWc ? "" : ", no staff toilet"); nb_note(NF_NORM, m); }
    // GYM: indoors from the hall
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { const NbCell *c = &p->c[z][y][x]; int r = c->room;
        if (r && p->room[r].kind == RK_HALL && p->room[r].unit == sch) nb_seed[z][y][x] = 1;
        if (c->cell != NK_CELL_DOOR && (!r || rk_outdoor(p->room[r].kind))) nb_avoid[z][y][x] = 1; }
    nb_hour = 11; nb_walk(p, 0, WALK_SEEDED);
    int gym = 0, changing = 0;
    for (int r = 1; r < p->nroom; r++) { if (!p->room[r].cells || !of_room_reached(p, r)) continue;
        if (p->room[r].kind == RK_GYM && area[r] >= 100) gym = 1;
        if (p->room[r].kind == RK_CHANGING) { int sh = 0; for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (p->c[t->z][t->y][t->x].room == r && t->type == NKP_FURN_SHOWER && t->kind == NB_FURN) sh = 1; } changing += sh; } }
    s.can[SN_GYM] = gym && changing >= 2;
    if (!s.can[SN_GYM]) { snprintf(m, sizeof m, "%s, %d changing rooms with a shower (2)", gym ? "a gym" : "no gym of 100 m2 reached indoors", changing); nb_note(NF_NORM, m); }
    // ESCAPE
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; want[r] = p->room[r].unit == sch && (k == RK_CLASSROOM || k == RK_NURSERY || k == RK_GYM || k == RK_HALL || k == RK_LIBRARY); }
      int why, n, bad = nb_escape_rooms(p, want, 1, 0, &why, &n);
      s.can[SN_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "a %s (floor %d): %d way%s out in a fire (2 needed)", rk_name(p->room[bad].kind), p->room[bad].z, n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) { snprintf(m, sizeof m, "a %s (floor %d): both ways out pass the same door", rk_name(p->room[bad].kind), p->room[bad].z); nb_note(NF_NORM, m); } }
    // HOURS
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    nb_hour = 8; nb_walk(p, 0, WALK_NO_PAY);
    int shut = 0; for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; if ((k == RK_CLASSROOM || k == RK_NURSERY) && p->room[r].cells && !of_room_reached(p, r)) shut++; }
    nb_hour = 22; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    int night = 0; for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (nb_walked[z][y][x] && r && !rk_outdoor(p->room[r].kind)) night = 1; }
    s.can[SN_HOURS] = !shut && !night;
    if (shut) { snprintf(m, sizeof m, "%d classrooms a child can't reach at 8:00", shut); nb_note(NF_NORM, m); }
    if (night) nb_note(NF_NORM, "the school is open at 22:00");
    return s;
}

// ---------- GP PRACTICE norms (unitShop SHOP_GP) ----------
//   COUNTER   at 10:00 a patient from the street reaches the intake desk, and the assistants reach it
//   WAITING   bench places in the waiting room: 4 for every consulting room
//   PRIVACY   from the waiting room a patient reaches every consulting room without passing through another
//             consulting or treatment room, and no treatment room except through its own consulting room
//   TREATMENT every consulting room has its treatment room behind it: a couch, a sink, no other door
//   STAFF     the staff from the back alley reach the back door of every consulting room, the assistants'
//             room and the staff room without crossing the waiting room, the hall or anyone's consultation
//   WC        a patients' toilet and a sink, reached from the waiting room
//   ESCAPE    the waiting room, the hall and the patients' corridor: 2 exits in a fire, no single door on both ways
//   HOURS     at 10:00 the waiting room is open to the street; at 22:00 nothing of the practice
enum { GP_COUNTER, GP_WAITING, GP_PRIVACY, GP_TREAT, GP_STAFF, GP_WC, GP_ESCAPE, GP_HOURS, GP_COUNT };
static const char *gpn_name(int c) { static const char *n[] = { "counter", "waiting", "privacy", "treatment", "staff route", "wc", "escape", "hours" }; return n[c]; }
typedef struct { int practices, consults, places, can[GP_COUNT], need[GP_COUNT]; } NbGpScore;
static void gp_seed_room(const Prefab *p, int kind, int unit) {
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && p->room[r].kind == kind && p->room[r].unit == unit) nb_seed[z][y][x] = 1; }
}
static NbGpScore nb_gp(const Prefab *p) {
    NbGpScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_GP + 1) u = k;
    if (!u) return s;
    s.practices = 1; for (int c = 0; c < GP_COUNT; c++) s.need[c] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_CONSULT && p->room[r].unit == u && p->room[r].cells) s.consults++;
#define GP_CLINIC(k) ((k) == RK_CONSULT || (k) == RK_EXAM)
    // ---- from the waiting room, keeping out of every consultation ----
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    gp_seed_room(p, RK_WAITING, u);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && p->room[r].kind == RK_CONSULT) nb_avoid[z][y][x] = 1; }
    nb_hour = 10; nb_walk(p, 0, WALK_SEEDED);
    int examLeak = 0, places = 0, wc = 0, sink = 0;
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_EXAM && p->room[r].unit == u && p->room[r].cells && of_room_reached(p, r)) {
        int own = 0;   // the assistants' treatment room is off the corridor on purpose: a treatment room counts as leaked only if a consulting room is its door
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].cell == NK_CELL_DOOR && nb_door_of(p, r, x, y, 0))
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room && p->room[p->c[0][ny][nx].room].kind == RK_CONSULT) own = 1; }
        if (own) examLeak++; }
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || p->room[r].unit != u || !nb_walk_reaches_thing(t)) continue;
        if (p->room[r].kind == RK_WAITING && t->kind == NB_FURN && t->type == NKP_FURN_BENCH) places += 3;
        if (p->room[r].kind == RK_WC && p->room[r].pub) { if (nb_has_cap(t, NKP_CAP_TOILET)) wc = 1; if (nb_has_cap(t, NKP_CAP_WASHING)) sink = 1; } }
    s.places = places;
    s.can[GP_WAITING] = places >= 4 * s.consults; if (!s.can[GP_WAITING]) { snprintf(m, sizeof m, "%d places in the waiting room for %d doctors (4 each)", places, s.consults); nb_note(NF_NORM, m); }
    s.can[GP_WC] = wc && sink; if (!s.can[GP_WC]) nb_note(NF_NORM, "no patients' toilet with a sink off the waiting room");
    // each consulting room, through no other
    int through = 0;
    for (int k = 1; k < p->nroom; k++) {
        if (p->room[k].kind != RK_CONSULT || p->room[k].unit != u || !p->room[k].cells) continue;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        gp_seed_room(p, RK_WAITING, u);
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && r != k && GP_CLINIC(p->room[r].kind)) nb_avoid[z][y][x] = 1; }
        nb_walk(p, 0, WALK_SEEDED);
        if (!of_room_reached(p, k)) through++;
    }
    s.can[GP_PRIVACY] = !examLeak && !through;
    if (examLeak) { snprintf(m, sizeof m, "%d treatment rooms reached without their consulting room", examLeak); nb_note(NF_NORM, m); }
    if (through) { snprintf(m, sizeof m, "%d consulting rooms only through someone else's consultation", through); nb_note(NF_NORM, m); }
    // TREATMENT: per consulting room, a treatment room behind it (couch + sink, its only door into it)
    int treatBad = 0;
    for (int k = 1; k < p->nroom; k++) {
        if (p->room[k].kind != RK_CONSULT || p->room[k].unit != u || !p->room[k].cells) continue;
        int good = 0;
        for (int y = 0; y < p->h && !good; y++) for (int x = 0; x < p->w && !good; x++) {
            if (p->c[0][y][x].cell != NK_CELL_DOOR || !nb_door_of(p, k, x, y, 0)) continue;
            for (int d = 0; d < 4 && !good; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue; int e = p->c[0][ny][nx].room;
                if (!e || p->room[e].kind != RK_EXAM) continue;
                int doors = 0, couch = 0, wsink = 0;
                for (int yy = 0; yy < p->h; yy++) for (int xx = 0; xx < p->w; xx++) if (p->c[0][yy][xx].cell == NK_CELL_DOOR && nb_door_of(p, e, xx, yy, 0)) doors++;
                for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (p->c[t->z][t->y][t->x].room != e) continue; if (t->kind == NB_FURN && t->type == NKP_FURN_COUCH) couch = 1; if (nb_has_cap(t, NKP_CAP_WASHING)) wsink = 1; }
                good = doors == 1 && couch && wsink; }
        }
        if (!good) treatBad++;
    }
    s.can[GP_TREAT] = !treatBad; if (treatBad) { snprintf(m, sizeof m, "%d consulting rooms without their own treatment room (couch, sink)", treatBad); nb_note(NF_NORM, m); }
    // COUNTER
    int desk = 0, deskStaff = 0;
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_walk(p, 0, WALK_NO_PAY);
    for (int i = 0; i < p->nthing; i++) if (p->thing[i].type == NKP_FURN_INTAKE_DESK && p->thing[i].kind == NB_FURN && nb_walk_reaches_thing(&p->thing[i])) desk = 1;
    nb_hour = -1; nb_walk(p, u, WALK_ALL_EDGES);
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->type != NKP_FURN_INTAKE_DESK || t->kind != NB_FURN) continue;
        for (int d = 0; d < 4; d++) { int x = t->x + dx[d], y = t->y + dy[d]; if (pf_in(p, x, y, 0) && nb_walked[0][y][x]) deskStaff = 1; } }
    s.can[GP_COUNTER] = desk && deskStaff; if (!s.can[GP_COUNTER]) nb_note(NF_NORM, "no intake desk the patients and the assistants both reach");
    // STAFF ROUTE: from the alley (the back row of the site)
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int x = 0; x < p->w; x++) nb_seed[0][0][x] = 1;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (!r) continue; int k = p->room[r].kind;
        if (GP_CLINIC(k) || k == RK_WAITING || k == RK_LOBBY) nb_avoid[z][y][x] = 1; }
    nb_walk(p, u, WALK_SEEDED);   // (the assistants work at the front: they may use the patients' corridor)
    int staffBad = 0;
    for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].cells && p->room[r].kind == RK_OFFICE && !of_room_reached(p, r)) staffBad++;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && p->room[r].pub) nb_avoid[z][y][x] = 1; }
    nb_walk(p, u, WALK_SEEDED);   // the doctors: their consulting rooms from the staff side, never through the patients' parts
    for (int r = 1; r < p->nroom; r++) {
        if (p->room[r].unit != u || !p->room[r].cells) continue; int k = p->room[r].kind;
        if (k == RK_CONSULT) { int ok = 0; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_walked[0][y][x] && p->c[0][y][x].cell == NK_CELL_DOOR && nb_door_of(p, r, x, y, 0)) ok = 1; if (!ok) staffBad++; }
        if (k == RK_STAFF && !of_room_reached(p, r)) staffBad++;
    }
    s.can[GP_STAFF] = !staffBad; if (staffBad) { snprintf(m, sizeof m, "%d staff rooms or consulting rooms the staff reach only through the patients", staffBad); nb_note(NF_NORM, m); }
    // ESCAPE
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; want[r] = p->room[r].unit == u && p->room[r].pub && (k == RK_WAITING || k == RK_LOBBY || k == RK_HALL); }
      int why, n, bad = nb_escape_rooms(p, want, 1, 0, &why, &n);
      s.can[GP_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "the %s: %d way%s out in a fire (2 needed)", rk_name(p->room[bad].kind), n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) { snprintf(m, sizeof m, "the %s: both ways out pass the same door", rk_name(p->room[bad].kind)); nb_note(NF_NORM, m); } }
    // HOURS
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    nb_hour = 10; nb_walk(p, 0, WALK_NO_PAY);
    int open = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_WAITING && p->room[r].unit == u && of_room_reached(p, r)) open = 1;
    nb_hour = 22; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    int night = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].cells && of_room_reached(p, r)) night = 1;
    s.can[GP_HOURS] = open && !night;
    if (!open) nb_note(NF_NORM, "the waiting room is shut at 10:00"); if (night) nb_note(NF_NORM, "the practice is open at 22:00");
#undef GP_CLINIC
    return s;
}

// ---------- HOSPITAL norms (unitShop SHOP_HOSPITAL) ----------
//   BEDS       a bed (2 x 2: the bed and its porter, no steps, through double doors, in the bed lifts) gets
//              from the street or the ambulance bay to every patient room, theatre and the recovery
//   A LIFT OUT the same with either bed lift out of order (and there are two)
//   CLEAN      the operating theatres and the recovery: even with the staff's keys, the only ways in are
//              through a changing room or the patient transfer
//   WARDS      a patient room: at most 4 beds, 8 m2 a bed, a sink, every bed within 6 m of a window; a ward
//              (the rooms off one corridor): a toilet per 6 beds, a bath or shower, a sluice room, a
//              nurses' station, a pantry
//   NURSES     every patient room's door within 25 m of its ward's nurses' station, along the corridor
//   VISITORS   at 15:00 a visitor from the street reaches every patient room and nothing that is staff-only;
//              at 22:00 no patient room
//   EMERGENCY  from the ambulance bay, the staff reach every treatment room of the emergency department and
//              a bed lift on the ground floor, without crossing the entrance hall or taking a stair
//   ESCAPE     every corridor, lobby, the entrance hall, waiting room and day room: 2 exits in a fire, no
//              single door on both ways (a patient room opens only onto its corridor: that covers it)
enum { HN_BEDS, HN_LIFTS, HN_CLEAN, HN_WARDS, HN_NURSES, HN_VISIT, HN_EMERGENCY, HN_ESCAPE, HN_COUNT };
static const char *hn_name(int c) { static const char *n[] = { "beds", "a lift out", "clean zone", "wards", "nurses near", "visitors", "emergency", "escape" }; return n[c]; }
typedef struct { int hospitals, beds, wards, theatres, bedLifts, can[HN_COUNT], need[HN_COUNT]; } NbHospScore;
static uint8_t hn_bedSeen[NB_Z][NB_H][NB_W], hn_bedRoom[NB_MAXROOM];
static int hn_lx[8], hn_ly[8], hn_nl;
static int hn_bed_ok(const Prefab *p, int x, int y, int z, int off) {
    for (int k = 0; k < 4; k++) { int cx = x + (k & 1), cy = y + (k >> 1);
        if (!pf_in(p, cx, cy, z) || !pf_walkable(p, cx, cy, z)) return 0;
        const NbCell *c = &p->c[z][cy][cx];
        if (nk_is_ramp(c->cell) || nk_is_ladder(c->cell) || c->cell == NKP_CELL_RAILING || (c->flags & NB_BLOCKED)) return 0;
        if (off >= 0 && cx >= hn_lx[off] && cx <= hn_lx[off] + 1 && cy >= hn_ly[off] && cy <= hn_ly[off] + 1) return 0; }
    return 1;
}
static int hn_bed_lift(const Prefab *p, int x, int y, int z) { for (int k = 0; k < 4; k++) if (p->c[z][y + (k >> 1)][x + (k & 1)].cell != NK_CELL_ELEVATOR) return 0; return 1; }
static void hn_beds_walk(const Prefab *p, int off) {
    static int16_t qx[NB_W * NB_H * 4], qy[NB_W * NB_H * 4]; static int8_t qz[NB_W * NB_H * 4];
    memset(hn_bedSeen, 0, sizeof hn_bedSeen[0] * p->d); memset(hn_bedRoom, 0, sizeof hn_bedRoom);
    int h = 0, n = 0, cap = NB_W * NB_H * 4;
#define HB_PUSH(X, Y, Z) do { if ((X) >= 0 && (Y) >= 0 && (X) + 1 < p->w && (Y) + 1 < p->h && !hn_bedSeen[Z][Y][X] && hn_bed_ok(p, X, Y, Z, off) && n < cap) { hn_bedSeen[Z][Y][X] = 1; qx[n] = X; qy[n] = Y; qz[n++] = Z; } } while (0)
    for (int y = 0; y + 1 < p->h; y++) for (int x = 0; x + 1 < p->w; x++) {
        int out = 1; for (int k = 0; k < 4; k++) { const NbCell *c = &p->c[0][y + (k >> 1)][x + (k & 1)]; if (c->room || c->cell != NK_CELL_AIR) out = 0; }
        if (out) HB_PUSH(x, y, 0); }
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    while (h < n) {
        int x = qx[h], y = qy[h], z = qz[h++];
        for (int k = 0; k < 4; k++) { int r = p->c[z][y + (k >> 1)][x + (k & 1)].room; if (r) hn_bedRoom[r] = 1; }
        for (int d = 0; d < 4; d++) HB_PUSH(x + dx[d], y + dy[d], z);
        if (hn_bed_lift(p, x, y, z)) { if (z + 1 < p->d && hn_bed_lift(p, x, y, z + 1)) HB_PUSH(x, y, z + 1); if (z > 0 && hn_bed_lift(p, x, y, z - 1)) HB_PUSH(x, y, z - 1); }
    }
#undef HB_PUSH
}
static NbHospScore nb_hospital(const Prefab *p) {
    NbHospScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_HOSPITAL + 1) u = k;
    if (!u) return s;
    s.hospitals = 1; for (int c = 0; c < HN_COUNT; c++) s.need[c] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    // the bed lifts: 2 x 2 blocks of lift cells on the ground floor
    hn_nl = 0;
    for (int y = 0; y + 1 < p->h; y++) for (int x = 0; x + 1 < p->w; x++) if (hn_bed_lift(p, x, y, 0) && hn_nl < 8) {
        int dup = 0; for (int i = 0; i < hn_nl; i++) if (abs(hn_lx[i] - x) <= 1 && abs(hn_ly[i] - y) <= 1) dup = 1;
        if (!dup) { hn_lx[hn_nl] = x; hn_ly[hn_nl++] = y; } }
    s.bedLifts = hn_nl;
#define HN_BEDROOM(k) ((k) == RK_WARD || (k) == RK_THEATRE || (k) == RK_RECOVERY)
    // ---- BEDS ----
    hn_beds_walk(p, -1);
    int lost = 0;
    static uint8_t all[NB_MAXROOM]; memcpy(all, hn_bedRoom, sizeof all);
    for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].cells && HN_BEDROOM(p->room[r].kind) && !all[r]) lost++;
    s.can[HN_BEDS] = !lost; if (lost) { snprintf(m, sizeof m, "%d patient rooms or theatres a bed can't reach", lost); nb_note(NF_NORM, m); }
    // ---- A LIFT OUT ----
    int liftBad = hn_nl < 2;
    if (hn_nl < 2) { snprintf(m, sizeof m, "%d bed lift%s (2 needed)", hn_nl, hn_nl == 1 ? "" : "s"); nb_note(NF_NORM, m); }
    for (int i = 0; i < hn_nl && !liftBad; i++) {
        hn_beds_walk(p, i);
        int miss = 0; for (int r = 1; r < p->nroom; r++) if (all[r] && p->room[r].unit == u && HN_BEDROOM(p->room[r].kind) && !hn_bedRoom[r]) miss++;
        if (miss) { liftBad = 1; snprintf(m, sizeof m, "with one bed lift out, %d rooms cut off from the beds", miss); nb_note(NF_NORM, m); } }
    s.can[HN_LIFTS] = !liftBad;
    // ---- CLEAN ----
    int theatres = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].cells && p->room[r].kind == RK_THEATRE) theatres++;
    s.theatres = theatres;
    if (theatres) {
        memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (r && (p->room[r].kind == RK_CHANGING || p->room[r].kind == RK_TRANSFER)) nb_avoid[z][y][x] = 1; }
        nb_hour = -1; nb_walk(p, u, WALK_NO_PAY);
        int dirty = 0; for (int r = 1; r < p->nroom; r++) if ((p->room[r].kind == RK_THEATRE || p->room[r].kind == RK_RECOVERY) && p->room[r].cells && of_room_reached(p, r)) dirty++;
        s.can[HN_CLEAN] = !dirty; if (dirty) { snprintf(m, sizeof m, "%d theatres or recovery reached without changing or the transfer", dirty); nb_note(NF_NORM, m); }
    } else s.need[HN_CLEAN] = 0;
    // ---- WARDS + NURSES: the rooms off each corridor ----
    static int beds[NB_MAXROOM], area[NB_MAXROOM], sinkIn[NB_MAXROOM], dark[NB_MAXROOM];
    memset(beds, 0, sizeof beds); memset(area, 0, sizeof area); memset(sinkIn, 0, sizeof sinkIn); memset(dark, 0, sizeof dark);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) area[p->c[z][y][x].room]++;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || p->room[r].kind != RK_WARD) continue;
        if (nb_has_cap(t, NKP_CAP_WASHING)) sinkIn[r] = 1;
        if (t->kind == NB_FURN && t->type == NKP_FURN_HOSPITAL_BED) { beds[r]++; s.beds++;
            int lit = 0;
            for (int y = t->y - 6; y <= t->y + 6 && !lit; y++) for (int x = t->x - 6; x <= t->x + 6 && !lit; x++) {
                if (!pf_in(p, x, y, t->z) || (x - t->x) * (x - t->x) + (y - t->y) * (y - t->y) > 36) continue;
                const NbCell *c = &p->c[t->z][y][x]; if (c->cell != NK_CELL_WINDOW || c->wallMat != NK_MAT_GLASS) continue;
                for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, t->z) && p->c[t->z][ny][nx].room == r) lit = 1; } }
            if (!lit) dark[r]++; } }
    int roomBad = 0;
    for (int r = 1; r < p->nroom; r++) { if (p->room[r].kind != RK_WARD || !p->room[r].cells) continue;
        if (beds[r] > 4 || area[r] < 8 * beds[r] || !sinkIn[r] || dark[r]) { roomBad++;
            snprintf(m, sizeof m, "a patient room: %d beds in %d m2%s%s", beds[r], area[r], sinkIn[r] ? "" : ", no sink", dark[r] ? ", beds far from the window" : ""); nb_note(NF_NORM, m); } }
    int wardBad = 0, farBad = 0;
    for (int c = 1; c < p->nroom; c++) {
        if (p->room[c].kind != RK_HALL || p->room[c].unit != u || !p->room[c].cells) continue;
        int z = p->room[c].z;
        static uint8_t on[NB_MAXROOM]; memset(on, 0, sizeof on);   // rooms with a door onto this corridor
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            if (p->c[z][y][x].cell != NK_CELL_DOOR || !nb_door_of(p, c, x, y, z)) continue;
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, z) && p->c[z][ny][nx].room && p->c[z][ny][nx].room != c) on[p->c[z][ny][nx].room] = 1; } }
        int wb = 0, wc = 0, bath = 0, sluice = 0, station = 0, pantry = 0;
        for (int r = 1; r < p->nroom; r++) if (on[r] && p->room[r].kind == RK_WARD) wb += beds[r];
        if (!wb) continue;
        s.wards++;
        for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || !on[r]) continue; int k = p->room[r].kind;
            if (k == RK_WC && nb_has_cap(t, NKP_CAP_TOILET)) wc++;
            if (k == RK_BATH && t->kind == NB_FURN && (t->type == NKP_FURN_BATH || t->type == NKP_FURN_SHOWER)) bath = 1;
            if (k == RK_SLUICE && nb_has_cap(t, NKP_CAP_WASHING)) sluice = 1;
            if (k == RK_OFFICE && t->kind == NB_FURN && t->type == NKP_FURN_DESK) station = r;
            if (k == RK_KITCHEN && nb_has_cap(t, NK_CAP_WATER_SOURCE)) pantry = 1; }
        int need = (wb + 5) / 6;
        if (wc < need || !bath || !sluice || !station || !pantry) { wardBad++;
            snprintf(m, sizeof m, "a ward of %d beds: %d toilets (%d)%s%s%s%s", wb, wc, need, bath ? "" : ", no bath", sluice ? "" : ", no sluice", station ? "" : ", no station", pantry ? "" : ", no pantry"); nb_note(NF_NORM, m); }
        // NURSES: walking distance along the corridor from the station's door to each patient room's door
        if (station) {
            static int16_t dist[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, n = 0;
            for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) dist[y][x] = -1;
            for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[z][y][x].cell == NK_CELL_DOOR && nb_door_of(p, c, x, y, z)) {   // from every station's door on this corridor (a long wing has two units)
                int st = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; int q = pf_in(p, nx, ny, z) ? p->c[z][ny][nx].room : 0;
                    if (q && p->room[q].kind == RK_OFFICE) for (int i = 0; i < p->nthing; i++) if (p->thing[i].z == z && p->thing[i].type == NKP_FURN_DESK && p->c[z][p->thing[i].y][p->thing[i].x].room == q) st = 1; }
                if (st) { dist[y][x] = 0; qx[n] = x; qy[n++] = y; } }
            while (h < n) { int x = qx[h], y = qy[h++];
                for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, z) || dist[ny][nx] >= 0) continue;
                    const NbCell *q = &p->c[z][ny][nx]; if (!(q->room == c || (q->cell == NK_CELL_DOOR && nb_door_of(p, c, nx, ny, z)))) continue;
                    dist[ny][nx] = dist[y][x] + 1; if (q->cell != NK_CELL_DOOR) { qx[n] = nx; qy[n++] = ny; } } }
            for (int r = 1; r < p->nroom; r++) { if (!on[r] || p->room[r].kind != RK_WARD) continue;
                int best = 9999; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (dist[y][x] >= 0 && p->c[z][y][x].cell == NK_CELL_DOOR && nb_door_of(p, r, x, y, z) && dist[y][x] < best) best = dist[y][x];
                if (best > 25) { farBad++; snprintf(m, sizeof m, "a patient room %d m from the nurses' station (25)", best == 9999 ? -1 : best); nb_note(NF_NORM, m); } }
        }
    }
    s.can[HN_WARDS] = !roomBad && !wardBad; s.can[HN_NURSES] = !farBad;
    // ---- VISITORS ----
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    nb_hour = 15; nb_walk(p, 0, WALK_NO_PAY);
    int unseen = 0, staffOnly = 0;
    for (int r = 1; r < p->nroom; r++) { if (!p->room[r].cells) continue; int got = of_room_reached(p, r);
        if (p->room[r].kind == RK_WARD && !got) unseen++;
        if (got && !p->room[r].pub && !rk_outdoor(p->room[r].kind)) { staffOnly++; snprintf(m, sizeof m, "a visitor can walk into a %s", rk_name(p->room[r].kind)); nb_note(NF_NORM, m); } }
    nb_hour = 22; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    int night = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_WARD && p->room[r].cells && of_room_reached(p, r)) night++;
    s.can[HN_VISIT] = !unseen && !staffOnly && !night;
    if (unseen) { snprintf(m, sizeof m, "%d patient rooms visitors can't reach at 15:00", unseen); nb_note(NF_NORM, m); }
    if (night) { snprintf(m, sizeof m, "%d patient rooms open to visitors at 22:00", night); nb_note(NF_NORM, m); }
    // ---- EMERGENCY ----
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { const NbCell *c = &p->c[z][y][x];   // on the ground floor, never the hall or a stair
        if (z == 0 && !c->room && c->cell == NK_CELL_AIR) nb_seed[0][y][x] = 1;
        if (z > 0 || nk_is_ramp(c->cell) || (c->room && (p->room[c->room].kind == RK_FOYER || p->room[c->room].kind == RK_STAIR))) nb_avoid[z][y][x] = 1; }
    nb_walk(p, u, WALK_SEEDED);
    int sehMiss = 0, liftOk = 0, sehN = 0;
    for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_EXAM && p->room[r].unit == u && p->room[r].z == 0 && p->room[r].cells) { sehN++; if (!of_room_reached(p, r)) sehMiss++; }
    for (int i = 0; i < hn_nl; i++) if (nb_walked[0][hn_ly[i]][hn_lx[i]]) liftOk = 1;
    s.can[HN_EMERGENCY] = sehN && !sehMiss && liftOk;
    if (!s.can[HN_EMERGENCY]) { snprintf(m, sizeof m, "from the ambulance bay: %d of %d treatment rooms, %s", sehN - sehMiss, sehN, liftOk ? "a bed lift" : "no bed lift"); nb_note(NF_NORM, m); }
    // ---- ESCAPE ----
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; want[r] = p->room[r].unit == u && p->room[r].pub && (k == RK_HALL || k == RK_LOBBY || k == RK_FOYER || k == RK_WAITING || k == RK_DAYROOM); }   // (a patient room opens only onto its ward's corridor: the corridor's two ways are its)
      int why, n, bad = nb_escape_rooms(p, want, 1, 0, &why, &n);
      s.can[HN_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "a %s (floor %d): %d way%s out in a fire (2 needed)", rk_name(p->room[bad].kind), p->room[bad].z, n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) { snprintf(m, sizeof m, "a %s (floor %d): both ways out pass the same door", rk_name(p->room[bad].kind), p->room[bad].z); nb_note(NF_NORM, m); } }
#undef HN_BEDROOM
    return s;
}

// ---------- PARK norms (unitShop SHOP_PARK) ----------
//   GATES      3 gates or more, on 2 sides or more
//   CLOSED     at 23:00 nobody gets in (the fence holds, the gates are shut)
//   PATHS      from the main gate, on the paths alone (a pram, a wheelchair): every other gate, every bench, the
//              playground's gate and the tea house's door
//   BENCHES    nowhere on the paths more than 25 m (walking) from a bench
//   WATER      no path runs along deep water without a railing (the footbridge has one either side)
//   PLAYGROUND fenced all round (in and out only by its gate), a bench for the parents, 20 m from deep water
//   SHADE      half the benches or more within 4 m of a tree
//   TOILETS    a public toilet with a sink, reached from the street at noon
//   VAN        the park's van (3 x 3) gets from the main gate to the tea house's door on the paths
enum { PK_GATES, PK_CLOSED, PK_PATHS, PK_BENCHES, PK_WATER, PK_PLAY, PK_SHADE, PK_TOILETS, PK_VAN, PK_COUNT };
static const char *pkn_name(int c) { static const char *n[] = { "gates", "closed", "paths", "benches", "water", "playground", "shade", "toilets", "van" }; return n[c]; }
typedef struct { int parks, gates, benches, trees, can[PK_COUNT], need[PK_COUNT]; } NbParkScore;
static NbParkScore nb_park(const Prefab *p) {
    NbParkScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_PARK + 1) u = k;
    if (!u) return s;
    s.parks = 1; for (int c = 0; c < PK_COUNT; c++) s.need[c] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
#define PK_ISPATH(X, Y) (pf_in(p, X, Y, 0) && p->c[0][Y][X].room && p->room[p->c[0][Y][X].room].kind == RK_PATH && p->room[p->c[0][Y][X].room].unit == u)
    // the park's extent: its rooms at z0
    int x0 = p->w, y0 = p->h, x1 = -1, y1 = -1;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (r && p->room[r].unit == u) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; } }
    // ---- GATES: door runs with the street on one side and the park's path on the other ----
    static uint8_t seenG[NB_H][NB_W]; memset(seenG, 0, sizeof seenG);
    int gates = 0, sides = 0, mainX = -1, mainY = -1, mainW = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        if (p->c[0][y][x].cell != NK_CELL_DOOR || seenG[y][x]) continue;
        int out = 0, in = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0) || (!p->c[0][ny][nx].room && p->c[0][ny][nx].cell == NK_CELL_AIR && !(nx > x0 && nx < x1 && ny > y0 && ny < y1))) out = 1; if (PK_ISPATH(nx, ny)) in = 1; }
        if (!out || !in) continue;
        int w = 0, cx = x, cy = y; for (int k = 0; k < 4; k++) { int nx = x, ny = y; while (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].cell == NK_CELL_DOOR) { seenG[ny][nx] = 1; if (k < 2) w++; nx += dx[k]; ny += dy[k]; } }
        gates++;
        int side = y <= y0 + 1 ? 1 : y >= y1 - 1 ? 2 : x <= x0 + 1 ? 4 : 8; sides |= side;
        if (w > mainW) { mainW = w; mainX = cx; mainY = cy; }
    }
    int nsides = !!(sides & 1) + !!(sides & 2) + !!(sides & 4) + !!(sides & 8);
    s.gates = gates; s.can[PK_GATES] = gates >= 3 && nsides >= 2;
    if (!s.can[PK_GATES]) { snprintf(m, sizeof m, "%d gates on %d sides (3 on 2)", gates, nsides); nb_note(NF_NORM, m); }
    // ---- CLOSED ----
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    nb_hour = 23; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    int inside = 0; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (nb_walked[0][y][x] && r && p->room[r].unit == u) inside = 1; }
    s.can[PK_CLOSED] = !inside; if (inside) nb_note(NF_NORM, "the park is open at 23:00");
    // ---- PATHS: from the main gate, the paths alone ----
    memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { const NbCell *c = &p->c[0][y][x]; int ter = c->room && p->room[c->room].kind == RK_TERRACE;   // (a tea house's terrace is walked over to its door)
        if (c->cell != NK_CELL_DOOR && !PK_ISPATH(x, y) && !ter) nb_avoid[0][y][x] = 1; }
    for (int z = 1; z < p->d; z++) memset(nb_avoid[z], 1, sizeof nb_avoid[z]);
    if (mainX >= 0) nb_seed[0][mainY][mainX] = 1;
    nb_hour = 12; nb_walk(p, 0, WALK_SEEDED); nb_hour = -1;
    int lostG = 0, lostB = 0, play = 0, cafe = 0, benches = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (seenG[y][x] && !nb_walked[0][y][x]) lostG++;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->z || t->kind != NB_FURN || t->type != NKP_FURN_BENCH) continue; int r = p->c[0][t->y][t->x].room; if (!r || p->room[r].unit != u) continue;
        benches++; int ok = 0; for (int d = 0; d < 4; d++) { int nx = t->x + dx[d], ny = t->y + dy[d]; if (pf_in(p, nx, ny, 0) && nb_walked[0][ny][nx]) ok = 1; }
        if (!ok && p->room[r].kind != RK_PLAYGROUND) lostB++; }
    s.benches = benches;
    int cafeDoorX = -1, cafeDoorY = -1;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR || !nb_walked[0][y][x]) continue;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue; int r = p->c[0][ny][nx].room;
            if (r && p->room[r].kind == RK_PLAYGROUND) play = 1;
            if (r && (p->room[r].kind == RK_CAFE)) { cafe = 1; cafeDoorX = x; cafeDoorY = y; } } }
    s.can[PK_PATHS] = !lostG && !lostB && play && cafe;
    if (!s.can[PK_PATHS]) { snprintf(m, sizeof m, "off the paths: %d gate cells, %d benches%s%s", lostG, lostB, play ? "" : ", the playground", cafe ? "" : ", the tea house"); nb_note(NF_NORM, m); }
    // ---- BENCHES: along the paths, 25 m at most to one ----
    { static int16_t dist[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, n = 0, far = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) dist[y][x] = -1;
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->z || t->type != NKP_FURN_BENCH || t->kind != NB_FURN) continue;
          for (int d = 0; d < 4; d++) { int nx = t->x + dx[d], ny = t->y + dy[d]; if (PK_ISPATH(nx, ny) && dist[ny][nx] < 0) { dist[ny][nx] = 0; qx[n] = nx; qy[n++] = ny; } } }
      while (h < n) { int x = qx[h], y = qy[h++]; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (PK_ISPATH(nx, ny) && dist[ny][nx] < 0) { dist[ny][nx] = dist[y][x] + 1; qx[n] = nx; qy[n++] = ny; } } }
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (PK_ISPATH(x, y) && (dist[y][x] < 0 || dist[y][x] > 25)) far++;
      s.can[PK_BENCHES] = !far; if (far) { snprintf(m, sizeof m, "%d m of path more than 25 m from a bench", far); nb_note(NF_NORM, m); } }
    // ---- WATER ----
    int wet = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (!PK_ISPATH(x, y)) continue;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue; const NbCell *c = &p->c[0][ny][nx];
            if (c->water >= 4 && !(c->flags & NB_FLOOR) && c->cell == NK_CELL_AIR) wet++; } }
    s.can[PK_WATER] = !wet; if (wet) { snprintf(m, sizeof m, "%d m of path along deep water without a railing", wet); nb_note(NF_NORM, m); }
    // ---- PLAYGROUND ----
    int pgBad = 0, pgN = 0;
    for (int r = 1; r < p->nroom; r++) {
        if (p->room[r].kind != RK_PLAYGROUND || p->room[r].unit != u || !p->room[r].cells) continue;
        pgN++;
        memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
        int bench = 0, wetNear = 0;
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { const NbCell *c = &p->c[0][y][x];
            if (c->room == r) nb_seed[0][y][x] = 1;
            if (c->cell == NK_CELL_DOOR && nb_door_of(p, r, x, y, 0)) nb_avoid[0][y][x] = 1;
            if (c->room == r) for (int yy = y - 20; yy <= y + 20 && !wetNear; yy++) for (int xx = x - 20; xx <= x + 20; xx++) {
                if (!pf_in(p, xx, yy, 0) || (xx - x) * (xx - x) + (yy - y) * (yy - y) > 400) continue; const NbCell *w = &p->c[0][yy][xx];
                if (w->water >= 4 && !(w->flags & NB_FLOOR)) { wetNear = 1; break; } } }
        nb_walk(p, 0, WALK_SEEDED);
        int leak = 0; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (nb_walked[0][y][x] && p->c[0][y][x].room != r) leak = 1;
        for (int i = 0; i < p->nthing; i++) if (p->thing[i].z == 0 && p->thing[i].type == NKP_FURN_BENCH && p->c[0][p->thing[i].y][p->thing[i].x].room == r) bench = 1;
        if (leak || wetNear || !bench) { pgBad++; snprintf(m, sizeof m, "the playground: %s%s%s", leak ? "not fenced all round " : "", wetNear ? "deep water within 20 m " : "", bench ? "" : "no bench"); nb_note(NF_NORM, m); }
    }
    s.can[PK_PLAY] = pgN && !pgBad; if (!pgN) nb_note(NF_NORM, "no playground");
    // ---- SHADE ----
    int shaded = 0, trees = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].cell == NK_CELL_TREE_TRUNK) trees++;
    s.trees = trees;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->z || t->type != NKP_FURN_BENCH || t->kind != NB_FURN) continue;
        int sh = 0; for (int yy = t->y - 4; yy <= t->y + 4 && !sh; yy++) for (int xx = t->x - 4; xx <= t->x + 4; xx++) if (pf_in(p, xx, yy, 0) && p->c[0][yy][xx].cell == NK_CELL_TREE_TRUNK && (xx - t->x) * (xx - t->x) + (yy - t->y) * (yy - t->y) <= 16) { sh = 1; break; }
        shaded += sh; }
    s.can[PK_SHADE] = benches && shaded * 2 >= benches; if (!s.can[PK_SHADE]) { snprintf(m, sizeof m, "%d of %d benches in the shade of a tree (half)", shaded, benches); nb_note(NF_NORM, m); }
    // ---- TOILETS ----
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 12; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
    int wc = 0, sink = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || !p->room[r].pub || !nb_walk_reaches_thing(t)) continue;
        if (nb_has_cap(t, NKP_CAP_TOILET)) wc = 1; if (nb_has_cap(t, NKP_CAP_WASHING) && (p->room[r].kind == RK_TOILETS || p->room[r].kind == RK_WC)) sink = 1; }
    s.can[PK_TOILETS] = wc && sink; if (!s.can[PK_TOILETS]) nb_note(NF_NORM, "no public toilet with a sink at noon");
    // ---- VAN: 3 x 3 on the paths, from the main gate to the tea house's door ----
    { static uint8_t seen[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, n = 0, got = 0;
      memset(seen, 0, sizeof seen);
#define PK_VOK(X, Y) ((X) >= 1 && (Y) >= 1 && (X) + 1 < p->w && (Y) + 1 < p->h && PK_VCELL((X) - 1, (Y) - 1) && PK_VCELL(X, (Y) - 1) && PK_VCELL((X) + 1, (Y) - 1) && PK_VCELL((X) - 1, Y) && PK_VCELL(X, Y) && PK_VCELL((X) + 1, Y) && PK_VCELL((X) - 1, (Y) + 1) && PK_VCELL(X, (Y) + 1) && PK_VCELL((X) + 1, (Y) + 1))
#define PK_VCELL(X, Y) (PK_ISPATH(X, Y) && p->c[0][Y][X].floorMat != NK_MAT_OAK && pf_thing_at(p, X, Y, 0) < 0)
      for (int y = 1; y + 1 < p->h; y++) for (int x = 1; x + 1 < p->w; x++) {
          if (!PK_VOK(x, y)) continue; int touch = 0;
          for (int yy = y - 2; yy <= y + 2; yy++) for (int xx = x - 2; xx <= x + 2; xx++) if (pf_in(p, xx, yy, 0) && seenG[yy][xx] && abs(xx - mainX) <= 1 && yy == mainY) touch = 1;
          if (touch) { seen[y][x] = 1; qx[n] = x; qy[n++] = y; } }
      while (h < n && !got) { int x = qx[h], y = qy[h++];
          if (cafeDoorX >= 0 && abs(cafeDoorX - x) <= 4 && abs(cafeDoorY - y) <= 4) got = 1;   // (parked by its terrace)
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (nx >= 0 && ny >= 0 && nx < p->w && ny < p->h && !seen[ny][nx] && PK_VOK(nx, ny)) { seen[ny][nx] = 1; qx[n] = nx; qy[n++] = ny; } } }
#undef PK_VOK
#undef PK_VCELL
      s.can[PK_VAN] = got; if (!got) nb_note(NF_NORM, "the park's van can't get to the tea house"); }
#undef PK_ISPATH
    return s;
}

// ---------- NIGHT SHOP norms (unitShop SHOP_NIGHTSHOP) ----------
//   HOURS    open at 23:00 and at midnight, shut by day (10:00): an evening shop's licence
//   SPIRITS  at 23:00 no customer reaches a spirits or tobacco cabinet; the shopkeeper reaches every one
//   SIGHT    a clear line of sight from the counter to the street door (no wall, no shelf in between)
//   COLD     beer in an open fridge customers reach
enum { NN_HOURS, NN_SPIRITS, NN_SIGHT, NN_COLD, NN_COUNT };
static const char *nnn_name(int c) { static const char *n[] = { "hours", "spirits", "sight", "cold beer" }; return n[c]; }
typedef struct { int shops, can[NN_COUNT], need[NN_COUNT]; } NbNightScore;
static int nb_sight(const Prefab *p, int z, int ax, int ay, int bx, int by) {   // cells strictly between: no wall, no blocking thing
    int n = abs(bx - ax) > abs(by - ay) ? abs(bx - ax) : abs(by - ay);
    for (int i = 1; i < n; i++) {
        int x = ax + (bx - ax) * i / n, y = ay + (by - ay) * i / n; const NbCell *c = &p->c[z][y][x];   // (rounded toward the start: a cell line)
        if (nk_solid(c->cell) || c->cell == NKP_CELL_RAILING || (c->flags & NB_BLOCKED)) return 0;
    }
    return 1;
}
static NbNightScore nb_nightshop(const Prefab *p) {
    NbNightScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_NIGHTSHOP + 1) u = k;
    if (!u) return s;
    s.shops = 1; for (int c = 0; c < NN_COUNT; c++) s.need[c] = 1;
    // HOURS: the shop floor from the street at 23, 0 and 10
    int open23 = 0, open0 = 0, open10 = 0;
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    for (int k = 0; k < 3; k++) { int hr = k == 0 ? 23 : k == 1 ? 0 : 10; nb_hour = hr; nb_walk(p, 0, WALK_NO_PAY);
        int got = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].kind == RK_SHOP && p->room[r].cells && of_room_reached(p, r)) got = 1;
        if (k == 0) open23 = got; else if (k == 1) open0 = got; else open10 = got; }
    s.can[NN_HOURS] = open23 && open0 && !open10;
    if (!s.can[NN_HOURS]) { snprintf(m, sizeof m, "the shop %s at 23:00, %s at midnight, %s at 10:00", open23 ? "open" : "shut", open0 ? "open" : "shut", open10 ? "open" : "shut"); nb_note(NF_NORM, m); }
    // SPIRITS + COLD (the 23:00 customer)
    nb_hour = 23; nb_walk(p, 0, WALK_NO_PAY);
    int custSpirits = 0, cabinets = 0, cold = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || p->room[r].unit != u) continue;
        if (t->kind == NB_FURN && t->type == NKP_FURN_SPIRITS) { cabinets++; if (nb_walk_reaches_thing(t)) custSpirits++; }
        if (t->kind == NB_FURN && t->type == NKP_FURN_CHILLER && nb_walk_reaches_thing(t)) cold = 1; }
    nb_hour = -1; nb_walk(p, u, WALK_ALL_EDGES);
    int keeperMiss = 0;
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->kind != NB_FURN || t->type != NKP_FURN_SPIRITS) continue; int r = p->c[t->z][t->y][t->x].room; if (!r || p->room[r].unit != u) continue;
        if (!nb_walk_reaches_thing(t)) keeperMiss++; }
    s.can[NN_SPIRITS] = cabinets && !custSpirits && !keeperMiss;
    if (!s.can[NN_SPIRITS]) { snprintf(m, sizeof m, "%d of %d spirits cabinets in the customers' reach, %d out of the keeper's", custSpirits, cabinets, keeperMiss); nb_note(NF_NORM, m); }
    s.can[NN_COLD] = cold; if (!cold) nb_note(NF_NORM, "no open fridge of beer for the customers");
    // SIGHT: some till of the shop sees some street door of it
    int sight = 0;
    for (int i = 0; i < p->nthing && !sight; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || p->room[r].unit != u || !nb_has_cap(t, NKP_CAP_SELLING)) continue;
        for (int y = 0; y < p->h && !sight; y++) for (int x = 0; x < p->w && !sight; x++) {
            const NbCell *c = &p->c[t->z][y][x]; if (c->cell != NK_CELL_DOOR || !(c->flags & NB_PUBLIC_HOURS) || !nb_door_of(p, r, x, y, t->z)) continue;
            if (nb_sight(p, t->z, t->x, t->y, x, y) || nb_sight(p, t->z, x, y, t->x, t->y)) sight = 1; } }
    s.can[NN_SIGHT] = sight; if (!sight) nb_note(NF_NORM, "the counter can't see the street door");
    return s;
}

// ---------- RESTAURANT norms (unitShop SHOP_RESTAURANT; a LUXE one has a cloakroom) ----------
//   COVERS   16 seats at tables or more (the dining room's tables)
//   SPACE    dining floor per cover (gross): 1.2 m2 (luxe: 1.8)
//   KITCHEN  the kitchen at least 30% of the dining room's floor (luxe: 40%)
//   WAITERS  every table within 30 m walking of the kitchen's service door, never through the toilets
//   ESCAPE   the dining room reaches 2 exits in a fire, no single door on both ways
//   CLOAK    (luxe) a cloakroom off the entrance, the guests' coats taken before the dining room
//   SCREEN   (luxe) no guest's seat sees into the kitchen, even with the doors open
enum { RN_COVERS, RN_SPACE, RN_KITCHEN, RN_WAITERS, RN_ESCAPE, RN_CLOAK, RN_SCREEN, RN_COUNT };
static const char *rn_name(int c) { static const char *n[] = { "covers", "space", "kitchen", "waiters", "escape", "cloakroom", "screened" }; return n[c]; }
typedef struct { int restaurants, luxe, covers, dining, kitchen, can[RN_COUNT], need[RN_COUNT]; } NbRestScore;
static int nb_sight_open(const Prefab *p, int z, int ax, int ay, int bx, int by) {   // as nb_sight, but through open doors
    int n = abs(bx - ax) > abs(by - ay) ? abs(bx - ax) : abs(by - ay);
    for (int i = 1; i < n; i++) { int x = ax + (bx - ax) * i / n, y = ay + (by - ay) * i / n; const NbCell *c = &p->c[z][y][x];
        if ((nk_solid(c->cell) && c->cell != NK_CELL_DOOR) || c->cell == NKP_CELL_RAILING || (c->flags & NB_BLOCKED)) return 0; }
    return 1;
}
static NbRestScore nb_restaurant(const Prefab *p) {
    NbRestScore s = { 0 };
    char m[96];
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_RESTAURANT + 1) u = k;
    if (!u) return s;
    s.restaurants = 1; for (int c = 0; c < RN_COUNT; c++) s.need[c] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int din = 0, kit = 0, cloak = 0, ent = 0;
    for (int r = 1; r < p->nroom; r++) { if (p->room[r].unit != u || !p->room[r].cells) continue; int k = p->room[r].kind;
        if (k == RK_DINING) { din = r; s.dining += p->room[r].cells; } if (k == RK_PROKITCHEN) { kit = r; s.kitchen += p->room[r].cells; }
        if (k == RK_CLOAK) cloak = r; if (k == RK_LOBBY) ent = r; }
    s.luxe = cloak != 0;
    if (!s.luxe) s.need[RN_CLOAK] = s.need[RN_SCREEN] = 0;
    // COVERS + SPACE
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (p->c[t->z][t->y][t->x].room == din && sn_at_table(p, t)) s.covers++; }
    s.can[RN_COVERS] = s.covers >= 16; if (!s.can[RN_COVERS]) { snprintf(m, sizeof m, "%d covers (16 at least)", s.covers); nb_note(NF_NORM, m); }
    int per10 = s.covers ? s.dining * 10 / s.covers : 999, want10 = s.luxe ? 18 : 12;
    s.can[RN_SPACE] = per10 >= want10; if (!s.can[RN_SPACE]) { snprintf(m, sizeof m, "%d.%d m2 a cover (%d.%d)", per10 / 10, per10 % 10, want10 / 10, want10 % 10); nb_note(NF_NORM, m); }
    int kpct = s.dining ? s.kitchen * 100 / s.dining : 0, kwant = s.luxe ? 40 : 30;
    s.can[RN_KITCHEN] = kpct >= kwant; if (!s.can[RN_KITCHEN]) { snprintf(m, sizeof m, "the kitchen %d%% of the dining room (%d%%)", kpct, kwant); nb_note(NF_NORM, m); }
    // WAITERS: from the kitchen's door(s) toward the dining side, never through the toilets
    { static int16_t dist[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, n = 0, far = 0, tables = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) dist[y][x] = -1;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].cell == NK_CELL_DOOR && nb_door_of(p, kit, x, y, 0)) {
          int toDin = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue; int q = p->c[0][ny][nx].room; if (q && (q == din || p->room[q].kind == RK_SERVICE)) toDin = 1; }
          if (toDin) { dist[y][x] = 0; qx[n] = x; qy[n++] = y; } }
      while (h < n) { int x = qx[h], y = qy[h++]; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_walkable(p, nx, ny, 0) || !pf_in(p, nx, ny, 0) || dist[ny][nx] >= 0) continue;
          int q = p->c[0][ny][nx].room; if (q == kit || (q && (p->room[q].kind == RK_WC || p->room[q].kind == RK_TOILETS))) continue;
          if (p->c[0][ny][nx].cell == NK_CELL_DOOR || q) { dist[ny][nx] = dist[y][x] + 1; qx[n] = nx; qy[n++] = ny; } } }
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->kind != NB_FURN || t->type != NK_FURN_TABLE || p->c[t->z][t->y][t->x].room != din) continue;
          tables++; int best = 9999; for (int d = 0; d < 4; d++) { int nx = t->x + dx[d], ny = t->y + dy[d]; if (pf_in(p, nx, ny, 0) && dist[ny][nx] >= 0 && dist[ny][nx] < best) best = dist[ny][nx]; }
          if (dist[t->y][t->x] >= 0 && dist[t->y][t->x] < best) best = dist[t->y][t->x];
          if (best > 30) far++; }
      s.can[RN_WAITERS] = tables && !far; if (far) { snprintf(m, sizeof m, "%d tables more than 30 m from the kitchen", far); nb_note(NF_NORM, m); } }
    // ESCAPE
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want); want[din] = 1;
      int why, n, bad = nb_escape_rooms(p, want, 0, 0, &why, &n); s.can[RN_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "the dining room: %d way%s out in a fire (2 needed)", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) nb_note(NF_NORM, "the dining room: both ways out pass the same door"); }
    if (s.luxe) {
        // CLOAK: the cloakroom opens off the entrance; the entrance is where the street door leads
        int off = 0, street = 0;
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR) continue;
            if (nb_door_of(p, cloak, x, y, 0) && ent && nb_door_of(p, ent, x, y, 0)) off = 1;
            if ((p->c[0][y][x].flags & NB_PUBLIC_HOURS) && ent && nb_door_of(p, ent, x, y, 0)) street = 1; }
        s.can[RN_CLOAK] = off && street; if (!s.can[RN_CLOAK]) nb_note(NF_NORM, "no cloakroom off the entrance");
        // SCREEN: no chair in the dining room sees a kitchen cell
        int seen = 0;
        for (int i = 0; i < p->nthing && !seen; i++) { const NbThing *t = &p->thing[i]; if (t->kind != NB_FURN || t->type != NK_FURN_CHAIR || p->c[t->z][t->y][t->x].room != din) continue;
            for (int y = 0; y < p->h && !seen; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == kit && nb_sight_open(p, 0, t->x, t->y, x, y) && nb_sight_open(p, 0, x, y, t->x, t->y)) { seen = 1; break; } }
        s.can[RN_SCREEN] = !seen; if (seen) nb_note(NF_NORM, "a guest's seat looks into the kitchen");
    }
    return s;
}

// ---------- BROWNSTONE norms (a row with stoops: rooms RK_STOOP) ----------
//   STOOP     every stoop is reached from the sidewalk and leads to a door on the parlor floor, with the
//             garden level's own door under it
//   EGRESS    in a house of more than one household (a multiple dwelling), every household's rooms above
//             the garden level reach 2 ways out in a fire (the stair and the fire escape), no door on both
//   DAYLIGHT  every bedroom and living room has a window
enum { BN_STOOP, BN_EGRESS, BN_LIGHT, BN_COUNT };
static const char *bn_name(int c) { static const char *n[] = { "stoops", "egress", "daylight" }; return n[c]; }
typedef struct { int rows, stoops, households, can[BN_COUNT], need[BN_COUNT]; } NbBrownScore;
static NbBrownScore nb_brownstone(const Prefab *p) {
    NbBrownScore s = { 0 };
    char m[96];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int any = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_STOOP && p->room[r].cells) any = 1;
    if (!any) return s;
    s.rows = 1; for (int c = 0; c < BN_COUNT; c++) s.need[c] = 1;
    // STOOP: each landing (a stoop cell with a floor above the ground) reached from the street, a door off it, a door under it
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = -1; nb_walk(p, 0, WALK_ALL_EDGES);
    int bad = 0;
    for (int z = 1; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        const NbCell *c = &p->c[z][y][x]; if (!c->room || p->room[c->room].kind != RK_STOOP || !(c->flags & NB_FLOOR)) continue;
        s.stoops++;
        int door = 0, under = 0;
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, z)) continue;
            if (p->c[z][ny][nx].cell == NK_CELL_DOOR) door = 1; if (p->c[0][ny][nx].cell == NK_CELL_DOOR) under = 1; }
        if (!nb_walked[z][y][x] || !door || !under) { bad++; snprintf(m, sizeof m, "a stoop %s%s%s", nb_walked[z][y][x] ? "" : "the street can't climb ", door ? "" : "with no door at the top ", under ? "" : "with no door under it"); nb_note(NF_NORM, m); }
    }
    s.can[BN_STOOP] = !bad;
    // which households share their house with another (the group key's members)
    int nu = p->nunit < 511 ? p->nunit : 511; static int perG[256]; memset(perG, 0, sizeof perG);
    for (int u = 1; u <= nu; u++) if (p->unitPeople[u]) { s.households++; perG[p->unitGroup[u] & 255]++; }
    // EGRESS
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want); int nw = 0;
      for (int r = 1; r < p->nroom; r++) { int u = p->room[r].unit; if (u <= 0 || u > nu || !p->unitPeople[u] || perG[p->unitGroup[u] & 255] < 2 || p->room[r].z < 1 || !p->room[r].cells) continue;
          int k = p->room[r].kind; if (k == RK_LIVING || k == RK_BEDROOM || k == RK_KITCHEN) { want[r] = 1; nw++; } }
      if (nw) { int why, n, b = nb_escape_rooms(p, want, 0, 0, &why, &n); s.can[BN_EGRESS] = !b;
          if (why == 1) { snprintf(m, sizeof m, "a %s on floor %d: %d way%s out in a fire (2 needed)", rk_name(p->room[b].kind), p->room[b].z, n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
          if (why == 2) { snprintf(m, sizeof m, "a %s on floor %d: both ways out pass the same door", rk_name(p->room[b].kind), p->room[b].z); nb_note(NF_NORM, m); } }
      else s.can[BN_EGRESS] = 1; }
    // DAYLIGHT
    int dark = 0;
    for (int r = 1; r < p->nroom; r++) { int k = p->room[r].kind; if ((k != RK_BEDROOM && k != RK_LIVING) || !p->room[r].cells || p->room[r].unit <= 0) continue;
        int win = 0, z = p->room[r].z;
        for (int y = 0; y < p->h && !win; y++) for (int x = 0; x < p->w && !win; x++) { if (p->c[z][y][x].room != r) continue;
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, z) && p->c[z][ny][nx].cell == NK_CELL_WINDOW && p->c[z][ny][nx].wallMat == NK_MAT_GLASS) win = 1; } }
        if (!win) dark++; }
    s.can[BN_LIGHT] = !dark; if (dark) { snprintf(m, sizeof m, "%d bedrooms or living rooms without a window", dark); nb_note(NF_NORM, m); }
    return s;
}

// ---------- VILLA norms (a household's house with a garage: RK_GARAGE) ----------
//   DRIVE      a car (3 x 3) gets from the street through the drive's gate to stand in the garage
//   TERRACE    the living room opens straight onto a terrace with seats at a table
//   PRIVATE    a stranger never reaches the back garden or the terrace (the side gates, the fence)
//   DOORBELL   a caller from the street reaches the front door
//   EN-SUITE   the master bedroom (the double bed) opens straight into a bathroom of its own (a toilet, a
//              basin; no other door)
//   GROCERIES  from the garage the kitchen is reached without crossing the living or the dining room
enum { VN_DRIVE, VN_TERRACE, VN_PRIVATE, VN_BELL, VN_ENSUITE, VN_GROCERIES, VN_COUNT };
static const char *vn_name(int c) { static const char *n[] = { "drive", "terrace", "private", "doorbell", "en-suite", "groceries" }; return n[c]; }
typedef struct { int villas, can[VN_COUNT], need[VN_COUNT]; } NbVillaScore;
static NbVillaScore nb_villa(const Prefab *p) {
    NbVillaScore s = { 0 };
    char m[96];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int gar = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_GARAGE && p->room[r].cells && p->room[r].unit > 0 && p->unitPeople[p->room[r].unit]) gar = r;
    if (!gar) return s;
    int u = p->room[gar].unit;
    s.villas = 1; for (int c = 0; c < VN_COUNT; c++) s.need[c] = 1;
    // DRIVE: 3 x 3 over floored cells, doors, and the open street; into the garage whole
    { static uint8_t ok[NB_H][NB_W], seen[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, n = 0, in = 0;
      memset(seen, 0, sizeof seen);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { const NbCell *c = &p->c[0][y][x]; int t = pf_thing_at(p, x, y, 0);
          int car = t >= 0 && p->thing[t].type == NKP_FURN_CAR;
          ok[y][x] = pf_walkable(p, x, y, 0) && c->cell != NKP_CELL_RAILING && (!(c->flags & NB_BLOCKED) || car) && ((c->flags & NB_FLOOR) || c->cell == NK_CELL_DOOR || !c->room) && (t < 0 || car); }
#define VOK(X, Y) ((X) >= 1 && (Y) >= 1 && (X) + 1 < p->w && (Y) + 1 < p->h && ok[(Y)-1][(X)-1] && ok[(Y)-1][X] && ok[(Y)-1][(X)+1] && ok[Y][(X)-1] && ok[Y][X] && ok[Y][(X)+1] && ok[(Y)+1][(X)-1] && ok[(Y)+1][X] && ok[(Y)+1][(X)+1])
      for (int x = 1; x + 1 < p->w; x++) { int y = p->h - 2; if (VOK(x, y)) { seen[y][x] = 1; qx[n] = x; qy[n++] = y; } }
      while (h < n && !in) { int x = qx[h], y = qy[h++]; int all = 1;
          for (int yy = y - 1; yy <= y + 1; yy++) for (int xx = x - 1; xx <= x + 1; xx++) if (p->c[0][yy][xx].room != gar) all = 0;
          if (all) in = 1;
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (nx >= 0 && ny >= 0 && nx < p->w && ny < p->h && !seen[ny][nx] && VOK(nx, ny)) { seen[ny][nx] = 1; qx[n] = nx; qy[n++] = ny; } } }
#undef VOK
      s.can[VN_DRIVE] = in; if (!in) nb_note(NF_NORM, "the car can't get into the garage"); }
    // TERRACE
    { int liv = 0, door = 0, seat = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].kind == RK_LIVING && p->room[r].z == 0) liv = r;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].cell == NK_CELL_DOOR && nb_door_of(p, liv, x, y, 0))
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (pf_in(p, nx, ny, 0) && p->c[0][ny][nx].room && p->room[p->c[0][ny][nx].room].kind == RK_TERRACE) door = 1; }
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (r && p->room[r].kind == RK_TERRACE && sn_at_table(p, t)) seat = 1; }
      s.can[VN_TERRACE] = door && seat; if (!s.can[VN_TERRACE]) nb_note(NF_NORM, door ? "a terrace with no seats at a table" : "the living room doesn't open onto the terrace"); }
    // PRIVATE + DOORBELL
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 12; nb_walk(p, 0, WALK_ALL_EDGES); nb_hour = -1;
    { int priv = 0, bell = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r || !nb_walked[0][y][x] || p->room[r].unit != u) continue;
          int k = p->room[r].kind; if (k == RK_TERRACE || (k == RK_GARDEN && !p->room[r].pub)) priv = 1; }
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (p->c[0][y][x].cell != NK_CELL_DOOR) continue;
          int hallSide = 0, walked = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, 0)) continue; int r = p->c[0][ny][nx].room;
              if (r && p->room[r].kind == RK_HALL && p->room[r].unit == u) hallSide = 1; if (nb_walked[0][ny][nx]) walked = 1; }
          if (hallSide && walked) bell = 1; }
      s.can[VN_PRIVATE] = !priv; if (priv) nb_note(NF_NORM, "a stranger gets into the back garden");
      s.can[VN_BELL] = bell; if (!bell) nb_note(NF_NORM, "a caller can't get to the front door"); }
    // EN-SUITE
    { int ok = 0, master = 0;
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (r && p->room[r].unit == u && p->room[r].kind == RK_BEDROOM && t->kind == NB_FURN && t->type == NKP_FURN_DOUBLE_BED) master = r; }
      if (master) { int z = p->room[master].z;
          for (int y = 0; y < p->h && !ok; y++) for (int x = 0; x < p->w && !ok; x++) { if (p->c[z][y][x].cell != NK_CELL_DOOR || !nb_door_of(p, master, x, y, z)) continue;
              for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, z)) continue; int b = p->c[z][ny][nx].room; if (!b || p->room[b].kind != RK_BATH) continue;
                  int doors = 0, wc = 0, basin = 0;
                  for (int yy = 0; yy < p->h; yy++) for (int xx = 0; xx < p->w; xx++) if (p->c[z][yy][xx].cell == NK_CELL_DOOR && nb_door_of(p, b, xx, yy, z)) doors++;
                  for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (p->c[t->z][t->y][t->x].room != b) continue; if (nb_has_cap(t, NKP_CAP_TOILET)) wc = 1; if (nb_has_cap(t, NKP_CAP_WASHING)) basin = 1; }
                  if (doors == 1 && wc && basin) ok = 1; } } }
      s.can[VN_ENSUITE] = ok; if (!ok) nb_note(NF_NORM, "the master bedroom has no bathroom of its own"); }
    // GROCERIES
    { memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (r == gar) nb_seed[0][y][x] = 1;
          if (r && (p->room[r].kind == RK_LIVING || p->room[r].kind == RK_DINING)) nb_avoid[0][y][x] = 1; }
      for (int z = 1; z < p->d; z++) memset(nb_avoid[z], 1, sizeof nb_avoid[z]);
      nb_walk(p, u, WALK_SEEDED);
      int kit = 0; for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].kind == RK_KITCHEN && p->room[r].z == 0 && of_room_reached(p, r)) kit = 1;
      s.can[VN_GROCERIES] = kit; if (!kit) nb_note(NF_NORM, "the groceries go through the living room to the kitchen"); }
    return s;
}
// ---------- POLICE STATION norms (unitShop SHOP_POLICE) ----------
// Three people the plan keeps apart: the public, the arrested, the staff between them.
//   DESK      by day (12:00) a stranger from the street reaches the front desk and every report room, and
//             no room that isn't public
//   REPORT    every report room: the victim comes in from the hall through its own door, nobody walks
//             through it to another public room, and an officer reaches it from the staff side without
//             crossing the hall
//   BACK WAY  the van stands in a closed garage; from the street it drives in without crossing any other
//             room, and from the van the arrested reach the custody desk and every cell without leaving the
//             custody block (garage, custody desk, cell corridor, cells)
//   UNSEEN    no glass between the arrested's way (garage, custody desk, cell corridor, cells) and a public
//             room or the street
//   CELLS     a cell: at least 9 m2, a bed, a toilet; its door within 30 m of the custody desk (the rounds;
//             our rule)
//   CUSTODY   with the custody desk shut, a key-holder from the cells reaches nothing but the custody block
//             (cells, cell corridor, interview rooms, the doctor, the airing yard): every way in or out
//             passes the desk
//   INTERVIEW two interview rooms or more, reached from the cells inside the custody block
//   AIRING    an airing yard (open to the sky, walled) reached from the cells inside the custody block
//   OBSERVED  every interview room has one-way glass from an observation room with an observer's post, and
//             no plain window to it: the detectives watch, the suspect sees a mirror
//   ESCAPE    two ways from every cell to the open air in a fire (staff release), no door but its own on both
//   ARMS      the weapons room has no window, and every door of it opens onto a staff room that isn't a
//             corridor (the changing room: you arm where you change)
enum { PO_DESK, PO_REPORT, PO_BACK, PO_UNSEEN, PO_CELLS, PO_CUSTODY, PO_INTERVIEW, PO_AIRING, PO_ESCAPE, PO_ARMS, PO_OBSERVED, PO_COUNT };
static const char *po_name(int c) { static const char *n[] = { "desk", "report", "back way", "unseen", "cells", "custody", "interviews", "airing", "escape", "arms", "observed" }; return n[c]; }
typedef struct { int stations, cells, can[PO_COUNT], need[PO_COUNT]; } NbPoliceScore;
static int po_arrested_way(int k) { return k == RK_GARAGE || k == RK_CUSTODY || k == RK_CELLBLOCK || k == RK_CELL; }
static int po_custody_block(int k) { return k == RK_CELLBLOCK || k == RK_CELL || k == RK_INTERVIEW || k == RK_EXAM || k == RK_YARD || k == RK_OBSERVATION; }
static NbPoliceScore nb_police(const Prefab *p) {
    NbPoliceScore s = { 0 };
    char m[96];
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    int nu = p->nunit < 511 ? p->nunit : 511, u = 0;
    for (int k = 1; k <= nu; k++) if (p->unitShop[k] == SHOP_POLICE + 1) u = k;
    if (!u) return s;
    s.stations = 1; for (int c = 0; c < PO_COUNT; c++) s.need[c] = 1;
    int nrep = 0, nint = 0;
    for (int r = 1; r < p->nroom; r++) { if (!p->room[r].cells) continue; int k = p->room[r].kind;
        s.cells += k == RK_CELL; nrep += k == RK_REPORT; nint += k == RK_INTERVIEW; }
    // ---- DESK ----
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 12; nb_walk(p, 0, WALK_ALL_EDGES);
    { int desk = 0, priv = 0, rep = 0;
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
          if (t->type == NKP_FURN_INTAKE_DESK && r && p->room[r].pub && nb_walk_reaches_thing(t)) desk = 1; }
      for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
          if (nb_walked[z][y][x] && r && !p->room[r].pub && !rk_outdoor(p->room[r].kind)) priv = 1; }
      for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_REPORT && p->room[r].cells && of_room_reached(p, r)) rep++;
      s.can[PO_DESK] = desk && !priv && rep == nrep && nrep;
      if (!desk) nb_note(NF_NORM, "the public can't get to the front desk");
      if (priv) nb_note(NF_NORM, "the public can walk into the station's staff side");
      if (rep < nrep || !nrep) nb_note(NF_NORM, "a report room the public can't get to"); }
    // ---- REPORT ----
    { int ok = nrep > 0;
      int npub = 0; static uint8_t pubSeen[NB_MAXROOM]; memset(pubSeen, 0, sizeof pubSeen);
      for (int r = 1; r < p->nroom; r++) if (p->room[r].pub && p->room[r].cells && p->room[r].kind != RK_REPORT && of_room_reached(p, r)) { pubSeen[r] = 1; npub++; }
      for (int r = 1; r < p->nroom && ok; r++) {
          if (p->room[r].kind != RK_REPORT || !p->room[r].cells) continue;
          // nobody walks through it: with it shut, the public still reaches every other public room
          memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[z][y][x].room == r) nb_avoid[z][y][x] = 1;
          memset(nb_seed, 0, sizeof nb_seed[0] * p->d);
          for (int x = 0; x < p->w; x++) { nb_seed[0][p->h - 1][x] = 1; nb_seed[0][0][x] = 1; }
          for (int y = 0; y < p->h; y++) { nb_seed[0][y][0] = 1; nb_seed[0][y][p->w - 1] = 1; }
          nb_walk(p, 0, WALK_SEEDED);
          for (int q = 1; q < p->nroom; q++) if (pubSeen[q] && !of_room_reached(p, q)) { ok = 0; nb_note(NF_NORM, "the public walks through a report room"); break; }
          if (!ok) break;
          // the officer: from the staff rooms, never through a public room but this one
          memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int q = p->c[z][y][x].room; if (!q) continue;
              if (p->room[q].kind == RK_OFFICE && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1;
              if (p->room[q].pub && q != r) nb_avoid[z][y][x] = 1; }
          nb_walk(p, u, WALK_SEEDED);
          if (!of_room_reached(p, r)) { ok = 0; nb_note(NF_NORM, "an officer gets to a report room only through the hall"); }
      }
      s.can[PO_REPORT] = ok; (void)npub; }
    nb_hour = -1;
    // ---- BACK WAY ----
    { int gar = 0, van = 0, desk = 0, cells = 0, drive = 0;
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
          if (t->type == NKP_FURN_CAR && r && p->room[r].kind == RK_GARAGE) { gar = r; van = i + 1; } }
      if (van) {
          // the van drives in from outside the site, through no other room
          memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room;
              if (!r && (x == 0 || y == 0 || x == p->w - 1 || y == p->h - 1)) nb_seed[0][y][x] = 1;
              if (r && r != gar) nb_avoid[0][y][x] = 1; }
          for (int z = 1; z < p->d; z++) memset(nb_avoid[z], 1, sizeof nb_avoid[z]);
          nb_walk(p, u, WALK_SEEDED);
          drive = nb_walk_reaches_thing(&p->thing[van - 1]);
          // from the van: only the arrested's way
          memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room;
              if (r == gar && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1;
              if (!r || !po_arrested_way(p->room[r].kind)) nb_avoid[0][y][x] = p->c[0][y][x].cell != NK_CELL_DOOR; }
          for (int z = 1; z < p->d; z++) memset(nb_avoid[z], 1, sizeof nb_avoid[z]);
          nb_walk(p, u, WALK_SEEDED);
          for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
              if (t->type == NKP_FURN_INTAKE_DESK && r && p->room[r].kind == RK_CUSTODY && nb_walk_reaches_thing(t)) desk = 1; }
          cells = 1; for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_CELL && p->room[r].cells && !of_room_reached(p, r)) cells = 0;
      }
      s.can[PO_BACK] = van && drive && desk && cells;
      if (!van) nb_note(NF_NORM, "no closed garage for the van");
      else if (!drive) nb_note(NF_NORM, "the van can't drive into its garage straight off the street");
      else if (!desk) nb_note(NF_NORM, "the arrested reach the custody desk only through other rooms");
      else if (!cells) nb_note(NF_NORM, "a cell the arrested reach only through other rooms"); }
    // ---- UNSEEN ----
    { int seen = 0;
      for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
          const NbCell *c = &p->c[z][y][x]; if (c->cell != NK_CELL_WINDOW) continue;
          int way = 0, pub = 0;
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
              if (!pf_in(p, nx, ny, z)) { pub = 1; continue; }
              int r = p->c[z][ny][nx].room; const NbCell *n2 = &p->c[z][ny][nx];
              if (r && po_arrested_way(p->room[r].kind)) way = 1;
              else if ((r && p->room[r].pub) || (!r && n2->cell == NK_CELL_AIR)) pub = 1; }
          if (way && pub) seen = 1; }
      s.can[PO_UNSEEN] = !seen; if (seen) nb_note(NF_NORM, "the arrested can be seen from the street or the hall"); }
    // ---- CELLS: size, bed, toilet; the rounds from the custody desk ----
    { int ok = s.cells > 0;
      static int16_t dist[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H]; int h = 0, n = 0;
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) dist[y][x] = -1;
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
          if (t->type == NKP_FURN_INTAKE_DESK && t->z == 0 && r && p->room[r].kind == RK_CUSTODY)
              for (int d = 0; d < 4; d++) { int nx = t->x + dx[d], ny = t->y + dy[d]; if (pf_in(p, nx, ny, 0) && pf_walkable(p, nx, ny, 0) && dist[ny][nx] < 0) { dist[ny][nx] = 1; qx[n] = nx; qy[n++] = ny; } } }
      while (h < n) { int x = qx[h], y = qy[h++];
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
              if (!pf_in(p, nx, ny, 0) || dist[ny][nx] >= 0 || !pf_walkable(p, nx, ny, 0) || !pf_step_ok(p, x, y, 0, nx, ny) || !nb_door_open_for(p, nx, ny, 0, u)) continue;
              dist[ny][nx] = dist[y][x] + 1; qx[n] = nx; qy[n++] = ny; } }
      for (int r = 1; r < p->nroom; r++) {
          if (p->room[r].kind != RK_CELL || !p->room[r].cells) continue;
          int bed = 0, wc = 0, near = 0;
          for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (p->c[t->z][t->y][t->x].room != r) continue;
              bed |= t->type == NK_FURN_PLANK_BED; wc |= t->type == NK_FURN_TOILET; }
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].cell == NK_CELL_DOOR && nb_door_of(p, r, x, y, 0) && dist[y][x] >= 0 && dist[y][x] <= 30) near = 1;
          if (p->room[r].cells < 9 || !bed || !wc || !near) { ok = 0;
              snprintf(m, sizeof m, "a cell %s", p->room[r].cells < 9 ? "under 9 m2" : !bed ? "without a bed" : !wc ? "without a toilet" : "more than 30 m from the custody desk"); nb_note(NF_NORM, m); }
      }
      s.can[PO_CELLS] = ok; }
    // ---- CUSTODY, INTERVIEW, AIRING: from the cells, the custody desk shut ----
    { memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
      for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room; if (!r) continue;
          if (p->room[r].kind == RK_CELL && pf_walkable(p, x, y, z)) nb_seed[z][y][x] = 1;
          if (p->room[r].kind == RK_CUSTODY) nb_avoid[z][y][x] = 1; }
      nb_walk(p, u, WALK_SEEDED);
      int leak = 0, ints = 0, air = 0;
      for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { if (!nb_walked[z][y][x] || p->c[z][y][x].cell == NK_CELL_DOOR) continue;
          int r = p->c[z][y][x].room; if (!r || !po_custody_block(p->room[r].kind)) leak = 1; }
      for (int r = 1; r < p->nroom; r++) { if (!p->room[r].cells) continue;
          if (p->room[r].kind == RK_INTERVIEW && of_room_reached(p, r)) ints++;
          if (p->room[r].kind == RK_YARD && of_room_reached(p, r)) {   // open to the sky: no floor above any of it
              int open = 1; for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == r && p->d > 1 && (p->c[1][y][x].flags & NB_FLOOR)) open = 0;
              if (open) air = 1; } }
      s.can[PO_CUSTODY] = !leak; if (leak) nb_note(NF_NORM, "a way out of the custody block that doesn't pass the custody desk");
      s.can[PO_INTERVIEW] = ints >= 2 && ints == nint; if (!s.can[PO_INTERVIEW]) nb_note(NF_NORM, ints < 2 ? "fewer than two interview rooms off the cells" : "an interview room reached from outside the custody block");
      s.can[PO_AIRING] = air; if (!air) nb_note(NF_NORM, "no airing yard off the cells"); }
    // ---- ESCAPE: every cell ----
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want);
      for (int r = 1; r < p->nroom; r++) want[r] = p->room[r].kind == RK_CELL;
      int why, n, bad = nb_escape_rooms(p, want, 1, 0, &why, &n);
      s.can[PO_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "a cell: %d way%s out in a fire (2 needed)", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) nb_note(NF_NORM, "a cell: both ways out pass the same door"); }
    // ---- ARMS ----
    { int arm = 0, ok = 1;
      for (int r = 1; r < p->nroom; r++) if (p->room[r].kind == RK_ARMOURY && p->room[r].cells) arm = r;
      if (!arm) ok = 0;
      else for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
          int c = p->c[z][y][x].cell; if ((c != NK_CELL_DOOR && c != NK_CELL_WINDOW) || !nb_door_of(p, arm, x, y, z)) continue;
          if (c == NK_CELL_WINDOW) { ok = 0; continue; }
          for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
              if (!pf_in(p, nx, ny, z)) { ok = 0; continue; }
              int q = p->c[z][ny][nx].room; if (q == arm || p->c[z][ny][nx].cell == NK_CELL_WALL) continue;
              if (!q || p->room[q].pub || rk_outdoor(p->room[q].kind) || rk_circulation(p->room[q].kind) || p->room[q].kind != RK_CHANGING) ok = 0; } }
      s.can[PO_ARMS] = ok; if (!ok) nb_note(NF_NORM, arm ? "the weapons room opens somewhere other than the changing room, or has a window" : "no weapons room"); }
    // ---- OBSERVED: one-way glass into every interview room from an observer's room; no plain glass ----
    { static uint8_t post[NB_MAXROOM]; memset(post, 0, sizeof post);
      for (int i = 0; i < p->nthing; i++) if (p->thing[i].type == NKP_FURN_OBSERVER) post[p->c[p->thing[i].z][p->thing[i].y][p->thing[i].x].room] = 1;
      int bad = 0, n = 0;
      for (int r = 1; r < p->nroom; r++) { if (p->room[r].kind != RK_INTERVIEW || !p->room[r].cells) continue; n++;
          int z = p->room[r].z, eye = 0, plain = 0;
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { const NbCell *c = &p->c[z][y][x]; if (c->cell != NK_CELL_WINDOW || !nb_door_of(p, r, x, y, z)) continue;
              int obs = 0; for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(p, nx, ny, z)) continue; int q = p->c[z][ny][nx].room; if (q && q != r && p->room[q].kind == RK_OBSERVATION) obs = q; }
              if (!obs) continue;
              if (c->wallMat == NKP_MAT_ONEWAY && post[obs]) eye = 1; else plain = 1; }
          if (!eye || plain) bad++; }
      s.can[PO_OBSERVED] = n && !bad;
      if (!s.can[PO_OBSERVED]) nb_note(NF_NORM, !n ? "no interview rooms" : "an interview room nobody watches through one-way glass"); }
    return s;
}
// ---------- BAR norms (unitShop SHOP_BAR: a kroeg, or a club with a dance floor) ----------
//   DOOR      at 23:00 the bar room (the dance floor) is open from the street, and every way in passes the
//             doorman (the vestibule with his desk): a door policy
//   SOUND     from the bar room to the street a guest passes two doors in series (a sound lock: the music
//             stays in when the door opens; Dutch nightlife licences ask it where people live)
//   SMOKING   a smoking room with no bar or tap in it, a dead end nobody passes through
//   TOILETS   one toilet per 100 guests, at least two; guests: 1 a m2 of bar room, 1.5 a m2 of dance floor
//             (our rule)
//   TAPS      the bartender reaches the beer taps from the stock without crossing a guest room; no guest
//             reaches a tap
//   ESCAPE    two independent ways out of the bar room
//   CLOAK     (a club) a cloakroom off the vestibule
enum { BR_DOOR, BR_SOUND, BR_SMOKING, BR_TOILETS, BR_TAPS, BR_ESCAPE, BR_CLOAK, BR_COUNT };
static const char *br_name(int c) { static const char *n[] = { "door", "sound lock", "smoking", "toilets", "taps", "escape", "cloakroom" }; return n[c]; }
typedef struct { int bars, club, guests, toilets, can[BR_COUNT], need[BR_COUNT]; } NbBarScore;
static int nb_unit_of_shop(const Prefab *p, int shop) { int nu = p->nunit < 511 ? p->nunit : 511; for (int k = 1; k <= nu; k++) if (p->unitShop[k] == shop + 1) return k; return 0; }
static int nb_room_with(const Prefab *p, int u, int type) {   // the room of unit u holding a thing of this type
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (t->type == type && r && p->room[r].unit == u) return r; }
    return 0;
}
// the fewest doors a stranger (key 0, at nb_hour) passes from the cells of room r to the open street
static int nb_doors_out(const Prefab *p, int r) {
    static int16_t dist[NB_H][NB_W]; static int16_t q[2 * NB_W * NB_H][2]; int h = NB_W * NB_H, t = NB_W * NB_H;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { dist[y][x] = -1; if (p->c[0][y][x].room == r && pf_walkable(p, x, y, 0)) { dist[y][x] = 0; q[t][0] = x; q[t++][1] = y; } }
    int best = 99;
    while (h < t) { int x = q[h][0], y = q[h++][1], dd = dist[y][x];
        if (!p->c[0][y][x].room && p->c[0][y][x].cell == NK_CELL_AIR && (y == p->h - 1 || y == 0 || x == 0 || x == p->w - 1)) { if (dd < best) best = dd; continue; }
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
            if (!pf_in(p, nx, ny, 0) || !pf_walkable(p, nx, ny, 0) || !pf_step_ok(p, x, y, 0, nx, ny) || !nb_door_open_for(p, nx, ny, 0, 0)) continue;
            int door = p->c[0][ny][nx].cell == NK_CELL_DOOR, nd = dd + door;
            if (dist[ny][nx] >= 0 && dist[ny][nx] <= nd) continue;
            dist[ny][nx] = nd;
            if (door) { q[t][0] = nx; q[t++][1] = ny; } else { q[--h][0] = nx; q[h][1] = ny; }   // 0-1 BFS: a step through a door costs one
        } }
    return best;
}
static NbBarScore nb_bar(const Prefab *p) {
    NbBarScore s = { 0 };
    char m[96];
    int u = nb_unit_of_shop(p, SHOP_BAR); if (!u) return s;
    s.bars = 1; for (int c = 0; c < BR_COUNT; c++) s.need[c] = 1;
    int main = 0, smoke = 0, cloak = 0, area = 0;
    for (int r = 1; r < p->nroom; r++) { if (p->room[r].unit != u || !p->room[r].cells) continue; int k = p->room[r].kind;
        if (k == RK_BAR || k == RK_DANCE) { main = r; s.club = k == RK_DANCE; area += k == RK_DANCE ? p->room[r].cells * 3 / 2 : p->room[r].cells; }
        if (k == RK_SMOKING) smoke = r; if (k == RK_CLOAK) cloak = r; }
    s.need[BR_CLOAK] = s.club;
    s.guests = area;
    if (!main) { for (int c = 0; c < BR_COUNT; c++) s.can[c] = 0; nb_note(NF_NORM, "a bar without a bar room"); return s; }
    int door = nb_room_with(p, u, NKP_FURN_INTAKE_DESK);
    // DOOR (and CLOAK, and the guest rooms open at 23:00, for SMOKING)
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 23; nb_walk(p, 0, WALK_NO_PAY);
    int open = of_room_reached(p, main), cloakOk = cloak && of_room_reached(p, cloak);
    static uint8_t pubSeen[NB_MAXROOM]; memset(pubSeen, 0, sizeof pubSeen);
    for (int r = 1; r < p->nroom; r++) if (p->room[r].unit == u && p->room[r].pub && p->room[r].cells && r != smoke && of_room_reached(p, r)) pubSeen[r] = 1;
    int past = 1;
    if (door) { for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == door) nb_avoid[0][y][x] = 1;
        nb_walk(p, 0, WALK_NO_PAY); past = of_room_reached(p, main); }
    s.can[BR_DOOR] = open && door && !past;
    if (!open) nb_note(NF_NORM, "the bar is shut at 23:00"); else if (!door) nb_note(NF_NORM, "no doorman at the door"); else if (past) nb_note(NF_NORM, "a way into the bar that doesn't pass the doorman");
    s.can[BR_CLOAK] = !s.club || cloakOk; if (s.club && !cloakOk) nb_note(NF_NORM, "no cloakroom off the vestibule");
    // SMOKING: there, no bar in it, nobody passes through it
    { int ok = smoke != 0;
      if (smoke) { for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (p->c[t->z][t->y][t->x].room != smoke) continue;
              if (t->type == NKP_FURN_BEER_TAP || t->type == NKP_FURN_CHECKOUT || t->type == NKP_FURN_TILL) ok = 0; }
          memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
          for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == smoke) nb_avoid[0][y][x] = 1;
          nb_walk(p, 0, WALK_NO_PAY);
          for (int r = 1; r < p->nroom; r++) if (pubSeen[r] && !of_room_reached(p, r)) ok = 0; }
      s.can[BR_SMOKING] = ok; if (!ok) nb_note(NF_NORM, smoke ? "the smoking room serves drinks, or is on the way somewhere" : "no smoking room"); }
    // SOUND
    { int n = nb_doors_out(p, main); s.can[BR_SOUND] = n >= 2 && n < 99;
      if (!s.can[BR_SOUND]) { snprintf(m, sizeof m, "from the bar room to the street through %d door%s (a sound lock needs 2)", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); } }
    nb_hour = -1;
    // TOILETS
    { int wcs = 0; for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room;
          if (t->type == NK_FURN_TOILET && r && p->room[r].unit == u && p->room[r].pub) wcs++; }
      int need = (area + 99) / 100 < 2 ? 2 : (area + 99) / 100; s.toilets = wcs;
      s.can[BR_TOILETS] = wcs >= need; if (wcs < need) { snprintf(m, sizeof m, "%d guest toilets for %d guests (%d needed)", wcs, area, need); nb_note(NF_NORM, m); } }
    // TAPS: the bartender from the stock, never through a guest room; the guests never at a tap
    { memset(nb_seed, 0, sizeof nb_seed[0] * p->d); memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[0][y][x].room; if (!r) continue;
          if (p->room[r].kind == RK_STOCK && p->room[r].unit == u && pf_walkable(p, x, y, 0)) nb_seed[0][y][x] = 1;
          if (p->room[r].pub) nb_avoid[0][y][x] = 1; }
      // (behind the bar is the bar room's own floor: the strip behind the counter is allowed)
      for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == main) nb_avoid[0][y][x] = 0;
      nb_walk(p, u, WALK_SEEDED);
      int taps = 0, staff = 0; for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->type != NKP_FURN_BEER_TAP) continue; int r = p->c[t->z][t->y][t->x].room; if (!r || p->room[r].unit != u) continue; taps++; staff += nb_walk_reaches_thing(t); }
      memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 23; nb_walk(p, 0, WALK_NO_PAY); nb_hour = -1;
      int guest = 0; for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->type != NKP_FURN_BEER_TAP) continue; int r = p->c[t->z][t->y][t->x].room; if (r && p->room[r].unit == u && nb_walked[t->z][t->y][t->x]) guest = 1; }
      s.can[BR_TAPS] = taps && staff == taps && !guest;
      if (!s.can[BR_TAPS]) nb_note(NF_NORM, !taps ? "no beer tap" : guest ? "a guest can get behind the bar to the taps" : "the bartender can't get from the stock to the taps"); }
    // ESCAPE
    { static uint8_t want[NB_MAXROOM]; memset(want, 0, sizeof want); want[main] = 1;
      int why, n, bad = nb_escape_rooms(p, want, 1, 0, &why, &n); s.can[BR_ESCAPE] = !bad;
      if (why == 1) { snprintf(m, sizeof m, "the bar room: %d way%s out in a fire (2 needed)", n, n == 1 ? "" : "s"); nb_note(NF_NORM, m); }
      if (why == 2) nb_note(NF_NORM, "the bar room: both ways out pass the same door"); }
    return s;
}
// ---------- COFFEESHOP norms (unitShop SHOP_COFFEESHOP): the AHOJ-G criteria a Dutch coffeeshop is tolerated
// under (1996: no Advertising, no Hard drugs, no Overlast, no Jeugd, no Grote hoeveelheden), as far as a
// plan can show them ----------
//   ID        no one under 18: at 20:00 the lounge is open, and every way in passes the ID check (the
//             vestibule with the desk)                                                        (the J)
//   GRAMS     never more than 500 g in the house (each safe holds 100 g), and no customer reaches a safe (G)
//   NO ALCOHOL no beer tap, spirits or beer fridge
//   COUNTER   customers reach the counter and never the stockroom
//   INSIDE    smoked inside: 8 seats at tables in the lounge or more, no terrace (no queue or smoke in the
//             street, the neighbours' overlast)                                                (the O)
//   HOURS     open at 20:00, shut at 03:00 and at 08:00
enum { CF_ID, CF_GRAMS, CF_NOALC, CF_COUNTER, CF_INSIDE, CF_HOURS, CF_COUNT };
static const char *cf_name(int c) { static const char *n[] = { "ID at the door", "500 g", "no alcohol", "counter", "inside", "hours" }; return n[c]; }
typedef struct { int shops, grams, seats, can[CF_COUNT], need[CF_COUNT]; } NbCoffeeScore;
static NbCoffeeScore nb_coffeeshop(const Prefab *p) {
    NbCoffeeScore s = { 0 };
    char m[96];
    int u = nb_unit_of_shop(p, SHOP_COFFEESHOP); if (!u) return s;
    s.shops = 1; for (int c = 0; c < CF_COUNT; c++) s.need[c] = 1;
    int lounge = 0, stock = 0, terrace = 0;
    for (int r = 1; r < p->nroom; r++) { if (p->room[r].unit != u || !p->room[r].cells) continue; int k = p->room[r].kind;
        if (k == RK_LOUNGE) lounge = r; if (k == RK_STOCK) stock = r; if (p->room[r].pub && rk_outdoor(k)) terrace = 1; }
    int idr = nb_room_with(p, u, NKP_FURN_INTAKE_DESK);
    // HOURS
    { int at[3] = { 20, 3, 8 }, got[3];
      for (int k = 0; k < 3; k++) { memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = at[k]; nb_walk(p, 0, WALK_NO_PAY); got[k] = lounge && of_room_reached(p, lounge); }
      s.can[CF_HOURS] = got[0] && !got[1] && !got[2];
      if (!s.can[CF_HOURS]) { snprintf(m, sizeof m, "the coffeeshop %s at 20:00, %s at 03:00, %s at 08:00", got[0] ? "open" : "shut", got[1] ? "open" : "shut", got[2] ? "open" : "shut"); nb_note(NF_NORM, m); } }
    // COUNTER + GRAMS (the 20:00 customer)
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); nb_hour = 20; nb_walk(p, 0, WALK_NO_PAY);
    { int ctr = 0, safes = 0, reachSafe = 0;
      for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || p->room[r].unit != u) continue;
          if (nb_has_cap(t, NKP_CAP_SELLING) && p->room[r].pub && nb_walk_reaches_thing(t)) ctr = 1;
          if (t->type == NKP_FURN_SAFE) { safes++; if (nb_walk_reaches_thing(t)) reachSafe = 1; } }
      s.grams = 100 * safes;
      int inStock = stock && of_room_reached(p, stock);
      s.can[CF_COUNTER] = ctr && !inStock; if (!s.can[CF_COUNTER]) nb_note(NF_NORM, !ctr ? "customers can't reach the counter" : "a customer can walk into the stockroom");
      s.can[CF_GRAMS] = s.grams <= 500 && !reachSafe;
      if (!s.can[CF_GRAMS]) { snprintf(m, sizeof m, reachSafe ? "a customer can get at the safe" : "%d g in the house (500 g allowed)", s.grams); nb_note(NF_NORM, m); } }
    // ID: with the ID check's room shut, the lounge out of reach
    { int past = 1;
      if (idr) { memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d); for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[0][y][x].room == idr) nb_avoid[0][y][x] = 1;
          nb_walk(p, 0, WALK_NO_PAY); past = lounge && of_room_reached(p, lounge); }
      s.can[CF_ID] = idr && !past; if (!s.can[CF_ID]) nb_note(NF_NORM, idr ? "a way into the lounge that skips the ID check" : "no ID check at the door"); }
    nb_hour = -1;
    // NO ALCOHOL
    { int alc = 0; for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; int r = p->c[t->z][t->y][t->x].room; if (!r || p->room[r].unit != u) continue;
          if (t->type == NKP_FURN_BEER_TAP || t->type == NKP_FURN_SPIRITS || t->type == NKP_FURN_CHILLER) alc = 1; }
      s.can[CF_NOALC] = !alc; if (alc) nb_note(NF_NORM, "alcohol in a coffeeshop"); }
    // INSIDE
    { int seats = 0; for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->type != NK_FURN_CHAIR || p->c[t->z][t->y][t->x].room != lounge) continue; if (sn_at_table(p, t)) seats++; }
      s.seats = seats; s.can[CF_INSIDE] = seats >= 8 && !terrace;
      if (!s.can[CF_INSIDE]) { snprintf(m, sizeof m, terrace ? "a terrace: smoked in the street" : "%d seats at tables in the lounge (8 needed): smoked in the street", seats); nb_note(NF_NORM, m); } }
    return s;
}
#endif
