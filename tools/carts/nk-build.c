/* de:meta
{
  "slug": "nk-build",
  "title": "NavKit building generator: galerijflat",
  "status": "active",
  "created": "2026-11-23",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": ["dungeon-generation"],
  "lineage": "The stamping step navkit's island.md says is missing: lot in, building out, in navkit's own cell vocabulary (runtime/nkbuild/). First of a 1999 city catalogue; design in docs/design/nk-building-generator.md. The galerijflat archetype comes from docs/design/galerijflat.md.",
  "description": {
    "summary": "Rules grow a Dutch gallery-access apartment slab, cell for cell in navkit's world format, and navkit's own room detector judges it.",
    "detail": "Lot in, building out: a plinth of storage boxes and a bike shed, a stair and lift core (stairs are navkit ramps, the roof hatch a ladder), an open gallery on every floor, and flats whose size picks a household that picks the furniture. Everything is navkit's CellType / MaterialType / FurnitureType / WorkshopType with the same numbers. What 1999 needs and navkit lacks (concrete, railings, sofas, double beds) is written as PROPOSED vocabulary and counted into the 'navkit would need' list. The checks re-run a faithful port of navkit's room detector: OK = navkit names the room right, GAP = navkit's vocabulary can't say it yet, BUG = the generator's fault (a leak, a merge, something unreachable).",
    "controls": "Q / E level down / up · SPACE new seed · [ ] floors · - = lot width · M flat mix · R core left/right · TAB overlay (plan / navkit verdict / navkit rooms / reach) · L legend on/off · wheel or Z / X zoom · right-drag pan · hover a cell for details"
  }
}
de:meta */
#include <stdio.h>
#include "studio.h"
#include "nkbuild/nav.h"
#include "nkbuild/check.h"
#include "nkbuild/galerij.h"
#include "nkbuild/caps.h"

// nk-build — the building generator bench. See runtime/nkbuild/*.h for the contract.
//
//   [ map: one z-level, top-down, navkit-style; the street runs along the bottom              ]
//   [ lot + controls | navkit's verdict, findings counted | navkit would need (wishlist)       ]

#define MAPH 176
static Prefab pf;
static GalLot lot = { 70, 22, 4, 1, 0, 1 };
static NbScore score;
static NbHomeScore homes;
static int level = 1, overlay = 0, zoom = 0, legend = 1;
static float panX = 0, panY = 0;
static int seedsTried, seedsBuggy, seedsWorst;
static const char *OVL[] = { "plan", "navkit verdict", "navkit rooms", "reach" };

static void rebuild(void) {
    gal_build(&pf, &lot);
    score = nb_judge(&pf);
    homes = nb_homes(&pf);
    nb_wishlist(&pf);
    nb_wish_caps(&pf);
    if (level >= pf.d) level = pf.d - 1;
}

// many seeds at the current lot: how often does the generator make a BUG?
static void sweep(void) {
    static Prefab tmp; GalLot l = lot; seedsTried = 40; seedsBuggy = 0; seedsWorst = 0;
    for (int s = 1; s <= seedsTried; s++) {
        l.seed = 1000 + s; gal_build(&tmp, &l);
        NbScore sc = nb_judge(&tmp);
        NbHomeScore hs = nb_homes(&tmp);
        int homeFail = 0; for (int c = 0; c < HC_COUNT; c++) homeFail |= hs.can[c] < hs.flats;
        if (sc.bug || sc.unitsReach < sc.units || homeFail) { seedsBuggy++; if (!seedsWorst) seedsWorst = l.seed; }
    }
}

void init(void) { rebuild(); sweep(); rebuild(); }

void update(void) {
    int changed = 0, lotChanged = 0;
    if (keyp('Q') && level > 0) level--;
    if (keyp('E') && level < pf.d - 1) level++;
    if (keyp(KEY_SPACE)) { lot.seed++; changed = 1; }
    if (keyp('[') && lot.floors > 1) { lot.floors--; lotChanged = 1; }
    if (keyp(']') && lot.floors < 13) { lot.floors++; lotChanged = 1; }
    if (keyp('-') && lot.lotW > 24) { lot.lotW -= 2; lotChanged = 1; }
    if (keyp('=') && lot.lotW < NB_W) { lot.lotW += 2; lotChanged = 1; }
    if (keyp('M')) { lot.mix = (lot.mix + 1) % 3; lotChanged = 1; }
    if (keyp('R')) { lot.towerRight ^= 1; lotChanged = 1; }
    if (keyp(KEY_TAB)) overlay = (overlay + 1) % 4;
    if (keyp('L')) legend ^= 1;
    float wh = mouse_wheel();
    if ((wh > 0 || keyp('Z')) && zoom < 8) zoom++;
    if ((wh < 0 || keyp('X')) && zoom > -3) zoom--;
    static int lmx, lmy;
    if (mouse_down(1)) { panX += mouse_x() - lmx; panY += mouse_y() - lmy; }
    lmx = mouse_x(); lmy = mouse_y();
    if (changed || lotChanged) rebuild();
    if (lotChanged) { sweep(); rebuild(); }
#ifdef DE_TRACE
    watch("rooms", "%d", score.rooms); watch("ok", "%d", score.ok); watch("gap", "%d", score.gap);
    watch("bug", "%d", score.bug); watch("stairs", "%d", score.unitsStairs); watch("units", "%d/%d", score.unitsReach, score.units);
    watch("buggySeeds", "%d/%d", seedsBuggy, seedsTried); watch("misfit", "%d", gal_misfit);
    for (int c = 0; c < HC_COUNT; c++) watch(hc_name(c), "%d/%d", homes.can[c], homes.flats);
#endif
}

// ---------- drawing ----------
static int cs, ox, oy;
static int room_tint(int kind) {
    switch (kind) {
    case RK_LIVING: return CLR_LIGHT_PEACH; case RK_KITCHEN: return CLR_LIGHT_YELLOW; case RK_BEDROOM: return CLR_PEACH;
    case RK_BATH: case RK_WC: return CLR_BLUE; case RK_HALL: return CLR_MEDIUM_GREY; case RK_STORAGE: return CLR_INDIGO;
    case RK_BIKES: return CLR_MAUVE; case RK_LOBBY: return CLR_LIGHT_GREY; case RK_GALLERY: case RK_BALCONY: return CLR_WHITE;
    case RK_ROOF: return CLR_DARK_GREY; default: return CLR_LIGHT_GREY;
    }
}
static int verdict_col(int v) { return v == NF_OK ? CLR_MEDIUM_GREEN : v == NF_GAP ? CLR_YELLOW : CLR_RED; }
static int det_col(int id) {
    static const int c[] = { CLR_PEACH, CLR_BLUE, CLR_LIME_GREEN, CLR_ORANGE, CLR_PINK, CLR_LIGHT_YELLOW, CLR_INDIGO, CLR_GREEN };
    if (!id) return CLR_DARK_GREY;
    int t = nb_dets[id].type;
    return t == NT_GENERIC ? c[id % 8] : t == NT_BEDROOM ? CLR_PEACH : t == NT_KITCHEN ? CLR_ORANGE :
           t == NT_DINING ? CLR_LIME_GREEN : t == NT_STORAGE ? CLR_INDIGO : t == NT_BARRACKS ? CLR_PINK : CLR_WHITE;
}
static char thing_glyph(const NbThing *t, int *col) {
    *col = CLR_DARK_BROWN;
    if (t->kind == NB_WS) { *col = CLR_DARK_RED; return t->type == NK_WS_STOVE ? 'K' : t->type == NK_WS_COUNTER ? 'C' : 'W'; }
    switch (t->type) {
    case NK_FURN_PLANK_BED: return 'b'; case NKP_FURN_DOUBLE_BED: return 'B'; case NK_FURN_CHAIR: return 'h';
    case NK_FURN_TABLE: return 'T'; case NK_FURN_TOILET: *col = CLR_TRUE_BLUE; return 'w';
    case NK_FURN_TAP: *col = CLR_TRUE_BLUE; return 't'; case NKP_FURN_WARDROBE: return 'A'; case NKP_FURN_DESK: return 'd';
    case NKP_FURN_SOFA: *col = CLR_DARK_PURPLE; return 'S'; case NKP_FURN_TV: *col = CLR_DARKER_BLUE; return 'v';
    case NKP_FURN_BATH: *col = CLR_TRUE_BLUE; return 'U'; case NKP_FURN_SINK: *col = CLR_TRUE_BLUE; return 's';
    case NKP_FURN_FRIDGE: *col = CLR_DARK_BLUE; return 'F'; case NKP_FURN_BIKE_RACK: *col = CLR_DARK_GREY; return '%';
    case NKP_FURN_MAILBOX: *col = CLR_DARK_GREY; return 'm';
    }
    return '?';
}

static void draw_map(void) {
    int fit = SCREEN_W / pf.w; int fh = MAPH / (pf.h ? pf.h : 1); if (fh < fit) fit = fh; if (fit < 2) fit = 2;
    cs = fit + zoom; if (cs < 2) cs = 2;
    ox = (SCREEN_W - pf.w * cs) / 2 + (int)panX; oy = (MAPH - pf.h * cs) / 2 + (int)panY;
    clip(0, 0, SCREEN_W, MAPH);
    rectfill(0, 0, SCREEN_W, MAPH, level == 0 ? CLR_DARK_GREEN : CLR_DARKER_BLUE);
    int z = level;
    for (int y = 0; y < pf.h; y++) for (int x = 0; x < pf.w; x++) {
        const NbCell *c = &pf.c[z][y][x];
        int px = ox + x * cs, py = oy + y * cs, col = -1;
        int walk = pf_walkable(&pf, x, y, z);
        switch (c->cell) {
        case NK_CELL_WALL:   col = c->wallMat == NK_MAT_BRICK ? CLR_DARK_BROWN : c->wallMat == NKP_MAT_CONCRETE ? CLR_DARK_GREY : CLR_DARKER_GREY; break;
        case NK_CELL_WINDOW: col = CLR_BLUE; break;
        case NK_CELL_DOOR:   col = CLR_ORANGE; break;
        case NKP_CELL_RAILING: col = CLR_LIGHT_GREY; break;
        case NK_CELL_ELEVATOR: col = CLR_TRUE_BLUE; break;
        default: break;
        }
        if (col >= 0) {
            rectfill(px, py, cs, cs, col);
            if (c->cell == NKP_CELL_RAILING && cs >= 4) rectfill(px + 1, py + 1, cs - 2, cs - 2, CLR_DARKER_BLUE);
            if (c->cell == NK_CELL_WINDOW && cs >= 4) rectfill(px + 1, py + cs / 2, cs - 2, 1, CLR_WHITE);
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
        if (overlay == 1 && c->room) base = verdict_col(nb_judged[c->room].verdict);
        if (overlay == 2) base = det_col(nb_det[z][y][x]);
        if (overlay == 3) base = nb_reachable[z][y][x] ? CLR_MEDIUM_GREEN : CLR_RED;
        rectfill(px, py, cs, cs, base);
        if (cs >= 5 && !(overlay == 0 && !c->room)) pset(px, py, CLR_MEDIUM_GREY);
        if (nk_is_ramp(c->cell)) {
            rectfill(px, py, cs, cs, CLR_YELLOW);
            int up = c->cell == NK_CELL_RAMP_N;
            for (int i = 0; i < cs / 2; i++) line(px + cs / 2 - i, py + (up ? i + 1 : cs - 2 - i), px + cs / 2 + i, py + (up ? i + 1 : cs - 2 - i), CLR_DARK_BROWN);
        }
        if (nk_is_ladder(c->cell)) { rectfill(px, py, cs, cs, CLR_PEACH); for (int i = 1; i < cs; i += 2) line(px, py + i, px + cs - 1, py + i, CLR_DARK_BROWN); }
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
    // stockpiles
    for (int i = 0; i < pf.npile; i++) {
        const NbPile *s = &pf.pile[i]; if (s->z != z) continue;
        rect(ox + s->x * cs, oy + s->y * cs, s->w * cs, s->h * cs, CLR_GREEN);
    }
    clip(0, 0, 0, 0);
    font(FONT_SMALL);
    print(str("z %d/%d  %s", z, pf.d - 1, z == 0 ? "ground: plinth" : z == pf.d - 1 ? "roof" : "dwelling floor"), 3, 3, CLR_WHITE);
    const char *ov = str("overlay: %s (TAB)", OVL[overlay]);
    print(ov, SCREEN_W - 3 - text_width(ov), 3, CLR_WHITE);
    const char *lg = legend ? "L: hide legend" : "L: legend";
    print(lg, SCREEN_W - 3 - text_width(lg), 10, CLR_LIGHT_YELLOW);
}

// hover: two lines along the bottom of the map. Line 1 = the cell and its room; line 2 = the
// thing on it (and what it provides) or, if none, the flat's household and what it can do.
static void hover_line(int y) {
    (void)y;
    int mx = mouse_x(), my = mouse_y();
    if (my >= MAPH || cs <= 0) return;
    int x = (mx - ox) / cs, yy = (my - oy) / cs, z = level;
    if (mx < ox || my < oy || !pf_in(&pf, x, yy, z)) return;
    const NbCell *c = &pf.c[z][yy][x];
    char a[200], b[200]; int n = 0, m = 0; b[0] = 0;
    n += snprintf(a + n, sizeof a - n, "(%d,%d,%d) %s", x, yy, z, nk_cell_name(c->cell));
    if (c->cell != NK_CELL_AIR) n += snprintf(a + n, sizeof a - n, " %s", nk_mat_name(c->wallMat));
    if (c->flags & NB_FLOOR) n += snprintf(a + n, sizeof a - n, ", floor %s", nk_mat_name(c->floorMat));
    if (c->room) {
        NbRoom *r = &pf.room[c->room]; NbJudge *j = &nb_judged[c->room];
        n += snprintf(a + n, sizeof a - n, "  |  %s", rk_name(r->kind));
        if (r->unit) n += snprintf(a + n, sizeof a - n, " of flat %d", r->unit);
        n += snprintf(a + n, sizeof a - n, ", navkit says %s", j->det ? nt_name(j->ntype) : "not a room");
    }
    int ti = pf_thing_at(&pf, x, yy, z);
    if (ti >= 0) {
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
        for (int i = 0; i < gal_nunits; i++) {
            GalUnit *u = &gal_units[i];
            if (pf.room[c->room].unit != u->id) continue;
            NbHome *hm = &nb_home[u->id];
            m += snprintf(b + m, sizeof b - m, "flat %d: %d-bed, %s (%d)  can:", u->id, u->beds, hh_name(u->household), hm->people);
            for (int k = 0; k < HC_COUNT && m < 190; k++) if (k != HC_SLEEP && k != HC_TABLE)
                m += snprintf(b + m, sizeof b - m, " %s%s", hm->can[k] ? "" : "NO ", hc_name(k));
            m += snprintf(b + m, sizeof b - m, "  beds %d/%d  at table %d/%d", hm->sleeps, hm->people, hm->tableSeats, hm->people);
            break;
        }
    }
    int lines = b[0] ? 2 : 1, top = my > MAPH / 2 ? 18 : MAPH - 1 - lines * 8;   // stay out of the way of the pointer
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
    static const char *MIX[] = { "small flats", "mixed", "family flats" };
    print("GALERIJFLAT", x, y, CLR_ORANGE); y += 9;
    print(str("lot %dx%d m", lot.lotW, lot.lotH), x, y, CLR_WHITE); y += 7;
    print(str("seed %u", lot.seed), x, y, CLR_WHITE); y += 7;
    print(str("%d floors + plinth", lot.floors), x, y, CLR_WHITE); y += 7;
    print(str("mix: %s", MIX[lot.mix]), x, y, CLR_WHITE); y += 7;
    print(str("core: %s", lot.towerRight ? "right" : "left"), x, y, CLR_WHITE); y += 7;
    int b1 = 0, b2 = 0, b3 = 0; int hh[HH_COUNT] = { 0 };
    for (int i = 0; i < gal_nunits; i++) { int b = gal_units[i].beds; b1 += b == 1; b2 += b == 2; b3 += b == 3; hh[gal_units[i].household]++; }
    print(str("%d flats", gal_nunits), x, y, CLR_LIGHT_GREY); y += 7;
    print(str("%d/%d/%d 1/2/3-bed", b1, b2, b3), x, y, CLR_LIGHT_GREY); y += 7;
    print(str("%d single %d couple", hh[HH_SINGLE], hh[HH_COUPLE]), x, y, CLR_LIGHT_GREY); y += 7;
    print(str("%d elderly %d family", hh[HH_ELDERLY], hh[HH_FAMILY]), x, y, CLR_LIGHT_GREY); y += 7;
    print(str("%d storage boxes", pf.npile), x, y, CLR_LIGHT_GREY); y += 9;
    print("Q/E level SPC seed", x, y, CLR_DARK_GREY); y += 7;
    print("[] floors -= width", x, y, CLR_DARK_GREY); y += 7;
    print("M mix R core TAB", x, y, CLR_DARK_GREY);
    // column 2: navkit's verdict
    x = 104; y = y0 + 11;
    print("NAVKIT'S VERDICT", x, y, CLR_ORANGE); y += 9;
    print(str("%d rooms:", score.rooms), x, y, CLR_WHITE);
    int tx = x + 40;
    tx = print(str("%d ok ", score.ok), tx, y, CLR_MEDIUM_GREEN);
    tx = print(str("%d gap ", score.gap), tx, y, CLR_YELLOW);
    print(str("%d bug", score.bug), tx, y, score.bug ? CLR_RED : CLR_DARK_GREY); y += 7;
    print(str("flats reachable %d/%d, by stairs %d", score.unitsReach, score.units, score.unitsStairs), x, y, score.unitsStairs == score.units ? CLR_MEDIUM_GREEN : CLR_RED);
    y += 7;
    {   // HOMES: what each flat's household can do there (the station model)
        int hx = x; hx = print(str("%d homes can:", homes.flats), hx, y, CLR_WHITE) + 4;
        for (int c = 0; c < HC_COUNT; c++) {
            const char *t = homes.can[c] == homes.flats ? hc_name(c) : str("%s %d", hc_name(c), homes.can[c]);
            hx = print(t, hx, y, homes.can[c] == homes.flats ? CLR_MEDIUM_GREEN : CLR_RED) + 5;
        }
        y += 7;
    }
    print(str("40 seeds at this lot: %d with a bug", seedsBuggy), x, y, seedsBuggy ? CLR_RED : CLR_MEDIUM_GREEN); y += 7;
    if (gal_misfit) {
        char b[160]; int n = snprintf(b, sizeof b, "no spot:");
        for (int k = 0; k < 2; k++) for (int t = 0; t < 256; t++) if (gal_misfit_by[k][t] && n < 150)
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
    if (nb_nuntyped) { print(str("no room type x%d:", nb_nuntyped), x, y, CLR_YELLOW); y += 7; print(nb_untyped, x + 8, y, CLR_YELLOW); y += 7; }
    y += 2;
    for (int pass = NF_BUG; pass >= NF_GAP; pass--)
        for (int i = 0; i < nb_nfind && y < SCREEN_H - 14; i++) {
            if (nb_find[i].sev != pass) continue;
            print(str("%s x%d", nb_find[i].msg, nb_find[i].count), x, y, pass == NF_BUG ? CLR_RED : CLR_YELLOW); y += 7;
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
static int lx, ly, lcol;
static void lg_head(const char *t) { print(t, lx, ly, CLR_ORANGE); ly += 9; }
static void lg_col(int x) { lx = x; ly = MAPH + 12; }
static void lg_swatch(int col, int inner, const char *label) {   // inner = -1: none
    rectfill(lx, ly, 7, 6, col);
    if (inner >= 0) rectfill(lx + 1, ly + 1, 5, 4, inner);
    print(label, lx + 11, ly, CLR_WHITE); ly += 8;
}
static void lg_glyph(int kind, int type, const char *label) {
    NbThing t = { kind, type, 0, 0, 0 }; int col; char g = thing_glyph(&t, &col); char s[2] = { g, 0 };
    rectfill(lx, ly - 1, 7, 7, CLR_WHITE);
    font(FONT_TINY); print(s, lx + 2, ly, col); font(FONT_SMALL);
    if (NK_IS_PROPOSED(type) && kind == NB_FURN) pset(lx + 6, ly - 1, CLR_PINK);
    print(label, lx + 11, ly, NK_IS_PROPOSED(type) && kind == NB_FURN ? CLR_PINK : CLR_WHITE); ly += 8;
}
static void draw_legend(void) {
    rectfill(0, MAPH, SCREEN_W, SCREEN_H - MAPH, CLR_BROWNISH_BLACK);
    font(FONT_SMALL);
    lx = 4; ly = MAPH + 12;
    lg_head("CELLS");
    lg_swatch(CLR_DARK_BROWN, -1, "brick wall");
    lg_swatch(CLR_DARK_GREY, -1, "concrete wall");
    rectfill(lx, ly, 7, 6, CLR_BLUE); rectfill(lx + 1, ly + 3, 5, 1, CLR_WHITE); print("window", lx + 11, ly, CLR_WHITE); ly += 8;
    lg_swatch(CLR_ORANGE, -1, "door");
    lg_swatch(CLR_LIGHT_GREY, CLR_DARKER_BLUE, "railing");
    lg_swatch(CLR_TRUE_BLUE, -1, "lift shaft");
    rectfill(lx, ly, 7, 6, CLR_YELLOW); line(lx + 3, ly + 1, lx + 3, ly + 1, CLR_DARK_BROWN); line(lx + 2, ly + 2, lx + 4, ly + 2, CLR_DARK_BROWN);
    line(lx + 1, ly + 3, lx + 5, ly + 3, CLR_DARK_BROWN); print("stair, arrow=up", lx + 11, ly, CLR_WHITE); ly += 8;
    rectfill(lx, ly, 7, 6, CLR_PEACH); for (int i = 1; i < 6; i += 2) line(lx, ly + i, lx + 6, ly + i, CLR_DARK_BROWN); print("ladder to roof", lx + 11, ly, CLR_WHITE); ly += 8;
    lg_swatch(CLR_DARKER_GREY, -1, "wall one below");
    lg_swatch(CLR_DARKER_BLUE, -1, "open air");
    lg_col(100);
    if (overlay == 0) {
        lg_head("ROOMS (floor)");
        lg_swatch(CLR_LIGHT_PEACH, -1, "living room");
        lg_swatch(CLR_PEACH, -1, "bedroom");
        lg_swatch(CLR_LIGHT_YELLOW, -1, "kitchen");
        lg_swatch(CLR_BLUE, -1, "bathroom / wc");
        lg_swatch(CLR_MEDIUM_GREY, -1, "hall / corridor");
        lg_swatch(CLR_LIGHT_GREY, -1, "lobby + stairs");
        lg_swatch(CLR_INDIGO, -1, "storage box");
        lg_swatch(CLR_MAUVE, -1, "bike shed");
        lg_swatch(CLR_WHITE, -1, "gallery/balcony");
        lg_swatch(CLR_DARK_GREY, -1, "roof / street");
        lg_swatch(CLR_DARK_GREEN, -1, "ground");
        rect(lx, ly, 7, 6, CLR_GREEN); print("stockpile zone", lx + 11, ly, CLR_WHITE); ly += 8;
    } else if (overlay == 1) {
        lg_head("NAVKIT VERDICT");
        lg_swatch(CLR_MEDIUM_GREEN, -1, "OK: navkit knows");
        lg_swatch(CLR_YELLOW, -1, "GAP: navkit has");
        print("no word for it", lx + 11, ly, CLR_LIGHT_GREY); ly += 8;
        lg_swatch(CLR_RED, -1, "BUG: our fault");
        print("leak / no way in", lx + 11, ly, CLR_LIGHT_GREY); ly += 8;
        ly += 4; print("the reasons: press", lx, ly, CLR_LIGHT_GREY); ly += 7;
        print("L for the panel", lx, ly, CLR_LIGHT_GREY);
    } else if (overlay == 2) {
        lg_head("NAVKIT'S ROOMS");
        print("navkit's own room", lx, ly, CLR_LIGHT_GREY); ly += 7;
        print("detector says:", lx, ly, CLR_LIGHT_GREY); ly += 9;
        lg_swatch(CLR_PEACH, -1, "BEDROOM 1 bed");
        lg_swatch(CLR_PINK, -1, "BARRACKS 2+ beds");
        lg_swatch(CLR_ORANGE, -1, "KITCHEN");
        lg_swatch(CLR_LIME_GREEN, -1, "DINING tbl+chair");
        lg_swatch(CLR_INDIGO, -1, "STORAGE pile");
        lg_swatch(CLR_BLUE, CLR_GREEN, "GENERIC: own");
        print("colour per room", lx + 11, ly, CLR_LIGHT_GREY); ly += 8;
        lg_swatch(CLR_DARK_GREY, -1, "not a room");
    } else {
        lg_head("REACH");
        lg_swatch(CLR_MEDIUM_GREEN, -1, "walkable from");
        print("the street", lx + 11, ly, CLR_LIGHT_GREY); ly += 8;
        lg_swatch(CLR_RED, -1, "can't get here");
    }
    lg_col(214);
    lg_head("FURNITURE (navkit)");
    lg_glyph(NB_FURN, NK_FURN_PLANK_BED, "bed");
    lg_glyph(NB_FURN, NK_FURN_TABLE, "table");
    lg_glyph(NB_FURN, NK_FURN_CHAIR, "chair");
    lg_glyph(NB_FURN, NK_FURN_TOILET, "toilet");
    lg_glyph(NB_FURN, NK_FURN_TAP, "tap");
    lg_glyph(NB_WS, NK_WS_STOVE, "stove (workshop)");
    lg_glyph(NB_WS, NK_WS_COUNTER, "counter (workshop)");
    ly += 3;
    print("pink = PROPOSED:", lx, ly, CLR_PINK); ly += 7;
    print("navkit lacks it", lx, ly, CLR_PINK);
    lg_col(330);
    lg_head("PROPOSED (not in navkit)");
    lg_glyph(NB_FURN, NKP_FURN_DOUBLE_BED, "double bed");
    lg_glyph(NB_FURN, NKP_FURN_WARDROBE, "wardrobe");
    lg_glyph(NB_FURN, NKP_FURN_DESK, "desk");
    lg_glyph(NB_FURN, NKP_FURN_SOFA, "sofa");
    lg_glyph(NB_FURN, NKP_FURN_TV, "TV");
    lg_glyph(NB_FURN, NKP_FURN_FRIDGE, "fridge");
    lg_glyph(NB_FURN, NKP_FURN_BATH, "bath");
    lg_glyph(NB_FURN, NKP_FURN_SINK, "sink");
    lg_glyph(NB_FURN, NKP_FURN_BIKE_RACK, "bike rack");
    lg_glyph(NB_FURN, NKP_FURN_MAILBOX, "mailboxes");
    lx = 4; ly = SCREEN_H - 8;
    print("hover any cell for its exact navkit cell, material, room and verdict", lx, ly, CLR_DARK_GREY);
    hover_line(MAPH + 2);
}

void draw(void) {
    cls(CLR_BLACK);
    draw_map();
    if (legend) draw_legend(); else draw_panel();
    font(FONT_NORMAL);
}
