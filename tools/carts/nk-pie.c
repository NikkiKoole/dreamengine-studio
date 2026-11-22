/* de:meta
{
  "slug": "nk-pie",
  "title": "NavKit sketch: pie menu vs list",
  "status": "active",
  "created": "2026-11-21",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 5 (docs/design/navkit-ui-sketches.md), built from NavKit's docs/todo/ui/pie-menu.md; shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "Does the pie menu still 'feel too big' once you can use it? Pie vs plain list, timed.",
    "detail": "The pie menu on its own: a tree, a stove, a person and the ground each have their own ring at fixed compass positions, with sub-rings (Gather, Cook, Talk, Build, Plant). Press-drag-release with a dead zone; flick before the ring appears and it never draws (mark-ahead, counted as a blind pick); a quick click keeps it open instead. Tab flips to a plain list menu with the same items. A drill asks for a pick ('Stove > Cook > Bread') and times every one, per menu style, so the two can be compared. 1 2 3 change the ring size. FINDINGS: (1) Judging the pick by direction from the PRESS point solves the screen edge without warping the cursor; a virtual-pointer dot covers the case where the clamped ring and the pointer disagree. (2) Mark-ahead works: 'up, then up' = Build > Wall in one blind stroke (~0.07 s), with a 0.35 s rest as the novice path. (3) The ring is big (72-100 px on a 200 px screen) but only exists while the button is held, so 'too big' is about the build catalog as a root, not object verbs. (4) Words need the size-3 ring at 7 slices; icons fit size 2. (5) Played by the maker 2026-11-22: fine.",
    "controls": "Press on a tree / stove / person / ground and drag toward a slice, release to pick (or flick without waiting) · quick click: menu stays open, click a slice · Tab: pie / list · 1 2 3 ring size · I icons / words · T drill on/off · R reset times · Esc cancel"
  }
}
de:meta */
#include <stdio.h>
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-pie — NavKit UI sketch 5: the pie menu, on its own, against a plain list.
//
// NavKit parked its pie menu because it "feels too big". This sketch makes it usable the way the
// research says it should be (docs/todo/ui/pie-menu.md in NavKit): press-drag-release, a dead
// zone, max 8 slices at FIXED compass positions per object, sub-rings, mark-ahead (a fast flick
// picks without the ring ever drawing), unrotated labels. Then it times you, against a list.
//
// One idea beyond the doc: the pick is judged by the DIRECTION you moved from where you pressed,
// not by where the ring is drawn. So at a screen edge the ring can be drawn pushed inward without
// warping the cursor, and a flick still means the same thing everywhere.

#define TOPH 12
#define BOTY 178

// ---- the menus ---------------------------------------------------------------------------------
// slot = compass position: 0 N, 1 NE, 2 E, 3 SE, 4 S, 5 SW, 6 W, 7 NW. Never rearranged.
typedef struct Menu Menu;
typedef struct { const char *label; int icon, slot; const Menu *sub; int act; } Item;
struct Menu { const char *title; int n; Item it[8]; };

enum { A_NONE, A_CHOP, A_WALL, A_FLOOR, A_WALK, A_PLANT_TREE, A_PLANT_BUSH };

static const Menu M_GATHER = {"gather", 3, {{"Branches", NKI_STICK, 0, 0, 0}, {"Leaves", NKI_LEAF, 2, 0, 0}, {"Sapling", NKI_BERRY, 6, 0, 0}}};
static const Menu M_TREE   = {"tree", 4, {{"Gather", NKI_STICK, 0, &M_GATHER, 0}, {"Chop", NKI_AXE, 2, 0, A_CHOP},
                                          {"Info", NKI_EYE, 4, 0, 0}, {"Admire", NKI_HUG, 6, 0, 0}}};
static const Menu M_COOK   = {"cook", 4, {{"Stew", NKI_HUNGER, 0, 0, 0}, {"Bread", NKI_BUY, 2, 0, 0}, {"Roast", NKI_FIRE, 4, 0, 0}, {"Tea", NKI_THIRST, 6, 0, 0}}};
static const Menu M_STOVE  = {"stove", 4, {{"Cook", NKI_HUNGER, 0, &M_COOK, 0}, {"Bills", NKI_PENCIL, 2, 0, 0},
                                           {"Remove", NKI_BUILD, 4, 0, 0}, {"Clean", NKI_ERASER, 6, 0, 0}}};
static const Menu M_TALK   = {"talk", 3, {{"Chat", NKI_CHAT, 0, 0, 0}, {"Joke", NKI_MOOD_HAPPY, 2, 0, 0}, {"Hug", NKI_HUG, 6, 0, 0}}};
static const Menu M_PERSON = {"person", 6, {{"Follow", NKI_WALK, 0, 0, 0}, {"Talk", NKI_CHAT, 1, &M_TALK, 0}, {"Needs", NKI_HUNGER, 2, 0, 0},
                                            {"Cancel", NKI_ERASER, 4, 0, 0}, {"Draft", NKI_LIVE, 6, 0, 0}, {"Info", NKI_EYE, 7, 0, 0}}};
static const Menu M_BUILD  = {"build", 4, {{"Wall", NKI_RECT, 0, 0, A_WALL}, {"Floor", NKI_RECTFILL, 2, 0, A_FLOOR}, {"Ladder", NKI_LINE, 4, 0, 0}, {"Door", NKI_BUILD, 6, 0, 0}}};
static const Menu M_PLANT  = {"plant", 3, {{"Tree", NKI_LEAF, 0, 0, A_PLANT_TREE}, {"Bush", NKI_BERRY, 2, 0, A_PLANT_BUSH}, {"Grass", NKI_STICK, 6, 0, 0}}};
static const Menu M_GROUND = {"ground", 7, {{"Build", NKI_BUILD, 0, &M_BUILD, 0}, {"Stockpile", NKI_FILL, 1, 0, 0}, {"Mine", NKI_STONE, 2, 0, 0},
                                            {"Info", NKI_EYE, 4, 0, 0}, {"Plant", NKI_LEAF, 5, &M_PLANT, 0}, {"Walk here", NKI_WALK, 6, 0, A_WALK},
                                            {"Channel", NKI_LINE, 3, 0, 0}}};
enum { O_TREE, O_STOVE, O_PERSON, O_GROUND, O_COUNT };
static const Menu *OBJ_MENU[O_COUNT] = {&M_TREE, &M_STOVE, &M_PERSON, &M_GROUND};
static const char *OBJ_NAME[O_COUNT] = {"Tree", "Stove", "Person", "Ground"};

// ---- settings + stats ----------------------------------------------------------------------------
static bool use_list = false, icons = true, drill = true;
static int  size = 1;
static const int RIN[3] = {7, 9, 12}, ROUT[3] = {26, 36, 50};
typedef struct { int n, err, blind; float sum; } Stat;
static Stat stat[2];                                 // [0] pie, [1] list
static char last_msg[96]; static int last_col; static float last_t;
static char toast[48]; static float toast_t;

// drill task: an object + a path of one or two item indices
static int task_obj, task_i0, task_i1;
static void new_task(void) {
    int o, i0, i1 = -1;
    do { o = rnd(O_COUNT); } while (o == task_obj && rnd(3));
    const Menu *m = OBJ_MENU[o];
    i0 = rnd(m->n);
    if (m->it[i0].sub) i1 = rnd(m->it[i0].sub->n);
    task_obj = o; task_i0 = i0; task_i1 = i1;
}
static const char *task_text(void) {
    const Menu *m = OBJ_MENU[task_obj];
    if (task_i1 >= 0) return str("%s > %s > %s", OBJ_NAME[task_obj], m->it[task_i0].label, m->it[task_i0].sub->it[task_i1].label);
    return str("%s > %s", OBJ_NAME[task_obj], m->it[task_i0].label);
}

// ---- the open menu (shared by pie and list) --------------------------------------------------------
enum { PS_NONE, PS_HELD, PS_STICKY };
static int   ps, obj, obj_x, obj_y, obj_who;
static int   lvl, path0;                             // level 0/1; path0 = item picked at level 0
static const Menu *menu[2];
static int   lorg_x[2], lorg_y[2];                   // where direction is measured from
static int   ldraw_x[2], ldraw_y[2];                 // where the ring / list is drawn
static float lstart[2]; static bool shown[2];
static float t_press; static int press_x, press_y;
static int   hover_i = -1; static float hover_t;

static void open_level(int l, const Menu *m, int x, int y) {
    lvl = l; menu[l] = m;
    lorg_x[l] = x; lorg_y[l] = y;
    int r = use_list ? 0 : ROUT[size] + 2 + (icons ? 0 : 14);   // words stick out further than icons
    if (use_list) { ldraw_x[l] = mid(1, x, SCREEN_W - 80); ldraw_y[l] = mid(TOPH + 1, y - 5, BOTY - 12 - 11 * m->n); }
    else { ldraw_x[l] = mid(r, x, SCREEN_W - r); ldraw_y[l] = mid(TOPH + r + 8, y, BOTY - r); }
    lstart[l] = now(); shown[l] = use_list; hover_i = -1; hover_t = 0;
}

// ---- picking -------------------------------------------------------------------------------------
static float ang_diff(float a, float b) { float d = a - b; while (d > 180) d -= 360; while (d < -180) d += 360; return d < 0 ? -d : d; }
static int pie_pick(const Menu *m, int dx, int dy, int rin) {
    if (dx * dx + dy * dy <= rin * rin) return -1;
    float a = angle_to(0, 0, dx, dy);
    int best = -1; float bd = 999;
    for (int k = 0; k < m->n; k++) { float d = ang_diff(a, m->it[k].slot * 45 - 90); if (d < bd) { bd = d; best = k; } }
    return best;
}
static int list_pick(int l, int mx, int my) {
    int x = ldraw_x[l], y = ldraw_y[l] + 9;
    if (mx < x || mx >= x + 78 || my < y) return -1;
    int k = (my - y) / 11;
    return k < menu[l]->n ? k : -1;
}

static void effect(int act) {
    switch (act) {
    case A_CHOP:       nk_set(0, obj_x, obj_y, NKL_PLANT, NKP_NONE); break;
    case A_WALL:       if (nk_get(0, obj_x, obj_y, NKL_GROUND) != NKP_WATER) nk_put(0, obj_x, obj_y, NKP_STONEWALL); break;
    case A_FLOOR:      if (nk_get(0, obj_x, obj_y, NKL_GROUND) != NKP_WATER) nk_put(0, obj_x, obj_y, NKP_PLANKFLOOR); break;
    case A_WALK:       nk_person_order(0, NKG_TILE, obj_x, obj_y, -1, 0, "walking", "spot"); break;
    case A_PLANT_TREE: if (nk_walkable(obj_x, obj_y)) nk_put(0, obj_x, obj_y, NKP_TREE); break;
    case A_PLANT_BUSH: if (nk_walkable(obj_x, obj_y)) nk_put(0, obj_x, obj_y, NKP_BUSH); break;
    }
}

static void finish(int item) {          // a leaf was picked at the current level
    const Item *it = &menu[lvl]->it[item];
    float t = now() - t_press;
    int s = use_list ? 1 : 0;
    bool blind = !use_list && !shown[0] && (lvl == 0 || !shown[1]);
    bool right = !drill || (obj == task_obj && (lvl == 0 ? item == task_i0 && task_i1 < 0 : path0 == task_i0 && item == task_i1));
    stat[s].n++; stat[s].sum += t;
    if (!right) stat[s].err++;
    if (blind) stat[s].blind++;
    const char *path = lvl ? str("%s > %s", menu[0]->it[path0].label, it->label) : it->label;
    snprintf(last_msg, sizeof last_msg, "%s %s  %.2fs%s", right ? "ok" : "WRONG", path, t, blind ? "  (blind flick)" : "");
    last_col = right ? CLR_GREEN : CLR_RED; last_t = 3;
    snprintf(toast, sizeof toast, "%s: %s", obj == O_PERSON ? nk_people[obj_who].name : OBJ_NAME[obj], it->label);
    toast_t = 1.5f;
    effect(it->act);
    if (drill && right) new_task();
    ps = PS_NONE;
}

// what's under the pointer
static int obj_at(int mx, int my, int ox, int oy, int ts, int *cx, int *cy, int *who) {
    float wx = (mx - ox) / (float)ts, wy = (my - oy) / (float)ts;
    *cx = (int)wx; *cy = (int)wy;
    for (int i = 0; i < nk_np; i++) {
        float dx = nk_people[i].x - wx, dy = nk_people[i].y - 0.3f - wy;
        if (dx > -0.6f && dx < 0.6f && dy > -0.8f && dy < 0.7f) { *who = i; return O_PERSON; }
    }
    if (nk_get(0, *cx, *cy, NKL_PLANT) == NKP_TREE) return O_TREE;
    if (nk_get(0, *cx, *cy, NKL_BUILD) == NKP_STOVE) return O_STOVE;
    return O_GROUND;
}

// ---- update --------------------------------------------------------------------------------------
#define TS 12
static int camx = -4 * TS, camy = TOPH - 4 * TS;

void init(void) {
    colorkey(0);
    nk_world_default(3);
    // keep the three people at home and slow, so they are easy to hit
    for (int i = 0; i < nk_np; i++) { nk_people[i].x = 9.5f + i * 3; nk_people[i].y = 9.5f + (i & 1); }
    new_task();
}

static void cancel(void) { ps = PS_NONE; }

void update(void) {
    int mx = mouse_x(), my = mouse_y();
    nk_people_update(dt() * 0.5f);
    if (toast_t > 0) toast_t -= dt();
    if (last_t > 0) last_t -= dt();

    if (keyp(KEY_TAB)) { use_list = !use_list; cancel(); }
    for (int s = 0; s < 3; s++) if (keyp('1' + s)) size = s;
    if (keyp('I')) icons = !icons;
    if (keyp('T')) { drill = !drill; if (drill) new_task(); }
    if (keyp('R')) { stat[0] = stat[1] = (Stat){0}; }
    if (keyp(KEY_ESCAPE)) cancel();

#ifdef DE_TRACE
    watch("m", "%d %d d%d p%d r%d", mx, my, mouse_down(MOUSE_LEFT), mouse_pressed(MOUSE_LEFT), mouse_released(MOUSE_LEFT));
    watch("ps", "ps%d lvl%d obj%d org %d,%d", ps, lvl, obj, lorg_x[lvl], lorg_y[lvl]);
    watch("msg", "%s", last_msg);
#endif
    bool pressed = mouse_pressed(MOUSE_LEFT) || mouse_pressed(MOUSE_RIGHT);
    bool down = mouse_down(MOUSE_LEFT) || mouse_down(MOUSE_RIGHT);
    bool released = mouse_released(MOUSE_LEFT) || mouse_released(MOUSE_RIGHT);

    // open: press on the world
    if (ps == PS_NONE) {
        if (pressed && my >= TOPH && my < BOTY) {
            obj = obj_at(mx, my, camx, camy, TS, &obj_x, &obj_y, &obj_who);
            t_press = now(); press_x = mx; press_y = my;
            open_level(0, OBJ_MENU[obj], mx, my);
            ps = PS_HELD;
        }
        return;
    }

    // which item is under the pointer now
    int sel;
    if (use_list) {
        sel = -1;
        int s1 = lvl == 1 ? list_pick(1, mx, my) : -1;
        if (s1 >= 0) sel = s1;
        else {
            int s0 = list_pick(0, mx, my);
            if (s0 >= 0) { if (lvl == 1 && s0 != path0) lvl = 0; sel = s0; }
            if (lvl == 1 && s0 < 0) sel = -2;                // over neither: keep level 1 open
        }
        if (lvl == 0 && sel >= 0 && menu[0]->it[sel].sub) {  // lists open a submenu on hover
            path0 = sel;
            open_level(1, menu[0]->it[sel].sub, ldraw_x[0] + 78, ldraw_y[0] + 9 + sel * 11);
            lvl = 1; sel = -2;
        }
    } else {
        if (ps == PS_STICKY || now() - lstart[lvl] >= 0.2f) shown[lvl] = true;
        int dx = mx - lorg_x[lvl], dy = my - lorg_y[lvl];
        sel = pie_pick(menu[lvl], dx, dy, RIN[size]);
        if (sel == hover_i) hover_t += dt(); else { hover_i = sel; hover_t = 0; }
        bool far = dx * dx + dy * dy > ROUT[size] * ROUT[size];
        if (lvl == 0 && sel >= 0 && menu[0]->it[sel].sub && (far || (shown[0] && hover_t > 0.35f))) {
            // into the sub-ring: crossing the rim (mark-ahead) or resting on the slice (novice)
            path0 = sel;
            open_level(1, menu[0]->it[sel].sub, mx, my);
            if (ps == PS_STICKY) { shown[1] = true; lorg_x[1] = ldraw_x[1]; lorg_y[1] = ldraw_y[1]; }
            return;
        }
    }

    // pick on release (held) or on a click (sticky)
    bool act = (ps == PS_HELD && released) || (ps == PS_STICKY && pressed);
    if (!act) { if (ps == PS_HELD && !down) cancel(); return; }
    if (sel >= 0) {
        const Item *it = &menu[lvl]->it[sel];
        if (!it->sub) { finish(sel); return; }
        if (!use_list) {     // released on a parent slice: open its ring and keep it open
            path0 = sel;
            open_level(1, it->sub, mx, my);
            shown[1] = true; lorg_x[1] = ldraw_x[1]; lorg_y[1] = ldraw_y[1];
        }
        ps = PS_STICKY;
        return;
    }
    if (sel == -2) { ps = PS_STICKY; return; }        // list: between the two lists
    // nothing picked (dead zone / outside)
    bool quick = now() - t_press < 0.3f && abs(mx - press_x) + abs(my - press_y) < 4;
    if (ps == PS_HELD && quick) {                     // a click: the menu stays open
        ps = PS_STICKY;
        shown[lvl] = true;
        lorg_x[lvl] = ldraw_x[lvl]; lorg_y[lvl] = ldraw_y[lvl];
        return;
    }
    cancel();
}

// ---- draw ----------------------------------------------------------------------------------------
static void draw_pie_level(int l, int sel) {
    const Menu *m = menu[l];
    int cx = ldraw_x[l], cy = ldraw_y[l], ri = RIN[size], ro = ROUT[size];
    // wedge k spans halfway to its neighbours (by compass angle)
    for (int k = 0; k < m->n; k++) {
        float a = m->it[k].slot * 45 - 90, lo = 180, hi = 180;
        for (int j = 0; j < m->n; j++) {
            if (j == k) continue;
            float d = m->it[j].slot * 45 - 90 - a;
            while (d <= -180) d += 360; while (d > 180) d -= 360;
            if (d > 0 && d < hi) hi = d;
            if (d < 0 && -d < lo) lo = -d;
        }
        float s0 = a - lo / 2, s1 = a + hi / 2;
        bool on = k == sel;
        ring(cx, cy, ri, ro, s0 + 1, s1 - 1, on ? CLR_DARK_BLUE : CLR_DARKER_BLUE);
        ringoutline(cx, cy, ri, ro, s0 + 1, s1 - 1, on ? CLR_BLUE : CLR_DARKER_GREY);
        int lx = cx + (int)dx((ri + ro) / 2.0f, a), ly = cy + (int)dy((ri + ro) / 2.0f, a);
        if (icons) spr(m->it[k].icon, lx - 8, ly - 8);
        else {
            font(FONT_SMALL);
            int w = text_width(m->it[k].label);
            rectfill(lx - w / 2 - 1, ly - 3, w + 2, 7, CLR_BROWNISH_BLACK);
            print(m->it[k].label, lx - w / 2, ly - 2, on ? CLR_WHITE : CLR_LIGHT_GREY);
            font(FONT_NORMAL);
        }
        if (m->it[k].sub) {   // a dot on the rim: there's a ring behind this one
            circfill(cx + (int)dx(ro - 3, a), cy + (int)dy(ro - 3, a), 1, CLR_YELLOW);
        }
    }
    circ(cx, cy, ri, CLR_DARKER_GREY);
    font(FONT_SMALL);
    const char *t = sel >= 0 ? m->it[sel].label : m->title;
    print_outline(t, cx - text_width(t) / 2, cy - ro - 8, sel >= 0 ? CLR_WHITE : CLR_LIGHT_GREY, CLR_BROWNISH_BLACK);
    font(FONT_NORMAL);
}

static void draw_list_level(int l, int sel) {
    const Menu *m = menu[l];
    int x = ldraw_x[l], y = ldraw_y[l], h = 9 + m->n * 11 + 2;
    rectfill(x + 2, y + 2, 78, h, CLR_BROWNISH_BLACK);
    rectfill(x, y, 78, h, CLR_DARKER_BLUE);
    rect(x, y, 78, h, CLR_INDIGO);
    font(FONT_SMALL);
    print(m->title, x + 3, y + 2, CLR_LIGHT_YELLOW);
    for (int k = 0; k < m->n; k++) {
        int ry = y + 9 + k * 11;
        bool on = k == sel || (l == 0 && lvl == 1 && k == path0);
        if (on) rectfill(x + 1, ry, 76, 11, CLR_DARK_BLUE);
        print(m->it[k].label, x + 4, ry + 3, on ? CLR_WHITE : CLR_LIGHT_GREY);
        if (m->it[k].sub) print(">", x + 71, ry + 3, CLR_YELLOW);
    }
    font(FONT_NORMAL);
}

static void draw_stats(void) {
    rectfill(0, BOTY, SCREEN_W, SCREEN_H - BOTY, CLR_DARKER_BLUE);
    line(0, BOTY, SCREEN_W, BOTY, CLR_INDIGO);
    font(FONT_SMALL);
    for (int s = 0; s < 2; s++) {
        int x = 3 + s * 120, on = (s == 1) == use_list;
        Stat *st = &stat[s];
        print(s ? "LIST" : "PIE", x, BOTY + 3, on ? CLR_YELLOW : CLR_DARK_GREY);
        if (st->n) print(str("%d picks  avg %.2fs", st->n, st->sum / st->n), x + 22, BOTY + 3, on ? CLR_WHITE : CLR_LIGHT_GREY);
        else print("no picks yet", x + 22, BOTY + 3, CLR_DARK_GREY);
        print(s ? str("wrong %d", st->err) : str("wrong %d  blind %d", st->err, st->blind), x + 22, BOTY + 12, on ? CLR_LIGHT_GREY : CLR_DARK_GREY);
    }
    print(str("Tab %s", use_list ? "pie" : "list"), 244, BOTY + 3, CLR_INDIGO);
    print(str("size %d  %s", size + 1, icons ? "icons" : "words"), 244, BOTY + 12, CLR_INDIGO);
    font(FONT_NORMAL);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BROWNISH_BLACK);
    int mx = mouse_x(), my = mouse_y();

    clip(0, TOPH, SCREEN_W, BOTY - TOPH);
    nk_draw_level(0, camx, camy, TS);
    for (int i = 0; i < nk_np; i++) nk_person_draw(i, camx, camy, TS);
    // drill: blink the kind of thing to press on
    if (drill && ps == PS_NONE && blink(20)) {
        for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
            bool hit = (task_obj == O_TREE && nk_get(0, x, y, NKL_PLANT) == NKP_TREE) || (task_obj == O_STOVE && nk_get(0, x, y, NKL_BUILD) == NKP_STOVE);
            if (hit) rect(camx + x * TS, camy + y * TS, TS, TS, CLR_YELLOW);
        }
        if (task_obj == O_PERSON) for (int i = 0; i < nk_np; i++) circ(camx + (int)(nk_people[i].x * TS), camy + (int)(nk_people[i].y * TS) - 3, 7, CLR_YELLOW);
    }
    if (ps != PS_NONE) {
        if (obj == O_PERSON) circ(camx + (int)(nk_people[obj_who].x * TS), camy + (int)(nk_people[obj_who].y * TS) - 3, 7, CLR_WHITE);
        else rect(camx + obj_x * TS, camy + obj_y * TS, TS, TS, CLR_WHITE);
    }
    clip(0, 0, 0, 0);

    // the menu
    if (ps != PS_NONE) {
        if (use_list) {
            int s1 = lvl == 1 ? list_pick(1, mx, my) : -1, s0 = list_pick(0, mx, my);
            draw_list_level(0, s0);
            if (lvl == 1) draw_list_level(1, s1);
        } else {
            int dx0 = mx - lorg_x[lvl], dy0 = my - lorg_y[lvl];
            int sel = pie_pick(menu[lvl], dx0, dy0, RIN[size]);
            if (lvl == 1 && shown[0]) {     // the parent ring stays faintly behind
                fillp(FILL_CHECKER, -1);
                circfill(ldraw_x[0], ldraw_y[0], ROUT[size], CLR_BROWNISH_BLACK);
                fillp_reset();
            }
            if (shown[lvl]) {
                draw_pie_level(lvl, sel);
                // ring pushed in from a screen edge: show where the pointer "is" in ring space
                int ox = ldraw_x[lvl] - lorg_x[lvl], oy = ldraw_y[lvl] - lorg_y[lvl];
                if (ox || oy) { int vx = mx + ox, vy = my + oy; circfill(vx, vy, 2, CLR_WHITE); circ(vx, vy, 3, CLR_BROWNISH_BLACK); }
            }
            else if (sel >= 0) {            // not drawn yet: only a hint line of the flick
                line(lorg_x[lvl], lorg_y[lvl], mx, my, CLR_LIGHT_GREY);
            }
        }
    }

    // top: the drill task + the last result
    rectfill(0, 0, SCREEN_W, TOPH, CLR_DARKER_BLUE);
    font(FONT_SMALL);
    if (drill) { int x = print("DO:", 3, 3, CLR_ORANGE); print(task_text(), x + 4, 3, CLR_WHITE); }
    else print("free play (T: drill)", 3, 3, CLR_DARK_GREY);
    if (last_t > 0) print(last_msg, SCREEN_W - text_width(last_msg) - 3, 3, last_col);
    if (toast_t > 0) print_outline(toast, SCREEN_W / 2 - text_width(toast) / 2, BOTY - 10, CLR_LIGHT_YELLOW, CLR_BROWNISH_BLACK);
    font(FONT_NORMAL);
    draw_stats();
    cursor_draw(ps != PS_NONE ? CUR_HAND : CUR_ARROW);
}
