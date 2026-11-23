// nkbuild/factory.h — a small 1999 FACTORY: navkit's own workshops in a line, joined by conveyor belts.
// NOT shelf (nk-build bench only). Reuses galerij.h / row.h placement helpers.
//
// One storey. Back to front (low y to high y): the YARD (lorries) | back wall with a goods-in and a
// goods-out loading door | the WORK HALL | wall | the office annex: a corridor, then the entrance,
// office, canteen, wc and changing room | front wall on the street.
//
// The line runs left to right through the hall, in navkit's own terms:
//   raw store (a stockpile filtered to the raw item, filled by deliveries)
//   -> belt -> hopper (a small stockpile LINKED to the next workshop: its crafter takes from it)
//   -> workshop (a real navkit template with a bill = a recipe index) -> its OUTPUT tile
//   -> belt starting ON the output tile -> the next hopper ... -> the finished-goods store.
// A recipe that burns fuel (the kiln) gets a charcoal pile within reach of its F tile.
// Products (chains of navkit recipes, mirrored in nav.h NK_RECIPES):
//   furniture: logs -> SAWMILL (Saw Planks) -> CARPENTER (Craft Chair, or Plank Bed) -> chairs/beds
//   bricks:    clay -> KILN (Fire Bricks; fuel) -> bricks
//   clothing:  dried grass -> ROPE MAKER (Twist Grass) -> ROPE MAKER (Braid Cordage) -> LOOM (Weave
//              from Cordage) -> TAILOR (Sew Grass Tunic) -> tunics
// Belts are routed by BFS through the free hall floor with navkit's line rules built in: a line from
// a store starts straight out of it, a line from a workshop starts on its output tile with no
// stockpile behind it (it would pull that pile empty), and every line ends facing into its pile.
#ifndef NKBUILD_FACTORY_H
#define NKBUILD_FACTORY_H
#include "row.h"

enum { PROD_FURNITURE, PROD_BRICKS, PROD_CLOTHING, PROD_COUNT };
static const char *prod_name(int k) { static const char *n[] = { "furniture", "bricks", "clothing" }; return n[k]; }
typedef struct { int lotW, lotH, product; uint32_t seed; } FactoryLot;
static int fac_steps, fac_routeFail;

typedef struct { int ws, recipe; } FacStep;
static int fac_chain(int product, uint32_t seed, FacStep *out) {
    switch (product) {
    case PROD_FURNITURE: out[0] = (FacStep){ NK_WS_SAWMILL, 0 }; out[1] = (FacStep){ NK_WS_CARPENTER, (int)(seed & 1) }; return 2;
    case PROD_BRICKS:    out[0] = (FacStep){ NK_WS_KILN, 0 }; return 1;
    default:             out[0] = (FacStep){ NK_WS_ROPE_MAKER, 1 }; out[1] = (FacStep){ NK_WS_ROPE_MAKER, 2 };
                         out[2] = (FacStep){ NK_WS_LOOM, 1 }; out[3] = (FacStep){ NK_WS_TAILOR, 0 }; return 4;
    }
}

static uint8_t fac_clear[NB_H][NB_W];   // cells a belt must not take (work/fuel approaches)
static int fac_free(const Prefab *p, int x, int y, int x0, int y0, int x1, int y1) {
    if (x < x0 || y < y0 || x > x1 || y > y1) return 0;
    const NbCell *c = &p->c[0][y][x];
    return c->cell == NK_CELL_AIR && !(c->flags & NB_BLOCKED) && !fac_clear[y][x] &&
           pf_pile_at(p, x, y, 0) < 0 && pf_works_at(p, x, y, 0, 0) < 0 && pf_belt_at(p, x, y, 0) < 0;
}
static int fac_dir(int dx, int dy) { return dy < 0 ? NK_BELT_N : dx > 0 ? NK_BELT_E : dy > 0 ? NK_BELT_S : NK_BELT_W; }

// route one belt line inside the hall rect: from a store (srcPile) or a workshop's O tile (sx,sy),
// to face into pile dst. Returns belts placed (0 = no route).
static int fac_route(Prefab *p, int srcPile, int sx, int sy, int dst, int x0, int y0, int x1, int y1) {
    static int16_t prevX[NB_H][NB_W], prevY[NB_H][NB_W]; static int16_t qx[NB_W * NB_H], qy[NB_W * NB_H];
    static const int dx[] = { 0, 1, 0, -1 }, dy[] = { -1, 0, 1, 0 };
    for (int y = 0; y < NB_H; y++) for (int x = 0; x < NB_W; x++) prevX[y][x] = -2;
    int h = 0, t = 0;
    if (srcPile >= 0) {   // start straight out of the store: s0 next to it, the line going on away from it
        const NbPile *S = &p->pile[srcPile];
        for (int y = S->y - 1; y <= S->y + S->h; y++) for (int x = S->x - 1; x <= S->x + S->w; x++) {
            if (pf_pile_at(p, x, y, 0) == srcPile || !fac_free(p, x, y, x0, y0, x1, y1)) continue;
            for (int d = 0; d < 4; d++) {
                if (pf_pile_at(p, x - dx[d], y - dy[d], 0) != srcPile) continue;   // the store is right behind
                int nx = x + dx[d], ny = y + dy[d];
                if (!fac_free(p, nx, ny, x0, y0, x1, y1) || prevX[ny][nx] != -2) continue;
                if (prevX[y][x] == -2) prevX[y][x] = -1;                              // s0: the line's first belt
                prevX[ny][nx] = x; prevY[ny][nx] = y; qx[t] = nx; qy[t++] = ny;
            }
        }
    } else {              // start ON the output tile, first step anywhere with no stockpile behind the tile
        prevX[sy][sx] = -1;
        for (int d = 0; d < 4; d++) {
            if (pf_pile_at(p, sx - dx[d], sy - dy[d], 0) >= 0) continue;
            int nx = sx + dx[d], ny = sy + dy[d];
            if (!fac_free(p, nx, ny, x0, y0, x1, y1)) continue;
            prevX[ny][nx] = sx; prevY[ny][nx] = sy; qx[t] = nx; qy[t++] = ny;
        }
    }
    int gx = -1, gy = -1, gd = 0;
    while (h < t && gx < 0) {
        int x = qx[h], y = qy[h++];
        for (int d = 0; d < 4; d++) if (pf_pile_at(p, x + dx[d], y + dy[d], 0) == dst) { gx = x; gy = y; gd = d; break; }
        if (gx >= 0) break;
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (!fac_free(p, nx, ny, x0, y0, x1, y1) || prevX[ny][nx] != -2) continue;
            prevX[ny][nx] = x; prevY[ny][nx] = y; qx[t] = nx; qy[t++] = ny;
        }
    }
    if (gx < 0) return 0;
    // walk back, laying belts that point to the next cell; the last one faces into the pile
    int n = 0, x = gx, y = gy, dir = fac_dir(dx[gd], dy[gd]);
    while (1) {
        if (p->nbelt >= 1024) return n;
        p->belt[p->nbelt++] = (NbBelt){ x, y, 0, dir };
        n++;
        int px = prevX[y][x], py = prevY[y][x];
        if (px < 0) break;
        dir = fac_dir(x - px, y - py);
        x = px; y = py;
    }
    return n;
}

static void factory_build(Prefab *p, const FactoryLot *L) {
    NbRng rng = { L->seed * 40503u + 31 }; NbRng *rg = &rng;
    FacStep steps[4]; int ns = fac_chain(L->product, L->seed, steps);
    int minW = 18; for (int i = 0; i < ns; i++) minW += NK_WS_TEMPLATE[steps[i].ws].w + 7;
    int W = L->lotW < minW ? minW : L->lotW > NB_W ? NB_W : L->lotW;
    int H = L->lotH < 30 ? 30 : L->lotH > NB_H ? NB_H : L->lotH;
    pf_clear(p, W, H, 2);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    memset(fac_clear, 0, sizeof fac_clear);
    fac_steps = ns; fac_routeFail = 0;
    const int z = 0, mBrick = NK_MAT_BRICK, mCon = NKP_MAT_CONCRETE, m = 1;
    int x0 = m, x1 = W - 1 - m, xa = x0 + 1, xb = x1 - 1;
    int yB = 4, yF = H - 4, yO = yF - 6, ha = yB + 1, hb = yO - 1;   // hall rows ha..hb
    int u = ++p->nunit; p->unitPeople[u] = 0; p->unitShop[u] = SHOP_FACTORY + 1;
    // VARIATION: the line's row in the hall, the gap between workshops (if the lot allows), the order of
    // the office annex's rooms (the entrance stays first). No mirror: navkit's workshop templates have one
    // orientation, so a mirrored line would put the belts on the wrong tiles.
    nb_gen_reset();
    int slack = W - minW, gapX = nb_pick(rg, (slack / ns < 3 ? slack / ns : 3) + 1), lineOff = nb_vary ? nb_rnd(rg, 3) - 1 : 0;
    int ord[4] = { 1, 2, 3, 4 }; for (int i = 3; i > 0; i--) { int j = nb_pick(rg, i + 1), t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
    // shell
    gal_hwall(p, x0, x1, yB, z, mBrick); gal_hwall(p, x0, x1, yF, z, mBrick);
    gal_vwall(p, x0, yB, yF, z, mBrick); gal_vwall(p, x1, yB, yF, z, mBrick);
    int hall = pf_room(p, RK_WORKHALL, u, z);
    for (int y = ha; y <= hb; y++) for (int x = xa; x <= xb; x++) pf_floor(p, x, y, z, mCon, hall);
    gal_hwall(p, xa, xb, yO, z, mBrick);
    for (int x = xa; x <= xb; x += 3) if (x < xa + 3 || x > xb - 3) continue; else if ((x / 3) % 3 == 0) gal_window(p, x, yB, z);   // high windows in the back wall
    // ---- the line ----
    int mid = (ha + hb) / 2 + lineOff * 2; if (mid < ha + 5) mid = ha + 5; if (mid > hb - 2) mid = hb - 2;
    const NkRecipe *R0 = nk_recipe(steps[0].ws, steps[0].recipe), *RN = nk_recipe(steps[ns - 1].ws, steps[ns - 1].recipe);
    int inPile = p->npile; p->pile[p->npile++] = (NbPile){ xa + 1, mid - 2, z, 3, 4, 1, { R0->in } };
    int outPile = p->npile; p->pile[p->npile++] = (NbPile){ xb - 3, mid - 2, z, 3, 4, 1, { RN->out } };
    int sx = xa + 7;
    int prevPile = inPile, prevWorks = -1;
    for (int i = 0; i < ns; i++) {
        const NkWsTemplate *T = &NK_WS_TEMPLATE[steps[i].ws];
        const NkRecipe *R = nk_recipe(steps[i].ws, steps[i].recipe);
        int hop = p->npile; p->pile[p->npile++] = (NbPile){ sx, mid + 1, z, 2, 2, 1, { R->in } };
        int wx = sx + 3, wy = mid - 1;
        int wk = p->nworks++;
        p->works[wk] = (NbWorks){ steps[i].ws, wx, wy, z, steps[i].recipe, hop };
        // keep the worker's and the fuel's approach clear of belts
        for (int ty = 0; ty < T->h; ty++) for (int tx = 0; tx < T->w; tx++) {
            char c = nk_ws_tile(steps[i].ws, tx, ty);
            if (c == 'F') { fac_clear[wy + ty - 1][wx + tx] = 1;   // fuel comes from above
                int fp = p->npile; p->pile[p->npile++] = (NbPile){ wx + tx - 1, wy + ty - 4, z, 3, 2, 1, { NK_ITEM_CHARCOAL } };
                (void)fp; for (int k = -1; k <= 1; k++) fac_clear[wy + ty - 2][wx + tx + k] = 1; }
        }
        pf_finish(p);
        // the belt into this hopper: from the store, or from the last workshop's output tile
        int ok;
        if (prevWorks < 0) ok = fac_route(p, prevPile, 0, 0, hop, xa, ha, xb, hb);
        else {
            const NbWorks *PW = &p->works[prevWorks]; const NkWsTemplate *PT = &NK_WS_TEMPLATE[PW->type];
            int ox = -1, oy = -1;
            for (int ty = 0; ty < PT->h; ty++) for (int tx = 0; tx < PT->w; tx++) if (nk_ws_tile(PW->type, tx, ty) == 'O') { ox = PW->x + tx; oy = PW->y + ty; }
            ok = fac_route(p, -1, ox, oy, hop, xa, ha, xb, hb);
        }
        if (!ok) fac_routeFail++;
        prevPile = hop; prevWorks = wk;
        sx = wx + T->w + 4 + gapX;
    }
    pf_finish(p);
    {   // the last workshop's output to the finished-goods store
        const NbWorks *PW = &p->works[prevWorks]; const NkWsTemplate *PT = &NK_WS_TEMPLATE[PW->type];
        int ox = -1, oy = -1;
        for (int ty = 0; ty < PT->h; ty++) for (int tx = 0; tx < PT->w; tx++) if (nk_ws_tile(PW->type, tx, ty) == 'O') { ox = PW->x + tx; oy = PW->y + ty; }
        if (!fac_route(p, -1, ox, oy, outPile, xa, ha, xb, hb)) fac_routeFail++;
    }
    // loading doors (double) at the back, over the raw and the finished store; the yard behind is open ground
    pf_door(p, xa + 2, yB, z, u, 0); pf_door(p, xa + 3, yB, z, u, 0);
    pf_door(p, xb - 3, yB, z, u, 0); pf_door(p, xb - 2, yB, z, u, 0);

    // ---- the office annex: corridor (yO+1), wall (yO+2), rooms (yO+3 .. yF-1) ----
    int corr = pf_room(p, RK_HALL, u, z);
    for (int x = xa; x <= xb; x++) pf_floor(p, x, yO + 1, z, mCon, corr);
    gal_hwall(p, xa, xb, yO + 2, z, mBrick);
    pf_door(p, xa + 4, yO, z, 0, 0); pf_door(p, (xa + xb) / 2, yO, z, 0, 0);    // into the hall
    struct { int kind, w; } rooms0[] = { { RK_HALL, 4 }, { RK_OFFICE, 5 }, { RK_STAFF, 8 }, { RK_WC, 3 }, { RK_CHANGING, 4 } }, rooms[5];
    rooms[0] = rooms0[0]; for (int i = 0; i < 4; i++) rooms[i + 1] = rooms0[ord[i]];
    NB_GEN("the line %s, workshops %d m apart, annex: %s, %s, %s, %s", lineOff < 0 ? "near the back" : lineOff > 0 ? "near the front" : "mid-hall", 4 + gapX,
           rk_name(rooms[1].kind), rk_name(rooms[2].kind), rk_name(rooms[3].kind), rk_name(rooms[4].kind));
    int rx = xa, rid[5], ra[5], rb[5];
    for (int i = 0; i < 5; i++) {
        int w = rooms[i].w; if (i == 4) w = xb - rx + 1;
        rid[i] = i == 0 ? corr : pf_room(p, rooms[i].kind, u, z); ra[i] = rx; rb[i] = rx + w - 1;
        for (int y = yO + 3; y < yF; y++) for (int x = ra[i]; x <= rb[i]; x++) pf_floor(p, x, y, z, mCon, rid[i]);
        if (i == 0) for (int x = ra[i]; x <= rb[i]; x++) pf_floor(p, x, yO + 2, z, mCon, corr);   // the entrance opens to the corridor
        else gal_door(p, ra[i] + nb_rnd(rg, w), yO + 2, z);
        if (i < 4) gal_vwall(p, rb[i] + 1, yO + 2, yF - 1, z, mBrick);
        rx = rb[i] + 2;
    }
    pf_door(p, xa + 1, yF, z, u, 0);                                                 // the front door (staff key)
    // furnish by kind (the seed may have shuffled them): office, canteen, wc, lockers
    for (int i = 1; i < 5; i++) {
        int r = rid[i], a = ra[i], b = rb[i], y0 = yO + 3, y1 = yF - 1;
        switch (rooms[i].kind) {
        case RK_OFFICE: gal_windows(p, a, b, yF, z, 2);
            gal_place(p, rg, r, z, a, y0, b, y1, NB_FURN, NKP_FURN_DESK, PL_WALL, 0, 0);
            gal_place(p, rg, r, z, a, y0, b, y1, NB_FURN, NK_FURN_CHAIR, PL_ANY, 0, 0); break;
        case RK_STAFF: gal_windows(p, a, b, yF, z, 3);
            row_table(p, rg, r, z, a, y0, b, y1, 4);
            gal_place(p, rg, r, z, a, y0, b, y1, NB_WS, NK_WS_COUNTER, PL_WALL, 0, 0);
            gal_place(p, rg, r, z, a, y0, b, y1, NB_FURN, NK_FURN_TAP, PL_WALL, 0, 0);
            gal_place(p, rg, r, z, a, y0, b, y1, NB_FURN, NKP_FURN_FRIDGE, PL_WALL, 0, 0); break;
        case RK_WC:
            gal_place(p, rg, r, z, a, y0, b, y1, NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);
            gal_place(p, rg, r, z, a, y0, b, y1, NB_FURN, NKP_FURN_SINK, PL_WALL, 0, 0); break;
        default: for (int k = 0; k < 3; k++) gal_place(p, rg, r, z, a, y0, b, y1, NB_FURN, NKP_FURN_LOCKER, PL_WALL, 0, 0);
        }
    }
    // roof
    for (int y = yB; y <= yF; y++) for (int x = x0; x <= x1; x++) { NbCell *c = pf_at(p, x, y, 1); c->flags |= NB_FLOOR; c->floorMat = mCon; }
    p->entX = xa + 1; p->entY = yF + 1;
    pf_finish(p);
}
#endif
