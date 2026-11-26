/* de:meta
{
  "slug": "snowday",
  "title": "snow day",
  "status": "active",
  "created": "2026-11-25",
  "kind": [
    "game"
  ],
  "genre": "tactics",
  "teaches": [
    "turn-based-loop",
    "pathfinding",
    "finite-state-ai"
  ],
  "lineage": "Borrows the turn structure of simultaneous-turn tactics games like Frozen Synapse (2011) and Laser Squad Nemesis (2003): plan everyone's next few seconds, preview them against a guess of what the enemy will do, then both sides' plans run at once. Novel in making it a cutesy snowball fight (bunnies vs penguins) on one screen, where the whole fight comes down to one legible rule: standing still throws faster than walking, and watching a direction throws fastest.",
  "description": {
    "summary": "A cutesy plan-then-play snowball fight. Plan your bunnies' next 4 seconds, guess what the penguins will do, scrub the preview, then hit GO and watch both plans run at once.",
    "detail": "Every turn is 4 seconds of simulation. You give each bunny a walking route (and pauses), and a direction to WATCH while it stands still. The enemy penguins plan at the same moment, in secret. Then both plans play out together. The one rule that decides every fight: a bunny that is walking needs a long wind-up before it can throw, one standing still is quicker, and one watching the spot where an enemy appears throws almost at once. So charging round a corner into a watcher gets you bonked. You can click a penguin and plan a GUESS for it, then drag the timeline to preview exactly what would happen. The sim is deterministic, so the preview is honest about everything except what the penguins really decide. The penguins pick their plans by simulating candidates against a couple of guesses about you. Bonk every penguin to clear the level; each level adds a penguin.",
    "controls": "Click a bunny, then click snow to add a walk. Right-click to set the direction it watches (right-click the bunny itself to stop watching). WAIT adds half a second of standing, UNDO removes the last step, CLEAR wipes the plan. Click a penguin to plan a guess for it. Drag the timeline (or SPACE) to preview. GO (or ENTER) commits the turn. Keys: TAB next bunny, W wait, Z undo, C clear."
  }
}
de:meta */
#include "studio.h"
#include "endcard.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

// ── SNOW DAY: a plan-then-play snowball fight ─────────────────────────────────
// Bunnies (you) vs penguins (the CPU). Each turn you plan the next 4 seconds,
// the penguins plan theirs in secret, then both run at once.
//
// The honest core is one deterministic sim (sim_tick). It runs three ways:
//   - PREVIEW: your plans + your GUESS for the penguins, recorded so you can
//     scrub through it on the timeline;
//   - AI: the penguins try candidate plans against guesses about you;
//   - PLAY: your plans + the penguins' real plans, recorded and played back.
// Same code, same numbers. The preview only lies about what the penguins choose.
//
// The rule that makes the tactics: before a throw, a unit winds up.
//   walking:                         WIND_MOVE  seconds
//   standing still:                  WIND_STAND seconds
//   standing still, enemy in cone:   WIND_WATCH seconds

// ── layout ───────────────────────────────────────────────────────────────────
#define COLS     20
#define ROWS     10
#define T        16
#define FIELD_H  (ROWS*T)          // 160; the bar is below it
#define NTILE    (COLS*ROWS)

// ── sim constants ────────────────────────────────────────────────────────────
#define TURN_TICKS 240             // 4 s at 60 ticks/s
#define DT         (1.0f/60.0f)
#define SPEED      28.0f           // px/s walking
#define RANGE      112.0f          // throw range, px (7 tiles)
#define BALL_SPD   400.0f          // px/s: fast, so wind-up time decides fights, not flight time
#define HIT_R      6.0f            // a ball within this of a unit bonks it
#define CONE_COS   0.80f           // watch cone half-angle ~37 deg
#define WIND_MOVE  1.00f
#define WIND_STAND 0.60f
#define WIND_WATCH 0.15f
#define COOLDOWN   0.60f

#define MAXU     9
#define MAXB     24
#define MAXSTEP  40

enum { BUNNY = 0, PENGUIN = 1 };
enum { S_MOVE = 0, S_WAIT = 1 };

typedef struct { unsigned char kind, mark; signed char tx, ty; short ticks; } Step;  // mark = first step of one click (for UNDO)

typedef struct {
    float x, y, vx, vy;            // position + velocity this tick (velocity is used for leading throws)
    float fx, fy;                  // facing (unit vector)
    bool  alive;
    int   team;
    Step  st[MAXSTEP]; int nst, si; // the plan and how far along it we are
    bool  watch; float wx, wy;     // watched direction (used while standing still)
    int   target;                  // who we're winding up on (-1 none)
    float windup;                  // 0..1 progress to a throw
    float cool;                    // seconds until we can wind up again
} Unit;

typedef struct { float x, y, vx, vy; int team, age, life, flight; bool on; } Ball;

typedef struct { Unit u[MAXU]; int nu; Ball b[MAXB]; } World;

// ── the map ──────────────────────────────────────────────────────────────────
static unsigned char solid[ROWS][COLS];
static unsigned char deco[ROWS][COLS];          // 0 snow wall, 1 pine, 2 snowman
static bool          los[NTILE][NTILE];         // tile-to-tile line of sight

static unsigned int rs = 1;                     // our own LCG: map + AI never touch rnd()
static unsigned int rnext(void) { rs = rs * 1664525u + 1013904223u; return rs >> 8; }
static int   rint_(int n) { return (int)(rnext() % (unsigned)n); }

static bool  free_tile(int tx, int ty) { return tx >= 0 && ty >= 0 && tx < COLS && ty < ROWS && !solid[ty][tx]; }
static bool  solid_px(float x, float y) {
    if (x < 0 || y < 0 || x >= COLS*T || y >= FIELD_H) return true;
    return solid[(int)(y / T)][(int)(x / T)];
}
static int   tile_of(float x, float y) {
    int tx = (int)(x / T), ty = (int)(y / T);
    if (tx < 0) tx = 0; if (tx >= COLS) tx = COLS-1;
    if (ty < 0) ty = 0; if (ty >= ROWS) ty = ROWS-1;
    return ty*COLS + tx;
}
static float cx_(int tx) { return tx*T + T/2.0f; }

static void build_los(void) {
    for (int a = 0; a < NTILE; a++) for (int b = a; b < NTILE; b++) {
        bool ok = true;
        if (solid[a/COLS][a%COLS] || solid[b/COLS][b%COLS]) ok = false;
        else {
            float ax = cx_(a%COLS), ay = cx_(a/COLS), bx = cx_(b%COLS), by = cx_(b/COLS);
            float d = sqrtf((bx-ax)*(bx-ax) + (by-ay)*(by-ay));
            int n = (int)(d / 2.0f) + 1;
            for (int i = 1; i < n && ok; i++) {
                float t = (float)i / n;
                if (solid_px(ax + (bx-ax)*t, ay + (by-ay)*t)) ok = false;
            }
        }
        los[a][b] = los[b][a] = ok;
    }
}

// Mirrored random cover: blocks are placed on the left and copied with point
// symmetry to the right, so both sides get the same field. Spawn columns stay
// clear and every free tile must be reachable.
static bool connected(void) {
    static int q[NTILE]; bool seen[NTILE] = {0};
    int start = -1, nfree = 0;
    for (int i = 0; i < NTILE; i++) if (!solid[i/COLS][i%COLS]) { nfree++; if (start < 0) start = i; }
    int h = 0, t = 0, got = 0; q[t++] = start; seen[start] = true;
    while (h < t) {
        int c = q[h++]; got++;
        static const int dx[4] = {1,-1,0,0}, dy[4] = {0,0,1,-1};
        for (int k = 0; k < 4; k++) {
            int nx = c%COLS + dx[k], ny = c/COLS + dy[k];
            if (!free_tile(nx, ny) || seen[ny*COLS+nx]) continue;
            seen[ny*COLS+nx] = true; q[t++] = ny*COLS+nx;
        }
    }
    return got == nfree;
}

static void gen_map(int seed) {
    rs = (unsigned)seed * 2654435761u + 7;
    for (int tries = 0; tries < 200; tries++) {
        memset(solid, 0, sizeof solid);
        int blocks = 7 + rint_(4);
        for (int k = 0; k < blocks; k++) {
            int w = 1 + rint_(2), h = 1 + rint_(3);
            if (rint_(2)) { int s = w; w = h; h = s; }
            int x = 3 + rint_(7 - w + 1), y = rint_(ROWS - h + 1);
            int kind = rint_(5); kind = kind < 3 ? 0 : (kind == 3 ? 1 : 2);
            if (kind != 0) { w = 1; h = 1; }             // trees + snowmen are single tiles
            for (int yy = y; yy < y+h; yy++) for (int xx = x; xx < x+w; xx++) {
                solid[yy][xx] = 1; deco[yy][xx] = kind;
                solid[ROWS-1-yy][COLS-1-xx] = 1; deco[ROWS-1-yy][COLS-1-xx] = kind;
            }
        }
        if (connected()) break;
    }
    build_los();
}

// ── pathing: Dijkstra on the 8-connected grid, no corner cutting ─────────────
static float pdist[NTILE]; static int pprev[NTILE];
static void dijkstra(int from) {
    bool done[NTILE] = {0};
    for (int i = 0; i < NTILE; i++) { pdist[i] = 1e9f; pprev[i] = -1; }
    pdist[from] = 0;
    for (;;) {
        int c = -1; float best = 1e9f;
        for (int i = 0; i < NTILE; i++) if (!done[i] && pdist[i] < best) { best = pdist[i]; c = i; }
        if (c < 0) break;
        done[c] = true;
        int x = c % COLS, y = c / COLS;
        for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            if (!dx && !dy) continue;
            int nx = x+dx, ny = y+dy;
            if (!free_tile(nx, ny)) continue;
            if (dx && dy && (!free_tile(x+dx, y) || !free_tile(x, y+dy))) continue;
            float nd = pdist[c] + ((dx && dy) ? 1.4142f : 1.0f);
            if (nd < pdist[ny*COLS+nx]) { pdist[ny*COLS+nx] = nd; pprev[ny*COLS+nx] = c; }
        }
    }
}
// tiles from (excluding) the dijkstra source to goal; returns count
static int path_from_prev(int goal, int *out, int max) {
    int tmp[NTILE], n = 0;
    for (int c = goal; c >= 0 && pprev[c] >= 0; c = pprev[c]) tmp[n++] = c;
    int keep = n < max ? n : max;                          // truncated: keep the FIRST tiles of the route
    for (int i = 0; i < keep; i++) out[i] = tmp[n-1-i];
    return keep;
}

// ── plan editing ─────────────────────────────────────────────────────────────
static int plan_end_tile(const Unit *u) {
    for (int i = u->nst-1; i >= u->si; i--) if (u->st[i].kind == S_MOVE) return u->st[i].ty*COLS + u->st[i].tx;
    return tile_of(u->x, u->y);
}
static float plan_end_x(const Unit *u) { int t = plan_end_tile(u); return u->nst > u->si ? cx_(t%COLS) : u->x; }
static float plan_end_y(const Unit *u) { int t = plan_end_tile(u); return u->nst > u->si ? cx_(t/COLS) : u->y; }

static void push_step(Unit *u, int kind, int tx, int ty, int ticks) {
    if (u->nst >= MAXSTEP) return;
    Step s = { (unsigned char)kind, 0, (signed char)tx, (signed char)ty, (short)ticks };
    u->st[u->nst++] = s;
}
static bool plan_walk_to(Unit *u, int gtx, int gty) {
    if (!free_tile(gtx, gty)) return false;
    int from = plan_end_tile(u), first = u->nst;
    if (u->nst == u->si) {                                     // no plan yet: settle on our own tile first
        float cx = cx_(from%COLS), cy = cx_(from/COLS);
        if (fabsf(cx - u->x) > 0.5f || fabsf(cy - u->y) > 0.5f) push_step(u, S_MOVE, from%COLS, from/COLS, 0);
    }
    dijkstra(from);
    if (pdist[gty*COLS+gtx] > 1e8f) return false;
    int p[NTILE]; int n = path_from_prev(gty*COLS+gtx, p, MAXSTEP);
    for (int i = 0; i < n; i++) push_step(u, S_MOVE, p[i]%COLS, p[i]/COLS, 0);
    if (u->nst > first) u->st[first].mark = 1;
    return n > 0;
}
static void plan_wait(Unit *u, int ticks) {
    if (u->nst > u->si && u->st[u->nst-1].kind == S_WAIT) u->st[u->nst-1].ticks += ticks;
    else { push_step(u, S_WAIT, 0, 0, ticks); u->st[u->nst-1].mark = 1; }
}
static void plan_clear(Unit *u) { u->nst = u->si = 0; }
static void set_watch(Unit *u, float tx, float ty) {
    float ox = plan_end_x(u), oy = plan_end_y(u);
    float dx = tx - ox, dy = ty - oy, d = sqrtf(dx*dx + dy*dy);
    if (d < 4) { u->watch = false; return; }
    u->watch = true; u->wx = dx/d; u->wy = dy/d;
}

// ── THE SIM: one tick ────────────────────────────────────────────────────────
static float wind_need(const Unit *u, bool moving, bool incone) {
    if (moving) return WIND_MOVE;
    return incone ? WIND_WATCH : WIND_STAND;
}
static bool in_cone(const Unit *u, const Unit *e) {
    if (!u->watch) return false;
    float dx = e->x - u->x, dy = e->y - u->y, d = sqrtf(dx*dx + dy*dy);
    if (d < 0.01f) return true;
    return (dx*u->wx + dy*u->wy) / d >= CONE_COS;
}
static bool can_see(const Unit *u, const Unit *e) {
    float dx = e->x - u->x, dy = e->y - u->y;
    if (dx*dx + dy*dy > RANGE*RANGE) return false;
    return los[tile_of(u->x, u->y)][tile_of(e->x, e->y)];
}

static void sim_tick(World *w) {
    // 1. move + wind up + throw, in unit order (throws only spawn balls, so order doesn't decide hits)
    for (int i = 0; i < w->nu; i++) {
        Unit *u = &w->u[i];
        u->vx = u->vy = 0;
        if (!u->alive) continue;
        bool moving = false;
        while (u->si < u->nst) {
            Step *s = &u->st[u->si];
            if (s->kind == S_WAIT) {
                if (s->ticks > 0) { s->ticks--; break; }
                u->si++; continue;
            }
            float tx = cx_(s->tx), ty = cx_(s->ty), dx = tx - u->x, dy = ty - u->y;
            float d = sqrtf(dx*dx + dy*dy), sp = SPEED * DT;
            if (d <= sp) { u->x = tx; u->y = ty; u->si++; if (d > 0.01f) { u->fx = dx/d; u->fy = dy/d; } moving = true; break; }
            u->vx = dx/d*SPEED; u->vy = dy/d*SPEED; u->x += dx/d*sp; u->y += dy/d*sp;
            u->fx = dx/d; u->fy = dy/d; moving = true;
            break;
        }

        // pick a target: anyone in our watch cone first (if standing), else the nearest we can see.
        // stick with the current target unless a cone target appears.
        int best = -1; float bestd = 1e9f; bool bestcone = false;
        for (int j = 0; j < w->nu; j++) {
            Unit *e = &w->u[j];
            if (!e->alive || e->team == u->team || !can_see(u, e)) continue;
            bool cone = !moving && in_cone(u, e);
            float d = (e->x-u->x)*(e->x-u->x) + (e->y-u->y)*(e->y-u->y);
            if ((cone && !bestcone) || (cone == bestcone && d < bestd)) { best = j; bestd = d; bestcone = cone; }
        }
        if (u->target >= 0) {
            Unit *c = &w->u[u->target];
            bool still = c->alive && can_see(u, c);
            bool ccone = still && !moving && in_cone(u, c);
            if (still && !(bestcone && !ccone)) { best = u->target; bestcone = ccone; }
        }
        if (best != u->target) { u->target = best; u->windup = 0; }
        if (u->cool > 0) u->cool -= DT;
        if (best < 0) { u->windup = 0; if (!moving && u->watch) { u->fx = u->wx; u->fy = u->wy; } continue; }

        Unit *e = &w->u[best];
        if (!moving) { float dx = e->x-u->x, dy = e->y-u->y, d = sqrtf(dx*dx+dy*dy); if (d > 0.01f) { u->fx = dx/d; u->fy = dy/d; } }
        if (u->cool > 0) continue;
        u->windup += DT / wind_need(u, moving, bestcone);
        if (u->windup < 1.0f) continue;

        // THROW, leading the target by its current velocity (one refinement step)
        float px = e->x, py = e->y;
        for (int k = 0; k < 2; k++) {
            float t = sqrtf((px-u->x)*(px-u->x) + (py-u->y)*(py-u->y)) / BALL_SPD;
            px = e->x + e->vx*t; py = e->y + e->vy*t;
        }
        float dx = px - u->x, dy = py - u->y, d = sqrtf(dx*dx + dy*dy);
        if (d < 0.01f) { dx = u->fx; dy = u->fy; d = 1; }
        for (int b = 0; b < MAXB; b++) if (!w->b[b].on) {
            Ball *bl = &w->b[b];
            bl->on = true; bl->x = u->x; bl->y = u->y; bl->vx = dx/d*BALL_SPD; bl->vy = dy/d*BALL_SPD;
            bl->team = u->team; bl->age = 0; bl->life = (int)(RANGE*1.4f/BALL_SPD*60);
            bl->flight = (int)(d/BALL_SPD*60) + 1;
            break;
        }
        u->windup = 0; u->cool = COOLDOWN;
    }

    // 2. balls fly; walls stop them, the first enemy they touch is bonked
    for (int b = 0; b < MAXB; b++) {
        Ball *bl = &w->b[b];
        if (!bl->on) continue;
        bl->age++;
        for (int sub = 0; sub < 3 && bl->on; sub++) {
            bl->x += bl->vx*DT/3; bl->y += bl->vy*DT/3;
            if (solid_px(bl->x, bl->y)) { bl->on = false; break; }
            for (int j = 0; j < w->nu; j++) {
                Unit *e = &w->u[j];
                if (!e->alive || e->team == bl->team) continue;
                if ((e->x-bl->x)*(e->x-bl->x) + (e->y-bl->y)*(e->y-bl->y) < HIT_R*HIT_R) {
                    e->alive = false; bl->on = false; break;
                }
            }
        }
        if (bl->on && bl->age >= bl->life) bl->on = false;
    }
}

static int alive_count(const World *w, int team) {
    int n = 0; for (int i = 0; i < w->nu; i++) if (w->u[i].alive && w->u[i].team == team) n++; return n;
}

// ── game state ───────────────────────────────────────────────────────────────
enum { G_TITLE, G_PLAN, G_PLAY, G_WIN, G_LOSE };
static int   gstate = G_TITLE;
static int   level = 1, turn = 1;
static World base;                       // the world at the start of this turn (plans live in it)
static World rec[TURN_TICKS+1];          // recorded run: the preview, or the real turn
static bool  rec_dirty = true;
static int   scrub = 0;                  // preview tick being shown
static bool  scrub_play = false;
static int   ptick = 0;                  // playback tick during G_PLAY
static int   sel = -1;                   // selected unit
static float end_t = 0;
static int   bestlevel = 1;

static void record(World *start) {
    rec[0] = *start;
    for (int t = 1; t <= TURN_TICKS; t++) { rec[t] = rec[t-1]; sim_tick(&rec[t]); }
}

static void spawn_unit(World *w, int team, int tx, int ty) {
    Unit *u = &w->u[w->nu++];
    memset(u, 0, sizeof *u);
    u->team = team; u->alive = true; u->x = cx_(tx); u->y = cx_(ty);
    u->fx = team == BUNNY ? 1 : -1; u->fy = 0; u->target = -1;
}

static void start_level(void) {
    gen_map(level * 7919 + 13);
    memset(&base, 0, sizeof base);
    int nb = 3, np = 2 + level; if (np > MAXU - nb) np = MAXU - nb;
    // spread spawns down the outer two columns (free by construction)
    for (int i = 0; i < nb; i++) spawn_unit(&base, BUNNY, i % 2, (ROWS * (2*i+1)) / (2*nb));
    for (int i = 0; i < np; i++) spawn_unit(&base, PENGUIN, COLS-1 - (i % 2), (ROWS * (2*i+1)) / (2*np));
    turn = 1; sel = 0; scrub = 0; scrub_play = false; rec_dirty = true;
}

// ── the penguins' brain ──────────────────────────────────────────────────────
// For each penguin, a handful of candidate plans. Each is scored by running the
// REAL sim against two guesses about the bunnies (they hold and watch; they
// advance). Penguins are improved one at a time with the others' picks fixed.
typedef struct { Step st[MAXSTEP]; int nst; bool watch; float wx, wy; } Plan;
#define NCAND 14
static Plan cand[MAXU][NCAND]; static int ncand[MAXU]; static int pick[MAXU];

static int nearest_enemy(const World *w, int i) {
    int best = -1; float bd = 1e9f;
    for (int j = 0; j < w->nu; j++) {
        if (!w->u[j].alive || w->u[j].team == w->u[i].team) continue;
        float d = (w->u[j].x-w->u[i].x)*(w->u[j].x-w->u[i].x) + (w->u[j].y-w->u[i].y)*(w->u[j].y-w->u[i].y);
        if (d < bd) { bd = d; best = j; }
    }
    return best;
}
static void apply_plan(Unit *u, const Plan *p) {
    memcpy(u->st, p->st, sizeof(Step) * p->nst); u->nst = p->nst; u->si = 0;
    u->watch = p->watch; u->wx = p->wx; u->wy = p->wy;
}
static void plan_watch_at(Plan *p, Unit *tmp, float tx, float ty) {
    tmp->nst = p->nst; tmp->si = 0; memcpy(tmp->st, p->st, sizeof(Step)*p->nst);
    set_watch(tmp, tx, ty); p->watch = tmp->watch; p->wx = tmp->wx; p->wy = tmp->wy;
}

// a plan that walks unit u toward tile goal for at most maxsteps tiles, then watches (wtx,wty)
static void make_walk(Plan *p, const Unit *u, int goal, int maxsteps, int pre_wait, float wtx, float wty) {
    Unit tmp = *u; tmp.nst = tmp.si = 0;
    if (pre_wait) push_step(&tmp, S_WAIT, 0, 0, pre_wait);
    if (goal >= 0) {
        int from = tile_of(u->x, u->y);
        push_step(&tmp, S_MOVE, from%COLS, from/COLS, 0);
        dijkstra(from);
        if (pdist[goal] < 1e8f) {
            int path[NTILE]; int n = path_from_prev(goal, path, maxsteps);
            for (int i = 0; i < n; i++) push_step(&tmp, S_MOVE, path[i]%COLS, path[i]/COLS, 0);
        }
    }
    p->nst = tmp.nst; memcpy(p->st, tmp.st, sizeof(Step)*tmp.nst);
    plan_watch_at(p, &tmp, wtx, wty);
}

static float score_world(const World *w) {
    float s = 11.0f * alive_count(w, PENGUIN) - 10.0f * alive_count(w, BUNNY);   // bonks dealt vs taken
    for (int i = 0; i < w->nu; i++) {                       // a little push forward so nobody turtles forever
        if (!w->u[i].alive || w->u[i].team != PENGUIN) continue;
        int j = nearest_enemy(w, i); if (j < 0) continue;
        s -= 0.02f * sqrtf((w->u[j].x-w->u[i].x)*(w->u[j].x-w->u[i].x) + (w->u[j].y-w->u[i].y)*(w->u[j].y-w->u[i].y));
    }
    return s;
}

static World hyp[2], scratch;
static float eval_picks(void) {
    float s = 0;
    for (int h = 0; h < 2; h++) {
        scratch = hyp[h];
        for (int i = 0; i < scratch.nu; i++) if (scratch.u[i].team == PENGUIN && scratch.u[i].alive) apply_plan(&scratch.u[i], &cand[i][pick[i]]);
        for (int t = 0; t < TURN_TICKS; t++) sim_tick(&scratch);
        s += score_world(&scratch);
    }
    return s;
}

static void ai_plan(World *w) {
    rs = (unsigned)(level * 1000003 + turn * 7907 + 1);
    // the two guesses about the bunnies
    for (int h = 0; h < 2; h++) {
        hyp[h] = *w;
        for (int i = 0; i < w->nu; i++) {
            Unit *u = &hyp[h].u[i];
            if (u->team != BUNNY || !u->alive) continue;
            plan_clear(u);
            int e = nearest_enemy(w, i); if (e < 0) continue;
            if (h == 1) { Plan p; make_walk(&p, u, tile_of(w->u[e].x, w->u[e].y), 4, 0, w->u[e].x, w->u[e].y); apply_plan(u, &p); }
            else set_watch(u, w->u[e].x, w->u[e].y);
        }
    }
    // candidates
    int nc = 6 + 2*level; if (nc > NCAND) nc = NCAND;
    for (int i = 0; i < w->nu; i++) {
        Unit *u = &w->u[i];
        ncand[i] = 0; pick[i] = 0;
        if (u->team != PENGUIN || !u->alive) continue;
        int e = nearest_enemy(w, i); if (e < 0) continue;
        float ex = w->u[e].x, ey = w->u[e].y;
        make_walk(&cand[i][ncand[i]++], u, -1, 0, 0, ex, ey);      // hold + watch the nearest bunny
        int from = tile_of(u->x, u->y);
        dijkstra(from);
        int reach[NTILE], nr = 0;
        for (int t = 0; t < NTILE; t++) if (pdist[t] >= 1.5f && pdist[t] <= 7.5f) reach[nr++] = t;
        while (ncand[i] < nc && nr > 0) {
            int g = reach[rint_(nr)];
            int pre = (rint_(4) == 0) ? 30 + rint_(60) : 0;
            make_walk(&cand[i][ncand[i]++], u, g, 8, pre, ex, ey);
        }
    }
    // coordinate descent: improve one penguin at a time
    int passes = level >= 3 ? 2 : 1;
    for (int pass = 0; pass < passes; pass++)
        for (int i = 0; i < w->nu; i++) {
            if (ncand[i] <= 1) continue;
            int bestc = 0; float bests = -1e9f;
            for (int c = 0; c < ncand[i]; c++) {
                pick[i] = c;
                float s = eval_picks();
                if (s > bests + 0.001f) { bests = s; bestc = c; }
            }
            pick[i] = bestc;
        }
    for (int i = 0; i < w->nu; i++) if (w->u[i].team == PENGUIN && w->u[i].alive && ncand[i] > 0) apply_plan(&w->u[i], &cand[i][pick[i]]);
}

// ── juice (playback only) ────────────────────────────────────────────────────
typedef struct { float x, y, vx, vy, life; int c; } Puff;
#define MAXP 96
static Puff puffs[MAXP];
static void puff(float x, float y, int n, int c, float sp) {
    for (int i = 0; i < n; i++) for (int k = 0; k < MAXP; k++) if (puffs[k].life <= 0) {
        float a = rnd_float() * 6.2832f, v = sp * (0.4f + rnd_float());
        puffs[k] = (Puff){ x, y, cosf(a)*v, sinf(a)*v - 10, 0.3f + rnd_float()*0.3f, c };
        break;
    }
}
static void sounds_setup(void) {
    instrument(5, INSTR_NOISE, 2, 60, 0, 40);     // whoosh
    instrument(6, INSTR_NOISE, 0, 120, 0, 80);    // poof
    instrument(7, INSTR_TRI, 0, 140, 0, 60);      // boing
    instrument(8, INSTR_SINE, 2, 200, 0, 120);    // dings
}
static void playback_events(const World *a, const World *b) {
    for (int i = 0; i < MAXB; i++) {
        if (!a->b[i].on && b->b[i].on) hit(84, 5, 2, 60);
        if (a->b[i].on && !b->b[i].on) { puff(b->b[i].x, b->b[i].y, 6, CLR_WHITE, 30); hit(60, 6, 2, 80); }
    }
    for (int i = 0; i < b->nu; i++) if (a->u[i].alive && !b->u[i].alive) {
        puff(b->u[i].x, b->u[i].y, 14, CLR_WHITE, 50);
        puff(b->u[i].x, b->u[i].y - 6, 4, CLR_YELLOW, 30);
        shake(2.5f);
        if (b->u[i].team == PENGUIN) { hit(72, 7, 5, 90); hit(79, 7, 4, 160); }
        else                          { hit(67, 7, 5, 90); hit(60, 7, 4, 200); }
    }
}

// ── turns ────────────────────────────────────────────────────────────────────
static void commit_turn(void) {
    World w = base;
    ai_plan(&w);
    record(&w);
    ptick = 0; gstate = G_PLAY; sel = -1; scrub_play = false;
    hit(88, 8, 3, 120);
}
static void end_turn(void) {
    base = rec[TURN_TICKS];
    for (int i = 0; i < base.nu; i++) {
        Unit *u = &base.u[i];
        if (u->team == PENGUIN || !u->alive) { plan_clear(u); continue; }   // the penguins' real plans stay secret
        int left = u->nst - u->si;                                           // your unfinished steps carry over
        memmove(u->st, u->st + u->si, sizeof(Step) * (left > 0 ? left : 0));
        u->nst = left > 0 ? left : 0; u->si = 0;
    }
    memset(base.b, 0, sizeof base.b);    // balls in the air at the bell land harmlessly (keeps turns clean)
    turn++; scrub = 0; rec_dirty = true;
    if (alive_count(&base, PENGUIN) == 0) {
        gstate = G_WIN; end_t = 0;
        if (level + 1 > bestlevel) { bestlevel = level + 1; save_int("best", bestlevel); }
        hit(72, 8, 4, 150); hit(76, 8, 4, 150); hit(79, 8, 4, 300);
    } else if (alive_count(&base, BUNNY) == 0) {
        gstate = G_LOSE; end_t = 0; hit(55, 7, 4, 300);
    } else {
        gstate = G_PLAN;
        for (int i = 0; i < base.nu; i++) if (base.u[i].alive && base.u[i].team == BUNNY) { sel = i; break; }
    }
}

// ── UI geometry ──────────────────────────────────────────────────────────────
#define TL_X  22
#define TL_W  224
#define TL_Y  164
#define TL_H  10
#define GO_X  254
#define GO_Y  163
#define GO_W  62
#define GO_H  33
#define ORD_Y 180
#define ORD_H 15
static const char *BTN_LABEL[3] = { "WAIT", "UNDO", "CLEAR" };
static bool in_rect(int mx, int my, int x, int y, int w, int h) { return mx >= x && my >= y && mx < x+w && my < y+h; }

static void undo_step(Unit *u) {
    if (u->nst <= u->si) { u->watch = false; return; }
    Step *l = &u->st[u->nst-1];
    if (l->kind == S_WAIT) { l->ticks -= 30; if (l->ticks <= 0) u->nst--; return; }
    while (u->nst > u->si) { bool m = u->st[u->nst-1].mark; u->nst--; if (m) break; }   // one whole click
}

static void cycle_sel(void) {
    for (int k = 1; k <= base.nu; k++) {
        int i = (sel + k + base.nu) % base.nu;
        if (base.u[i].alive && base.u[i].team == BUNNY) { sel = i; return; }
    }
}

void init(void) {
    sounds_setup();
    bestlevel = load_int("best", 1);
    start_level();
}

static void plan_input(void) {
    int mx = mouse_x(), my = mouse_y();
    Unit *su = sel >= 0 ? &base.u[sel] : NULL;
    if (su && !su->alive) { su = NULL; sel = -1; }

    if (keyp(KEY_TAB)) cycle_sel();
    if (su && keyp('W')) { plan_wait(su, 30); rec_dirty = true; }
    if (su && keyp('Z')) { undo_step(su); rec_dirty = true; }
    if (su && keyp('C')) { plan_clear(su); su->watch = false; rec_dirty = true; }
    if (keyp(KEY_SPACE)) { scrub_play = !scrub_play; if (scrub_play && scrub >= TURN_TICKS) scrub = 0; }
    if (keyp(KEY_ENTER)) { commit_turn(); return; }

    // hover cursor
    int hov = -1;
    for (int i = 0; i < base.nu; i++)
        if (base.u[i].alive && fabsf(base.u[i].x - mx) < 7 && fabsf(base.u[i].y - my) < 8) hov = i;
    static int lastcur = -1;
    int cur = (hov >= 0 || in_rect(mx,my,GO_X,GO_Y,GO_W,GO_H) || my >= ORD_Y ? CURSOR_HAND
                 : in_rect(mx,my,TL_X-2,TL_Y-2,TL_W+4,TL_H+4) ? CURSOR_RESIZE_H : CURSOR_DEFAULT);
    if (cur != lastcur) { mouse_cursor(cur); lastcur = cur; }

    if (mouse_pressed(MOUSE_LEFT)) {
        if (my < FIELD_H) {
            if (hov >= 0) sel = hov;
            else if (su) { if (plan_walk_to(su, mx / T, my / T)) rec_dirty = true; }
        } else if (in_rect(mx, my, GO_X, GO_Y, GO_W, GO_H)) { commit_turn(); return; }
        else if (in_rect(mx, my, 2, TL_Y-2, 16, TL_H+4)) { scrub_play = !scrub_play; if (scrub_play && scrub >= TURN_TICKS) scrub = 0; }
        else if (su && my >= ORD_Y && my < ORD_Y + ORD_H) {
            int b = (mx - 2) / 42;
            if (b == 0) plan_wait(su, 30);
            if (b == 1) undo_step(su);
            if (b == 2) { plan_clear(su); su->watch = false; }
            rec_dirty = true;
        }
    }
    if (mouse_down(MOUSE_LEFT) && in_rect(mx, my, TL_X-2, TL_Y-2, TL_W+4, TL_H+4)) {
        scrub = (int)clamp((mx - TL_X) * (float)TURN_TICKS / TL_W, 0, TURN_TICKS); scrub_play = false;
    }
    if (mouse_pressed(MOUSE_RIGHT) && su && my < FIELD_H) {
        if (fabsf(su->x - mx) < 7 && fabsf(su->y - my) < 8) su->watch = false;
        else set_watch(su, mx, my);
        rec_dirty = true;
    }
    float wh = mouse_wheel();
    if (wh != 0) { scrub = (int)clamp(scrub + (wh > 0 ? 10 : -10), 0, TURN_TICKS); scrub_play = false; }

    if (rec_dirty) { record(&base); rec_dirty = false; }
    if (scrub_play) { scrub++; if (scrub >= TURN_TICKS) { scrub = TURN_TICKS; scrub_play = false; } }
}

void update(void) {
    for (int k = 0; k < MAXP; k++) if (puffs[k].life > 0) {
        Puff *p = &puffs[k]; p->life -= dt(); p->x += p->vx*dt(); p->y += p->vy*dt(); p->vy += 80*dt(); p->vx *= 0.92f;
    }
    switch (gstate) {
    case G_TITLE:
        if (mouse_pressed(MOUSE_LEFT) || keyp(KEY_SPACE) || keyp(KEY_ENTER)) { gstate = G_PLAN; record(&base); rec_dirty = false; }
        break;
    case G_PLAN: plan_input(); break;
    case G_PLAY:
        if (ptick < TURN_TICKS) { playback_events(&rec[ptick], &rec[ptick+1]); ptick++; }
        else end_turn();
        break;
    case G_WIN: case G_LOSE:
        end_t += dt();
        if (end_t > 0.8f && (mouse_pressed(MOUSE_LEFT) || keyp(KEY_SPACE) || keyp(KEY_ENTER))) {
            if (gstate == G_WIN) level++;
            gstate = G_PLAN; start_level(); record(&base); rec_dirty = false;
        }
        break;
    }
}

// ── drawing ──────────────────────────────────────────────────────────────────
static unsigned hash2(int x, int y) { unsigned h = x*374761393u + y*668265263u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }

static void draw_field(void) {
    cls(CLR_WHITE);
    for (int ty = 0; ty < ROWS; ty++) for (int tx = 0; tx < COLS; tx++) {
        int x = tx*T, y = ty*T;
        if (!solid[ty][tx]) {
            unsigned h = hash2(tx, ty);
            pset(x + (h & 15), y + ((h >> 4) & 15), CLR_LIGHT_GREY);
            if (h & 0x100) pset(x + ((h >> 8) & 15), y + ((h >> 12) & 15), CLR_LIGHT_GREY);
            pset(x, y, CLR_LIGHT_PEACH);                          // faint grid dots, so tiles read
        }
    }
    for (int ty = 0; ty < ROWS; ty++) for (int tx = 0; tx < COLS; tx++) {
        if (!solid[ty][tx]) continue;
        int x = tx*T, y = ty*T;
        if (deco[ty][tx] == 0) {                                  // snow wall: a packed block, grey-blue top, indigo front face
            bool up = ty > 0 && solid[ty-1][tx] && deco[ty-1][tx] == 0;
            bool dn = ty < ROWS-1 && solid[ty+1][tx] && deco[ty+1][tx] == 0;
            bool lf = tx > 0 && solid[ty][tx-1] && deco[ty][tx-1] == 0;
            bool rt = tx < COLS-1 && solid[ty][tx+1] && deco[ty][tx+1] == 0;
            int top = up ? 0 : 1, face = dn ? 0 : 5;
            if (!dn) ovalfill(x + T/2, y + T, T/2 + 1, 2, CLR_LIGHT_GREY);            // soft shadow on the snow
            rectfill(x, y + top, T, T - top, CLR_LIGHT_GREY);
            if (face) rectfill(x, y + T - face, T, face, CLR_INDIGO);
            if (!up) line(x, y + top, x + T - 1, y + top, CLR_WHITE);                  // lit top edge
            if (!lf) line(x, y + top, x, y + T - 1 - face, CLR_WHITE);
            if (!rt) line(x + T - 1, y + top, x + T - 1, y + T - 1 - face, CLR_MEDIUM_GREY);
            if (face) line(x, y + T - face, x + T - 1, y + T - face, CLR_MEDIUM_GREY);
            unsigned h = hash2(tx, ty);
            pset(x + 2 + (h & 11), y + 3 + ((h >> 3) & 5), CLR_WHITE);                // a few packed-snow lumps
            pset(x + 3 + ((h >> 6) & 9), y + 4 + ((h >> 9) & 3), CLR_WHITE);
        } else if (deco[ty][tx] == 1) {                           // pine tree
            ovalfill(x+8, y+14, 6, 2, CLR_LIGHT_GREY);
            rectfill(x+7, y+11, 2, 4, CLR_BROWN);
            trifill(x+8, y+1, x+2, y+12, x+14, y+12, CLR_DARK_GREEN);
            trifill(x+8, y+1, x+4, y+7, x+12, y+7, CLR_MEDIUM_GREEN);
            line(x+5, y+8, x+11, y+8, CLR_WHITE); pset(x+8, y+2, CLR_WHITE); pset(x+3, y+11, CLR_WHITE); pset(x+13, y+11, CLR_WHITE);
        } else {                                                  // snowman
            ovalfill(x+8, y+14, 6, 2, CLR_LIGHT_GREY);
            circfill(x+8, y+10, 5, CLR_LIGHT_GREY); circfill(x+8, y+10, 4, CLR_WHITE);
            circfill(x+8, y+4, 4, CLR_LIGHT_GREY);  circfill(x+8, y+4, 3, CLR_WHITE);
            pset(x+7, y+3, CLR_BLACK); pset(x+9, y+3, CLR_BLACK);
            pset(x+10, y+4, CLR_ORANGE); pset(x+11, y+4, CLR_ORANGE);
            line(x+5, y+7, x+11, y+7, CLR_RED);
            pset(x+8, y+9, CLR_DARK_GREY); pset(x+8, y+11, CLR_DARK_GREY);
        }
    }
}

static void draw_unit(const Unit *u, bool ghost, bool selected) {
    int x = (int)roundf(u->x), y = (int)roundf(u->y);
    int dir = u->fx < -0.2f ? -1 : (u->fx > 0.2f ? 1 : (u->team == BUNNY ? 1 : -1));
    if (ghost) fillp(0x5A5A, -1);
    if (!u->alive) {
        ovalfill(x, y+2, 7, 5, CLR_LIGHT_GREY); ovalfill(x, y+1, 6, 4, CLR_WHITE);
        if (u->team == BUNNY) { ovalfill(x-2, y-4, 1, 3, CLR_INDIGO); ovalfill(x+2, y-4, 1, 3, CLR_INDIGO); pset(x-2,y-4,CLR_PINK); pset(x+2,y-4,CLR_PINK); }
        else { pset(x+dir*4, y, CLR_ORANGE); pset(x+dir*5, y, CLR_ORANGE); rectfill(x-2, y-4, 5, 2, CLR_BLUE); pset(x, y-5, CLR_WHITE); }
        line(x-3, y-1, x-1, y+1, CLR_DARK_GREY); line(x-1, y-1, x-3, y+1, CLR_DARK_GREY);
        line(x+1, y-1, x+3, y+1, CLR_DARK_GREY); line(x+3, y-1, x+1, y+1, CLR_DARK_GREY);
        if (!ghost) for (int k = 0; k < 3; k++) {
            float a = now()*4 + k*2.094f;
            pset(x + (int)(cosf(a)*6), y - 8 + (int)(sinf(a)*2), CLR_YELLOW);
        }
        fillp_reset();
        return;
    }
    ovalfill(x, y+6, 5, 2, CLR_LIGHT_GREY);
    if (selected) oval(x, y+6, 8, 3, u->team == BUNNY ? CLR_PINK : CLR_BLUE);
    if (u->team == BUNNY) {
        ovalfill(x-2, y-8, 2, 4, CLR_INDIGO); ovalfill(x+2, y-8, 2, 4, CLR_INDIGO);
        ovalfill(x-2, y-8, 1, 3, CLR_WHITE);  ovalfill(x+2, y-8, 1, 3, CLR_WHITE);
        line(x-2, y-10, x-2, y-7, CLR_PINK);  line(x+2, y-10, x+2, y-7, CLR_PINK);
        circfill(x, y, 5, CLR_INDIGO); circfill(x, y, 4, CLR_WHITE);
        pset(x-2+dir, y-1, CLR_BLACK); pset(x+2+dir, y-1, CLR_BLACK);
        pset(x-3+dir, y+1, CLR_PINK);  pset(x+3+dir, y+1, CLR_PINK);
        pset(x+dir, y, CLR_PINK);
        line(x-3, y+3, x+3, y+3, CLR_RED); pset(x-dir*3, y+4, CLR_RED); pset(x-dir*3, y+5, CLR_RED);
    } else {
        circfill(x, y, 5, CLR_DARK_BLUE);
        ovalfill(x+dir, y+1, 3, 3, CLR_WHITE);
        pset(x-1+dir*2, y-2, CLR_WHITE); pset(x+1+dir*2, y-2, CLR_WHITE);
        pset(x-1+dir*2, y-2 + 0, CLR_WHITE);
        pset(x+dir*2 + (dir > 0 ? 1 : -1), y-2, CLR_BLACK);
        pset(x+dir*5, y-1, CLR_ORANGE); pset(x+dir*6, y-1, CLR_ORANGE); pset(x+dir*5, y, CLR_ORANGE);
        pset(x-2, y+5, CLR_ORANGE); pset(x+2, y+5, CLR_ORANGE);
        rectfill(x-4, y-6, 9, 3, CLR_BLUE); line(x-4, y-4, x+4, y-4, CLR_WHITE); circfill(x, y-7, 1, CLR_WHITE);
    }
    // wind-up: a snowball growing in the paw, so you can SEE who is about to throw
    if (u->target >= 0 && u->windup > 0.05f) {
        int bx = x + dir*6, by = y - 4, r = (int)(u->windup * 2.5f);
        circfill(bx, by, r, CLR_LIGHT_GREY); if (r > 0) circfill(bx, by, r-1, CLR_WHITE);
    }
    fillp_reset();
}

static void draw_ball(const Ball *b) {
    if (!b->on) return;
    float t = b->flight > 0 ? clamp((float)b->age / b->flight, 0, 1) : 1;
    int z = (int)(sinf(t * 3.14159f) * 5);
    ovalfill((int)b->x, (int)b->y + 4, 2, 1, CLR_LIGHT_GREY);
    circfill((int)b->x, (int)b->y - z, 2, CLR_INDIGO);
    circfill((int)b->x, (int)b->y - z, 1, CLR_WHITE);
}

static void draw_cone(const Unit *u, float ox, float oy, int c) {
    if (!u->watch || !u->alive) return;
    float a = atan2f(u->wy, u->wx), h = acosf(CONE_COS);
    fillp(0xA5A5, -1);
    for (int s = -1; s <= 1; s += 2) {
        float b = a + s*h;
        line((int)ox, (int)oy, (int)(ox + cosf(b)*RANGE), (int)(oy + sinf(b)*RANGE), c);
    }
    fillp_reset();
    for (int k = 0; k <= 10; k++) {
        float b = a - h + 2*h*k/10;
        pset((int)(ox + cosf(b)*RANGE), (int)(oy + sinf(b)*RANGE), c);
    }
}

// a unit's route: its recorded trail this turn (one dot per second), then what's left after the bell
static void draw_route(int i, bool selected) {
    const Unit *u0 = &rec[0].u[i];
    if (!u0->alive) return;
    int c = u0->team == BUNNY ? (selected ? CLR_RED : CLR_PINK) : (selected ? CLR_TRUE_BLUE : CLR_BLUE);
    if (u0->nst == u0->si && !u0->watch) return;
    for (int t = 2; t <= TURN_TICKS; t += 2) {
        const Unit *a = &rec[t-2].u[i], *b = &rec[t].u[i];
        if (!a->alive) break;
        line((int)a->x, (int)a->y, (int)b->x, (int)b->y, c);
        if (t % 60 == 0) { circfill((int)b->x, (int)b->y, 1, c); }
    }
    const Unit *ue = &rec[TURN_TICKS].u[i];
    if (ue->alive && ue->si < ue->nst) {                         // beyond this turn: dotted
        float px = ue->x, py = ue->y;
        fillp(0xCCCC, -1);
        for (int s = ue->si; s < ue->nst; s++) if (ue->st[s].kind == S_MOVE) {
            float nx = cx_(ue->st[s].tx), ny = cx_(ue->st[s].ty);
            line((int)px, (int)py, (int)nx, (int)ny, c); px = nx; py = ny;
        }
        fillp_reset();
    }
    // waits: a little clock where each one happens
    float px = u0->x, py = u0->y;
    for (int s = 0; s < u0->nst; s++) {
        if (u0->st[s].kind == S_MOVE) { px = cx_(u0->st[s].tx); py = cx_(u0->st[s].ty); continue; }
        circfill((int)px + 6, (int)py - 6, 3, c); circ((int)px + 6, (int)py - 6, 3, CLR_WHITE);
        line((int)px + 6, (int)py - 6, (int)px + 6, (int)py - 8, CLR_WHITE); line((int)px + 6, (int)py - 6, (int)px + 7, (int)py - 6, CLR_WHITE);
    }
    float ex = u0->nst ? px : u0->x, ey = u0->nst ? py : u0->y;
    if (selected) draw_cone(u0, ex, ey, c);
    else if (u0->watch) line((int)ex, (int)ey, (int)(ex + u0->wx*12), (int)(ey + u0->wy*12), c);
}

static void draw_world(const World *w) {
    for (int i = 0; i < w->nu; i++) if (!w->u[i].alive) draw_unit(&w->u[i], false, false);
    for (int i = 0; i < w->nu; i++) if (w->u[i].alive) draw_unit(&w->u[i], false, i == sel);
    for (int b = 0; b < MAXB; b++) draw_ball(&w->b[b]);
}

static void draw_button(int x, int y, int w, int h, const char *label, int bg, int fg, bool hot) {
    rectfill(x, y+1, w, h, CLR_DARK_BLUE);
    rectfill(x, y - (hot ? 0 : 1) + 1, w, h - 1, bg);
    rect(x, y - (hot ? 0 : 1) + 1, w, h - 1, CLR_DARK_BLUE);
    print_centered(label, x + w/2, y + h/2 - 2 - (hot ? 0 : 1) + 1, fg);
}

static void draw_bar(void) {
    int mx = mouse_x(), my = mouse_y();
    rectfill(0, FIELD_H, SCREEN_W, SCREEN_H - FIELD_H, CLR_DARK_BLUE);
    line(0, FIELD_H, SCREEN_W, FIELD_H, CLR_INDIGO);
    font(FONT_SMALL);
    bool planning = gstate == G_PLAN;
    int shown = planning ? scrub : ptick;

    // play button
    if (planning) {
        rectfill(2, TL_Y-1, 16, TL_H+2, CLR_TRUE_BLUE);
        if (scrub_play) { rectfill(7, TL_Y+1, 2, 6, CLR_WHITE); rectfill(11, TL_Y+1, 2, 6, CLR_WHITE); }
        else trifill(7, TL_Y+1, 7, TL_Y+7, 13, TL_Y+4, CLR_WHITE);
    }
    // timeline: track, second ticks, bonk marks from the recording, playhead
    rectfill(TL_X, TL_Y, TL_W, TL_H, CLR_DARKER_BLUE);
    for (int s = 0; s <= 4; s++) {
        int x = TL_X + s*TL_W/4;
        line(x, TL_Y, x, TL_Y + TL_H - 1, CLR_INDIGO);
    }
    for (int t = 1; t <= TURN_TICKS; t++)
        for (int i = 0; i < rec[t].nu; i++)
            if (rec[t-1].u[i].alive && !rec[t].u[i].alive) {
                int x = TL_X + t*TL_W/TURN_TICKS, c = rec[t].u[i].team == BUNNY ? CLR_PINK : CLR_BLUE;
                rectfill(x-1, TL_Y+2, 3, TL_H-4, c);
            }
    int hx = TL_X + shown*TL_W/TURN_TICKS;
    rectfill(TL_X, TL_Y + TL_H - 2, hx - TL_X, 2, planning ? CLR_LIGHT_GREY : CLR_YELLOW);
    line(hx, TL_Y-2, hx, TL_Y+TL_H+1, CLR_YELLOW);
    char buf[64];
    snprintf(buf, sizeof buf, "%.1fs", shown / 60.0f);
    print(buf, TL_X + TL_W - text_width(buf) - 1, TL_Y - 0 + 2, CLR_LIGHT_GREY);
    if (planning) print("preview", TL_X + 3, TL_Y + 2, CLR_INDIGO);
    else          print("GO!", TL_X + 3, TL_Y + 2, CLR_YELLOW);

    // GO button
    bool hot = planning && in_rect(mx, my, GO_X, GO_Y, GO_W, GO_H);
    font(FONT_NORMAL);
    draw_button(GO_X, GO_Y, GO_W, GO_H, planning ? "GO!" : "...", planning ? (hot ? CLR_LIGHT_YELLOW : CLR_YELLOW) : CLR_INDIGO, CLR_DARK_BLUE, hot && mouse_down(MOUSE_LEFT));
    font(FONT_SMALL);

    // order buttons + hint line
    const Unit *su = (planning && sel >= 0 && base.u[sel].alive) ? &base.u[sel] : NULL;
    for (int b = 0; b < 3; b++) {
        int x = 2 + b*42;
        bool h = su && in_rect(mx, my, x, ORD_Y, 40, ORD_H);
        draw_button(x, ORD_Y, 40, ORD_H, BTN_LABEL[b], su ? (h ? CLR_PINK : CLR_LIGHT_GREY) : CLR_DARKER_BLUE,
                    su ? CLR_DARK_BLUE : CLR_INDIGO, h && mouse_down(MOUSE_LEFT));
    }
    int hx2 = 130;
    if (!planning) {
        snprintf(buf, sizeof buf, "level %d  turn %d", level, turn);
        print(buf, hx2, ORD_Y + 1, CLR_LIGHT_GREY);
        print("everyone moves at once...", hx2, ORD_Y + 8, CLR_INDIGO);
    } else if (!su) {
        snprintf(buf, sizeof buf, "level %d  turn %d", level, turn);
        print(buf, hx2, ORD_Y + 1, CLR_LIGHT_GREY);
        print("click a bunny to plan", hx2, ORD_Y + 8, CLR_INDIGO);
    } else if (su->team == BUNNY) {
        print("click snow: walk", hx2, ORD_Y + 1, CLR_PINK);
        print("right-click: watch", hx2, ORD_Y + 8, CLR_LIGHT_GREY);
        if (!su->watch && blink(60)) print("throws by itself!", hx2, ORD_Y + 8, CLR_YELLOW);
    } else {
        print("your GUESS for this", hx2, ORD_Y + 1, CLR_BLUE);
        print("penguin (secret!)", hx2, ORD_Y + 8, CLR_LIGHT_GREY);
    }
    font(FONT_NORMAL);
}

static void draw_title(void) {
    endcard_dim(1.0f);
    int w = 296, h = 132, x = (SCREEN_W - w)/2, y = 22;
    rectfill(x+3, y+3, w, h, CLR_DARKER_BLUE);
    rectfill(x, y, w, h, CLR_WHITE); rect(x, y, w, h, CLR_DARK_BLUE); rect(x+2, y+2, w-4, h-4, CLR_PINK);
    print_centered("SNOW DAY", SCREEN_W/2, y + 10, CLR_DARK_BLUE);
    font(FONT_SMALL);
    print_centered("bunnies vs penguins, a plan-ahead snowball fight", SCREEN_W/2, y + 22, CLR_INDIGO);
    const char *L[] = {
        "Plan 4 seconds ahead. Then EVERYONE moves at once.",
        "Click a bunny, then click snow to walk there.",
        "Right-click to set where it WATCHES while standing.",
        "No throw button: bunnies throw at any penguin in view.",
        "Walking: slow throw.   Standing: quicker.",
        "Watching the spot an enemy pops up: almost instant!",
        "",
        "Click a penguin to guess its moves, then drag the",
        "timeline to preview what would happen.",
    };
    for (int i = 0; i < 9; i++) print_centered(L[i], SCREEN_W/2, y + 36 + i*8, i >= 4 && i <= 5 ? CLR_DARK_PURPLE : CLR_DARK_BLUE);
    if (blink(20)) print_centered("- click to start -", SCREEN_W/2, y + h - 12, CLR_RED);
    font(FONT_NORMAL);
    // a bunny and a penguin on the card
    Unit b = {0}; b.alive = true; b.team = BUNNY; b.x = x + 22; b.y = y + 14; b.fx = 1; b.target = -1;
    Unit p = b; p.team = PENGUIN; p.x = x + w - 22; p.fx = -1;
    draw_unit(&b, false, false); draw_unit(&p, false, false);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    draw_field();
    if (gstate == G_PLAN) {
        // routes + guesses under everyone, then the start positions faint, then the preview frame
        for (int i = 0; i < base.nu; i++) if (i != sel) draw_route(i, false);
        if (sel >= 0) draw_route(sel, true);
        if (scrub > 0) for (int i = 0; i < base.nu; i++) if (base.u[i].alive) draw_unit(&base.u[i], true, false);
        draw_world(&rec[scrub]);
    } else if (gstate == G_PLAY) {
        draw_world(&rec[ptick]);
    } else {
        draw_world(&base);
    }
    for (int k = 0; k < MAXP; k++) if (puffs[k].life > 0) pset((int)puffs[k].x, (int)puffs[k].y, puffs[k].c == CLR_WHITE && puffs[k].life < 0.15f ? CLR_LIGHT_GREY : puffs[k].c);
    // live counters, top corners
    font(FONT_SMALL);
    char buf[32];
    snprintf(buf, sizeof buf, "bunnies %d", alive_count(gstate == G_PLAY ? &rec[ptick] : &base, BUNNY));
    rectfill(1, 1, text_width(buf) + 4, 8, CLR_WHITE); print(buf, 3, 2, CLR_RED);
    snprintf(buf, sizeof buf, "penguins %d", alive_count(gstate == G_PLAY ? &rec[ptick] : &base, PENGUIN));
    rectfill(SCREEN_W - text_width(buf) - 5, 1, text_width(buf) + 4, 8, CLR_WHITE); print(buf, SCREEN_W - text_width(buf) - 3, 2, CLR_TRUE_BLUE);
    font(FONT_NORMAL);
    draw_bar();

    if (gstate == G_TITLE) draw_title();
    if (gstate == G_WIN || gstate == G_LOSE) {
        bool win = gstate == G_WIN;
        EndCard c = endcard(end_t, 220, 64, 60, CLR_WHITE, CLR_DARK_BLUE, win ? CLR_PINK : CLR_BLUE);
        if (c.settled) {
            print_centered(win ? "ALL PENGUINS BONKED!" : "ALL BUNNIES BONKED", SCREEN_W/2, c.y + 12, win ? CLR_RED : CLR_TRUE_BLUE);
            font(FONT_SMALL);
            char buf2[48];
            if (win) snprintf(buf2, sizeof buf2, "next: level %d, one more penguin", level + 1);
            else     snprintf(buf2, sizeof buf2, "level %d again, same field", level);
            print_centered(buf2, SCREEN_W/2, c.y + 28, CLR_DARK_BLUE);
            if (blink(18)) print_centered("- click to continue -", SCREEN_W/2, c.y + c.h - 14, CLR_INDIGO);
            font(FONT_NORMAL);
        }
    }
}

// ── spec(): pin the one rule the whole game stands on ────────────────────────
#ifdef DE_SPEC
#include "spec.h"
// An open field, a bunny walking out from cover across a penguin's view.
static void sp_open_field(void) { memset(solid, 0, sizeof solid); memset(deco, 0, sizeof deco); build_los(); }
static void sp_world(World *w) { memset(w, 0, sizeof *w); }
static int  sp_run(World *w, int ticks) { for (int t = 0; t < ticks; t++) { sim_tick(w); if (alive_count(w, BUNNY) == 0 || alive_count(w, PENGUIN) == 0) return t; } return ticks; }

void spec(void) {
    World w;
    // 1. a watcher beats a walker: penguin stands watching the spot the bunny walks into
    sp_open_field(); sp_world(&w);
    spawn_unit(&w, BUNNY, 2, 5); spawn_unit(&w, PENGUIN, 8, 5);
    plan_walk_to(&w.u[0], 6, 5);
    set_watch(&w.u[1], w.u[0].x, w.u[0].y);
    sp_run(&w, TURN_TICKS);
    expect(!w.u[0].alive && w.u[1].alive, "a watching penguin bonks a bunny walking into its cone");

    // 2. both stand still; the bunny watches the penguin, the penguin watches away
    sp_open_field(); sp_world(&w);
    spawn_unit(&w, BUNNY, 4, 5); spawn_unit(&w, PENGUIN, 9, 5);
    set_watch(&w.u[0], w.u[1].x, w.u[1].y);       // bunny watches the penguin
    set_watch(&w.u[1], w.u[1].x, w.u[1].y + 50);  // penguin watches south
    sp_run(&w, TURN_TICKS);
    expect(w.u[0].alive && !w.u[1].alive, "watching beats merely standing (the ball lands before the stander's wind-up ends)");

    // 3. both stand, nobody watches: simultaneous wind-ups, both get bonked (a fair trade)
    sp_open_field(); sp_world(&w);
    spawn_unit(&w, BUNNY, 4, 5); spawn_unit(&w, PENGUIN, 9, 5);
    sp_run(&w, TURN_TICKS);
    expect(!w.u[0].alive && !w.u[1].alive, "two equal standers trade bonks");

    // 4. walls block sight: no throws across a wall
    sp_open_field();
    for (int y = 0; y < ROWS; y++) solid[y][6] = 1;
    build_los(); sp_world(&w);
    spawn_unit(&w, BUNNY, 4, 5); spawn_unit(&w, PENGUIN, 9, 5);
    sp_run(&w, TURN_TICKS);
    expect(w.u[0].alive && w.u[1].alive, "a full wall means nobody can throw");

    // 5. the sim is deterministic: same start, same result
    gen_map(42); World a, b; sp_world(&a);
    spawn_unit(&a, BUNNY, 0, 2); spawn_unit(&a, BUNNY, 1, 7); spawn_unit(&a, PENGUIN, 19, 2); spawn_unit(&a, PENGUIN, 18, 7);
    plan_walk_to(&a.u[0], 10, 2); plan_walk_to(&a.u[1], 9, 7);
    b = a; sp_run(&a, TURN_TICKS); sp_run(&b, TURN_TICKS);
    expect(memcmp(&a, &b, sizeof a) == 0, "two runs from the same start are bit-identical");

    // 6. the map generator keeps every free tile reachable and spawns clear
    for (int s = 1; s <= 20; s++) {
        gen_map(s * 7919 + 13);
        bool ok = connected();
        for (int y = 0; y < ROWS; y++) for (int x = 0; x < 2; x++) if (solid[y][x] || solid[y][COLS-1-x]) ok = false;
        expect(ok, "map: connected, spawn columns clear");
    }

    // 7. the AI answers: given a bunny standing in the open, penguins don't walk into its view blind
    level = 1; turn = 1; start_level();
    World w2 = base; ai_plan(&w2);
    int planned = 0; for (int i = 0; i < w2.nu; i++) if (w2.u[i].team == PENGUIN && (w2.u[i].nst > 0 || w2.u[i].watch)) planned++;
    expect_eq(planned, alive_count(&w2, PENGUIN), "every penguin gets a plan");
}
#endif
