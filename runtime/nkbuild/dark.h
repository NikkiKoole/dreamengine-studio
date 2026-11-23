// nkbuild/dark.h — the SECOND READING: any prefab read at night, for the people the first reading doesn't
// plan for: the homeless looking for somewhere to sleep, the offender looking for somewhere to wait, the
// resident walking home. NOT shelf. After the Dutch police's Politiekeurmerk Veilig Wonen (1996): eyes on
// the street, no hiding places, entrances shut at night, a short and watched way home.
//
// Run AFTER nb_judge() (it uses nothing of it, but the cart runs it with the others). It reads:
//   NIGHT     the public realm at 23:00: what a stranger reaches (the street, the open ground, every common
//             part left unlocked, anything still open)
//   WATCHED   a cell some lit window looks at (any walkable cell: a gallery behind a locked door too): a home's living room, kitchen or dining room, a room
//             still open to the public, a staffed desk's room. The view leaves a window outward, 15 m at
//             most, stopped by walls, hedges and trunks; a window upstairs looks down on the ground, but
//             not under a roof (a gallery, a porch, an underpass)
//   EYE       a cell watched from behind one-way glass (a window, or a panel in the floor above, with an
//             observer's post in the room behind it): seen, without seeing who sees you. It counts as WATCHED.
//             One-way glass blocks every other view: from the bright side it is a mirror
//   LIT       a cell a street lamp lights (5 m round it, stopped by walls, hedges and trunks)
//   HIDE      a night cell nobody watches and no lamp lights, boxed in on 2 sides or more (a corner, a niche,
//             a narrow passage)
//   SLEEP     a night cell under a roof, out of the wind on 2 sides, dry, not a stair: a rough sleeper's spot
//             (counted again if nobody watches it); outdoors, a plain bench under a roof is a bed (one with
//             armrests isn't)
//   ROUTE     every household's way home: the shortest walk at 23:00 from the street to its front door, with
//             its own keys: the metres a stranger could stand on and nobody watches, the hiding spots beside it
// The safe-housing reading (where people live), after the Politiekeurmerk: ENTRANCE (no common part open to
// strangers at night), DOORS (every home's front door overlooked), ROUTE (no way home with more than 15 m
// unwatched), HIDING (no hiding spot beside a way home). Informational: it describes, it doesn't fail a build.
#ifndef NKBUILD_DARK_H
#define NKBUILD_DARK_H
#include "access.h"

enum { DK_NIGHT = 1, DK_WATCHED = 2, DK_HIDE = 4, DK_SLEEP = 8, DK_ROUTE = 16, DK_COVER = 32, DK_LIT = 64, DK_EYE = 128 };
enum { DS_ENTRANCE, DS_DOORS, DS_ROUTE, DS_HIDING, DS_COUNT };
static const char *ds_name(int c) { static const char *n[] = { "entrance", "front doors", "way home", "hiding" }; return n[c]; }
typedef struct { int night, watched, eye, lit, hides, sleeps, sleepsHidden, openCommon, homes, homesSeen, worstRoute, routeHides, can[DS_COUNT], need[DS_COUNT]; } NbDarkScore;
static uint8_t nb_darkmap[NB_Z][NB_H][NB_W];
static int nb_nobody;   // squat.h: the building stands empty (its desks unstaffed)
#define DK_R 15

static int dk_solid(const Prefab *p, int x, int y, int z) {   // blocks a body (and the wind)
    if (!pf_in(p, x, y, z)) return 0;
    int c = p->c[z][y][x].cell;
    return nk_solid(c) || c == NKP_CELL_RAILING || c == NK_CELL_TREE_TRUNK || c == NK_CELL_BUSH;
}
static int dk_blinds(const Prefab *p, int x, int y, int z) {   // blocks a view (glass and railings don't)
    int c = p->c[z][y][x].cell;
    if (c == NK_CELL_WINDOW && p->c[z][y][x].wallMat == NKP_MAT_ONEWAY) return 1;   // (only the window's own watcher sees through)
    return c == NK_CELL_WALL || c == NK_CELL_DOOR || c == NK_CELL_BUSH || c == NK_CELL_TREE_TRUNK || c == NK_CELL_TREE_LEAVES || c == NK_CELL_TREE_BRANCH;
}
static int dk_covered(const Prefab *p, int x, int y, int z) {
    if (z + 1 >= p->d) return 0;
    const NbCell *a = &p->c[z + 1][y][x];
    return (a->flags & NB_FLOOR) || nk_solid(a->cell) || a->cell == NK_CELL_TREE_LEAVES;
}
// does a lit room look out through this window? (a home's day rooms, a room open now, a staffed desk's room)
static int dk_lit(const Prefab *p, int r) {
    if (!r) return 0;
    const NbRoom *R = &p->room[r]; int u = R->unit;
    if (u > 0 && u < 512 && p->unitPeople[u] && !p->unitShop[u] && (R->kind == RK_LIVING || R->kind == RK_KITCHEN || R->kind == RK_DINING)) return 1;
    if (u > 0 && u < 512 && p->unitPeople[u] && p->unitShop[u] && R->kind == RK_LIVING) return 1;   // a shopkeeper's flat
    return 0;
}

static NbDarkScore nb_dark(const Prefab *p) {
    NbDarkScore s = { 0 };
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    memset(nb_darkmap, 0, sizeof nb_darkmap[0] * p->d);
    // ---- NIGHT: the stranger at 23:00 ----
    memset(nb_avoid, 0, sizeof nb_avoid[0] * p->d);
    nb_hour = 23; nb_walk(p, 0, WALK_NO_PAY);
    static uint8_t litRoom[NB_MAXROOM]; memset(litRoom, 0, sizeof litRoom);
    for (int r = 1; r < p->nroom; r++) litRoom[r] = dk_lit(p, r);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        if (!nb_walked[z][y][x]) continue;
        int r = p->c[z][y][x].room;
        nb_darkmap[z][y][x] |= DK_NIGHT;
        if (r && p->room[r].pub && !rk_outdoor(p->room[r].kind)) litRoom[r] = 1;   // still open: someone is there
        if (dk_covered(p, x, y, z) || (r && !rk_outdoor(p->room[r].kind))) nb_darkmap[z][y][x] |= DK_COVER;
    }
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {   // an open, staffed room watches its own floor
        int r = p->c[z][y][x].room; if (r && p->room[r].pub && !rk_outdoor(p->room[r].kind) && (nb_darkmap[z][y][x] & DK_NIGHT)) nb_darkmap[z][y][x] |= DK_WATCHED; }
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i];   // a staffed desk watches its room all night
        if (!nb_nobody && t->kind == NB_FURN && (t->type == NKP_FURN_PORTER_DESK || t->type == NKP_FURN_INTAKE_DESK || t->type == NKP_FURN_OBSERVER)) { int r = p->c[t->z][t->y][t->x].room; if (r) litRoom[r] = 1; } }
    // ---- WATCHED: from every glass window of a lit room, outward ----
    for (int z = 0; z < p->d; z++) for (int wy = 0; wy < p->h; wy++) for (int wx = 0; wx < p->w; wx++) {
        const NbCell *w = &p->c[z][wy][wx];
        if (w->cell != NK_CELL_WINDOW || (w->wallMat != NK_MAT_GLASS && w->wallMat != NKP_MAT_ONEWAY)) continue;
        uint8_t mark = DK_WATCHED | (w->wallMat == NKP_MAT_ONEWAY ? DK_EYE : 0);
        int lit = 0, nx = 0, ny = 0;   // the room behind it and the outward direction
        for (int d = 0; d < 4; d++) { int ax = wx + dx[d], ay = wy + dy[d]; if (!pf_in(p, ax, ay, z)) continue; int r = p->c[z][ay][ax].room;
            if (r && litRoom[r] && !rk_outdoor(p->room[r].kind)) { lit = 1; nx = -dx[d]; ny = -dy[d]; } }
        if (!lit) continue;
        for (int ty = wy - DK_R; ty <= wy + DK_R; ty++) for (int tx = wx - DK_R; tx <= wx + DK_R; tx++) {
            if (!pf_in(p, tx, ty, 0) || (tx - wx) * nx + (ty - wy) * ny <= 0 || (tx - wx) * (tx - wx) + (ty - wy) * (ty - wy) > DK_R * DK_R) continue;
            // the cell on the window's own level, and (from upstairs) the ground below it if nothing roofs it
            for (int tz = z; tz >= 0; tz = tz == z && z > 0 ? 0 : -1) {
                if (!pf_walkable(p, tx, ty, tz) || (nb_darkmap[tz][ty][tx] & DK_WATCHED)) { if (tz == 0) break; continue; }
                if (tz < z && dk_covered(p, tx, ty, tz)) break;
                // the view starts just outside the glass (so a window sees along its own facade)
                int ox = wx + nx, oy = wy + ny;
                if (!pf_in(p, ox, oy, z) || dk_blinds(p, ox, oy, z)) break;
                int n = abs(tx - ox) > abs(ty - oy) ? abs(tx - ox) : abs(ty - oy), clear = 1;
                for (int i = 1; i < n && clear; i++) { int x = ox + ((tx - ox) * i * 2 + (tx >= ox ? n : -n)) / (2 * n), y = oy + ((ty - oy) * i * 2 + (ty >= oy ? n : -n)) / (2 * n); if (dk_blinds(p, x, y, z)) clear = 0; }
                if (clear && (tz == z || !dk_blinds(p, tx, ty, tz))) nb_darkmap[tz][ty][tx] |= mark;
                if (tz == 0) break;
            }
        }
    }
    // ---- EYE from above: one-way glass in a watched room's floor sees the storey below, 4 m round ----
    for (int z = 1; z < p->d; z++) for (int py = 0; py < p->h; py++) for (int px = 0; px < p->w; px++) {
        const NbCell *c = &p->c[z][py][px]; int r = c->room;
        if (!(c->flags & NB_FLOOR) || c->floorMat != NKP_MAT_ONEWAY || !r || !litRoom[r]) continue;
        for (int ty = py - 4; ty <= py + 4; ty++) for (int tx = px - 4; tx <= px + 4; tx++) {
            if (!pf_in(p, tx, ty, z - 1) || (tx - px) * (tx - px) + (ty - py) * (ty - py) > 16 || !pf_walkable(p, tx, ty, z - 1)) continue;
            int n = abs(tx - px) > abs(ty - py) ? abs(tx - px) : abs(ty - py), clear = 1;
            for (int k = 1; k < n && clear; k++) { int x = px + (tx - px) * k / n, y = py + (ty - py) * k / n; if (dk_blinds(p, x, y, z - 1)) clear = 0; }
            if (clear) nb_darkmap[z - 1][ty][tx] |= DK_WATCHED | DK_EYE; } }
    // ---- LIT: the street lamps ----
    for (int i = 0; i < p->nthing; i++) { const NbThing *t = &p->thing[i]; if (t->kind != NB_FURN || t->type != NKP_FURN_LAMP) continue;
        for (int ty = t->y - 5; ty <= t->y + 5; ty++) for (int tx = t->x - 5; tx <= t->x + 5; tx++) {
            if (!pf_in(p, tx, ty, t->z) || (tx - t->x) * (tx - t->x) + (ty - t->y) * (ty - t->y) > 25) continue;
            int n = abs(tx - t->x) > abs(ty - t->y) ? abs(tx - t->x) : abs(ty - t->y), clear = 1;
            for (int k = 1; k < n && clear; k++) { int x = t->x + (tx - t->x) * k / n, y = t->y + (ty - t->y) * k / n; if (dk_blinds(p, x, y, t->z)) clear = 0; }
            if (clear) nb_darkmap[t->z][ty][tx] |= DK_LIT; } }
    // ---- HIDE, SLEEP ----
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        uint8_t *f = &nb_darkmap[z][y][x]; const NbCell *c = &p->c[z][y][x];
        if (!(*f & DK_NIGHT) || c->cell == NK_CELL_DOOR) continue;
        s.night++; if (*f & DK_WATCHED) s.watched++; if (*f & DK_EYE) s.eye++; if (*f & DK_LIT) s.lit++;
        int walls = 0; for (int d = 0; d < 4; d++) walls += dk_solid(p, x + dx[d], y + dy[d], z);
        if (!(*f & (DK_WATCHED | DK_LIT)) && walls >= 2) { *f |= DK_HIDE; s.hides++; }
        int th = pf_thing_at(p, x, y, z), r0 = c->room;
        int bed = th >= 0 && p->thing[th].kind == NB_FURN && p->thing[th].type == NKP_FURN_BENCH && (!r0 || rk_outdoor(p->room[r0].kind)) && walls >= 1;   // a bench in a bus shelter
        if ((*f & DK_COVER) && (walls >= 2 || bed) && !c->water && !nk_is_ramp(c->cell) && !nk_is_ladder(c->cell) && c->cell != NK_CELL_ELEVATOR && (th < 0 || bed)) {
            *f |= DK_SLEEP; s.sleeps++; if (!(*f & DK_WATCHED)) s.sleepsHidden++; }
    }
    // ---- the common parts open at night ----
    { static uint8_t seen[NB_MAXROOM]; memset(seen, 0, sizeof seen);
      for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) { int r = p->c[z][y][x].room;
          if (!r || seen[r] || !(nb_darkmap[z][y][x] & DK_NIGHT) || p->room[r].unit != 0 || rk_outdoor(p->room[r].kind) || p->room[r].pub) continue;
          seen[r] = 1; s.openCommon++; } }
    // ---- ROUTE: each household's way home at 23:00, with its own keys ----
    static int32_t par[NB_Z * NB_H * NB_W]; static int32_t q[NB_Z * NB_H * NB_W];
    int nu = p->nunit < 511 ? p->nunit : 511;
    for (int u = 1; u <= nu; u++) {
        if (!p->unitPeople[u] || p->unitCamp[u]) continue;
        int owns = 0; for (int r = 1; r < p->nroom && !owns; r++) if (p->room[r].unit == u && p->room[r].cells) owns = 1;
        if (!owns) continue;
        s.homes++;
        int total = p->d * NB_H * NB_W; for (int i = 0; i < total; i++) par[i] = -2;
        int h = 0, n = 0, end = -1;
#define DKI(X, Y, Z) (((Z) * NB_H + (Y)) * NB_W + (X))
#define DK_OK(X, Y, Z) (pf_in(p, X, Y, Z) && par[DKI(X, Y, Z)] == -2 && pf_walkable(p, X, Y, Z) && nb_door_open_for(p, X, Y, Z, u))
#define DK_PUSH(X, Y, Z, FROM) do { if (DK_OK(X, Y, Z)) { par[DKI(X, Y, Z)] = FROM; q[n++] = DKI(X, Y, Z); } } while (0)
        for (int x = 0; x < p->w; x++) { DK_PUSH(x, p->h - 1, 0, -1); DK_PUSH(x, 0, 0, -1); }
        for (int y = 0; y < p->h; y++) { DK_PUSH(0, y, 0, -1); DK_PUSH(p->w - 1, y, 0, -1); }
        while (h < n && end < 0) {
            int i = q[h++], x = i % NB_W, y = (i / NB_W) % NB_H, z = i / (NB_W * NB_H), c = p->c[z][y][x].cell, r = p->c[z][y][x].room;
            if (r && p->room[r].unit == u && !p->room[r].pub && !rk_outdoor(p->room[r].kind)) { end = i; break; }   // home: its first private room indoors (not its front garden or its shop)
            for (int d = 0; d < 4; d++) if (pf_step_ok(p, x, y, z, x + dx[d], y + dy[d])) DK_PUSH(x + dx[d], y + dy[d], z, i);
            if (nk_is_ramp(c)) { int ex = x + (c == NK_CELL_RAMP_E) - (c == NK_CELL_RAMP_W), ey = y + (c == NK_CELL_RAMP_S) - (c == NK_CELL_RAMP_N); DK_PUSH(ex, ey, z + 1, i); }
            if (z > 0) for (int d = 0; d < 4; d++) { int rx = x - dx[d], ry = y - dy[d]; if (!pf_in(p, rx, ry, z - 1)) continue; int rc = p->c[z - 1][ry][rx].cell;
                int ex = rx + (rc == NK_CELL_RAMP_E) - (rc == NK_CELL_RAMP_W), ey = ry + (rc == NK_CELL_RAMP_S) - (rc == NK_CELL_RAMP_N);
                if (nk_is_ramp(rc) && ex == x && ey == y) DK_PUSH(rx, ry, z - 1, i); }
            if (c == NK_CELL_ELEVATOR || nk_is_ladder(c)) { int same = c == NK_CELL_ELEVATOR;
                if (z + 1 < p->d) { int a = p->c[z + 1][y][x].cell; if (same ? a == NK_CELL_ELEVATOR : nk_is_ladder(a)) DK_PUSH(x, y, z + 1, i); }
                if (z > 0) { int a = p->c[z - 1][y][x].cell; if (same ? a == NK_CELL_ELEVATOR : nk_is_ladder(a)) DK_PUSH(x, y, z - 1, i); } }
        }
#undef DK_PUSH
#undef DK_OK
        if (end < 0) continue;
        int blind = 0, hides = 0, door = -1, front = -1;
        for (int i = par[end]; i >= 0; i = par[i]) {
            int x = i % NB_W, y = (i / NB_W) % NB_H, z = i / (NB_W * NB_H);
            // the door that matters: the first one from the street a stranger can't pass (keys out, back to the street)
            if (p->c[z][y][x].cell == NK_CELL_DOOR && !(nb_darkmap[z][y][x] & DK_NIGHT)) { door = i; front = -1; }
            if (door >= 0 && front < 0 && i != door && (nb_darkmap[z][y][x] & DK_NIGHT)) front = i;
            nb_darkmap[z][y][x] |= DK_ROUTE;
            if ((nb_darkmap[z][y][x] & DK_NIGHT) && !(nb_darkmap[z][y][x] & DK_WATCHED) && p->c[z][y][x].cell != NK_CELL_DOOR) blind++;   // (behind a locked entrance no offender waits)
            int near = 0; for (int d = 0; d < 4; d++) { int ax = x + dx[d], ay = y + dy[d]; if (pf_in(p, ax, ay, z) && (nb_darkmap[z][ay][ax] & DK_HIDE)) near = 1; }
            if ((nb_darkmap[z][y][x] & DK_HIDE) || near) hides++;
        }
#undef DKI
        // the front door is overlooked if the cell in front of it (on the way) is watched
        int seen = 1;   // (a home with no locked door on its way: nothing to stand at)
        if (door >= 0 && front >= 0) { int fx = front % NB_W, fy = (front / NB_W) % NB_H, fz = front / (NB_W * NB_H); seen = (nb_darkmap[fz][fy][fx] & DK_WATCHED) != 0; }
        s.homesSeen += seen;
        if (blind > s.worstRoute) s.worstRoute = blind;
        s.routeHides += hides;
    }
    nb_hour = -1;
    // ---- the safe-housing reading, where people live ----
    if (s.homes) {
        for (int c = 0; c < DS_COUNT; c++) s.need[c] = 1;
        s.can[DS_ENTRANCE] = !s.openCommon; s.can[DS_DOORS] = s.homesSeen == s.homes; s.can[DS_ROUTE] = s.worstRoute <= 15; s.can[DS_HIDING] = !s.routeHides;
    }
    return s;
}
#endif
