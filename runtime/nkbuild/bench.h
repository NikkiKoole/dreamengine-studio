// nkbuild/bench.h — the BENCH the nk carts share (nk-build: the city; nk-land: the land): the map with its
// overlays (plan, navkit's verdict, navkit's rooms, reach, access, night), the top bar of kinds, the hover
// line, the verdict panel with every norm set's line, the legend, the seed sweep's failure test, and the
// scores. NOT shelf: cart-land drawing (studio.h, ui.h) over runtime/nkbuild's checks.
//
// The including cart defines first: its generator headers, then NKINDS, KIND_NAME[], BAR_ORDER[], bkind (and
// BAR_ROW if not 18), and these hooks (each an expression over its own kinds and lots):
//   BN_KHR_AXIS    the panel block's axis grid for nb_khrushch (-1: none)
//   BN_FLATS       the hover line calls units flats (and lists the galerij's households)
//   BN_LOCK_LOT    a lock's holder is a lot, not a flat
//   BN_ROUTE_FAIL  a generator's own route check failed (the factory's belts, the factory-kitchen's)
//   BN_STRICT      a broken norm fails the sweep (0 for a deliberate sweatshop, a crowded kommunalka...)
// and after including it: cart_rebuild() (build, then bn_score()), cart_sweep(), cart_lot_panel(x, y) (the
// panel's first column); its update() ends in bn_update_common(), its draw() calls bn_draw().
#ifndef NKBUILD_BENCH_H
#define NKBUILD_BENCH_H
#include "norms.h"
#include "flow.h"
#include "dark.h"
#include "squat.h"
#include "public.h"
#include "casino.h"
#include "plumb.h"
#include "camping.h"   // (the hover line names a camping's pitches)

#define TB   42     // the top bar: two rows of building-kind icons, what you are looking at
#ifndef BAR_ROW
#define BAR_ROW 18 // icons a row
#endif
#define MAPH 176   // the map runs from TB down to here
static Prefab pf;
static NbScore score;
static NbHomeScore homes;
static NbAccessScore access;
static NbFlowScore flow;
static NbNormScore norms;
static NbCampScore camps;
static NbShelterScore shelt;
static NbPrisonScore prisn;
static NbStationScore stn;
static NbMallScore mallS;
static NbCastleScore castS;
static NbUniteScore uniS;
static NbKommScore kommS;
static NbDomScore domS;
static NbKhrScore khrS;
static NbMicroScore microS;
static NbFkScore fkS;
static NbOfficeScore offS;
static NbSchoolScore schS;
static NbGpScore gpS;
static NbHospScore hosS;
static NbParkScore parkS;
static NbPlumbScore plumbS;   // the pipes (plumb.h): judged when a building lays any
static NbNightScore nightS;
static NbRestScore restS;
static NbBrownScore brownS;
static NbVillaScore villaS;
static NbPoliceScore polS;
static NbBarScore barS;
static NbCoffeeScore cofS;
static NbPublicScore pubS;
static NbCasinoScore casS;
static int pzSleep[PZ_COUNT], pzHide[PZ_COUNT];
static int vacancy = 0;     // V: the building as it is, vacant, broken into, squatted, anti-kraak (squat.h)
static NbSquatScore sqS;
static int backSeen = -1;   // the coffeeshop's back door at night: overlooked by a lit window?
static NbDarkScore darkS;   // the second reading: the building at night
static int level = 1, overlay = 0, zoom = 0, legend = 1;
static float panX = 0, panY = 0;
static int seedsTried, seedsBuggy, seedsWorst;
static const char *OVL[] = { "plan", "navkit verdict", "navkit rooms", "reach", "access", "night", "pipes" };
#define NOVL 7

static char genome[256];   // what the seed chose for the building on show (the sweep overwrites nb_genome)
static void cart_rebuild(void); static void cart_sweep(void); static void cart_lot_panel(int x, int y); static int cart_norm_lines(int x, int y);
// every norm set's score for the prefab just built (and the vacancy, the night, the wishlist)
static void bn_score(void) {
    nb_vacate(&pf, vacancy);
    sqS = nb_squat(&pf);
    snprintf(genome, sizeof genome, "%s", nb_genome);
    score = nb_judge(&pf);
    homes = nb_homes(&pf);
    access = nb_access(&pf);
    flow = nb_flow(&pf);
    norms = nb_norms(&pf);
    camps = nb_camp(&pf);
    shelt = nb_shelter(&pf);
    prisn = nb_prison(&pf);
    stn = nb_station(&pf);
    mallS = nb_mall(&pf);
    castS = nb_castle(&pf);
    uniS = nb_unite(&pf);
    kommS = nb_kommunalka(&pf);
    domS = nb_domkommuna(&pf);
    khrS = nb_khrushch(&pf, BN_KHR_AXIS);
    microS = nb_microrayon(&pf);
    fkS = nb_fkitchen(&pf);
    offS = nb_office(&pf);
    schS = nb_school(&pf);
    gpS = nb_gp(&pf);
    hosS = nb_hospital(&pf);
    parkS = nb_park(&pf);
    plumbS = nb_plumb(&pf);
    nightS = nb_nightshop(&pf);
    restS = nb_restaurant(&pf);
    brownS = nb_brownstone(&pf);
    villaS = nb_villa(&pf);
    polS = nb_police(&pf);
    barS = nb_bar(&pf);
    cofS = nb_coffeeshop(&pf);
    casS = nb_casino(&pf);
    pubS = nb_public(&pf);   // (it reads the night itself: run before the dark map the cart draws)
    darkS = nb_dark(&pf);
    if (pubS.places) pu_tally(&pf, pzSleep, pzHide);
    backSeen = -1;   // the coffeeshop's back door: the alley cell outside its stockroom's street-less door
    if (cofS.shops) for (int y = 0; y < pf.h; y++) for (int x = 0; x < pf.w; x++) { if (pf.c[0][y][x].cell != NK_CELL_DOOR) continue;
        int st = 0, out = -1; static const int dx[] = { 1, -1, 0, 0 }, dy[] = { 0, 0, 1, -1 };
        for (int d = 0; d < 4; d++) { int nx = x + dx[d], ny = y + dy[d]; if (!pf_in(&pf, nx, ny, 0)) continue; int r = pf.c[0][ny][nx].room;
            if (r && pf.room[r].kind == RK_STOCK) st = 1; if (!r && pf.c[0][ny][nx].cell == NK_CELL_AIR) out = ny * NB_W + nx; }
        if (st && out >= 0) backSeen = (nb_darkmap[0][out / NB_W][out % NB_W] & DK_WATCHED) != 0; }
    nb_wishlist(&pf);
    nb_wish_caps(&pf);
    if (level >= pf.d) level = pf.d - 1;
}
// the sweep's verdict on one seed: a bug, a check that failed, or (BN_STRICT) a broken norm
static int bn_fails(Prefab *T) {
    NbScore sc = nb_judge(T);
    NbHomeScore hs = nb_homes(T);
    NbAccessScore as = nb_access(T);
    NbFlowScore fs = nb_flow(T);
    int fail = sc.bug || sc.unitsReach < sc.units || sc.unitsStairs < sc.units || as.strangerRooms || as.groupLeaks || as.neighbourRooms || as.unitsHome < as.units;
    for (int c = 0; c < HC_COUNT; c++) fail |= hs.can[c] < hs.flats;
    for (int c = 0; c < SC_COUNT; c++) if (c != SC_STAFF) fail |= as.can[c] < as.need[c];   // staff welfare is a norm, not a bug
    for (int c = 0; c < FC_COUNT; c++) fail |= fs.can[c] < fs.need[c];
    fail |= BN_ROUTE_FAIL;
    if (BN_STRICT) {   // a broken norm is a failure too, except where it's deliberate
        NbNormScore ns = nb_norms(T); NbCampScore cs = nb_camp(T); NbShelterScore ss = nb_shelter(T);
        for (int c = 0; c < SH_COUNT; c++) fail |= ss.can[c] < ss.need[c];
        NbPrisonScore ps = nb_prison(T); for (int c = 0; c < PR_COUNT; c++) fail |= ps.can[c] < ps.need[c];
        NbStationScore ts = nb_station(T); for (int c = 0; c < ST_COUNT; c++) fail |= ts.can[c] < ts.need[c];
        NbMallScore ms = nb_mall(T); for (int c = 0; c < ML_COUNT; c++) fail |= ms.can[c] < ms.need[c];
        NbCastleScore xs = nb_castle(T); for (int c = 0; c < CS_COUNT; c++) fail |= xs.can[c] < xs.need[c];
        NbUniteScore us = nb_unite(T); for (int c = 0; c < UN_COUNT; c++) fail |= us.can[c] < us.need[c];
        NbKommScore ks = nb_kommunalka(T); for (int c = 0; c < KM_COUNT; c++) fail |= ks.can[c] < ks.need[c];
        NbDomScore ds = nb_domkommuna(T); for (int c = 0; c < DK_COUNT; c++) fail |= ds.can[c] < ds.need[c];
        NbKhrScore hs = nb_khrushch(T, BN_KHR_AXIS); for (int c = 0; c < KN_COUNT; c++) fail |= hs.can[c] < hs.need[c];
        NbMicroScore mrs = nb_microrayon(T); for (int c = 0; c < MR_COUNT; c++) fail |= mrs.can[c] < mrs.need[c];
        NbFkScore fks = nb_fkitchen(T); for (int c = 0; c < FKN_COUNT; c++) fail |= fks.can[c] < fks.need[c];
        NbOfficeScore ofs = nb_office(T); for (int c = 0; c < OF_COUNT; c++) fail |= ofs.can[c] < ofs.need[c];
        NbSchoolScore scs = nb_school(T); for (int c = 0; c < SN_COUNT; c++) fail |= scs.can[c] < scs.need[c];
        NbGpScore gps = nb_gp(T); for (int c = 0; c < GP_COUNT; c++) fail |= gps.can[c] < gps.need[c];
        NbHospScore hss = nb_hospital(T); for (int c = 0; c < HN_COUNT; c++) fail |= hss.can[c] < hss.need[c];
        NbParkScore pks = nb_park(T); for (int c = 0; c < PK_COUNT; c++) fail |= pks.can[c] < pks.need[c];
        NbPlumbScore pls = nb_plumb(T); for (int c = 0; c < PL_COUNT; c++) fail |= pls.can[c] < pls.need[c];
        NbNightScore nns = nb_nightshop(T); for (int c = 0; c < NN_COUNT; c++) fail |= nns.can[c] < nns.need[c];
        NbRestScore rss = nb_restaurant(T); for (int c = 0; c < RN_COUNT; c++) fail |= rss.can[c] < rss.need[c];
        NbBrownScore bns = nb_brownstone(T); for (int c = 0; c < BN_COUNT; c++) fail |= bns.can[c] < bns.need[c];
        NbVillaScore vns = nb_villa(T); for (int c = 0; c < VN_COUNT; c++) fail |= vns.can[c] < vns.need[c];
        NbPoliceScore pos = nb_police(T); for (int c = 0; c < PO_COUNT; c++) fail |= pos.can[c] < pos.need[c];
        NbBarScore brs = nb_bar(T); for (int c = 0; c < BR_COUNT; c++) fail |= brs.can[c] < brs.need[c];
        NbCoffeeScore cfs = nb_coffeeshop(T); for (int c = 0; c < CF_COUNT; c++) fail |= cfs.can[c] < cfs.need[c];
        NbPublicScore pus = nb_public(T); for (int c = 0; c < PU_COUNT; c++) fail |= pus.can[c] < pus.need[c];
        NbCasinoScore cas = nb_casino(T); for (int c = 0; c < CN_COUNT; c++) fail |= cas.can[c] < cas.need[c];
        for (int c = 0; c < NC_COUNT; c++) fail |= ns.can[c] < ns.need[c];
        for (int c = 0; c < CC_COUNT; c++) fail |= cs.can[c] < cs.need[c];
        fail |= as.can[SC_STAFF] < as.need[SC_STAFF];
    }
    return fail;
}
static int wantKind = -1;   // set by a top-bar click in draw(), applied in update()
// the keys every kind shares (the view, the zoom, the pan), the rebuild and the sweep, the trace
static void bn_update_common(int changed, int lotChanged) {
    if (keyp(KEY_TAB)) overlay = (overlay + 1) % NOVL;
    if (keyp('L')) legend ^= 1;
    float wh = mouse_wheel();
    if ((wh > 0 || keyp('Z')) && zoom < 8) zoom++;
    if ((wh < 0 || keyp('X')) && zoom > -3) zoom--;
    static int lmx, lmy;
    if (mouse_down(1)) { panX += mouse_x() - lmx; panY += mouse_y() - lmy; }
    lmx = mouse_x(); lmy = mouse_y();
    if (changed || lotChanged) cart_rebuild();
    if (lotChanged) { cart_sweep(); cart_rebuild(); }
#ifdef DE_TRACE
    watch("rooms", "%d", score.rooms); watch("ok", "%d", score.ok); watch("gap", "%d", score.gap);
    watch("bug", "%d", score.bug); watch("stairs", "%d", score.unitsStairs); watch("units", "%d/%d", score.unitsReach, score.units);
    watch("buggySeeds", "%d/%d", seedsBuggy, seedsTried); watch("misfit", "%d", gal_misfit);
    for (int c = 0; c < HC_COUNT; c++) watch(hc_name(c), "%d/%d", homes.can[c], homes.flats);
    for (int c = 0; c < FC_COUNT; c++) if (flow.need[c]) watch(fc_name(c), "%d/%d", flow.can[c], flow.need[c]);
    for (int c = 0; c < NC_COUNT; c++) if (norms.need[c]) watch(nc_name(c), "%d/%d", norms.can[c], norms.need[c]);
    for (int c = 0; c < CC_COUNT; c++) if (camps.need[c]) watch(cc_name(c), "%d/%d", camps.can[c], camps.need[c]);
    for (int c = 0; c < PL_COUNT; c++) if (plumbS.need[c]) { char k[24]; snprintf(k, sizeof k, "pipes %s", pl_name(c)); watch(k, "%d/%d", plumbS.can[c], plumbS.need[c]); }
    for (int c = 0; c < SH_COUNT; c++) if (shelt.need[c]) watch(sh_name(c), "%d/%d", shelt.can[c], shelt.need[c]);
    for (int c = 0; c < PR_COUNT; c++) if (prisn.need[c]) watch(pr_name(c), "%d/%d", prisn.can[c], prisn.need[c]);
    for (int c = 0; c < PO_COUNT; c++) if (polS.need[c]) watch(po_name(c), "%d/%d", polS.can[c], polS.need[c]);
    for (int c = 0; c < BR_COUNT; c++) if (barS.need[c]) watch(br_name(c), "%d/%d", barS.can[c], barS.need[c]);
    for (int c = 0; c < CF_COUNT; c++) if (cofS.need[c]) watch(cf_name(c), "%d/%d", cofS.can[c], cofS.need[c]);
    for (int c = 0; c < PU_COUNT; c++) if (pubS.need[c]) watch(pu_name(c), "%d/%d", pubS.can[c], pubS.need[c]);
    for (int c = 0; c < CN_COUNT; c++) if (casS.need[c]) watch(cn_name(c), "%d/%d", casS.can[c], casS.need[c]);
    for (int c = 0; c < ST_COUNT; c++) if (stn.need[c]) watch(st_name(c), "%d/%d", stn.can[c], stn.need[c]);
    watch("stranger", "%d", access.strangerRooms); watch("group", "%d", access.groupLeaks); watch("neighbour", "%d", access.neighbourRooms); watch("home", "%d/%d", access.unitsHome, access.units);
    for (int c = 0; c < SC_COUNT; c++) if (access.need[c]) watch(sc_name(c), "%d/%d", access.can[c], access.need[c]);
#endif
}

// ---------- drawing ----------
static int cs, ox, oy;
static int room_tint(int kind) {
    switch (kind) {
    case RK_LIVING: return CLR_LIGHT_PEACH; case RK_KITCHEN: return CLR_LIGHT_YELLOW; case RK_BEDROOM: return CLR_PEACH;
    case RK_BATH: case RK_WC: return CLR_BLUE; case RK_HALL: return CLR_MEDIUM_GREY; case RK_STORAGE: return CLR_INDIGO;
    case RK_BIKES: return CLR_MAUVE; case RK_LOBBY: return CLR_LIGHT_GREY; case RK_GALLERY: case RK_BALCONY: return CLR_WHITE;
    case RK_ROOF: return CLR_DARK_GREY; case RK_SHOP: return CLR_LIME_GREEN; case RK_STOCK: return CLR_MAUVE;
    case RK_BAKEHOUSE: return CLR_ORANGE; case RK_GARDEN: return CLR_MEDIUM_GREEN;
    case RK_STAFF: case RK_OFFICE: case RK_PROKITCHEN: return CLR_LIGHT_YELLOW;
    case RK_CAFE: case RK_TERRACE: return CLR_LIME_GREEN; case RK_TOILETS: return CLR_BLUE;
    case RK_WORKHALL: case RK_SEWING: case RK_CUTTING: return CLR_DARK_PEACH;
    case RK_PITCH: return CLR_MEDIUM_GREEN; case RK_CARAVAN: return CLR_LIGHT_PEACH; case RK_SANITARY: return CLR_BLUE;
    case RK_DORM: return CLR_PEACH; case RK_DINING: return CLR_LIME_GREEN;
    case RK_CELL: return CLR_PEACH; case RK_DAYROOM: case RK_VISIT: return CLR_LIME_GREEN; case RK_SLUIS: return CLR_DARK_PURPLE;
    case RK_CONTROL: return CLR_LIGHT_YELLOW; case RK_FIELD: return CLR_MEDIUM_GREEN; case RK_YARD: return CLR_MEDIUM_GREY;
    case RK_CONCOURSE: return CLR_LIGHT_YELLOW; case RK_PLATFORM: return CLR_LIGHT_GREY; case RK_BRIDGE: return CLR_WHITE; case RK_TICKETS: return CLR_INDIGO; case RK_ARCADE: return CLR_LIGHT_YELLOW; case RK_GREATHALL: return CLR_LIME_GREEN; case RK_TOWER: case RK_GATEHOUSE: return CLR_MEDIUM_GREY; case RK_WALLWALK: return CLR_LIGHT_GREY; case RK_CHAPEL: return CLR_PINK; case RK_STABLE: return CLR_BROWN; case RK_GUARD: return CLR_LIGHT_YELLOW; case RK_STREET: return CLR_LIGHT_YELLOW; case RK_NURSERY: return CLR_PINK; case RK_GYM: return CLR_MEDIUM_GREEN; case RK_LAUNDRY: return CLR_BLUE; case RK_LIBRARY: return CLR_INDIGO; case RK_PLAYGROUND: return CLR_LIGHT_PEACH; case RK_SERVICE: case RK_DOCK: return CLR_MEDIUM_GREY; case RK_CHANGING: return CLR_LIGHT_YELLOW; case RK_BUREAU: return CLR_LIGHT_YELLOW; case RK_SHOWROOM: return CLR_LIME_GREEN; case RK_CLASSROOM: return CLR_LIGHT_PEACH; case RK_CONSULT: return CLR_LIGHT_YELLOW; case RK_EXAM: return CLR_PINK; case RK_WAITING: return CLR_LIME_GREEN; case RK_WARD: return CLR_LIGHT_PEACH; case RK_THEATRE: return CLR_TRUE_BLUE; case RK_SLUICE: return CLR_MAUVE; case RK_TRANSFER: return CLR_DARK_PURPLE; case RK_RECOVERY: return CLR_PINK; case RK_FOYER: return CLR_LIGHT_YELLOW; case RK_LAWN: return CLR_MEDIUM_GREEN; case RK_PATH: return CLR_LIGHT_PEACH; case RK_POND: return CLR_BLUE; case RK_CLOAK: return CLR_MAUVE; case RK_COLD: return CLR_BLUE; case RK_STOOP: return CLR_BROWN; case RK_FIREESC: return CLR_DARK_GREY; case RK_GARAGE: return CLR_MEDIUM_GREY; case RK_STUDY: return CLR_LIGHT_YELLOW;
    case RK_BARN: return CLR_LIGHT_PEACH; case RK_DAIRY: return CLR_BLUE; case RK_PASTURE: return CLR_GREEN; case RK_ARABLE: return CLR_DARK_BROWN; case RK_PUMPHOUSE: return CLR_LIGHT_GREY; case RK_MILL: return CLR_LIGHT_PEACH;
    case RK_SOWPEN: return CLR_PINK; case RK_WEANERPEN: return CLR_LIGHT_PEACH; case RK_FINISHPEN: return CLR_PEACH; case RK_HYGIENE: return CLR_BLUE; case RK_SCRUBBER: return CLR_MEDIUM_GREY; case RK_LOADING: return CLR_ORANGE; case RK_LAIRAGE: return CLR_DARK_PEACH; case RK_STUN: return CLR_DARK_RED; case RK_SCALD: return CLR_RED; case RK_EVISC: return CLR_WHITE; case RK_CHILL: return CLR_TRUE_BLUE; case RK_CUTHALL: return CLR_LIGHT_GREY; case RK_DISPATCH: return CLR_DARK_BLUE; case RK_ALLOTMENT: return CLR_DARK_GREEN; case RK_GARDENSHED: return CLR_BROWN; case RK_CLUBHOUSE: return CLR_ORANGE; case RK_GLASSHOUSE: return CLR_LIME_GREEN; case RK_PACKING: return CLR_LIGHT_YELLOW; case RK_BOILER: return CLR_DARK_GREY; default: return CLR_LIGHT_GREY;
    }
}
// access view: who may be here. public = green, the building's common parts = grey, a household's
// rooms = one colour per household; doors: open = orange, a household's key = red, the building key =
// purple, public in opening hours = yellow
static int unit_col(int u) { static const int c[] = { CLR_PEACH, CLR_BLUE, CLR_PINK, CLR_LIGHT_YELLOW, CLR_INDIGO, CLR_LIGHT_PEACH, CLR_ORANGE, CLR_MAUVE }; return c[u % 8]; }
static int access_col(const NbCell *c) {
    if (!c->room) return -1;
    const NbRoom *r = &pf.room[c->room];
    return r->pub ? CLR_GREEN : r->unit == 0 ? CLR_MEDIUM_GREY : unit_col(r->unit);
}
static int door_col(const NbCell *c) {
    if (c->flags & NB_PUBLIC_HOURS) return CLR_YELLOW;
    if (c->flags & NB_ASSOC) return CLR_PINK;          // inmates pass it in association hours
    if (c->flags & NB_STAFFREL) return CLR_DARK_RED;   // a secure door, released by staff in a fire
    return c->lock == 0 ? CLR_ORANGE : c->lock == NB_BLDKEY ? CLR_DARK_PURPLE : CLR_RED;
}
static int verdict_col(int v) { return v == NF_OK ? CLR_MEDIUM_GREEN : v == NF_GAP ? CLR_YELLOW : CLR_RED; }
static int det_col(int id) {
    static const int c[] = { CLR_DARK_PEACH, CLR_MAUVE, CLR_BROWN, CLR_DARK_ORANGE, CLR_BLUE_GREEN, CLR_DARK_PURPLE, CLR_GREEN, CLR_DARK_BLUE };   // generic: none of the typed colours
    if (!id) return CLR_DARK_GREY;
    int t = nb_dets[id].type;
    return t == NT_GENERIC ? c[id % 8] : t == NT_BEDROOM ? CLR_PEACH : t == NT_KITCHEN ? CLR_ORANGE :
           t == NT_DINING ? CLR_LIME_GREEN : t == NT_STORAGE ? CLR_INDIGO : t == NT_BARRACKS ? CLR_PINK :
           t == NT_LIVING ? CLR_LIGHT_PEACH : t == NT_HALL ? CLR_LIGHT_GREY : t == NT_WC ? CLR_TRUE_BLUE : t == NT_BATHROOM ? CLR_BLUE :
           t == NT_STAIRS ? CLR_MEDIUM_GREY : t == NT_LOBBY ? CLR_LIGHT_YELLOW : t == NT_OUTDOORS ? CLR_MEDIUM_GREEN : t == NT_OFFICE ? CLR_DARK_RED : CLR_WHITE;
}
static char thing_glyph(const NbThing *t, int *col) {
    *col = CLR_DARK_BROWN;
    if (t->kind == NB_ANIMAL) { *col = CLR_BLACK; return t->type == NK_ANIMAL_GRAZER ? 'c' : 'p'; }   // a cow (a grazer), a predator
    if (t->kind == NB_WS) { *col = CLR_DARK_RED; return t->type == NK_WS_STOVE ? 'K' : t->type == NK_WS_COUNTER ? 'C' : 'W'; }
    switch (t->type) {
    case NK_FURN_PLANK_BED: return 'b'; case NK_FURN_DOUBLE_BED: return 'B'; case NK_FURN_CHAIR: return 'h';
    case NK_FURN_TABLE: return 'T'; case NK_FURN_TOILET: *col = CLR_TRUE_BLUE; return 'w';
    case NK_FURN_TAP: *col = CLR_TRUE_BLUE; return 't'; case NKP_FURN_WARDROBE: return 'A'; case NK_FURN_DESK: return 'd';
    case NK_FURN_SOFA: *col = CLR_DARK_PURPLE; return 'S'; case NKP_FURN_TV: *col = CLR_DARKER_BLUE; return 'v';
    case NK_FURN_BATH: *col = CLR_TRUE_BLUE; return 'U'; case NK_FURN_SINK: *col = CLR_TRUE_BLUE; return 's';
    case NK_FURN_FRIDGE: *col = CLR_DARK_BLUE; return 'F'; case NKP_FURN_BIKE_RACK: *col = CLR_DARK_GREY; return '%';
    case NKP_FURN_MAILBOX: *col = CLR_DARK_GREY; return 'm';
    case NK_FURN_TILL: *col = CLR_DARK_GREEN; return '$'; case NK_FURN_SHELF: *col = CLR_DARK_BROWN; return '=';
    case NKP_FURN_CRATE: *col = CLR_DARK_GREEN; return 'x'; case NKP_FURN_OVEN: *col = CLR_DARK_RED; return 'O';
    case NKP_FURN_FRYER: *col = CLR_DARK_RED; return 'f';
    case NKP_FURN_CHECKOUT: *col = CLR_DARK_GREEN; return 'P'; case NKP_FURN_BELT: *col = CLR_DARK_GREY; return '-';
    case NKP_FURN_CHILLER: *col = CLR_TRUE_BLUE; return 'c'; case NKP_FURN_CART_BAY: *col = CLR_DARK_GREY; return '&';
    case NKP_FURN_BOTTLE_MACHINE: *col = CLR_DARK_GREEN; return 'R';
    case NKP_FURN_BEER_TAP: *col = CLR_DARK_ORANGE; return 'Y';
    case NKP_FURN_LOCKER: *col = CLR_DARK_GREY; return 'L';
    case NKP_FURN_SEWING_MACHINE: *col = CLR_DARK_BLUE; return 'M'; case NKP_FURN_CUTTING_TABLE: *col = CLR_DARK_BROWN; return '+';
    case NKP_FURN_IRON: *col = CLR_DARK_RED; return 'i'; case NKP_FURN_CLOTHES_RACK: *col = CLR_DARK_PURPLE; return '|';
    case NKP_FURN_MATTRESS: *col = CLR_DARK_GREY; return 'z';
    case NKP_FURN_WATER_MAIN: *col = CLR_BLUE; return 'M';
    case NKP_FURN_TENT: *col = CLR_DARK_ORANGE; return '^'; case NKP_FURN_CAR: *col = CLR_DARK_RED; return 'o';
    case NKP_FURN_CAMP_STOVE: *col = CLR_DARK_RED; return '*'; case NK_FURN_SHOWER: *col = CLR_TRUE_BLUE; return '~';
    case NKP_FURN_POWER_POST: *col = CLR_DARK_ORANGE; return 'p';
    case NKP_FURN_INTAKE_DESK: *col = CLR_DARK_RED; return 'I'; case NKP_FURN_TEA_URN: *col = CLR_DARK_ORANGE; return 'u';
    case NKP_FURN_WELL: *col = CLR_DARK_BLUE; return 'O'; case NKP_FURN_ALTAR: *col = CLR_ORANGE; return '+'; case NKP_FURN_TROUGH: *col = CLR_BROWN; return 'u';
    case NKP_FURN_PORTER_DESK: *col = CLR_DARK_RED; return 'P'; case NKP_FURN_COUCH: *col = CLR_LIGHT_PEACH; return 'h'; case NKP_FURN_HOSPITAL_BED: *col = CLR_WHITE; return 'B'; case NKP_FURN_OP_TABLE: *col = CLR_TRUE_BLUE; return '+'; case NKP_FURN_SPIRITS: *col = CLR_DARK_ORANGE; return '$';
    case NKP_FURN_TICKET_MACHINE: *col = CLR_DARK_BLUE; return 'k'; case NKP_FURN_BENCH: *col = CLR_DARK_BROWN; return '_';
    case NKP_FURN_BIN: *col = CLR_DARK_GREY; return '0'; case NKP_FURN_DEPARTURES: *col = CLR_DARK_BLUE; return 'D';
    }
    return '?';
}

static void draw_map(void) {
    int fit = SCREEN_W / pf.w; int fh = (MAPH - TB) / (pf.h ? pf.h : 1); if (fh < fit) fit = fh; if (fit < 1) fit = 1;   // (a 96 m district fits only at 1 px a metre)
    cs = fit + zoom; if (cs < 1) cs = 1;
    ox = (SCREEN_W - pf.w * cs) / 2 + (int)panX; oy = TB + (MAPH - TB - pf.h * cs) / 2 + (int)panY;
    clip(0, TB, SCREEN_W, MAPH - TB);
    rectfill(0, TB, SCREEN_W, MAPH - TB, level == 0 ? CLR_DARK_GREEN : CLR_DARKER_BLUE);
    int z = level;
    for (int y = 0; y < pf.h; y++) for (int x = 0; x < pf.w; x++) {
        const NbCell *c = &pf.c[z][y][x];
        int px = ox + x * cs, py = oy + y * cs, col = -1;
        int walk = pf_walkable(&pf, x, y, z) || (z == 0 && c->water >= NB_WATER_BLOCKS && !nk_blocks(c->cell));   // (deep water stops a walker, but it is drawn: a moat, a ditch)
        switch (c->cell) {
        case NK_CELL_WALL:   col = c->wallMat == NK_MAT_BRICK ? CLR_DARK_BROWN : c->wallMat == NK_MAT_CONCRETE ? CLR_DARK_GREY : c->wallMat == NK_MAT_PINE ? CLR_BROWN : CLR_DARKER_GREY; break;
        case NK_CELL_WINDOW: col = CLR_BLUE; break;
        case NK_CELL_DOOR:   col = overlay == 4 ? door_col(c) : CLR_ORANGE; break;
        case NK_CELL_RAILING: col = CLR_LIGHT_GREY; break;
        case NKP_CELL_FAREGATE: col = CLR_GREEN; break;
        case NK_CELL_ELEVATOR: col = CLR_TRUE_BLUE; break;
        default: break;
        }
        if (col >= 0) {
            rectfill(px, py, cs, cs, col);
            if (c->cell == NK_CELL_RAILING && cs >= 4) rectfill(px + 1, py + 1, cs - 2, cs - 2, CLR_DARKER_BLUE);
            if (c->cell == NK_CELL_WINDOW && cs >= 4) rectfill(px + 1, py + cs / 2, cs - 2, 1, CLR_WHITE);
            if (pf_oneway_door(c) && cs >= 4) {   // the way you may pass: an arrowhead pointing that way
                int o = c->oneway, h = cs / 2;
                for (int i = 0; i < h; i++) {
                    if (o == NK_ONEWAY_N) line(px + h - i, py + 1 + i, px + h + i, py + 1 + i, CLR_DARK_GREEN);
                    if (o == NK_ONEWAY_S) line(px + h - i, py + cs - 2 - i, px + h + i, py + cs - 2 - i, CLR_DARK_GREEN);
                    if (o == NK_ONEWAY_W) line(px + 1 + i, py + h - i, px + 1 + i, py + h + i, CLR_DARK_GREEN);
                    if (o == NK_ONEWAY_E) line(px + cs - 2 - i, py + h - i, px + cs - 2 - i, py + h + i, CLR_DARK_GREEN);
                }
            }
            continue;
        }
        if (!walk) {   // open air: show the level below faintly, so a stair well and a drop read as holes
            if (z > 0) {
                int below = pf.c[z - 1][y][x].cell;
                if (nk_blocks(below) || below == NK_CELL_DOOR) rectfill(px, py, cs, cs, CLR_DARKER_GREY);
            }
            continue;
        }
        int base = c->room ? room_tint(pf.room[c->room].kind) : (z == 0 ? (y >= pf.entY ? CLR_DARK_GREY : CLR_DARK_GREEN) : CLR_LIGHT_GREY);
        if (!c->room && (c->flags & NB_FLOOR) && c->floorMat == NK_MAT_GRAVEL) base = CLR_MEDIUM_GREY;   // gravel roads and lanes
        if (!c->room && z == 0 && (c->flags & NB_FLOOR) && c->floorMat == NK_MAT_CONCRETE) base = CLR_DARK_GREY;   // a pavement (a corner's side street)
        if (c->cell == NK_CELL_BUSH) base = CLR_DARK_GREEN;
        int moat = c->water >= 4 && !(c->flags & NB_FLOOR);
        if (moat && overlay != 3) base = CLR_DARK_BLUE;
        if (c->flags & NB_DRAWBRIDGE) base = CLR_BROWN;
        if (overlay == 1 && c->room) base = verdict_col(nb_judged[c->room].verdict);
        if (overlay == 2) base = det_col(nb_det[z][y][x]);
        if (overlay == 3) base = nb_reachable[z][y][x] ? CLR_MEDIUM_GREEN : CLR_RED;
        if (overlay == 4) { int a = access_col(c); base = a >= 0 ? a : (z == 0 ? CLR_DARK_GREY : CLR_LIGHT_GREY); }
        uint8_t dk = nb_darkmap[z][y][x];
        if (overlay == 5) base = (dk & DK_HIDE) ? CLR_DARK_RED : (dk & DK_NIGHT) ? ((dk & DK_WATCHED) ? CLR_INDIGO : CLR_DARK_GREY) : CLR_BROWNISH_BLACK;
        if (overlay == 6) base = c->room ? CLR_DARKER_GREY : CLR_BROWNISH_BLACK;   // pipes: the plan dimmed, the pipes on top
        if ((c->farm & NB_TILLED) && overlay == 0) base = CLR_DARK_BROWN;   // a tilled field (navkit FarmCell)
        rectfill(px, py, cs, cs, base);
        if ((c->farm & NB_TILLED) && overlay == 0 && cs >= 3) {   // the crop in rows: wheat gold, flax blue, lentils green
            int cr = c->farm & 0x7f, cc = cr == NK_CROP_WHEAT ? CLR_YELLOW : cr == NK_CROP_FLAX ? CLR_BLUE : cr == NK_CROP_LENTILS ? CLR_GREEN : CLR_BROWN;
            for (int i = 1; i < cs; i += 2) line(px, py + i, px + cs - 2, py + i, cc); }
        if (overlay == 5 && (dk & DK_SLEEP)) { if (cs >= 4) rectfill(px + cs / 4, py + cs / 3, cs / 2, cs / 3, CLR_ORANGE); else pset(px, py, CLR_ORANGE); }
        if (overlay == 5 && (dk & DK_ROUTE)) { if (cs >= 3) rectfill(px + cs / 2 - (cs >= 6), py + cs / 2 - (cs >= 6), 1 + (cs >= 6), 1 + (cs >= 6), CLR_GREEN); else pset(px, py, CLR_GREEN); }
        if (moat && cs >= 4 && overlay != 3) { pset(px + 1, py + cs / 2, CLR_BLUE); pset(px + cs / 2 + 1, py + cs / 2 - 1, CLR_BLUE); continue; }
        if ((c->flags & NB_DRAWBRIDGE) && cs >= 4) { line(px, py + 1, px + cs - 1, py + 1, CLR_DARK_BROWN); line(px, py + cs - 2, px + cs - 1, py + cs - 2, CLR_DARK_BROWN); continue; }
        if (c->cell == NK_CELL_BUSH) { pset(px + cs / 3, py + cs / 3, CLR_GREEN); pset(px + 2 * cs / 3, py + 2 * cs / 3, CLR_GREEN); continue; }
        if (cs >= 5 && !(overlay == 0 && !c->room)) pset(px, py, CLR_MEDIUM_GREY);
        if (c->cell == NK_CELL_TRACK) {   // sleepers and two rails
            rectfill(px, py, cs, cs, CLR_DARK_BROWN);
            if (cs >= 4) { line(px, py + cs / 4, px + cs - 1, py + cs / 4, CLR_LIGHT_GREY); line(px, py + cs - 1 - cs / 4, px + cs - 1, py + cs - 1 - cs / 4, CLR_LIGHT_GREY); }
            continue;
        }
        if (c->cell == NK_CELL_PLATFORM && cs >= 4) {   // the yellow line along an edge that meets a track
            static const int ddx[] = { 0, 1, 0, -1 }, ddy[] = { -1, 0, 1, 0 };
            for (int d = 0; d < 4; d++) { int nx = x + ddx[d], ny = y + ddy[d];
                if (pf_in(&pf, nx, ny, z) && pf.c[z][ny][nx].cell == NK_CELL_TRACK) {
                    if (ddy[d]) line(px, ddy[d] < 0 ? py + 1 : py + cs - 2, px + cs - 1, ddy[d] < 0 ? py + 1 : py + cs - 2, CLR_YELLOW);
                    else line(ddx[d] < 0 ? px + 1 : px + cs - 2, py, ddx[d] < 0 ? px + 1 : px + cs - 2, py + cs - 1, CLR_YELLOW); } }
        }
        if (nk_is_ramp(c->cell)) {
            rectfill(px, py, cs, cs, (c->flags & NB_ESCALATOR) ? CLR_LIGHT_GREY : CLR_YELLOW);   // an escalator: steel
            int up = c->cell == NK_CELL_RAMP_N;
            for (int i = 0; i < cs / 2; i++) line(px + cs / 2 - i, py + (up ? i + 1 : cs - 2 - i), px + cs / 2 + i, py + (up ? i + 1 : cs - 2 - i), CLR_DARK_BROWN);
        }
        if (nk_is_ladder(c->cell)) { rectfill(px, py, cs, cs, CLR_PEACH); for (int i = 1; i < cs; i += 2) line(px, py + i, px + cs - 1, py + i, CLR_DARK_BROWN); }
    }
    // pipes (the pipes view): in the floor supply blue / drain brown, a stack black, its stopcock red, the street yellow
    if (overlay == 6) for (int y = 0; y < pf.h; y++) for (int x = 0; x < pf.w; x++) {
        int b = pf.c[z][y][x].pipe; if (!b) continue;
        int px = ox + x * cs, py = oy + y * cs, in = cs >= 4 ? 1 : 0, w = cs - 2 * in > 0 ? cs - 2 * in : 1;
        if (b & NKP_PIPE_STACK) { rectfill(px, py, cs, cs, CLR_BLACK); if (cs >= 4) rectfill(px + 1, py + 1, cs - 2, cs - 2, CLR_TRUE_BLUE); if (cs >= 6) rectfill(px + 2, py + 2, cs - 4, cs - 4, CLR_BROWN); }
        else {
            int fs = b & NKP_PIPE_SUPPLY, fd = b & NKP_PIPE_DRAIN;
            if (fs) rectfill(px + in, py + in, w, w, CLR_BLUE);
            if (fd && cs >= 4) rectfill(px + cs / 3, py + cs / 3, cs - 2 * (cs / 3), cs - 2 * (cs / 3), CLR_BROWN);
            else if (fd && !fs) rectfill(px + in, py + in, w, w, CLR_BROWN);
        }
        if (b & NKP_PIPE_VALVE) rectfill(px, py, cs >= 4 ? 2 : 1, cs >= 4 ? 2 : 1, (b & NKP_PIPE_VALVE_CLOSED) ? CLR_DARK_RED : CLR_RED);
        if ((b & NKP_PIPE_END) && cs >= 3) rect(px, py, cs, cs, CLR_YELLOW);
    }
    // things
    font(FONT_TINY);
    for (int i = 0; i < pf.nthing; i++) {
        const NbThing *t = &pf.thing[i]; if (t->z != z) continue;
        int col; char g = thing_glyph(t, &col);
        int px = ox + t->x * cs, py = oy + t->y * cs;
        if (cs >= 6) { char s[2] = { g, 0 }; rectfill(px + 1, py + 1, cs - 2, cs - 2, CLR_WHITE); print(s, px + (cs - 3) / 2, py + (cs - 5) / 2, col); }
        else rectfill(px + 1, py + 1, cs - 2 > 0 ? cs - 2 : 1, cs - 2 > 0 ? cs - 2 : 1, col);
        if (NK_IS_PROPOSED(t->type) && t->kind == NB_FURN && cs >= 5) pset(px + cs - 2, py + 1, CLR_PINK);
    }
    // multi-cell workshops: machinery dark, the worker's tile orange, output green, fuel red, initial on it
    for (int i = 0; i < pf.nworks; i++) {
        const NbWorks *w = &pf.works[i]; if (w->z != z) continue;
        const NkWsTemplate *T = &NK_WS_TEMPLATE[w->type];
        for (int ty = 0; ty < T->h; ty++) for (int tx = 0; tx < T->w; tx++) {
            char c = nk_ws_tile(w->type, tx, ty); int px = ox + (w->x + tx) * cs, py = oy + (w->y + ty) * cs;
            rectfill(px, py, cs, cs, c == '#' ? CLR_DARK_BLUE : c == 'X' ? CLR_ORANGE : c == 'O' ? CLR_GREEN : c == 'F' ? CLR_RED : CLR_LIGHT_GREY);
        }
        rect(ox + w->x * cs, oy + w->y * cs, T->w * cs, T->h * cs, CLR_WHITE);
        if (cs >= 5) { const char *n = nk_ws_name(w->type); char s2[2] = { (char)(n[0] - 32), 0 }; font(FONT_TINY); print(s2, ox + w->x * cs + 1, oy + w->y * cs + 1, CLR_WHITE); }
    }
    // belts: a dark strip with a yellow arrow along its direction
    for (int i = 0; i < pf.nbelt; i++) {
        const NbBelt *b = &pf.belt[i]; if (b->z != z) continue;
        int px = ox + b->x * cs, py = oy + b->y * cs, c2 = cs / 2;
        if (pf_works_at(&pf, b->x, b->y, z, 0) < 0) rectfill(px, py, cs, cs, CLR_DARKER_GREY);
        int dx = (b->dir == NK_BELT_E) - (b->dir == NK_BELT_W), dy = (b->dir == NK_BELT_S) - (b->dir == NK_BELT_N);
        line(px + c2 - dx * c2 / 2, py + c2 - dy * c2 / 2, px + c2 + dx * (c2 - 1), py + c2 + dy * (c2 - 1), CLR_YELLOW);
        if (cs >= 5) { pset(px + c2 + dx * (c2 - 1) - dy - dx, py + c2 + dy * (c2 - 1) - dx - dy, CLR_YELLOW); pset(px + c2 + dx * (c2 - 1) + dy - dx, py + c2 + dy * (c2 - 1) + dx - dy, CLR_YELLOW); }
    }
    // stockpiles (with the item a filtered one takes)
    font(FONT_TINY);
    for (int i = 0; i < pf.npile; i++) {
        const NbPile *s = &pf.pile[i]; if (s->z != z) continue;
        rect(ox + s->x * cs, oy + s->y * cs, s->w * cs, s->h * cs, CLR_GREEN);
        if (s->nitem && cs >= 5) { const char *n = nk_item_name(s->item[0]); char s2[2] = { (char)(n[0] - 32), 0 }; print(s2, ox + s->x * cs + 2, oy + s->y * cs + 2, CLR_DARK_GREEN); }
    }
    clip(0, 0, 0, 0);
}

// ---------- the top bar: one cute pixel icon per building kind, then what you're looking at ----------
static void draw_topbar(void) {
    rectfill(0, 0, SCREEN_W, TB, CLR_BROWNISH_BLACK);
    line(0, TB - 1, SCREEN_W, TB - 1, CLR_DARKER_GREY);
    static const UiSprStyle st = { CLR_DARKER_GREY, CLR_DARK_BLUE, CLR_DARK_GREY, CLR_LIGHT_GREY, CLR_YELLOW, CLR_ORANGE };
    int hover = -1;
    for (int i = 0; i < NKINDS; i++) {
        int k = BAR_ORDER[i], bx = 3 + (i % BAR_ROW) * 19, by = 1 + (i / BAR_ROW) * 20;
        if (ui_spr_button_styled(k, bx, by, 18, 19, bkind == k, st)) wantKind = k;
        if (mouse_x() >= bx && mouse_x() < bx + 18 && mouse_y() >= by && mouse_y() < by + 19) hover = k;   // two rows of icons, 19 apart
    }
    font(FONT_SMALL);
    int x = 3 + BAR_ROW * 19 + 5;
    if (hover >= 0 && hover != bkind) print(KIND_NAME[hover], x, 4, CLR_LIGHT_YELLOW);
    else print(KIND_NAME[bkind], x, 4, CLR_ORANGE);
    int z = level;
    print(z == pf.d - 1 ? str("z%d/%d roof", z, pf.d - 1) : str("z%d/%d", z, pf.d - 1), x, 13, CLR_LIGHT_GREY);
    print(vacancy ? str("TAB %s  V %s", OVL[overlay], vc_name(vacancy)) : str("TAB %s  V vacancy", OVL[overlay]), x, 22, vacancy ? CLR_ORANGE : CLR_WHITE);
    print(legend ? "Q/E level  L panel" : "Q/E level  L legend", x, 31, CLR_LIGHT_GREY);
}

// hover: two lines along the bottom of the map. Line 1 = the cell and its room; line 2 = the
// thing on it (and what it provides) or, if none, the flat's household and what it can do.
static void hover_line(int y) {
    (void)y;
    int mx = mouse_x(), my = mouse_y();
    if (my >= MAPH || my < TB || cs <= 0) return;
    int x = (mx - ox) / cs, yy = (my - oy) / cs, z = level;
    if (mx < ox || my < oy || !pf_in(&pf, x, yy, z)) return;
    const NbCell *c = &pf.c[z][yy][x];
    char a[200], b[200]; int n = 0, m = 0; b[0] = 0;
    n += snprintf(a + n, sizeof a - n, "(%d,%d,%d) %s", x, yy, z, nk_cell_name(c->cell));
    if (c->cell != NK_CELL_AIR) n += snprintf(a + n, sizeof a - n, " %s", nk_mat_name(c->wallMat));
    if (c->cell == NK_CELL_DOOR) n += snprintf(a + n, sizeof a - n, ", %s", (c->flags & NB_PUBLIC_HOURS) ? "public in opening hours" :
        c->lock == 0 ? "never locked" : c->lock == NB_BLDKEY ? "building key" : str("key of %s %d", BN_LOCK_LOT ? "lot" : "flat", c->lock));
    if (c->flags & NB_FLOOR) n += snprintf(a + n, sizeof a - n, ", floor %s", nk_mat_name(c->floorMat));
    if (c->room) {
        NbRoom *r = &pf.room[c->room]; NbJudge *j = &nb_judged[c->room];
        n += snprintf(a + n, sizeof a - n, "  |  %s", rk_name(r->kind));
        if (r->unit) n += pf.unitPeople[r->unit] ? snprintf(a + n, sizeof a - n, " of %s %d", BN_FLATS ? "flat" : "lot", r->unit)
                                                 : pf.unitShop[r->unit] ? snprintf(a + n, sizeof a - n, " of the %s", shop_name(pf.unitShop[r->unit] - 1))
                                                 : snprintf(a + n, sizeof a - n, " of holder %d", r->unit);   // (no home, no business: a garden's member, a polder's farmer)
        if (r->pub) n += snprintf(a + n, sizeof a - n, " (public)");
        n += snprintf(a + n, sizeof a - n, ", navkit says %s", j->det ? nt_name(j->ntype) : "not a room");
    }
    int ti = pf_thing_at(&pf, x, yy, z);
    char wt = 0; int wi = pf_works_at(&pf, x, yy, z, &wt), bi = pf_belt_at(&pf, x, yy, z), pi = pf_pile_at(&pf, x, yy, z);
    if (wi >= 0) {
        const NbWorks *w = &pf.works[wi]; const NkRecipe *R = nk_recipe(w->type, w->recipe);
        m += snprintf(b + m, sizeof b - m, "workshop %s, bill \"%s\": %s x%d -> %s x%d%s  | this tile: %s%s", nk_ws_name(w->type),
                      R ? R->name : "?", R ? nk_item_name(R->in) : "?", R ? R->inN : 0, R ? nk_item_name(R->out) : "?", R ? R->outN : 0, R && R->fuel ? " (burns fuel)" : "",
                      wt == '#' ? "machinery" : wt == 'X' ? "work (the crafter stands here)" : wt == 'O' ? "output" : wt == 'F' ? "fuel in" : "floor",
                      nb_works_fed[wi] ? "" : "  NEVER FED");
    } else if (bi >= 0) {
        static const char *D[] = { "north", "east", "south", "west", "up", "down" };
        m += snprintf(b + m, sizeof b - m, "conveyor belt, running %s", D[pf.belt[bi].dir]);
    } else if (pi >= 0 && ti < 0) {
        const NbPile *s = &pf.pile[pi]; int isHop = 0;
        for (int k = 0; k < pf.nworks; k++) if (pf.works[k].hopper == pi) { isHop = 1; m += snprintf(b + m, sizeof b - m, "hopper of the %s, ", nk_ws_name(pf.works[k].type)); }
        if (!isHop) m += snprintf(b + m, sizeof b - m, "stockpile, ");
        if (!s->nitem) m += snprintf(b + m, sizeof b - m, "takes anything");
        else { m += snprintf(b + m, sizeof b - m, "takes"); for (int k = 0; k < s->nitem; k++) m += snprintf(b + m, sizeof b - m, " %s", nk_item_name(s->item[k])); }
        int has = 0; for (int it = 0; it < NK_ITEM_TYPE_COUNT; it++) if (nb_pile_has[pi][it]) { m += snprintf(b + m, sizeof b - m, "%s%s", has++ ? ", " : "  | gets: ", nk_item_name(it)); }
    } else if (ti >= 0) {
        const NbThing *t = &pf.thing[ti];
        m += snprintf(b + m, sizeof b - m, "%s %s", t->kind == NB_WS ? "workshop" : "furniture", t->kind == NB_WS ? nk_ws_name(t->type) : nk_furn_name(t->type));
        NbCap cp[4]; int nc = nb_caps(t->kind, t->type, cp);
        for (int k = 0; k < nc && m < 180; k++)
            m += snprintf(b + m, sizeof b - m, "%s%s %d%s", k ? ", " : "  gives ", nb_cap_name(cp[k].cap), cp[k].level,
                          cp[k].places > 1 ? str(" for %d", cp[k].places) : "");
        if (!nc) m += snprintf(b + m, sizeof b - m, "  gives nothing a recipe asks for");
        int fl = nb_capflags(t->kind, t->type);
        if (fl) m += snprintf(b + m, sizeof b - m, "  (navkit today: %s)", fl == NK_CAPF_PREP_SURFACE ? "PREP_SURFACE" : "WATER_SOURCE");
    } else if (c->room) {
        int uid = pf.room[c->room].unit;
        if (uid > 0) {
            NbHome *hm = &nb_home[uid];
            if (pf.unitCamp[uid]) {
                static const char *PK[] = { "tents", "a touring caravan", "a mobile home" };
                for (int i = 0; i < camp_npitch; i++) if (camp_pitch[i].unit == uid)
                    m += snprintf(b + m, sizeof b - m, "pitch %d: campers (%d) with %s", uid, hm->people, PK[camp_pitch[i].kind]);
            }
            else if (BN_FLATS) { for (int i = 0; i < gal_nunits; i++) if (gal_units[i].id == uid)
                m += snprintf(b + m, sizeof b - m, "flat %d: %d-bed, %s (%d)  can:", uid, gal_units[i].beds, hh_name(gal_units[i].household), hm->people); }
            else if (!hm->people && !pf.unitShop[uid]) m += snprintf(b + m, sizeof b - m, "holder %d: land, a garden, no home", uid);
            else if (!hm->people) {   // a business (supermarket, factory): what it can do, not a home
                m += snprintf(b + m, sizeof b - m, "%s (a business, staff only behind):", shop_name(pf.unitShop[uid] - 1));
                for (int k = 0; k < SC_COUNT && m < 190; k++) if (nb_shop_need[uid][k]) m += snprintf(b + m, sizeof b - m, " %s%s", nb_shop_can[uid][k] ? "" : "NO ", sc_name(k));
                for (int k = 0; k < FC_COUNT && m < 190; k++) if (flow.need[k]) m += snprintf(b + m, sizeof b - m, " %s%s", flow.can[k] == flow.need[k] ? "" : "NO ", fc_name(k));
            }
            else { for (int i = 0; i < row_nlots; i++) if (row_lots[i].unit == uid) {
                RowLotInfo *L = &row_lots[i];
                if (L->kind == LOT_SHOP) m += snprintf(b + m, sizeof b - m, "lot %d: %s + flat, %s (%d)  shop:%s%s%s%s  home can:", uid, shop_name(L->shop), hh_name(L->household), hm->people,
                    nb_shop_can[uid][SC_SELL] ? " sell" : " NO sell", nb_shop_can[uid][SC_DISPLAY] ? " display" : " NO display",
                    nb_shop_can[uid][SC_DELIVER] ? " deliveries" : " NO deliveries", nb_shop_can[uid][SC_MAKE] ? "" : " NO make");
                else m += snprintf(b + m, sizeof b - m, "lot %d: row house, %s (%d)  can:", uid, hh_name(L->household), hm->people); } }
            if (hm->people && !pf.unitCamp[uid]) for (int k = 0; k < HC_COUNT && m < 190; k++) if (k != HC_SLEEP && k != HC_TABLE)
                m += snprintf(b + m, sizeof b - m, " %s%s", hm->can[k] ? "" : "NO ", hc_name(k));
            if (hm->people && !pf.unitCamp[uid]) m += snprintf(b + m, sizeof b - m, "  beds %d/%d  at table %d/%d", hm->sleeps, hm->people, hm->tableSeats, hm->people);
        }
    }
    int lines = b[0] ? 2 : 1, top = my > (TB + MAPH) / 2 ? TB : MAPH - 1 - lines * 8;   // stay out of the way of the pointer
    rectfill(0, top, SCREEN_W, lines * 8 + 1, CLR_BLACK);
    print(a, 3, top + 2, CLR_LIGHT_YELLOW);
    if (b[0]) print(b, 3, top + 10, CLR_WHITE);
}

static void draw_panel(void) {
    int y0 = MAPH + 1;
    rectfill(0, MAPH, SCREEN_W, SCREEN_H - MAPH, CLR_BROWNISH_BLACK);
    font(FONT_SMALL);
    // column 1: the lot
    int x = 4, y = y0 + 11;
    cart_lot_panel(x, y);
    // column 2: navkit's verdict
    x = 104; y = y0 + 11;
    print("NAVKIT'S VERDICT", x, y, CLR_ORANGE); y += 9;
    int tx = print(str("%d rooms:", score.rooms), x, y, CLR_WHITE) + 4;
    tx = print(str("%d ok ", score.ok), tx, y, CLR_MEDIUM_GREEN);
    tx = print(str("%d gap ", score.gap), tx, y, CLR_YELLOW);
    print(str("%d bug", score.bug), tx, y, score.bug ? CLR_RED : CLR_DARK_GREY); y += 7;
    print(str("flats reachable %d/%d, by stairs %d", score.unitsReach, score.units, score.unitsStairs), x, y, score.unitsStairs == score.units ? CLR_MEDIUM_GREEN : CLR_RED);
    y += 7;
    if (homes.flats) {   // HOMES: what each flat's household can do there (the station model)
        int hx = x; hx = print(str("%d homes can:", homes.flats), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < HC_COUNT; c++) {
            const char *t = homes.can[c] == homes.flats ? hc_name(c) : str("%s %d", hc_name(c), homes.can[c]);
            hx = print(t, hx, y, homes.can[c] == homes.flats ? CLR_MEDIUM_GREEN : CLR_RED) + 5;
        }
        y += 7;
    }
    {   int bad = access.strangerRooms + access.groupLeaks + access.neighbourRooms;
        print(bad ? str("trespass: stranger %d, other entrance %d, neighbour %d", access.strangerRooms, access.groupLeaks, access.neighbourRooms)
                  : str("nobody gets in where they shouldn't, homes %d/%d", access.unitsHome, access.units), x, y,
              bad || access.unitsHome < access.units ? CLR_RED : CLR_MEDIUM_GREEN); y += 7; }
    if (vacancy) {   // V: the building aged
        int hx = x; hx = print(str("%s:", vc_name(vacancy)), hx, y, CLR_ORANGE) + 4;
        if (vacancy == VC_VACANT) print(str("nobody home, %d windows boarded", vc_boarded), hx, y, CLR_LIGHT_GREY);
        else if (vacancy == VC_ANTIKRAAK) print("a guardian in one room, the doors locked", hx, y, CLR_LIGHT_GREY);
        else if (vacancy == VC_BROKEN) print(vc_fx >= 0 ? str("forced the door at %d,%d (nobody sees it)", vc_fx, vc_fy) : "no door to force", hx, y, CLR_LIGHT_GREY);
        else if (sqS.squats) { hx = print("bed table chair, own lock:", hx, y, CLR_LIGHT_GREY) + 4;
            for (int c = 0; c < SQ_COUNT; c++) hx = print(sq_name(c), hx, y, sqS.can[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        else print("nowhere to squat", hx, y, CLR_LIGHT_GREY);
        y += 7; }
    {   // the second reading: at night
        print(darkS.eye ? str("at night: %d%% watched (%d%% by the eye), %d hiding, %d sleep", darkS.night ? darkS.watched * 100 / darkS.night : 0, darkS.night ? darkS.eye * 100 / darkS.night : 0, darkS.hides, darkS.sleeps)
                         : str("at night: %d%% watched, %d hiding, %d sleep (%d unseen)", darkS.night ? darkS.watched * 100 / darkS.night : 0, darkS.hides, darkS.sleeps, darkS.sleepsHidden), x, y, CLR_LIGHT_GREY); y += 7;
        if (darkS.homes) { int hx = x; hx = print("safe housing:", hx, y, CLR_WHITE) + 4;
            for (int c = 0; c < DS_COUNT; c++) hx = print(ds_name(c), hx, y, darkS.can[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
            y += 7; } }
    int anyNeed = 0; for (int c = 0; c < SC_COUNT; c++) anyNeed |= access.need[c] > 0;
    if (access.shops && anyNeed) {   // (a castle or a prison is a 'shop' with nothing to sell: say nothing)
        int hx = x; hx = print(str("%d shops can:", access.shops), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < SC_COUNT; c++) {
            if (!access.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            const char *t = access.can[c] == access.need[c] ? sc_name(c) : str("%s %d/%d", sc_name(c), access.can[c], access.need[c]);
            hx = print(t, hx, y, access.can[c] == access.need[c] ? CLR_MEDIUM_GREEN : c == SC_STAFF ? CLR_ORANGE : CLR_RED) + 5;   // staff welfare is a norm
        }
        y += 7;
    }
    if (flow.works) {
        int hx = x; hx = print(str("line (%d belts):", flow.belts), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < FC_COUNT; c++) {
            if (!flow.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            const char *t = flow.can[c] == flow.need[c] ? fc_name(c) : str("%s %d/%d", fc_name(c), flow.can[c], flow.need[c]);
            hx = print(t, hx, y, flow.can[c] == flow.need[c] ? CLR_MEDIUM_GREEN : CLR_RED) + 5;
        }
        y += 7;
    }
    if (casS.casinos) {
        int hx = x; hx = print("casino norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < CN_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(cn_name(c), hx, y, casS.can[c] == casS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (pubS.places) {
        int hx = x; hx = print("safe design:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PU_COUNT; c++) { if (!pubS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(pu_name(c), hx, y, pubS.can[c] == pubS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (barS.bars) {
        int hx = x; hx = print(barS.club ? "club norms:" : "bar norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < BR_COUNT; c++) { if (!barS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(br_name(c), hx, y, barS.can[c] == barS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (cofS.shops) {
        int hx = x; hx = print("AHOJ-G:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < CF_COUNT; c++) {
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(cf_name(c), hx, y, cofS.can[c] == cofS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (polS.stations) {
        int hx = x; hx = print("police norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PO_COUNT; c++) {
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(po_name(c), hx, y, polS.can[c] == polS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    y = cart_norm_lines(x, y);   // (the cart's own norm sets)
    if (villaS.villas) {
        int hx = x; hx = print("villa norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < VN_COUNT; c++) hx = print(vn_name(c), hx, y, villaS.can[c] == villaS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (brownS.rows) {
        int hx = x; hx = print("brownstone norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < BN_COUNT; c++) hx = print(bn_name(c), hx, y, brownS.can[c] == brownS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (restS.restaurants) {
        int hx = x; hx = print("restaurant norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < RN_COUNT; c++) { if (!restS.need[c]) continue; if (hx > 330) { y += 7; hx = x + 8; } hx = print(rn_name(c), hx, y, restS.can[c] == restS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (nightS.shops) {
        int hx = x; hx = print("night shop norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < NN_COUNT; c++) hx = print(nnn_name(c), hx, y, nightS.can[c] == nightS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (plumbS.pipes) {
        int hx = x; hx = print("plumbing norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PL_COUNT; c++) { if (!plumbS.need[c]) continue; if (hx > 330) { y += 7; hx = x + 8; } hx = print(pl_name(c), hx, y, plumbS.can[c] == plumbS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (parkS.parks) {
        int hx = x; hx = print("park norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PK_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(pkn_name(c), hx, y, parkS.can[c] == parkS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (hosS.hospitals) {
        int hx = x; hx = print("hospital norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < HN_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(hn_name(c), hx, y, hosS.can[c] == hosS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (gpS.practices) {
        int hx = x; hx = print("practice norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < GP_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(gpn_name(c), hx, y, gpS.can[c] == gpS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (schS.schools) {
        int hx = x; hx = print("school norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < SN_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(sn_name(c), hx, y, schS.can[c] == schS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (offS.buildings) {
        int hx = x; hx = print("office norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < OF_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(of_name(c), hx, y, offS.can[c] == offS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (fkS.kitchens) {
        int hx = x; hx = print("kitchen norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < FKN_COUNT; c++) hx = print(fkn_name(c), hx, y, fkS.can[c] == fkS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (microS.districts) {
        int hx = x; hx = print("district norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < MR_COUNT; c++) hx = print(mr_name(c), hx, y, microS.can[c] == microS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (khrS.blocks) {
        int hx = x; hx = print("panel norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < KN_COUNT; c++) { if (hx > 330) { y += 7; hx = x + 8; } hx = print(kn_name(c), hx, y, khrS.can[c] == khrS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5; }
        y += 7;
    }
    if (domS.communes) {
        int hx = x; hx = print("commune norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < DK_COUNT; c++) hx = print(dk_name(c), hx, y, domS.can[c] == domS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        y += 7;
    }
    if (kommS.flats) {
        int hx = x; hx = print("kommunalka norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < KM_COUNT; c++) {
            if (!kommS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(km_name(c), hx, y, kommS.can[c] == kommS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (uniS.unites) {
        int hx = x; hx = print("slab norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < UN_COUNT; c++) {
            if (!uniS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(un_name(c), hx, y, uniS.can[c] == uniS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (castS.castles) {
        int hx = x; hx = print("castle norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < CS_COUNT; c++) {
            if (!castS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(cs_name(c), hx, y, castS.can[c] == castS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (mallS.malls) {
        int hx = x; hx = print("mall norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < ML_COUNT; c++) {
            if (!mallS.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(ml_name(c), hx, y, mallS.can[c] == mallS.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (stn.stations) {
        int hx = x; hx = print("station norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < ST_COUNT; c++) {
            if (!stn.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(st_name(c), hx, y, stn.can[c] == stn.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (prisn.prisons) {
        int hx = x; hx = print("prison norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < PR_COUNT; c++) {
            if (!prisn.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(pr_name(c), hx, y, prisn.can[c] == prisn.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (shelt.shelters) {
        int hx = x; hx = print("shelter norms:", hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < SH_COUNT; c++) {
            if (!shelt.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(sh_name(c), hx, y, shelt.can[c] == shelt.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (camps.pitches) {
        int hx = x; hx = print(str("camp norms (%d pitches):", camps.pitches), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < CC_COUNT; c++) {
            if (!camps.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(cc_name(c), hx, y, camps.can[c] == camps.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    if (norms.workers) {
        int hx = x; hx = print(str("work norms (%d workers):", norms.workers), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < NC_COUNT; c++) {
            if (!norms.need[c]) continue;
            if (hx > 330) { y += 7; hx = x + 8; }
            hx = print(nc_name(c), hx, y, norms.can[c] == norms.need[c] ? CLR_MEDIUM_GREEN : CLR_ORANGE) + 5;
        }
        y += 7;
    }
    print(str("%d seeds like this: %d with a bug", seedsTried, seedsBuggy), x, y, seedsBuggy ? CLR_RED : CLR_MEDIUM_GREEN); y += 7;
    if (gal_misfit) {
        char b[160]; int n = snprintf(b, sizeof b, "no spot:");
        for (int k = 0; k < 2; k++) for (int t = 0; t < NB_TYPES; t++) if (gal_misfit_by[k][t] && n < 150)
            n += snprintf(b + n, sizeof b - n, " %s x%d", k == NB_WS ? nk_ws_name(t) : nk_furn_name(t), gal_misfit_by[k][t]);
        print(b, x, y, CLR_LIGHT_GREY); y += 7;
    }
    {   // capabilities in use that navkit's code doesn't have yet
        int cx = x; cx = print("caps not in navkit code:", cx, y, CLR_LIGHT_GREY) + 4;
        for (int i = 0; i < nb_nwish; i++) {
            if (!(nb_wish[i].what[0] == 'c' && nb_wish[i].what[1] == 'a')) continue;
            int w = text_width(nb_wish[i].name) + 6;
            if (cx + w > 366) { y += 7; cx = x + 8; }
            cx = print(nb_wish[i].name, cx, y, nb_wish[i].what[3] == 'p' ? CLR_LIGHT_PEACH : CLR_PINK) + 6;
        }
        y += 7;
    }
    if (nb_nuntyped) {   // the names, wrapped at the column's edge
        print(str("no room type x%d:", nb_nuntyped), x, y, CLR_YELLOW); y += 7;
        char w[64]; int hx = x + 8; const char *q = nb_untyped;
        while (*q) {
            int n = 0; while (q[n] && q[n] != ',' && n < 62) n++;
            memcpy(w, q, n); w[n] = q[n] == ',' ? ',' : 0; w[n + 1] = 0;
            if (hx > x + 8 && hx + (n + 1) * 4 > 362) { y += 7; hx = x + 8; }
            hx = print(w, hx, y, CLR_YELLOW) + 4;
            q += n; if (*q == ',') q++; while (*q == ' ') q++;
        }
        y += 7;
    }
    y += 2;
    static const int ORDER[] = { NF_BUG, NF_NORM, NF_GAP };
    for (int o = 0; o < 3; o++) {
        int pass = ORDER[o];
        for (int i = 0; i < nb_nfind && y < SCREEN_H - 14; i++) {
            if (nb_find[i].sev != pass) continue;
            print(str("%s%s x%d", pass == NF_NORM ? "NORM: " : "", nb_find[i].msg, nb_find[i].count), x, y,
                  pass == NF_BUG ? CLR_RED : pass == NF_NORM ? CLR_ORANGE : CLR_YELLOW); y += 7;
        }
    }
    // column 3: wishlist
    x = 372; y = y0 + 11;
    print("NAVKIT WOULD NEED", x, y, CLR_PINK); y += 9;
    print("cell material furniture", x, y, CLR_DARK_GREY); y += 8;
    for (int i = 0; i < nb_nwish && y < SCREEN_H - 14; i++) {
        if (nb_wish[i].what[0] == 'c' && nb_wish[i].what[1] == 'a') continue;
        print(nb_wish[i].name, x, y, nb_wish[i].what[0] == 'f' ? CLR_WHITE : nb_wish[i].what[0] == 'm' ? CLR_LIGHT_PEACH : CLR_LIGHT_GREY);
        const char *n = str("%d", nb_wish[i].count);
        print(n, SCREEN_W - 4 - text_width(n), y, CLR_LIGHT_GREY); y += 7;
    }
    hover_line(y0 + 1);
}

// ---------- the legend: swaps in for the bottom panel (L), follows the TAB view ----------
static int lx, ly;
static void lg_head(const char *t) { print(t, lx, ly, CLR_ORANGE); ly += 9; }
static void lg_col(int x) { lx = x; ly = MAPH + 12; }
static void lg_swatch(int col, int inner, const char *label) {   // inner = -1: none
    rectfill(lx, ly, 7, 6, col);
    if (inner >= 0) rectfill(lx + 1, ly + 1, 5, 4, inner);
    print(label, lx + 11, ly, CLR_WHITE); ly += 7;
}
static void lg_glyph(int kind, int type, const char *label) {
    NbThing t = { kind, type, 0, 0, 0 }; int col; char g = thing_glyph(&t, &col); char s[2] = { g, 0 };
    rectfill(lx, ly - 1, 7, 7, CLR_WHITE);
    font(FONT_TINY); print(s, lx + 2, ly, col); font(FONT_SMALL);
    if (NK_IS_PROPOSED(type) && kind == NB_FURN) pset(lx + 6, ly - 1, CLR_PINK);
    print(label, lx + 11, ly, NK_IS_PROPOSED(type) && kind == NB_FURN ? CLR_PINK : CLR_WHITE); ly += 8;
}
// The legend lists ONLY what is on the level you are looking at: it scans the cells, rooms, furniture,
// workshops, belts and stockpiles of this z-level and draws one entry per thing present, flowing
// through as many columns as it needs. The non-plan views (TAB) explain their own colours.
static int lg_colno;
static void lg_flow(int need) { if (ly + need > SCREEN_H - 2) { lg_colno++; lx = 4 + lg_colno * 119; ly = MAPH + 12; } }
static void lg_sec(const char *t) { lg_flow(16); print(t, lx, ly, CLR_ORANGE); ly += 9; }
static void lg_sw(int col, int inner, const char *label) { lg_flow(7); lg_swatch(col, inner, label); }
static void lg_gl(int kind, int type, const char *label) { lg_flow(8); lg_glyph(kind, type, label); }
static const char *lg_pretty(const char *n) {   // "DOUBLE_BED" -> "double bed"
    static char b[32]; int i = 0;
    for (; n[i] && i < 31; i++) b[i] = n[i] == '_' ? ' ' : (n[i] >= 'A' && n[i] <= 'Z') ? n[i] + 32 : n[i];
    b[i] = 0; return b;
}
static void draw_legend(void) {
    rectfill(0, MAPH, SCREEN_W, SCREEN_H - MAPH, CLR_BROWNISH_BLACK);
    font(FONT_SMALL);
    lg_colno = 0; lx = 4; ly = MAPH + 12;
    int z = level;
    // ---- what is on this level ----
    int wallMat[256] = { 0 }, cellHas[256] = { 0 }, holeOverWall = 0, openAir = 0, gravel = 0, kindHas[RK_COUNT] = { 0 }, stairs = 0, escal = 0, water = 0, drawb = 0, oneway = 0;
    for (int y = 0; y < pf.h; y++) for (int x = 0; x < pf.w; x++) {
        const NbCell *c = &pf.c[z][y][x];
        cellHas[c->cell & 255] = 1;
        if (nk_is_ramp(c->cell)) { if (c->flags & NB_ESCALATOR) escal = 1; else stairs = 1; }
        if (pf_oneway_door(c)) oneway = 1;
        if (c->water >= 4 && !(c->flags & NB_FLOOR)) water = 1;
        if (c->flags & NB_DRAWBRIDGE) drawb = 1;
        if (c->cell == NK_CELL_WALL) wallMat[c->wallMat & 255] = 1;
        if (c->room) kindHas[pf.room[c->room].kind] = 1;
        if (!c->room && (c->flags & NB_FLOOR) && c->floorMat == NK_MAT_GRAVEL) gravel = 1;
        if (!pf_walkable(&pf, x, y, z) && c->cell == NK_CELL_AIR) {
            if (z > 0 && (nk_blocks(pf.c[z - 1][y][x].cell) || pf.c[z - 1][y][x].cell == NK_CELL_DOOR)) holeOverWall = 1; else if (z > 0) openAir = 1;
        }
    }
    static uint8_t thingHas[3][NB_TYPES]; memset(thingHas, 0, sizeof thingHas);
    for (int i = 0; i < pf.nthing; i++) if (pf.thing[i].z == z) thingHas[pf.thing[i].kind][pf.thing[i].type] = 1;
    int worksHere = 0, beltsHere = 0, pilesHere = 0, wsType[NK_WS_TYPE_COUNT] = { 0 };
    for (int i = 0; i < pf.nworks; i++) if (pf.works[i].z == z) { worksHere = 1; wsType[pf.works[i].type] = 1; }
    for (int i = 0; i < pf.nbelt; i++) if (pf.belt[i].z == z) beltsHere = 1;
    for (int i = 0; i < pf.npile; i++) if (pf.pile[i].z == z) pilesHere = 1;
    // ---- cells ----
    lg_sec("CELLS");
    if (wallMat[NK_MAT_BRICK]) lg_sw(CLR_DARK_BROWN, -1, "brick wall");
    if (wallMat[NK_MAT_CONCRETE]) lg_sw(CLR_DARK_GREY, -1, "concrete wall");
    if (wallMat[NK_MAT_PINE]) lg_sw(CLR_BROWN, -1, "wooden wall/fence");
    if (wallMat[NK_MAT_IRON]) lg_sw(CLR_DARKER_GREY, -1, "metal wall");
    if (wallMat[NK_MAT_GRANITE]) lg_sw(CLR_DARKER_GREY, -1, "stone wall");
    if (cellHas[NK_CELL_WINDOW]) { lg_flow(8); rectfill(lx, ly, 7, 6, CLR_BLUE); rectfill(lx + 1, ly + 3, 5, 1, CLR_WHITE); print("window", lx + 11, ly, CLR_WHITE); ly += 8; }
    if (cellHas[NK_CELL_DOOR]) lg_sw(CLR_ORANGE, -1, "door");
    if (cellHas[NK_CELL_RAILING]) lg_sw(CLR_LIGHT_GREY, CLR_DARKER_BLUE, "railing");
    if (cellHas[NK_CELL_ELEVATOR]) lg_sw(CLR_TRUE_BLUE, -1, "lift shaft");
    if (cellHas[NKP_CELL_FAREGATE]) lg_sw(CLR_GREEN, -1, "fare gate");
    if (oneway) lg_sw(CLR_ORANGE, CLR_DARK_GREEN, "one-way door");
    if (escal) { lg_flow(8); rectfill(lx, ly, 7, 6, CLR_LIGHT_GREY); line(lx + 3, ly + 1, lx + 3, ly + 1, CLR_DARK_BROWN); line(lx + 2, ly + 2, lx + 4, ly + 2, CLR_DARK_BROWN);
        line(lx + 1, ly + 3, lx + 5, ly + 3, CLR_DARK_BROWN); print("escalator", lx + 11, ly, CLR_PINK); ly += 8; }
    if (stairs) {
        lg_flow(8); rectfill(lx, ly, 7, 6, CLR_YELLOW); line(lx + 3, ly + 1, lx + 3, ly + 1, CLR_DARK_BROWN); line(lx + 2, ly + 2, lx + 4, ly + 2, CLR_DARK_BROWN);
        line(lx + 1, ly + 3, lx + 5, ly + 3, CLR_DARK_BROWN); print("stair, arrow=up", lx + 11, ly, CLR_WHITE); ly += 8; }
    if (cellHas[NK_CELL_LADDER_UP] || cellHas[NK_CELL_LADDER_DOWN] || cellHas[NK_CELL_LADDER_BOTH]) {
        lg_flow(8); rectfill(lx, ly, 7, 6, CLR_PEACH); for (int i = 1; i < 6; i += 2) line(lx, ly + i, lx + 6, ly + i, CLR_DARK_BROWN); print("ladder", lx + 11, ly, CLR_WHITE); ly += 8; }
    if (cellHas[NK_CELL_BUSH]) lg_sw(CLR_DARK_GREEN, CLR_GREEN, "hedge (bush)");
    if (gravel) lg_sw(CLR_MEDIUM_GREY, -1, "gravel road");
    if (water) lg_sw(CLR_DARK_BLUE, CLR_BLUE, "water (moat, ditch)");
    { int crops[NK_CROP_TYPE_COUNT] = { 0 }; for (int y = 0; y < pf.h; y++) for (int x = 0; x < pf.w; x++) if (pf.c[z][y][x].farm & NB_TILLED) crops[pf.c[z][y][x].farm & 0x7f] = 1;
      for (int k = 0; k < NK_CROP_TYPE_COUNT; k++) if (crops[k]) lg_sw(CLR_DARK_BROWN, k == NK_CROP_WHEAT ? CLR_YELLOW : k == NK_CROP_FLAX ? CLR_BLUE : k == NK_CROP_LENTILS ? CLR_GREEN : CLR_BROWN, str("field of %s", nk_crop_name(k))); }
    if (drawb) lg_sw(CLR_BROWN, CLR_DARK_BROWN, "drawbridge");
    if (cellHas[NK_CELL_TRACK]) lg_sw(CLR_DARK_BROWN, CLR_LIGHT_GREY, "track (navkit)");
    if (cellHas[NK_CELL_PLATFORM]) lg_sw(CLR_LIGHT_GREY, CLR_YELLOW, "platform edge (navkit)");
    if (holeOverWall) lg_sw(CLR_DARKER_GREY, -1, "wall one below");
    if (openAir) lg_sw(CLR_DARKER_BLUE, -1, "open air / a well");
    if (z == 0) lg_sw(CLR_DARK_GREEN, -1, "ground outside");
    // ---- the view's colours ----
    if (overlay == 0) {
        lg_sec("ROOMS");
        int done[RK_COUNT] = { 0 };
        for (int k = 1; k < RK_COUNT; k++) {
            if (!kindHas[k] || done[k]) continue;
            int col = room_tint(k); char lab[40]; int n = snprintf(lab, sizeof lab, "%s", rk_name(k));
            for (int k2 = k + 1; k2 < RK_COUNT; k2++) if (kindHas[k2] && !done[k2] && room_tint(k2) == col) {
                done[k2] = 1; if (n < 22) n += snprintf(lab + n, sizeof lab - n, "/%s", rk_name(k2)); }
            if (n > 22) { lab[21] = '.'; lab[22] = 0; }
            lg_sw(col, -1, lab);
        }
        if (pilesHere) { lg_flow(8); rect(lx, ly, 7, 6, CLR_GREEN); print("stockpile zone", lx + 11, ly, CLR_WHITE); ly += 8; }
    } else if (overlay == 1) {
        lg_sec("NAVKIT VERDICT");
        lg_sw(CLR_MEDIUM_GREEN, -1, "OK: navkit knows");
        lg_sw(CLR_YELLOW, -1, "GAP: no word for it");
        lg_sw(CLR_RED, -1, "BUG: our fault");
    } else if (overlay == 2) {
        lg_sec("NAVKIT'S ROOMS");
        lg_sw(CLR_PEACH, -1, "BEDROOM 1 bed");
        lg_sw(CLR_PINK, -1, "BARRACKS 2+ beds");
        lg_sw(CLR_ORANGE, -1, "KITCHEN");
        lg_sw(CLR_LIME_GREEN, -1, "DINING tbl+chair");
        lg_sw(CLR_INDIGO, -1, "STORAGE pile");
        lg_sw(CLR_LIGHT_PEACH, -1, "LIVING sofa/seats");
        lg_sw(CLR_TRUE_BLUE, -1, "WC toilet");
        lg_sw(CLR_BLUE, -1, "BATHROOM sink");
        lg_sw(CLR_LIGHT_GREY, -1, "HALL 2+ doors");
        lg_sw(CLR_MEDIUM_GREY, -1, "STAIRS");
        lg_sw(CLR_LIGHT_YELLOW, -1, "LOBBY front door");
        lg_sw(CLR_MEDIUM_GREEN, -1, "OUTDOORS no roof");
        lg_sw(CLR_DARK_RED, -1, "OFFICE desk+seat");
        lg_sw(CLR_WHITE, -1, "WORKSHOP");
        lg_sw(CLR_MAUVE, CLR_BROWN, "GENERIC: own colour");
        lg_sw(CLR_DARK_GREY, -1, "not a room");
    } else if (overlay == 4) {
        lg_sec("ACCESS: WHO MAY");
        lg_sw(CLR_GREEN, -1, "public");
        lg_sw(CLR_MEDIUM_GREY, -1, "shared");
        lg_sw(CLR_PEACH, CLR_BLUE, "a household (colour)");
        lg_sec("DOORS");
        lg_sw(CLR_ORANGE, -1, "never locked");
        lg_sw(CLR_RED, -1, "household key");
        lg_sw(CLR_DARK_PURPLE, -1, "building key");
        lg_sw(CLR_YELLOW, -1, "open hours");
        if (prisn.prisons) { lg_sw(CLR_PINK, -1, "inmates: association"); lg_sw(CLR_DARK_RED, -1, "staff release (fire)"); }
        if (polS.stations) lg_sw(CLR_DARK_RED, -1, "staff release (fire)");
    } else if (overlay == 6) {
        lg_sec("PIPES (proposed)");
        lg_sw(CLR_BLUE, -1, "supply in the floor");
        lg_sw(CLR_BLUE, CLR_BROWN, "supply + drain");
        lg_sw(CLR_TRUE_BLUE, CLR_BROWN, "stack (in a wall)");
        lg_sw(CLR_RED, -1, "stopcock on it");
        lg_sw(CLR_YELLOW, -1, "to the street (z 0)");
        if (!plumbS.pipes) lg_sw(CLR_DARK_GREY, -1, "no pipes laid yet");
    } else if (overlay == 5) {
        lg_sec("AT NIGHT (23:00)");
        lg_sw(CLR_INDIGO, -1, "public, watched");
        lg_sw(CLR_DARK_GREY, -1, "public, unwatched");
        lg_sw(CLR_DARK_RED, -1, "hiding spot");
        lg_sw(CLR_DARK_GREY, CLR_ORANGE, "rough sleeper's spot");
        lg_sw(CLR_DARK_GREY, CLR_GREEN, "a way home");
        lg_sw(CLR_BROWNISH_BLACK, -1, "locked away");
    } else {
        lg_sec("REACH");
        lg_sw(CLR_MEDIUM_GREEN, -1, "walkable from street");
        lg_sw(CLR_RED, -1, "can't get here");
    }
    // ---- production ----
    if (worksHere || beltsHere) {
        lg_sec("PRODUCTION");
        for (int t = 0; t < NK_WS_TYPE_COUNT; t++) if (wsType[t]) {
            lg_flow(8); rectfill(lx, ly - 1, 7, 7, CLR_DARK_BLUE); char s2[2] = { (char)(nk_ws_name(t)[0] - 32), 0 };
            font(FONT_TINY); print(s2, lx + 2, ly, CLR_WHITE); font(FONT_SMALL); print(nk_ws_name(t), lx + 11, ly, CLR_WHITE); ly += 8; }
        if (worksHere) { lg_sw(CLR_ORANGE, -1, "work tile"); lg_sw(CLR_GREEN, -1, "output tile"); }
        if (beltsHere) { lg_flow(7); rectfill(lx, ly, 7, 6, CLR_DARKER_GREY); line(lx + 1, ly + 3, lx + 5, ly + 3, CLR_YELLOW); pset(lx + 4, ly + 2, CLR_YELLOW); pset(lx + 4, ly + 4, CLR_YELLOW);
                         print("conveyor belt", lx + 11, ly, CLR_WHITE); ly += 7; }
    }
    // ---- furniture: navkit's own, then the proposed (pink: navkit lacks it) ----
    int anyNav = 0, anyProp = 0;
    for (int k = 0; k < 2; k++) for (int t = 0; t < NB_TYPES; t++) if (thingHas[k][t]) { if (k == NB_FURN && NK_IS_PROPOSED(t)) anyProp = 1; else anyNav = 1; }
    if (anyNav) {
        lg_sec("NAVKIT");
        for (int t = 0; t < NB_TYPES; t++) if (thingHas[NB_FURN][t] && !NK_IS_PROPOSED(t)) lg_gl(NB_FURN, t, nk_furn_name(t));
        for (int t = 0; t < NB_TYPES; t++) if (thingHas[NB_WS][t]) lg_gl(NB_WS, t, nk_ws_name(t));
    }
    if (anyProp) {
        lg_sec("PROPOSED");
        for (int t = NK_PROPOSED; t < NKP_FURN_END; t++) if (thingHas[NB_FURN][t]) lg_gl(NB_FURN, t, lg_pretty(nk_furn_name(t)));
    }
    if (thingHas[NB_ANIMAL][NK_ANIMAL_GRAZER] || thingHas[NB_ANIMAL][NK_ANIMAL_PREDATOR]) {
        lg_sec("ANIMALS (navkit)");
        if (thingHas[NB_ANIMAL][NK_ANIMAL_GRAZER]) lg_gl(NB_ANIMAL, NK_ANIMAL_GRAZER, "a grazer: a cow");
        if (thingHas[NB_ANIMAL][NK_ANIMAL_PREDATOR]) lg_gl(NB_ANIMAL, NK_ANIMAL_PREDATOR, "a predator");
    }
    hover_line(MAPH + 2);
}
static void bn_draw(void) {
    cls(CLR_BLACK);
    ui_begin();                 // ui.h: snapshot input before the top-bar buttons
    draw_map();
    if (genome[0]) {   // what the seed chose: a strip across the top of the map
        font(FONT_SMALL);
        char g[300]; snprintf(g, sizeof g, "seed chose: %s", genome);
        char *second = 0;   // too long for one line: break at the last comma that fits
        if (text_width(g) > SCREEN_W - 8) for (char *c = g + strlen(g) - 1; c > g; c--) {
            if (*c != ',') continue;
            char keep = c[1]; c[1] = 0; int fits = text_width(g) <= SCREEN_W - 8; c[1] = keep;
            if (fits) { c[1] = 0; second = c + 2; while (*second == ' ') second++; break; }
        }
        int w = text_width(g), w2 = second ? text_width(second) : 0; if (w2 > w) w = w2;
        rectfill(2, TB + 1, w + 4, second ? 15 : 8, CLR_BLACK);
        print(g, 4, TB + 2, CLR_LIGHT_GREY); if (second) print(second, 12, TB + 9, CLR_LIGHT_GREY);
    }
    draw_topbar();
    if (legend) draw_legend(); else draw_panel();
    font(FONT_NORMAL);
    ui_end();                   // ui.h: resolve clicks against the buttons drawn above
}
#endif
