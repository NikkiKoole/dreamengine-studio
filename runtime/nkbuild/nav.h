// nkbuild/nav.h — NavKit's world vocabulary, mirrored 1:1, plus the PREFAB a building generator
// fills. NOT shelf: private to the nk-build bench (docs/design/nk-building-generator.md).
//
// THE MIRROR. The NK_CELL_* / NK_MAT_* / NK_FURN_* / NK_WS_* enums copy navkit's CellType,
// MaterialType, FurnitureType and WorkshopType in the SAME ORDER with the SAME VALUES, so a prefab
// can be stamped into navkit with no translation table. `node tools/nkbuild-sync.js` compares them
// against ~/Projects/navkit's headers and fails on drift. Never reorder; navkit appends.
//
// THE PROPOSED RANGE. What a 1999 city needs that navkit does not have yet (concrete, a railing, a
// sofa...) is NOT invented inside navkit's numbering. It lives at a high base (NKP_* >= NK_PROPOSED)
// so it can never collide with a future navkit append, and every use is counted into the
// "navkit would need" wishlist. When navkit adds one for real, it moves into the mirror.
//
// Units: 1 cell = 1 m, 1 z-level = 1 storey. Walls are whole cells (navkit's model).
#ifndef NKBUILD_NAV_H
#define NKBUILD_NAV_H
#include <stdint.h>
#include <string.h>

// ---------- mirror: navkit src/world/grid.h CellType ----------
enum {
    NK_CELL_WALL, NK_CELL_AIR, NK_CELL_LADDER_UP, NK_CELL_LADDER_DOWN, NK_CELL_LADDER_BOTH,
    NK_CELL_RAMP_N, NK_CELL_RAMP_E, NK_CELL_RAMP_S, NK_CELL_RAMP_W,
    NK_CELL_SAPLING, NK_CELL_TREE_TRUNK, NK_CELL_TREE_BRANCH, NK_CELL_TREE_ROOT, NK_CELL_TREE_FELLED,
    NK_CELL_TREE_LEAVES, NK_CELL_BUSH, NK_CELL_TRACK, NK_CELL_PLATFORM, NK_CELL_DOOR, NK_CELL_WINDOW,
    NK_CELL_ELEVATOR,
    NK_CELL_TYPE_COUNT
};
// ---------- mirror: navkit src/world/material.h MaterialType ----------
enum {
    NK_MAT_NONE, NK_MAT_OAK, NK_MAT_PINE, NK_MAT_BIRCH, NK_MAT_WILLOW, NK_MAT_GRANITE,
    NK_MAT_SANDSTONE, NK_MAT_SLATE, NK_MAT_DIRT, NK_MAT_BRICK, NK_MAT_IRON, NK_MAT_GLASS,
    NK_MAT_CLAY, NK_MAT_GRAVEL, NK_MAT_SAND, NK_MAT_PEAT, NK_MAT_MUD, NK_MAT_COB, NK_MAT_BEDROCK,
    NK_MAT_COUNT
};
// ---------- mirror: navkit src/entities/furniture.h FurnitureType ----------
enum {
    NK_FURN_NONE, NK_FURN_LEAF_PILE, NK_FURN_GRASS_PILE, NK_FURN_PLANK_BED, NK_FURN_CHAIR,
    NK_FURN_TOILET, NK_FURN_TABLE, NK_FURN_TAP,
    NK_FURN_TYPE_COUNT
};
// ---------- mirror: navkit src/entities/workshops.h WorkshopType ----------
enum {
    NK_WS_STONECUTTER, NK_WS_SAWMILL, NK_WS_KILN, NK_WS_CHARCOAL_PIT, NK_WS_HEARTH,
    NK_WS_DRYING_RACK, NK_WS_ROPE_MAKER, NK_WS_CARPENTER, NK_WS_CAMPFIRE, NK_WS_GROUND_FIRE,
    NK_WS_BUTCHER, NK_WS_COMPOST_PILE, NK_WS_QUERN, NK_WS_LOOM, NK_WS_TANNING_RACK, NK_WS_TAILOR,
    NK_WS_MUD_MIXER, NK_WS_STOVE, NK_WS_COUNTER,
    NK_WS_TYPE_COUNT
};

// ---------- mirror: navkit src/entities/furniture.h CapabilityFlag (BUILT: a bitmask per cell) ----------
enum { NK_CAPF_NONE = 0, NK_CAPF_PREP_SURFACE = 1 << 0, NK_CAPF_WATER_SOURCE = 1 << 1 };
// ---------- mirror: navkit docs/todo/architecture/capability-based-tasks.md CapabilityType ----------
// PLANNED, not in navkit's code yet: the station model (a recipe asks "heat and a surface nearby?",
// not "is there a kitchen workshop?"), with levels 0-3. Synced against the spec's code block.
enum {
    NK_CAP_HEAT_SOURCE, NK_CAP_CUTTING_SURFACE, NK_CAP_STRIKING_SURFACE, NK_CAP_WATER_SOURCE,
    NK_CAP_GRINDING, NK_CAP_FLAT_SURFACE, NK_CAP_SEATING, NK_CAP_SLEEPING, NK_CAP_DRYING,
    NK_CAP_SPINNING, NK_CAP_WEAVING, NK_CAP_TANNING, NK_CAP_CONTAINMENT,
    NK_CAP_TYPE_COUNT
};

// ---------- proposed: what 1999 needs that navkit lacks (ids >= NK_PROPOSED) ----------
#define NK_PROPOSED 200
enum {  // capabilities the spec's list doesn't have; a dwelling and a shop need them
    NKP_CAP_COLD_STORAGE = NK_PROPOSED, NKP_CAP_WASHING, NKP_CAP_TOILET, NKP_CAP_SELLING, NKP_CAP_DISPLAY,
    NKP_CAP_EXCHANGE,      // goods in, coins out (the bottle machine): city-1999 "exchange stations"
    NKP_CAP_DRINKS,        // drinks on tap (the cafe's beer tap)
    NKP_CAP_END
};
enum { NKP_CELL_RAILING = NK_PROPOSED,     // balustrade: blocks movement, lets light through, not solid
       NKP_CELL_TURNSTILE };               // a one-way gate (way in only). navkit has no one-way cell: walkable both ways
                                           // for every check except 'can you walk out without paying'
enum { NKP_MAT_CONCRETE = NK_PROPOSED };
enum {
    NKP_FURN_DOUBLE_BED = NK_PROPOSED, NKP_FURN_WARDROBE, NKP_FURN_DESK, NKP_FURN_SOFA, NKP_FURN_TV,
    NKP_FURN_BATH, NKP_FURN_SINK, NKP_FURN_FRIDGE, NKP_FURN_BIKE_RACK, NKP_FURN_MAILBOX,
    NKP_FURN_TILL, NKP_FURN_SHELF, NKP_FURN_CRATE, NKP_FURN_OVEN, NKP_FURN_FRYER,
    NKP_FURN_CHECKOUT, NKP_FURN_BELT, NKP_FURN_CHILLER, NKP_FURN_CART_BAY, NKP_FURN_BOTTLE_MACHINE,
    NKP_FURN_BEER_TAP,
    NKP_FURN_END
};
#define NK_IS_PROPOSED(id) ((id) >= NK_PROPOSED)

static const char *nk_cell_name(int c) {
    static const char *n[] = { "wall","air","ladder up","ladder down","ladder","ramp N","ramp E",
        "ramp S","ramp W","sapling","trunk","branch","root","felled","leaves","bush","track",
        "platform","door","window","elevator" };
    if (c == NKP_CELL_RAILING) return "RAILING";
    if (c == NKP_CELL_TURNSTILE) return "TURNSTILE";
    return (c >= 0 && c < NK_CELL_TYPE_COUNT) ? n[c] : "?";
}
static const char *nk_mat_name(int m) {
    static const char *n[] = { "-","oak","pine","birch","willow","granite","sandstone","slate",
        "dirt","brick","iron","glass","clay","gravel","sand","peat","mud","cob","bedrock" };
    if (m == NKP_MAT_CONCRETE) return "CONCRETE";
    return (m >= 0 && m < NK_MAT_COUNT) ? n[m] : "?";
}
static const char *nk_furn_name(int f) {
    static const char *n[] = { "-","leaf pile","grass pile","plank bed","chair","toilet","table","tap" };
    static const char *p[] = { "DOUBLE_BED","WARDROBE","DESK","SOFA","TV","BATH","SINK","FRIDGE",
        "BIKE_RACK","MAILBOX","TILL","SHELF","CRATE","OVEN","FRYER","CHECKOUT","BELT","CHILLER","CART_BAY",
        "BOTTLE_MACHINE","BEER_TAP" };
    if (f >= NK_PROPOSED && f < NKP_FURN_END) return p[f - NK_PROPOSED];
    return (f >= 0 && f < NK_FURN_TYPE_COUNT) ? n[f] : "?";
}
static const char *nk_ws_name(int w) {
    static const char *n[] = { "stonecutter","sawmill","kiln","charcoal pit","hearth","drying rack",
        "rope maker","carpenter","campfire","ground fire","butcher","compost","quern","loom",
        "tanning rack","tailor","mud mixer","stove","counter" };
    return (w >= 0 && w < NK_WS_TYPE_COUNT) ? n[w] : "?";
}

// navkit cell_defs.c flags, for the cells a building uses (CF_* semantics)
static int nk_blocks(int c)   { return c == NK_CELL_WALL || c == NK_CELL_WINDOW || c == NK_CELL_TREE_TRUNK ||
                                       c == NK_CELL_TREE_BRANCH || c == NK_CELL_TREE_LEAVES || c == NKP_CELL_RAILING; }
static int nk_solid(int c)    { return c == NK_CELL_WALL || c == NK_CELL_WINDOW || c == NK_CELL_DOOR ||
                                       c == NK_CELL_TREE_TRUNK || c == NK_CELL_TREE_BRANCH; }
static int nk_is_ramp(int c)  { return c >= NK_CELL_RAMP_N && c <= NK_CELL_RAMP_W; }
static int nk_is_ladder(int c){ return c >= NK_CELL_LADDER_UP && c <= NK_CELL_LADDER_BOTH; }

// ---------- the prefab ----------
#define NB_W 128         // x, along the street (NbThing/NbPile store x as int8: 127 is the last cell)
#define NB_H 40          // y, away from the street (street side = high y)
#define NB_Z 16          // navkit MAX_GRID_DEPTH
#define NB_MAXTHING 4096
#define NB_MAXROOM  1024
#define NB_MAXPILE  512
#define NB_FLOOR 1       // == navkit CELL_FLAG_HAS_FLOOR meaning (constructed floor)
#define NB_PUBLIC_HOURS 2  // a door the public may use in opening hours (a shop door). PROPOSED (city-1999)
#define NB_BLOCKED 4       // DERIVED cache, not exported: a blocking piece of furniture stands here (pf_finish)

// ACCESS (proposed, city-1999 "ownership and access"): a door's LOCK says who holds the key.
//   0            never locked (an inside door)
//   1..NB_BLDKEY-1  that unit's household (its front door, its storage box)
//   NB_BLDKEY+g  a GROUP key: every household whose unitGroup is g holds it. Group 0 = the whole
//                building (the galerijflat's entrance); a portiekflat has one group per stairwell, so
//                a neighbour from the next portiek can't get into this one.
#define NB_BLDKEY 1000

typedef struct {
    uint8_t cell, wallMat, floorMat, flags;
    uint16_t room;       // INTENDED room id (1-based into Prefab.rooms), 0 = none. Not exported.
    uint16_t lock;       // doors only: who holds the key (see ACCESS above)
} NbCell;

enum { NB_FURN, NB_WS };
typedef struct { uint8_t kind, type; int8_t x, y, z; } NbThing;     // furniture or 1x1 workshop
typedef struct { int8_t x, y, z, w, h; } NbPile;                    // stockpile zone (navkit Stockpile)

enum {  // intended room kinds: the generator's words, NOT navkit's (navkit has 6 room types)
    RK_NONE, RK_LIVING, RK_KITCHEN, RK_BEDROOM, RK_BATH, RK_WC, RK_HALL, RK_STORAGE, RK_BIKES,
    RK_LOBBY, RK_STAIR, RK_GALLERY, RK_BALCONY, RK_ROOF, RK_SHOP, RK_STOCK, RK_BAKEHOUSE, RK_GARDEN,
    RK_STAFF, RK_OFFICE, RK_CAFE, RK_PROKITCHEN, RK_TOILETS, RK_TERRACE, RK_COUNT
};
static const char *rk_name(int k) {
    static const char *n[] = { "-","living","kitchen","bedroom","bathroom","wc","hall","storage",
        "bike shed","lobby","stairs","gallery","balcony","roof","shop","stockroom","bakehouse","garden","staff room","office","cafe","cafe kitchen","toilet lobby","terrace" };
    return (k >= 0 && k < RK_COUNT) ? n[k] : "?";
}
static int rk_outdoor(int k) { return k == RK_GALLERY || k == RK_BALCONY || k == RK_ROOF || k == RK_GARDEN || k == RK_TERRACE; }
static int rk_work(int k)    { return k == RK_SHOP || k == RK_STOCK || k == RK_BAKEHOUSE || k == RK_STAFF || k == RK_OFFICE ||
                                     k == RK_CAFE || k == RK_PROKITCHEN || k == RK_TOILETS || k == RK_TERRACE; }   // not part of a home

// unit = the household it belongs to (0 = the building's common parts); pub = open to the public
typedef struct { uint8_t kind, pub, grp; int16_t unit; int8_t z; int16_t cells; } NbRoom;   // grp: whose group a shared room serves

enum { SHOP_GROCER, SHOP_BAKER, SHOP_GREENGROCER, SHOP_SNACKBAR, SHOP_SUPERMARKET, SHOP_CAFE, SHOP_COUNT };
static int shop_horeca(int k) { return k == SHOP_SNACKBAR || k == SHOP_CAFE; }   // serve to eat/drink there, not goods to take
static const char *shop_name(int k) { static const char *n[] = { "grocer", "bakery", "greengrocer", "snack bar", "supermarket", "cafe" }; return (k >= 0 && k < SHOP_COUNT) ? n[k] : "?"; }

// navkit's FurnitureDef has a `blocking` field (furniture.c: "a blocking cell would drop out of its
// room"); none of its own furniture uses it yet. A shelf, a checkout, a belt DO block: you walk round
// them, not over them. Which proposed things block:
static int nb_blocking(int kind, int type) {
    if (kind != NB_FURN) return 0;   // workshops: their tiles are walkable 'X' work tiles
    return type == NKP_FURN_SHELF || type == NKP_FURN_CRATE || type == NKP_FURN_CHECKOUT || type == NKP_FURN_BELT ||
           type == NKP_FURN_CHILLER || type == NKP_FURN_CART_BAY || type == NKP_FURN_BOTTLE_MACHINE;
}

typedef struct {
    int w, h, d;                      // used extent (<= NB_W/H/Z)
    NbCell c[NB_Z][NB_H][NB_W];
    NbThing thing[NB_MAXTHING]; int nthing;
    NbPile pile[NB_MAXPILE];    int npile;
    NbRoom room[NB_MAXROOM];    int nroom;   // room[0] unused
    int nunit, ndwell;                // units (dwellings) and how many are on dwelling floors
    uint8_t unitPeople[512];          // residents per unit (1-based), so navkit can spawn the household
    uint8_t unitShop[512];            // 0 = a home; else SHOP_* + 1: this household runs a shop here
    uint8_t unitGroup[512];           // which group key the household holds (NB_BLDKEY + group); 0 by default
    int entX, entY;                   // street entrance cell at z 0 (reachability seed)
} Prefab;

static void pf_clear(Prefab *p, int w, int h, int d) {
    memset(p, 0, sizeof *p);
    p->w = w; p->h = h; p->d = d; p->nroom = 1;
    for (int z = 0; z < NB_Z; z++) for (int y = 0; y < NB_H; y++) for (int x = 0; x < NB_W; x++)
        p->c[z][y][x].cell = NK_CELL_AIR;
}
static int pf_in(const Prefab *p, int x, int y, int z) { return x >= 0 && y >= 0 && z >= 0 && x < p->w && y < p->h && z < p->d; }
static NbCell *pf_at(Prefab *p, int x, int y, int z) { return &p->c[z][y][x]; }
static void pf_wall(Prefab *p, int x, int y, int z, int mat) {
    if (!pf_in(p, x, y, z)) return;
    NbCell *c = pf_at(p, x, y, z); c->cell = NK_CELL_WALL; c->wallMat = mat; c->room = 0;
}
static void pf_floor(Prefab *p, int x, int y, int z, int mat, int room) {
    if (!pf_in(p, x, y, z)) return;
    NbCell *c = pf_at(p, x, y, z); c->cell = NK_CELL_AIR; c->flags |= NB_FLOOR; c->floorMat = mat; c->room = room;
}
static void pf_set(Prefab *p, int x, int y, int z, int cell, int mat) {
    if (!pf_in(p, x, y, z)) return;
    NbCell *c = pf_at(p, x, y, z); c->cell = cell; c->wallMat = mat;
}
static int pf_room(Prefab *p, int kind, int unit, int z) {
    if (p->nroom >= NB_MAXROOM) return 0;
    NbRoom *r = &p->room[p->nroom]; r->kind = kind; r->unit = unit; r->z = z; r->cells = 0;
    return p->nroom++;
}
static void pf_door(Prefab *p, int x, int y, int z, int lock, int publicHours) {
    if (!pf_in(p, x, y, z)) return;
    NbCell *c = pf_at(p, x, y, z); c->cell = NK_CELL_DOOR; c->wallMat = NK_MAT_PINE; c->lock = lock;
    c->flags = (c->flags & ~NB_PUBLIC_HOURS) | (publicHours ? NB_PUBLIC_HOURS : 0);
}
static int pf_thing(Prefab *p, int kind, int type, int x, int y, int z) {
    if (p->nthing >= NB_MAXTHING) return -1;
    p->thing[p->nthing] = (NbThing){ kind, type, x, y, z };
    return p->nthing++;
}
static int pf_thing_at(const Prefab *p, int x, int y, int z) {
    for (int i = 0; i < p->nthing; i++) if (p->thing[i].x == x && p->thing[i].y == y && p->thing[i].z == z) return i;
    return -1;
}

// navkit IsCellWalkableAtEx (cell_defs.h), minus fog/water/workshop-block (a fresh stamp has none).
// Outside the prefab: z 0 is ground (navkit's implicit bedrock), above that is open air.
static int pf_walkable(const Prefab *p, int x, int y, int z) {
    if (z < 0 || z >= p->d) return 0;
    if (x < 0 || y < 0 || x >= p->w || y >= p->h) return z == 0;
    const NbCell *c = &p->c[z][y][x];
    if (nk_blocks(c->cell) || (c->flags & NB_BLOCKED)) return 0;
    if (nk_is_ladder(c->cell) || c->cell == NK_CELL_ELEVATOR || nk_is_ramp(c->cell)) return 1;
    if (c->cell == NK_CELL_DOOR) return 1;
    if (nk_solid(c->cell)) return 0;
    if (c->flags & NB_FLOOR) return 1;
    if (z == 0) return 1;
    return nk_solid(p->c[z - 1][y][x].cell);
}

// call when a generator is done: caches which cells hold blocking furniture (NB_BLOCKED)
static void pf_finish(Prefab *p) {
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) p->c[z][y][x].flags &= ~NB_BLOCKED;
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i];
        if (nb_blocking(t->kind, t->type) && pf_in(p, t->x, t->y, t->z)) p->c[t->z][t->y][t->x].flags |= NB_BLOCKED;
    }
}

// tiny deterministic RNG (splitmix64), so a seed is a building forever
typedef struct { uint64_t s; } NbRng;
static uint32_t nb_rand(NbRng *r) {
    uint64_t z = (r->s += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return (uint32_t)((z ^ (z >> 31)) >> 32);
}
static int nb_rnd(NbRng *r, int n) { return n > 0 ? (int)(nb_rand(r) % (uint32_t)n) : 0; }
#endif
