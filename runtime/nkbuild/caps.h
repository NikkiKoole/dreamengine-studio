// nkbuild/caps.h — capabilities: what each placed thing PROVIDES, and what each home can DO.
// NOT shelf (nk-build bench only). Model: navkit docs/todo/architecture/capability-based-tasks.md.
//
// navkit is moving from "a kitchen workshop" to STATIONS: a recipe asks "is there heat and a work
// surface nearby?", levels 0-3 (campfire heat 1, stove heat 2, kiln heat 3). So a building is judged
// by what its people can do there, not by what its rooms are called.
//
// Three layers, all named so the wishlist can say which is which:
//   BUILT    nb_capflags(): navkit's real per-cell bits today (CAP_PREP_SURFACE ... CAP_SELLING, 16 bits
//            since navkit 2e16c42e), exactly as furniture.c / workshops.c write them. nb_cap_built()
//            says which station-model capability a bit stands for: those are off the wishlist.
//   PLANNED  NK_CAP_* from the spec (heat, flat surface, seating, sleeping...), with levels.
//   PROPOSED NKP_CAP_* what 1999 needs that the spec lacks (cold storage, washing, toilet, selling,
//            display). Plus one field the spec lacks: PLACES (a double bed sleeps 2, a sofa seats 3).
//
// nb_homes() asks per dwelling: can this household cook (heat + surface + water in ONE room, the
// spec's "nearby = reachable"), keep food cold, wash, use a toilet, sleep everyone, and eat together
// (a chair at a table for everyone)? It also counts kitchens where navkit's TODAY rule (a square of
// radius 8, walls ignored) disagrees with the same-room rule.
#ifndef NKBUILD_CAPS_H
#define NKBUILD_CAPS_H
#include <stdlib.h>
#include "nav.h"
#include "check.h"

typedef struct { uint8_t cap, level, places; } NbCap;

static const char *nb_cap_name(int c) {
    static const char *n[] = { "heat","cutting","striking","water","grinding","flat surface","seating",
        "sleeping","drying","spinning","weaving","tanning","containment" };
    static const char *p[] = { "COLD_STORAGE","WASHING","TOILET","SELLING","DISPLAY","EXCHANGE","DRINKS","SEWING","POWER" };
    if (c >= NK_PROPOSED && c < NKP_CAP_END) return p[c - NK_PROPOSED];
    return (c >= 0 && c < NK_CAP_TYPE_COUNT) ? n[c] : "?";
}

// navkit today: which BUILT bits a def writes (furniture.c furnitureDefs, workshops.c .capabilities)
static int nb_capflags(int kind, int type) {
    if (kind == NB_ANIMAL) return 0;
    if (kind == NB_WS) return type == NK_WS_COUNTER ? NK_CAPF_PREP_SURFACE : 0;
    switch (type) {
        case NK_FURN_LEAF_PILE: case NK_FURN_GRASS_PILE: case NK_FURN_PLANK_BED: case NK_FURN_DOUBLE_BED: return NK_CAPF_SLEEPING;
        case NK_FURN_CHAIR: case NK_FURN_SOFA: return NK_CAPF_SEATING;
        case NK_FURN_TOILET: case NK_FURN_PIT_LATRINE: return NK_CAPF_TOILET;
        case NK_FURN_TABLE: return NK_CAPF_PREP_SURFACE | NK_CAPF_FLAT_SURFACE;
        case NK_FURN_TAP: return NK_CAPF_WATER_SOURCE;
        case NK_FURN_HEAT_GRATE: case NK_FURN_FIRE_BARREL: return NK_CAPF_HEAT;
        case NK_FURN_SINK: return NK_CAPF_WASHING | NK_CAPF_WATER_SOURCE;
        case NK_FURN_BATH: case NK_FURN_SHOWER: return NK_CAPF_WASHING;
        case NK_FURN_FRIDGE: return NK_CAPF_COLD_STORAGE;
        case NK_FURN_DESK: return NK_CAPF_FLAT_SURFACE;
        case NK_FURN_SHELF: return NK_CAPF_DISPLAY;
        case NK_FURN_TILL: return NK_CAPF_SELLING;
    }
    return 0;
}
// the built bit a station-model capability is in navkit's code as (0: planned or proposed only)
static int nb_cap_built(int cap) {
    switch (cap) {
        case NK_CAP_HEAT_SOURCE: return NK_CAPF_HEAT;          case NK_CAP_WATER_SOURCE: return NK_CAPF_WATER_SOURCE;
        case NK_CAP_FLAT_SURFACE: return NK_CAPF_FLAT_SURFACE; case NK_CAP_SEATING: return NK_CAPF_SEATING;
        case NK_CAP_SLEEPING: return NK_CAPF_SLEEPING;         case NKP_CAP_COLD_STORAGE: return NK_CAPF_COLD_STORAGE;
        case NKP_CAP_WASHING: return NK_CAPF_WASHING;          case NKP_CAP_TOILET: return NK_CAPF_TOILET;
        case NKP_CAP_DISPLAY: return NK_CAPF_DISPLAY;          case NKP_CAP_SELLING: return NK_CAPF_SELLING;
    }
    return 0;
}

// what a def provides in the station model (levels from the spec's table; 1999 things at level 2)
static int nb_caps(int kind, int type, NbCap *o) {
    int n = 0;
    if (kind == NB_ANIMAL) return 0;   // a cow is no furniture
#define C(cap, lvl, pl) (o[n++] = (NbCap){ cap, lvl, pl })
    if (kind == NB_WS) switch (type) {
        case NK_WS_CAMPFIRE: case NK_WS_GROUND_FIRE: C(NK_CAP_HEAT_SOURCE, 1, 1); break;
        case NK_WS_HEARTH: case NK_WS_STOVE: C(NK_CAP_HEAT_SOURCE, 2, 1); break;
        case NK_WS_KILN: C(NK_CAP_HEAT_SOURCE, 3, 1); C(NK_CAP_CONTAINMENT, 3, 1); break;
        case NK_WS_COUNTER: C(NK_CAP_FLAT_SURFACE, 2, 1); break;
        case NK_WS_STONECUTTER: C(NK_CAP_CUTTING_SURFACE, 2, 1); break;
        case NK_WS_QUERN: C(NK_CAP_GRINDING, 1, 1); break;
        case NK_WS_DRYING_RACK: C(NK_CAP_DRYING, 1, 1); break;
        case NK_WS_LOOM: C(NK_CAP_WEAVING, 1, 1); break;
        case NK_WS_ROPE_MAKER: C(NK_CAP_SPINNING, 1, 1); break;
        case NK_WS_TANNING_RACK: C(NK_CAP_TANNING, 1, 1); break;
    } else switch (type) {
        case NK_FURN_LEAF_PILE: case NK_FURN_GRASS_PILE: C(NK_CAP_SLEEPING, 1, 1); break;
        case NK_FURN_PLANK_BED: C(NK_CAP_SLEEPING, 2, 1); break;
        case NK_FURN_DOUBLE_BED: C(NK_CAP_SLEEPING, 2, 2); break;
        case NK_FURN_CHAIR: C(NK_CAP_SEATING, 2, 1); break;
        case NK_FURN_SOFA: C(NK_CAP_SEATING, 2, 3); break;
        case NK_FURN_TABLE: C(NK_CAP_FLAT_SURFACE, 1, 1); break;
        case NK_FURN_DESK: C(NK_CAP_FLAT_SURFACE, 1, 1); break;
        case NK_FURN_TAP: C(NK_CAP_WATER_SOURCE, 2, 1); break;
        case NK_FURN_SINK: C(NK_CAP_WATER_SOURCE, 2, 1); C(NKP_CAP_WASHING, 1, 1); break;
        case NK_FURN_BATH: C(NKP_CAP_WASHING, 2, 1); break;
        case NK_FURN_TOILET: C(NKP_CAP_TOILET, 2, 1); break;
        case NK_FURN_FRIDGE: C(NKP_CAP_COLD_STORAGE, 2, 1); break;
        case NK_FURN_TILL: C(NKP_CAP_SELLING, 2, 1); break;          // one customer at a time: a queue
        case NK_FURN_SHELF: C(NKP_CAP_DISPLAY, 2, 1); break;
        case NKP_FURN_CRATE: C(NKP_CAP_DISPLAY, 1, 1); break;
        case NKP_FURN_OVEN: C(NK_CAP_HEAT_SOURCE, 3, 1); break;       // a baker's oven: heat 3, like a kiln
        case NKP_FURN_FRYER: C(NK_CAP_HEAT_SOURCE, 2, 1); break;
        case NKP_FURN_CHECKOUT: C(NKP_CAP_SELLING, 2, 1); break;      // one customer at a time: the lane is the queue
        case NKP_FURN_BELT: C(NK_CAP_FLAT_SURFACE, 1, 1); break;
        case NKP_FURN_CHILLER: C(NKP_CAP_DISPLAY, 2, 1); C(NKP_CAP_COLD_STORAGE, 2, 1); break;
        case NKP_FURN_BOTTLE_MACHINE: C(NKP_CAP_EXCHANGE, 2, 1); break;
        case NKP_FURN_BEER_TAP: C(NKP_CAP_DRINKS, 2, 1); break;
        case NKP_FURN_SEWING_MACHINE: C(NKP_CAP_SEWING, 2, 1); break;
        case NKP_FURN_CUTTING_TABLE: C(NK_CAP_FLAT_SURFACE, 2, 2); break;   // two cutters at a big table
        case NKP_FURN_IRON: C(NK_CAP_HEAT_SOURCE, 1, 1); break;
        case NKP_FURN_MATTRESS: C(NK_CAP_SLEEPING, 1, 1); break;
        case NKP_FURN_TENT: C(NK_CAP_SLEEPING, 1, 2); break;            // a family tent sleeps two
        case NKP_FURN_CAMP_STOVE: C(NK_CAP_HEAT_SOURCE, 1, 1); break;
        case NK_FURN_SHOWER: C(NKP_CAP_WASHING, 2, 1); break;
        case NKP_FURN_POWER_POST: C(NKP_CAP_POWER, 2, 4); break;        // four hookups
        case NKP_FURN_TEA_URN: C(NKP_CAP_DRINKS, 2, 1); break;          // tea and coffee, poured all evening
        case NKP_FURN_TICKET_MACHINE: C(NKP_CAP_SELLING, 2, 1); break;  // coins in, a ticket out: a till nobody staffs
        case NKP_FURN_BENCH: C(NK_CAP_SEATING, 2, 3); break;
        case NKP_FURN_COUCH: C(NK_CAP_SEATING, 1, 1); break;            // an examination couch: one patient lies on it
        case NKP_FURN_HOSPITAL_BED: C(NK_CAP_SLEEPING, 2, 1); break;     // a bed on wheels: it goes to the theatre with its patient
        case NKP_FURN_OP_TABLE: C(NK_CAP_FLAT_SURFACE, 2, 1); break;
        case NKP_FURN_WELL: C(NK_CAP_WATER_SOURCE, 2, 1); break;          // a bucket on a rope: water for a siege
        case NKP_FURN_BENCH_ARMS: C(NK_CAP_SEATING, 2, 2); break;   // armrests between the seats: sit, never lie
        case NKP_FURN_GAMING_TABLE: C(NK_CAP_FLAT_SURFACE, 2, 1); break;   // the felt: cards and chips, the players round it
        case NKP_FURN_OBSERVER: C(NK_CAP_SEATING, 1, 1); break;            // a seat at the glass, watching
        case NKP_FURN_MILK_TANK: C(NKP_CAP_COLD_STORAGE, 2, 4); break;   // the bulk tank: the day's milk, cooled
        case NKP_FURN_BAR_COUNTER: C(NK_CAP_FLAT_SURFACE, 2, 1); break;   // a bar top: drinks set down on it, stools along it, nobody climbs over
        case NKP_FURN_CLOTHES_RACK: C(NKP_CAP_DISPLAY, 2, 1); break;
        case NKP_FURN_WATER_MAIN: C(NK_CAP_WATER_SOURCE, 2, 1); break;   // the meter: water without end, for the pipes   // clothes on hangers: goods out on show
    }
#undef C
    return n;
}
static int nb_has_cap(const NbThing *t, int cap) {
    NbCap c[4]; int n = nb_caps(t->kind, t->type, c);
    for (int i = 0; i < n; i++) if (c[i].cap == cap) return c[i].places ? c[i].places : 1;
    return 0;
}

// ---------- what each home can do ----------
enum { HC_COOK, HC_COLD, HC_WASH, HC_WC, HC_SLEEP, HC_TABLE, HC_COUNT };
static const char *hc_name(int h) { static const char *n[] = { "cook","fridge","wash","wc","beds","table" }; return n[h]; }
typedef struct { int people, can[HC_COUNT], sleeps, tableSeats, squareOnly; } NbHome;
static NbHome nb_home[512];
typedef struct { int flats, can[HC_COUNT], squareOnly; } NbHomeScore;

static int nb_unit_of(const Prefab *p, const NbThing *t) {
    int r = p->c[t->z][t->y][t->x].room;
    return r ? p->room[r].unit : 0;
}
// does a provider of `cap` stand in detected room `room` (the spec's "nearby = same room")?
static int nb_cap_in_room(const Prefab *p, int cap, int z, int room) {
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i];
        if (t->z == z && nb_det[z][t->y][t->x] == room && nb_has_cap(t, cap)) return 1;
    }
    return 0;
}
// navkit today: HasNearbyCapability = any provider in a square of radius 8, walls ignored
static int nb_cap_in_square(const Prefab *p, int cap, int x, int y, int z) {
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i];
        if (t->z == z && abs(t->x - x) <= 8 && abs(t->y - y) <= 8 && nb_has_cap(t, cap)) return 1;
    }
    return 0;
}

// run AFTER nb_judge() (needs the detected rooms). Adds a BUG finding per failure kind.
static NbHomeScore nb_homes(const Prefab *p) {
    NbHomeScore s = { 0 };
    int nu = p->nunit < 511 ? p->nunit : 511;
    for (int u = 1; u <= nu; u++) { memset(&nb_home[u], 0, sizeof nb_home[u]); nb_home[u].people = p->unitPeople[u]; }
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i];
        int u0 = nb_unit_of(p, t);
        int rr = p->c[t->z][t->y][t->x].room;
        int biz = rr && (p->room[rr].unit <= 0 || p->unitShop[p->room[rr].unit < 512 ? p->room[rr].unit : 0]);   // a business's or nobody's
        if (rr && ((rk_work(p->room[rr].kind) && biz) || p->room[rr].pub)) continue;   // the shop's things aren't the home's (a family's own dining room is)
        // a SHARED room (no owner, a group's: a kommunalka's kitchen, bathroom, toilet) serves every household
        // of that group: its stove, sink, toilet count for each of them (beds and table seats stay their own)
        int shared = u0 == 0 && rr && p->room[rr].grp;
        for (int u = shared ? 1 : u0; u <= (shared ? nu : u0); u++) {
        if (u < 1 || u > nu || (shared && p->unitGroup[u] != p->room[rr].grp)) continue;
        NbHome *h = &nb_home[u];
        if (!shared) h->sleeps += nb_has_cap(t, NK_CAP_SLEEPING);
        if (nb_has_cap(t, NKP_CAP_COLD_STORAGE)) h->can[HC_COLD] = 1;
        if (nb_has_cap(t, NKP_CAP_WASHING)) h->can[HC_WASH] = 1;
        if (nb_has_cap(t, NKP_CAP_TOILET)) h->can[HC_WC] = 1;
        if (nb_has_cap(t, NK_CAP_HEAT_SOURCE)) {
            int room = nb_det[t->z][t->y][t->x];
            int inRoom = room && nb_cap_in_room(p, NK_CAP_FLAT_SURFACE, t->z, room) && nb_cap_in_room(p, NK_CAP_WATER_SOURCE, t->z, room);
            int inSquare = nb_cap_in_square(p, NK_CAP_FLAT_SURFACE, t->x, t->y, t->z) && nb_cap_in_square(p, NK_CAP_WATER_SOURCE, t->x, t->y, t->z);
            if (inRoom) h->can[HC_COOK] = 1;
            else if (inSquare) h->squareOnly = 1;
        }
        if (!shared && t->kind == NB_FURN && t->type == NK_FURN_TABLE) {   // a chair on a side cell = a seat at the table
            static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
            for (int d = 0; d < 4; d++) {
                int j = pf_thing_at(p, t->x + dx[d], t->y + dy[d], t->z);
                if (j >= 0 && p->thing[j].kind == NB_FURN && p->thing[j].type == NK_FURN_CHAIR) h->tableSeats++;
            }
        }
        }
    }
    char m[96];
    for (int u = 1; u <= nu; u++) {
        NbHome *h = &nb_home[u];
        if (!h->people || p->unitCamp[u] || (p->unitShop[u] && shop_sleeps(p->unitShop[u] - 1))) continue;   // a business, campers, a castle's household: judged elsewhere
        if (h->squareOnly && h->can[HC_COOK]) h->squareOnly = 0;
        h->can[HC_SLEEP] = h->sleeps >= h->people;
        h->can[HC_TABLE] = h->tableSeats >= h->people;
        s.flats++; s.squareOnly += h->squareOnly;
        for (int c = 0; c < HC_COUNT; c++) {
            s.can[c] += h->can[c];
            if (!h->can[c]) {
                if (c == HC_SLEEP) snprintf(m, sizeof m, "a home sleeps fewer than its people");
                else if (c == HC_TABLE) snprintf(m, sizeof m, "a home can't seat everyone at the table");
                else snprintf(m, sizeof m, "a home can't %s", c == HC_COLD ? "keep food cold" : c == HC_WC ? "use a toilet" : hc_name(c));
                nb_note(NF_BUG, m);
            }
        }
        if (h->squareOnly) nb_note(NF_GAP, "can cook only by navkit's radius-8 rule");
    }
    return s;
}

// capabilities in use that navkit's code doesn't have yet: PLANNED (spec) or PROPOSED (ours)
static void nb_wish_caps(const Prefab *p) {
    for (int i = 0; i < p->nthing; i++) {
        NbCap c[4]; int n = nb_caps(p->thing[i].kind, p->thing[i].type, c);
        for (int k = 0; k < n; k++) if (!nb_cap_built(c[k].cap)) nb_wish_add(NK_IS_PROPOSED(c[k].cap) ? "cap" : "cap planned", nb_cap_name(c[k].cap));
    }
}
#endif
