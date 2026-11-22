/* de:meta
{
  "slug": "nk-steer",
  "title": "NavKit sketch: steer one person yourself",
  "status": "active",
  "created": "2026-11-21",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 7 (docs/design/navkit-ui-sketches.md): the 'possess' end of the control dial that NavKit's games don't have yet; shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "NavKit has no mode where you just ARE the mover. What does it feel like to steer one person yourself, and what happens when you let go?",
    "detail": "You walk Kira around the shared world with WASD. The thing in front of you (or under the mouse, within reach) gets a prompt: E does its main verb, Q the second one (eat or pick berries, gather branches or chop, drink, cook, eat a meal, sleep, sit, knap stone, chat). Clicking further away walks you there and does the main verb on arrival. Needs still drift. Let go of everything for 8 seconds and the same autonomy the other sketches use takes over (autopilot); any key or click takes control back. FINDINGS: (1) Steering one person needs no menus: the thing you face gets ONE prompt with at most two verbs (E, Q). (2) Click further away = click-to-move plus the main verb on arrival, so mouse and keys meet in the same verbs. (3) Letting go is part of the design: after 8 idle seconds the shared autonomy drives the same person, so possession and autonomy are one person in two states, not two modes. (4) Sleep fast-forwards time and any key wakes you. (5) Played by the maker 2026-11-22: fine.",
    "controls": "WASD / arrows walk · E main verb, Q second verb on the highlighted thing (or left / right click it within reach) · click further away: walk there and do it · 1 eat a berry, 2 eat a meal · any key wakes you from sleep · leave everything alone 8 s: autopilot"
  }
}
de:meta */
#include <stdio.h>
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-steer — NavKit UI sketch 7: you ARE the mover.
//
// Every NavKit game steers movers indirectly (designations, orders, roles). This is the other end
// of that dial: direct control, Stardew/Zelda style, on the same world and needs. Two questions
// ride along:
//   - what is the smallest verb UI for one person? Here: the thing you face gets ONE prompt with
//     at most two verbs (E / Q), no menus;
//   - what happens when you stop steering? The person keeps living: after 8 idle seconds the
//     shared autonomy (needs -> stove / water / bed / chair) takes over, visibly, until you
//     touch anything. Possession and autonomy as one person, not two modes.

#define TS 12
#define REACH 1.6f
#define AUTOPILOT_AFTER 8.0f

// ---- verbs -------------------------------------------------------------------------------------
enum { V_NONE, V_EAT_BUSH, V_PICK, V_BRANCH, V_CHOP, V_DRINK, V_COOK, V_EAT_MEAL, V_SLEEP, V_SIT, V_KNAP, V_CHAT, V_COUNT };
typedef struct { const char *label, *ing; float secs; int need, icon; } Verb;
static const Verb VERB[V_COUNT] = {
    [V_EAT_BUSH] = {"eat berries",     "eating",    1.5f, NKN_HUNGER,  NKI_BERRY},
    [V_PICK]     = {"pick berries",    "picking",   1.5f, -1,          NKI_BERRY},
    [V_BRANCH]   = {"gather branches", "gathering", 2.0f, -1,          NKI_STICK},
    [V_CHOP]     = {"chop down",       "chopping",  3.5f, -1,          NKI_AXE},
    [V_DRINK]    = {"drink",           "drinking",  2.0f, NKN_THIRST,  NKI_THIRST},
    [V_COOK]     = {"cook a meal",     "cooking",   3.0f, -1,          NKI_FIRE},
    [V_EAT_MEAL] = {"eat a meal",      "eating",    2.0f, NKN_HUNGER,  NKI_HUNGER},
    [V_SLEEP]    = {"sleep",           "sleeping",  12,   NKN_ENERGY,  NKI_ENERGY},
    [V_SIT]      = {"sit",             "sitting",   4,    NKN_COMFORT, NKI_COMFORT},
    [V_KNAP]     = {"knap a stone",    "knapping",  2.5f, -1,          NKI_STONE},
    [V_CHAT]     = {"chat",            "chatting",  3,    NKN_COMFORT, NKI_CHAT},
};

static int berries = 2, meals = 0, sticks = 0, leaves = 0, stones = 0, logs = 0;
static float cooldown[NK_H][NK_W];                 // bushes / trees regrow
static int   tx = -1, ty = -1, tvp, tvs;           // target cell + its primary / secondary verb
static int   acting = V_NONE, act_x, act_y; static float act_t;
static int   pending = V_NONE, pend_x, pend_y;     // click-to-move: do this on arrival
static float idle_t; static bool autopilot;
static int   face_x = 0, face_y = 1;
static int   camx, camy;
static float clock_min = 8 * 60;
static char  msg[40]; static float msg_t;
static void say(const char *s) { snprintf(msg, sizeof msg, "%s", s); msg_t = 1.8f; }
#define ME (&nk_people[0])

static int person_on(int x, int y) {
    for (int i = 1; i < nk_np; i++) if ((int)nk_people[i].x == x && (int)nk_people[i].y == y) return i;
    return -1;
}

// what can you do with the thing on (x,y)? primary + secondary (V_NONE if not)
static void verbs_at(int x, int y, int *p, int *s) {
    *p = *s = V_NONE;
    if (!nk_in(x, y)) return;
    if (person_on(x, y) >= 0) { *p = V_CHAT; return; }
    int pl = nk_get(0, x, y, NKL_PLANT), b = nk_get(0, x, y, NKL_BUILD), g = nk_get(0, x, y, NKL_GROUND);
    if (pl == NKP_BUSH) { if (cooldown[y][x] <= 0) { *p = V_EAT_BUSH; *s = V_PICK; } return; }
    if (pl == NKP_TREE) { *p = cooldown[y][x] <= 0 ? V_BRANCH : V_CHOP; *s = cooldown[y][x] <= 0 ? V_CHOP : V_NONE; return; }
    if (b == NKP_STOVE) { if (meals) { *p = V_EAT_MEAL; *s = berries >= 2 ? V_COOK : V_NONE; } else *p = V_COOK; return; }
    if (b == NKP_BED)   { *p = V_SLEEP; return; }
    if (b == NKP_CHAIR) { *p = V_SIT; return; }
    if (g == NKP_WATER) { *p = V_DRINK; return; }
    if (g == NKP_ROCK && !b && !pl) { *p = V_KNAP; return; }
}

static bool can_do(int v) {
    if (v == V_COOK && berries < 2) { say("needs 2 berries"); return false; }
    if (v == V_EAT_MEAL && !meals) return false;
    return v != V_NONE;
}

static void start_act(int v, int x, int y) {
    if (!can_do(v)) return;
    acting = v; act_x = x; act_y = y; act_t = VERB[v].secs;
    if ((v == V_SIT || v == V_SLEEP) && nk_walkable(x, y)) { ME->x = x + 0.5f; ME->y = y + 0.5f; }   // onto the chair / into bed
    if (v == V_CHAT) { int o = person_on(x, y); if (o >= 0) nk_person_order(o, NKG_TILE, (int)nk_people[o].x, (int)nk_people[o].y, NKN_COMFORT, 3, "chatting", "chat"); }
}

static void finish_act(void) {
    int x = act_x, y = act_y;
    switch (acting) {
    case V_EAT_BUSH: cooldown[y][x] = 40; break;
    case V_PICK:     berries += 2; cooldown[y][x] = 40; say("+2 berries"); break;
    case V_BRANCH:   sticks += 2; leaves++; cooldown[y][x] = 30; say("+2 sticks +1 leaf"); break;
    case V_CHOP:     nk_set(0, x, y, NKL_PLANT, NKP_NONE); logs++; say("+1 log"); break;
    case V_COOK:     berries -= 2; meals++; say("+1 meal"); break;
    case V_EAT_MEAL: meals--; break;
    case V_KNAP:     stones++; say("+1 sharp stone"); break;
    }
    acting = V_NONE;
}

// ---- moving with collision -------------------------------------------------------------------
static bool free_at(float x, float y) {
    float r = 0.28f;
    return nk_walkable((int)(x - r), (int)(y - r)) && nk_walkable((int)(x + r), (int)(y - r)) &&
           nk_walkable((int)(x - r), (int)(y + r)) && nk_walkable((int)(x + r), (int)(y + r));
}

static int  fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static bool any_input(void) {
    static const int K[] = {'W', 'A', 'S', 'D', 'E', 'Q', '1', '2', KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_SPACE};
    for (unsigned k = 0; k < sizeof K / sizeof K[0]; k++) if (key(K[k])) return true;
    return mouse_pressed(MOUSE_LEFT) || mouse_pressed(MOUSE_RIGHT);
}

void init(void) {
    colorkey(0);
    nk_world_default(3);
    ME->x = 12.5f; ME->y = 12.5f;
    for (int k = 0; k < NKN_COUNT; k++) { ME->need[k] = 0.75f; ME->rate[k] = 0.006f; }
    ME->state = NKS_IDLE;
}

void update(void) {
    float d = dt();
    NkPerson *p = ME;
    int mx = mouse_x(), my = mouse_y();
    static int lmx, lmy; static float mouse_quiet = 99;
    if (mx != lmx || my != lmy) mouse_quiet = 0; else mouse_quiet += d;
    lmx = mx; lmy = my;
    if (msg_t > 0) msg_t -= d;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (cooldown[y][x] > 0) cooldown[y][x] -= d;

    // sleeping fast-forwards time; any key wakes you
    float tscale = acting == V_SLEEP ? 6 : 1;
    clock_min += d * 4 * tscale;
    if (clock_min >= 24 * 60) clock_min -= 24 * 60;

    // ---- who is in control
    bool input = any_input();
    if (input) { idle_t = 0; if (autopilot) { autopilot = false; nk_person_stop(0); say("you have control"); } }
    else if (acting == V_NONE && !p->ordered) idle_t += d;
    if (!autopilot && idle_t > AUTOPILOT_AFTER) { autopilot = true; say("autopilot"); }

    if (autopilot) {                       // the shared autonomy drives (needs -> stove / water / bed / chair)
        nk_people_update(d);
        tx = -1;
        return;
    }
    // you drive: hold the shared autonomy off for person 0, the others keep living
    if (!p->ordered) { p->state = NKS_IDLE; p->t = 5; }
    nk_people_update(d * tscale);

    // ---- walking
    float vx = 0, vy = 0;
    if (key('A') || key(KEY_LEFT))  vx -= 1;
    if (key('D') || key(KEY_RIGHT)) vx += 1;
    if (key('W') || key(KEY_UP))    vy -= 1;
    if (key('S') || key(KEY_DOWN))  vy += 1;
    if (vx || vy) {
        if (acting == V_SLEEP || acting) { acting = V_NONE; }        // moving cancels what you were doing
        if (p->ordered) { nk_person_stop(0); pending = V_NONE; }
        float len = fsqrt(vx * vx + vy * vy), sp = 4.0f * d;
        float nx = p->x + vx / len * sp, ny = p->y + vy / len * sp;
        if (free_at(nx, p->y)) p->x = nx;
        if (free_at(p->x, ny)) p->y = ny;
        if (vx < 0 && vx * vx >= vy * vy) { face_x = -1; face_y = 0; }
        else if (vx > 0 && vx * vx >= vy * vy) { face_x = 1; face_y = 0; }
        else if (vy) { face_x = 0; face_y = vy < 0 ? -1 : 1; }
    } else if (acting == V_SLEEP && input) acting = V_NONE;

    // ---- doing
    if (acting) {
        act_t -= d * tscale;
        if (VERB[acting].need >= 0) p->need[VERB[acting].need] = clamp(p->need[VERB[acting].need] + 0.25f * d * tscale, 0, 1);
        if (act_t <= 0) finish_act();
    }
    // click-to-move arrived?
    if (pending && p->finished) { p->finished = 0; start_act(pending, pend_x, pend_y); pending = V_NONE; }

    // ---- the target: the mouse when it points at something within reach, else what you face
    int pcx = (int)p->x, pcy = (int)p->y;
    int mcx = fdiv(mx - camx, TS), mcy = fdiv(my - camy, TS);
    float mdx = mcx + 0.5f - p->x, mdy = mcy + 0.5f - p->y;
    bool mouse_near = mdx * mdx + mdy * mdy <= REACH * REACH;
    int a, b;
    tx = -1;
    if (mouse_near && mouse_quiet < 2) { verbs_at(mcx, mcy, &a, &b); if (a) { tx = mcx; ty = mcy; } }
    if (tx < 0) { verbs_at(pcx + face_x, pcy + face_y, &a, &b); if (a) { tx = pcx + face_x; ty = pcy + face_y; } }
    if (tx < 0) { verbs_at(pcx, pcy, &a, &b); if (a) { tx = pcx; ty = pcy; } }        // the chair / bed you stand on
    tvp = tvs = V_NONE;
    if (tx >= 0) verbs_at(tx, ty, &tvp, &tvs);

    if (!acting && tx >= 0) {
        if (keyp('E')) start_act(tvp, tx, ty);
        if (keyp('Q') && tvs) start_act(tvs, tx, ty);
    }
    if (keyp('1')) { if (berries) { berries--; p->need[NKN_HUNGER] = clamp(p->need[NKN_HUNGER] + 0.15f, 0, 1); say("ate a berry"); } else say("no berries"); }
    if (keyp('2')) { if (meals) { meals--; p->need[NKN_HUNGER] = clamp(p->need[NKN_HUNGER] + 0.6f, 0, 1); say("ate a meal"); } else say("no meals"); }

    // ---- mouse: click within reach = do it, click further = walk there (and do it)
    bool lc = mouse_pressed(MOUSE_LEFT), rc = mouse_pressed(MOUSE_RIGHT);
    if ((lc || rc) && !acting) {
        int vp, vs; verbs_at(mcx, mcy, &vp, &vs);
        int v = lc ? vp : vs;
        if (mouse_near && v) start_act(v, mcx, mcy);
        else if (lc && nk_in(mcx, mcy)) {
            int mode = v ? NKG_NEXT : NKG_TILE;
            if (nk_person_order(0, mode, mcx, mcy, -1, 0, v ? VERB[v].ing : "walking", v ? "it" : "spot")) { pending = v; pend_x = mcx; pend_y = mcy; }
            else say("can't get there");
        }
    }
}

// ---- draw ---------------------------------------------------------------------------------------
static void needbar(int x, int y, float v) {
    rectfill(x, y, 30, 4, CLR_BROWNISH_BLACK);
    rectfill(x, y, (int)(30 * v), 4, v > 0.5f ? CLR_MEDIUM_GREEN : v > 0.25f ? CLR_ORANGE : CLR_RED);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BROWNISH_BLACK);
    NkPerson *p = ME;
    camx = SCREEN_W / 2 - (int)(p->x * TS);
    camy = SCREEN_H / 2 - (int)(p->y * TS);
    camx = mid(SCREEN_W - NK_W * TS, camx, 0);
    camy = mid(SCREEN_H - NK_H * TS, camy, 0);
    nk_draw_level(0, camx, camy, TS);
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++)
        if (cooldown[y][x] > 0 && nk_get(0, x, y, NKL_PLANT) == NKP_BUSH)
            circfill(camx + x * TS + TS / 2, camy + y * TS + TS / 2 + 1, TS / 4 + 1, CLR_DARK_GREEN);
    // reach ring (faint) + the target
    if (!autopilot) {
        fillp(FILL_DOTS, -1);
        circ(camx + (int)(p->x * TS), camy + (int)(p->y * TS), (int)(REACH * TS), CLR_LIGHT_GREY);
        fillp_reset();
    }
    if (tx >= 0 && !acting) rect(camx + tx * TS - 1, camy + ty * TS - 1, TS + 2, TS + 2, blink(12) ? CLR_WHITE : CLR_LIGHT_YELLOW);
    if (pending && p->ordered) rect(camx + pend_x * TS, camy + pend_y * TS, TS, TS, CLR_BLUE);
    for (int i = nk_np - 1; i >= 0; i--) nk_person_draw(i, camx, camy, TS);
    // a little facing nub on you
    int px = camx + (int)(p->x * TS), py = camy + (int)(p->y * TS);
    if (!autopilot) pset(px + face_x * 4, py + face_y * 4 - 2, CLR_WHITE);

    font(FONT_SMALL);
    // the prompt over the target
    if (tx >= 0 && !acting && !autopilot) {
        char line1[40], line2[40];
        snprintf(line1, sizeof line1, "E %s", VERB[tvp].label);
        snprintf(line2, sizeof line2, "Q %s", tvs ? VERB[tvs].label : "");
        int w = max(text_width(line1), tvs ? text_width(line2) : 0) + 6, h = tvs ? 17 : 9;
        int bx = mid(1, camx + tx * TS + TS / 2 - w / 2, SCREEN_W - w - 1), by = camy + ty * TS - h - 3;
        if (by < 12) by = camy + ty * TS + TS + 3;
        rectfill(bx, by, w, h, CLR_BROWNISH_BLACK);
        rect(bx, by, w, h, CLR_INDIGO);
        print(line1, bx + 3, by + 2, can_do(tvp) || tvp == V_COOK ? CLR_WHITE : CLR_DARK_GREY);
        if (tvs) print(line2, bx + 3, by + 10, CLR_LIGHT_GREY);
    }
    // doing: progress over your head
    if (acting) {
        float f = 1 - act_t / VERB[acting].secs;
        rectfill(px - 10, py - TS - 8, 20, 3, CLR_BROWNISH_BLACK);
        rectfill(px - 10, py - TS - 8, (int)(20 * f), 3, CLR_GREEN);
        print_outline(VERB[acting].ing, px - text_width(VERB[acting].ing) / 2, py - TS - 15, CLR_WHITE, CLR_BROWNISH_BLACK);
    }
    if (acting == V_SLEEP) {
        fillp(FILL_CHECKER, -1); rectfill(0, 0, SCREEN_W, SCREEN_H, CLR_DARKER_BLUE); fillp_reset();
        print_outline("zzz  (any key wakes you)", SCREEN_W / 2 - 46, SCREEN_H / 2 - 30, CLR_WHITE, CLR_BROWNISH_BLACK);
    }
    // needs, top left
    rectfill(0, 0, 112, 22, CLR_DARKER_BLUE);
    for (int n = 0; n < NKN_COUNT; n++) {
        int x = 2 + (n % 2) * 56, y = 2 + (n / 2) * 10;
        font(FONT_TINY); print(NK_NEED_NAME[n], x, y, CLR_LIGHT_GREY); font(FONT_SMALL);
        needbar(x + 24, y + 1, p->need[n]);
    }
    // who's in control, top right
    rectfill(SCREEN_W - 92, 0, 92, 22, CLR_DARKER_BLUE);
    if (autopilot) {
        print("AUTOPILOT", SCREEN_W - 88, 3, blink(20) ? CLR_ORANGE : CLR_YELLOW);
        print(nk_person_doing(0), SCREEN_W - 88, 12, CLR_LIGHT_GREY);
    } else {
        print(str("%s (you)", p->name), SCREEN_W - 88, 3, CLR_WHITE);
        if (idle_t > AUTOPILOT_AFTER - 3) print(str("autopilot in %d", (int)(AUTOPILOT_AFTER - idle_t) + 1), SCREEN_W - 88, 12, CLR_ORANGE);
        else print(str("%02d:%02d", (int)clock_min / 60, (int)clock_min % 60), SCREEN_W - 88, 12, CLR_LIGHT_GREY);
    }
    // inventory, bottom
    static const int ICN[6] = {NKI_BERRY, NKI_HUNGER, NKI_STICK, NKI_LEAF, NKI_STONE, NKI_AXE};
    int inv[6] = {berries, meals, sticks, leaves, stones, logs};
    static const char *KEYS[6] = {"1", "2", "", "", "", ""};
    rectfill(0, SCREEN_H - 20, 6 * 20 + 4, 20, CLR_DARKER_BLUE);
    for (int k = 0; k < 6; k++) {
        int x = 2 + k * 20, y = SCREEN_H - 19;
        spr(ICN[k], x, y);
        print_outline(str("%d", inv[k]), x + 11, y + 10, inv[k] ? CLR_WHITE : CLR_DARK_GREY, CLR_BROWNISH_BLACK);
        if (KEYS[k][0]) { font(FONT_TINY); print(KEYS[k], x, y, CLR_YELLOW); font(FONT_SMALL); }
    }
    if (msg_t > 0) print_outline(msg, SCREEN_W / 2 - text_width(msg) / 2, SCREEN_H - 30, CLR_LIGHT_YELLOW, CLR_BROWNISH_BLACK);
    font(FONT_NORMAL);
    cursor_draw(CUR_ARROW);
}
