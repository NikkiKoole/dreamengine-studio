// nkbuild/check.h — judge a Prefab the way navkit would. NOT shelf (nk-build bench only).
//
// 1. nb_detect(): a FAITHFUL port of navkit src/simulation/rooms.c as it is today (flood fill per
//    z bounded by blocking cells and doors, ClassifyRoom priority, dining set = table + chair on a
//    side cell; navkit 2e16c42e: outdoors, living, hall, wc, bathroom, stairs, lobby, doors counted
//    after the level's flood). It only knows navkit's own vocabulary, so a proposed WARDROBE or BATH
//    is invisible to it, exactly as it would be in the game. Stamped into an open world: at z 0 the
//    world around the lot is ground (flood leaking out = outdoors), above z 0 it is open air.
// 2. nb_reach(): which cells a mover can reach from the street entrance (walk, ramps, ladders,
//    elevator shafts; navkit's movement rules).
// 3. nb_judge(): each INTENDED room vs what navkit made of it -> OK / GAP (navkit's vocabulary
//    can't say it; a wishlist item) / BUG (the generator's fault: leak, merge, unreachable).
//    Findings are counted by message, so 40 identical bedrooms make one line "x40".
#ifndef NKBUILD_CHECK_H
#define NKBUILD_CHECK_H
#include <stdio.h>
#include "nav.h"

typedef struct { int z, cells, type, beds, cook, craft, dining, pile, windows,
                 furn, seats, toilets, washing, cold, sofas, bathing, doubles, desks, vertical, roofed, doors, extDoors, outdoors; } NbDet;

static uint16_t nb_det[NB_Z][NB_H][NB_W];
#define NB_MAXDET 4096
static NbDet    nb_dets[NB_MAXDET]; static int nb_ndet;
static uint8_t  nb_reachable[NB_Z][NB_H][NB_W];
static int      nb_railWall;   // 1: railings stop the flood like walls (navkit before 271b2d5b), to tell a railing merge from a real leak

static int nb_is_bed(int f)   { return f == NK_FURN_PLANK_BED || f == NK_FURN_LEAF_PILE || f == NK_FURN_GRASS_PILE || f == NK_FURN_DOUBLE_BED; }   // CAP_SLEEPING
static int nb_is_cook(int w)  { return w == NK_WS_CAMPFIRE || w == NK_WS_GROUND_FIRE || w == NK_WS_HEARTH || w == NK_WS_STOVE; }   // a counter only preps (navkit b2813e71)
static int nb_is_craft(int w) { return w == NK_WS_STONECUTTER || w == NK_WS_SAWMILL || w == NK_WS_CARPENTER ||
    w == NK_WS_KILN || w == NK_WS_CHARCOAL_PIT || w == NK_WS_BUTCHER || w == NK_WS_QUERN || w == NK_WS_LOOM ||
    w == NK_WS_TANNING_RACK || w == NK_WS_TAILOR || w == NK_WS_MUD_MIXER || w == NK_WS_ROPE_MAKER; }

// rooms.c IsRoomFloor (navkit 87fb5203): floor space is walkable, or would be but for blocking furniture
// standing on it (a shelf between two aisles). Those cells and what stands on them belong to the room.
static int nb_room_floor(const Prefab *p, int x, int y, int z) {
    if (!pf_in(p, x, y, z) || !(p->c[z][y][x].flags & NB_BLOCKED)) return pf_walkable(p, x, y, z);
    NbCell *c = (NbCell *)&p->c[z][y][x];
    c->flags &= ~NB_BLOCKED; int f = pf_walkable(p, x, y, z); c->flags |= NB_BLOCKED;
    return f;
}
static void nb_detect(const Prefab *p) {
    static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H];
    static uint8_t vis[NB_H][NB_W];
    memset(nb_det, 0, sizeof nb_det[0] * p->d); nb_ndet = 1;
    for (int z = 0; z < p->d; z++) {
        memset(vis, 0, sizeof vis);
        for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
            if (vis[y][x]) continue;
            int c = p->c[z][y][x].cell;
            if (c == NK_CELL_RAILING && !nb_railWall) continue;   // no seed, and not marked: a room's flood takes it in
            if (nk_blocks(c) || c == NK_CELL_DOOR || !nb_room_floor(p, x, y, z)) { vis[y][x] = 1; continue; }
            int head = 0, tail = 0, edge = 0;
            qx[tail] = x; qy[tail++] = y; vis[y][x] = 1;
            while (head < tail) {
                int cx = qx[head], cy = qy[head++];
                static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
                for (int d = 0; d < 4; d++) {
                    int nx = cx + dx[d], ny = cy + dy[d];
                    if (nx < 0 || ny < 0 || nx >= p->w || ny >= p->h) { if (pf_walkable(p, nx, ny, z)) edge = 1; continue; }
                    if (vis[ny][nx]) continue;
                    int nc = p->c[z][ny][nx].cell;
                    // railings split walking, not space (navkit 271b2d5b): the railing joins the
                    // room and the flood goes on through it, a pen in a barn or a gallery over its hall
                    if (nc == NK_CELL_RAILING && !nb_railWall) { vis[ny][nx] = 1; qx[tail] = nx; qy[tail++] = ny; continue; }
                    if ((nk_blocks(nc) && nc != NK_CELL_DOOR) || nc == NK_CELL_DOOR) continue;
                    if (!nb_room_floor(p, nx, ny, z)) continue;
                    vis[ny][nx] = 1; qx[tail] = nx; qy[tail++] = ny;
                }
            }
            if (edge || nb_ndet >= NB_MAXDET) continue;
            int id = nb_ndet++;
            NbDet *r = &nb_dets[id]; memset(r, 0, sizeof *r); r->z = z; r->cells = tail;
            for (int i = 0; i < tail; i++) {
                nb_det[z][qy[i]][qx[i]] = id;
                int roofed = 0;   // IsExposedToSky: anything but air, or a floor, above (above the lot: open sky)
                for (int zz = z + 1; zz < p->d && !roofed; zz++) { const NbCell *a = &p->c[zz][qy[i]][qx[i]]; roofed = a->cell != NK_CELL_AIR || (a->flags & NB_FLOOR); }
                r->roofed += roofed;
                int hc = p->c[z][qy[i]][qx[i]].cell;
                if (nk_is_ladder(hc) || nk_is_ramp(hc) || hc == NK_CELL_ELEVATOR) r->vertical++;
            }
            r->outdoors = r->roofed * 2 < r->cells;
        }
    }
    // scan contents (furniture, workshops, stockpiles, windows), then classify like ClassifyRoom
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i];
        int id = nb_det[t->z][t->y][t->x];
        if (!id) continue;
        NbDet *r = &nb_dets[id];
        if (t->kind == NB_ANIMAL) continue;   // (a spawn point: the herd isn't the room's furniture)
        if (t->kind == NB_WS) { if (nb_is_cook(t->type)) r->cook++; else if (nb_is_craft(t->type)) r->craft++; continue; }
        if (NK_IS_PROPOSED(t->type)) continue;   // not in navkit's vocabulary: not there for it
        r->furn++;
        if (nb_is_bed(t->type)) r->beds++;
        if (t->type == NK_FURN_CHAIR || t->type == NK_FURN_SOFA) r->seats++;
        if (t->type == NK_FURN_TOILET || t->type == NK_FURN_PIT_LATRINE) r->toilets++;
        if (t->type == NK_FURN_SINK || t->type == NK_FURN_BATH || t->type == NK_FURN_SHOWER) r->washing++;
        if (t->type == NK_FURN_BATH || t->type == NK_FURN_SHOWER) r->bathing++;
        if (t->type == NK_FURN_DOUBLE_BED) r->doubles++;
        if (t->type == NK_FURN_DESK) r->desks++;
        if (t->type == NK_FURN_FRIDGE) r->cold++;
        if (t->type == NK_FURN_SOFA) r->sofas++;
        if (t->type == NK_FURN_TABLE) {
            static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
            for (int d = 0; d < 4; d++) {
                int nx = t->x + dx[d], ny = t->y + dy[d];
                if (!pf_in(p, nx, ny, t->z) || nb_det[t->z][ny][nx] != id) continue;
                int j = pf_thing_at(p, nx, ny, t->z);
                if (j >= 0 && p->thing[j].kind == NB_FURN && p->thing[j].type == NK_FURN_CHAIR) { r->dining++; break; }
            }
        }
    }
    // multi-cell workshops: navkit counts one in a room if any of its tiles lies in the room (rooms.c)
    for (int i = 0; i < p->nworks; i++) {
        const NbWorks *w = &p->works[i]; const NkWsTemplate *T = &NK_WS_TEMPLATE[w->type];
        int id = 0;
        for (int ty = 0; ty < T->h && !id; ty++) for (int tx = 0; tx < T->w && !id; tx++)
            if (pf_in(p, w->x + tx, w->y + ty, w->z)) id = nb_det[w->z][w->y + ty][w->x + tx];
        if (!id) continue;
        if (nb_is_cook(w->type)) nb_dets[id].cook++; else if (nb_is_craft(w->type)) nb_dets[id].craft++;
    }
    for (int i = 0; i < p->npile; i++) {
        const NbPile *s = &p->pile[i];
        for (int y = s->y; y < s->y + s->h; y++) for (int x = s->x; x < s->x + s->w; x++)
            if (pf_in(p, x, y, s->z) && nb_det[s->z][y][x]) nb_dets[nb_det[s->z][y][x]].pile++;
    }
    // doors (rooms.c post-pass): each door counts once for every distinct room beside it; it leads
    // outside if a side is off the map, walkable ground that's no room, or an outdoors room
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        if (p->c[z][y][x].cell != NK_CELL_DOOR) continue;
        int side[4], ns = 0, out = 0;
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (!pf_in(p, nx, ny, z)) { if (pf_walkable(p, nx, ny, z)) out = 1; continue; }   // the world round the lot
            int a = nb_det[z][ny][nx];
            if (!a) { if (pf_walkable(p, nx, ny, z)) out = 1; continue; }
            if (nb_dets[a].outdoors) out = 1;
            int seen = 0; for (int k = 0; k < ns; k++) seen |= side[k] == a;
            if (!seen) side[ns++] = a;
        }
        for (int k = 0; k < ns; k++) { nb_dets[side[k]].doors++; nb_dets[side[k]].extDoors += out; }
    }
    for (int id = 1; id < nb_ndet; id++) {   // ClassifyRoom, first match wins
        NbDet *r = &nb_dets[id];
        int empty = !r->furn && !r->cook && !r->craft && !r->pile;
        r->type = r->outdoors ? NT_OUTDOORS : r->cook ? NT_KITCHEN : r->craft ? NT_WORKSHOP :   // a fridge doesn't make a kitchen (6861df82)
                  (r->beds >= 3 && !r->doubles) ? NT_BARRACKS : r->beds ? NT_BEDROOM :   // b2813e71
                  r->bathing ? NT_BATHROOM : r->toilets ? NT_WC : r->washing ? NT_BATHROOM :
                  r->sofas ? NT_LIVING : (r->desks && r->seats) ? NT_OFFICE : r->dining ? NT_DINING : r->seats ? NT_LIVING :
                  r->pile ? NT_STORAGE :
                  empty && r->extDoors && r->cells >= 24 ? NT_LOBBY : empty && r->vertical ? NT_STAIRS :   // LOBBY_MIN_CELLS
                  empty && r->doors >= 2 ? NT_HALL : NT_GENERIC;
    }
}

static void nb_reach(const Prefab *p, int useLift) {
    static int16_t qx[NB_W * NB_H * NB_Z], qy[NB_W * NB_H * NB_Z]; static int8_t qz[NB_W * NB_H * NB_Z];
    memset(nb_reachable, 0, sizeof nb_reachable[0] * p->d);
    int head = 0, tail = 0;
#define NB_PUSH(X, Y, Z) do { if (pf_in(p, X, Y, Z) && !nb_reachable[Z][Y][X] && pf_walkable(p, X, Y, Z)) { \
        nb_reachable[Z][Y][X] = 1; qx[tail] = X; qy[tail] = Y; qz[tail++] = Z; } } while (0)
    NB_PUSH(p->entX, p->entY, 0);
    // the whole street edge at z 0 counts as "outside": walk in from anywhere along it
    for (int x = 0; x < p->w; x++) NB_PUSH(x, p->h - 1, 0);
    while (head < tail) {
        int x = qx[head], y = qy[head], z = qz[head++];
        int c = p->c[z][y][x].cell;
        static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) if (pf_step_ok(p, x, y, z, x + dx[d], y + dy[d])) NB_PUSH(x + dx[d], y + dy[d], z);
        if (nk_is_ramp(c)) {   // up the ramp to its high-side exit at z+1
            int ex = x + (c == NK_CELL_RAMP_E) - (c == NK_CELL_RAMP_W), ey = y + (c == NK_CELL_RAMP_S) - (c == NK_CELL_RAMP_N);
            NB_PUSH(ex, ey, z + 1);
        }
        if (z > 0) for (int d = 0; d < 4; d++) {   // down a ramp whose exit is this cell
            int rx = x - dx[d], ry = y - dy[d];
            if (!pf_in(p, rx, ry, z - 1)) continue;
            int rc = p->c[z - 1][ry][rx].cell;
            int ex = rx + (rc == NK_CELL_RAMP_E) - (rc == NK_CELL_RAMP_W), ey = ry + (rc == NK_CELL_RAMP_S) - (rc == NK_CELL_RAMP_N);
            if (nk_is_ramp(rc) && ex == x && ey == y) NB_PUSH(rx, ry, z - 1);
        }
        if (c == NK_CELL_ELEVATOR && useLift) {
            if (z + 1 < p->d && p->c[z + 1][y][x].cell == NK_CELL_ELEVATOR) NB_PUSH(x, y, z + 1);
            if (z > 0 && p->c[z - 1][y][x].cell == NK_CELL_ELEVATOR) NB_PUSH(x, y, z - 1);
        }
        if (nk_is_ladder(c)) {
            if (z + 1 < p->d && nk_is_ladder(p->c[z + 1][y][x].cell)) NB_PUSH(x, y, z + 1);
            if (z > 0 && nk_is_ladder(p->c[z - 1][y][x].cell)) NB_PUSH(x, y, z - 1);
        }
    }
#undef NB_PUSH
}

// ---------- findings, counted by message ----------
enum { NF_OK, NF_GAP, NF_BUG, NF_NOTE, NF_NORM };   // NORM: the building breaks a rule (not the generator's fault)
typedef struct { char msg[96]; int sev, count; } NbFinding;
static NbFinding nb_find[96]; static int nb_nfind;
static void nb_note(int sev, const char *msg) {
    for (int i = 0; i < nb_nfind; i++) if (nb_find[i].sev == sev && !strcmp(nb_find[i].msg, msg)) { nb_find[i].count++; return; }
    if (nb_nfind >= 96) return;
    snprintf(nb_find[nb_nfind].msg, sizeof nb_find[0].msg, "%s", msg);
    nb_find[nb_nfind].sev = sev; nb_find[nb_nfind++].count = 1;
}

// "navkit has no room type for X": one line listing every such kind
static char nb_untyped[160]; static int nb_nuntyped;
static void nb_note_type(const char *kind) {
    nb_nuntyped++;
    if (strstr(nb_untyped, kind)) return;
    size_t l = strlen(nb_untyped);
    snprintf(nb_untyped + l, sizeof nb_untyped - l, "%s%s", l ? ", " : "", kind);
}
typedef struct { int verdict, det, ntype, reach; } NbJudge;   // per intended room
static NbJudge nb_judged[NB_MAXROOM];
typedef struct { int rooms, ok, gap, bug, unitsReach, unitsStairs, units; } NbScore;

// What navkit SHOULD call each of our room kinds, if its vocabulary could say it.
static int rk_expect(int k) {
    if (rk_outdoor(k)) return NT_OUTDOORS;
    switch (k) { case RK_BEDROOM: return NT_BEDROOM; case RK_KITCHEN: return NT_KITCHEN;
                 case RK_LIVING: case RK_LOUNGE: case RK_DAYROOM: return NT_LIVING;
                 case RK_BATH: case RK_SANITARY: return NT_BATHROOM; case RK_WC: return NT_WC;
                 case RK_HALL: case RK_TOILETS: case RK_SERVICE: case RK_CELLBLOCK: return NT_HALL;
                 case RK_LOBBY: case RK_FOYER: return NT_LOBBY; case RK_STAIR: return NT_STAIRS;
                 case RK_OFFICE: case RK_BUREAU: case RK_STUDY: return NT_OFFICE; case RK_STORAGE: return NT_STORAGE; case RK_WORKHALL: return NT_WORKSHOP;
                 case RK_DORM: return NT_BARRACKS; case RK_DINING: return NT_DINING; case RK_GREATHALL: return NT_DINING; case RK_CELL: return NT_BEDROOM; case RK_TICKETS: return NT_GENERIC;
                 default: return NT_GENERIC; }
}

static NbScore nb_judge(Prefab *p) {
    NbScore s = { 0 };
    nb_detect(p); nb_nfind = 0;
    // stairs only first (the lift is out of order): which flats can you still walk to?
    // a household counts only if EVERY room it owns is reached (a flat cut off upstairs must not count
    // through its storage box in the plinth)
    static uint8_t stairRoom[NB_MAXROOM]; memset(stairRoom, 0, sizeof stairRoom);
    nb_reach(p, 0);
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room;
        if (r && nb_reachable[z][y][x]) stairRoom[r] = 1;
    }
    nb_reach(p, 1); nb_untyped[0] = 0; nb_nuntyped = 0;
    static int owner[NB_MAXDET];   // detected id -> first intended room seen in it (merge detection)
    for (int i = 0; i < NB_MAXDET; i++) owner[i] = 0;
    for (int r = 1; r < p->nroom; r++) { nb_judged[r] = (NbJudge){ 0 }; p->room[r].cells = 0; }
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room; if (!r) continue;
        p->room[r].cells++;
        if (nb_reachable[z][y][x]) nb_judged[r].reach = 1;
        int d = nb_det[z][y][x];
        if (d) { if (!nb_judged[r].det) nb_judged[r].det = d;
                 if (!owner[d]) owner[d] = r;
                 else if (owner[d] != r && !nb_judged[r].verdict) nb_judged[r].verdict = -owner[d]; }  // merged
    }
    // a merge or a leak that is only there because a railing doesn't stop the flood: detect again with
    // railings as walls. Rooms that come apart that way are navkit's rule at work, not a missing wall.
    static uint16_t railDet[NB_Z][NB_H][NB_W]; static int16_t rx[NB_MAXROOM], ry[NB_MAXROOM], rz[NB_MAXROOM];
    int again = 0;
    for (int r = 1; r < p->nroom; r++) rz[r] = -1;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room, c = p->c[z][y][x].cell;
        if (r && rz[r] < 0 && !nk_blocks(c) && c != NK_CELL_DOOR && pf_walkable(p, x, y, z)) { rx[r] = x; ry[r] = y; rz[r] = z; } }
    for (int r = 1; r < p->nroom; r++) if (p->room[r].cells && nb_judged[r].reach &&
        (nb_judged[r].verdict < 0 || (!nb_judged[r].det && !rk_outdoor(p->room[r].kind)))) again = 1;
    if (again) { nb_railWall = 1; nb_detect(p); memcpy(railDet, nb_det, sizeof railDet); nb_railWall = 0; nb_detect(p); }
    #define NB_RAILDET(r) (rz[r] < 0 ? 0 : railDet[rz[r]][ry[r]][rx[r]])
    char m[96];
    for (int r = 1; r < p->nroom; r++) {
        NbRoom *R = &p->room[r]; NbJudge *J = &nb_judged[r];
        if (!R->cells) continue;
        s.rooms++;
        int merged = J->verdict < 0 ? -J->verdict : 0;
        J->ntype = J->det ? nb_dets[J->det].type : -1;
        if (!J->reach) { J->verdict = NF_BUG; snprintf(m, sizeof m, "%s unreachable", rk_name(R->kind)); nb_note(NF_BUG, m); }
        else if (rk_outdoor(R->kind)) {
            if (J->det && J->ntype != NT_OUTDOORS) { J->verdict = NF_GAP; snprintf(m, sizeof m, "open-air %s = %s", rk_name(R->kind), nt_name(J->ntype)); nb_note(NF_GAP, m); }
            else J->verdict = NF_OK;   // not a room, or a room navkit knows is outdoors
        }
        else if (merged && NB_RAILDET(r) && NB_RAILDET(r) != NB_RAILDET(merged)) {
            J->verdict = NF_GAP; snprintf(m, sizeof m, "%s is one room with %s over a railing", rk_name(R->kind), rk_name(p->room[merged].kind)); nb_note(NF_GAP, m); }
        else if (!J->det && NB_RAILDET(r)) J->verdict = NF_OK;   // fenced, not walled: outdoors, as a garden should be
        else if (merged) { J->verdict = NF_BUG; snprintf(m, sizeof m, "%s leaks into %s", rk_name(R->kind), rk_name(p->room[merged].kind)); nb_note(NF_BUG, m); }
        else if (!J->det) { J->verdict = NF_BUG; snprintf(m, sizeof m, "%s is open to outside", rk_name(R->kind)); nb_note(NF_BUG, m); }
        else if (J->ntype == NT_OUTDOORS) { J->verdict = NF_BUG; snprintf(m, sizeof m, "%s has no roof", rk_name(R->kind)); nb_note(NF_BUG, m); }
        else if (J->ntype == rk_expect(R->kind) && J->ntype != NT_GENERIC) J->verdict = NF_OK;
        else if (J->ntype == NT_GENERIC && rk_expect(R->kind) == NT_GENERIC) {
            J->verdict = NF_GAP; nb_note_type(rk_name(R->kind));
        } else {
            J->verdict = NF_GAP;
            snprintf(m, sizeof m, "%s = %s", rk_name(R->kind), nt_name(J->ntype)); nb_note(NF_GAP, m);
        }
        if (J->verdict == NF_OK) s.ok++; else if (J->verdict == NF_GAP) s.gap++; else s.bug++;
    }
    #undef NB_RAILDET
    // per unit: is its front door reachable (any of its rooms reachable counts as the unit)
    static uint8_t ureach[512], stairUnit[512], owns[512];
    memset(ureach, 1, sizeof ureach); memset(stairUnit, 1, sizeof stairUnit); memset(owns, 0, sizeof owns);
    for (int r = 1; r < p->nroom; r++) {
        int u = p->room[r].unit; if (u <= 0 || u >= 512 || !p->room[r].cells) continue;
        owns[u] = 1; if (!nb_judged[r].reach) ureach[u] = 0; if (!stairRoom[r]) stairUnit[u] = 0;
    }
    for (int u = 0; u < 512; u++) if (!owns[u]) ureach[u] = stairUnit[u] = 0;
    s.units = p->nunit;
    for (int u = 1; u <= p->nunit && u < 512; u++) { s.unitsReach += ureach[u]; s.unitsStairs += stairUnit[u]; }
    if (s.unitsStairs < s.unitsReach) { char m2[96]; snprintf(m2, sizeof m2, "%d flats only reachable by lift", s.unitsReach - s.unitsStairs); nb_note(NF_BUG, m2); s.bug++; }
    return s;
}

// ---------- the wishlist: proposed vocabulary in use, counted ----------
typedef struct { const char *what; char name[24]; int count; } NbWish;
static NbWish nb_wish[64]; static int nb_nwish;
static void nb_wish_add(const char *what, const char *name) {
    for (int i = 0; i < nb_nwish; i++) if (nb_wish[i].what == what && !strcmp(nb_wish[i].name, name)) { nb_wish[i].count++; return; }
    if (nb_nwish >= 64) return;
    nb_wish[nb_nwish].what = what; snprintf(nb_wish[nb_nwish].name, 24, "%s", name); nb_wish[nb_nwish++].count = 1;
}
static void nb_wishlist(const Prefab *p) {
    nb_nwish = 0;
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        const NbCell *c = &p->c[z][y][x];
        if (NK_IS_PROPOSED(c->cell)) nb_wish_add("cell", nk_cell_name(c->cell));
        if (c->pipe) nb_wish_add("layer", "PIPES (pipeGrid)");   // plumb.h, design/nk-plumbing.md
        if (c->cell != NK_CELL_AIR && NK_IS_PROPOSED(c->wallMat)) nb_wish_add("material", nk_mat_name(c->wallMat));
        else if ((c->flags & NB_FLOOR) && NK_IS_PROPOSED(c->floorMat)) nb_wish_add("material", nk_mat_name(c->floorMat));
    }
    for (int i = 0; i < p->nthing; i++)
        if (p->thing[i].kind == NB_FURN && NK_IS_PROPOSED(p->thing[i].type)) nb_wish_add("furniture", nk_furn_name(p->thing[i].type));
}
#endif
