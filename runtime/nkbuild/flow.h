// nkbuild/flow.h — would the goods actually flow? A production check with navkit's own belt rules.
// NOT shelf (nk-build bench only). Reads ONLY the prefab's data (belts, stockpile filters, workshops
// with their bill and linked hopper), never the generator's intentions.
//
// navkit's rules (src/entities/belts.h, the belt-workshop scenario):
//   - a belt line = belts chained by direction; a belt nothing feeds is a line START
//   - the start takes a whole stack from the stockpile BEHIND it (any item), and takes what is lying on
//     its own cell (a belt starting on a workshop's OUTPUT tile carries the output away)
//   - past the END, the stockpile ahead takes the load if its filter allows the item; else it waits:
//     the line JAMS. No stockpile ahead: dropped on the floor
//   - a workshop's crafter takes inputs from its linked hopper (LinkStockpileToWorkshop) and runs its bill
//     when the hopper holds the recipe's input (and fuel reaches its F tile if the recipe burns fuel)
//
// Simulated to a fixed point from the SUPPLY piles (filled by deliveries: a line source nothing feeds).
// BUGs: a workshop that never gets its input, a jammed line, a belt that pulls a hopper empty, a line
// that dumps on the floor, an output nothing carries, no finished goods reaching a store; plus who can
// get where: work tiles / fuel tiles / hoppers for the staff, supply and finished stores from the yard.
#ifndef NKBUILD_FLOW_H
#define NKBUILD_FLOW_H
#include "access.h"

#define NB_MAXLINE 128
typedef struct { int start, end, n, srcPile, srcWorks, sinkPile; } NbLine;
static NbLine nb_lines[NB_MAXLINE]; static int nb_nline;
static uint8_t nb_pile_has[NB_MAXPILE][NK_ITEM_TYPE_COUNT];
static uint8_t nb_works_fed[64], nb_works_runs[64], nb_works_carried[64];

enum { FC_FED, FC_CARRY, FC_FINISH, FC_WORK, FC_FUEL, FC_GOODSIN, FC_GOODSOUT, FC_COUNT };
static const char *fc_name(int c) { static const char *n[] = { "fed", "carried", "finished", "workers", "fuel", "goods in", "goods out" }; return n[c]; }
typedef struct { int works, lines, belts, can[FC_COUNT], need[FC_COUNT], jams, steals, floor; int finalItem, finalCount; } NbFlowScore;

static void nb_belt_next_cell(const NbBelt *b, int *x, int *y, int *z) {
    *x = b->x + (b->dir == NK_BELT_E) - (b->dir == NK_BELT_W);
    *y = b->y + (b->dir == NK_BELT_S) - (b->dir == NK_BELT_N);
    *z = b->z + (b->dir == NK_BELT_UP) - (b->dir == NK_BELT_DOWN);
}

static NbFlowScore nb_flow(const Prefab *p) {
    NbFlowScore s = { 0 };
    char m[96];
    int billed = 0; for (int w = 0; w < p->nworks; w++) billed += p->works[w].recipe >= 0;
    if (!billed && !p->nbelt) return s;   // a hearth with no bill is a kitchen fire, not a production line
    s.works = p->nworks; s.belts = p->nbelt;
    // ---- the lines ----
    static int next[1024]; static uint8_t fed[1024];
    memset(fed, 0, sizeof fed);
    for (int i = 0; i < p->nbelt; i++) {
        int x, y, z; nb_belt_next_cell(&p->belt[i], &x, &y, &z);
        next[i] = pf_belt_at(p, x, y, z);
        if (next[i] >= 0) fed[next[i]] = 1;
    }
    nb_nline = 0;
    for (int i = 0; i < p->nbelt && nb_nline < NB_MAXLINE; i++) {
        if (fed[i]) continue;
        NbLine *L = &nb_lines[nb_nline++];
        L->start = i; L->n = 1;
        int b = i; while (next[b] >= 0 && L->n < 1024) { b = next[b]; L->n++; }
        L->end = b;
        const NbBelt *S = &p->belt[i], *E = &p->belt[b];
        int bx = S->x - ((S->dir == NK_BELT_E) - (S->dir == NK_BELT_W)), by = S->y - ((S->dir == NK_BELT_S) - (S->dir == NK_BELT_N));
        L->srcPile = pf_pile_at(p, bx, by, S->z);
        char tile = 0; int w = pf_works_at(p, S->x, S->y, S->z, &tile);
        L->srcWorks = (w >= 0 && tile == 'O') ? w : -1;
        int ex, ey, ez; nb_belt_next_cell(E, &ex, &ey, &ez);
        L->sinkPile = pf_pile_at(p, ex, ey, ez);
    }
    s.lines = nb_nline;
    memset(nb_works_carried, 0, sizeof nb_works_carried);
    for (int l = 0; l < nb_nline; l++) if (nb_lines[l].srcWorks >= 0) nb_works_carried[nb_lines[l].srcWorks] = 1;
    // ---- supply piles: a line takes from them and nothing brings goods to them by belt: deliveries do ----
    memset(nb_pile_has, 0, sizeof nb_pile_has);
    static uint8_t sunk[NB_MAXPILE], sourced[NB_MAXPILE], hopper[NB_MAXPILE];
    memset(sunk, 0, sizeof sunk); memset(sourced, 0, sizeof sourced); memset(hopper, 0, sizeof hopper);
    for (int l = 0; l < nb_nline; l++) { if (nb_lines[l].sinkPile >= 0) sunk[nb_lines[l].sinkPile] = 1; if (nb_lines[l].srcPile >= 0) sourced[nb_lines[l].srcPile] = 1; }
    for (int w = 0; w < p->nworks; w++) if (p->works[w].hopper >= 0) hopper[p->works[w].hopper] = 1;
    for (int i = 0; i < p->npile; i++) if (sourced[i] && !sunk[i] && !hopper[i])
        for (int k = 0; k < p->pile[i].nitem; k++) nb_pile_has[i][p->pile[i].item[k]] = 1;
    // fuel: a pile that takes a fuel item, reachable by the staff (haulers carry fuel to F tiles)
    int unit = 0;
    for (int u = 1; u <= p->nunit && u < 512; u++) if (p->unitShop[u] == SHOP_FACTORY + 1 || p->unitShop[u] == SHOP_FKITCHEN + 1) unit = u;   // whoever runs the lines
    nb_walk(p, unit, WALK_ALL_EDGES);
    int fuelPile = 0;
    for (int i = 0; i < p->npile; i++) {
        const NbPile *P = &p->pile[i]; int isFuel = 0;
        for (int k = 0; k < P->nitem; k++) if (nk_is_fuel(P->item[k])) isFuel = 1;
        if (isFuel && !hopper[i] && !sunk[i] && nb_walked[P->z][P->y][P->x]) fuelPile = 1;
    }
    // ---- run to a fixed point ----
    memset(nb_works_fed, 0, sizeof nb_works_fed); memset(nb_works_runs, 0, sizeof nb_works_runs);
    static uint8_t jammed[NB_MAXLINE]; memset(jammed, 0, sizeof jammed);
    for (int pass = 0; pass < 16; pass++) {
        int changed = 0;
        for (int w = 0; w < p->nworks; w++) {
            const NbWorks *W = &p->works[w]; const NkRecipe *R = nk_recipe(W->type, W->recipe);
            if (!R || W->hopper < 0) continue;
            if (nb_pile_has[W->hopper][R->in] && !nb_works_fed[w]) { nb_works_fed[w] = 1; changed = 1; }
            char ft = 0; int needFuel = R->fuel, fuelOk = !needFuel;
            if (needFuel) {   // its F tile reachable by the staff, and fuel somewhere they can fetch it
                const NkWsTemplate *T = &NK_WS_TEMPLATE[W->type];
                for (int ty = 0; ty < T->h; ty++) for (int tx = 0; tx < T->w; tx++)
                    if ((ft = nk_ws_tile(W->type, tx, ty)) == 'F' && nb_walked[W->z][W->y + ty][W->x + tx] && fuelPile) fuelOk = 1;
            }
            if (nb_works_fed[w] && fuelOk && !nb_works_runs[w]) { nb_works_runs[w] = 1; changed = 1; }
        }
        for (int l = 0; l < nb_nline; l++) {
            NbLine *L = &nb_lines[l];
            uint8_t carry[NK_ITEM_TYPE_COUNT] = { 0 }; int any = 0;
            if (L->srcPile >= 0) for (int it = 0; it < NK_ITEM_TYPE_COUNT; it++) if (nb_pile_has[L->srcPile][it]) { carry[it] = 1; any = 1; }
            if (L->srcWorks >= 0 && nb_works_runs[L->srcWorks]) {
                const NkRecipe *R = nk_recipe(p->works[L->srcWorks].type, p->works[L->srcWorks].recipe);
                if (R) { carry[R->out] = 1; any = 1; }
            }
            if (!any) continue;
            for (int it = 0; it < NK_ITEM_TYPE_COUNT; it++) {
                if (!carry[it]) continue;
                if (L->sinkPile < 0) continue;   // dropped on the floor: reported below
                if (pf_pile_takes(&p->pile[L->sinkPile], it)) { if (!nb_pile_has[L->sinkPile][it]) { nb_pile_has[L->sinkPile][it] = 1; changed = 1; } }
                else if (!jammed[l]) { jammed[l] = 1; snprintf(m, sizeof m, "a belt jams: the pile at its end won't take %s", nk_item_name(it)); nb_note(NF_BUG, m); }
            }
        }
        if (!changed) break;
    }
    // ---- findings ----
    for (int l = 0; l < nb_nline; l++) {
        NbLine *L = &nb_lines[l];
        s.jams += jammed[l];
        if (L->srcWorks >= 0 && L->srcPile >= 0 && hopper[L->srcPile]) { s.steals++; nb_note(NF_BUG, "a belt starts in front of a hopper and pulls it empty"); }
        if (L->sinkPile < 0) { s.floor++; nb_note(NF_BUG, "a belt dumps its load on the floor"); }
    }
    for (int w = 0; w < p->nworks; w++) {
        const NbWorks *W = &p->works[w]; const NkRecipe *R = nk_recipe(W->type, W->recipe);
        if (!nb_works_fed[w]) { snprintf(m, sizeof m, "the %s never gets its %s", nk_ws_name(W->type), R ? nk_item_name(R->in) : "input"); nb_note(NF_BUG, m); }
        else if (!nb_works_runs[w]) { snprintf(m, sizeof m, "the %s has %s but no fuel", nk_ws_name(W->type), nk_item_name(R->in)); nb_note(NF_BUG, m); }
        if (!nb_works_carried[w]) { snprintf(m, sizeof m, "nothing carries the %s's output away", nk_ws_name(W->type)); nb_note(NF_BUG, m); }
    }
    s.need[FC_FED] = s.need[FC_CARRY] = p->nworks;
    for (int w = 0; w < p->nworks; w++) { s.can[FC_FED] += nb_works_runs[w]; s.can[FC_CARRY] += nb_works_carried[w]; }
    // finished goods: a store nothing takes from by belt, holding something a workshop made
    s.need[FC_FINISH] = 1;
    for (int i = 0; i < p->npile; i++) {
        if (sourced[i] || hopper[i] || !sunk[i]) continue;
        for (int w = 0; w < p->nworks; w++) {
            const NkRecipe *R = nk_recipe(p->works[w].type, p->works[w].recipe);
            if (R && nb_works_runs[w] && nb_pile_has[i][R->out]) { s.can[FC_FINISH] = 1; s.finalItem = R->out; }
        }
    }
    if (!s.can[FC_FINISH]) nb_note(NF_BUG, "no finished goods reach a store");
    // ---- who can get where (staff walk from the street is in nb_walked) ----
    s.need[FC_WORK] = p->nworks;
    for (int w = 0; w < p->nworks; w++) {
        const NbWorks *W = &p->works[w]; const NkWsTemplate *T = &NK_WS_TEMPLATE[W->type];
        int ok = 1;
        for (int ty = 0; ty < T->h; ty++) for (int tx = 0; tx < T->w; tx++) {
            char c = nk_ws_tile(W->type, tx, ty);
            if ((c == 'X' || c == 'F') && !nb_walked[W->z][W->y + ty][W->x + tx]) ok = 0;
        }
        if (W->hopper >= 0) { const NbPile *H = &p->pile[W->hopper]; int any = 0;
            for (int y = H->y; y < H->y + H->h; y++) for (int x = H->x; x < H->x + H->w; x++) if (nb_walked[H->z][y][x]) any = 1;
            if (!any) ok = 0; }
        s.can[FC_WORK] += ok;
        if (!ok) { snprintf(m, sizeof m, "the staff can't reach the %s's work tile or hopper", nk_ws_name(W->type)); nb_note(NF_BUG, m); }
    }
    int fuelNeed = 0;
    for (int w = 0; w < p->nworks; w++) { const NkRecipe *R = nk_recipe(p->works[w].type, p->works[w].recipe); if (R && R->fuel) fuelNeed = 1; }
    s.need[FC_FUEL] = fuelNeed; s.can[FC_FUEL] = fuelNeed && fuelPile;
    if (fuelNeed && !fuelPile) nb_note(NF_BUG, "fuel is needed but there's no fuel pile the staff can reach");
    // goods in / out: from the yard at the back, the business's keys, not through anything public
    nb_walk(p, unit, WALK_FROM_BACK);
    int supplies = 0, suppliesOk = 0, finals = 0, finalsOk = 0;
    for (int i = 0; i < p->npile; i++) {
        const NbPile *P = &p->pile[i]; int reach = 0;
        for (int y = P->y; y < P->y + P->h; y++) for (int x = P->x; x < P->x + P->w; x++) if (nb_walked[P->z][y][x]) reach = 1;
        if (sourced[i] && !sunk[i] && !hopper[i]) { supplies++; suppliesOk += reach; }
        if (!sourced[i] && sunk[i] && !hopper[i]) { finals++; finalsOk += reach; }
    }
    s.need[FC_GOODSIN] = supplies > 0; s.can[FC_GOODSIN] = supplies > 0 && suppliesOk == supplies;
    s.need[FC_GOODSOUT] = finals > 0; s.can[FC_GOODSOUT] = finals > 0 && finalsOk == finals;
    if (supplies && suppliesOk < supplies) nb_note(NF_BUG, "raw goods can't be delivered to their store from the yard");
    if (finals && finalsOk < finals) nb_note(NF_BUG, "finished goods can't be picked up from the yard");
    return s;
}
#endif
