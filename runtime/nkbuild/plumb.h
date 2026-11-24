// nkbuild/plumb.h — plumbing: lay pipes and judge them. NOT shelf (nk-build bench only).
// Design: docs/design/nk-plumbing.md. The pipe byte (NbCell.pipe, NKP_PIPE_*) is PROPOSED vocabulary,
// a mirror of navkit's future pipeGrid layer.
//
// Two networks, SUPPLY and DRAIN. Pipes of one network connect to their 4 neighbours in the same storey;
// STACK cells (walls) also connect up and down. A water fixture is on a network if its own cell's floor
// or a neighbouring wall cell carries that network. END cells meet the street (the main, the sewer).
// A VALVE cuts the branches leaving its cell in that storey; a stack runs on through it.
//
// The norms (nb_plumb): only judged for a building that lays pipes at all.
//   connected   every sink, tap, bath, shower and toilet reaches the street on both networks
//   fall        a drain runs at most PL_FALL_TOILET (toilet) / PL_FALL_OTHER cells sideways to a stack
//   stacks      a stack is unbroken wall from the ground up, ends at the sewer; wall pipes only in walls
//   neighbours  no pipe in the floor of another dwelling than the one it serves (z 0, the crawl space, is free)
//   stopcock    each dwelling has a valve that shuts off all its water and nobody else's
//   intake      every supply END sits on or beside water or a source piece (the water main, later a barrel, a tank)
// Pressure (a booster pump on tall blocks) comes later, with the first building tall enough (the slab).
#ifndef NKBUILD_PLUMB_H
#define NKBUILD_PLUMB_H
#include "check.h"

#define PL_FALL_TOILET 3   // provisional (nk-plumbing.md: NTR 3216 table 4.2 holds the real limits)
#define PL_FALL_OTHER  6

enum { PL_CONNECTED, PL_FALL, PL_STACKS, PL_NEIGHBOURS, PL_STOPCOCK, PL_INTAKE, PL_COUNT };
static const char *pl_name(int k) { static const char *n[] = { "connected", "fall", "stacks", "neighbours", "stopcock", "intake" }; return n[k]; }
typedef struct { int can[PL_COUNT], need[PL_COUNT], fixtures, stacks, pipes; } NbPlumbScore;

static int pl_fixture(const NbThing *t) {   // a water fixture: needs both networks
    return t->kind == NB_FURN && (t->type == NK_FURN_TAP || t->type == NK_FURN_SINK || t->type == NK_FURN_BATH ||
                                  t->type == NK_FURN_SHOWER || t->type == NK_FURN_TOILET);
}
static int pl_netbits(int net) { return net ? NKP_PIPE_DRAIN : NKP_PIPE_SUPPLY; }   // net 0 = supply, 1 = drain
static int pl_wallbit(int net) { return net ? NKP_PIPE_WALL_DRAIN : NKP_PIPE_WALL_SUPPLY; }
static int pl_floorbit(int net) { return net ? NKP_PIPE_FLOOR_DRAIN : NKP_PIPE_FLOOR_SUPPLY; }

// lay: OR bits into a cell
static void pl_lay(Prefab *p, int x, int y, int z, int bits) { if (pf_in(p, x, y, z)) p->c[z][y][x].pipe |= bits; }

// the cells a fixture plugs into on network net: its own floor, or a wall pipe beside it
static int pl_attach(const Prefab *p, const NbThing *t, int net, int *ax, int *ay) {
    int n = 0;
    if (p->c[t->z][t->y][t->x].pipe & pl_floorbit(net)) { ax[n] = t->x; ay[n++] = t->y; }
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int d = 0; d < 4; d++) {
        int x = t->x + dx[d], y = t->y + dy[d];
        if (pf_in(p, x, y, t->z) && (p->c[t->z][y][x].pipe & pl_wallbit(net))) { ax[n] = x; ay[n++] = y; }
    }
    return n;
}

// flood network net from every END; vx/vy/vz: a closed valve (its same-storey edges cut), vz < 0 = none
static uint8_t pl_mark[NB_Z][NB_H][NB_W];
static int pl_vx = -1, pl_vy = -1, pl_vz = -1;   // the valve the last flood had shut
static void pl_flood(const Prefab *p, int net, int vx, int vy, int vz) {
    pl_vx = vx; pl_vy = vy; pl_vz = vz;
    static int16_t qx[NB_Z * NB_H * NB_W / 4], qy[NB_Z * NB_H * NB_W / 4]; static int8_t qz[NB_Z * NB_H * NB_W / 4];
    const int QN = NB_Z * NB_H * NB_W / 4, nb = pl_netbits(net);
    memset(pl_mark, 0, sizeof pl_mark);
    int head = 0, tail = 0;
#define PL_PUSH(X, Y, Z) do { if (!pl_mark[Z][Y][X] && tail < QN) { pl_mark[Z][Y][X] = 1; qx[tail] = X; qy[tail] = Y; qz[tail++] = Z; } } while (0)
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int b = p->c[z][y][x].pipe; if ((b & NKP_PIPE_END) && (b & nb)) PL_PUSH(x, y, z); }
    while (head < tail) {
        int x = qx[head], y = qy[head], z = qz[head++], b = p->c[z][y][x].pipe;
        int closed = (x == vx && y == vy && z == vz) || (b & NKP_PIPE_VALVE_CLOSED);   // a shut stopcock cuts its branches too
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        if (!closed) for (int d = 0; d < 4; d++) {
            int X = x + dx[d], Y = y + dy[d];
            if (!pf_in(p, X, Y, z) || !(p->c[z][Y][X].pipe & nb)) continue;
            if ((X == vx && Y == vy && z == vz) || (p->c[z][Y][X].pipe & NKP_PIPE_VALVE_CLOSED)) continue;   // into a closed valve from the side: shut
            PL_PUSH(X, Y, z);
        }
        if ((b & NKP_PIPE_STACK) && (b & pl_wallbit(net))) for (int dz = -1; dz <= 1; dz += 2) {
            int Z = z + dz; if (Z < 0 || Z >= p->d) continue;
            int c = p->c[Z][y][x].pipe; if ((c & NKP_PIPE_STACK) && (c & pl_wallbit(net))) PL_PUSH(x, y, Z);
        }
    }
#undef PL_PUSH
}
static int pl_reached(const Prefab *p, const NbThing *t, int net) {
    int ax[5], ay[5], n = pl_attach(p, t, net, ax, ay);
    for (int i = 0; i < n; i++) {
        int shut = (ax[i] == pl_vx && ay[i] == pl_vy && t->z == pl_vz) || (p->c[t->z][ay[i]][ax[i]].pipe & NKP_PIPE_VALVE_CLOSED);
        if (ax[i] == t->x && ay[i] == t->y) shut = 0;   // its own floor: a branch, already past the valve
        if (!shut && pl_mark[t->z][ay[i]][ax[i]]) return 1;   // a fixture plugged into a shut valve's cell is cut
    }
    return 0;
}
// sideways drain run (same storey) from a fixture to the nearest stack or outlet, in cells; -1 = none
static int pl_fall(const Prefab *p, const NbThing *t) {
    static int16_t qx[NB_H * NB_W], qy[NB_H * NB_W], dist[NB_H][NB_W];
    const int nb = NKP_PIPE_DRAIN; int z = t->z, head = 0, tail = 0;
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) dist[y][x] = -1;
    int ax[5], ay[5], n = pl_attach(p, t, 1, ax, ay);
    for (int i = 0; i < n; i++) if (dist[ay[i]][ax[i]] < 0) { dist[ay[i]][ax[i]] = ax[i] == t->x && ay[i] == t->y ? 0 : 1; qx[tail] = ax[i]; qy[tail++] = ay[i]; }
    int best = -1;
    while (head < tail) {
        int x = qx[head], y = qy[head++], b = p->c[z][y][x].pipe;
        if ((b & NKP_PIPE_STACK) || (b & NKP_PIPE_END)) { if (best < 0 || dist[y][x] < best) best = dist[y][x]; continue; }
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) {
            int X = x + dx[d], Y = y + dy[d];
            if (!pf_in(p, X, Y, z) || dist[Y][X] >= 0 || !(p->c[z][Y][X].pipe & nb)) continue;
            dist[Y][X] = dist[y][x] + 1; qx[tail] = X; qy[tail++] = Y;
        }
    }
    return best;
}

static int pl_unit_at(const Prefab *p, int x, int y, int z) { int r = p->c[z][y][x].room; return r ? p->room[r].unit : 0; }

static NbPlumbScore nb_plumb(const Prefab *p) {
    NbPlumbScore s; memset(&s, 0, sizeof s);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (p->c[z][y][x].pipe) s.pipes++;
    if (!s.pipes) return s;   // a building without pipes isn't judged (yet)
    char m[96];
    // connected: both networks from the street
    static uint8_t onS[NB_MAXTHING]; memset(onS, 0, sizeof onS);
    pl_flood(p, 0, -1, -1, -1);
    for (int i = 0; i < p->nthing; i++) if (pl_fixture(&p->thing[i])) { s.fixtures++; onS[i] = pl_reached(p, &p->thing[i], 0); }
    pl_flood(p, 1, -1, -1, -1);
    s.need[PL_CONNECTED] = s.need[PL_FALL] = s.fixtures;
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i]; if (!pl_fixture(t)) continue;
        int onD = pl_reached(p, t, 1);
        if (onS[i] && onD) s.can[PL_CONNECTED]++;
        else { snprintf(m, sizeof m, "a %s with no %s", nk_furn_name(t->type), !onS[i] && !onD ? "water in or out" : !onS[i] ? "water to it" : "drain"); nb_note(NF_NORM, m); }
        int f = pl_fall(p, t), lim = t->type == NK_FURN_TOILET ? PL_FALL_TOILET : PL_FALL_OTHER;
        if (f >= 0 && f <= lim) s.can[PL_FALL]++;
        else if (onD) { snprintf(m, sizeof m, "a %s %d m of drain from a stack (%d at most)", nk_furn_name(t->type), f, lim); nb_note(NF_NORM, m); }
    }
    // stacks: one column per (x,y); unbroken wall from z 0 up, an outlet at the foot; wall pipes only in walls
    int wallOff = 0;
    static uint8_t col[NB_H][NB_W]; memset(col, 0, sizeof col);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        const NbCell *c = &p->c[z][y][x];
        if ((c->pipe & (NKP_PIPE_WALL_SUPPLY | NKP_PIPE_WALL_DRAIN | NKP_PIPE_STACK)) && c->cell != NK_CELL_WALL) wallOff++;
        if (c->pipe & NKP_PIPE_STACK) col[y][x] = 1;
    }
    for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) if (col[y][x]) {
        s.stacks++;
        int top = -1; for (int z = 0; z < p->d; z++) if (p->c[z][y][x].pipe & NKP_PIPE_STACK) top = z;
        int ok = (p->c[0][y][x].pipe & NKP_PIPE_STACK) && (p->c[0][y][x].pipe & NKP_PIPE_END);   // a soil stack to the sewer, a riser from its intake
        for (int z = 0; z <= top && ok; z++) ok = (p->c[z][y][x].pipe & NKP_PIPE_STACK) && p->c[z][y][x].cell == NK_CELL_WALL;
        if (ok) s.can[PL_STACKS]++;
        else { nb_note(NF_NORM, (p->c[0][y][x].pipe & NKP_PIPE_END) ? "a stack broken on its way down" : "a stack with no end at its foot (the sewer, the main)"); }
    }
    s.need[PL_STACKS] = s.stacks + (wallOff > 0);
    if (wallOff) nb_note(NF_NORM, "a wall pipe outside a wall (in a door or window)"); else if (s.stacks) s.can[PL_STACKS] += 0;
    if (!wallOff && s.need[PL_STACKS] > s.stacks) s.can[PL_STACKS]++;
    // neighbours: floor pipes above the crawl space, per run of one network, lie only under the dwelling(s) they serve
    for (int net = 0; net < 2; net++) {
        const int fb = pl_floorbit(net);
        static uint8_t seen[NB_H][NB_W]; static int16_t qx[NB_H * NB_W], qy[NB_H * NB_W];
        for (int z = 1; z < p->d; z++) {
            memset(seen, 0, sizeof seen);
            for (int y0 = 0; y0 < p->h; y0++) for (int x0 = 0; x0 < p->w; x0++) {
                int b0 = p->c[z][y0][x0].pipe;
                if (seen[y0][x0] || !(b0 & fb) || (b0 & NKP_PIPE_STACK)) continue;
                int head = 0, tail = 0; seen[y0][x0] = 1; qx[tail] = x0; qy[tail++] = y0;
                while (head < tail) {
                    int x = qx[head], y = qy[head++];
                    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
                    for (int d = 0; d < 4; d++) {
                        int X = x + dx[d], Y = y + dy[d]; if (!pf_in(p, X, Y, z) || seen[Y][X]) continue;
                        int b = p->c[z][Y][X].pipe; if (!(b & fb) || (b & NKP_PIPE_STACK)) continue;
                        seen[Y][X] = 1; qx[tail] = X; qy[tail++] = Y;
                    }
                }
                // the dwellings this run serves: whose fixtures stand on it
                int served[8], ns = 0;
                for (int i = 0; i < p->nthing; i++) {
                    const NbThing *t = &p->thing[i]; if (!pl_fixture(t) || t->z != z || !seen[t->y][t->x]) continue;
                    int in = 0; for (int k = 0; k < tail; k++) in |= qx[k] == t->x && qy[k] == t->y; if (!in) continue;
                    int u = pl_unit_at(p, t->x, t->y, z), dup = 0; for (int k = 0; k < ns; k++) dup |= served[k] == u;
                    if (!dup && ns < 8) served[ns++] = u;
                }
                int bad = 0;
                for (int k = 0; k < tail && !bad; k++) {
                    int u = pl_unit_at(p, qx[k], qy[k], z); if (!u) continue;
                    int ok = 0; for (int j = 0; j < ns; j++) ok |= served[j] == u;
                    if (!ok) bad = 1;
                }
                s.need[PL_NEIGHBOURS]++;
                if (!bad) s.can[PL_NEIGHBOURS]++; else nb_note(NF_NORM, "a pipe under the neighbours' floor");
            }
        }
    }
    // stopcock: per dwelling with water, a valve whose closing cuts all its fixtures and no one else's
    {
        static int16_t vx[256], vy[256]; static int8_t vz[256]; int nv = 0;
        for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++)
            if ((p->c[z][y][x].pipe & NKP_PIPE_VALVE) && nv < 256) { vx[nv] = x; vy[nv] = y; vz[nv++] = z; }
        static uint8_t hasWater[512], ok[512]; memset(hasWater, 0, sizeof hasWater); memset(ok, 0, sizeof ok);
        for (int i = 0; i < p->nthing; i++) if (pl_fixture(&p->thing[i]) && onS[i]) {
            int u = pl_unit_at(p, p->thing[i].x, p->thing[i].y, p->thing[i].z); if (u > 0 && u < 512) hasWater[u] = 1; }
        for (int v = 0; v < nv; v++) {
            pl_flood(p, 0, vx[v], vy[v], vz[v]);
            int cutU = -1, mixed = 0, whole = 1;
            for (int i = 0; i < p->nthing; i++) {
                const NbThing *t = &p->thing[i]; if (!pl_fixture(t) || !onS[i]) continue;
                if (pl_reached(p, t, 0)) continue;
                int u = pl_unit_at(p, t->x, t->y, t->z);
                if (cutU < 0) cutU = u; else if (cutU != u) mixed = 1;
            }
            if (cutU <= 0 || cutU >= 512 || mixed) continue;
            for (int i = 0; i < p->nthing && whole; i++) {   // and it cuts ALL of that dwelling's water
                const NbThing *t = &p->thing[i]; if (!pl_fixture(t) || !onS[i]) continue;
                if (pl_unit_at(p, t->x, t->y, t->z) == cutU && pl_reached(p, t, 0)) whole = 0;
            }
            if (whole) ok[cutU] = 1;
        }
        for (int u = 1; u < 512; u++) if (hasWater[u]) {
            s.need[PL_STOPCOCK]++;
            if (ok[u]) s.can[PL_STOPCOCK]++; else { snprintf(m, sizeof m, "a home with no stopcock of its own"); nb_note(NF_NORM, m); }
        }
    }
    // intake: a supply END sits on or beside water (the water sim) or a source piece
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int b = p->c[z][y][x].pipe; if (!(b & NKP_PIPE_END) || !(b & NKP_PIPE_SUPPLY)) continue;
        s.need[PL_INTAKE]++;
        int src = 0;
        for (int dy = -1; dy <= 1 && !src; dy++) for (int dx = -1; dx <= 1 && !src; dx++) {
            if (dx && dy) continue;
            int X = x + dx, Y = y + dy; if (!pf_in(p, X, Y, z)) continue;
            if (p->c[z][Y][X].water) src = 1;
            int t = pf_thing_at(p, X, Y, z); if (t >= 0 && p->thing[t].kind == NB_FURN && p->thing[t].type == NKP_FURN_WATER_MAIN) src = 1;
        }
        if (src) s.can[PL_INTAKE]++; else nb_note(NF_NORM, "a supply intake with no water (no main, no source)");
    }
    return s;
}
#endif
