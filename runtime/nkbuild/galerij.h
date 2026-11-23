// nkbuild/galerij.h — rules for a Dutch galerijflat (gallery-access slab, 1955-1975 systeembouw,
// as it stands in 1999). Lot in, Prefab out. NOT shelf (nk-build bench only).
//
// The archetype (docs/design/galerijflat.md): a slab of identical stacked floors; every dwelling's
// front door opens onto an open-air GALLERY along the street side; a stair + lift CORE at one end;
// the ground floor is a PLINTH of storage boxes (bergingen) and a bike shed, no dwellings.
//
// Cross-section, back (balcony side, low y) to front (street side, high y), in cells (1 cell = 1 m):
//
//   railing | balcony x2 | back wall | BACK BAND x4 (living, bedrooms) | wall | HALL | wall |
//   FRONT BAND x3 (kitchen, entry, bath, wc [, bedroom]) | front wall | gallery x2 | railing | street
//
// Along the slab: end wall | core (stairs, lift, lobby) | party wall | unit | party wall | unit ... | end wall.
// Walls line up on every floor (they are the structure); households and furniture vary per flat.
// Stairs are navkit RAMPS (one ramp per storey, switchback in a 2x3 well), the roof hatch a LADDER.
#ifndef NKBUILD_GALERIJ_H
#define NKBUILD_GALERIJ_H
#include <stdlib.h>
#include "nav.h"

typedef struct {
    int lotW, lotH;      // the lot, cells (street along the bottom edge)
    int floors;          // dwelling floors above the plinth (1..13)
    int mix;             // 0 = mostly small flats, 1 = mixed, 2 = mostly family flats
    int towerRight;      // core at the right end instead of the left
    uint32_t seed;
} GalLot;

enum { HH_SINGLE, HH_COUPLE, HH_ELDERLY, HH_FAMILY, HH_COUNT };
static const char *hh_name(int h) { static const char *n[] = { "single", "couple", "elderly couple", "family" }; return n[h]; }

typedef struct { int z, x0, x1, beds, household, kids, mirrored, entryFirst; int id; } GalUnit;   // entryFirst: front door at the flat's edge (portiek)
static GalUnit gal_units[512]; static int gal_nunits;
static int gal_misfit;   // furniture items that found no place (a NOTE, not a failure)
static int gal_misfit_by[2][NB_TYPES];   // [kind][type] -> count, to say WHAT didn't fit

// ---------- furniture placement: keep the room walkable from its doors ----------
enum { PL_WALL, PL_ANY, PL_NEXT, PL_OPEN };   // against a wall / anywhere / next to an item / off the walls
static int gal_free(Prefab *p, int x, int y, int z, int room) {
    return pf_in(p, x, y, z) && p->c[z][y][x].room == room && ((p->c[z][y][x].flags & NB_FLOOR) || z == 0) &&   // ground is floor too (a pitch)
           p->c[z][y][x].cell == NK_CELL_AIR && pf_thing_at(p, x, y, z) < 0;
}
// for "can you still get around": a chair is passable (navkit furniture never blocks; you reach a
// table FROM its chair), everything else is in the way
static int gal_pass(Prefab *p, int x, int y, int z, int room) {
    if (gal_free(p, x, y, z, room)) return 1;
    if (!pf_in(p, x, y, z) || p->c[z][y][x].room != room) return 0;
    int i = pf_thing_at(p, x, y, z);
    return i >= 0 && p->thing[i].kind == NB_FURN && p->thing[i].type == NK_FURN_CHAIR;
}
static int gal_room_ok(Prefab *p, int room, int z, int x0, int y0, int x1, int y1) {
    // every free cell connected, every item touching a free cell, every door touching a free cell
    static int16_t qx[512], qy[512]; static uint8_t seen[NB_H][NB_W];
    int total = 0, sx = -1, sy = -1;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        seen[y][x] = 0;
        if (gal_pass(p, x, y, z, room)) { total++; if (sx < 0) { sx = x; sy = y; } }
    }
    if (!total) return 0;
    int h = 0, t = 0; qx[t] = sx; qy[t++] = sy; seen[sy][sx] = 1;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    while (h < t) {
        int cx = qx[h], cy = qy[h++];
        for (int d = 0; d < 4; d++) {
            int nx = cx + dx[d], ny = cy + dy[d];
            if (nx < x0 || ny < y0 || nx > x1 || ny > y1 || seen[ny][nx] || !gal_pass(p, nx, ny, z, room)) continue;
            seen[ny][nx] = 1; qx[t] = nx; qy[t++] = ny;
        }
    }
    if (t != total) return 0;
    for (int y = y0 - 1; y <= y1 + 1; y++) for (int x = x0 - 1; x <= x1 + 1; x++) {
        if (!pf_in(p, x, y, z)) continue;
        int isItem = x >= x0 && y >= y0 && x <= x1 && y <= y1 && p->c[z][y][x].room == room && pf_thing_at(p, x, y, z) >= 0 && !gal_pass(p, x, y, z, room);
        int isDoor = p->c[z][y][x].cell == NK_CELL_DOOR;
        if (!isItem && !isDoor) continue;
        int touches = 0;
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx >= x0 && ny >= y0 && nx <= x1 && ny <= y1 && seen[ny][nx]) touches = 1;
        }
        if (isDoor && !touches) {   // a door of another room on the shared wall doesn't count
            int ours = 0;
            for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d];
                if (nx >= x0 && ny >= y0 && nx <= x1 && ny <= y1 && p->c[z][ny][nx].room == room) ours = 1; }
            if (ours) return 0;
        } else if (!touches) return 0;
    }
    return 1;
}
static int gal_place(Prefab *p, NbRng *rng, int room, int z, int x0, int y0, int x1, int y1,
                     int kind, int type, int rule, int nearX, int nearY) {
    static int cx[512], cy[512]; int n = 0;
    static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        if (!gal_free(p, x, y, z, room)) continue;
        int byDoor = 0, byWall = 0;
        for (int d = 0; d < 4; d++) {
            int c = p->c[z][y + dy[d]][x + dx[d]].cell;
            if (c == NK_CELL_DOOR) byDoor = 1;
            if (c == NK_CELL_WALL || c == NK_CELL_WINDOW) byWall = 1;
        }
        if (byDoor) continue;
        if (rule == PL_WALL && !byWall) continue;
        if (rule == PL_OPEN && byWall) continue;
        if (rule == PL_NEXT && abs(x - nearX) + abs(y - nearY) != 1) continue;
        cx[n] = x; cy[n++] = y;
    }
    for (int i = n - 1; i > 0; i--) { int j = nb_rnd(rng, i + 1); int t = cx[i]; cx[i] = cx[j]; cx[j] = t; t = cy[i]; cy[i] = cy[j]; cy[j] = t; }
    for (int i = 0; i < n; i++) {
        int k = pf_thing(p, kind, type, cx[i], cy[i], z);
        if (k < 0) return -1;
        if (gal_room_ok(p, room, z, x0, y0, x1, y1)) return k;
        p->nthing--;
    }
    gal_misfit++; gal_misfit_by[kind][type < NB_TYPES ? type : 0]++;
    return -1;
}

// ---------- walls with doors and windows ----------
static void gal_hwall(Prefab *p, int x0, int x1, int y, int z, int mat) { for (int x = x0; x <= x1; x++) pf_wall(p, x, y, z, mat); }
static void gal_vwall(Prefab *p, int x, int y0, int y1, int z, int mat) { for (int y = y0; y <= y1; y++) pf_wall(p, x, y, z, mat); }
static void gal_rect(Prefab *p, int x0, int y0, int x1, int y1, int z, int mat, int room) {
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) pf_floor(p, x, y, z, mat, room);
}
static void gal_door(Prefab *p, int x, int y, int z) { pf_door(p, x, y, z, 0, 0); }   // an inside door: never locked
static void gal_window(Prefab *p, int x, int y, int z) { pf_set(p, x, y, z, NK_CELL_WINDOW, NK_MAT_GLASS); }
static void gal_windows(Prefab *p, int x0, int x1, int y, int z, int want) {   // centred run of windows
    int w = x1 - x0 + 1; if (want > w) want = w; if (want <= 0) return;
    int s = x0 + (w - want) / 2;
    for (int x = s; x < s + want; x++) gal_window(p, x, y, z);
}

// ---------- one dwelling ----------
// rooms of a band, left to right in the un-mirrored plan
typedef struct { int kind, w, minw, maxw, room, x0, x1, who; } GalSlot;

static void gal_band_layout(GalSlot *s, int n, int width) {
    int used = n - 1; for (int i = 0; i < n; i++) { s[i].w = s[i].minw; used += s[i].w; }
    int extra = width - used;
    for (int pass = 0; extra > 0 && pass < 64; pass++)
        for (int i = 0; i < n && extra > 0; i++)
            if (s[i].w < s[i].maxw || pass > 8) { s[i].w++; extra--; }
}

static void gal_unit(Prefab *p, NbRng *rng, GalUnit *u, int yB, int yF) {
    const int mBrick = NK_MAT_BRICK, mCon = NKP_MAT_CONCRETE;
    int z = u->z, ux0 = u->x0, ux1 = u->x1, W = ux1 - ux0 + 1;
    int uid = ++p->nunit; u->id = uid;
    int bandB0 = yB + 1, bandB1 = yB + 4, wallBH = yB + 5, hallY = yB + 6, wallHF = yB + 7, bandF0 = yB + 8, bandF1 = yB + 10;
    // plan in local coords (0..W-1), mirrored units flip x
#define LX(lx) (u->mirrored ? ux1 - (lx) : ux0 + (lx))
    GalSlot back[4]; int nb = 0;
    back[nb++] = (GalSlot){ RK_BEDROOM, 0, 3, 4, 0, 0, 0, 0 };
    if (u->beds >= 2) back[nb++] = (GalSlot){ RK_BEDROOM, 0, 3, 4, 0, 0, 0, 1 };
    back[nb++] = (GalSlot){ RK_LIVING, 0, 5, 8, 0, 0, 0, 0 };
    GalSlot front[6]; int nf = 0;
    if (u->entryFirst) front[nf++] = (GalSlot){ RK_HALL, 0, 1, 1, 0, 0, 0, 0 };   // door at the edge, by the stair
    front[nf++] = (GalSlot){ RK_KITCHEN, 0, 3, 4, 0, 0, 0, 0 };
    if (!u->entryFirst) front[nf++] = (GalSlot){ RK_HALL, 0, 1, 1, 0, 0, 0, 0 };  // the entry strip
    front[nf++] = (GalSlot){ RK_BATH, 0, 2, 3, 0, 0, 0, 0 };
    front[nf++] = (GalSlot){ RK_WC, 0, 1, 1, 0, 0, 0, 0 };
    if (u->beds >= 3) front[nf++] = (GalSlot){ RK_BEDROOM, 0, 3, 4, 0, 0, 0, 2 };
    gal_band_layout(back, nb, W); gal_band_layout(front, nf, W);

    int hall = pf_room(p, RK_HALL, uid, z);
    // floors everywhere inside, then walls on top
    for (int y = bandB0; y <= bandF1; y++) for (int lx = 0; lx < W; lx++) pf_floor(p, LX(lx), y, z, mCon, 0);
    gal_hwall(p, ux0, ux1, wallBH, z, mBrick);
    gal_hwall(p, ux0, ux1, wallHF, z, mBrick);
    for (int lx = 0; lx < W; lx++) pf_at(p, LX(lx), hallY, z)->room = hall;
    // back band
    int lx = 0;
    for (int i = 0; i < nb; i++) {
        GalSlot *s = &back[i];
        s->room = pf_room(p, s->kind, uid, z); s->x0 = lx; s->x1 = lx + s->w - 1;
        for (int y = bandB0; y <= bandB1; y++) for (int k = s->x0; k <= s->x1; k++) pf_at(p, LX(k), y, z)->room = s->room;
        if (i < nb - 1) gal_vwall(p, LX(s->x1 + 1), bandB0, bandB1, z, mBrick);
        int dx = s->kind == RK_LIVING ? (u->mirrored ? s->x1 : s->x0) + 0 : s->x0 + nb_rnd(rng, s->w);
        if (s->kind == RK_LIVING) dx = s->x0 + 1 + nb_rnd(rng, s->w - 2);
        gal_door(p, LX(dx), wallBH, z);
        lx = s->x1 + 2;
    }
    // front band
    lx = 0; int entryX = 0;
    for (int i = 0; i < nf; i++) {
        GalSlot *s = &front[i];
        s->x0 = lx; s->x1 = lx + s->w - 1;
        if (s->kind == RK_HALL) {
            s->room = hall; entryX = s->x0;
            for (int y = wallHF; y <= bandF1; y++) pf_floor(p, LX(s->x0), y, z, mCon, hall);
        } else {
            s->room = pf_room(p, s->kind, uid, z);
            for (int y = bandF0; y <= bandF1; y++) for (int k = s->x0; k <= s->x1; k++) pf_at(p, LX(k), y, z)->room = s->room;
            gal_door(p, LX(s->x0 + nb_rnd(rng, s->w)), wallHF, z);
        }
        if (i < nf - 1) gal_vwall(p, LX(s->x1 + 1), bandF0, bandF1, z, mBrick);
        lx = s->x1 + 2;
    }
    // facade: front door onto the gallery, windows front and back, balcony behind the living room
    pf_door(p, LX(entryX), yF, z, uid, 0);   // the front door: this household's key
    for (int i = 0; i < nf; i++) {
        GalSlot *s = &front[i];
        int a = LX(s->x0), b = LX(s->x1); if (a > b) { int t = a; a = b; b = t; }
        if (s->kind == RK_KITCHEN) gal_windows(p, a, b, yF, z, 2);
        else if (s->kind == RK_BATH || s->kind == RK_WC) gal_windows(p, a, b, yF, z, 1);
        else if (s->kind == RK_BEDROOM) gal_windows(p, a, b, yF, z, 2);
    }
    for (int i = 0; i < nb; i++) {
        GalSlot *s = &back[i];
        int a = LX(s->x0), b = LX(s->x1); if (a > b) { int t = a; a = b; b = t; }
        if (s->kind == RK_LIVING) {
            int bal = pf_room(p, RK_BALCONY, uid, z);
            for (int y = yB - 2; y <= yB - 1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, z, mCon, bal);
            for (int x = a - 1; x <= b + 1; x++) pf_set(p, x, yB - 3, z, NKP_CELL_RAILING, NK_MAT_IRON);
            for (int y = yB - 2; y <= yB - 1; y++) { pf_set(p, a - 1, y, z, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, b + 1, y, z, NKP_CELL_RAILING, NK_MAT_IRON); }
            gal_windows(p, a, b, yB, z, b - a - 1);
            int bd = u->mirrored ? a + 1 : b - 1;
            gal_door(p, bd, yB, z);
        } else gal_windows(p, a, b, yB, z, 2);
    }
    // ---- the household moves in ----
    int beds[3] = { 0 }, nbeds = 0;
    for (int i = 0; i < nb; i++) if (back[i].kind == RK_BEDROOM) beds[nbeds++] = i;
    int people = u->household == HH_SINGLE ? 1 : u->household == HH_FAMILY ? 2 + u->kids : 2;
    if (uid < 512) p->unitPeople[uid] = people;
    for (int i = 0; i < nb + nf; i++) {
        GalSlot *s = i < nb ? &back[i] : &front[i - nb];
        if (s->kind == RK_HALL) continue;
        int a = LX(s->x0), b = LX(s->x1); if (a > b) { int t = a; a = b; b = t; }
        int y0 = i < nb ? bandB0 : bandF0, y1 = i < nb ? bandB1 : bandF1, r = s->room;
#define PUT(K, T, RULE) gal_place(p, rng, r, z, a, y0, b, y1, K, T, RULE, 0, 0)
        switch (s->kind) {
        case RK_BEDROOM: {
            int master = s->who == 0 && u->household != HH_SINGLE;
            int kid = u->household == HH_FAMILY && s->who >= 1 && s->who <= u->kids;
            PUT(NB_FURN, master ? NKP_FURN_DOUBLE_BED : NK_FURN_PLANK_BED, PL_WALL);
            PUT(NB_FURN, NKP_FURN_WARDROBE, PL_WALL);
            if (kid || u->household == HH_SINGLE) PUT(NB_FURN, NKP_FURN_DESK, PL_WALL);
        } break;
        case RK_LIVING: {
            // the table goes where a chair fits for EVERY resident; try spots, undo the ones that don't
            int seats = people < 4 ? people : 4, mark = p->nthing, miss = gal_misfit, seated = 0;
            for (int attempt = 0; attempt < 16 && seated < seats; attempt++) {
                p->nthing = mark; seated = 0;
                int t = PUT(NB_FURN, NK_FURN_TABLE, attempt < 8 ? PL_OPEN : PL_ANY);
                if (t < 0) continue;
                for (int c = 0; c < seats; c++)
                    seated += gal_place(p, rng, r, z, a, y0, b, y1, NB_FURN, NK_FURN_CHAIR, PL_NEXT, p->thing[t].x, p->thing[t].y) >= 0;
            }
            // the random tries can miss in a tight room: then try every spot in turn (a table where everyone fits, if one exists)
            for (int ty = y0; ty <= y1 && seated < seats; ty++) for (int tx = a; tx <= b && seated < seats; tx++) {
                p->nthing = mark; seated = 0;
                if (!gal_free(p, tx, ty, z, r) || pf_thing(p, NB_FURN, NK_FURN_TABLE, tx, ty, z) < 0) continue;
                if (!gal_room_ok(p, r, z, a, y0, b, y1)) continue;
                int t = p->nthing - 1;
                for (int c = 0; c < seats; c++)
                    seated += gal_place(p, rng, r, z, a, y0, b, y1, NB_FURN, NK_FURN_CHAIR, PL_NEXT, p->thing[t].x, p->thing[t].y) >= 0;
            }
            if (seated == seats) gal_misfit = miss;   // the failed tries were search, not misfits
            else gal_misfit_by[NB_FURN][NK_FURN_CHAIR] = gal_misfit_by[NB_FURN][NK_FURN_CHAIR] > 0 ? gal_misfit_by[NB_FURN][NK_FURN_CHAIR] : 1;
            PUT(NB_FURN, NKP_FURN_SOFA, PL_WALL);
            PUT(NB_FURN, NKP_FURN_TV, PL_WALL);
            if (u->household == HH_ELDERLY) PUT(NB_FURN, NK_FURN_CHAIR, PL_WALL);
        } break;
        case RK_KITCHEN:
            PUT(NB_WS, NK_WS_STOVE, PL_WALL); PUT(NB_WS, NK_WS_COUNTER, PL_WALL);
            PUT(NB_FURN, NK_FURN_TAP, PL_WALL); PUT(NB_FURN, NKP_FURN_FRIDGE, PL_WALL);
            break;
        case RK_BATH: PUT(NB_FURN, NKP_FURN_BATH, PL_WALL); PUT(NB_FURN, NKP_FURN_SINK, PL_WALL); break;
        case RK_WC:   PUT(NB_FURN, NK_FURN_TOILET, PL_ANY); break;
        }
#undef PUT
    }
    (void)nbeds; (void)beds;
#undef LX
}

// ---------- the whole slab ----------
static int gal_unit_width(int beds) { return beds == 1 ? 10 : beds == 2 ? 13 : 14; }

static void gal_mirror_x(Prefab *p) {
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w / 2; x++) {
        NbCell t = p->c[z][y][x]; p->c[z][y][x] = p->c[z][y][p->w - 1 - x]; p->c[z][y][p->w - 1 - x] = t;
    }
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        uint8_t *c = &p->c[z][y][x].cell;
        if (*c == NK_CELL_RAMP_E) *c = NK_CELL_RAMP_W; else if (*c == NK_CELL_RAMP_W) *c = NK_CELL_RAMP_E;
    }
    for (int i = 0; i < p->nthing; i++) p->thing[i].x = p->w - 1 - p->thing[i].x;
    for (int i = 0; i < p->npile; i++) p->pile[i].x = p->w - p->pile[i].x - p->pile[i].w;
    for (int i = 0; i < p->nhours; i++) p->hours[i].x = p->w - 1 - p->hours[i].x;
    for (int i = 0; i < p->nbelt; i++) { NbBelt *b = &p->belt[i]; b->x = p->w - 1 - b->x;
        if (b->dir == NK_BELT_E) b->dir = NK_BELT_W; else if (b->dir == NK_BELT_W) b->dir = NK_BELT_E; }
    for (int i = 0; i < p->nworks; i++) p->works[i].x = p->w - p->works[i].x - NK_WS_TEMPLATE[p->works[i].type].w;   // (the template itself isn't flipped)
    for (int i = 0; i < gal_nunits; i++) { int a = p->w - 1 - gal_units[i].x1; gal_units[i].x1 = p->w - 1 - gal_units[i].x0; gal_units[i].x0 = a; }
    p->entX = p->w - 1 - p->entX;
}

static void gal_build(Prefab *p, const GalLot *L) {
    NbRng rng = { L->seed * 2654435761u + 17 };
    int F = L->floors < 1 ? 1 : L->floors > 13 ? 13 : L->floors;
    int W = L->lotW > NB_W ? NB_W : L->lotW, H = L->lotH > NB_H ? NB_H : L->lotH;
    pf_clear(p, W, H, F + 2);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    const int m = 1, mBrick = NK_MAT_BRICK, mCon = NKP_MAT_CONCRETE;
    int yB = m + 3, yF = yB + 11, x0 = m, x1 = W - 1 - m;
    int hallY = yB + 6;
    if (yF + 4 > H || x1 - x0 < 6 + 11) return;   // lot too small: empty prefab (the cart says so)
    // VARIATION: a second (escape) stair at the far end of a long block, the gallery 2 or 3 m deep
    nb_gen_reset();
    int two = x1 - x0 >= 50 && nb_pick(&rng, 2), gw = 2 + (yF + 5 <= H ? nb_pick(&rng, 2) : 0), plint = x1 - x0 >= 50 && nb_pick(&rng, 2);
    int xe = two ? x1 - 4 : x1;   // the far party wall: the second stair's, or the end wall

    // ---- shell on every level: end walls, back/front walls, party walls come with the units ----
    for (int z = 0; z <= F; z++) {
        gal_hwall(p, x0, x1, yB, z, mBrick); gal_hwall(p, x0, x1, yF, z, mBrick);
        gal_vwall(p, x0, yB, yF, z, mBrick); gal_vwall(p, x1, yB, yF, z, mBrick);
        gal_vwall(p, x0 + 5, yB, yF, z, mCon);
    }
    // ---- core: lobby, switchback stair (ramps), lift shaft, door to gallery/street ----
    int a = x0 + 1, b = x0 + 2, s0 = yB + 1, s1 = yB + 2, s2 = yB + 3;
    for (int z = 0; z <= F; z++) {
        int lobby = pf_room(p, RK_LOBBY, 0, z);
        gal_rect(p, x0 + 1, yB + 1, x0 + 4, yF - 1, z, mCon, lobby);
        pf_set(p, x0 + 4, s0, z, NK_CELL_ELEVATOR, NK_MAT_IRON);
        if (z >= 1) {   // the well above last storey's ramp stays open
            int col = (z - 1) % 2 == 0 ? a : b;
            NbCell *c = pf_at(p, col, s1, z); c->flags = 0; c->room = 0;
        }
        if (z < F) {
            int col = z % 2 == 0 ? a : b;
            pf_set(p, col, s1, z, z % 2 == 0 ? NK_CELL_RAMP_N : NK_CELL_RAMP_S, mCon);
        }
        pf_door(p, x0 + 2, yF, z, z == 0 ? NB_BLDKEY : 0, 0);   // street door: building key; gallery doors open
        (void)s2;
        if (two) {   // the second stair: a 3 m core at the far end, stairs only (the same switchback, mirrored)
            gal_vwall(p, xe, yB, yF, z, mCon);
            int st = pf_room(p, RK_STAIR, 0, z);
            gal_rect(p, x1 - 3, yB + 1, x1 - 1, yF - 1, z, mCon, st);
            int a2 = x1 - 1, b2 = x1 - 2;
            if (z >= 1) { int col = (z - 1) % 2 == 0 ? a2 : b2; NbCell *c = pf_at(p, col, s1, z); c->flags = 0; c->room = 0; }
            if (z < F) { int col = z % 2 == 0 ? a2 : b2; pf_set(p, col, s1, z, z % 2 == 0 ? NK_CELL_RAMP_N : NK_CELL_RAMP_S, mCon); }
            pf_door(p, x1 - 2, yF, z, z == 0 ? NB_BLDKEY : 0, 0);
        }
    }
    p->entX = x0 + 2; p->entY = yF + 1;
    pf_thing(p, NB_FURN, NKP_FURN_MAILBOX, x0 + 1, yF - 1, 0);

    // ---- plinth (z 0): storage boxes both sides of a corridor, a bike shed, a back door ----
    int px0 = x0 + 6, px1 = xe - 1, pxEnd = px1;
    if (plint) px1 = px0 + ((px1 - px0 + 1) * 2 / 5 > 14 ? (px1 - px0 + 1) * 2 / 5 : 14) - 1;   // the boxes keep the first part
    int corr = pf_room(p, RK_HALL, 0, 0);
    gal_hwall(p, px0, px1, yB + 5, 0, mBrick); gal_hwall(p, px0, px1, yB + 7, 0, mBrick);
    gal_rect(p, px0, hallY, px1, hallY, 0, mCon, corr);
    gal_door(p, x0 + 5, hallY, 0);              // lobby -> corridor
    if (plint) ;                                   // the shops take the far end: the corridor stops at them
    else if (two) gal_door(p, xe, hallY, 0);      // corridor -> the second stair (and out by its street door)
    else pf_door(p, x1, hallY, 0, NB_BLDKEY, 0);     // corridor -> outside at the far end
    int boxes = 0, nbox = 0; static int boxRoom[256], boxDoorX[256], boxDoorY[256];
    for (int band = 0; band < 2; band++) {
        int y0 = band ? yB + 8 : yB + 1, y1 = band ? yB + 10 : yB + 4, wy = band ? yB + 7 : yB + 5;
        int x = px0, shed = band == 1;   // the street-side band ends in the bike shed
        int shedW = shed ? 6 : 0;
        while (x + 1 <= px1 - shedW - (shed ? 1 : 0)) {
            int r = pf_room(p, RK_STORAGE, 0, 0);
            if (nbox < 256) { boxRoom[nbox] = r; boxDoorX[nbox] = -1; }
            gal_rect(p, x, y0, x + 1, y1, 0, mCon, r);
            { int dx = x + nb_rnd(&rng, 2); gal_door(p, dx, wy, 0); if (nbox < 256) { boxDoorX[nbox] = dx; boxDoorY[nbox] = wy; nbox++; } }
            int py = band ? y0 + 1 : y1 - 1;
            if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ x, py, 0, 2, 2 };
            boxes++;
            if (x + 2 <= px1) gal_vwall(p, x + 2, y0, y1, 0, mBrick);
            x += 3;
        }
        if (shed && x <= px1) {
            int r = pf_room(p, RK_BIKES, 0, 0);
            gal_rect(p, x, y0, px1, y1, 0, mCon, r);
            gal_door(p, x + (px1 - x) / 2, wy, 0);
            pf_door(p, x + (px1 - x) / 2, yF, 0, NB_BLDKEY, 0);   // bikes go straight out to the street
            for (int bx = x; bx <= px1; bx += 2) pf_thing(p, NB_FURN, NKP_FURN_BIKE_RACK, bx, y0, 0);
        } else if (x <= px1) {                           // leftover sliver: fold into the corridor's last box
            for (int y = y0; y <= y1; y++) for (int k = x - 1; k <= px1; k++) pf_wall(p, k, y, 0, mBrick);
        }
    }

    // ---- the shop plinth (a 'winkelplint'): shops along the street under the flats ----
    int nshop = 0;
    if (plint) {
        static const int KINDS[] = { SHOP_GROCER, SHOP_GREENGROCER, SHOP_DRUGSTORE, SHOP_BOOKS, SHOP_SHOES };
        gal_vwall(p, px1 + 1, yB + 1, yF - 1, 0, mBrick);
        int a0 = px1 + 2, len = pxEnd - a0 + 1, n = (len + 1) / 9; if (n < 1) n = 1;
        int inside = len - (n - 1), base = inside / n, extra = inside % n, sx = a0;
        for (int i = 0; i < n; i++) {
            int a = sx, b = sx + base + (i < extra) - 1; sx = b + 2;
            if (i < n - 1) gal_vwall(p, b + 1, yB + 1, yF - 1, 0, mBrick);
            int kind = KINDS[nb_rnd(&rng, 5)], su = ++p->nunit; nshop++;
            p->unitPeople[su] = 0; p->unitShop[su] = kind + 1; p->unitGroup[su] = 1;   // the shopkeepers don't hold the flats' key
            int stock = pf_room(p, RK_STOCK, su, 0), shop = pf_room(p, RK_SHOP, su, 0); p->room[shop].pub = 1;
            for (int y = yB + 1; y <= yB + 3; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, mCon, stock);
            gal_hwall(p, a, b, yB + 4, 0, mBrick);
            for (int y = yB + 5; y <= yF - 1; y++) for (int x = a; x <= b; x++) pf_floor(p, x, y, 0, mCon, shop);
            pf_door(p, a + 1, yB + 4, 0, su, 0);                                       // stockroom <-> shop: staff
            pf_door(p, b - 1, yB, 0, su, 0);                                           // the back door: deliveries
            for (int x = a; x <= b; x++) gal_window(p, x, yF, 0);
            int dx = (a + b) / 2; pf_door(p, dx, yF, 0, su, 1); if (p->nhours < 64) p->hours[p->nhours++] = (NbHours){ dx, yF, 0, 9, 18 };
            int goods = kind == SHOP_GREENGROCER ? NKP_FURN_CRATE : NKP_FURN_SHELF;
            for (int y = yB + 6; y <= yB + 8; y++) { pf_thing(p, NB_FURN, goods, a, y, 0); pf_thing(p, NB_FURN, goods, b, y, 0); }
            pf_thing(p, NB_WS, NK_WS_COUNTER, b - 1, yB + 6, 0); pf_thing(p, NB_FURN, NKP_FURN_TILL, b - 1, yB + 7, 0);
            // the back: a wc and a sink, a table for the staff, the stock on pallets
            pf_thing(p, NB_FURN, NK_FURN_TOILET, a, yB + 1, 0); pf_thing(p, NB_FURN, NKP_FURN_SINK, a, yB + 2, 0);
            pf_thing(p, NB_FURN, NK_FURN_TABLE, b, yB + 3, 0); pf_thing(p, NB_FURN, NK_FURN_CHAIR, b - 1, yB + 3, 0);
            if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ a + 2, yB + 1, 0, b - a - 3 > 1 ? b - a - 3 : 1, 2 };
        }
    }

    // ---- dwelling floors: choose the unit row once (walls stack), households per flat ----
    int ux = x0 + 6, L0 = xe - 1 - ux + 1;   // interior run between the core's party wall and the far wall
    int widths[32], bedsOf[32], n = 0, used = -1;
    int wSmall = L->mix == 0 ? 6 : L->mix == 1 ? 3 : 1, wMid = 3, wBig = L->mix == 2 ? 6 : L->mix == 1 ? 2 : 1;
    while (n < 32) {
        int left = L0 - used - 1;   // room for another unit after a party wall
        if (left < 10) break;
        int pick = nb_rnd(&rng, wSmall + wMid + wBig);
        int beds = pick < wSmall ? 1 : pick < wSmall + wMid ? 2 : 3;
        if (gal_unit_width(beds) > left) beds = 1;
        widths[n] = gal_unit_width(beds); bedsOf[n] = beds; used += widths[n] + 1; n++;
    }
    for (int extra = L0 - used, i = 0; extra > 0 && n > 0; extra--, i = (i + 1) % n) widths[i]++;
    for (int z = 1; z <= F; z++) {
        int x = ux;
        for (int i = 0; i < n; i++) {
            GalUnit *u = &gal_units[gal_nunits++];
            u->z = z; u->x0 = x; u->x1 = x + widths[i] - 1; u->beds = bedsOf[i]; u->mirrored = i & 1; u->entryFirst = 0;
            int r = nb_rnd(&rng, 10);
            u->household = u->beds == 1 ? (r < 5 ? HH_SINGLE : r < 8 ? HH_ELDERLY : HH_COUPLE)
                         : u->beds == 2 ? (r < 5 ? HH_COUPLE : r < 7 ? HH_ELDERLY : HH_FAMILY) : HH_FAMILY;
            u->kids = u->household == HH_FAMILY ? (u->beds == 3 ? 2 : 1) : 0;
            gal_unit(p, &rng, u, yB, yF);
            x = u->x1 + 1;
            if (i < n - 1) gal_vwall(p, x, yB, yF, z, mCon);
            x++;
        }
        // the gallery: open-air access deck with a railing along the street side
        int g = pf_room(p, RK_GALLERY, 0, z);
        gal_rect(p, x0 + 1, yF + 1, x1 - 1, yF + gw, z, mCon, g);
        for (int k = x0; k <= x1; k++) pf_set(p, k, yF + gw + 1, z, NKP_CELL_RAILING, NK_MAT_IRON);
        for (int y = yF + 1; y <= yF + gw; y++) { pf_set(p, x0, y, z, NKP_CELL_RAILING, NK_MAT_IRON); pf_set(p, x1, y, z, NKP_CELL_RAILING, NK_MAT_IRON); }
    }
    p->ndwell = p->nunit - nshop;
    { int nb[4] = { 0 }; for (int i = 0; i < n; i++) nb[bedsOf[i]]++;
      NB_GEN("%d flats a floor (%d one-bed, %d two-bed, %d three-bed), %s, gallery %d m", n, nb[1], nb[2], nb[3],
             two ? "a second stair at the far end" : "one stair", gw);
      if (nshop) NB_GEN(", %d shops in the plinth", nshop); }
    // every flat gets a storage box (in order), locked with its key; spares take the building key. The
    // plinth's shops (units before the flats) get none: their stock is in their own back room
    int flatIds[512], nflat = 0; for (int k = 1; k <= p->nunit && nflat < 512; k++) if (!p->unitShop[k]) flatIds[nflat++] = k;
    for (int i = 0; i < nbox; i++) {
        int owner = i < nflat ? flatIds[i] : 0;
        p->room[boxRoom[i]].unit = owner;
        if (boxDoorX[i] >= 0) pf_at(p, boxDoorX[i], boxDoorY[i], 0)->lock = owner ? owner : NB_BLDKEY;
    }
    // ---- roof: a flat slab over everything, reached by a ladder (roof hatch) in the core ----
    int roof = pf_room(p, RK_ROOF, 0, F + 1);
    gal_rect(p, x0, yB, x1, yF, F + 1, mCon, roof);
    pf_set(p, x0 + 3, s0, F, NK_CELL_LADDER_UP, NK_MAT_IRON);
    pf_set(p, x0 + 3, s0, F + 1, NK_CELL_LADDER_DOWN, NK_MAT_IRON);
    { NbCell *c = pf_at(p, x0 + 4, s0, F + 1); c->cell = NK_CELL_WALL; c->wallMat = mCon; c->room = 0; }  // lift motor room
    (void)boxes;
    if (L->towerRight) gal_mirror_x(p);
    pf_finish(p);
}
#endif
