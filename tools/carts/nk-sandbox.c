/* de:meta
{
  "slug": "nk-sandbox",
  "title": "NavKit sketch: sandbox draw",
  "status": "active",
  "created": "2026-11-21",
  "kind": ["probe"],
  "collection": ["navkit-design"],
  "teaches": [],
  "lineage": "NavKit UI sketch 1 of 4 (docs/design/navkit-ui-sketches.md); shared fake world in runtime/nkdesign/world.h",
  "description": {
    "summary": "Should NavKit's Draw mode be 'Aseprite for terrain', with the tool (shape) separate from the material?",
    "detail": "A paint-program take on NavKit's world editor, as a clickable mockup. Tool column (pencil, line, rect, fill, eraser, eyedropper), materials as swatches (ground, walls, floors, furniture, plants), brush size, a z-level slider and undo. Drawing is instant, no blueprints. A few fake people keep walking around and re-route around the walls you draw. FINDINGS: (1) the tool/material split fits 320x200 comfortably: 6 tools + 17 swatches + a 3-stop level slider take two thin side columns and leave a ~31x22-tile map. (2) Grouping swatches by the cell LAYER they write (ground/build/items/plants) answers 'what does this erase?' for free: erase = remove the top layer. (3) Fill has to mean 'what you see' (same top-most paint) or a water fill floods under the house. (4) Right-drag = erase with the same shape removes most tool switching. (5) Played by the maker 2026-11-21: fine as a direction; draw-vs-designate stays open (this sketch is option D, sandbox = instant).",
    "controls": "Click a tool and a swatch, then draw in the map. Right-drag = erase with the same tool. B pencil · L line · R rect (again: filled) · G fill · E eraser · I or Alt-click eyedropper · [ ] brush size · Z/X level down/up · Cmd/Ctrl+Z undo (+Shift redo) · wheel zoom · WASD/arrows or middle/space-drag pan"
  }
}
de:meta */
#include <stdio.h>
#include "studio.h"
#include "cursor.h"
#include "nkdesign/world.h"

// nk-sandbox — NavKit UI sketch 1: the drawing-program world editor.
//
// The question: NavKit's Draw mode today mixes "what shape" (one cell, a line, a rectangle) with
// "what thing" (wall, floor, water) in one long button list per material. A paint program splits
// those: a TOOL column (the shape of the stroke) and a PALETTE (the material). This cart is that
// split, at 320x200, on the shared fake world, so it can be clicked and judged.
//
// Layout:  [tools] [ map view                         ] [swatches]
//                  [ status: hovered cell / tool tip  ] [z slider]

// ---- layout -----------------------------------------------------------------------------------
#define TOPH 10                       // top bar
#define VX   20                       // map view rect
#define VY   TOPH
#define VW   (SCREEN_W - VX - 51)
#define VH   (SCREEN_H - TOPH - 9)
#define PX   (VX + VW + 1)            // right panel x
#define SW   14                       // swatch size

enum { T_PENCIL, T_LINE, T_RECT, T_FILL, T_ERASER, T_PICKER, T_COUNT };
static const char *TOOL_NAME[T_COUNT] = {"pencil", "line", "rect", "fill", "eraser", "eyedropper"};
static const char  TOOL_KEY[T_COUNT]  = {'B', 'L', 'R', 'G', 'E', 'I'};
static const int   TOOL_ICON[T_COUNT] = {NKI_PENCIL, NKI_LINE, NKI_RECT, NKI_FILL, NKI_ERASER, NKI_PICKER};

// the palette, grouped the way NavKit's Draw menus are
static const char *GROUP_NAME[4] = {"GROUND", "BUILD", "ITEMS", "PLANTS"};
static const int GROUP[4][7] = {
    {NKP_GRASS, NKP_DIRT, NKP_SAND, NKP_CLAY, NKP_ROCK, NKP_WATER, 0},
    {NKP_STONEWALL, NKP_WOODWALL, NKP_BRICKWALL, NKP_PLANKFLOOR, NKP_STONEFLOOR, NKP_DOOR, 0},
    {NKP_STOVE, NKP_BED, NKP_CHAIR, 0},
    {NKP_TREE, NKP_BUSH, 0},
};

// ---- state ------------------------------------------------------------------------------------
static int  tool = T_PENCIL, mat = NKP_STONEWALL, brush = 1, zl = 0;
static bool rect_filled = false;
static int  ts = 8, camx = -24, camy = -8;          // tile size + map origin inside the view

static int  stroke = -1;                            // -1 none, else MOUSE_LEFT (paint) / MOUSE_RIGHT (erase)
static int  sx0, sy0, lastx, lasty;                 // stroke start cell + last cell
static bool panning, zdrag;
static int  panmx, panmy, pancx, pancy;
static const char *tip;                            // tooltip for the hovered UI element
static char tipbuf[96];                             // own buffer: str() is shared, later calls overwrite it
#define TIP(...) (snprintf(tipbuf, sizeof tipbuf, __VA_ARGS__), tip = tipbuf)

// undo: whole-grid snapshots (the grid is ~13 KB)
#define UNDO_MAX 32
static unsigned char undo_st[UNDO_MAX][sizeof nk_cell], redo_st[UNDO_MAX][sizeof nk_cell];
static int undo_n, redo_n;

static void snap_push(unsigned char st[][sizeof nk_cell], int *n) {
    if (*n == UNDO_MAX) { memmove(st[0], st[1], (UNDO_MAX - 1) * sizeof nk_cell); (*n)--; }
    memcpy(st[(*n)++], nk_cell, sizeof nk_cell);
}
static void begin_edit(void) { snap_push(undo_st, &undo_n); redo_n = 0; }
static void undo(void) { if (!undo_n) return; snap_push(redo_st, &redo_n); memcpy(nk_cell, undo_st[--undo_n], sizeof nk_cell); }
static void redo(void) { if (!redo_n) return; snap_push(undo_st, &undo_n); memcpy(nk_cell, redo_st[--redo_n], sizeof nk_cell); }

// ---- painting ---------------------------------------------------------------------------------
static void apply(int x, int y, bool erase) {
    if (erase) nk_erase(zl, x, y); else nk_put(zl, x, y, mat);
}
static void stamp(int x, int y, bool erase) {               // one brush footprint
    int lo = -(brush - 1) / 2, hi = brush / 2;
    for (int j = lo; j <= hi; j++) for (int i = lo; i <= hi; i++) apply(x + i, y + j, erase);
}
// cells of a line / rect, fed to a callback so preview and commit share one walk
typedef void (*CellFn)(int x, int y, bool erase);
static void walk_line(int x0, int y0, int x1, int y1, bool erase, CellFn fn) {
    int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        fn(x0, y0, erase);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}
static void walk_rect(int x0, int y0, int x1, int y1, bool erase, CellFn fn) {
    int ax = min(x0, x1), bx = max(x0, x1), ay = min(y0, y1), by = max(y0, y1);
    for (int y = ay; y <= by; y++)
        for (int x = ax; x <= bx; x++)
            if (rect_filled || x == ax || x == bx || y == ay || y == by) fn(x, y, erase);
}
static void flood(int x, int y, bool erase) {               // fill what you SEE: same top-most paint
    static short q[NK_W * NK_H];
    static unsigned char seen[NK_H][NK_W];
    if (!nk_in(x, y)) return;
    int want = nk_top(zl, x, y);
    if (!erase && want == mat) return;
    memset(seen, 0, sizeof seen);
    int h = 0, t = 0;
    q[t++] = (short)(y * NK_W + x); seen[y][x] = 1;
    while (h < t) {
        int c = q[h++], cx = c % NK_W, cy = c / NK_W;
        apply(cx, cy, erase);
        static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int k = 0; k < 4; k++) {
            int nx = cx + d[k][0], ny = cy + d[k][1];
            if (!nk_in(nx, ny) || seen[ny][nx] || nk_top(zl, nx, ny) != want) continue;
            seen[ny][nx] = 1;
            q[t++] = (short)(ny * NK_W + nx);
        }
    }
}

// ---- preview (line/rect ghost while dragging) -------------------------------------------------
static void ghost_cell(int x, int y, bool erase) {
    int lo = -(brush - 1) / 2, hi = (tool == T_RECT) ? 0 : brush / 2;
    if (tool == T_RECT) lo = 0;
    for (int j = lo; j <= hi; j++) for (int i = lo; i <= hi; i++) {
        int cx = x + i, cy = y + j;
        if (!nk_in(cx, cy)) continue;
        int sx = VX + camx + cx * ts, sy = VY + camy + cy * ts;
        if (erase) { fillp(FILL_CHECKER, -1); rectfill(sx, sy, ts, ts, CLR_RED); fillp_reset(); }
        else nk_draw_paint(mat, sx, sy, ts, cx, cy);
    }
}

// ---- helpers ----------------------------------------------------------------------------------
static int fdiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static int cell_x(void) { return fdiv(mouse_x() - VX - camx, ts); }
static int cell_y(void) { return fdiv(mouse_y() - VY - camy, ts); }
static bool in_view(void) { return point_in_box(mouse_x(), mouse_y(), VX, VY, VW, VH); }
static bool mod_cmd(void) { return key(341) || key(345) || key(343) || key(347); }   // ctrl / cmd
static bool mod_shift(void) { return key(340) || key(344); }
static bool mod_alt(void) { return key(342) || key(346); }

static void clamp_cam(void) {
    int mw = NK_W * ts, mh = NK_H * ts;
    camx = mw <= VW ? (VW - mw) / 2 : mid(VW - mw - 16, camx, 16);
    camy = mh <= VH ? (VH - mh) / 2 : mid(VH - mh - 16, camy, 16);
}
static void zoom_at(int newts) {
    if (newts == ts) return;
    int mx = mouse_x() - VX, my = mouse_y() - VY;
    float wx = (mx - camx) / (float)ts, wy = (my - camy) / (float)ts;
    ts = newts;
    camx = mx - (int)(wx * ts); camy = my - (int)(wy * ts);
    clamp_cam();
}

// UI rects
static int tool_y(int i)  { return TOPH + 2 + i * 18; }
static int brush_y(int i) { return TOPH + 2 + T_COUNT * 18 + 4 + i * 11; }
#define UNDO_Y (SCREEN_H - 38)
#define ZTOP   (TOPH + 132)
static int z_y(int z) { return ZTOP + 14 + (NK_Z - 1 - z) * 14; }

static void swatch_pos(int g, int k, int *x, int *y) {
    int row0 = 0;
    for (int i = 0; i < g; i++) { int n = 0; while (GROUP[i][n]) n++; row0 += (n + 2) / 3; }
    *x = PX + 2 + (k % 3) * (SW + 2);
    *y = TOPH + 8 + g * 7 + (row0 + k / 3) * (SW + 2);
}

// ---- update -----------------------------------------------------------------------------------
void init(void) {
    colorkey(0);
    nk_world_default(4);
    clamp_cam();
}

static void set_tool(int t) {
    if (t == T_RECT && tool == T_RECT) rect_filled = !rect_filled;
    tool = t;
}

void update(void) {
    float d = dt();
    nk_people_update(d);
    int mx = mouse_x(), my = mouse_y();
    tip = NULL;

    // ---- keys
    if (mod_cmd() && keyp('Z')) { if (mod_shift()) redo(); else undo(); }
    else {
        if (keyp('Z')) zl = max(0, zl - 1);
        if (keyp('X')) zl = min(NK_Z - 1, zl + 1);
    }
    for (int t = 0; t < T_COUNT; t++) if (!mod_cmd() && keyp(TOOL_KEY[t])) set_tool(t);
    if (keyp('[')) brush = max(1, brush - 1);
    if (keyp(']')) brush = min(3, brush + 1);
    int pan = (int)(240 * d);
    if (key('A') || key(KEY_LEFT))  camx += pan;
    if (key('D') || key(KEY_RIGHT)) camx -= pan;
    if (key('W') || key(KEY_UP))    camy += pan;
    if (key('S') || key(KEY_DOWN))  camy -= pan;
    if (mouse_wheel() != 0 && in_view()) {
        static const int Z[] = {4, 6, 8, 12, 16};
        int k = 0; while (k < 4 && Z[k] < ts) k++;
        k = mid(0, k + (mouse_wheel() > 0 ? 1 : -1), 4);
        zoom_at(Z[k]);
    }
    clamp_cam();

    // ---- panning (middle-drag, or space + left-drag)
    if (!panning && in_view() && (mouse_pressed(MOUSE_MIDDLE) || (key(KEY_SPACE) && mouse_pressed(MOUSE_LEFT)))) {
        panning = true; panmx = mx; panmy = my; pancx = camx; pancy = camy;
    }
    if (panning) {
        camx = pancx + mx - panmx; camy = pancy + my - panmy; clamp_cam();
        if (!mouse_down(MOUSE_MIDDLE) && !mouse_down(MOUSE_LEFT)) panning = false;
        return;
    }

    // ---- left column: tools, brush, undo
    for (int t = 0; t < T_COUNT; t++)
        if (point_in_box(mx, my, 1, tool_y(t), 18, 17)) {
            TIP("%s (%c)%s", TOOL_NAME[t], TOOL_KEY[t], t == T_RECT ? "  click again: filled" : t == T_PICKER ? "  or Alt-click" : "");
            if (mouse_pressed(MOUSE_LEFT)) set_tool(t);
        }
    for (int b = 0; b < 3; b++)
        if (point_in_box(mx, my, 1, brush_y(b), 18, 10)) {
            TIP("brush %dx%d  ( [ ] )", b + 1, b + 1);
            if (mouse_pressed(MOUSE_LEFT)) brush = b + 1;
        }
    if (point_in_box(mx, my, 1, UNDO_Y, 18, 17))      { TIP("undo (Cmd/Ctrl+Z)  %d steps", undo_n); if (mouse_pressed(MOUSE_LEFT)) undo(); }
    if (point_in_box(mx, my, 1, UNDO_Y + 18, 18, 17)) { TIP("redo (Cmd/Ctrl+Shift+Z)  %d steps", redo_n); if (mouse_pressed(MOUSE_LEFT)) redo(); }

    // ---- right panel: swatches, z slider
    for (int g = 0; g < 4; g++)
        for (int k = 0; GROUP[g][k]; k++) {
            int x, y; swatch_pos(g, k, &x, &y);
            if (point_in_box(mx, my, x, y, SW, SW)) {
                TIP("%s  (%s layer)", NK_PAINT[GROUP[g][k]].name, (const char *[]){"ground", "build", "plant"}[NK_PAINT[GROUP[g][k]].layer]);
                if (mouse_pressed(MOUSE_LEFT)) { mat = GROUP[g][k]; if (tool == T_ERASER || tool == T_PICKER) tool = T_PENCIL; }
            }
        }
    if (point_in_box(mx, my, PX, ZTOP + 8, 50, NK_Z * 14 + 4)) {
        tip = "level (Z down / X up)";
        if (mouse_pressed(MOUSE_LEFT)) zdrag = true;
    }
    if (zdrag) {
        zl = mid(0, (z_y(0) + 7 - my) / 14, NK_Z - 1);
        if (!mouse_down(MOUSE_LEFT)) zdrag = false;
    }

    // ---- the map
    int cx = cell_x(), cy = cell_y();
    if (stroke < 0 && in_view() && !zdrag) {
        int btn = mouse_pressed(MOUSE_LEFT) ? MOUSE_LEFT : mouse_pressed(MOUSE_RIGHT) ? MOUSE_RIGHT : -1;
        if (btn >= 0) {
            bool erase = btn == MOUSE_RIGHT || tool == T_ERASER;
            if (tool == T_PICKER || (mod_alt() && btn == MOUSE_LEFT)) {
                int p = nk_top(zl, cx, cy);
                if (p) { mat = p; if (tool == T_PICKER) tool = T_PENCIL; }
            } else if (tool == T_FILL) {
                begin_edit(); flood(cx, cy, erase);
            } else {
                stroke = btn; sx0 = lastx = cx; sy0 = lasty = cy;
                if (tool == T_PENCIL || tool == T_ERASER) { begin_edit(); stamp(cx, cy, erase); }
            }
        }
    }
    if (stroke >= 0) {
        bool erase = stroke == MOUSE_RIGHT || tool == T_ERASER;
        if (tool == T_PENCIL || tool == T_ERASER) {
            if (cx != lastx || cy != lasty) walk_line(lastx, lasty, cx, cy, erase, stamp);   // no gaps on fast drags
        }
        lastx = cx; lasty = cy;
        if (!mouse_down(stroke)) {
            if (tool == T_LINE) { begin_edit(); walk_line(sx0, sy0, cx, cy, erase, stamp); }
            if (tool == T_RECT) { begin_edit(); walk_rect(sx0, sy0, cx, cy, erase, brush > 1 ? stamp : apply); }
            stroke = -1;
        }
    }
}

// ---- draw -------------------------------------------------------------------------------------
static void button(int x, int y, int w, int h, bool on, bool hot) {
    rectfill(x, y, w, h, on ? CLR_DARK_BLUE : CLR_DARKER_BLUE);
    rect(x, y, w, h, on ? CLR_BLUE : hot ? CLR_INDIGO : CLR_DARKER_GREY);
}

static void draw_status(void) {
    rectfill(VX, SCREEN_H - 9, VW, 9, CLR_DARKER_BLUE);
    font(FONT_SMALL);
    if (tip) { print(tip, VX + 2, SCREEN_H - 7, CLR_LIGHT_YELLOW); font(FONT_NORMAL); return; }
    int cx = cell_x(), cy = cell_y();
    if (in_view() && nk_in(cx, cy)) {
        int x = print(str("(%d,%d) z%d ", cx, cy, zl), VX + 2, SCREEN_H - 7, CLR_INDIGO);
        bool any = false;
        for (int l = 0; l < NKL_COUNT; l++) {
            int p = nk_get(zl, cx, cy, l);
            if (!p) continue;
            x = print(str("%s%s", any ? "+ " : "", NK_PAINT[p].name), x, SCREEN_H - 7, CLR_WHITE) + 4;
            any = true;
        }
        if (!any) print(zl ? "open air (lower level shows through)" : "nothing", x, SCREEN_H - 7, CLR_DARK_GREY);
        for (int i = 0; i < nk_np && zl == 0; i++)
            if ((int)nk_people[i].x == cx && (int)nk_people[i].y == cy) {
                print(str("%s: %s", nk_people[i].name, nk_person_doing(i)), VX + 150, SCREEN_H - 7, CLR_PINK);
                break;
            }
    } else {
        print("left = draw, right = erase, wheel = zoom", VX + 2, SCREEN_H - 7, CLR_DARK_GREY);
    }
    font(FONT_NORMAL);
}

void draw(void) {
    camera(0, 0); pal_reset(); fillp_reset();
    cls(CLR_BROWNISH_BLACK);

    // ---- the map
    clip(VX, VY, VW, VH);
    int ox = VX + camx, oy = VY + camy;
    nk_draw_level(zl, ox, oy, ts);
    if (zl == 0) for (int i = 0; i < nk_np; i++) nk_person_draw(i, ox, oy, ts);
    int cx = cell_x(), cy = cell_y();
    if (stroke >= 0 && (tool == T_LINE || tool == T_RECT)) {
        bool erase = stroke == MOUSE_RIGHT;
        if (tool == T_LINE) walk_line(sx0, sy0, cx, cy, erase, ghost_cell);
        else walk_rect(sx0, sy0, cx, cy, erase, ghost_cell);
        if (blink(12)) {
            int ax = min(sx0, cx), ay = min(sy0, cy);
            rect(ox + ax * ts, oy + ay * ts, (abs(cx - sx0) + 1) * ts, (abs(cy - sy0) + 1) * ts, CLR_WHITE);
        }
    } else if (in_view() && !panning) {
        int lo = (tool == T_PENCIL || tool == T_ERASER || tool == T_LINE) ? -(brush - 1) / 2 : 0;
        int n  = (tool == T_PENCIL || tool == T_ERASER || tool == T_LINE) ? brush : 1;
        rect(ox + (cx + lo) * ts, oy + (cy + lo) * ts, n * ts, n * ts, tool == T_ERASER ? CLR_RED : CLR_WHITE);
    }
    clip(0, 0, 0, 0);
    rect(VX - 1, VY - 1, VW + 2, VH + 1, CLR_DARKER_GREY);

    // ---- top bar
    rectfill(0, 0, SCREEN_W, TOPH, CLR_DARKER_BLUE);
    font(FONT_SMALL);
    int x = print("DRAW", 3, 2, CLR_ORANGE);
    x = print(" instant", x, 2, CLR_DARK_GREY) + 6;
    x = print(TOOL_NAME[tool], x, 2, CLR_WHITE);
    if (tool == T_RECT) x = print(rect_filled ? " filled" : " outline", x, 2, CLR_LIGHT_GREY);
    if (tool != T_ERASER && tool != T_PICKER) { x = print("  with ", x, 2, CLR_DARK_GREY); x = print(NK_PAINT[mat].name, x, 2, CLR_LIGHT_YELLOW); }
    if (tool == T_PENCIL || tool == T_ERASER || tool == T_LINE) x = print(str("  %dx%d", brush, brush), x, 2, CLR_LIGHT_GREY);
    print(str("level z%d", zl), PX + 2, 2, CLR_BLUE);
    font(FONT_NORMAL);

    // ---- tool column
    int mx = mouse_x(), my = mouse_y();
    for (int t = 0; t < T_COUNT; t++) {
        bool hot = point_in_box(mx, my, 1, tool_y(t), 18, 17);
        button(1, tool_y(t), 18, 17, tool == t, hot);
        spr(t == T_RECT && rect_filled ? NKI_RECTFILL : TOOL_ICON[t], 2, tool_y(t) + 1);
    }
    for (int b = 0; b < 3; b++) {
        bool hot = point_in_box(mx, my, 1, brush_y(b), 18, 10);
        button(1, brush_y(b), 18, 10, brush == b + 1, hot);
        int s = b * 2 + 2;
        rectfill(10 - s / 2, brush_y(b) + 5 - s / 2, s, s, brush == b + 1 ? CLR_WHITE : CLR_LIGHT_GREY);
    }
    button(1, UNDO_Y, 18, 17, false, point_in_box(mx, my, 1, UNDO_Y, 18, 17));
    if (!undo_n) pal(CLR_WHITE, CLR_DARKER_GREY);
    spr(NKI_UNDO, 2, UNDO_Y + 1);
    pal_reset();
    button(1, UNDO_Y + 18, 18, 17, false, point_in_box(mx, my, 1, UNDO_Y + 18, 18, 17));
    if (!redo_n) pal(CLR_WHITE, CLR_DARKER_GREY);
    spr(NKI_REDO, 2, UNDO_Y + 19);
    pal_reset();

    // ---- swatches
    font(FONT_TINY);
    for (int g = 0; g < 4; g++) {
        int x0, y0; swatch_pos(g, 0, &x0, &y0);
        print(GROUP_NAME[g], PX + 2, y0 - 6, CLR_INDIGO);
        for (int k = 0; GROUP[g][k]; k++) {
            int p = GROUP[g][k], sx, sy; swatch_pos(g, k, &sx, &sy);
            if (NK_PAINT[p].layer == NKL_PLANT) nk_draw_paint(NKP_GRASS, sx, sy, SW, 3, 3);
            nk_draw_paint(p, sx, sy, SW, 3, 3 + k);
            bool hot = point_in_box(mx, my, sx, sy, SW, SW);
            if (p == mat) { rect(sx - 1, sy - 1, SW + 2, SW + 2, CLR_WHITE); rect(sx - 2, sy - 2, SW + 4, SW + 4, CLR_BLACK); }
            else if (hot) rect(sx - 1, sy - 1, SW + 2, SW + 2, CLR_INDIGO);
        }
    }

    // ---- z-level slider: a short vertical track, up = higher
    print("LEVEL", PX + 2, ZTOP + 2, CLR_INDIGO);
    line(PX + 8, z_y(NK_Z - 1) + 4, PX + 8, z_y(0) + 4, CLR_DARKER_GREY);
    static const char *ZN[NK_Z] = {"ground", "up", "roof"};
    for (int z = 0; z < NK_Z; z++) {
        int y = z_y(z);
        if (z == zl) { circfill(PX + 8, y + 4, 4, CLR_BLUE); circ(PX + 8, y + 4, 4, CLR_WHITE); }
        else circfill(PX + 8, y + 4, 2, CLR_DARK_GREY);
        print(str("z%d", z), PX + 15, y + 2, z == zl ? CLR_WHITE : CLR_DARK_GREY);
        print(ZN[z], PX + 25, y + 2, z == zl ? CLR_LIGHT_GREY : CLR_DARKER_GREY);
    }
    font(FONT_NORMAL);

    draw_status();

    // ---- pointer
    if (panning) cursor_draw(CUR_MOVE);
    else if (in_view() && !zdrag) cursor_draw_tint(CUR_CROSS, tool == T_ERASER ? CLR_RED : CLR_WHITE);
    else cursor_draw(CUR_ARROW);
}
