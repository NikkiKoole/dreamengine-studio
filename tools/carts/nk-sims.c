/* de:meta
{
  "slug": "nk-sims",
  "title": "NavKit sketch: household (character-first)",
  "status": "active",
  "created": "2026-11-21",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 2 of 4 (docs/design/navkit-ui-sketches.md); shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "Is character-first the right UI for NavKit's Dollhouse? Few people, and the game is about THEM.",
    "detail": "A household of three on the shared fake world. Portrait strip, a mood bubble over the selected person, big needs bars, the current action plus a queue of up to three. Click an object for a small menu of what the selected person can do with it; shift-click adds to the queue instead of replacing it. Live / Build / Buy modes: building and buying pause time and cost money. FINDINGS: (1) character-first fits 320x200 with room to spare: a 52 px character sheet (portraits, big face, mood, doing, four big bars) still leaves 148 px of zoomed-in world. (2) The queue needs to show the person's OWN idea too (greyed), or autonomy reads as disobedience. (3) Context menus only on things with verbs; bare ground = walk, no menu, keeps clicks cheap. (4) Build/Buy pausing time feels right for a dollhouse; money gives Buy a reason to be its own mode. (5) Played by the maker 2026-11-21: 'very nice'.",
    "controls": "Click a portrait (or Tab) to select · click an object: action menu · click the ground: walk there · Shift = add to queue · click a queued icon to cancel it · F1 Live / F2 Build / F3 Buy (or the buttons) · 1 2 3 speed, P pause · wheel zoom · WASD / middle-drag pan · Buy: Del sells what you hold, Esc puts it back"
  }
}
de:meta */
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-sims — NavKit UI sketch 2: the household, character-first.
//
// Dollhouse has two or three people and the game is about them, not the colony. So this layout
// spends its pixels on PEOPLE: faces, a mood you read without a number, needs as big bars, and
// what they are doing / about to do. The world view is zoomed in (12 px tiles) and the bottom
// panel is a character sheet. Build and Buy are separate modes that pause time, the way a
// dollhouse is "paused while you rearrange the furniture".
//
//   [ map: queue top-left, clock + money top-right, mood bubble over the selected person   ]
//   [modes][portraits][ big face · name · mood · doing ][ needs: 4 big bars              ]

#define MAPH   148
#define PANY   MAPH
#define MAXQ   3

enum { M_LIVE, M_BUILD, M_BUY };
static int mode = M_LIVE;

// ---- verbs: what a person can do with a thing -------------------------------------------------
enum { V_WALK, V_COOK, V_CLEAN, V_SLEEP, V_NAP, V_SIT, V_DRINK, V_CHOP, V_ADMIRE, V_BERRIES,
       V_CHAT, V_HUG, V_SELECT, V_STOP, V_COUNT };
typedef struct { const char *label, *ing; int icon, need, gmode; float secs; } Verb;
static const Verb VERB[V_COUNT] = {
    [V_WALK]    = {"Walk here",    "walking",        NKI_WALK,    -1,          NKG_TILE, 0},
    [V_COOK]    = {"Cook & eat",   "cooking",        NKI_HUNGER,  NKN_HUNGER,  NKG_TILE, 5},
    [V_CLEAN]   = {"Clean",        "cleaning",       NKI_EYE,     -1,          NKG_TILE, 3},
    [V_SLEEP]   = {"Sleep",        "sleeping",       NKI_ENERGY,  NKN_ENERGY,  NKG_TILE, 8},
    [V_NAP]     = {"Nap",          "napping",        NKI_ENERGY,  NKN_ENERGY,  NKG_TILE, 3},
    [V_SIT]     = {"Sit",          "sitting",        NKI_COMFORT, NKN_COMFORT, NKG_TILE, 4},
    [V_DRINK]   = {"Drink",        "drinking",       NKI_THIRST,  NKN_THIRST,  NKG_NEXT, 3},
    [V_CHOP]    = {"Chop down",    "chopping",       NKI_AXE,     -1,          NKG_NEXT, 4},
    [V_ADMIRE]  = {"Admire",       "admiring",       NKI_EYE,     NKN_COMFORT, NKG_NEXT, 2},
    [V_BERRIES] = {"Pick berries", "picking",        NKI_BERRY,   NKN_HUNGER,  NKG_NEXT, 2.5f},
    [V_CHAT]    = {"Chat",         "chatting",       NKI_CHAT,    NKN_COMFORT, NKG_NEXT, 4},
    [V_HUG]     = {"Hug",          "hugging",        NKI_HUG,     NKN_COMFORT, NKG_NEXT, 2},
    [V_SELECT]  = {"Switch to",    "",               NKI_LIVE,    -1,          NKG_TILE, 0},
    [V_STOP]    = {"Stop",         "",               NKI_REDO,    -1,          NKG_TILE, 0},
};

typedef struct { int verb, x, y, who; } Act;          // who = the other person (chat/hug) or -1

static int  sel = 0;                                  // selected person
static Act  cur[NK_MAXP];  static bool has_cur[NK_MAXP];
static Act  q[NK_MAXP][MAXQ]; static int qn[NK_MAXP];

// ---- view, time, money ----------------------------------------------------------------------
static int   ts = 12, camx = -10, camy = -40;
static int   speed = 1;                               // 0 pause, 1..3
static float clock_min = 8 * 60;                      // game time of day, minutes
static int   money = 1500;
static bool  panning; static int panmx, panmy, pancx, pancy;

// floating words ("+log", "can't reach") in world tile coords
typedef struct { float x, y, t; const char *txt; int col; } Floater;
static Floater fl[16];
static void floater(float x, float y, const char *txt, int col) {
    for (int k = 0; k < 16; k++) if (fl[k].t <= 0) { fl[k] = (Floater){x, y, 1.6f, txt, col}; return; }
}

// ---- the object menu ---------------------------------------------------------------------------
static struct { bool open; int x, y, tx, ty, who, n; int v[6]; const char *title; } menu;

static int verbs_for(int tx, int ty, int who, int *out, const char **title) {
    int n = 0;
    if (who >= 0) {
        *title = nk_people[who].name;
        if (who == sel) { out[n++] = V_STOP; return n; }
        out[n++] = V_CHAT; out[n++] = V_HUG; out[n++] = V_SELECT;
        return n;
    }
    int top = nk_top(0, tx, ty);
    *title = NK_PAINT[top].name;
    switch (top) {
    case NKP_STOVE: out[n++] = V_COOK;  out[n++] = V_CLEAN; break;
    case NKP_BED:   out[n++] = V_SLEEP; out[n++] = V_NAP;   break;
    case NKP_CHAIR: out[n++] = V_SIT;   break;
    case NKP_WATER: out[n++] = V_DRINK; break;
    case NKP_TREE:  out[n++] = V_CHOP;  out[n++] = V_ADMIRE; break;
    case NKP_BUSH:  out[n++] = V_BERRIES; out[n++] = V_ADMIRE; break;
    default: break;
    }
    return n;
}

// ---- the queue -----------------------------------------------------------------------------------
static void start_act(int i, Act a) {
    const Verb *v = &VERB[a.verb];
    int tx = a.x, ty = a.y;
    if (a.who >= 0) { tx = (int)nk_people[a.who].x; ty = (int)nk_people[a.who].y; }
    const char *what = a.who >= 0 ? nk_people[a.who].name : NK_PAINT[nk_top(0, tx, ty)].name;
    if (a.verb == V_WALK) what = "spot";
    if (!nk_person_order(i, v->gmode, tx, ty, v->need, v->secs, v->ing, what)) {
        floater(nk_people[i].x, nk_people[i].y - 1, "can't get there", CLR_RED);
        has_cur[i] = false;
        return;
    }
    cur[i] = a; has_cur[i] = true;
    if (a.who >= 0) {   // the other person stops what they do and waits for the chat / hug
        NkPerson *o = &nk_people[a.who];
        has_cur[a.who] = false;
        nk_person_order(a.who, NKG_TILE, (int)o->x, (int)o->y, v->need, v->secs + 3, v->ing, "chat");
    }
}

static void give(int i, Act a, bool append) {
    if (!append) {
        qn[i] = 0;
        nk_person_stop(i);
        has_cur[i] = false;
        start_act(i, a);
    } else if (!has_cur[i]) {
        start_act(i, a);                       // nothing of OURS running: start now
    } else if (qn[i] < MAXQ) {
        q[i][qn[i]++] = a;
    } else floater(nk_people[i].x, nk_people[i].y - 1, "queue full", CLR_ORANGE);
}

static void cancel_queued(int i, int k) {
    for (int j = k; j < qn[i] - 1; j++) q[i][j] = q[i][j + 1];
    qn[i]--;
}

static void tick_queues(void) {
    for (int i = 0; i < nk_np; i++) {
        NkPerson *p = &nk_people[i];
        if (has_cur[i] && p->finished) {           // done: apply the verb's effect on the world
            p->finished = 0; has_cur[i] = false;
            Act a = cur[i];
            if (a.verb == V_CHOP && nk_get(0, a.x, a.y, NKL_PLANT) == NKP_TREE) {
                nk_set(0, a.x, a.y, NKL_PLANT, NKP_NONE);
                floater(a.x + 0.5f, a.y, "+ log", CLR_LIGHT_YELLOW);
                money += 15;
            }
            if (a.verb == V_CLEAN) floater(a.x + 0.5f, a.y, "sparkling", CLR_WHITE);
        } else if (has_cur[i] && !p->ordered) has_cur[i] = false;   // dropped (path blocked)
        if (!has_cur[i] && !p->ordered && qn[i] > 0) {
            Act a = q[i][0];
            cancel_queued(i, 0);
            start_act(i, a);
        }
    }
}

// ---- Build + Buy ---------------------------------------------------------------------------------
enum { B_WALL, B_FLOOR, B_DOOR, B_REMOVE, B_COUNT };
static const char *BTOOL[B_COUNT] = {"Wall", "Floor", "Door", "Remove"};
static const int   BPAINT[B_COUNT] = {NKP_STONEWALL, NKP_PLANKFLOOR, NKP_DOOR, NKP_NONE};
static const int   BCOST[B_COUNT]  = {10, 4, 60, 0};
static int  btool = B_WALL;
static bool bdrag; static int bx0, by0;

#define NCAT 5
static const int CAT[NCAT]      = {NKP_STOVE, NKP_BED, NKP_CHAIR, NKP_TREE, NKP_BUSH};
static const int CAT_PRICE[NCAT] = {400, 300, 80, 50, 20};
static int  held = NKP_NONE, held_from_x = -1, held_from_y, held_price;   // the thing in hand

static int price_of(int p) { for (int k = 0; k < NCAT; k++) if (CAT[k] == p) return CAT_PRICE[k]; return 0; }
static bool indoors(int x, int y) {
    int n = 0;
    static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int k = 0; k < 4; k++) if (nk_get(0, x + d[k][0], y + d[k][1], NKL_BUILD)) n++;
    return n >= 2;
}
static void lift(int x, int y) {        // take a bought thing off the map, leaving the floor behind
    int p = nk_get(0, x, y, NKL_PLANT);
    if (p) nk_set(0, x, y, NKL_PLANT, NKP_NONE);
    else { p = nk_get(0, x, y, NKL_BUILD); nk_set(0, x, y, NKL_BUILD, indoors(x, y) ? NKP_PLANKFLOOR : NKP_NONE); }
    held = p; held_from_x = x; held_from_y = y; held_price = 0;
}
static bool can_place(int p, int x, int y) {
    if (!nk_in(x, y) || nk_get(0, x, y, NKL_GROUND) == NKP_WATER || nk_get(0, x, y, NKL_PLANT)) return false;
    int b = nk_get(0, x, y, NKL_BUILD);
    if (NK_PAINT[p].layer == NKL_PLANT) return b == NKP_NONE;
    return b == NKP_NONE || b == NKP_PLANKFLOOR || b == NKP_STONEFLOOR;
}
static void put_back(void) {
    if (held && held_from_x >= 0) nk_put(0, held_from_x, held_from_y, held);
    held = NKP_NONE; held_from_x = -1;
}
// cells a build drag covers: walls run along one axis, floors fill a rect
static int build_cells(int x1, int y1, int out[][2]) {
    int n = 0;
    if (btool == B_WALL) {
        bool horiz = abs(x1 - bx0) >= abs(y1 - by0);
        int a = horiz ? bx0 : by0, b = horiz ? x1 : y1, s = a < b ? 1 : -1;
        for (int k = a;; k += s) { out[n][0] = horiz ? k : bx0; out[n][1] = horiz ? by0 : k; n++; if (k == b) break; }
    } else if (btool == B_DOOR) { out[0][0] = x1; out[0][1] = y1; n = 1; }
    else {
        for (int y = min(by0, y1); y <= max(by0, y1); y++)
            for (int x = min(bx0, x1); x <= max(bx0, x1); x++) { out[n][0] = x; out[n][1] = y; n++; }
    }
    return n;
}
static int build_cost(int n, int cells[][2]) {
    int c = 0;
    for (int k = 0; k < n; k++) {
        int b = nk_get(0, cells[k][0], cells[k][1], NKL_BUILD);
        if (btool == B_REMOVE) { if (b >= NKP_STONEWALL && b <= NKP_DOOR) c -= b == NKP_DOOR ? 60 : 8; }
        else if (b != BPAINT[btool]) c += BCOST[btool];
    }
    return c;
}
static bool build_ok(int x, int y) {
    int b = nk_get(0, x, y, NKL_BUILD);
    if (btool == B_DOOR) return b == NKP_STONEWALL || b == NKP_WOODWALL || b == NKP_BRICKWALL;
    if (btool == B_REMOVE) return b >= NKP_STONEWALL && b <= NKP_DOOR;
    return nk_in(x, y) && nk_get(0, x, y, NKL_GROUND) != NKP_WATER && (b == NKP_NONE || b < NKP_STOVE);
}

// ---- input helpers ---------------------------------------------------------------------------------
static bool shift(void) { return key(340) || key(344); }
static int  fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int  wcx(void) { return fdiv(mouse_x() - camx, ts); }
static int  wcy(void) { return fdiv(mouse_y() - camy, ts); }
static bool on_map(void) { return mouse_y() < MAPH; }
static int  person_at_mouse(void) {
    float wx = (mouse_x() - camx) / (float)ts, wy = (mouse_y() - camy) / (float)ts;
    for (int i = 0; i < nk_np; i++) {
        float dx = nk_people[i].x - wx, dy = nk_people[i].y - 0.3f - wy;
        if (dx > -0.6f && dx < 0.6f && dy > -0.8f && dy < 0.7f) return i;
    }
    return -1;
}
static void clamp_cam(void) {
    camx = mid(SCREEN_W - NK_W * ts - 8, camx, 8);
    camy = mid(MAPH - NK_H * ts - 8, camy, 8);
}
static void center_on(int i) {
    camx = SCREEN_W / 2 - (int)(nk_people[i].x * ts);
    camy = MAPH / 2 - (int)(nk_people[i].y * ts);
    clamp_cam();
}

// ---- UI geometry -------------------------------------------------------------------------------------
static int modebtn_y(int m) { return PANY + 1 + m * 17; }
static int portrait_y(int i) { return PANY + 1 + i * 17; }
#define PORTX 21
#define QX 3
#define QY 3
static int qslot_x(int k) { return QX + 24 + k * 18; }
static int speed_x(int s) { return SCREEN_W - 46 + s * 11; }
#define SPEEDY 3

static const char *tip;

void init(void) {
    colorkey(0);
    nk_world_default(3);
    // a dollhouse starts at home: everyone indoors, the camera on the house
    static const int HOME[3][2] = {{11, 8}, {16, 10}, {12, 12}};
    for (int i = 0; i < nk_np; i++) { nk_people[i].x = HOME[i][0] + 0.5f; nk_people[i].y = HOME[i][1] + 0.5f; }
    camx = SCREEN_W / 2 - (int)(13.5f * ts); camy = MAPH / 2 - 10 * ts;
    clamp_cam();
}

// ---- update ------------------------------------------------------------------------------------------
static void set_mode(int m) {
    if (mode == M_BUY && m != M_BUY) put_back();
    mode = m; menu.open = false; bdrag = false;
}

void update(void) {
    int mx = mouse_x(), my = mouse_y();
    tip = NULL;
    float d = dt() * (mode == M_LIVE ? (speed == 3 ? 4 : speed) : 0);   // build/buy pause time
    clock_min += d * 10;
    if (clock_min >= 24 * 60) clock_min -= 24 * 60;
    nk_people_update(d);
    tick_queues();
    for (int k = 0; k < 16; k++) if (fl[k].t > 0) { fl[k].t -= dt(); fl[k].y -= dt() * 0.8f; }

    // keys
    if (keyp(290)) set_mode(M_LIVE);
    if (keyp(291)) set_mode(M_BUILD);
    if (keyp(292)) set_mode(M_BUY);
    if (keyp(KEY_TAB)) sel = (sel + 1) % nk_np;
    for (int s = 1; s <= 3; s++) if (keyp('0' + s)) speed = s;
    if (keyp('P')) speed = speed ? 0 : 1;
    if (keyp(KEY_ESCAPE)) { menu.open = false; bdrag = false; put_back(); }
    int pan = (int)(200 * dt());
    if (key('A') || key(KEY_LEFT))  camx += pan;
    if (key('D') || key(KEY_RIGHT)) camx -= pan;
    if (key('W') || key(KEY_UP))    camy += pan;
    if (key('S') || key(KEY_DOWN))  camy -= pan;
    if (mouse_wheel() != 0 && on_map()) {
        int nt = mid(8, ts + (mouse_wheel() > 0 ? 4 : -4), 16);
        float wx = (mx - camx) / (float)ts, wy = (my - camy) / (float)ts;
        ts = nt; camx = mx - (int)(wx * ts); camy = my - (int)(wy * ts);
    }
    clamp_cam();
    if (!panning && on_map() && (mouse_pressed(MOUSE_MIDDLE) || (key(KEY_SPACE) && mouse_pressed(MOUSE_LEFT)))) {
        panning = true; panmx = mx; panmy = my; pancx = camx; pancy = camy;
    }
    if (panning) {
        camx = pancx + mx - panmx; camy = pancy + my - panmy; clamp_cam();
        if (!mouse_down(MOUSE_MIDDLE) && !mouse_down(MOUSE_LEFT)) panning = false;
        return;
    }

    bool click = mouse_pressed(MOUSE_LEFT);

    // mode buttons + speed buttons (always there)
    static const char *MODEN[3] = {"Live (F1)", "Build (F2)", "Buy (F3)"};
    for (int m = 0; m < 3; m++)
        if (point_in_box(mx, my, 1, modebtn_y(m), 18, 16)) { tip = MODEN[m]; if (click) { set_mode(m); return; } }
    static const char *SPN[4] = {"pause (P)", "normal (1)", "fast (2)", "fastest (3)"};
    for (int s = 0; s < 4; s++)
        if (point_in_box(mx, my, speed_x(s), SPEEDY, 10, 9)) { tip = SPN[s]; if (click) { speed = s; return; } }

    if (mode == M_LIVE) {
        // portraits
        for (int i = 0; i < nk_np; i++)
            if (point_in_box(mx, my, PORTX, portrait_y(i), 24, 16)) {
                tip = str("%s: %s", nk_people[i].name, nk_person_doing(i));
                if (click) { if (sel == i) center_on(i); sel = i; menu.open = false; return; }
            }
        // queue icons: click to cancel
        if (has_cur[sel] && point_in_box(mx, my, QX, QY, 20, 20)) {
            tip = str("%s (click: cancel)", VERB[cur[sel].verb].label);
            if (click) { nk_person_stop(sel); has_cur[sel] = false; return; }
        }
        for (int k = 0; k < qn[sel]; k++)
            if (point_in_box(mx, my, qslot_x(k), QY + 2, 16, 16)) {
                tip = str("then: %s (click: cancel)", VERB[q[sel][k].verb].label);
                if (click) { cancel_queued(sel, k); return; }
            }
        // the open menu
        if (menu.open) {
            for (int k = 0; k < menu.n; k++)
                if (point_in_box(mx, my, menu.x, menu.y + 9 + k * 15, 78, 15) && click) {
                    int v = menu.v[k];
                    menu.open = false;
                    if (v == V_SELECT) { sel = menu.who; return; }
                    if (v == V_STOP) { qn[sel] = 0; nk_person_stop(sel); has_cur[sel] = false; return; }
                    give(sel, (Act){v, menu.tx, menu.ty, menu.who}, shift());
                    return;
                }
            if (click || mouse_pressed(MOUSE_RIGHT)) { menu.open = false; if (!click) return; }
        }
        if (on_map() && mouse_pressed(MOUSE_RIGHT)) return;
        if (on_map() && click) {
            int tx = wcx(), ty = wcy(), who = person_at_mouse();
            int v[6]; const char *title;
            int n = verbs_for(tx, ty, who, v, &title);
            if (n > 0) {
                menu.open = true; menu.n = n; menu.tx = tx; menu.ty = ty; menu.who = who; menu.title = title;
                for (int k = 0; k < n; k++) menu.v[k] = v[k];
                menu.x = mid(1, mx + 4, SCREEN_W - 80); menu.y = mid(1, my - 4, MAPH - 10 - n * 15);
            } else if (nk_walkable(tx, ty)) {
                give(sel, (Act){V_WALK, tx, ty, -1}, shift());
                floater(tx + 0.5f, ty + 0.2f, "v", CLR_WHITE);
            }
        }
    } else if (mode == M_BUILD) {
        for (int b = 0; b < B_COUNT; b++)
            if (point_in_box(mx, my, 24 + b * 40, PANY + 6, 36, 30)) {
                tip = b == B_WALL ? "drag a straight wall" : b == B_FLOOR ? "drag a floor area" : b == B_DOOR ? "click a wall" : "drag over walls / floors / doors";
                if (click) btool = b;
            }
        if (on_map() && click && !bdrag) { bdrag = true; bx0 = wcx(); by0 = wcy(); }
        if (bdrag && !mouse_down(MOUSE_LEFT)) {
            static int cells[NK_W * NK_H][2];
            int n = build_cells(wcx(), wcy(), cells), cost = build_cost(n, cells);
            if (cost > money) floater(wcx(), wcy(), "not enough money", CLR_RED);
            else {
                for (int k = 0; k < n; k++) {
                    int x = cells[k][0], y = cells[k][1];
                    if (!build_ok(x, y)) continue;
                    if (btool == B_REMOVE) nk_set(0, x, y, NKL_BUILD, NKP_NONE);
                    else nk_put(0, x, y, BPAINT[btool]);
                }
                money -= cost;
            }
            bdrag = false;
        }
    } else {  // M_BUY
        for (int k = 0; k < NCAT; k++)
            if (point_in_box(mx, my, 24 + k * 36, PANY + 6, 32, 30)) {
                tip = str("%s  $%d", NK_PAINT[CAT[k]].name, CAT_PRICE[k]);
                if (click) { put_back(); if (money >= CAT_PRICE[k]) { held = CAT[k]; held_price = CAT_PRICE[k]; held_from_x = -1; } }
            }
        if (held && (keyp(KEY_BACKSPACE) || keyp(261))) {           // Delete / Backspace: sell it
            if (held_from_x >= 0) { money += price_of(held); floater(held_from_x, held_from_y, str("+$%d", price_of(held)), CLR_GREEN); }
            held = NKP_NONE; held_from_x = -1;
        }
        if (held && mouse_pressed(MOUSE_RIGHT)) put_back();
        if (on_map() && click) {
            int tx = wcx(), ty = wcy();
            if (held) {
                if (can_place(held, tx, ty)) {
                    nk_put(0, tx, ty, held);
                    money -= held_price;
                    int again = held, price = held_price;
                    held = NKP_NONE; held_from_x = -1;
                    if (shift() && money >= price && price) { held = again; held_price = price; }   // shift: place another
                }
            } else {
                int p = nk_top(0, tx, ty);
                if (price_of(p)) lift(tx, ty);
            }
        }
    }
}

// ---- drawing pieces ------------------------------------------------------------------------------------
static int mood_col(float m) { return m > 0.6f ? CLR_GREEN : m > 0.35f ? CLR_YELLOW : CLR_RED; }
static int bar_col(float v)  { return v > 0.6f ? CLR_MEDIUM_GREEN : v > 0.3f ? CLR_ORANGE : CLR_RED; }

// a face, s px square: background tinted by mood, mouth follows mood
static void draw_face(int i, int x, int y, int s) {
    NkPerson *p = &nk_people[i];
    float m = nk_mood(i);
    rectfill(x, y, s, s, CLR_DARKER_BLUE);
    rectfill(x + s / 5, y + s * 3 / 4, s - 2 * (s / 5), s - s * 3 / 4, p->shirt);
    int cx = x + s / 2, cy = y + s * 9 / 20, r = s * 7 / 25;
    circfill(cx, cy, r, CLR_LIGHT_PEACH);
    rectfill(cx - r, cy - r, 2 * r + 1, r * 2 / 3 + 1, p->hair);
    int e = s >= 24 ? 2 : 1, ex = r / 2, ey = cy;
    rectfill(cx - ex - e / 2, ey, e, e, CLR_BROWNISH_BLACK);
    rectfill(cx + ex - e / 2, ey, e, e, CLR_BROWNISH_BLACK);
    int my = cy + r / 2 + 1, mw = r / 2 + 1;
    if (m > 0.6f) { line(cx - mw, my - 1, cx - mw + 1, my, CLR_DARK_RED); line(cx - mw + 1, my, cx + mw - 1, my, CLR_DARK_RED); line(cx + mw - 1, my, cx + mw, my - 1, CLR_DARK_RED); }
    else if (m > 0.35f) line(cx - mw + 1, my, cx + mw - 1, my, CLR_DARK_RED);
    else { line(cx - mw, my + 1, cx - mw + 1, my, CLR_DARK_RED); line(cx - mw + 1, my, cx + mw - 1, my, CLR_DARK_RED); line(cx + mw - 1, my, cx + mw, my + 1, CLR_DARK_RED); }
}

// the mood bubble over the selected person: a little face that bobs
static void mood_bubble(int i, int ox, int oy) {
    NkPerson *p = &nk_people[i];
    int cx = ox + (int)(p->x * ts), cy = oy + (int)(p->y * ts) - ts - 4 - (int)(now() * 2) % 2;
    int c = mood_col(nk_mood(i));
    circfill(cx, cy, 4, c); circ(cx, cy, 4, CLR_BROWNISH_BLACK);
    pset(cx - 1, cy - 1, CLR_BROWNISH_BLACK); pset(cx + 1, cy - 1, CLR_BROWNISH_BLACK);
    float m = nk_mood(i);
    if (m > 0.6f) { pset(cx - 2, cy + 1, CLR_BROWNISH_BLACK); line(cx - 1, cy + 2, cx + 1, cy + 2, CLR_BROWNISH_BLACK); pset(cx + 2, cy + 1, CLR_BROWNISH_BLACK); }
    else if (m > 0.35f) line(cx - 1, cy + 2, cx + 1, cy + 2, CLR_BROWNISH_BLACK);
    else { line(cx - 1, cy + 1, cx + 1, cy + 1, CLR_BROWNISH_BLACK); pset(cx - 2, cy + 2, CLR_BROWNISH_BLACK); pset(cx + 2, cy + 2, CLR_BROWNISH_BLACK); }
}

// anyone desperate shows a thought bubble with the need's icon
static void need_bubble(int i, int ox, int oy) {
    NkPerson *p = &nk_people[i];
    int low = nk_lowest_need(i);
    if (p->need[low] > 0.2f || (p->state == NKS_USE)) return;
    int cx = ox + (int)(p->x * ts) + 6, cy = oy + (int)(p->y * ts) - ts - 16;
    circfill(cx - 7, cy + 13, 1, CLR_WHITE);
    rrectfill(cx - 3, cy - 2, 20, 19, 4, CLR_WHITE);
    spr(NK_NEED_ICON[low], cx - 1, cy);
}

static void icon_box(int x, int y, int s, int icon, int border) {
    rectfill(x, y, s, s, CLR_DARKER_BLUE);
    rect(x, y, s, s, border);
    spr(icon, x + (s - 16) / 2, y + (s - 16) / 2);
}

static void draw_queue(void) {
    NkPerson *p = &nk_people[sel];
    int icon = -1, border = CLR_BLUE;
    if (has_cur[sel]) icon = VERB[cur[sel].verb].icon;
    else if (p->goal_need >= 0 && p->state != NKS_IDLE) { icon = NK_NEED_ICON[p->goal_need]; border = CLR_DARK_GREY; }
    if (icon < 0) return;
    icon_box(QX, QY, 20, icon, border);
    if (p->state == NKS_USE && p->ordered && p->use_secs > 0) {
        int w = (int)(18 * (1 - p->t / p->use_secs));
        rectfill(QX + 1, QY + 21, 18, 2, CLR_DARKER_GREY);
        rectfill(QX + 1, QY + 21, mid(0, w, 18), 2, CLR_GREEN);
    }
    if (!has_cur[sel]) { font(FONT_TINY); print("own idea", QX, QY + 22, CLR_LIGHT_GREY); font(FONT_NORMAL); }
    for (int k = 0; k < qn[sel]; k++) icon_box(qslot_x(k), QY + 2, 16, VERB[q[sel][k].verb].icon, CLR_INDIGO);
}

static void draw_menu(void) {
    if (!menu.open) return;
    int h = 9 + menu.n * 15 + 7;
    rectfill(menu.x + 2, menu.y + 2, 78, h, CLR_BROWNISH_BLACK);
    rectfill(menu.x, menu.y, 78, h, CLR_DARKER_BLUE);
    rect(menu.x, menu.y, 78, h, CLR_INDIGO);
    font(FONT_SMALL);
    print(menu.title, menu.x + 3, menu.y + 2, CLR_LIGHT_YELLOW);
    for (int k = 0; k < menu.n; k++) {
        int y = menu.y + 9 + k * 15, v = menu.v[k];
        bool hot = point_in_box(mouse_x(), mouse_y(), menu.x, y, 78, 15);
        if (hot) rectfill(menu.x + 1, y, 76, 15, CLR_DARK_BLUE);
        spr(VERB[v].icon, menu.x + 1, y);
        const char *lab = v == V_SELECT ? str("Switch to %s", nk_people[menu.who].name) : VERB[v].label;
        print(lab, menu.x + 19, y + 5, hot ? CLR_WHITE : CLR_LIGHT_GREY);
    }
    font(FONT_TINY);
    print(shift() ? "adds to queue" : "shift: add to queue", menu.x + 3, menu.y + h - 6, shift() ? CLR_GREEN : CLR_DARK_GREY);
    font(FONT_NORMAL);
}

static void draw_hud_top(void) {
    // clock + speed + money, top right of the map
    int h = (int)clock_min / 60, m = (int)clock_min % 60;
    rectfill(SCREEN_W - 92, 1, 91, 22, CLR_DARKER_BLUE);
    font(FONT_SMALL);
    print(str("%02d:%02d", h, m), SCREEN_W - 89, 4, mode == M_LIVE && speed ? CLR_WHITE : CLR_DARK_GREY);
    print(str("$%d", money), SCREEN_W - 89, 14, CLR_LIGHT_YELLOW);
    font(FONT_NORMAL);
    for (int s = 0; s < 4; s++) {
        int x = speed_x(s), on = s == speed;
        rectfill(x, SPEEDY, 10, 9, on ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
        rect(x, SPEEDY, 10, 9, on ? CLR_BLUE : CLR_DARKER_GREY);
        int c = on ? CLR_WHITE : CLR_LIGHT_GREY;
        if (s == 0) { rectfill(x + 3, SPEEDY + 2, 1, 5, c); rectfill(x + 6, SPEEDY + 2, 1, 5, c); }
        else for (int k = 0; k < s; k++) { int bx = x + 2 + k * 2 + (3 - s); trifill(bx, SPEEDY + 2, bx, SPEEDY + 6, bx + 2, SPEEDY + 4, c); }
    }
    if (mode != M_LIVE) { font(FONT_SMALL); print("paused", SCREEN_W - 40, 14, CLR_ORANGE); font(FONT_NORMAL); }
}

static void draw_live_panel(void) {
    int mx = mouse_x(), my = mouse_y();
    for (int i = 0; i < nk_np; i++) {
        int y = portrait_y(i);
        draw_face(i, PORTX + 4, y, 16);
        rectfill(PORTX, y, 3, 16, mood_col(nk_mood(i)));
        if (i == sel) rect(PORTX - 1, y - 1, 26, 18, CLR_WHITE);
        else if (point_in_box(mx, my, PORTX, y, 24, 16)) rect(PORTX - 1, y - 1, 26, 18, CLR_INDIGO);
        if (nk_people[i].need[nk_lowest_need(i)] < 0.2f && blink(20)) circfill(PORTX + 21, y + 2, 2, CLR_RED);
    }
    // the selected person, big
    NkPerson *p = &nk_people[sel];
    int x0 = 50;
    draw_face(sel, x0, PANY + 4, 32);
    rect(x0 - 1, PANY + 3, 34, 34, mood_col(nk_mood(sel)));
    print(p->name, x0 + 38, PANY + 4, CLR_WHITE);
    float m = nk_mood(sel);
    font(FONT_SMALL);
    print(m > 0.6f ? "happy" : m > 0.35f ? "okay" : "unhappy", x0 + 38, PANY + 14, mood_col(m));
    rectfill(x0 + 38, PANY + 21, 50, 3, CLR_DARKER_GREY);
    rectfill(x0 + 38, PANY + 21, (int)(50 * m), 3, mood_col(m));
    print(nk_person_doing(sel), x0 + 38, PANY + 28, CLR_LIGHT_GREY);
    if (qn[sel]) print(str("then %d more", qn[sel]), x0 + 38, PANY + 36, CLR_INDIGO);
    font(FONT_NORMAL);
    // needs: four big bars
    for (int n = 0; n < NKN_COUNT; n++) {
        int cx = 176 + (n % 2) * 72, cy = PANY + 2 + (n / 2) * 25;
        spr(NK_NEED_ICON[n], cx, cy + 3);
        font(FONT_SMALL);
        print(NK_NEED_NAME[n], cx + 18, cy + 3, CLR_LIGHT_GREY);
        font(FONT_NORMAL);
        float v = p->need[n];
        rectfill(cx + 18, cy + 11, 50, 8, CLR_BROWNISH_BLACK);
        rectfill(cx + 18, cy + 11, (int)(50 * v), 8, bar_col(v));
        rect(cx + 18, cy + 11, 50, 8, CLR_DARKER_GREY);
        if (p->state == NKS_USE && p->goal_need == n && blink(15)) print("+", cx + 60, cy + 1, CLR_GREEN);
    }
}

static void draw_build_panel(void) {
    int mx = mouse_x(), my = mouse_y();
    for (int b = 0; b < B_COUNT; b++) {
        int x = 24 + b * 40, y = PANY + 6;
        bool on = b == btool, hot = point_in_box(mx, my, x, y, 36, 30);
        rectfill(x, y, 36, 30, on ? CLR_DARK_BLUE : CLR_DARKER_BLUE);
        rect(x, y, 36, 30, on ? CLR_BLUE : hot ? CLR_INDIGO : CLR_DARKER_GREY);
        if (b == B_REMOVE) spr(NKI_ERASER, x + 10, y + 2);
        else nk_draw_paint(BPAINT[b], x + 11, y + 3, 14, 2, 2);
        font(FONT_SMALL);
        print_centered(BTOOL[b], x + 18, y + 21, on ? CLR_WHITE : CLR_LIGHT_GREY);
        font(FONT_NORMAL);
    }
    font(FONT_SMALL);
    print("BUILD", 190, PANY + 6, CLR_ORANGE);
    print("drag on the map", 190, PANY + 16, CLR_LIGHT_GREY);
    print(str("wall $%d  floor $%d", BCOST[0], BCOST[1]), 190, PANY + 26, CLR_DARK_GREY);
    print(str("door $%d  remove refunds", BCOST[2]), 190, PANY + 36, CLR_DARK_GREY);
    font(FONT_NORMAL);
}

static void draw_buy_panel(void) {
    int mx = mouse_x(), my = mouse_y();
    for (int k = 0; k < NCAT; k++) {
        int x = 24 + k * 36, y = PANY + 6;
        bool on = held == CAT[k], hot = point_in_box(mx, my, x, y, 32, 30), afford = money >= CAT_PRICE[k];
        rectfill(x, y, 32, 30, on ? CLR_DARK_BLUE : CLR_DARKER_BLUE);
        rect(x, y, 32, 30, on ? CLR_BLUE : hot ? CLR_INDIGO : CLR_DARKER_GREY);
        if (NK_PAINT[CAT[k]].layer == NKL_PLANT) nk_draw_paint(NKP_GRASS, x + 9, y + 2, 14, 1, 1);
        nk_draw_paint(CAT[k], x + 9, y + 2, 14, 1, 1);
        font(FONT_SMALL);
        print_centered(str("$%d", CAT_PRICE[k]), x + 16, y + 21, afford ? CLR_LIGHT_YELLOW : CLR_RED);
        font(FONT_NORMAL);
    }
    font(FONT_SMALL);
    print("BUY", 210, PANY + 6, CLR_ORANGE);
    print(held ? "click a free tile" : "pick, or click an", 210, PANY + 16, CLR_LIGHT_GREY);
    print(held ? "Esc back / Del sell" : "object to move it", 210, PANY + 26, CLR_LIGHT_GREY);
    print("shift: place more", 210, PANY + 36, CLR_DARK_GREY);
    font(FONT_NORMAL);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BROWNISH_BLACK);
    int mx = mouse_x(), my = mouse_y();

    // ---- the world
    clip(0, 0, SCREEN_W, MAPH);
    nk_draw_level(0, camx, camy, ts);
    if (mode == M_BUILD) {   // a faint grid helps you aim walls
        for (int y = 0; y <= NK_H; y++)
            for (int x = 0; x <= NK_W; x++) pset(camx + x * ts, camy + y * ts, CLR_BROWNISH_BLACK);
    }
    // target marker for the selected person's current order
    if (mode == M_LIVE && has_cur[sel]) {
        Act a = cur[sel];
        int tx = a.who >= 0 ? (int)nk_people[a.who].x : a.x, ty = a.who >= 0 ? (int)nk_people[a.who].y : a.y;
        rect(camx + tx * ts, camy + ty * ts, ts, ts, blink(10) ? CLR_WHITE : CLR_BLUE);
    }
    for (int i = 0; i < nk_np; i++) {
        if (i == sel && mode == M_LIVE) ovalfill(camx + (int)(nk_people[i].x * ts), camy + (int)(nk_people[i].y * ts) + ts / 4, ts / 2, ts / 5, CLR_BLUE);
        nk_person_draw(i, camx, camy, ts);
    }
    if (mode == M_LIVE) {
        for (int i = 0; i < nk_np; i++) need_bubble(i, camx, camy);
        mood_bubble(sel, camx, camy);
        // hover: outline what you'd click
        if (on_map() && !menu.open) {
            int who = person_at_mouse(), tx = wcx(), ty = wcy();
            if (who < 0) {
                int v[6]; const char *title;
                int n = verbs_for(tx, ty, -1, v, &title);
                if (n) { rect(camx + tx * ts - 1, camy + ty * ts - 1, ts + 2, ts + 2, CLR_LIGHT_YELLOW); tip = title; }
                else if (nk_walkable(tx, ty)) tip = shift() ? "walk here (queued)" : "walk here";
            } else tip = who == sel ? str("%s (selected)", nk_people[who].name) : str("%s: click for options", nk_people[who].name);
        }
    }
    if (mode == M_BUILD && on_map()) {
        static int cells[NK_W * NK_H][2];
        int n;
        if (bdrag) n = build_cells(wcx(), wcy(), cells);
        else { cells[0][0] = wcx(); cells[0][1] = wcy(); n = 1; }
        for (int k = 0; k < n; k++) {
            int x = cells[k][0], y = cells[k][1], sx = camx + x * ts, sy = camy + y * ts;
            if (!build_ok(x, y)) { fillp(FILL_CHECKER, -1); rectfill(sx, sy, ts, ts, CLR_RED); fillp_reset(); continue; }
            if (btool == B_REMOVE) { fillp(FILL_CHECKER, -1); rectfill(sx, sy, ts, ts, CLR_ORANGE); fillp_reset(); }
            else nk_draw_paint(BPAINT[btool], sx, sy, ts, x, y);
        }
        if (bdrag) {
            int cost = build_cost(n, cells);
            font(FONT_SMALL);
            print_outline(cost < 0 ? str("+$%d", -cost) : str("-$%d", cost), mx + 8, my - 8, cost > money ? CLR_RED : CLR_LIGHT_YELLOW, CLR_BROWNISH_BLACK);
            font(FONT_NORMAL);
        }
    }
    if (mode == M_BUY && on_map()) {
        int tx = wcx(), ty = wcy(), sx = camx + tx * ts, sy = camy + ty * ts;
        if (held) {
            nk_draw_paint(held, sx, sy, ts, tx, ty);
            rect(sx, sy, ts, ts, can_place(held, tx, ty) ? CLR_GREEN : CLR_RED);
        } else if (price_of(nk_top(0, tx, ty))) {
            rect(sx - 1, sy - 1, ts + 2, ts + 2, CLR_LIGHT_YELLOW);
            tip = str("pick up %s (sells for $%d)", NK_PAINT[nk_top(0, tx, ty)].name, price_of(nk_top(0, tx, ty)));
        }
    }
    font(FONT_SMALL);
    for (int k = 0; k < 16; k++)
        if (fl[k].t > 0) print_outline(fl[k].txt, camx + (int)(fl[k].x * ts) - text_width(fl[k].txt) / 2, camy + (int)(fl[k].y * ts), fl[k].col, CLR_BROWNISH_BLACK);
    font(FONT_NORMAL);
    if (mode == M_LIVE) draw_queue();
    clip(0, 0, 0, 0);
    draw_hud_top();
    if (mode == M_LIVE) draw_menu();

    // ---- bottom panel
    rectfill(0, PANY, SCREEN_W, SCREEN_H - PANY, CLR_DARKER_BLUE);
    line(0, PANY, SCREEN_W, PANY, CLR_INDIGO);
    static const int MICON[3] = {NKI_LIVE, NKI_BUILD, NKI_BUY};
    for (int m = 0; m < 3; m++) {
        int y = modebtn_y(m);
        bool on = m == mode, hot = point_in_box(mx, my, 1, y, 18, 16);
        rectfill(1, y, 18, 16, on ? CLR_DARK_BLUE : CLR_BROWNISH_BLACK);
        rect(1, y, 18, 16, on ? CLR_BLUE : hot ? CLR_INDIGO : CLR_DARKER_GREY);
        spr(MICON[m], 2, y);
    }
    if (mode == M_LIVE) draw_live_panel();
    else if (mode == M_BUILD) draw_build_panel();
    else draw_buy_panel();

    // tooltip near the pointer
    static bool moved; if (mx || my) moved = true;     // no tooltip before the pointer has moved (thumbnails)
    if (tip && !menu.open && moved) {
        font(FONT_SMALL);
        int w = text_width(tip) + 4, x = mid(0, mx + 8, SCREEN_W - w), y = my > 20 ? my - 10 : my + 12;
        rectfill(x, y, w, 8, CLR_BROWNISH_BLACK);
        print(tip, x + 2, y + 1, CLR_LIGHT_YELLOW);
        font(FONT_NORMAL);
    }

    if (panning) cursor_draw(CUR_MOVE);
    else if (mode == M_LIVE && on_map() && !menu.open && (person_at_mouse() >= 0 || nk_top(0, wcx(), wcy()) >= NKP_STOVE || nk_top(0, wcx(), wcy()) == NKP_WATER)) cursor_draw(CUR_HAND);
    else cursor_draw(CUR_ARROW);
}
