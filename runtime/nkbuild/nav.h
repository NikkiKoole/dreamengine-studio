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
#include <stdio.h>

// ---------- mirror: navkit src/world/grid.h CellType ----------
enum {
    NK_CELL_WALL, NK_CELL_AIR, NK_CELL_LADDER_UP, NK_CELL_LADDER_DOWN, NK_CELL_LADDER_BOTH,
    NK_CELL_RAMP_N, NK_CELL_RAMP_E, NK_CELL_RAMP_S, NK_CELL_RAMP_W,
    NK_CELL_SAPLING, NK_CELL_TREE_TRUNK, NK_CELL_TREE_BRANCH, NK_CELL_TREE_ROOT, NK_CELL_TREE_FELLED,
    NK_CELL_TREE_LEAVES, NK_CELL_BUSH, NK_CELL_TRACK, NK_CELL_PLATFORM, NK_CELL_DOOR, NK_CELL_WINDOW,
    NK_CELL_ELEVATOR, NK_CELL_RAILING,
    NK_CELL_TYPE_COUNT
};
// ---------- mirror: navkit src/world/material.h MaterialType ----------
enum {
    NK_MAT_NONE, NK_MAT_OAK, NK_MAT_PINE, NK_MAT_BIRCH, NK_MAT_WILLOW, NK_MAT_GRANITE,
    NK_MAT_SANDSTONE, NK_MAT_SLATE, NK_MAT_DIRT, NK_MAT_BRICK, NK_MAT_IRON, NK_MAT_GLASS,
    NK_MAT_CLAY, NK_MAT_GRAVEL, NK_MAT_SAND, NK_MAT_PEAT, NK_MAT_MUD, NK_MAT_COB, NK_MAT_BEDROCK,
    NK_MAT_CONCRETE,
    NK_MAT_COUNT
};
// ---------- mirror: navkit src/entities/furniture.h FurnitureType ----------
enum {
    NK_FURN_NONE, NK_FURN_LEAF_PILE, NK_FURN_GRASS_PILE, NK_FURN_PLANK_BED, NK_FURN_CHAIR,
    NK_FURN_TOILET, NK_FURN_TABLE, NK_FURN_TAP, NK_FURN_HEAT_GRATE, NK_FURN_FIRE_BARREL,
    NK_FURN_SINK, NK_FURN_DOUBLE_BED, NK_FURN_FRIDGE, NK_FURN_DESK, NK_FURN_SHELF, NK_FURN_SOFA, NK_FURN_TILL,   // navkit 2e16c42e
    NK_FURN_BATH, NK_FURN_SHOWER,   // navkit 6861df82
    NK_FURN_PIT_LATRINE,            // navkit 85b7da33 (survival: CAP_TOILET, comfort 1)
    NK_FURN_TYPE_COUNT
};
// ---------- mirror: navkit src/simulation/rooms.h RoomType (what its room detector calls a room; check.h) ----------
enum { NT_GENERIC, NT_KITCHEN, NT_WORKSHOP, NT_BARRACKS, NT_BEDROOM, NT_DINING, NT_STORAGE,
       NT_LIVING, NT_HALL, NT_WC, NT_BATHROOM, NT_STAIRS, NT_LOBBY, NT_OUTDOORS, NT_OFFICE, NT_COUNT };
static const char *nt_name(int t) {
    static const char *n[] = { "GENERIC","KITCHEN","WORKSHOP","BARRACKS","BEDROOM","DINING","STORAGE",
                               "LIVING","HALL","WC","BATHROOM","STAIRS","LOBBY","OUTDOORS","OFFICE" };
    return (t >= 0 && t < NT_COUNT) ? n[t] : "?";
}
// ---------- mirror: navkit src/entities/workshops.h WorkshopType ----------
enum {
    NK_WS_STONECUTTER, NK_WS_SAWMILL, NK_WS_KILN, NK_WS_CHARCOAL_PIT, NK_WS_HEARTH,
    NK_WS_DRYING_RACK, NK_WS_ROPE_MAKER, NK_WS_CARPENTER, NK_WS_CAMPFIRE, NK_WS_GROUND_FIRE,
    NK_WS_BUTCHER, NK_WS_COMPOST_PILE, NK_WS_QUERN, NK_WS_LOOM, NK_WS_TANNING_RACK, NK_WS_TAILOR,
    NK_WS_MUD_MIXER, NK_WS_STOVE, NK_WS_COUNTER,
    NK_WS_TYPE_COUNT
};

// ---------- mirror: navkit src/entities/items.h ItemType (NONE = -1) ----------
enum {
    NK_ITEM_NONE = -1, NK_ITEM_RED, NK_ITEM_GREEN, NK_ITEM_BLUE, NK_ITEM_ROCK, NK_ITEM_BLOCKS, NK_ITEM_LOG,
    NK_ITEM_SAPLING, NK_ITEM_LEAVES, NK_ITEM_DIRT, NK_ITEM_CLAY, NK_ITEM_GRAVEL, NK_ITEM_SAND, NK_ITEM_PEAT,
    NK_ITEM_PLANKS, NK_ITEM_STICKS, NK_ITEM_POLES, NK_ITEM_GRASS, NK_ITEM_DRIED_GRASS, NK_ITEM_BRICKS,
    NK_ITEM_CHARCOAL, NK_ITEM_ASH, NK_ITEM_BARK, NK_ITEM_STRIPPED_LOG, NK_ITEM_SHORT_STRING, NK_ITEM_CORDAGE,
    NK_ITEM_BERRIES, NK_ITEM_DRIED_BERRIES, NK_ITEM_BASKET, NK_ITEM_CLAY_POT, NK_ITEM_CHEST, NK_ITEM_PLANK_BED,
    NK_ITEM_CHAIR, NK_ITEM_SHARP_STONE, NK_ITEM_DIGGING_STICK, NK_ITEM_STONE_AXE, NK_ITEM_STONE_PICK,
    NK_ITEM_STONE_HAMMER, NK_ITEM_CARCASS, NK_ITEM_RAW_MEAT, NK_ITEM_COOKED_MEAT, NK_ITEM_HIDE, NK_ITEM_ROOT,
    NK_ITEM_ROASTED_ROOT, NK_ITEM_DRIED_ROOT, NK_ITEM_COMPOST, NK_ITEM_WHEAT_SEEDS, NK_ITEM_LENTIL_SEEDS,
    NK_ITEM_FLAX_SEEDS, NK_ITEM_WHEAT, NK_ITEM_LENTILS, NK_ITEM_FLAX_FIBER, NK_ITEM_FLOUR, NK_ITEM_BREAD,
    NK_ITEM_COOKED_LENTILS, NK_ITEM_CLOTH, NK_ITEM_LINEN, NK_ITEM_LEATHER, NK_ITEM_GRASS_TUNIC, NK_ITEM_FLAX_TUNIC,
    NK_ITEM_LEATHER_VEST, NK_ITEM_LEATHER_COAT, NK_ITEM_WATER, NK_ITEM_HERBAL_TEA, NK_ITEM_BERRY_JUICE, NK_ITEM_MUD,
    NK_ITEM_COB, NK_ITEM_REEDS, NK_ITEM_REED_MAT, NK_ITEM_GLASS, NK_ITEM_LYE, NK_ITEM_MORTAR, NK_ITEM_BOILED_WATER,
    NK_ITEM_SANDWICH,
    NK_ITEM_TYPE_COUNT
};
enum {  // navkit CropType (simulation/farming.h)
    NK_CROP_NONE, NK_CROP_WHEAT, NK_CROP_LENTILS, NK_CROP_FLAX,
    NK_CROP_TYPE_COUNT
};
static const char *nk_crop_name(int c) { static const char *n[] = { "-", "wheat", "lentils", "flax" }; return c >= 0 && c < NK_CROP_TYPE_COUNT ? n[c] : "?"; }
enum {  // navkit AnimalType (entities/animals.h)
    NK_ANIMAL_GRAZER, NK_ANIMAL_PREDATOR
};

static const char *nk_item_name(int i) {
    switch (i) {
    case NK_ITEM_LOG: return "logs"; case NK_ITEM_PLANKS: return "planks"; case NK_ITEM_CHAIR: return "chairs";
    case NK_ITEM_PLANK_BED: return "beds"; case NK_ITEM_CLAY: return "clay"; case NK_ITEM_BRICKS: return "bricks";
    case NK_ITEM_CHARCOAL: return "charcoal"; case NK_ITEM_DRIED_GRASS: return "dried grass";
    case NK_ITEM_SHORT_STRING: return "string"; case NK_ITEM_CORDAGE: return "cordage"; case NK_ITEM_CLOTH: return "cloth";
    case NK_ITEM_GRASS_TUNIC: return "tunics"; case NK_ITEM_NONE: return "-";
    }
    return "item";
}

// ---------- mirror: navkit workshops.c workshopDefs[].width/height/template ----------
// '#' machinery (blocks), 'X' work tile, 'O' output tile, 'F' fuel tile, '.' floor (all but '#' walkable)
typedef struct { int w, h; const char *t; } NkWsTemplate;
static const NkWsTemplate NK_WS_TEMPLATE[] = {
    [NK_WS_STONECUTTER] = { 3, 3, "###" "#XO" "..#" }, [NK_WS_SAWMILL] = { 3, 3, "#O#" ".X." "#.." },
    [NK_WS_KILN] = { 3, 3, "#F#" "#XO" "###" },        [NK_WS_CHARCOAL_PIT] = { 2, 2, "FX" "O." },
    [NK_WS_HEARTH] = { 2, 2, "FX" "O." },              [NK_WS_DRYING_RACK] = { 2, 2, "#X" "O." },
    [NK_WS_ROPE_MAKER] = { 2, 2, "#X" "O." },          [NK_WS_CARPENTER] = { 3, 3, ".O." "#X#" "..." },
    [NK_WS_CAMPFIRE] = { 2, 1, "FX" },                 [NK_WS_GROUND_FIRE] = { 1, 1, "F" },
    [NK_WS_BUTCHER] = { 1, 1, "X" },                   [NK_WS_COMPOST_PILE] = { 2, 1, "XO" },
    [NK_WS_QUERN] = { 1, 1, "X" },                     [NK_WS_LOOM] = { 2, 1, "XO" },
    [NK_WS_TANNING_RACK] = { 2, 1, "XO" },             [NK_WS_TAILOR] = { 2, 1, "XO" },
    [NK_WS_MUD_MIXER] = { 2, 1, "XO" },                [NK_WS_STOVE] = { 1, 1, "X" },
    [NK_WS_COUNTER] = { 1, 1, "X" },
};
static char nk_ws_tile(int type, int tx, int ty) { const NkWsTemplate *T = &NK_WS_TEMPLATE[type]; return T->t[ty * T->w + tx]; }

// ---------- mirror: the navkit recipes the factory chains use (workshops.c <ws>Recipes[idx]) ----------
// A bill on a workshop = a recipe index into that workshop's list. fuel = the recipe burns fuel (F tile).
typedef struct { int ws, idx; const char *arr, *name; int in, inN, out, outN, fuel; } NkRecipe;
static const NkRecipe NK_RECIPES[] = {
    { NK_WS_SAWMILL,    0, "sawmillRecipes",   "Saw Planks",      NK_ITEM_LOG,          1, NK_ITEM_PLANKS,       4, 0 },
    { NK_WS_CARPENTER,  0, "carpenterRecipes", "Craft Plank Bed", NK_ITEM_PLANKS,       4, NK_ITEM_PLANK_BED,    1, 0 },
    { NK_WS_CARPENTER,  1, "carpenterRecipes", "Craft Chair",     NK_ITEM_PLANKS,       2, NK_ITEM_CHAIR,        1, 0 },
    { NK_WS_KILN,       0, "kilnRecipes",      "Fire Bricks",     NK_ITEM_CLAY,         1, NK_ITEM_BRICKS,       2, 1 },
    { NK_WS_ROPE_MAKER, 1, "ropeMakerRecipes", "Twist Grass",     NK_ITEM_DRIED_GRASS,  4, NK_ITEM_SHORT_STRING, 2, 0 },
    { NK_WS_ROPE_MAKER, 2, "ropeMakerRecipes", "Braid Cordage",   NK_ITEM_SHORT_STRING, 3, NK_ITEM_CORDAGE,      1, 0 },
    { NK_WS_LOOM,       1, "loomRecipes",      "Weave from Cordage", NK_ITEM_CORDAGE,   2, NK_ITEM_CLOTH,        1, 0 },
    { NK_WS_TAILOR,     0, "tailorRecipes",    "Sew Grass Tunic", NK_ITEM_CLOTH,        3, NK_ITEM_GRASS_TUNIC,  1, 0 },
    { NK_WS_HEARTH,     1, "hearthRecipes",    "Cook Meat",       NK_ITEM_RAW_MEAT,     2, NK_ITEM_COOKED_MEAT,  2, 0 },
    { NK_WS_HEARTH,     2, "hearthRecipes",    "Bake Bread",      NK_ITEM_FLOUR,        2, NK_ITEM_BREAD,        2, 0 },
    { NK_WS_HEARTH,     3, "hearthRecipes",    "Cook Lentils",    NK_ITEM_LENTILS,      4, NK_ITEM_COOKED_LENTILS, 2, 0 },
};
#define NK_NRECIPES ((int)(sizeof NK_RECIPES / sizeof NK_RECIPES[0]))
static const NkRecipe *nk_recipe(int ws, int idx) {
    for (int i = 0; i < NK_NRECIPES; i++) if (NK_RECIPES[i].ws == ws && NK_RECIPES[i].idx == idx) return &NK_RECIPES[i];
    return 0;
}
static int nk_is_fuel(int item) { return item == NK_ITEM_CHARCOAL || item == NK_ITEM_LOG || item == NK_ITEM_PEAT || item == NK_ITEM_STICKS; }

// ---------- mirror: navkit src/entities/belts.h BeltDir ----------
enum { NK_BELT_N, NK_BELT_E, NK_BELT_S, NK_BELT_W, NK_BELT_UP, NK_BELT_DOWN };
// navkit grid.h OneWay (oneWayLayer, a sparse per-cell byte, save v110): a ladder piece marked UP is climbed up only,
// DOWN down only. N/E/S/W are reserved in navkit for one-way doors (the way you may pass), a shop's turnstile (pf_turnstile)
enum { NK_ONEWAY_NONE, NK_ONEWAY_UP, NK_ONEWAY_DOWN, NK_ONEWAY_N, NK_ONEWAY_E, NK_ONEWAY_S, NK_ONEWAY_W };

// ---------- mirror: navkit src/entities/furniture.h CapabilityFlag (BUILT: a bitmask per cell) ----------
enum { NK_CAPF_NONE = 0, NK_CAPF_PREP_SURFACE = 1 << 0, NK_CAPF_WATER_SOURCE = 1 << 1, NK_CAPF_HEAT = 1 << 2,
       NK_CAPF_WASHING = 1 << 3, NK_CAPF_TOILET = 1 << 4, NK_CAPF_SEATING = 1 << 5, NK_CAPF_FLAT_SURFACE = 1 << 6,
       NK_CAPF_SLEEPING = 1 << 7, NK_CAPF_COLD_STORAGE = 1 << 8, NK_CAPF_DISPLAY = 1 << 9, NK_CAPF_SELLING = 1 << 10 };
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
    NKP_CAP_SEWING,        // a sewing machine: one worker's station
    NKP_CAP_POWER,         // an electricity hookup (a camping's power post)
    NKP_CAP_END
};
enum { NKP_CELL_FAREGATE = NK_PROPOSED };                // a station's ticket barrier: passed both ways, with a ticket (navkit could make it a door locked to a ticket key set). A shop's
                                                         // one-way turnstile is navkit's own now: a CELL_DOOR with ONEWAY_N/E/S/W (pf_turnstile)
                                           // for every check except 'can you walk out without paying'
enum { NKP_MAT_BOARDS = NK_PROPOSED, NKP_MAT_ONEWAY, NKP_MAT_SLATS, NKP_MAT_SCREENED, NKP_MAT_PIPERAIL, NKP_MAT_END };   // screened: a lit glasshouse's glass with its blackout screen drawn   // pipe rail: the heating pipes a glasshouse's trolleys run on   // slats: a pen's slatted floor over the manure pit   // one-way glass: seen through from its dark side only (dark.h)   // boards: a vacant building's windows nailed shut (squat.h)
enum {
    NKP_FURN_WARDROBE = NK_PROPOSED, NKP_FURN_TV,
    NKP_FURN_BIKE_RACK, NKP_FURN_MAILBOX,
    NKP_FURN_CRATE, NKP_FURN_OVEN, NKP_FURN_FRYER,
    NKP_FURN_CHECKOUT, NKP_FURN_BELT, NKP_FURN_CHILLER, NKP_FURN_CART_BAY, NKP_FURN_BOTTLE_MACHINE,
    NKP_FURN_BEER_TAP, NKP_FURN_LOCKER,
    NKP_FURN_SEWING_MACHINE, NKP_FURN_CUTTING_TABLE, NKP_FURN_IRON, NKP_FURN_CLOTHES_RACK, NKP_FURN_MATTRESS,
    NKP_FURN_TENT, NKP_FURN_CAR, NKP_FURN_CAMP_STOVE, NKP_FURN_POWER_POST,
    NKP_FURN_INTAKE_DESK, NKP_FURN_TEA_URN,
    NKP_FURN_TICKET_MACHINE, NKP_FURN_BENCH, NKP_FURN_BIN, NKP_FURN_DEPARTURES,
    NKP_FURN_WELL, NKP_FURN_ALTAR, NKP_FURN_TROUGH,
    NKP_FURN_PORTER_DESK, NKP_FURN_COUCH, NKP_FURN_HOSPITAL_BED, NKP_FURN_OP_TABLE, NKP_FURN_SPIRITS,
    NKP_FURN_SAFE, NKP_FURN_DJ_BOOTH, NKP_FURN_BAR_COUNTER,
    NKP_FURN_LAMP, NKP_FURN_BENCH_ARMS, NKP_FURN_BUS_STOP,
    NKP_FURN_GAMING_TABLE, NKP_FURN_SLOT_MACHINE, NKP_FURN_OBSERVER,
    NKP_FURN_MILK_TANK, NKP_FURN_PUMP, NKP_FURN_CULVERT,
    NKP_FURN_SILO, NKP_FURN_CADAVER_BIN, NKP_FURN_MANURE_OUTLET,
    NKP_FURN_RAIL, NKP_FURN_STUNNER, NKP_FURN_SCALD_TANK, NKP_FURN_DEHAIRER, NKP_FURN_VET_STAND, NKP_FURN_CAMERA,
    NKP_FURN_GUTTER, NKP_FURN_HEAT_PIPE, NKP_FURN_GROW_LAMP, NKP_FURN_BOILER, NKP_FURN_BUFFER_TANK,
    NKP_FURN_WATER_MAIN,   // the street main's connection and meter: an endless supply intake (plumb.h), like navkit's tap
    NKP_FURN_END
};
#define NK_IS_PROPOSED(id) ((id) >= NK_PROPOSED)

static const char *nk_cell_name(int c) {
    static const char *n[] = { "wall","air","ladder up","ladder down","ladder","ramp N","ramp E",
        "ramp S","ramp W","sapling","trunk","branch","root","felled","leaves","bush","track",
        "platform","door","window","elevator","railing" };
    if (c == NKP_CELL_FAREGATE) return "FARE_GATE";
    return (c >= 0 && c < NK_CELL_TYPE_COUNT) ? n[c] : "?";
}
static const char *nk_mat_name(int m) {
    static const char *n[] = { "-","oak","pine","birch","willow","granite","sandstone","slate",
        "dirt","brick","iron","glass","clay","gravel","sand","peat","mud","cob","bedrock","concrete" };
    if (m == NKP_MAT_BOARDS) return "BOARDS";
    if (m == NKP_MAT_ONEWAY) return "ONE_WAY_GLASS";
    if (m == NKP_MAT_SLATS) return "SLATTED_FLOOR";
    if (m == NKP_MAT_SCREENED) return "SCREENED_GLASS";
    if (m == NKP_MAT_PIPERAIL) return "PIPE_RAIL";
    return (m >= 0 && m < NK_MAT_COUNT) ? n[m] : "?";
}
static const char *nk_furn_name(int f) {
    static const char *n[] = { "-","leaf pile","grass pile","plank bed","chair","toilet","table","tap","heat grate","fire barrel",
        "sink","double bed","fridge","desk","shelf","sofa","till","bath","shower","pit latrine" };
    static const char *p[] = { "WARDROBE","TV",
        "BIKE_RACK","MAILBOX","CRATE","OVEN","FRYER","CHECKOUT","BELT","CHILLER","CART_BAY",
        "BOTTLE_MACHINE","BEER_TAP","LOCKER","SEWING_MACHINE","CUTTING_TABLE","IRON","CLOTHES_RACK","MATTRESS","TENT","CAR","CAMP_STOVE","POWER_POST","INTAKE_DESK","TEA_URN","TICKET_MACHINE","BENCH","BIN","DEPARTURES","WELL","ALTAR","TROUGH","PORTER_DESK","COUCH","HOSPITAL_BED","OP_TABLE","SPIRITS_CABINET","SAFE","DJ_BOOTH","BAR_COUNTER","STREET_LAMP","BENCH_ARMRESTS","BUS_STOP_SIGN","GAMING_TABLE","SLOT_MACHINE","OBSERVER_POST","MILK_TANK","PUMP","CULVERT","FEED_SILO","CADAVER_BIN","MANURE_OUTLET","HOOK_RAIL","STUNNER","SCALD_TANK","DEHAIRER","VET_STAND","WELFARE_CAMERA","GROW_GUTTER","HEAT_PIPE","GROW_LAMP","CHP_BOILER","HEAT_BUFFER","WATER_MAIN" };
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
                                       c == NK_CELL_TREE_BRANCH || c == NK_CELL_TREE_LEAVES || c == NK_CELL_RAILING; }
static int nk_solid(int c)    { return c == NK_CELL_WALL || c == NK_CELL_WINDOW || c == NK_CELL_DOOR ||
                                       c == NK_CELL_TREE_TRUNK || c == NK_CELL_TREE_BRANCH; }
static int nk_is_ramp(int c)  { return c >= NK_CELL_RAMP_N && c <= NK_CELL_RAMP_W; }
static int nk_is_ladder(int c){ return c >= NK_CELL_LADDER_UP && c <= NK_CELL_LADDER_BOTH; }

// ---------- the prefab ----------
#define NB_W 128         // x, along the street (NbThing/NbPile store x as int8: 127 is the last cell)
#define NB_H 96          // y, away from the street (street side = high y); int8 y: < 128. (96: room for an L-shaped mall)
#define NB_Z 16          // navkit MAX_GRID_DEPTH
#define NB_MAXTHING 4096
#define NB_MAXROOM  4096
#define NB_MAXPILE  512
#define NB_FLOOR 1       // == navkit CELL_FLAG_HAS_FLOOR meaning (constructed floor)
#define NB_PUBLIC_HOURS 2  // a door the public may use in opening hours (a shop door). PROPOSED (city-1999)
#define NB_BLOCKED 4       // DERIVED cache, not exported: a blocking piece of furniture stands here (pf_finish)
#define NB_ESCAPE 8        // a door anyone can open from the inside without a key (a panic bar). PROPOSED
#define NB_STAFFREL 16     // a secure door the staff release centrally in a fire (a prison). PROPOSED
#define NB_ASSOC 32        // a door inmates may pass during association hours (cell, day room, yard). PROPOSED
#define NB_ESCALATOR 64    // this ramp is an escalator (one way, moving). PROPOSED: navkit walks it as a ramp both ways
#define NB_DRAWBRIDGE 128  // a bridge span that can be raised (a castle's). PROPOSED: raised = gone, the water below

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
    uint8_t water;       // navkit water level 0..7 (WATER_MAX_LEVEL) standing in this cell: a moat
    uint8_t farm;        // a field (navkit FarmCell): NB_TILLED + the crop sown (NK_CROP_*). On open ground at z 0
                         // (no NB_FLOOR) floorMat names the SOIL below (navkit's natural wall underneath; 0 = dirt)
    uint8_t pipe;        // PROPOSED: navkit's future pipeGrid byte (NKP_PIPE_*), design/nk-plumbing.md
    uint8_t oneway;      // navkit oneWayLayer (NK_ONEWAY_*): a ladder climbed one way, a door passed one way
} NbCell;
// the pipe byte (proposed to navkit 2026-11-24, flexible). FLOOR bits sit on the cell standing on that floor (z 0: the crawl space). Pipes of one network connect to their 4 neighbours in
// the same storey; STACK cells also connect up and down. A fixture is on a network if its own cell's floor or a
// neighbouring wall cell carries that network's bit.
enum {
    NKP_PIPE_FLOOR_SUPPLY = 1 << 0, NKP_PIPE_FLOOR_DRAIN = 1 << 1,   // in this cell's floor (at z 0: the crawl space)
    NKP_PIPE_WALL_SUPPLY  = 1 << 2, NKP_PIPE_WALL_DRAIN  = 1 << 3,   // in this wall cell
    NKP_PIPE_STACK        = 1 << 4,   // the wall pipes here also run to the STACK cell above and below
    NKP_PIPE_END          = 1 << 5,   // meets the outside: supply = an intake (the main), drain = an outlet (the sewer)
    NKP_PIPE_VALVE        = 1 << 6,   // a stopcock on the branches leaving this cell (a stack runs on through it)
    NKP_PIPE_VALVE_CLOSED = 1 << 7,   // ... and it is shut (state, for navkit's sim; generators lay them open)
};
#define NKP_PIPE_SUPPLY (NKP_PIPE_FLOOR_SUPPLY | NKP_PIPE_WALL_SUPPLY)
#define NKP_PIPE_DRAIN  (NKP_PIPE_FLOOR_DRAIN | NKP_PIPE_WALL_DRAIN)
#define NB_TILLED 0x80

enum { NB_FURN, NB_WS, NB_ANIMAL };   // NB_ANIMAL: a spawn point, type = NK_ANIMAL_* (navkit's animals are movers, not furniture)
typedef struct { uint8_t kind; uint16_t type; int8_t x, y, z; } NbThing;     // furniture or 1x1 workshop (type: 2 bytes: the proposed furniture runs past 255)
#define NB_TYPES 512   // every array indexed by a thing's type is this long
_Static_assert(NKP_FURN_END <= NB_TYPES, "a thing type past NB_TYPES: widen NB_TYPES");
typedef struct { int8_t x, y, z, w, h; int8_t nitem; int8_t item[4]; } NbPile;   // stockpile zone (navkit Stockpile);
                                                    // nitem 0 = takes anything, else SetStockpileFilter allows only item[]
// a multi-cell workshop (navkit CreateWorkshop at its template's top-left), with one bill and the
// hopper stockpile its crafter takes from (LinkStockpileToWorkshop); recipe = the bill's index
typedef struct { uint8_t type; int8_t x, y, z; int8_t recipe; int16_t hopper; } NbWorks;
typedef struct { int8_t x, y, z; uint8_t dir; } NbBelt;              // navkit PlaceBelt
// OPENING HOURS (proposed) for a door with NB_PUBLIC_HOURS: open from `open` to `close` o'clock, through
// midnight when open > close (a night shelter: 17 -> 9). A public door with no entry keeps shop hours 8-18.
typedef struct { int8_t x, y, z, open, close; } NbHours;

enum {  // intended room kinds: the generator's words, NOT navkit's (navkit has 6 room types)
    RK_NONE, RK_LIVING, RK_KITCHEN, RK_BEDROOM, RK_BATH, RK_WC, RK_HALL, RK_STORAGE, RK_BIKES,
    RK_LOBBY, RK_STAIR, RK_GALLERY, RK_BALCONY, RK_ROOF, RK_SHOP, RK_STOCK, RK_BAKEHOUSE, RK_GARDEN,
    RK_STAFF, RK_OFFICE, RK_CAFE, RK_PROKITCHEN, RK_TOILETS, RK_TERRACE, RK_WORKHALL, RK_CHANGING, RK_YARD, RK_SEWING, RK_CUTTING,
    RK_PITCH, RK_CARAVAN, RK_SANITARY, RK_DORM, RK_DINING, RK_CELL, RK_DAYROOM, RK_SLUIS, RK_VISIT, RK_CONTROL, RK_FIELD,
    RK_CONCOURSE, RK_PLATFORM, RK_BRIDGE, RK_TICKETS, RK_ARCADE, RK_SERVICE, RK_DOCK,
    RK_GREATHALL, RK_TOWER, RK_WALLWALK, RK_GATEHOUSE, RK_CHAPEL, RK_STABLE, RK_GUARD, RK_STREET, RK_NURSERY, RK_GYM, RK_LAUNDRY, RK_LIBRARY, RK_PLAYGROUND, RK_BUREAU, RK_SHOWROOM, RK_CLASSROOM, RK_CONSULT, RK_EXAM, RK_WAITING, RK_WARD, RK_THEATRE, RK_SLUICE, RK_TRANSFER, RK_RECOVERY, RK_FOYER, RK_LAWN, RK_PATH, RK_POND, RK_CLOAK, RK_COLD, RK_STOOP, RK_FIREESC, RK_GARAGE, RK_STUDY, RK_REPORT, RK_INTERVIEW, RK_CUSTODY, RK_CELLBLOCK, RK_ARMOURY, RK_POST, RK_BAR, RK_DANCE, RK_SMOKING, RK_LOUNGE, RK_UNDERPASS, RK_PARKING, RK_PAVEMENT, RK_GAMING, RK_CAGE, RK_COUNTROOM, RK_CATWALK, RK_OBSERVATION, RK_BARN, RK_DAIRY, RK_PASTURE, RK_ARABLE, RK_PUMPHOUSE, RK_MILL, RK_SOWPEN, RK_WEANERPEN, RK_FINISHPEN, RK_HYGIENE, RK_SCRUBBER, RK_LOADING, RK_LAIRAGE, RK_STUN, RK_SCALD, RK_EVISC, RK_CHILL, RK_CUTHALL, RK_DISPATCH, RK_ALLOTMENT, RK_GARDENSHED, RK_CLUBHOUSE, RK_GLASSHOUSE, RK_PACKING, RK_BOILER, RK_COUNT
};
static const char *rk_name(int k) {
    static const char *n[] = { "-","living","kitchen","bedroom","bathroom","wc","hall","storage",
        "bike shed","lobby","stairs","gallery","balcony","roof","shop","stockroom","bakehouse","garden","staff room","office","cafe","cafe kitchen","toilet lobby","terrace","work hall","changing room","yard","sewing room","cutting room","pitch","caravan","sanitary block","dormitory","dining hall","cell","day room","sally port","visiting room","control room","sports field","station hall","platform","footbridge","ticket office","arcade","service corridor","loading dock",
        "great hall","tower","wall walk","gate passage","chapel","stable","guard room","shopping street","nursery","gym","laundry","library","playground","office floor","showroom","classroom","consulting room","treatment room","waiting room","patient room","operating theatre","sluice room","patient transfer","recovery","entrance hall","lawn","path","pond","cloakroom","cold store","stoop","fire escape","garage","study","report room","interview room","custody desk","cell corridor","weapons room","guard post","bar room","dance floor","smoking room","lounge","underpass","parking","pavement","gaming floor","cage","count room","catwalk","observation room","barn","milk room","pasture","arable field","pumping station","windmill","sow pen","weaner pen","finishing pen","hygiene lock","air scrubber","loading bay", "lairage pen", "stunning", "scald hall", "evisceration hall", "chiller", "cutting hall", "dispatch", "allotment garden", "garden shed", "clubhouse", "glasshouse", "packing hall", "boiler house" };
    return (k >= 0 && k < RK_COUNT) ? n[k] : "?";
}
static int rk_outdoor(int k) { return k == RK_GALLERY || k == RK_BALCONY || k == RK_ROOF || k == RK_GARDEN || k == RK_TERRACE || k == RK_YARD || k == RK_PITCH || k == RK_FIELD || k == RK_PLATFORM || k == RK_WALLWALK || k == RK_GATEHOUSE || k == RK_PLAYGROUND || k == RK_LAWN || k == RK_PATH || k == RK_POND || k == RK_STOOP || k == RK_FIREESC || k == RK_UNDERPASS || k == RK_PARKING || k == RK_PAVEMENT || k == RK_PASTURE || k == RK_ARABLE; }
static int rk_open(int k)    { return k == RK_PITCH; }   // someone's, but no door: trespass checks skip it (its caravan locks)
// rooms goods may be carried through on a delivery (never an office, a corridor or a shop floor)
static int rk_goods(int k)   { return k == RK_STOCK || k == RK_BAKEHOUSE || k == RK_WORKHALL || k == RK_GARDEN || k == RK_YARD || k == RK_PROKITCHEN || k == RK_CUTTING || k == RK_SERVICE || k == RK_DOCK || k == RK_PATH || k == RK_COLD; }   // (a park path: public, but a van may use it)
static int rk_workplace(int k) { return k == RK_SEWING || k == RK_CUTTING || k == RK_WORKHALL || k == RK_BUREAU; }   // where people work all day: workplace norms apply
static int rk_work(int k)    { return k == RK_SHOP || k == RK_STOCK || k == RK_BAKEHOUSE || k == RK_STAFF || k == RK_OFFICE ||
                                     k == RK_CAFE || k == RK_PROKITCHEN || k == RK_TOILETS || k == RK_TERRACE ||
                                     k == RK_WORKHALL || k == RK_CHANGING || k == RK_YARD || k == RK_SEWING || k == RK_CUTTING ||
                                     k == RK_DORM || k == RK_DINING || k == RK_CELL || k == RK_DAYROOM || k == RK_SLUIS ||
                                     k == RK_VISIT || k == RK_CONTROL || k == RK_FIELD || k == RK_CONCOURSE || k == RK_PLATFORM ||
                                     k == RK_BRIDGE || k == RK_TICKETS || k == RK_ARCADE || k == RK_SERVICE || k == RK_DOCK ||
                                     k == RK_GREATHALL || k == RK_TOWER || k == RK_WALLWALK || k == RK_GATEHOUSE || k == RK_CHAPEL || k == RK_STABLE || k == RK_GUARD || k == RK_STREET || k == RK_NURSERY || k == RK_GYM || k == RK_LAUNDRY || k == RK_LIBRARY || k == RK_PLAYGROUND || k == RK_BUREAU || k == RK_SHOWROOM || k == RK_CLASSROOM || k == RK_CONSULT || k == RK_EXAM || k == RK_WAITING || k == RK_WARD || k == RK_THEATRE || k == RK_SLUICE || k == RK_TRANSFER || k == RK_RECOVERY || k == RK_FOYER || k == RK_LAWN || k == RK_PATH || k == RK_POND || k == RK_CLOAK || k == RK_COLD || k == RK_REPORT || k == RK_INTERVIEW || k == RK_CUSTODY || k == RK_CELLBLOCK || k == RK_ARMOURY || k == RK_POST || k == RK_BAR || k == RK_DANCE || k == RK_SMOKING || k == RK_LOUNGE || k == RK_UNDERPASS || k == RK_PARKING || k == RK_PAVEMENT || k == RK_GAMING || k == RK_CAGE || k == RK_COUNTROOM || k == RK_CATWALK || k == RK_OBSERVATION || k == RK_BARN || k == RK_DAIRY || k == RK_PASTURE || k == RK_ARABLE || k == RK_PUMPHOUSE || k == RK_MILL || k == RK_SOWPEN || k == RK_WEANERPEN || k == RK_FINISHPEN || k == RK_HYGIENE || k == RK_SCRUBBER || k == RK_LOADING || k == RK_LAIRAGE || k == RK_STUN || k == RK_SCALD || k == RK_EVISC || k == RK_CHILL || k == RK_CUTHALL || k == RK_DISPATCH || k == RK_ALLOTMENT || k == RK_GARDENSHED || k == RK_CLUBHOUSE || k == RK_GLASSHOUSE || k == RK_PACKING || k == RK_BOILER; }   // not part of a home

// unit = the household it belongs to (0 = the building's common parts); pub = open to the public
typedef struct { uint8_t kind, pub, grp, who; int16_t unit; int8_t z; int16_t cells; } NbRoom;   // grp: whose group a shared room serves
enum { WHO_ANY, WHO_MEN, WHO_WOMEN };   // NbRoom.who: a room for one side only (a shelter's wings)

enum { SHOP_GROCER, SHOP_BAKER, SHOP_GREENGROCER, SHOP_SNACKBAR, SHOP_SUPERMARKET, SHOP_CAFE, SHOP_FACTORY, SHOP_ATELIER, SHOP_CAMPING, SHOP_SHELTER, SHOP_PRISON, SHOP_STATION,
       SHOP_MALL, SHOP_FASHION, SHOP_SHOES, SHOP_ELECTRONICS, SHOP_BOOKS, SHOP_DRUGSTORE, SHOP_JEWELLER, SHOP_DEPT, SHOP_CASTLE, SHOP_KINDERGARTEN, SHOP_FKITCHEN, SHOP_FIRM, SHOP_OFFICES, SHOP_SCHOOL, SHOP_GP, SHOP_PHARMACY, SHOP_HOSPITAL, SHOP_PARK, SHOP_NIGHTSHOP, SHOP_RESTAURANT, SHOP_POLICE, SHOP_BAR, SHOP_COFFEESHOP, SHOP_CASINO, SHOP_PIGFARM, SHOP_SLAUGHTER, SHOP_GROWER, SHOP_COUNT };
static int shop_horeca(int k) { return k == SHOP_SNACKBAR || k == SHOP_CAFE || k == SHOP_SHELTER || k == SHOP_RESTAURANT || k == SHOP_BAR; }
static int shop_sleeps(int k) { return k == SHOP_SHELTER || k == SHOP_PRISON || k == SHOP_CASTLE || k == SHOP_HOSPITAL; }   // sleeping is what this business is for   // serve to eat/drink there, not goods to take
static const char *shop_name(int k) { static const char *n[] = { "grocer", "bakery", "greengrocer", "snack bar", "supermarket", "cafe", "factory", "garment atelier", "camping", "night shelter", "prison", "station",
        "mall", "clothes shop", "shoe shop", "electronics", "bookshop", "drugstore", "jeweller", "department store", "castle", "kindergarten", "factory-kitchen", "firm", "business building", "primary school", "GP practice", "pharmacy", "hospital", "park", "night shop", "restaurant", "police station", "bar", "coffeeshop", "casino", "pig farm", "slaughterhouse", "grower" }; return (k >= 0 && k < SHOP_COUNT) ? n[k] : "?"; }

// navkit's FurnitureDef has a `blocking` field (furniture.c: "a blocking cell would drop out of its
// room"); none of its own furniture uses it yet. A shelf, a checkout, a belt DO block: you walk round
// them, not over them. Which proposed things block:
static int nb_blocking(int kind, int type) {
    if (kind != NB_FURN) return 0;   // workshops: their tiles are walkable 'X' work tiles
    return type == NK_FURN_SHELF || type == NKP_FURN_CRATE || type == NKP_FURN_CHECKOUT || type == NKP_FURN_BELT ||
           type == NKP_FURN_CHILLER || type == NKP_FURN_CART_BAY || type == NKP_FURN_BOTTLE_MACHINE ||
           type == NKP_FURN_SEWING_MACHINE || type == NKP_FURN_CUTTING_TABLE || type == NKP_FURN_CLOTHES_RACK ||
           type == NKP_FURN_TENT || type == NKP_FURN_CAR || type == NKP_FURN_INTAKE_DESK ||
           type == NKP_FURN_WELL || type == NKP_FURN_ALTAR || type == NKP_FURN_TROUGH || type == NKP_FURN_PORTER_DESK || type == NKP_FURN_SPIRITS || type == NKP_FURN_SAFE || type == NKP_FURN_DJ_BOOTH || type == NKP_FURN_BAR_COUNTER || type == NKP_FURN_GAMING_TABLE || type == NKP_FURN_SLOT_MACHINE || type == NKP_FURN_MILK_TANK || type == NKP_FURN_PUMP || type == NKP_FURN_SILO || type == NKP_FURN_CADAVER_BIN || type == NKP_FURN_STUNNER || type == NKP_FURN_SCALD_TANK || type == NKP_FURN_DEHAIRER || type == NKP_FURN_GUTTER || type == NKP_FURN_BOILER || type == NKP_FURN_BUFFER_TANK;
}

typedef struct {
    int w, h, d;                      // used extent (<= NB_W/H/Z)
    NbCell c[NB_Z][NB_H][NB_W];
    NbThing thing[NB_MAXTHING]; int nthing;
    NbPile pile[NB_MAXPILE];    int npile;
    NbWorks works[64];          int nworks;
    NbBelt belt[1024];          int nbelt;
    NbHours hours[64];          int nhours;
    NbRoom room[NB_MAXROOM];    int nroom;   // room[0] unused
    int nunit, ndwell;                // units (dwellings) and how many are on dwelling floors
    uint8_t unitPeople[512];          // residents per unit (1-based), so navkit can spawn the household
    uint8_t unitShop[512];            // 0 = a home; else SHOP_* + 1: this household runs a shop here
    uint8_t unitGroup[512];           // which group key the household holds (NB_BLDKEY + group); 0 by default
    uint8_t unitCamp[512];            // 1 = campers on a pitch: judged by camp.h, not as a home
    int entX, entY;                   // street entrance cell at z 0 (reachability seed)
    uint8_t upDeliver;                // 1 = the shops are stocked up a goods lift (a building's shopping street): nb_unite judges it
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
// a one-way door (navkit: CELL_DOOR + ONEWAY_N/E/S/W, SetDoorOneWay): passed in direction dir only, a shop's turnstile
static void pf_turnstile(Prefab *p, int x, int y, int z, int dir, int room) {
    if (!pf_in(p, x, y, z)) return;
    pf_door(p, x, y, z, 0, 0);
    NbCell *c = pf_at(p, x, y, z); c->wallMat = NK_MAT_IRON; c->oneway = dir; c->room = room;
}
static int pf_oneway_door(const NbCell *c) { return c->cell == NK_CELL_DOOR && c->oneway >= NK_ONEWAY_N && c->oneway <= NK_ONEWAY_W; }
static int pf_thing(Prefab *p, int kind, int type, int x, int y, int z) {
    if (p->nthing >= NB_MAXTHING) return -1;
    p->thing[p->nthing] = (NbThing){ kind, type, x, y, z };
    return p->nthing++;
}
static int pf_thing_at(const Prefab *p, int x, int y, int z) {
    for (int i = 0; i < p->nthing; i++) if (p->thing[i].x == x && p->thing[i].y == y && p->thing[i].z == z) return i;
    return -1;
}

// navkit IsCellWalkableAtEx (cell_defs.h), minus fog and ice (a fresh stamp has none).
// Outside the prefab: z 0 is ground (navkit's implicit bedrock), above that is open air.
#define NB_WATER_BLOCKS 4   // navkit WATER_BLOCKS_MOVEMENT: wade through 1-3, never through 4+ (a ditch, a moat)
static int pf_walkable(const Prefab *p, int x, int y, int z) {
    if (z < 0 || z >= p->d) return 0;
    if (x < 0 || y < 0 || x >= p->w || y >= p->h) return z == 0;
    const NbCell *c = &p->c[z][y][x];
    if (nk_blocks(c->cell) || (c->flags & NB_BLOCKED)) return 0;
    if (c->water >= NB_WATER_BLOCKS) return 0;
    if (nk_is_ladder(c->cell) || c->cell == NK_CELL_ELEVATOR || nk_is_ramp(c->cell)) return 1;
    if (c->cell == NK_CELL_DOOR) return 1;
    if (nk_solid(c->cell)) return 0;
    if (c->flags & NB_FLOOR) return 1;
    if (z == 0) return 1;
    return nk_solid(p->c[z - 1][y][x].cell);
}

// navkit NavCanEnterFrom / CanStepAcrossRamps (4a82460d): a ramp is entered and left only through its two
// ends, never across its sides. For a step on one level that means: on or off a ramp only at its LOW end
// (the high end is the cell one level up, handled by the walkers' climb).
static int pf_ramp_low(int c, int x, int y, int *lx, int *ly) {
    if (!nk_is_ramp(c)) return 0;
    *lx = x - (c == NK_CELL_RAMP_E) + (c == NK_CELL_RAMP_W); *ly = y - (c == NK_CELL_RAMP_S) + (c == NK_CELL_RAMP_N); return 1;
}
static int pf_step_ok(const Prefab *p, int x, int y, int z, int nx, int ny) {
    int lx, ly;
    // navkit one-way doors: steps into or out of one go its way only (N = y-1)
    for (int k = 0; k < 2; k++) { int cx = k ? nx : x, cy = k ? ny : y;
        if (!pf_in(p, cx, cy, z) || !pf_oneway_door(&p->c[z][cy][cx])) continue;
        int o = p->c[z][cy][cx].oneway, wx = (o == NK_ONEWAY_E) - (o == NK_ONEWAY_W), wy = (o == NK_ONEWAY_S) - (o == NK_ONEWAY_N);
        if (nx - x != wx || ny - y != wy) return 0; }
    if (pf_in(p, x, y, z) && pf_ramp_low(p->c[z][y][x].cell, x, y, &lx, &ly) && (nx != lx || ny != ly)) return 0;
    if (pf_in(p, nx, ny, z) && pf_ramp_low(p->c[z][ny][nx].cell, nx, ny, &lx, &ly) && (x != lx || y != ly)) return 0;
    return 1;
}
// one level of a switchback stair in a stair room st: vertical (horiz 0) cols sx, sx+1 at row sy+2; or
// horizontal (horiz 1) rows sy, sy+1 at col sx+2. z < top climbs to z+1; z >= 1 opens the hole above the last ramp
static void pf_stair(Prefab *p, int sx, int sy, int horiz, int z, int top, int st) {
    int ax = horiz ? sx + 2 : sx, ay = horiz ? sy : sy + 2, bx = horiz ? sx + 2 : sx + 1, by = horiz ? sy + 1 : sy + 2;
    if (z >= 1) { int e = (z - 1) % 2 == 0; NbCell *c = pf_at(p, e ? ax : bx, e ? ay : by, z); c->flags &= ~NB_FLOOR; c->room = 0; }
    if (z < top) {
        int e = z % 2 == 0, rx = e ? ax : bx, ry = e ? ay : by;
        pf_set(p, rx, ry, z, horiz ? (e ? NK_CELL_RAMP_E : NK_CELL_RAMP_W) : (e ? NK_CELL_RAMP_N : NK_CELL_RAMP_S), NK_MAT_CONCRETE);
        pf_at(p, rx, ry, z)->room = st;
    }
}
// VARIATION: a generator draws its structural choices from the seed and writes them here, short and
// comma-separated, so the bench can say why this one looks different. nb_vary = 0 builds the
// reference layout (the sabotage tests poke known coordinates).
static int nb_vary = 1;
static char nb_genome[256]; static int nb_gn;
static void nb_gen_reset(void) { nb_genome[0] = 0; nb_gn = 0; }
#define NB_GEN(...) (nb_gn += snprintf(nb_genome + nb_gn, nb_gn < (int)sizeof nb_genome ? sizeof nb_genome - nb_gn : 0, __VA_ARGS__), \
                     nb_gn = nb_gn < (int)sizeof nb_genome ? nb_gn : (int)sizeof nb_genome - 1)
static int nb_hour = -1;   // the clock the access walks use: -1 = "in opening hours" (every public door open)
static int pf_public_open(const Prefab *p, int x, int y, int z) {
    if (nb_hour < 0) return 1;
    int o = 8, c = 18;
    for (int i = 0; i < p->nhours; i++) if (p->hours[i].x == x && p->hours[i].y == y && p->hours[i].z == z) { o = p->hours[i].open; c = p->hours[i].close; }
    return o < c ? (nb_hour >= o && nb_hour < c) : (nb_hour >= o || nb_hour < c);
}
// copy prefab `s` into `d` at (ox, oy), turned a quarter (rot 1: s's street side, +y, faces d's +x), a half
// (rot 2: it faces -y) or not (rot 0). Rooms and households are appended (ids renumbered, door locks with them; group keys
// stay); ramps, things, stockpiles and opening hours turn with it. Workshops and belts only unturned.
// pf_blit_umap / pf_blit_rmap (optional, reset after each blit): a source unit or room mapped to an
// EXISTING one in d (non-zero) merges into it instead of being appended (an L-shaped mall: one landlord,
// one arcade).
static const int *pf_blit_umap, *pf_blit_rmap;
static int pf_blit_goff;   // (optional) added to every group: its households', its rooms', its group-key locks (several blocks in one district)
static void pf_blit(Prefab *d, const Prefab *s, int ox, int oy, int rot) {
    static int um[512], rm[NB_MAXROOM];
    for (int u = 1; u <= s->nunit && u < 512; u++) {
        if (pf_blit_umap && pf_blit_umap[u]) { um[u] = pf_blit_umap[u]; continue; }
        int k = d->nunit < 511 ? ++d->nunit : d->nunit; um[u] = k;
        d->unitPeople[k] = s->unitPeople[u]; d->unitShop[k] = s->unitShop[u]; d->unitGroup[k] = s->unitGroup[u] + pf_blit_goff; d->unitCamp[k] = s->unitCamp[u];
    }
    for (int r = 1; r < s->nroom; r++) {
        if (pf_blit_rmap && pf_blit_rmap[r]) { rm[r] = pf_blit_rmap[r]; continue; }
        if (d->nroom >= NB_MAXROOM) { rm[r] = 0; continue; }
        NbRoom R = s->room[r]; if (R.unit > 0 && R.unit < 512) R.unit = um[R.unit];
        R.grp += pf_blit_goff;
        rm[r] = d->nroom; d->room[d->nroom++] = R;
    }
#define BL_X(x, y) (rot == 2 ? ox + s->w - 1 - (x) : rot ? ox + (y) : ox + (x))
#define BL_Y(x, y) (rot == 2 ? oy + s->h - 1 - (y) : rot ? oy + s->w - 1 - (x) : oy + (y))
    for (int z = 0; z < s->d && z < d->d; z++) for (int y = 0; y < s->h; y++) for (int x = 0; x < s->w; x++) {
        int dx = BL_X(x, y), dy = BL_Y(x, y); if (!pf_in(d, dx, dy, z)) continue;
        NbCell c = s->c[z][y][x];
        if (c.room) c.room = rm[c.room];
        if (c.cell == NK_CELL_DOOR && c.lock > 0 && c.lock < NB_BLDKEY && c.lock < 512) c.lock = um[c.lock];
        else if (c.cell == NK_CELL_DOOR && c.lock >= NB_BLDKEY) c.lock += pf_blit_goff;
        if (rot == 1 && nk_is_ramp(c.cell)) { static const uint8_t T[4] = { NK_CELL_RAMP_W, NK_CELL_RAMP_N, NK_CELL_RAMP_E, NK_CELL_RAMP_S };
            c.cell = T[c.cell - NK_CELL_RAMP_N]; }
        if (rot == 2 && nk_is_ramp(c.cell)) { static const uint8_t T[4] = { NK_CELL_RAMP_S, NK_CELL_RAMP_W, NK_CELL_RAMP_N, NK_CELL_RAMP_E };
            c.cell = T[c.cell - NK_CELL_RAMP_N]; }
        d->c[z][dy][dx] = c;
    }
    d->ndwell += s->ndwell;
    for (int i = 0; i < s->nthing && d->nthing < NB_MAXTHING; i++) { NbThing t = s->thing[i]; int x = t.x, y = t.y; t.x = BL_X(x, y); t.y = BL_Y(x, y); d->thing[d->nthing++] = t; }
    for (int i = 0; i < s->npile && d->npile < NB_MAXPILE; i++) { NbPile P = s->pile[i];
        if (rot == 1) { int x = P.x, y = P.y, w = P.w, h = P.h; P.x = ox + y; P.y = oy + s->w - (x + w); P.w = h; P.h = w; }
        else if (rot == 2) { P.x = ox + s->w - (P.x + P.w); P.y = oy + s->h - (P.y + P.h); } else { P.x += ox; P.y += oy; }
        d->pile[d->npile++] = P; }
    for (int i = 0; i < s->nhours && d->nhours < 64; i++) { NbHours H = s->hours[i]; int x = H.x, y = H.y; H.x = BL_X(x, y); H.y = BL_Y(x, y); d->hours[d->nhours++] = H; }
    if (!rot) { for (int i = 0; i < s->nworks && d->nworks < 64; i++) { NbWorks w = s->works[i]; w.x += ox; w.y += oy; d->works[d->nworks++] = w; }
                for (int i = 0; i < s->nbelt && d->nbelt < 1024; i++) { NbBelt b = s->belt[i]; b.x += ox; b.y += oy; d->belt[d->nbelt++] = b; } }
#undef BL_X
#undef BL_Y
    pf_blit_umap = pf_blit_rmap = 0; pf_blit_goff = 0;
}
// a flat roof over every indoor room (and the walls round it) that has nothing above it yet. navkit
// calls a room with less than half of it under cover OUTDOORS (rooms.c, 2e16c42e), so an indoor room
// needs something over it. Outdoor kinds (yard, garden, pitch...) stay open. Needs a free level on top.
static void pf_roof_indoor(Prefab *p, int mat) {
    for (int z = p->d - 2; z >= 0; z--) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) {
        int r = p->c[z][y][x].room;
        if (!r || rk_outdoor(p->room[r].kind)) continue;
        int open = 1;
        for (int zz = z + 1; zz < p->d && open; zz++) { const NbCell *a = &p->c[zz][y][x]; open = a->cell == NK_CELL_AIR && !(a->flags & NB_FLOOR); }
        if (!open) continue;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            int X = x + dx, Y = y + dy;
            if (X < 0 || Y < 0 || X >= p->w || Y >= p->h) continue;
            const NbCell *b = &p->c[z][Y][X];
            if ((dx || dy) && (b->cell == NK_CELL_AIR || b->cell == NK_CELL_RAILING)) continue;   // the roof covers the room and its walls, no further
            NbCell *a = &p->c[z + 1][Y][X];
            if (a->cell != NK_CELL_AIR || a->room || (a->flags & NB_FLOOR)) continue;
            a->flags |= NB_FLOOR; a->floorMat = mat;
        }
    }
}
// call when a generator is done: caches which cells hold blocking furniture (NB_BLOCKED)
static void pf_finish(Prefab *p) {
    for (int z = 0; z < p->d; z++) for (int y = 0; y < p->h; y++) for (int x = 0; x < p->w; x++) p->c[z][y][x].flags &= ~NB_BLOCKED;
    for (int i = 0; i < p->nthing; i++) {
        const NbThing *t = &p->thing[i];
        if (nb_blocking(t->kind, t->type) && pf_in(p, t->x, t->y, t->z)) p->c[t->z][t->y][t->x].flags |= NB_BLOCKED;
    }
    for (int i = 0; i < p->nworks; i++) {   // a workshop's '#' machinery tiles (navkit CELL_FLAG_WORKSHOP_BLOCK)
        const NbWorks *w = &p->works[i]; const NkWsTemplate *T = &NK_WS_TEMPLATE[w->type];
        for (int ty = 0; ty < T->h; ty++) for (int tx = 0; tx < T->w; tx++)
            if (nk_ws_tile(w->type, tx, ty) == '#' && pf_in(p, w->x + tx, w->y + ty, w->z)) p->c[w->z][w->y + ty][w->x + tx].flags |= NB_BLOCKED;
    }
}
// which workshop (index) has a tile on this cell, or -1; *tile gets its template char
static int pf_works_at(const Prefab *p, int x, int y, int z, char *tile) {
    for (int i = 0; i < p->nworks; i++) {
        const NbWorks *w = &p->works[i]; const NkWsTemplate *T = &NK_WS_TEMPLATE[w->type];
        if (w->z == z && x >= w->x && y >= w->y && x < w->x + T->w && y < w->y + T->h) {
            if (tile) *tile = nk_ws_tile(w->type, x - w->x, y - w->y);
            return i;
        }
    }
    return -1;
}
static int pf_belt_at(const Prefab *p, int x, int y, int z) {
    for (int i = 0; i < p->nbelt; i++) if (p->belt[i].x == x && p->belt[i].y == y && p->belt[i].z == z) return i;
    return -1;
}
static int pf_pile_at(const Prefab *p, int x, int y, int z) {
    for (int i = 0; i < p->npile; i++) { const NbPile *s = &p->pile[i];
        if (s->z == z && x >= s->x && y >= s->y && x < s->x + s->w && y < s->y + s->h) return i; }
    return -1;
}
static int pf_pile_takes(const NbPile *s, int item) {
    if (!s->nitem) return 1;
    for (int k = 0; k < s->nitem; k++) if (s->item[k] == item) return 1;
    return 0;
}

// tiny deterministic RNG (splitmix64), so a seed is a building forever
typedef struct { uint64_t s; } NbRng;
static uint32_t nb_rand(NbRng *r) {
    uint64_t z = (r->s += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return (uint32_t)((z ^ (z >> 31)) >> 32);
}
static int nb_rnd(NbRng *r, int n) { return n > 0 ? (int)(nb_rand(r) % (uint32_t)n) : 0; }
static int nb_pick(NbRng *r, int n) { return nb_vary ? nb_rnd(r, n) : 0; }   // a structural choice: 0 = the reference layout
#endif
