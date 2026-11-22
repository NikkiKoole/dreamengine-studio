/* de:meta
{
  "slug": "nk-dials",
  "title": "NavKit sketch: two dials, one plan",
  "status": "active",
  "created": "2026-11-21",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 8, the insights cart (docs/design/navkit-ui-sketches.md 'What the sketches add up to'); shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "Is NavKit one game with two dials? One person's plan (own needs + your orders + claimed work), shown at every setting of CONTROL (steer / order / designate) x PEOPLE (1 / 3 / 14).",
    "detail": "The insights from the first seven sketches as one cart. Every person has ONE plan: a short list of what they will do next, each step coloured by where it came from (red = their own need, blue = you asked, yellow = work they claimed). Two dials in the corner reshape the whole UI around that plan, live: with 1 person the plan is the big strip on top, with 3 it sits next to their portraits, with 14 it shrinks into the inspector of whoever you select. Control decides the bottom strip: steer (WASD + E on what you face), order (click a thing for a small menu, Shift adds to the plan) or designate (a toolbar of area verbs; people claim the nearest mark). Toolbar for areas, menus for things, one floating thing at a time. FINDINGS: (1) NavKit reads as one game with two dials, CONTROL (steer / order / designate) x PEOPLE (1 / 3 / 14); the UI follows the dials, not the game's name. (2) One plan per person with three colour-coded sources (red need, blue you asked, yellow claimed) works at every setting; only where it is drawn changes. (3) Toolbar for area verbs, menus for object verbs, the body for steer. (4) Layout holds at all nine settings: top = who, bottom = what you can do, one floating thing. (5) Played by the maker 2026-11-22: fine.",
    "controls": "C or click: control dial (steer / order / designate) · N or click: people dial (1 / 3 / 14) · Tab or click a portrait / person: focus someone · steer: WASD walk, E do · order: click a thing, Shift adds · designate: pick a tool, click or drag · Esc closes · Space pause"
  }
}
de:meta */
#include <stdio.h>
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-dials — NavKit UI sketch 8: the insights, as one cart.
//
//   1. One game, two dials: CONTROL (steer / order / designate) x PEOPLE (1 / 3 / 14).
//      The games are presets of these; the UI follows the dials, not the game's name.
//   2. The keystone widget is a person's PLAN: what they'll do next, and why. One list, three
//      sources: their OWN NEED (red), YOUR ORDER (blue), WORK they claimed (yellow).
//   3. Toolbar for AREA verbs (designate), menus for OBJECT verbs (order), the body for steer.
//   4. Layout: top = WHO, bottom = WHAT YOU CAN DO, world between, ONE floating thing at a time.
// The dials are live: flip them while people are mid-plan and watch the same plan re-render.

#define TOPH 24
#define BOTY 178

// ---- verbs ----------------------------------------------------------------------------------------
enum { V_WALK, V_EAT, V_DRINK, V_SLEEP, V_SIT, V_CHOP, V_PICK, V_WALL, V_COUNT };
typedef struct { const char *label, *ing; int icon, need, mode; float secs; } Verb;
static const Verb VB[V_COUNT] = {
    [V_WALK]  = {"walk here",    "walking",  NKI_WALK,    -1,          NKG_TILE, 0},
    [V_EAT]   = {"eat",          "eating",   NKI_HUNGER,  NKN_HUNGER,  NKG_TILE, 3},
    [V_DRINK] = {"drink",        "drinking", NKI_THIRST,  NKN_THIRST,  NKG_NEXT, 2},
    [V_SLEEP] = {"sleep",        "sleeping", NKI_ENERGY,  NKN_ENERGY,  NKG_TILE, 6},
    [V_SIT]   = {"sit",          "sitting",  NKI_COMFORT, NKN_COMFORT, NKG_TILE, 3},
    [V_CHOP]  = {"chop",         "chopping", NKI_AXE,     -1,          NKG_NEXT, 3},
    [V_PICK]  = {"pick berries", "picking",  NKI_BERRY,   NKN_HUNGER,  NKG_NEXT, 2},
    [V_WALL]  = {"build wall",   "building", NKI_BUILD,   -1,          NKG_NEXT, 2},
};
static const int NEED_VERB[NKN_COUNT] = {V_EAT, V_DRINK, V_SLEEP, V_SIT};

// ---- the plan: ONE list per person, three sources --------------------------------------------------
enum { SRC_NEED, SRC_ORDER, SRC_JOB };
static const int   SRC_COL[3]  = {CLR_RED, CLR_BLUE, CLR_YELLOW};
static const char *SRC_WHY[3]  = {"own need", "you asked", "claimed work"};
typedef struct { int src, verb, x, y; bool here; } Step;
#define MAXS 5
static Step plan[NK_MAXP][MAXS]; static int ns[NK_MAXP];
static bool running[NK_MAXP];                     // plan[i][0] has been handed to the walker

static void plan_insert(int i, int at, Step s) {
    if (ns[i] == MAXS) ns[i]--;
    for (int k = ns[i]; k > at; k--) plan[i][k] = plan[i][k - 1];
    plan[i][at] = s; ns[i]++;
}
static void plan_pop(int i, int at) {
    for (int k = at; k < ns[i] - 1; k++) plan[i][k] = plan[i][k + 1];
    ns[i]--;
    if (at == 0) running[i] = false;
}

// ---- marks (designate) ---------------------------------------------------------------------------
static unsigned char mark[NK_H][NK_W]; static signed char claim[NK_H][NK_W];

// ---- dials + view ----------------------------------------------------------------------------------
enum { C_STEER, C_ORDER, C_DESIGNATE };
static const char *CTRL_NAME[3] = {"steer", "order", "designate"};
static const int   POP[3] = {1, 3, 14};
static int ctrl = C_ORDER, popi = 1, focus = 0;
static int ts = 10, camx, camy;
static bool frozen;
static int face_x = 0, face_y = 1;
static float wander_t[NK_MAXP];
static const char *tip; static char tipbuf[96];
#define TIP(...) (snprintf(tipbuf, sizeof tipbuf, __VA_ARGS__), tip = tipbuf)

// order mode: the menu (one floating thing)
static struct { bool open; int x, y, tx, ty, n, v[3]; const char *title; } menu;
// designate mode: the toolbar
enum { T_CHOP, T_PICK, T_WALL, T_CANCEL, T_COUNT };
static const int   T_ICON[T_COUNT] = {NKI_AXE, NKI_BERRY, NKI_BUILD, NKI_ERASER};
static const char *T_NAME[T_COUNT] = {"chop trees", "pick berries", "build wall", "cancel marks"};
static int tool = T_CHOP; static bool tdrag; static int tdx, tdy;

// ---- what a thing offers ---------------------------------------------------------------------------
static int verbs_at(int x, int y, int *out, const char **title) {
    int n = 0, pl = nk_get(0, x, y, NKL_PLANT), b = nk_get(0, x, y, NKL_BUILD), g = nk_get(0, x, y, NKL_GROUND);
    *title = NK_PAINT[nk_top(0, x, y)].name;
    if (pl == NKP_TREE) out[n++] = V_CHOP;
    else if (pl == NKP_BUSH) out[n++] = V_PICK;
    else if (b == NKP_STOVE) out[n++] = V_EAT;
    else if (b == NKP_BED) out[n++] = V_SLEEP;
    else if (b == NKP_CHAIR) out[n++] = V_SIT;
    else if (g == NKP_WATER) out[n++] = V_DRINK;
    return n;
}

// ---- the brain: one loop, same for everyone, whatever the dials say --------------------------------
static bool steering(int i) { return ctrl == C_STEER && i == focus; }

static void apply(int i, Step s) {
    if (s.verb == V_CHOP && nk_get(0, s.x, s.y, NKL_PLANT) == NKP_TREE) nk_set(0, s.x, s.y, NKL_PLANT, NKP_NONE);
    if (s.verb == V_WALL && nk_walkable(s.x, s.y)) nk_put(0, s.x, s.y, NKP_STONEWALL);
    if (s.src == SRC_JOB) { mark[s.y][s.x] = 0; claim[s.y][s.x] = 0; }
    (void)i;
}
static void drop_step(int i, int k) {
    if (plan[i][k].src == SRC_JOB) claim[plan[i][k].y][plan[i][k].x] = 0;
    if (k == 0 && running[i]) nk_person_stop(i);
    plan_pop(i, k);
}
static bool start(int i) {
    Step s = plan[i][0];
    const Verb *v = &VB[s.verb];
    int mode = s.src == SRC_NEED ? NKG_NEED : v->mode, x = s.x, y = s.y;
    if (s.here) { mode = NKG_TILE; x = (int)nk_people[i].x; y = (int)nk_people[i].y; }
    if (!nk_person_order(i, mode, x, y, v->need, v->secs, v->ing, s.src == SRC_NEED ? NK_PAINT[NK_NEED_PAINT[v->need]].name : v->label)) return false;
    running[i] = true;
    return true;
}
static bool nearest_mark(int i, int *ox, int *oy) {
    int best = 1 << 30, px = (int)nk_people[i].x, py = (int)nk_people[i].y;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        if (!mark[y][x] || claim[y][x]) continue;
        int dd = abs(x - px) + abs(y - py);
        if (dd < best) { best = dd; *ox = x; *oy = y; }
    }
    return best < (1 << 30);
}

static void think(int i) {
    NkPerson *p = &nk_people[i];
    if (running[i] && p->finished) { p->finished = 0; apply(i, plan[i][0]); plan_pop(i, 0); }
    else if (running[i] && !p->ordered) { drop_step(i, 0); }
    if (steering(i)) { if (!p->ordered) { p->state = NKS_IDLE; p->t = 5; } return; }   // you are the brain
    // a need cuts in at the front (once), pausing whatever was running
    int low = nk_lowest_need(i);
    bool has_need = false;
    for (int k = 0; k < ns[i]; k++) if (plan[i][k].src == SRC_NEED) has_need = true;
    if (p->need[low] < 0.3f && !has_need) {
        if (running[i]) { nk_person_stop(i); running[i] = false; }
        plan_insert(i, 0, (Step){SRC_NEED, NEED_VERB[low], 0, 0, false});
    }
    // no plan: claim the nearest mark
    if (ns[i] == 0) {
        int x, y;
        if (nearest_mark(i, &x, &y)) { claim[y][x] = (signed char)(i + 1); plan_insert(i, 0, (Step){SRC_JOB, mark[y][x], x, y, false}); }
    }
    if (ns[i] > 0 && !running[i] && !p->ordered) { if (!start(i)) drop_step(i, 0); return; }
    // nothing at all: drift around a little (not a plan step: idle isn't a decision)
    if (ns[i] == 0 && !p->ordered && p->state == NKS_IDLE) {
        p->t = 5;
        if ((wander_t[i] -= dt()) <= 0) {
            wander_t[i] = rnd_float_between(2, 5);
            int tx = (int)p->x + rnd_between(-4, 5), ty = (int)p->y + rnd_between(-3, 4);
            if (nk_walkable(tx, ty)) nk_person_goto(i, tx, ty, -1);
        }
    }
}

// ---- helpers ----------------------------------------------------------------------------------------
static int  fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int  wcx(void) { return fdiv(mouse_x() - camx, ts); }
static int  wcy(void) { return fdiv(mouse_y() - camy, ts); }
static bool on_world(void) { return mouse_y() >= TOPH && mouse_y() < BOTY; }
static bool shift(void) { return key(340) || key(344); }
static int  npop(void) { return POP[popi]; }
static int  person_at(int mx, int my) {
    float wx = (mx - camx) / (float)ts, wy = (my - camy) / (float)ts, r = ts < 8 ? 1.0f : 0.7f;
    for (int i = 0; i < nk_np; i++) {
        float dx = nk_people[i].x - wx, dy = nk_people[i].y - 0.2f - wy;
        if (dx > -r && dx < r && dy > -r && dy < r) return i;
    }
    return -1;
}
static void set_pop(int k) {
    for (int i = POP[k]; i < nk_np; i++) while (ns[i]) drop_step(i, ns[i] - 1);   // off-stage: let go of claimed work
    popi = k;
    nk_np = POP[k];                        // people beyond the dial just wait off-stage, plan and all
    if (focus >= nk_np) focus = 0;
    ts = k == 0 ? 12 : k == 1 ? 10 : 6;
    menu.open = false;
}
static void set_ctrl(int c) {
    if (ctrl == C_STEER) nk_person_stop(focus);
    ctrl = c; menu.open = false; tdrag = false;
}
static int portrait_x(int i) { return npop() == 3 ? 2 + i * 22 : 2 + i * 18; }
static int portrait_s(void) { return npop() == 3 ? 20 : 14; }
#define DIALX 222
static int ctrl_x(int c) { return DIALX + 2 + c * 27; }
static int pop_x(int k)  { return DIALX + 2 + k * 27; }

void init(void) {
    colorkey(0);
    nk_world_default(14);
    for (int i = 0; i < 14; i++) for (int k = 0; k < NKN_COUNT; k++) nk_people[i].rate[k] = rnd_float_between(0.008f, 0.02f);
    for (int i = 0; i < 3; i++) { nk_people[i].x = 9.5f + i * 3; nk_people[i].y = 9.5f; }
    // a few marks so designate has something from the start
    for (int y = 19; y < NK_H; y++) for (int x = 0; x < 16; x++) if (nk_get(0, x, y, NKL_PLANT) == NKP_TREE && rnd(2)) mark[y][x] = V_CHOP;
    set_pop(1);
}

// ---- update ------------------------------------------------------------------------------------------
void update(void) {
    int mx = mouse_x(), my = mouse_y();
    bool click = mouse_pressed(MOUSE_LEFT);
    tip = NULL;
    if (keyp(KEY_SPACE)) frozen = !frozen;
    if (keyp('C')) set_ctrl((ctrl + 1) % 3);
    if (keyp('N')) set_pop((popi + 1) % 3);
    if (keyp(KEY_TAB)) { focus = (focus + 1) % nk_np; menu.open = false; }
    if (keyp(KEY_ESCAPE)) { menu.open = false; tdrag = false; }

    float d = frozen ? 0 : dt();
    if (!frozen) for (int i = 0; i < nk_np; i++) think(i);
    nk_people_update(d);

    // camera: follow the focused person when it's about one person, else frame the house
    NkPerson *f = &nk_people[focus];
    if (npop() == 1 || ctrl == C_STEER) { camx = SCREEN_W / 2 - (int)(f->x * ts); camy = (TOPH + BOTY) / 2 - (int)(f->y * ts); }
    else { camx = SCREEN_W / 2 - (int)(16 * ts); camy = (TOPH + BOTY) / 2 - (int)(14 * ts); }
    camx = mid(SCREEN_W - NK_W * ts, camx, 0); camy = mid(BOTY - NK_H * ts, camy, TOPH);
    if (NK_H * ts < BOTY - TOPH) camy = TOPH;

    // ---- the dials (always there)
    for (int c = 0; c < 3; c++) if (point_in_box(mx, my, ctrl_x(c), BOTY + 3, 26, 8)) { TIP("control: %s (C)", CTRL_NAME[c]); if (click) { set_ctrl(c); return; } }
    for (int k = 0; k < 3; k++) if (point_in_box(mx, my, pop_x(k), BOTY + 12, 26, 8)) { TIP("people: %d (N)", POP[k]); if (click) { set_pop(k); return; } }

    // ---- top: who
    if (npop() > 1)
        for (int i = 0; i < nk_np; i++)
            if (point_in_box(mx, my, portrait_x(i), 2, portrait_s(), portrait_s())) {
                TIP("%s: %s", nk_people[i].name, nk_person_doing(i));
                if (click) { focus = i; menu.open = false; return; }
            }

    // ---- steer: you are the focused person
    if (ctrl == C_STEER) {
        NkPerson *p = f;
        float vx = 0, vy = 0;
        if (key('A') || key(KEY_LEFT)) vx -= 1;
        if (key('D') || key(KEY_RIGHT)) vx += 1;
        if (key('W') || key(KEY_UP)) vy -= 1;
        if (key('S') || key(KEY_DOWN)) vy += 1;
        if ((vx || vy) && !frozen) {
            if (running[focus]) drop_step(focus, 0);
            float len = fsqrt(vx * vx + vy * vy), sp = 4 * d, nx = p->x + vx / len * sp, ny = p->y + vy / len * sp;
            if (nk_walkable((int)nx, (int)p->y)) p->x = nx;
            if (nk_walkable((int)p->x, (int)ny)) p->y = ny;
            if (vx * vx >= vy * vy) { face_x = vx < 0 ? -1 : 1; face_y = 0; } else { face_x = 0; face_y = vy < 0 ? -1 : 1; }
        }
        int fx = (int)p->x + face_x, fy = (int)p->y + face_y, v[3]; const char *t;
        int n = verbs_at(fx, fy, v, &t);
        if (!n) { fx = (int)p->x; fy = (int)p->y; n = verbs_at(fx, fy, v, &t); }
        if (n && keyp('E') && !running[focus]) {
            while (ns[focus]) drop_step(focus, ns[focus] - 1);
            plan_insert(focus, 0, (Step){SRC_ORDER, v[0], fx, fy, true});
            if (VB[v[0]].mode == NKG_TILE) { p->x = fx + 0.5f; p->y = fy + 0.5f; }
            if (!start(focus)) drop_step(focus, 0);
        }
        return;
    }

    // ---- order: menus for things
    if (ctrl == C_ORDER) {
        if (menu.open) {
            for (int k = 0; k < menu.n; k++)
                if (point_in_box(mx, my, menu.x, menu.y + 9 + k * 15, 74, 15) && click) {
                    if (!shift()) while (ns[focus]) { if (plan[focus][ns[focus] - 1].src == SRC_NEED) break; drop_step(focus, ns[focus] - 1); }
                    plan_insert(focus, ns[focus], (Step){SRC_ORDER, menu.v[k], menu.tx, menu.ty, false});
                    menu.open = false;
                    return;
                }
            if (click || mouse_pressed(MOUSE_RIGHT)) { menu.open = false; return; }
        }
        if (on_world() && click) {
            int who = person_at(mx, my);
            if (who >= 0 && npop() > 1) { focus = who; return; }
            int v[3]; const char *t; int n = verbs_at(wcx(), wcy(), v, &t);
            if (n) { menu.open = true; menu.n = n; menu.tx = wcx(); menu.ty = wcy(); menu.title = t;
                     for (int k = 0; k < n; k++) menu.v[k] = v[k];
                     menu.x = mid(1, mx + 4, SCREEN_W - 76); menu.y = mid(TOPH, my - 4, BOTY - 12 - n * 15); }
            else if (nk_walkable(wcx(), wcy())) {
                if (!shift()) while (ns[focus]) { if (plan[focus][ns[focus] - 1].src == SRC_NEED) break; drop_step(focus, ns[focus] - 1); }
                plan_insert(focus, ns[focus], (Step){SRC_ORDER, V_WALK, wcx(), wcy(), false});
            }
        }
        return;
    }

    // ---- designate: a toolbar for areas
    for (int t = 0; t < T_COUNT; t++)
        if (point_in_box(mx, my, 2 + t * 19, BOTY + 2, 18, 18)) { TIP("%s", T_NAME[t]); if (click) { tool = t; return; } }
    if (on_world() && click) {
        int who = person_at(mx, my);
        if (who >= 0 && npop() > 1) { focus = who; return; }
        tdrag = true; tdx = wcx(); tdy = wcy();
    }
    if (tdrag && !mouse_down(MOUSE_LEFT)) {
        int x1 = wcx(), y1 = wcy();
        for (int y = min(tdy, y1); y <= max(tdy, y1); y++) for (int x = min(tdx, x1); x <= max(tdx, x1); x++) {
            if (!nk_in(x, y)) continue;
            int pl = nk_get(0, x, y, NKL_PLANT);
            if (tool == T_CHOP && pl == NKP_TREE) mark[y][x] = V_CHOP;
            if (tool == T_PICK && pl == NKP_BUSH) mark[y][x] = V_PICK;
            if (tool == T_WALL && nk_walkable(x, y) && (x == tdx || y == tdy || x == x1 || y == y1)) mark[y][x] = V_WALL;
            if (tool == T_CANCEL && mark[y][x] && !claim[y][x]) mark[y][x] = 0;
        }
        tdrag = false;
    }
}

// ---- draw --------------------------------------------------------------------------------------------
// the keystone widget: a plan, at any size. s = icon box size (18 / 14), returns the width used
static int draw_plan(int i, int x, int y, int s, int maxn, bool reason) {
    int x0 = x;
    if (ns[i] == 0) {
        font(FONT_SMALL); print(nk_people[i].ordered ? "drifting" : "nothing planned", x, y + s / 2 - 3, CLR_DARK_GREY); font(FONT_NORMAL);
        return 60;
    }
    for (int k = 0; k < ns[i] && k < maxn; k++) {
        Step *st = &plan[i][k];
        rectfill(x, y, s, s, CLR_BROWNISH_BLACK);
        rect(x, y, s, s, SRC_COL[st->src]);
        if (s >= 16) spr(VB[st->verb].icon, x + (s - 16) / 2, y + (s - 16) / 2);
        else sspr((VB[st->verb].icon % 8) * 16, (VB[st->verb].icon / 8) * 16, 16, 16, x + 1, y + 1, s - 2, s - 2);
        if (k == 0 && running[i] && nk_people[i].state == NKS_USE && nk_people[i].use_secs > 0) {
            int w = (int)((s - 2) * (1 - nk_people[i].t / nk_people[i].use_secs));
            rectfill(x + 1, y + s - 2, mid(0, w, s - 2), 1, CLR_GREEN);
        }
        x += s + 2;
    }
    if (reason) {
        Step *st = &plan[i][0];
        font(FONT_TINY);
        print(str("%s: %s", SRC_WHY[st->src], st->src == SRC_NEED ? NK_NEED_ING[VB[st->verb].need] : VB[st->verb].label), x + 2, y + s / 2 - 2, SRC_COL[st->src]);
        font(FONT_NORMAL);
    }
    return x - x0;
}

static void legend(int x, int y) {
    font(FONT_TINY);
    for (int s = 0; s < 3; s++) { rectfill(x, y + s * 6, 3, 3, SRC_COL[s]); print(SRC_WHY[s], x + 5, y + s * 6 - 1, CLR_LIGHT_GREY); }
    font(FONT_NORMAL);
}

static void draw_top(void) {
    rectfill(0, 0, SCREEN_W, TOPH, CLR_DARKER_BLUE);
    line(0, TOPH - 1, SCREEN_W, TOPH - 1, CLR_BROWNISH_BLACK);
    int n = npop();
    if (n == 1) {                                     // about one person: the plan IS the top strip
        nk_draw_face(focus, 2, 2, 20);
        draw_plan(focus, 26, 3, 18, 5, true);
    } else if (n == 3) {                              // a household: faces + the focused plan beside them
        for (int i = 0; i < n; i++) {
            nk_draw_face(i, portrait_x(i), 2, 20);
            if (i == focus) rect(portrait_x(i) - 1, 1, 22, 22, CLR_WHITE);
        }
        draw_plan(focus, 72, 4, 16, 4, true);
    } else {                                          // a colony: just faces; the plan moves to the inspector
        for (int i = 0; i < n; i++) {
            int x = portrait_x(i);
            nk_draw_face(i, x, 2, 14);
            rectfill(x, 17, 14, 2, ns[i] ? SRC_COL[plan[i][0].src] : CLR_DARKER_GREY);   // what drives them, at a glance
            if (i == focus) rect(x - 1, 1, 16, 20, CLR_WHITE);
        }
    }
    legend(SCREEN_W - 50, 3);
}

static void draw_bottom(void) {
    rectfill(0, BOTY, SCREEN_W, SCREEN_H - BOTY, CLR_DARKER_BLUE);
    line(0, BOTY, SCREEN_W, BOTY, CLR_INDIGO);
    NkPerson *p = &nk_people[focus];
    font(FONT_SMALL);
    if (ctrl == C_DESIGNATE) {                        // toolbar for areas
        for (int t = 0; t < T_COUNT; t++) {
            int x = 2 + t * 19;
            rectfill(x, BOTY + 2, 18, 18, tool == t ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
            rect(x, BOTY + 2, 18, 18, tool == t ? CLR_BLUE : CLR_DARKER_GREY);
            spr(T_ICON[t], x + 1, BOTY + 3);
        }
        print("click or drag: mark", 82, BOTY + 4, CLR_LIGHT_GREY);
        print("people claim the nearest", 82, BOTY + 12, CLR_DARK_GREY);
    } else {                                          // needs of whoever you are / steer
        for (int n = 0; n < NKN_COUNT; n++) {
            int x = 2 + (n % 2) * 58, y = BOTY + 3 + (n / 2) * 9;
            font(FONT_TINY); print(NK_NEED_NAME[n], x, y, CLR_LIGHT_GREY); font(FONT_SMALL);
            rectfill(x + 26, y + 1, 26, 4, CLR_BROWNISH_BLACK);
            rectfill(x + 26, y + 1, (int)(26 * p->need[n]), 4, p->need[n] > 0.5f ? CLR_MEDIUM_GREEN : p->need[n] > 0.3f ? CLR_ORANGE : CLR_RED);
        }
        print(ctrl == C_STEER ? "WASD walk  E do" : shift() ? "Shift: adds to the plan" : "click a thing", 122, BOTY + 4, ctrl == C_STEER || shift() ? CLR_LIGHT_YELLOW : CLR_LIGHT_GREY);
        print(ctrl == C_STEER ? str("you are %s", p->name) : str("for %s", p->name), 122, BOTY + 12, CLR_DARK_GREY);
    }
    // the dials
    rectfill(DIALX - 2, BOTY + 1, SCREEN_W - DIALX + 2, SCREEN_H - BOTY - 1, CLR_BROWNISH_BLACK);
    font(FONT_TINY);
    print("how", DIALX - 1 + 84, BOTY + 5, CLR_INDIGO);
    print("who", DIALX - 1 + 84, BOTY + 14, CLR_INDIGO);
    for (int c = 0; c < 3; c++) {
        int x = ctrl_x(c); bool on = c == ctrl;
        rectfill(x, BOTY + 3, 26, 8, on ? CLR_DARK_PURPLE : CLR_DARKER_BLUE);
        print(c == C_DESIGNATE ? "desig" : CTRL_NAME[c], x + 2, BOTY + 5, on ? CLR_WHITE : CLR_DARK_GREY);
    }
    for (int k = 0; k < 3; k++) {
        int x = pop_x(k); bool on = k == popi;
        rectfill(x, BOTY + 12, 26, 8, on ? CLR_DARK_PURPLE : CLR_DARKER_BLUE);
        print(str("%d", POP[k]), x + 2, BOTY + 14, on ? CLR_WHITE : CLR_DARK_GREY);
    }
    font(FONT_NORMAL);
}

// one floating thing: the order menu, or (with a crowd) the inspector of the focused person
static void draw_floating(void) {
    if (menu.open) {
        int h = 9 + menu.n * 15 + 2;
        rectfill(menu.x + 2, menu.y + 2, 74, h, CLR_BROWNISH_BLACK);
        rectfill(menu.x, menu.y, 74, h, CLR_DARKER_BLUE);
        rect(menu.x, menu.y, 74, h, CLR_INDIGO);
        font(FONT_SMALL);
        print(menu.title, menu.x + 3, menu.y + 2, CLR_LIGHT_YELLOW);
        for (int k = 0; k < menu.n; k++) {
            int y = menu.y + 9 + k * 15;
            if (point_in_box(mouse_x(), mouse_y(), menu.x, y, 74, 15)) rectfill(menu.x + 1, y, 72, 15, CLR_DARK_BLUE);
            spr(VB[menu.v[k]].icon, menu.x + 1, y);
            print(VB[menu.v[k]].label, menu.x + 19, y + 5, CLR_WHITE);
        }
        font(FONT_NORMAL);
        return;
    }
    if (npop() == 14) {
        int x = 2, y = BOTY - 30;
        rectfill(x, y, 150, 28, CLR_DARKER_BLUE);
        rect(x, y, 150, 28, CLR_INDIGO);
        nk_draw_face(focus, x + 2, y + 2, 12);
        font(FONT_SMALL);
        print(nk_people[focus].name, x + 17, y + 3, CLR_WHITE);
        print(nk_person_doing(focus), x + 50, y + 3, CLR_LIGHT_GREY);
        font(FONT_NORMAL);
        draw_plan(focus, x + 3, y + 14, 12, 5, true);
    }
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BROWNISH_BLACK);
    clip(0, TOPH, SCREEN_W, BOTY - TOPH);
    nk_draw_level(0, camx, camy, ts);
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (mark[y][x]) {
        int sx = camx + x * ts, sy = camy + y * ts;
        rect(sx, sy, ts, ts, claim[y][x] ? CLR_WHITE : CLR_YELLOW);
    }
    // the focused person's plan, drawn INTO the world too: a line through its targets
    int px = camx + (int)(nk_people[focus].x * ts), py = camy + (int)(nk_people[focus].y * ts);
    for (int k = 0; k < ns[focus]; k++) {
        Step *st = &plan[focus][k];
        if (st->src == SRC_NEED || st->here) continue;
        int qx = camx + st->x * ts + ts / 2, qy = camy + st->y * ts + ts / 2;
        fillp(FILL_CHECKER, -1); line(px, py, qx, qy, SRC_COL[st->src]); fillp_reset();
        circ(qx, qy, 2, SRC_COL[st->src]);
        px = qx; py = qy;
    }
    for (int i = 0; i < nk_np; i++) {
        nk_person_draw(i, camx, camy, ts);
        if (i == focus) {
            int fx = camx + (int)(nk_people[i].x * ts), fy = camy + (int)(nk_people[i].y * ts);
            circ(fx, fy - ts / 4, ts / 2 + 2, ctrl == C_STEER ? CLR_LIGHT_YELLOW : CLR_WHITE);
        }
    }
    if (tdrag && ctrl == C_DESIGNATE) {
        int x0 = min(tdx, wcx()), y0 = min(tdy, wcy());
        rect(camx + x0 * ts, camy + y0 * ts, (abs(wcx() - tdx) + 1) * ts, (abs(wcy() - tdy) + 1) * ts, CLR_WHITE);
    }
    clip(0, 0, 0, 0);
    draw_top();
    draw_bottom();
    draw_floating();
    int mx = mouse_x(), my = mouse_y();
    static bool moved; if (mx || my) moved = true;
    if (tip && moved && !menu.open) {
        font(FONT_SMALL);
        int w = text_width(tip) + 4, x = mid(0, mx + 8, SCREEN_W - w), y = my > 30 ? my - 10 : my + 12;
        rectfill(x, y, w, 8, CLR_BROWNISH_BLACK);
        print(tip, x + 2, y + 1, CLR_LIGHT_YELLOW);
        font(FONT_NORMAL);
    }
    if (frozen) { font(FONT_SMALL); print_outline("PAUSED", SCREEN_W / 2 - 12, TOPH + 3, CLR_ORANGE, CLR_BROWNISH_BLACK); font(FONT_NORMAL); }
    cursor_draw(ctrl == C_DESIGNATE && on_world() ? CUR_CROSS : CUR_ARROW);
}
