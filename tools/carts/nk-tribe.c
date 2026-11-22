/* de:meta
{
  "slug": "nk-tribe",
  "title": "NavKit sketch: a tribe of 240",
  "status": "active",
  "created": "2026-11-22",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 9, the scale question after nk-dials (docs/design/navkit-ui-sketches.md); shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "What changes when you lead hundreds? 240 people in 12 crews: the crew becomes the unit, orders go through crews, rules replace commands, and you drill tribe > crew > person to see why anyone does anything.",
    "detail": "The nk-dials plan grammar one level up. The top strip is crew banners, not faces: each shows what drives its members right now as one stacked bar (red = own need, blue = you asked, yellow = work the crew claimed, pink = the crew wants something, grey = idle). Pick a tool and drag on the map: with a crew selected the order goes to that crew (blue), without one it is open work any idle crew may claim (yellow). Crews that work your orders too long lose mood and push back: 'we want rest' cuts in front of your order. Rules (the RULES button) change how everyone decides at once: when to eat, how hard to work, whether crews take open work. The right panel drills tribe > crew > person, and a person's panel traces the chain: chopping, for Bram's crew, because you asked. Movement is shared flow fields (one per destination, not one path per person), which is also why the crowds walk in streams. FINDINGS: (1) Played by the maker 2026-11-22: did NOT land; hard to tell what was going on, unlike the earlier sketches. Kept as a probe because that is the finding. (2) Likely why: crews, delegation, open work, mood, pushback, rules and five colours all arrive at once; 240 dots have no body to watch; cause and effect sit seconds apart; it opens mid-story. (3) Lesson: grow into scale one concept at a time (the people dial moving up during play, crews appearing when faces stop fitting). (4) 240 workers finish everything in seconds: at scale the player's job is keeping work in the pipeline, which argues for standing or repeating orders. (5) 12 banners of 26 px is the 320 px limit.",
    "controls": "click a banner: a crew · click a dot: a person · 1-4 or click: chop / pick / wall / cancel, then drag on the map · Esc: up a level / drop tool · Tab: next crew · P: rules · Z: zoom (arrows or right-drag pan) · V: dots by why / by crew · Space: pause"
  }
}
de:meta */
#include <stdio.h>
#include <math.h>
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-tribe — NavKit UI sketch 9: the scale question. What breaks, and what survives one level up,
// when "who" is 240 people instead of 14?
//
//   - Faces don't fit and names stop mattering: the crew is the unit. The top strip is 12 banners;
//     each one is a stacked bar of WHY its members do what they do (the nk-dials colours).
//   - Orders go to crews, not people (delegation). A crew's plan is a list of area tasks; its
//     members fan out over the marks. Without a crew selected, a mark is OPEN work that idle
//     crews claim themselves.
//   - The crew has its own source: it WANTS (pink). Overworked crews push back against your order.
//   - Rules replace commands: three policy knobs change how all 240 decide.
//   - Exceptions, not alerts: the tribe panel only lists what needs you (starving, unrest, idle).
//   - Drill-down replaces the face strip: tribe > crew > person, and the person panel traces the
//     chain back to you ("chopping, for Bram's crew, because you asked").
//   - Under the hood: one distance field per destination (hearths, water, beds, each camp, each
//     task), shared by everyone. 240 people walk downhill; nobody runs their own pathfinder.

#define TOPH  26
#define BOTY  176
#define VIEWW 240                 // the map viewport; the panel sits to its right
#define PANX  241

#define NG     12                 // crews
#define PER    20                 // people per crew (member 0 leads)
#define NA     (NG * PER)
#define NCAMP  6
#define NNEED  3                  // hunger, thirst, energy (comfort left out: one less thing at this scale)

// ---- why someone does what they do (the nk-dials colours + two new ones) -----------------------
enum { W_NEED, W_ORDER, W_CLAIM, W_WANT, W_IDLE, W_COUNT };
static const int   WCOL[W_COUNT]  = {CLR_RED, CLR_BLUE, CLR_YELLOW, CLR_PINK, CLR_DARK_GREY};
static const char *WNAME[W_COUNT] = {"own need", "you asked", "claimed", "crew wants", "idle"};

enum { J_CHOP, J_PICK, J_WALL, J_COUNT };
static const char *JNAME[J_COUNT]  = {"chop", "pick", "wall"};
static const char *JING[J_COUNT]   = {"chopping", "picking", "building"};
static const float JSECS[J_COUNT]  = {20, 8, 14};
static const char *NEED_AT[NNEED]  = {"hearth", "water", "bed"};
static const char *NEED_NM[NNEED]  = {"food", "water", "sleep"};
static const float NEED_SECS[NNEED] = {3, 2, 7};

// ---- tasks: one designated area, owned by a crew (or open) -------------------------------------
#define MAXT 24
typedef struct { bool live; int job, owner, src, x0, y0, x1, y1, left; } Task;
static Task task[MAXT];
static unsigned char mark[NK_H][NK_W];        // task id + 1
static short claimby[NK_H][NK_W];             // person + 1

// ---- shared distance fields: one per destination, everybody walks downhill ---------------------
#define F_HOME NNEED
#define F_TASK (F_HOME + NCAMP)
#define NF     (F_TASK + MAXT)
#define FAR    0xFFFF
static unsigned short fld[NF][NK_H][NK_W];
static bool fdirty[NF];
static short bq[NK_W * NK_H];

typedef struct { int x, y; } Camp;
static const Camp camp[NCAMP] = {{25, 4}, {41, 9}, {3, 9}, {5, 23}, {15, 24}, {44, 26}};
static const int WOODS[5][3] = {{33, 3, 6}, {2, 2, 4}, {23, 19, 4}, {45, 19, 4}, {6, 27, 5}};   // x, y, radius

typedef struct {
    float x, y, ox, oy;                       // position in cells; ox/oy = personal spot inside a cell
    float need[NNEED], rate[NNEED];
    int grp, why, f, need_i, tid, wx, wy, nx, ny;
    bool moving, act;
    float t, think_t;
    char name[8];
} Ag;
static Ag ag[NA];

typedef struct { int src, tid; } CStep;       // a crew plan step: W_ORDER/W_CLAIM + task, or W_WANT
typedef struct { int col, home; float mood; CStep plan[4]; int n; } Crew;
static Crew crew[NG];
static const int CREW_COL[NG] = {CLR_GREEN, CLR_ORANGE, CLR_WHITE, CLR_INDIGO, CLR_LIGHT_PEACH, CLR_BROWN,
                                 CLR_LIME_GREEN, CLR_BLUE_GREEN, CLR_DARK_PURPLE, CLR_DARK_ORANGE, CLR_MEDIUM_GREY, CLR_MAUVE};

// ---- rules (policy): how everyone decides, not what one person does -----------------------------
static int pol_eat = 1, pol_pace = 1, pol_claim = 1;
static const float EAT_AT[3]     = {0.15f, 0.3f, 0.5f};
static const float PACE_WORK[3]  = {1.5f, 1.0f, 0.6f};
static const float PACE_DRAIN[3] = {0.4f, 1.0f, 2.6f};
static const float PACE_WALK[3]  = {0.9f, 1.0f, 1.25f};

// ---- view --------------------------------------------------------------------------------------
static int ts = 5, zoom, camx, camy = TOPH, colby;          // colby 0 = dots by why, 1 = by crew
static int selcrew = -1, selag = -1, tool = -1;
static bool frozen, polopen, tdrag, consumed;
static int tdx, tdy, cyc_starve, cyc_want, cyc_idle;
static int lmx = -1, lmy = -1; static bool moved;
static const char *tip; static char tipbuf[96];
#define TIP(...) (snprintf(tipbuf, sizeof tipbuf, __VA_ARGS__), tip = tipbuf)
static int cnt[W_COUNT], ccnt[NG][W_COUNT];

static const int   T_ICON[4] = {NKI_AXE, NKI_BERRY, NKI_BUILD, NKI_ERASER};
static const char *T_NAME[4] = {"chop trees", "pick berries", "build wall", "cancel marks"};

// =================================================================================================
// fields
static bool water_near(int x, int y) {
    return nk_get(0, x + 1, y, NKL_GROUND) == NKP_WATER || nk_get(0, x - 1, y, NKL_GROUND) == NKP_WATER ||
           nk_get(0, x, y + 1, NKL_GROUND) == NKP_WATER || nk_get(0, x, y - 1, NKL_GROUND) == NKP_WATER;
}
static bool is_source(int f, int x, int y) {
    if (f == NKN_HUNGER) return nk_get(0, x, y, NKL_BUILD) == NKP_STOVE;
    if (f == 1)          return water_near(x, y);
    if (f == 2)          return nk_get(0, x, y, NKL_BUILD) == NKP_BED;
    if (f < F_TASK)      { const Camp *c = &camp[f - F_HOME]; return abs(x - c->x) <= 2 && abs(y - c->y) <= 2; }
    int t = f - F_TASK;
    if (!task[t].live) return false;
    if (mark[y][x] && task[mark[y][x] - 1].job == J_WALL) return false;      // don't stand on a wall site
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        int nx = x + dx, ny = y + dy;
        if (nk_in(nx, ny) && mark[ny][nx] == t + 1 && !claimby[ny][nx]) return true;
    }
    return false;
}
static void field_build(int f) {
    int qh = 0, qt = 0;
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) {
        fld[f][y][x] = FAR;
        if (nk_walkable(x, y) && is_source(f, x, y)) { fld[f][y][x] = 0; bq[qt++] = (short)(y * NK_W + x); }
    }
    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    while (qh < qt) {
        int c = bq[qh++], x = c % NK_W, y = c / NK_W;
        for (int k = 0; k < 4; k++) {
            int nx = x + D[k][0], ny = y + D[k][1];
            if (!nk_in(nx, ny) || fld[f][ny][nx] != FAR || !nk_walkable(nx, ny)) continue;
            fld[f][ny][nx] = fld[f][y][x] + 1;
            bq[qt++] = (short)(ny * NK_W + nx);
        }
    }
    fdirty[f] = false;
}
static void dirty_all(void) { for (int f = 0; f < NF; f++) fdirty[f] = true; }
static int  fat(int f, int x, int y) { return nk_in(x, y) ? fld[f][y][x] : FAR; }
static int  reach(int f, int x, int y) {
    int b = fat(f, x, y);
    if (nk_walkable(x + 1, y)) b = min(b, fat(f, x + 1, y));
    if (nk_walkable(x - 1, y)) b = min(b, fat(f, x - 1, y));
    if (nk_walkable(x, y + 1)) b = min(b, fat(f, x, y + 1));
    if (nk_walkable(x, y - 1)) b = min(b, fat(f, x, y - 1));
    return b;
}

// =================================================================================================
// crews + tasks
static bool crew_push(int g, CStep s) {
    Crew *c = &crew[g];
    if (c->n == 4) return false;
    c->plan[c->n++] = s;
    return true;
}
static void crew_remove(int g, int k) {
    Crew *c = &crew[g];
    for (int j = k; j < c->n - 1; j++) c->plan[j] = c->plan[j + 1];
    c->n--;
}
static void crew_front(int g, CStep s) {
    Crew *c = &crew[g];
    if (c->n == 4) c->n--;
    for (int j = c->n; j > 0; j--) c->plan[j] = c->plan[j - 1];
    c->plan[0] = s; c->n++;
}
static bool valid_mark(int job, int x, int y) {
    if (mark[y][x]) return false;
    if (job == J_CHOP) return nk_get(0, x, y, NKL_PLANT) == NKP_TREE;
    if (job == J_PICK) return nk_get(0, x, y, NKL_PLANT) == NKP_BUSH;
    return nk_walkable(x, y) && !nk_get(0, x, y, NKL_BUILD);
}
static int make_task(int job, int x0, int y0, int x1, int y1, int owner) {
    int t = 0;
    while (t < MAXT && task[t].live) t++;
    if (t == MAXT) return -1;
    if (x0 > x1) { int s = x0; x0 = x1; x1 = s; }
    if (y0 > y1) { int s = y0; y0 = y1; y1 = s; }
    x0 = max(x0, 0); y0 = max(y0, 0); x1 = min(x1, NK_W - 1); y1 = min(y1, NK_H - 1);
    int n = 0;
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++)
        if (valid_mark(job, x, y)) { mark[y][x] = (unsigned char)(t + 1); claimby[y][x] = 0; n++; }
    if (!n) return -1;
    task[t] = (Task){true, job, owner, W_ORDER, x0, y0, x1, y1, n};
    if (owner < 0 || !crew_push(owner, (CStep){W_ORDER, t})) { task[t].owner = -1; task[t].src = W_CLAIM; }
    fdirty[F_TASK + t] = true;
    return t;
}
static void cancel_marks(int x0, int y0, int x1, int y1) {
    for (int y = min(y0, y1); y <= max(y0, y1); y++) for (int x = min(x0, x1); x <= max(x0, x1); x++) {
        if (!nk_in(x, y) || !mark[y][x] || claimby[y][x]) continue;
        int t = mark[y][x] - 1;
        task[t].left--; mark[y][x] = 0; fdirty[F_TASK + t] = true;
    }
}

static void crew_update(int g, float d) {
    Crew *c = &crew[g];
    for (int k = 0; k < c->n;) {                                     // retire finished tasks
        CStep *s = &c->plan[k];
        if (s->src != W_WANT && (!task[s->tid].live || task[s->tid].left <= 0)) { task[s->tid].live = false; fdirty[F_TASK + s->tid] = true; crew_remove(g, k); }
        else k++;
    }
    int front = c->n ? c->plan[0].src : W_IDLE;
    if (front == W_WANT) {
        c->mood += d / 15;
        if (c->mood > 0.85f) crew_remove(g, 0);
    } else {
        if (front == W_ORDER)      c->mood -= d * PACE_DRAIN[pol_pace] / 70;
        else if (front == W_CLAIM) c->mood -= d * PACE_DRAIN[pol_pace] / 240;
        else                       c->mood += d / 40;
        if (c->mood < 0.2f && front != W_IDLE) crew_front(g, (CStep){W_WANT, -1});   // pushback
    }
    c->mood = fminf(1.0f, fmaxf(0.0f, c->mood));
    if (c->n == 0 && pol_claim) {                                    // nothing to do: claim open work
        int best = -1, bd = 1 << 30;
        for (int t = 0; t < MAXT; t++) {
            if (!task[t].live || task[t].owner >= 0) continue;
            int dd = abs((task[t].x0 + task[t].x1) / 2 - camp[c->home].x) + abs((task[t].y0 + task[t].y1) / 2 - camp[c->home].y);
            if (dd < bd) { bd = dd; best = t; }
        }
        if (best >= 0) { task[best].owner = g; task[best].src = W_CLAIM; crew_push(g, (CStep){W_CLAIM, best}); }
    }
}

// =================================================================================================
// people: one tiny brain, same for all 240
static void go(int a, int why, int f) { ag[a].why = why; ag[a].f = f; ag[a].act = false; }
static void decide(int a) {
    Ag *p = &ag[a]; Crew *c = &crew[p->grp];
    int cx = (int)p->x, cy = (int)p->y, low = 0;
    for (int n = 1; n < NNEED; n++) if (p->need[n] < p->need[low]) low = n;
    if (p->need[low] < EAT_AT[pol_eat] && reach(low, cx, cy) != FAR) { p->need_i = low; go(a, W_NEED, low); return; }
    if (c->n) {
        CStep s = c->plan[0];
        if (s.src == W_WANT) { go(a, W_WANT, F_HOME + c->home); return; }
        if (reach(F_TASK + s.tid, cx, cy) != FAR) { p->tid = s.tid; go(a, s.src, F_TASK + s.tid); return; }
    }
    go(a, W_IDLE, F_HOME + c->home);
}
static void arrive(int a) {
    Ag *p = &ag[a];
    int cx = (int)p->x, cy = (int)p->y;
    if (p->why == W_NEED) { p->act = true; p->t = NEED_SECS[p->need_i]; return; }
    if (p->why == W_ORDER || p->why == W_CLAIM) {
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            int x = cx + dx, y = cy + dy;
            if (nk_in(x, y) && mark[y][x] == p->tid + 1 && !claimby[y][x]) {
                claimby[y][x] = (short)(a + 1); p->wx = x; p->wy = y;
                p->act = true; p->t = JSECS[task[p->tid].job] * PACE_WORK[pol_pace];
                fdirty[F_TASK + p->tid] = true;
                return;
            }
        }
        fdirty[F_TASK + p->tid] = true; p->think_t = 0;               // someone beat us to it
        return;
    }
    p->act = true; p->t = rnd_float_between(1.5f, 4);                 // idle / want: hang around camp
}
static void finish(int a) {
    Ag *p = &ag[a];
    p->act = false;
    if (p->why == W_NEED) { p->need[p->need_i] = 1; return; }
    if (p->why == W_ORDER || p->why == W_CLAIM) {
        int x = p->wx, y = p->wy, t = mark[y][x] - 1;
        if (t >= 0) {
            int job = task[t].job;
            if (job == J_CHOP) nk_set(0, x, y, NKL_PLANT, NKP_NONE);
            if (job == J_PICK) nk_set(0, x, y, NKL_PLANT, NKP_NONE);
            if (job == J_WALL) nk_put(0, x, y, NKP_STONEWALL);
            mark[y][x] = 0; task[t].left--;
            if (job != J_PICK) dirty_all(); else fdirty[F_TASK + t] = true;
        }
        claimby[y][x] = 0;
        return;
    }
    // mill about: step to a neighbouring camp cell
    int cx = (int)p->x, cy = (int)p->y, k = rnd(4);
    static const int D[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    int nx = cx + D[k][0], ny = cy + D[k][1];
    if (p->f >= 0 && nk_walkable(nx, ny) && fat(p->f, nx, ny) == 0) { p->nx = nx; p->ny = ny; p->moving = true; p->ox = rnd_float_between(-0.3f, 0.3f); p->oy = rnd_float_between(-0.3f, 0.3f); }
}
static void ag_update(int a, float d) {
    Ag *p = &ag[a];
    for (int n = 0; n < NNEED; n++) p->need[n] = fmaxf(0.0f, p->need[n] - p->rate[n] * d);
    if (p->act) {
        if ((p->t -= d) <= 0) { finish(a); if (!p->moving) decide(a); }
        return;
    }
    if ((p->think_t -= d) <= 0) { p->think_t = 0.5f + rnd_float() * 0.3f; decide(a); }
    if (p->moving) {
        float sp = 3.0f * PACE_WALK[pol_pace] * d;
        float tx = p->nx + 0.5f + p->ox, ty = p->ny + 0.5f + p->oy, dx = tx - p->x, dy = ty - p->y, l = sqrtf(dx * dx + dy * dy);
        if (l <= sp) { p->x = tx; p->y = ty; p->moving = false; }
        else { p->x += dx / l * sp; p->y += dy / l * sp; }
        return;
    }
    if (p->f < 0) return;
    int cx = (int)p->x, cy = (int)p->y, here = fat(p->f, cx, cy);
    if (here == 0 && nk_walkable(cx, cy)) { arrive(a); return; }
    static const int D[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    int best = here, bx = -1, by = -1;
    for (int k = 0; k < 4; k++) {
        int kk = (k + a) & 3, nx = cx + D[kk][0], ny = cy + D[kk][1];
        if (!nk_walkable(nx, ny)) continue;
        int v = fat(p->f, nx, ny);
        if (v < best) { best = v; bx = nx; by = ny; }
    }
    if (bx < 0) { p->think_t = fminf(p->think_t, 0.3f); return; }                        // nowhere to go from here: rethink soon
    p->nx = bx; p->ny = by; p->moving = true;
}

static float regrow_t;
static void regrow(float d) {                                          // the woods grow back, slowly
    if ((regrow_t -= d) > 0) return;
    regrow_t = 1.5f;
    const int *w = WOODS[rnd(5)];
    int x = w[0] + rnd_between(-w[2], w[2] + 1), y = w[1] + rnd_between(-w[2], w[2] + 1);
    if (!nk_in(x, y) || nk_get(0, x, y, NKL_GROUND) != NKP_GRASS || nk_get(0, x, y, NKL_BUILD) || nk_get(0, x, y, NKL_PLANT) || mark[y][x]) return;
    for (int a = 0; a < NA; a++) if ((int)ag[a].x == x && (int)ag[a].y == y) return;
    nk_put(0, x, y, rnd(3) ? NKP_TREE : NKP_BUSH);
    dirty_all();
}

static void sim(float d) {
    regrow(d);
    for (int f = 0; f < NF; f++) if (fdirty[f]) field_build(f);
    for (int g = 0; g < NG; g++) crew_update(g, d);
    for (int a = 0; a < NA; a++) ag_update(a, d);
    for (int w = 0; w < W_COUNT; w++) { cnt[w] = 0; for (int g = 0; g < NG; g++) ccnt[g][w] = 0; }
    for (int a = 0; a < NA; a++) { cnt[ag[a].why]++; ccnt[ag[a].grp][ag[a].why]++; }
}

// =================================================================================================
// words
static char dbuf[48];
static const char *doing(int a) {
    Ag *p = &ag[a];
    switch (p->why) {
    case W_NEED:  snprintf(dbuf, sizeof dbuf, p->act ? "%s" : "going to %s", p->act ? NK_NEED_ING[p->need_i] : NEED_AT[p->need_i]); break;
    case W_ORDER:
    case W_CLAIM: snprintf(dbuf, sizeof dbuf, "%s%s", p->act ? "" : "going ", p->act ? JING[task[p->tid].job] : str("to %s", JNAME[task[p->tid].job])); break;
    case W_WANT:  snprintf(dbuf, sizeof dbuf, "resting at camp"); break;
    default:      snprintf(dbuf, sizeof dbuf, "hanging around"); break;
    }
    return dbuf;
}
static const char *crewname(int g) { return ag[g * PER].name; }
static float worst_need(int a) { float w = 1; for (int n = 0; n < NNEED; n++) w = fminf(w, ag[a].need[n]); return w; }

// =================================================================================================
// setup
static void make_names(void) {
    static const char *A[16] = {"Bra", "Ka", "Mo", "Ti", "Ru", "Se", "Fi", "Lo", "Da", "Ne", "Ar", "Ho", "Vi", "Ze", "Pa", "Gu"};
    static const char *B[12] = {"m", "ra", "n", "sk", "lo", "x", "de", "na", "rt", "b", "li", "g"};
    for (int a = 0; a < NA; a++) {
        unsigned h = (unsigned)(a + 11) * 0x9E3779B1u;
        h ^= h >> 15; h *= 0x85EBCA6Bu; h ^= h >> 13;
        snprintf(ag[a].name, sizeof ag[a].name, "%s%s", A[h % 16], B[(h >> 4) % 12]);
    }
}
static void make_woods(void) {                                         // a tribe needs a forest to work in
    const int (*W)[3] = WOODS;
    for (int k = 0; k < 5; k++)
        for (int y = W[k][1] - W[k][2]; y <= W[k][1] + W[k][2]; y++)
            for (int x = W[k][0] - W[k][2]; x <= W[k][0] + W[k][2]; x++) {
                int dx = x - W[k][0], dy = y - W[k][1];
                if (!nk_in(x, y) || dx * dx + dy * dy > W[k][2] * W[k][2] || nk_get(0, x, y, NKL_BUILD)) continue;
                int g = nk_get(0, x, y, NKL_GROUND);
                if (g == NKP_WATER || g == NKP_SAND) continue;
                unsigned h = nk_hash(x, y) % 10;
                if (h < 5) nk_put(0, x, y, NKP_TREE); else if (h < 7) nk_put(0, x, y, NKP_BUSH);
            }
}
static void make_camps(void) {
    static const int BED[6][2] = {{-3, -1}, {-3, 1}, {3, -1}, {3, 1}, {-1, 3}, {1, 3}};
    for (int c = 0; c < NCAMP; c++) {
        int cx = camp[c].x, cy = camp[c].y;
        for (int y = cy - 4; y <= cy + 4; y++) for (int x = cx - 4; x <= cx + 4; x++) {
            int dd = (x - cx) * (x - cx) + (y - cy) * (y - cy);
            if (!nk_in(x, y) || dd > 13) continue;
            nk_set(0, x, y, NKL_PLANT, NKP_NONE);
            if (dd <= 6 && nk_get(0, x, y, NKL_GROUND) != NKP_WATER) nk_set(0, x, y, NKL_GROUND, NKP_DIRT);
        }
        nk_put(0, cx, cy, NKP_STOVE);
        for (int b = 0; b < 6; b++) if (nk_in(cx + BED[b][0], cy + BED[b][1])) nk_put(0, cx + BED[b][0], cy + BED[b][1], NKP_BED);
    }
}

void init(void) {
    colorkey(0);
    nk_world_default(0);
    make_woods();
    make_camps();
    make_names();
    for (int g = 0; g < NG; g++) crew[g] = (Crew){CREW_COL[g], g / 2, rnd_float_between(0.5f, 1.0f), {{0}}, 0};
    crew[5].mood = 0.24f;                                            // this one is close to pushing back
    for (int a = 0; a < NA; a++) {
        Ag *p = &ag[a];
        p->grp = a / PER;
        const Camp *c = &camp[crew[p->grp].home];
        int x = c->x, y = c->y;
        for (int k = 0; k < 40; k++) {
            int tx = c->x + rnd_between(-3, 4), ty = c->y + rnd_between(-3, 4);
            if (nk_walkable(tx, ty)) { x = tx; y = ty; break; }
        }
        p->ox = rnd_float_between(-0.3f, 0.3f); p->oy = rnd_float_between(-0.3f, 0.3f);
        p->x = x + 0.5f + p->ox; p->y = y + 0.5f + p->oy;
        for (int n = 0; n < NNEED; n++) p->need[n] = rnd_float_between(0.35f, 1.0f);
        p->rate[0] = 1.0f / rnd_float_between(160, 240);
        p->rate[1] = 1.0f / rnd_float_between(130, 190);
        p->rate[2] = 1.0f / rnd_float_between(220, 300);
        p->f = -1; p->why = W_IDLE; p->think_t = rnd_float() * 0.5f;
    }
    // a tribe already at work: orders to some crews, open work for the rest
    make_task(J_CHOP, 27, 0, 37, 8, 0);
    make_task(J_WALL, 30, 13, 46, 13, 2);
    make_task(J_CHOP, 0, 0, 7, 5, 5);
    make_task(J_PICK, 0, 14, 12, 29, 7);
    make_task(J_CHOP, 19, 14, 29, 23, -1);
    make_task(J_PICK, 20, 25, 47, 29, -1);
    make_task(J_CHOP, 40, 14, 47, 29, -1);
    dirty_all();
    for (int k = 0; k < 600; k++) sim(1.0f / 60);                    // ten seconds in, so it's alive
}

// =================================================================================================
// view helpers
static bool hot(int x, int y, int w, int h) { return point_in_box(mouse_x(), mouse_y(), x, y, w, h); }
static bool clicked(int x, int y, int w, int h) {
    if (consumed || !hot(x, y, w, h) || !mouse_pressed(MOUSE_LEFT)) return false;
    consumed = true; return true;
}
static bool on_map(void) { return mouse_x() < VIEWW && mouse_y() >= TOPH && mouse_y() < BOTY; }
static int  fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int  wcx(void) { return fdiv(mouse_x() - camx, ts); }
static int  wcy(void) { return fdiv(mouse_y() - camy, ts); }
static void clamp_cam(void) {
    camx = mid(VIEWW - NK_W * ts, camx, 0);
    camy = mid(BOTY - NK_H * ts, camy, TOPH);
}
static void center_on(float x, float y) { camx = VIEWW / 2 - (int)(x * ts); camy = (TOPH + BOTY) / 2 - (int)(y * ts); clamp_cam(); }
static void set_zoom(int z) {
    zoom = z; ts = z ? 10 : 5;
    if (!z) { camx = 0; camy = TOPH; return; }
    if (selag >= 0) center_on(ag[selag].x, ag[selag].y);
    else if (selcrew >= 0) center_on(camp[crew[selcrew].home].x, camp[crew[selcrew].home].y);
    else center_on(NK_W / 2, NK_H / 2);
}
static int person_at(int mx, int my) {
    int best = -1, bd = zoom ? 49 : 16;
    for (int a = 0; a < NA; a++) {
        int sx = camx + (int)(ag[a].x * ts), sy = camy + (int)(ag[a].y * ts) - (zoom ? 3 : 0);
        int dd = (sx - mx) * (sx - mx) + (sy - my) * (sy - my);
        if (selcrew >= 0 && ag[a].grp != selcrew) dd += 6;          // prefer the crew you're looking at
        if (dd < bd) { bd = dd; best = a; }
    }
    return best;
}
static void select_crew(int g) { selcrew = g; selag = -1; polopen = false; }
static void select_person(int a) { selag = a; selcrew = a >= 0 ? ag[a].grp : selcrew; polopen = false; if (zoom && a >= 0) center_on(ag[a].x, ag[a].y); }

// =================================================================================================
void update(void) {
    tip = NULL; consumed = false;
    int mx = mouse_x(), my = mouse_y();
    if (mx != lmx || my != lmy) { if (lmx >= 0) moved = true; lmx = mx; lmy = my; }
    if (keyp(KEY_SPACE)) frozen = !frozen;
    if (keyp('1')) tool = tool == 0 ? -1 : 0;
    if (keyp('2')) tool = tool == 1 ? -1 : 1;
    if (keyp('3')) tool = tool == 2 ? -1 : 2;
    if (keyp('4')) tool = tool == 3 ? -1 : 3;
    if (keyp('P')) polopen = !polopen;
    if (keyp('Z')) set_zoom(!zoom);
    if (keyp('V')) colby = !colby;
    if (keyp(KEY_TAB)) select_crew((selcrew + 1) % NG);
    if (keyp(KEY_ESCAPE)) {
        if (tdrag) tdrag = false;
        else if (polopen) polopen = false;
        else if (tool >= 0) tool = -1;
        else if (selag >= 0) selag = -1;
        else selcrew = -1;
    }
    if (zoom) {
        int pan = 3;
        if (key(KEY_LEFT))  camx += pan;
        if (key(KEY_RIGHT)) camx -= pan;
        if (key(KEY_UP))    camy += pan;
        if (key(KEY_DOWN))  camy -= pan;
        static int rdx, rdy;
        if (mouse_pressed(MOUSE_RIGHT)) { rdx = mx; rdy = my; }
        if (mouse_down(MOUSE_RIGHT)) { camx += mx - rdx; camy += my - rdy; rdx = mx; rdy = my; }
        if (selag >= 0 && !mouse_down(MOUSE_RIGHT) && !key(KEY_LEFT) && !key(KEY_RIGHT) && !key(KEY_UP) && !key(KEY_DOWN))
            center_on(ag[selag].x, ag[selag].y);                      // the person view follows them
        clamp_cam();
    }

    if (!frozen) sim(dt());

    // the map: designate with a tool, otherwise pick people
    if (on_map() && mouse_pressed(MOUSE_LEFT)) {
        consumed = true;
        if (tool >= 0) { tdrag = true; tdx = wcx(); tdy = wcy(); }
        else { int a = person_at(mx, my); if (a >= 0) select_person(a); else { selag = -1; selcrew = -1; } }
    }
    if (tdrag && mouse_released(MOUSE_LEFT)) {
        tdrag = false;
        if (tool == 3) cancel_marks(tdx, tdy, wcx(), wcy());
        else make_task(tool, tdx, tdy, wcx(), wcy(), selcrew);
    }
    if (on_map() && !tdrag && tool < 0) {
        int a = person_at(mx, my);
        if (a >= 0) TIP("%s (%s): %s", ag[a].name, crewname(ag[a].grp), doing(a));
    }

#ifdef DE_TRACE
    watch("need", "%d", cnt[W_NEED]); watch("order", "%d", cnt[W_ORDER]); watch("claim", "%d", cnt[W_CLAIM]);
    watch("want", "%d", cnt[W_WANT]); watch("idle", "%d", cnt[W_IDLE]);
    watch("selcrew", "%d", selcrew); watch("selag", "%d", selag); watch("mood5", "%.2f", crew[5].mood);
#endif
}

// =================================================================================================
// drawing
static void whybar(int x, int y, int w, int h, const int *c, int total) {
    rectfill(x, y, w, h, CLR_BROWNISH_BLACK);
    int acc = 0, px = x;
    for (int k = 0; k < W_COUNT; k++) {
        acc += c[k];
        int nx = x + (acc * w + total / 2) / total;
        if (nx > px) rectfill(px, y, nx - px, h, WCOL[k]);
        px = nx;
    }
}
static void flag(int x, int y, int col) {
    rectfill(x, y, 1, 7, CLR_LIGHT_GREY);
    rectfill(x + 1, y, 4, 3, col);
}
static void chip(int x, int y, int col) { rectfill(x, y, 4, 4, col); }

static void draw_person(int a) {
    Ag *p = &ag[a];
    int sx = camx + (int)(p->x * ts), sy = camy + (int)(p->y * ts);
    int col = colby ? crew[p->grp].col : WCOL[p->why];
    bool dim = selcrew >= 0 && p->grp != selcrew;
    if (!zoom) {
        if (dim) pset(sx, sy, col);
        else rectfill(sx - 1, sy - 1, selcrew >= 0 ? 3 : 2, selcrew >= 0 ? 3 : 2, col);
    } else {
        int bob = p->moving ? ((int)(now() * 8) + a) & 1 : 0;
        if (dim) { rectfill(sx - 1, sy - 2, 3, 3, col); return; }
        rectfill(sx - 2, sy - 2 - bob, 5, 4, crew[p->grp].col);
        rectfill(sx - 1, sy - 5 - bob, 3, 3, CLR_LIGHT_PEACH);
        rectfill(sx - 1, sy - 7 - bob, 3, 1, WCOL[p->why]);          // what drives them, as a little cap
        if (a % PER == 0) flag(sx + 3, sy - 9 - bob, crew[p->grp].col);
        if (p->act && p->why == W_NEED && p->need_i == 2) print("z", sx + 3, sy - 10, CLR_WHITE);
    }
    if (a == selag) circ(sx, sy - (zoom ? 2 : 0), zoom ? 6 : 3, CLR_WHITE);
}

static void draw_map(void) {
    clip(0, TOPH, VIEWW, BOTY - TOPH);
    nk_draw_level(0, camx, camy, ts);
    // camps: the two crew flags at each hearth
    for (int g = 0; g < NG; g++) {
        const Camp *c = &camp[crew[g].home];
        int sx = camx + c->x * ts + (g & 1 ? ts : -ts / 2), sy = camy + c->y * ts - 8;
        flag(sx, sy, crew[g].col);
    }
    // marks
    for (int y = 0; y < NK_H; y++) for (int x = 0; x < NK_W; x++) if (mark[y][x]) {
        Task *t = &task[mark[y][x] - 1];
        int col = t->owner < 0 ? CLR_LIGHT_GREY : WCOL[t->src];
        int sx = camx + x * ts, sy = camy + y * ts;
        if (zoom) rect(sx + 1, sy + 1, ts - 2, ts - 2, col);
        else { pset(sx, sy, col); pset(sx + ts - 1, sy, col); pset(sx, sy + ts - 1, col); pset(sx + ts - 1, sy + ts - 1, col); }
        if (claimby[y][x]) pset(sx + ts / 2, sy + ts / 2, CLR_WHITE);           // being worked right now
    }
    // the selected crew's tasks, outlined in why-colour
    if (selcrew >= 0) {
        Crew *c = &crew[selcrew];
        for (int k = 0; k < c->n; k++) if (c->plan[k].src != W_WANT) {
            Task *t = &task[c->plan[k].tid];
            fillp(FILL_CHECKER, -1);
            rect(camx + t->x0 * ts - 1, camy + t->y0 * ts - 1, (t->x1 - t->x0 + 1) * ts + 2, (t->y1 - t->y0 + 1) * ts + 2, WCOL[c->plan[k].src]);
            fillp_reset();
        }
    }
    // the selected person's route: walk their field downhill
    if (selag >= 0 && ag[selag].f >= 0 && !ag[selag].act) {
        Ag *p = &ag[selag];
        int x = (int)p->x, y = (int)p->y;
        for (int s = 0; s < 120 && fat(p->f, x, y) != 0; s++) {
            static const int D[4][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
            int bx = -1, by = -1, best = fat(p->f, x, y);
            for (int k = 0; k < 4; k++) {
                int nx = x + D[k][0], ny = y + D[k][1];
                if (nk_walkable(nx, ny) && fat(p->f, nx, ny) < best) { best = fat(p->f, nx, ny); bx = nx; by = ny; }
            }
            if (bx < 0) break;
            x = bx; y = by;
            if (s & 1) pset(camx + x * ts + ts / 2, camy + y * ts + ts / 2, WCOL[p->why]);
        }
        circ(camx + x * ts + ts / 2, camy + y * ts + ts / 2, 2, WCOL[p->why]);
    }
    for (int a = 0; a < NA; a++) if (selcrew < 0 || ag[a].grp != selcrew) draw_person(a);
    for (int a = 0; a < NA; a++) if (selcrew >= 0 && ag[a].grp == selcrew) draw_person(a);
    if (tdrag) {
        int x0 = min(tdx, wcx()), y0 = min(tdy, wcy());
        rect(camx + x0 * ts, camy + y0 * ts, (abs(wcx() - tdx) + 1) * ts, (abs(wcy() - tdy) + 1) * ts, tool == 3 ? CLR_RED : selcrew >= 0 ? CLR_BLUE : CLR_YELLOW);
    }
    clip(0, 0, 0, 0);
    if (frozen) { font(FONT_SMALL); print_outline("PAUSED", VIEWW / 2 - 12, TOPH + 3, CLR_ORANGE, CLR_BROWNISH_BLACK); font(FONT_NORMAL); }
}

// ---- top: who (crew banners) ------------------------------------------------------------------
static void draw_top(void) {
    rectfill(0, 0, SCREEN_W, TOPH, CLR_DARKER_BLUE);
    line(0, TOPH - 1, SCREEN_W, TOPH - 1, CLR_BROWNISH_BLACK);
    for (int g = 0; g < NG; g++) {
        Crew *c = &crew[g];
        int x = 2 + g * 26, y = 1;
        bool sel = g == selcrew, h = hot(x, y, 25, 24);
        rectfill(x, y, 25, 23, sel ? CLR_DARK_BLUE : h ? CLR_DARKER_PURPLE : CLR_BROWNISH_BLACK);
        if (sel) rect(x, y, 25, 23, CLR_WHITE);
        flag(x + 2, y + 2, c->col);
        font(FONT_SMALL);
        char nm[5]; snprintf(nm, sizeof nm, "%s", crewname(g));
        font(FONT_TINY);
        print(nm, x + 8, y + 3, sel ? CLR_WHITE : CLR_LIGHT_GREY);
        whybar(x + 2, y + 10, 21, 4, ccnt[g], PER);
        int front = c->n ? c->plan[0].src : W_IDLE;
        const char *w = front == W_WANT ? "rest" : front == W_IDLE ? "idle" : JNAME[task[c->plan[0].tid].job];
        font(FONT_TINY);
        print(w, x + 2, y + 16, front == W_IDLE ? CLR_DARK_GREY : WCOL[front]);
        bool starving = false;
        for (int k = 0; k < PER; k++) if (worst_need(g * PER + k) < 0.08f) starving = true;
        if (starving) rectfill(x + 21, y + 17, 2, 4, CLR_RED);
        if (h) TIP("%s's crew: %s%s, mood %d%%", crewname(g), w, front == W_ORDER ? " (you asked)" : front == W_CLAIM ? " (claimed)" : front == W_WANT ? " (they want)" : "", (int)(c->mood * 100));
        if (clicked(x, y, 25, 24)) select_crew(sel ? -1 : g);
    }
    font(FONT_NORMAL);
}

// ---- bottom: what you can do ---------------------------------------------------------------------
static bool textbtn(int x, int y, int w, const char *label, bool on, const char *tipmsg) {
    bool h = hot(x, y, w, 9);
    rectfill(x, y, w, 9, on ? CLR_DARK_PURPLE : h ? CLR_DARK_BLUE : CLR_DARKER_BLUE);
    font(FONT_TINY);
    print(label, x + (w - text_width(label)) / 2, y + 2, on ? CLR_WHITE : CLR_LIGHT_GREY);
    if (h && tipmsg) TIP("%s", tipmsg);
    return clicked(x, y, w, 9);
}
static void draw_bottom(void) {
    rectfill(0, BOTY, SCREEN_W, SCREEN_H - BOTY, CLR_BROWNISH_BLACK);
    line(0, BOTY, SCREEN_W, BOTY, CLR_INDIGO);
    for (int t = 0; t < 4; t++) {
        int x = 2 + t * 19, y = BOTY + 4;
        bool h = hot(x, y, 18, 18);
        rectfill(x, y, 18, 18, tool == t ? CLR_DARK_BLUE : h ? CLR_DARKER_PURPLE : CLR_DARKER_BLUE);
        rect(x, y, 18, 18, tool == t ? CLR_BLUE : CLR_DARKER_GREY);
        spr(T_ICON[t], x + 1, y + 1);
        if (h) TIP("%s (%d)", T_NAME[t], t + 1);
        if (clicked(x, y, 18, 18)) tool = tool == t ? -1 : t;
    }
    font(FONT_SMALL);
    int x = 80;
    if (tool < 0) {
        print("pick a tool, drag on map", x, BOTY + 5, CLR_LIGHT_GREY);
        print(selcrew >= 0 ? str("orders go to %s's crew", crewname(selcrew)) : "no crew: work is open", x, BOTY + 14, CLR_DARK_GREY);
    } else if (tool == 3) {
        print("drag: take marks back", x, BOTY + 5, CLR_LIGHT_GREY);
        print("work in hand gets done", x, BOTY + 14, CLR_DARK_GREY);
    } else if (selcrew >= 0) {
        print(str("order: %s, %s's crew", JNAME[tool], crewname(selcrew)), x, BOTY + 5, CLR_BLUE);
        print("the leader splits it up", x, BOTY + 14, CLR_DARK_GREY);
    } else {
        print(str("%s: open work", JNAME[tool]), x, BOTY + 5, CLR_YELLOW);
        print("an idle crew claims it", x, BOTY + 14, CLR_DARK_GREY);
    }
    if (textbtn(212, BOTY + 3, 34, "rules P", polopen, "rules: how all 240 decide")) polopen = !polopen;
    if (textbtn(248, BOTY + 3, 34, zoom ? "far Z" : "near Z", zoom, "zoom: whole camp / close up")) set_zoom(!zoom);
    if (textbtn(284, BOTY + 3, 34, "pause", frozen, "Space")) frozen = !frozen;
    if (textbtn(212, BOTY + 13, 52, colby ? "dots: crew" : "dots: why", false, "V: colour people by why, or by crew")) colby = !colby;
    font(FONT_NORMAL);
}

// ---- the panel: the one floating thing (rules, or tribe > crew > person) ------------------------
static int seg(int x, int y, int n, const char **labels, int cur, int w) {
    int r = -1;
    for (int k = 0; k < n; k++) if (textbtn(x + k * (w + 1), y, w, labels[k], k == cur, NULL)) r = k;
    return r;
}
static void panel_rules(int x, int y) {
    font(FONT_SMALL);
    print("RULES", x, y, CLR_WHITE);
    font(FONT_TINY);
    print("not orders: how", x, y + 9, CLR_DARK_GREY);
    print("everyone decides", x, y + 15, CLR_DARK_GREY);
    static const char *EAT[3] = {"15%", "30%", "50%"}, *PACE[3] = {"easy", "norm", "hard"}, *CLM[2] = {"no", "yes"};
    print("eat & drink below", x, y + 26, CLR_LIGHT_GREY);
    int r = seg(x, y + 33, 3, EAT, pol_eat, 24); if (r >= 0) pol_eat = r;
    if (hot(x, y + 33, 76, 9)) TIP("low = more work done, more people starving");
    print("pace", x, y + 48, CLR_LIGHT_GREY);
    r = seg(x, y + 55, 3, PACE, pol_pace, 24); if (r >= 0) pol_pace = r;
    if (hot(x, y + 55, 76, 9)) TIP("hard = faster work, crews tire of your orders");
    print("take open work", x, y + 70, CLR_LIGHT_GREY);
    r = seg(x, y + 77, 2, CLM, pol_claim, 37); if (r >= 0) pol_claim = r;
    if (hot(x, y + 77, 76, 9)) TIP("no = only your orders get done");
    print("mood", x, y + 96, CLR_LIGHT_GREY);
    int sum = 0; for (int g = 0; g < NG; g++) sum += (int)(crew[g].mood * 100);
    print(str("avg %d%%", sum / NG), x + 30, y + 96, CLR_WHITE);
    for (int g = 0; g < NG; g++) {
        int bx = x + g * 6, h = (int)(crew[g].mood * 20);
        rectfill(bx, y + 104, 5, 20, CLR_BROWNISH_BLACK);
        rectfill(bx, y + 124 - h, 5, h, crew[g].mood < 0.25f ? CLR_PINK : crew[g].col);
    }
    font(FONT_NORMAL);
}
static void legend_row(int x, int y, int w, int n) {
    chip(x, y + 1, WCOL[w]);
    print(WNAME[w], x + 6, y, CLR_LIGHT_GREY);
    { const char *s = str("%d", n); print(s, x + 76 - text_width(s), y, CLR_WHITE); }
}
static void panel_tribe(int x, int y) {
    font(FONT_SMALL);
    print("TRIBE", x, y, CLR_WHITE);
    print(str("%d", NA), x + 76 - 12, y, CLR_LIGHT_GREY);
    whybar(x, y + 9, 76, 5, cnt, NA);
    for (int w = 0; w < W_COUNT; w++) legend_row(x, y + 18 + w * 8, w, cnt[w]);
    int yy = y + 62;
    print("NEEDS YOU", x, yy, CLR_ORANGE);
    yy += 10;
    font(FONT_TINY);
    int starving = 0, want = 0, idle = 0, open = 0;
    for (int a = 0; a < NA; a++) if (worst_need(a) < 0.08f) starving++;
    for (int g = 0; g < NG; g++) { int f = crew[g].n ? crew[g].plan[0].src : W_IDLE; want += f == W_WANT; idle += f == W_IDLE; }
    for (int t = 0; t < MAXT; t++) if (task[t].live && task[t].owner < 0) open += task[t].left;
    bool any = false;
    if (starving) {
        any = true;
        print(str("%d starving", starving), x, yy, CLR_RED);
        if (hot(x, yy - 1, 76, 8)) TIP("click: show the next one");
        if (clicked(x, yy - 1, 76, 8)) for (int k = 1; k <= NA; k++) { int a = (cyc_starve + k) % NA; if (worst_need(a) < 0.08f) { cyc_starve = a; select_person(a); break; } }
        yy += 8;
    }
    if (want) {
        any = true;
        print(str("%d crew%s want%s rest", want, want > 1 ? "s" : "", want > 1 ? "" : "s"), x, yy, CLR_PINK);
        if (hot(x, yy - 1, 76, 8)) TIP("they push back on your orders until mood recovers");
        if (clicked(x, yy - 1, 76, 8)) for (int k = 1; k <= NG; k++) { int g = (cyc_want + k) % NG; if (crew[g].n && crew[g].plan[0].src == W_WANT) { cyc_want = g; select_crew(g); break; } }
        yy += 8;
    }
    if (idle) {
        any = true;
        print(str("%d crew%s idle", idle, idle > 1 ? "s" : ""), x, yy, CLR_LIGHT_GREY);
        if (hot(x, yy - 1, 76, 8)) TIP("click: show one; then drag a tool to give it work");
        if (clicked(x, yy - 1, 76, 8)) for (int k = 1; k <= NG; k++) { int g = (cyc_idle + k) % NG; if (!crew[g].n) { cyc_idle = g; select_crew(g); break; } }
        yy += 8;
    }
    if (open) { any = true; print(str("%d open marks", open), x, yy, CLR_YELLOW); yy += 8; }
    if (!any) print("all quiet", x, yy, CLR_GREEN);
    font(FONT_TINY);
    print("pick a banner or dot", x, BOTY - 8, CLR_DARK_GREY);
    font(FONT_NORMAL);
}
static void panel_crew(int x, int y, int g) {
    Crew *c = &crew[g];
    font(FONT_SMALL);
    flag(x, y, c->col);
    print(str("%s's crew", crewname(g)), x + 7, y, CLR_WHITE);
    whybar(x, y + 9, 76, 4, ccnt[g], PER);
    font(FONT_TINY);
    print("mood", x, y + 17, CLR_LIGHT_GREY);
    rectfill(x + 20, y + 17, 56, 4, CLR_BROWNISH_BLACK);
    rectfill(x + 20, y + 17, (int)(56 * c->mood), 4, c->mood > 0.5f ? CLR_MEDIUM_GREEN : c->mood > 0.2f ? CLR_ORANGE : CLR_PINK);
    if (hot(x, y + 15, 76, 8)) TIP("drops while working your orders (faster at hard pace)");
    font(FONT_SMALL);
    print("PLAN", x, y + 26, CLR_ORANGE);
    int yy = y + 35;
    if (!c->n) { font(FONT_TINY); print(pol_claim ? "idle at camp" : "idle (open work off)", x, yy, CLR_DARK_GREY); yy += 8; font(FONT_SMALL); }
    for (int k = 0; k < c->n; k++) {
        CStep *s = &c->plan[k];
        chip(x, yy + 1, WCOL[s->src]);
        if (s->src == W_WANT) print("we want rest", x + 6, yy, CLR_PINK);
        else {
            Task *t = &task[s->tid];
            print(JNAME[t->job], x + 6, yy, k == 0 ? CLR_WHITE : CLR_LIGHT_GREY);
            font(FONT_TINY); print(s->src == W_ORDER ? "you" : "claim", x + 28, yy + 1, WCOL[s->src]); font(FONT_SMALL);
            { const char *s = str("%d", t->left); print(s, x + 76 - text_width(s), yy, CLR_LIGHT_GREY); }
            if (hot(x, yy - 1, 76, 8)) TIP("%d %s marks left, %s", t->left, JNAME[t->job], s->src == W_ORDER ? "you asked" : "the crew claimed it");
            if (s->src == W_ORDER && k > 0 && c->plan[0].src == W_WANT && hot(x, yy - 1, 76, 8)) TIP("paused: the crew wants rest first");
        }
        yy += 8;
    }
    yy = max(yy + 2, y + 70);
    print("MEMBERS", x, yy, CLR_ORANGE);
    yy += 9;
    for (int k = 0; k < PER; k++) {
        int a = g * PER + k, cx = x + (k % 5) * 15, cy = yy + (k / 5) * 11;
        rectfill(cx, cy, 14, 10, WCOL[ag[a].why]);
        if (worst_need(a) < 0.08f) rect(cx, cy, 14, 10, CLR_RED);
        if (k == 0) flag(cx + 9, cy + 1, c->col);
        if (a == selag) rect(cx - 1, cy - 1, 16, 12, CLR_WHITE);
        if (hot(cx, cy, 14, 10)) TIP("%s%s: %s", ag[a].name, k == 0 ? " (leads)" : "", doing(a));
        if (clicked(cx, cy, 14, 10)) select_person(a);
    }
    font(FONT_NORMAL);
}
static void needrow(int x, int y, int n, float v) {
    font(FONT_TINY);
    print(NEED_NM[n], x, y, CLR_LIGHT_GREY);
    rectfill(x + 24, y, 52, 4, CLR_BROWNISH_BLACK);
    rectfill(x + 24, y, (int)(52 * v), 4, v > 0.5f ? CLR_MEDIUM_GREEN : v > EAT_AT[pol_eat] ? CLR_ORANGE : CLR_RED);
    rectfill(x + 24 + (int)(52 * EAT_AT[pol_eat]), y - 1, 1, 6, CLR_WHITE);   // the rule's line
}
static void panel_person(int x, int y, int a) {
    Ag *p = &ag[a]; Crew *c = &crew[p->grp];
    font(FONT_SMALL);
    bool h = hot(x, y - 1, 76, 8);
    print(str("< %s's crew", crewname(p->grp)), x, y, h ? CLR_WHITE : CLR_INDIGO);
    if (clicked(x, y - 1, 76, 8)) selag = -1;
    print(p->name, x, y + 11, CLR_WHITE);
    if (a % PER == 0) { font(FONT_TINY); print("leads", x + 40, y + 12, c->col); font(FONT_SMALL); }
    for (int n = 0; n < NNEED; n++) needrow(x, y + 21 + n * 7, n, p->need[n]);
    if (hot(x, y + 19, 76, 21)) TIP("the white line is the eat & drink rule");
    font(FONT_SMALL);
    print("NOW", x, y + 45, CLR_ORANGE);
    print(doing(a), x, y + 54, CLR_WHITE);
    print("WHY", x, y + 66, CLR_ORANGE);
    font(FONT_TINY);
    int yy = y + 76;
    chip(x, yy, WCOL[p->why]);
    if (p->why == W_NEED) print(str("own need: %s", NEED_NM[p->need_i]), x + 6, yy, CLR_LIGHT_GREY);
    else if (p->why == W_ORDER || p->why == W_CLAIM) {          // the chain, back to you
        print(str("job: %s", JNAME[task[p->tid].job]), x + 6, yy, CLR_LIGHT_GREY);
        yy += 7; print(str("for %s's crew", crewname(p->grp)), x + 6, yy, CLR_LIGHT_GREY);
        yy += 7; chip(x, yy, WCOL[p->why]);
        print(p->why == W_ORDER ? "because you asked" : "the crew claimed it", x + 6, yy, WCOL[p->why]);
    } else if (p->why == W_WANT) {
        print("the crew wants rest", x + 6, yy, CLR_LIGHT_GREY);
        yy += 7; print(str("crew mood %d%%", (int)(c->mood * 100)), x + 6, yy, CLR_PINK);
    } else print("nothing to do", x + 6, yy, CLR_LIGHT_GREY);
    yy += 12;
    if (p->why == W_NEED && c->n) {                                  // what they go back to after
        font(FONT_SMALL); print("THEN", x, yy, CLR_ORANGE); font(FONT_TINY);
        yy += 9; chip(x, yy, WCOL[c->plan[0].src]);
        print(c->plan[0].src == W_WANT ? "rest with the crew" : str("%s for the crew", JNAME[task[c->plan[0].tid].job]), x + 6, yy, CLR_LIGHT_GREY);
    }
    font(FONT_TINY);
    print(zoom ? "the camera follows them" : "Z: zoom in, follow", x, BOTY - 8, CLR_DARK_GREY);
    font(FONT_NORMAL);
}
static void draw_panel(void) {
    rectfill(PANX - 1, TOPH, SCREEN_W - PANX + 1, BOTY - TOPH, CLR_DARKER_BLUE);
    line(PANX - 1, TOPH, PANX - 1, BOTY - 1, CLR_BROWNISH_BLACK);
    int x = PANX + 1, y = TOPH + 3;
    if (polopen) panel_rules(x, y);
    else if (selag >= 0) panel_person(x, y, selag);
    else if (selcrew >= 0) panel_crew(x, y, selcrew);
    else panel_tribe(x, y);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BROWNISH_BLACK);
    draw_map();
    draw_top();
    draw_bottom();
    draw_panel();
    if (tip && moved) {
        font(FONT_SMALL);
        int mx = mouse_x(), my = mouse_y(), w = text_width(tip) + 4, x = mid(0, mx + 8, SCREEN_W - w), y = my > 30 ? my - 10 : my + 12;
        rectfill(x, y, w, 8, CLR_BROWNISH_BLACK);
        print(tip, x + 2, y + 1, CLR_LIGHT_YELLOW);
        font(FONT_NORMAL);
    }
    cursor_draw(tool >= 0 && on_map() ? CUR_CROSS : CUR_ARROW);
}
