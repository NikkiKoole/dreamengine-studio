// nkbuild/camping.h — a 1999 Dutch CAMPING: pitches, tents and caravans, a sanitary block.
// NOT shelf (nk-build bench only). Reuses galerij.h / row.h placement helpers. Checks: norms.h nb_camp.
//
// A fenced field off the street. From the street (high y) inwards: the entrance zone (the reception
// with its little shop and the warden's back office on one side of the barrier, the car park on the
// other); a 3 m gravel MAIN ROAD up the middle; BANDS of pitches either side of it:
//
//   pitch row A (9 deep, its front on the lane) | LANE (3 m gravel) | pitch row B | hedge
//
// Pitches are 8 x 9 m, hedges (navkit CELL_BUSH) between them. In the hedge gaps at the pitch corners
// on the lane: a water TAP or an electricity POST (alternating, so every pitch has one of each; the
// first pitch by the road gets its tap on the verge). Each band has a SANITARY BLOCK in its first
// slot by the road. A pitch holds one household (campers: unitCamp) and one of:
//   TENT          one or two tents, a camping table with chairs, a camping stove, the car
//   CARAVAN       a touring caravan (walled, 3 x 6: bed, table, stove inside), the car, camp chairs
//   STACARAVAN    a mobile home (walled, 5 x 8: a bedroom and a living room)
// Everything is kept at least 1 m in from the hedges, so neighbours' tents and caravans have 3 m of
// open ground between them (the fire-spacing norm).
#ifndef NKBUILD_CAMPING_H
#define NKBUILD_CAMPING_H
#include "row.h"

enum { PITCH_TENT, PITCH_CARAVAN, PITCH_STACARAVAN };
typedef struct { int width, bands, mix; uint32_t seed; } CampLot;   // mix 0 tents, 1 mixed, 2 caravans
typedef struct { int x0, y0, x1, y1, front, kind, unit; } CampPitch;  // front: +1 = lane below, -1 = lane above
static CampPitch camp_pitch[128]; static int camp_npitch, camp_nsan;

// a small walled building (caravan / mobile home / sanitary block): walls, floor, room
static int camp_box(Prefab *p, int x0, int y0, int x1, int y1, int mat, int kind, int unit) {
    int r = pf_room(p, kind, unit, 0);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        if (x == x0 || x == x1 || y == y0 || y == y1) pf_wall(p, x, y, 0, mat);
        else pf_floor(p, x, y, 0, NK_MAT_PINE, r);
    }
    return r;
}

static void camp_pitch_fill(Prefab *p, NbRng *rg, CampPitch *P) {
    int u = P->unit, z = 0;
    int back = P->front > 0 ? P->y0 : P->y1, fwd = P->front;          // the back edge, and the way to the lane
    int people = p->unitPeople[u];
    if (P->kind == PITCH_TENT) {
        int tents = people > 2 ? 2 : 1;
        for (int i = 0; i < tents; i++) pf_thing(p, NB_FURN, NKP_FURN_TENT, P->x0 + 2 + i * 3, back + fwd * 1, z);
        row_table(p, rg, pf_at(p, P->x0 + 1, P->y0 + 1, z)->room, z, P->x0 + 1, P->front > 0 ? back + 3 : P->y0 + 2, P->x1 - 1, P->front > 0 ? P->y1 - 2 : back - 3, people < 4 ? people : 4);
        gal_place(p, rg, pf_at(p, P->x0 + 1, P->y0 + 1, z)->room, z, P->x0 + 1, P->y0 + 1, P->x1 - 1, P->y1 - 1, NB_FURN, NKP_FURN_CAMP_STOVE, PL_ANY, 0, 0);
        pf_thing(p, NB_FURN, NKP_FURN_CAR, P->x1 - 1, P->front > 0 ? P->y1 - 1 : P->y0 + 1, z);
    } else if (P->kind == PITCH_CARAVAN) {
        // a touring caravan along the depth: walls 3 wide x 6 long, door in its side facing the pitch
        int cx0 = P->x0 + 1, cy0 = P->front > 0 ? back + 1 : back - 6, cy1 = cy0 + 5;
        int r = camp_box(p, cx0, cy0, cx0 + 2, cy1, NK_MAT_IRON, RK_CARAVAN, u);
        int ix = cx0 + 1;
        pf_thing(p, NB_FURN, NK_FURN_DOUBLE_BED, ix, P->front > 0 ? cy0 + 1 : cy1 - 1, z);
        pf_thing(p, NB_FURN, NK_FURN_TABLE, ix, P->front > 0 ? cy0 + 2 : cy1 - 2, z);
        pf_thing(p, NB_WS, NK_WS_STOVE, ix, P->front > 0 ? cy1 - 1 : cy0 + 1, z);
        pf_door(p, cx0 + 2, P->front > 0 ? cy0 + 3 : cy1 - 3, z, u, 0);   // the door, into the free cell
        gal_window(p, cx0, cy0 + 2, z); gal_window(p, cx0 + 2, P->front > 0 ? cy0 + 1 : cy1 - 1, z);
        (void)r;
        pf_thing(p, NB_FURN, NKP_FURN_CAR, P->x1 - 1, P->front > 0 ? P->y1 - 1 : P->y0 + 1, z);
        int pr = pf_at(p, P->x1 - 2, P->y0 + 3, z)->room;
        for (int i = 0; i < (people < 2 ? people : 2); i++) gal_place(p, rg, pr, z, cx0 + 4, P->y0 + 1, P->x1 - 1, P->y1 - 1, NB_FURN, NK_FURN_CHAIR, PL_ANY, 0, 0);
    } else {
        // a mobile home: walls 5 wide x 8 long: a bedroom at the back, a living room on the lane side
        int cx0 = P->x0 + 1, cx1 = cx0 + 4, cy0 = P->front > 0 ? back + 1 : back - 8, cy1 = cy0 + 7;
        camp_box(p, cx0, cy0, cx1, cy1, NK_MAT_IRON, RK_LIVING, u);
        int bedY0 = P->front > 0 ? cy0 + 1 : cy1 - 2, bedY1 = bedY0 + 1, wallY = P->front > 0 ? cy0 + 3 : cy1 - 3;
        int bed = pf_room(p, RK_BEDROOM, u, z);
        for (int y = bedY0; y <= bedY1; y++) for (int x = cx0 + 1; x <= cx1 - 1; x++) pf_at(p, x, y, z)->room = bed;
        gal_hwall(p, cx0 + 1, cx1 - 1, wallY, z, NK_MAT_PINE); gal_door(p, cx0 + 2, wallY, z);
        int liv = pf_at(p, cx0 + 1, P->front > 0 ? cy1 - 1 : cy0 + 1, z)->room;
        int lvY0 = P->front > 0 ? wallY + 1 : cy0 + 1, lvY1 = P->front > 0 ? cy1 - 1 : wallY - 1;
        pf_door(p, cx0 + 2, P->front > 0 ? cy1 : cy0, z, u, 0);            // the front door, on the lane side
        gal_window(p, cx0 + 1, P->front > 0 ? cy1 : cy0, z); gal_window(p, cx1, (lvY0 + lvY1) / 2, z); gal_window(p, cx0, bedY0, z);
        gal_place(p, rg, bed, z, cx0 + 1, bedY0, cx1 - 1, bedY1, NB_FURN, people > 1 ? NK_FURN_DOUBLE_BED : NK_FURN_PLANK_BED, PL_WALL, 0, 0);
        if (people > 2) gal_place(p, rg, bed, z, cx0 + 1, bedY0, cx1 - 1, bedY1, NB_FURN, NK_FURN_PLANK_BED, PL_WALL, 0, 0);
        row_table(p, rg, liv, z, cx0 + 1, lvY0, cx1 - 1, lvY1, people < 2 ? people : 2);   // the table first: its chairs need the sides
        gal_place(p, rg, liv, z, cx0 + 1, lvY0, cx1 - 1, lvY1, NB_WS, NK_WS_STOVE, PL_WALL, 0, 0);
        if (people > 2) gal_place(p, rg, liv, z, cx0 + 1, lvY0, cx1 - 1, lvY1, NB_FURN, NK_FURN_SOFA, PL_WALL, 0, 0);   // a sofa bed
    }
}

static void camping_build(Prefab *p, const CampLot *L) {
    NbRng rng = { L->seed * 1103515245u + 12345 }; NbRng *rg = &rng;
    const int PD = 9, BAND = PD + 3 + PD + 1;
    int nb = L->bands < 1 ? 1 : L->bands > 2 ? 2 : L->bands;
    int W = L->width < 48 ? 48 : L->width > NB_W ? NB_W : L->width;
    int yTop = 2, yEnt = yTop + nb * BAND, yFence = yEnt + 8, H = yFence + 4;
    pf_clear(p, W, H, 2);
    gal_nunits = 0; gal_misfit = 0; memset(gal_misfit_by, 0, sizeof gal_misfit_by);
    camp_npitch = 0; camp_nsan = 0;
    const int z = 0, mWood = NK_MAT_PINE;
    // VARIATION: the pitches' width (8-10 m), where the main road runs across the field, mirrored
    // (the reception on either side of the road)
    nb_gen_reset();
    int PW = 8 + nb_pick(rg, 3), roadAt = nb_pick(rg, 3), mirror = nb_pick(rg, 2);
    int cx = roadAt == 1 ? W / 3 : roadAt == 2 ? 2 * W / 3 : W / 2;
    if (cx < 18) cx = 18; if (cx > W - 18) cx = W - 18;
    NB_GEN("pitches %d m wide, the road %s, reception %s of the road", PW, cx < W / 2 - 2 ? (mirror ? "right of centre" : "left of centre") : cx > W / 2 + 2 ? (mirror ? "left of centre" : "right of centre") : "central", mirror ? "right" : "left");
    int biz = ++p->nunit; p->unitPeople[biz] = 0; p->unitShop[biz] = SHOP_CAMPING + 1;
    // the fence round the field, the entrance gap on the street
    gal_hwall(p, 1, W - 2, 1, z, mWood); gal_hwall(p, 1, W - 2, yFence, z, mWood);
    gal_vwall(p, 1, 1, yFence, z, mWood); gal_vwall(p, W - 2, 1, yFence, z, mWood);
    for (int x = cx - 1; x <= cx + 1; x++) { NbCell *c = pf_at(p, x, yFence, z); c->cell = NK_CELL_AIR; }
    // the main road: gravel, 3 wide, from the entrance up to the last band
    for (int y = yTop; y <= yFence; y++) for (int x = cx - 1; x <= cx + 1; x++) pf_floor(p, x, y, z, NK_MAT_GRAVEL, 0);
    // ---- bands of pitches ----
    for (int b = 0; b < nb; b++) {
        int yb = yTop + b * BAND, laneY = yb + PD;
        int lx0 = cx, lx1 = cx;
        for (int side = -1; side <= 1; side += 2) for (int i = 0; ; i++) {
            int x0, x1;
            if (side < 0) { x1 = cx - 3 - i * (PW + 1); x0 = x1 - PW + 1; if (x0 < 3) break; }
            else          { x0 = cx + 3 + i * (PW + 1); x1 = x0 + PW - 1; if (x1 > W - 4) break; }
            if (x0 < lx0) lx0 = x0; if (x1 > lx1) lx1 = x1;
            int hx = side < 0 ? x0 - 1 : x1 + 1;                       // the hedge on the far side of this slot
            for (int row = 0; row < 2; row++) {
                int y0 = row == 0 ? yb : laneY + 3, y1 = y0 + PD - 1, front = row == 0 ? 1 : -1;
                int edge = front > 0 ? y1 : y0;                          // the cell row on the lane
                for (int y = y0; y <= y1; y++) pf_set(p, hx, y, z, NK_CELL_BUSH, 0);
                // the hedge gap at the lane: a tap or a power post, alternating along the lane
                pf_set(p, hx, edge, z, NK_CELL_AIR, 0);
                pf_thing(p, NB_FURN, ((i + row) & 1) ? NK_FURN_TAP : NKP_FURN_POWER_POST, hx, edge, z);
                if (i == 0) {   // the first slot by the road: its own tap and post on the verge
                    int vx = side < 0 ? x1 + 1 : x0 - 1;
                    pf_thing(p, NB_FURN, ((i + row) & 1) ? NKP_FURN_POWER_POST : NK_FURN_TAP, vx, edge, z);
                }
                if (i == 0 && row == 1 && side > 0) {   // the sanitary block takes the first slot on the right, row B
                    int r = camp_box(p, x0, y0, x1, y1, NK_MAT_BRICK, RK_SANITARY, biz);
                    p->room[r].pub = 1;
                    pf_door(p, x0 + 3, y0, z, 0, 0); pf_door(p, x0 + 4, y0, z, 0, 0);   // open doors on the lane
                    gal_window(p, x1, y0 + 3, z); gal_window(p, x0, y0 + 5, z);
                    for (int k = 0; k < 4; k++) gal_place(p, rg, r, z, x0 + 1, y0 + 1, x1 - 1, y1 - 1, NB_FURN, NK_FURN_TOILET, PL_WALL, 0, 0);
                    for (int k = 0; k < 3; k++) gal_place(p, rg, r, z, x0 + 1, y0 + 1, x1 - 1, y1 - 1, NB_FURN, NKP_FURN_SHOWER, PL_WALL, 0, 0);
                    for (int k = 0; k < 2; k++) gal_place(p, rg, r, z, x0 + 1, y0 + 1, x1 - 1, y1 - 1, NB_FURN, NK_FURN_SINK, PL_WALL, 0, 0);
                    camp_nsan++;
                    continue;
                }
                if (camp_npitch >= 128) continue;
                CampPitch *P = &camp_pitch[camp_npitch++];
                P->x0 = x0; P->y0 = y0; P->x1 = x1; P->y1 = y1; P->front = front;
                int rr = nb_rnd(rg, 10);
                P->kind = L->mix == 0 ? (rr < 8 ? PITCH_TENT : PITCH_CARAVAN) : L->mix == 2 ? (rr < 5 ? PITCH_CARAVAN : PITCH_STACARAVAN)
                        : (rr < 4 ? PITCH_TENT : rr < 7 ? PITCH_CARAVAN : PITCH_STACARAVAN);
                P->unit = ++p->nunit;
                p->unitCamp[P->unit] = 1;
                p->unitPeople[P->unit] = P->kind == PITCH_STACARAVAN ? 2 + nb_rnd(rg, 2) : P->kind == PITCH_CARAVAN ? 2 : 2 + nb_rnd(rg, 3);
                int pr = pf_room(p, RK_PITCH, P->unit, z);
                for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) pf_at(p, x, y, z)->room = pr;
                camp_pitch_fill(p, rg, P);
            }
        }
        // the lane between the two rows, gravel, joined to the main road
        for (int y = laneY; y <= laneY + 2; y++) for (int x = lx0; x <= lx1; x++) if (x < cx - 1 || x > cx + 1) pf_floor(p, x, y, z, NK_MAT_GRAVEL, 0);
        // the hedge behind row B (between this band and the next)
        int hy = laneY + 3 + PD;
        if (b < nb - 1) for (int x = lx0 - 1; x <= lx1 + 1; x++) if (x < cx - 1 || x > cx + 1) pf_set(p, x, hy, z, NK_CELL_BUSH, 0);
    }
    // ---- the entrance zone: the reception on the fence line left of the road, the car park right ----
    // reception rows ry0..ry1 (its street wall IS the fence); inside, left block: the warden's office at
    // the back, the stockroom and wc on the street side (the stock door opens on the pavement); right:
    // the shop with the counter and till, its door on the road (open in office hours)
    int ry0 = yEnt + 1, ry1 = yFence, rx1 = cx - 3, rx0 = rx1 - 11;
    if (rx0 < 3) rx0 = 3;
    int rec = camp_box(p, rx0, ry0, rx1, ry1, NK_MAT_BRICK, RK_SHOP, biz);
    p->room[rec].pub = 1;
    int officeX = rx0 + 6;
    int off = pf_room(p, RK_OFFICE, biz, z), stock = pf_room(p, RK_STOCK, biz, z), wc = pf_room(p, RK_WC, biz, z);
    for (int y = ry0 + 1; y <= ry1 - 1; y++) for (int x = rx0 + 1; x < officeX; x++)
        pf_at(p, x, y, z)->room = y <= ry0 + 3 ? off : x <= rx0 + 2 ? wc : stock;
    gal_vwall(p, officeX, ry0 + 1, ry1 - 1, z, NK_MAT_BRICK); pf_door(p, officeX, ry0 + 2, z, biz, 0);    // shop -> office: staff
    gal_hwall(p, rx0 + 1, officeX - 1, ry0 + 4, z, NK_MAT_BRICK); gal_door(p, rx0 + 4, ry0 + 4, z);         // office -> stock
    gal_vwall(p, rx0 + 3, ry0 + 5, ry1 - 1, z, NK_MAT_BRICK); gal_door(p, rx0 + 3, ry0 + 6, z);             // stock -> wc
    pf_door(p, rx1, ry0 + 3, z, biz, 1);                        // the reception's door, on the road, open in office hours
    pf_door(p, rx0 + 5, ry1, z, biz, 0);                        // the stock door, on the pavement: deliveries
    gal_window(p, rx1, ry0 + 5, z); gal_window(p, rx0 + 8, ry1, z); gal_window(p, rx0 + 2, ry0, z);
    pf_thing(p, NB_WS, NK_WS_COUNTER, rx1 - 2, ry0 + 2, z); pf_thing(p, NB_FURN, NK_FURN_TILL, rx1 - 2, ry0 + 3, z);
    pf_thing(p, NB_FURN, NK_FURN_SHELF, officeX + 1, ry0 + 1, z); pf_thing(p, NB_FURN, NK_FURN_SHELF, officeX + 2, ry0 + 1, z);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ officeX + 1, ry0 + 1, z, 2, 1 };
    row_table(p, rg, off, z, rx0 + 1, ry0 + 1, officeX - 1, ry0 + 3, 2);
    pf_thing(p, NB_FURN, NK_FURN_TOILET, rx0 + 1, ry1 - 1, z); pf_thing(p, NB_FURN, NK_FURN_SINK, rx0 + 2, ry1 - 1, z);
    if (p->npile < NB_MAXPILE) p->pile[p->npile++] = (NbPile){ rx0 + 4, ry0 + 5, z, 2, 2 };
    // the car park on the other side of the road
    for (int x = cx + 4; x < W - 4 && x < cx + 20; x += 2) pf_thing(p, NB_FURN, NKP_FURN_CAR, x, yEnt + 2, z);
    p->entX = cx; p->entY = yFence + 1;
    if (mirror) { gal_mirror_x(p); for (int i = 0; i < camp_npitch; i++) { int a = p->w - 1 - camp_pitch[i].x1; camp_pitch[i].x1 = p->w - 1 - camp_pitch[i].x0; camp_pitch[i].x0 = a; } }
    pf_roof_indoor(p, NK_MAT_PINE);
    pf_finish(p);
}
#endif
