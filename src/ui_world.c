#include "ui.h"

int selPawns[64], nSelPawns, selItem = -1, selBld = -1, selZone = -1, selPlant = -1, selTile = -1;
extern int fmResultKind, fmResultCode, fmResultArg;

static int dragging, dragStart = -1, dragButton;
static Vector2 dragScreen0;
static int boxSel;
static int lastClickTile = -1;
static float lastClickT;

int pawn_selected(int i) {
    for (int k = 0; k < nSelPawns; k++)
        if (selPawns[k] == i) return 1;
    return 0;
}
int first_selected(void) { return nSelPawns ? selPawns[0] : -1; }

void ui_clear_selection(void) {
    nSelPawns = 0;
    selItem = selBld = selZone = selPlant = selTile = -1;
}
void ui_select_pawn(int i) {
    ui_clear_selection();
    selPawns[0] = i;
    nSelPawns = 1;
}

void sel_pawns_clean(void) {
    int k = 0;
    for (int i = 0; i < nSelPawns; i++) {
        Pawn *p = &G->pawns[selPawns[i]];
        if (p->used && !p->dead) selPawns[k++] = selPawns[i];
    }
    nSelPawns = k;
    if (selItem >= 0 && (!G->items[selItem].used || (G->items[selItem].tile < 0))) selItem = -1;
    if (selBld >= 0 && !G->blds[selBld].used) selBld = -1;
    if (selZone >= 0 && !G->zones[selZone].used) selZone = -1;
    if (selPlant >= 0 && !G->plant[selPlant]) selPlant = -1;
}

void ui_jump(int tile) {
    if (tile < 0 || tile >= G->W * G->H) return;
    CAM.target = (Vector2){TX(tile) + 0.5f, TY(tile) + 0.5f};
}

static int mouse_tile(Camera2D cam) {
    Vector2 w = GetScreenToWorld2D(GetMousePosition(), cam);
    int x = (int)floorf(w.x), y = (int)floorf(w.y);
    if (!INB(x, y)) return -1;
    return IDX(x, y);
}

static int pawn_at_point(Vector2 w, int colonistFirst) {
    int best = -1;
    float bd = 0.7f;
    for (int pass = 0; pass < 2 && best < 0; pass++)
        for (int i = 0; i < MAXPAWN; i++) {
            Pawn *p = &G->pawns[i];
            if (!p->used || p->dead || p->carried) continue;
            if (G->fog[pawn_tile(p)]) continue;
            if (colonistFirst && pass == 0 && !pawn_is_colonist(p)) continue;
            float dx = w.x - p->fx, dy = w.y - (p->fy - 0.2f);
            float d = sqrtf(dx * dx + dy * dy * 0.8f);
            if (d < bd) { bd = d; best = i; }
        }
    return best;
}

typedef struct { int kind, idx; } SelThing;
static int things_at(int t, Vector2 w, SelThing *out) {
    int n = 0;
    for (int i = 0; i < MAXPAWN && n < 8; i++) {
        Pawn *p = &G->pawns[i];
        if (!p->used || p->dead || p->carried) continue;
        float dx = w.x - p->fx, dy = w.y - p->fy + 0.15f;
        if (pawn_tile(p) == t || dx * dx + dy * dy < 0.25f) out[n++] = (SelThing){0, i};
    }
    int it = G->itemAt[t] - 1;
    if (it >= 0) out[n++] = (SelThing){1, it};
    int b = G->bldAt[t] - 1;
    if (b >= 0) out[n++] = (SelThing){2, b};
    if (G->plant[t]) out[n++] = (SelThing){3, t};
    if (G->zone[t]) out[n++] = (SelThing){4, G->zone[t] - 1};
    return n;
}

static int current_sel_matches(SelThing s) {
    switch (s.kind) {
    case 0: return nSelPawns == 1 && selPawns[0] == s.idx;
    case 1: return selItem == s.idx;
    case 2: return selBld == s.idx;
    case 3: return selPlant == s.idx;
    case 4: return selZone == s.idx;
    }
    return 0;
}

static void select_thing(SelThing s) {
    ui_clear_selection();
    switch (s.kind) {
    case 0: selPawns[0] = s.idx; nSelPawns = 1; break;
    case 1: selItem = s.idx; break;
    case 2: selBld = s.idx; break;
    case 3: selPlant = s.idx; break;
    case 4: selZone = s.idx; break;
    }
}

static void click_select(int t, Vector2 w, int shift) {
    if (t < 0 || G->fog[t]) { ui_clear_selection(); return; }
    if (shift) {
        int pi = pawn_at_point(w, 1);
        if (pi >= 0) {
            if (pawn_selected(pi)) {
                for (int k = 0; k < nSelPawns; k++)
                    if (selPawns[k] == pi) { selPawns[k] = selPawns[--nSelPawns]; break; }
            } else if (nSelPawns < 64) {
                selItem = selBld = selZone = selPlant = -1;
                selPawns[nSelPawns++] = pi;
            }
            return;
        }
    }
    SelThing th[16];
    int n = things_at(t, w, th);
    int pi = pawn_at_point(w, 1);
    if (pi >= 0) {
        int found = 0;
        for (int k = 0; k < n; k++)
            if (th[k].kind == 0 && th[k].idx == pi) found = 1;
        if (!found && n < 16) {
            memmove(&th[1], &th[0], sizeof(SelThing) * n);
            th[0] = (SelThing){0, pi};
            n++;
        } else if (found) {
            for (int k = 0; k < n; k++)
                if (th[k].kind == 0 && th[k].idx == pi) {
                    SelThing tmp = th[0];
                    th[0] = th[k];
                    th[k] = tmp;
                    break;
                }
        }
    }
    if (!n) { ui_clear_selection(); selTile = t; return; }
    int cur = -1;
    for (int k = 0; k < n; k++)
        if (current_sel_matches(th[k])) cur = k;
    select_thing(th[(cur + 1) % n]);
    if (th[(cur + 1) % n].kind == 0 && realTime - lastClickT < 0.35f && lastClickTile == t) {
        Pawn *p = &G->pawns[th[(cur + 1) % n].idx];
        nSelPawns = 0;
        for (int i = 0; i < MAXPAWN && nSelPawns < 64; i++) {
            Pawn *q = &G->pawns[i];
            if (!q->used || q->dead || q->carried) continue;
            if (q->kind != p->kind || q->faction != p->faction || (q->kind == KND_ANIMAL && q->species != p->species)) continue;
            Vector2 sp = GetWorldToScreen2D((Vector2){q->fx, q->fy}, CAM);
            if (sp.x < 0 || sp.y < 0 || sp.x > SW || sp.y > SH) continue;
            selPawns[nSelPawns++] = i;
        }
    }
    lastClickT = realTime;
    lastClickTile = t;
}

static void box_select(Vector2 a, Vector2 b) {
    Vector2 w0 = GetScreenToWorld2D(a, CAM), w1 = GetScreenToWorld2D(b, CAM);
    float x0 = fminf(w0.x, w1.x), x1 = fmaxf(w0.x, w1.x), y0 = fminf(w0.y, w1.y), y1 = fmaxf(w0.y, w1.y);
    ui_clear_selection();
    for (int pass = 0; pass < 3 && !nSelPawns; pass++)
        for (int i = 0; i < MAXPAWN && nSelPawns < 64; i++) {
            Pawn *p = &G->pawns[i];
            if (!p->used || p->dead || p->carried || G->fog[pawn_tile(p)]) continue;
            if (pass == 0 && !pawn_is_colonist(p)) continue;
            if (pass == 1 && !(p->faction == FAC_PLAYER && p->kind == KND_ANIMAL)) continue;
            if (p->fx >= x0 && p->fx <= x1 && p->fy >= y0 && p->fy <= y1) selPawns[nSelPawns++] = i;
        }
}

static void tile_rect(int a, int b, int *x0, int *y0, int *x1, int *y1) {
    *x0 = TX(a) < TX(b) ? TX(a) : TX(b);
    *x1 = TX(a) > TX(b) ? TX(a) : TX(b);
    *y0 = TY(a) < TY(b) ? TY(a) : TY(b);
    *y1 = TY(a) > TY(b) ? TY(a) : TY(b);
}

static int is_line_def(int def) { return def == BD_WALL || def == BD_SANDBAGS || def == BD_CONDUIT; }

static int drag_tiles(int a, int b, int def, int *out, int max) {
    int n = 0;
    int x0, y0, x1, y1;
    tile_rect(a, b, &x0, &y0, &x1, &y1);
    if (toolMode == TOOL_BUILD && def == BD_CONDUIT) {
        int ax = TX(a), ay = TY(a), bx = TX(b), by = TY(b);
        int sx = bx > ax ? 1 : -1, sy = by > ay ? 1 : -1;
        for (int x = ax;; x += sx) {
            if (n < max) out[n++] = IDX(x, ay);
            if (x == bx) break;
        }
        for (int y = ay + sy; ay != by; y += sy) {
            if (n < max) out[n++] = IDX(bx, y);
            if (y == by) break;
        }
        return n;
    }
    if (toolMode == TOOL_BUILD && is_line_def(def)) {
        if (x1 - x0 == 0 || y1 - y0 == 0) {
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++)
                    if (n < max) out[n++] = IDX(x, y);
        } else {
            for (int x = x0; x <= x1; x++) {
                if (n < max) out[n++] = IDX(x, y0);
                if (n < max) out[n++] = IDX(x, y1);
            }
            for (int y = y0 + 1; y < y1; y++) {
                if (n < max) out[n++] = IDX(x0, y);
                if (n < max) out[n++] = IDX(x1, y);
            }
        }
        return n;
    }
    if (toolMode == TOOL_BUILD) {
        int w, h;
        bld_footprint(def, toolRot, &w, &h);
        if (w == 1 && h == 1) {
            if (x1 - x0 >= y1 - y0)
                for (int x = x0; x <= x1; x++) { if (n < max) out[n++] = IDX(x, TY(a)); }
            else
                for (int y = y0; y <= y1; y++) { if (n < max) out[n++] = IDX(TX(a), y); }
        } else out[n++] = b;
        return n;
    }
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++)
            if (n < max) out[n++] = IDX(x, y);
    return n;
}

static void place_origin(int def, int rot, int t, int *ox, int *oy) {
    int w, h;
    bld_footprint(def, rot, &w, &h);
    *ox = TX(t) - (w - 1) / 2;
    *oy = TY(t) - (h - 1) / 2;
}

static int build_valid(int def, int t, int rot) {
    int ox, oy;
    place_origin(def, rot, t, &ox, &oy);
    if (!bld_can_place(def, ox, oy, rot, 1)) return 0;
    int w, h;
    bld_footprint(def, rot, &w, &h);
    if (def == BD_DOOR || def == BD_AUTODOOR) {
        if (G->terrain[t] == TR_DEEP) return 0;
    }
    if (def == BD_COOLER || def == BD_VENT) {
        int b = G->bldAt[t] - 1;
        (void)b;
    }
    if (BLDS[def].flags & (BF_BENCH | BF_JOY)) {
        Bld tmp;
        memset(&tmp, 0, sizeof tmp);
        tmp.def = (uint8_t)def;
        tmp.rot = (uint8_t)rot;
        tmp.x = (int16_t)ox;
        tmp.y = (int16_t)oy;
        tmp.w = (int16_t)w;
        tmp.h = (int16_t)h;
        int it = bld_interact_tile(&tmp);
        if (it >= 0 && (G->rock[it] || map_is_wall(it))) return 0;
    }
    return 1;
}

static void do_build(int def, int stuff, int t, int rot) {
    if (!build_valid(def, t, rot)) return;
    int ox, oy;
    place_origin(def, rot, t, &ox, &oy);
    int st = G->godMode ? BS_DONE : BS_BLUEPRINT;
    bld_create(def, (BLDS[def].flags & BF_STUFF) ? stuff : 0, ox, oy, rot, st, FAC_PLAYER);
    if (G->godMode && def != BD_CONDUIT) {
        int b = G->bldAt[IDX(ox, oy)] - 1;
        if (b >= 0 && (BLDS[def].flags & BF_FUEL)) G->blds[b].fuel = BLDS[def].fuelCap;
    }
}

static int floor_valid(int f, int t) {
    if (G->rock[t] || G->fog[t]) return 0;
    if (G->floor[t] == f) return 0;
    if (f == FL_SMOOTH) return G->terrain[t] == TR_ROUGH && !G->floor[t];
    if (f == FL_BRIDGE) return (G->terrain[t] == TR_SHALLOW || G->terrain[t] == TR_DEEP || G->terrain[t] == TR_MARSH || G->terrain[t] == TR_MUD) && !G->bldAt[t];
    if (G->terrain[t] == TR_DEEP || G->terrain[t] == TR_SHALLOW) return G->floor[t] == FL_BRIDGE ? 0 : 0;
    if (G->terrain[t] == TR_MARSH) return 0;
    int b = G->bldAt[t] - 1;
    if (b >= 0 && (BLDS[G->blds[b].def].flags & BF_WALL)) return 0;
    return 1;
}

static void cancel_at(int t) {
    G->desig[t] = 0;
    G->plantFlags[t] &= (uint8_t)~(PF_CUT | PF_HARVEST);
    if (G->fbDef[t]) {
        int f = G->fbDef[t];
        int cd = FLOOR_COST_ITEM[f];
        if (cd < 0) cd = stuff_item(G->fbStuff[t]);
        if (G->fbHave[t] && cd > 0) item_spawn_near(cd, G->fbHave[t], t, 0, 0);
        G->fbDef[t] = 0;
        G->fbHave[t] = 0;
        G->fbWork[t] = 0;
    }
    if (G->conduit[t] >= 2) {
        if (G->conduit[t] == 3) item_spawn_near(IT_STEEL, 1, t, 0, 0);
        G->conduit[t] = 0;
    }
    G->area[t] &= (uint8_t)~(AREA_ROOF | AREA_NOROOF);
    int b = G->bldAt[t] - 1;
    if (b >= 0) {
        Bld *B = &G->blds[b];
        if (B->faction == FAC_PLAYER && B->state != BS_DONE) bld_destroy(b, 1, 0);
        else B->decon = 0;
    }
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (p->used && !p->dead && pawn_tile(p) == t) p->pdesig = PD_NONE;
    }
}

static void apply_order(int ord, int t) {
    if (G->fog[t] && ord != ORD_CANCEL) return;
    switch (ord) {
    case ORD_MINE:
        if (G->rock[t]) G->desig[t] = DS_MINE;
        break;
    case ORD_CHOP:
        if (G->plant[t] && PLANTS[G->plant[t]].kind == PK_TREE) G->plantFlags[t] |= PF_CUT;
        break;
    case ORD_HARVEST:
        if (G->plant[t] && PLANTS[G->plant[t]].harvestItem && G->growth[t] >= 0.95f) G->plantFlags[t] |= PF_HARVEST;
        break;
    case ORD_CUT:
        if (G->plant[t]) G->plantFlags[t] |= PF_CUT;
        break;
    case ORD_DECON: {
        int b = G->bldAt[t] - 1;
        if (b >= 0) {
            Bld *B = &G->blds[b];
            if (B->state != BS_DONE && B->faction == FAC_PLAYER) bld_destroy(b, 1, 0);
            else if (B->faction == FAC_PLAYER || B->faction >= FAC_COUNT) {
                if (G->godMode) bld_destroy(b, 1, 0);
                else B->decon = 1;
            }
        } else if (G->conduit[t] == 1) {
            G->conduit[t] = 0;
            powerDirty = 1;
            item_spawn_near(IT_STEEL, 1, t, 0, 0);
        } else if (G->conduit[t] >= 2) G->conduit[t] = 0;
        break;
    }
    case ORD_CANCEL: cancel_at(t); break;
    case ORD_FORBID:
    case ORD_ALLOW: {
        int it = G->itemAt[t] - 1;
        if (it >= 0) G->items[it].forbidden = ord == ORD_FORBID;
        break;
    }
    case ORD_SMOOTH:
        if (G->terrain[t] == TR_ROUGH && !G->floor[t] && !G->rock[t] && !G->fbDef[t]) {
            G->fbDef[t] = FL_SMOOTH;
            G->fbHave[t] = 0;
            G->fbWork[t] = 0;
        }
        break;
    }
}

static void apply_pawn_order(int ord, int x0, int y0, int x1, int y1) {
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!p->used || p->dead || p->kind != KND_ANIMAL) continue;
        if (p->x < x0 || p->x > x1 || p->y < y0 || p->y > y1 || G->fog[pawn_tile(p)]) continue;
        if (ord == ORD_HUNT && !p->tame && p->faction == FAC_WILD) p->pdesig = PD_HUNT;
        if (ord == ORD_TAME && !p->tame && p->faction == FAC_WILD) p->pdesig = PD_TAME;
        if (ord == ORD_SLAUGHTER && p->tame && p->faction == FAC_PLAYER) p->pdesig = PD_SLAUGHTER;
        if (ord == ORD_CANCEL) p->pdesig = PD_NONE;
    }
}

static int zone_tile_ok(int type, int t) {
    if (G->rock[t] || G->fog[t]) return 0;
    if (G->terrain[t] == TR_DEEP) return 0;
    int b = G->bldAt[t] - 1;
    if (b >= 0 && (BLDS[G->blds[b].def].flags & (BF_IMPASS | BF_WALL | BF_DOOR))) return 0;
    if (type == ZN_GROW) {
        if (G->floor[t] || map_fertility(t) < 0.05f || G->terrain[t] == TR_SHALLOW || G->terrain[t] == TR_MARSH) return 0;
        if (b >= 0) return 0;
    } else if (G->terrain[t] == TR_SHALLOW) return 0;
    return 1;
}

static void apply_zone(int zt, int a, int b) {
    int x0, y0, x1, y1;
    tile_rect(a, b, &x0, &y0, &x1, &y1);
    if (zt == ZT_DELETE) {
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) G->zone[IDX(x, y)] = 0;
    } else {
        int type = zt == ZT_STOCK ? ZN_STOCK : zt == ZT_DUMP ? ZN_DUMP : ZN_GROW;
        int z = -1;
        int sz = G->zone[a] - 1;
        if (sz >= 0 && G->zones[sz].used && G->zones[sz].type == type) z = sz;
        if (z < 0 && selZone >= 0 && G->zones[selZone].used && G->zones[selZone].type == type) {
            for (int y = y0 - 1; y <= y1 + 1 && z < 0; y++)
                for (int x = x0 - 1; x <= x1 + 1; x++)
                    if (INB(x, y) && G->zone[IDX(x, y)] == selZone + 1) { z = selZone; break; }
        }
        int any = 0;
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                int t = IDX(x, y);
                if (zone_tile_ok(type, t) && G->zone[t] == 0) any = 1;
            }
        if (!any) { sfx_play(SFX_ERROR, 0.6f, 1); return; }
        if (z < 0) z = zone_create(type);
        if (z < 0) { message_add("Too many zones.", C_BAD); return; }
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                int t = IDX(x, y);
                if (zone_tile_ok(type, t) && (G->zone[t] == 0)) G->zone[t] = (uint8_t)(z + 1);
            }
        selZone = z;
        nSelPawns = 0;
        selItem = selBld = selPlant = -1;
    }
    for (int z = 0; z < MAXZONE; z++) {
        if (!G->zones[z].used) continue;
        G->zones[z].cells = 0;
    }
    int N = G->W * G->H;
    for (int t = 0; t < N; t++)
        if (G->zone[t]) G->zones[G->zone[t] - 1].cells++;
    for (int z = 0; z < MAXZONE; z++)
        if (G->zones[z].used && G->zones[z].cells == 0) zone_delete(z);
    things_store_dirty();
    work_invalidate();
}

static void apply_area(int at, int a, int b) {
    int x0, y0, x1, y1;
    tile_rect(a, b, &x0, &y0, &x1, &y1);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int t = IDX(x, y);
            uint8_t *A = &G->area[t];
            switch (at) {
            case AT_HOME_ADD: *A |= AREA_HOME; break;
            case AT_HOME_DEL: *A &= (uint8_t)~AREA_HOME; break;
            case AT_ROOF: *A = (uint8_t)((*A | AREA_ROOF) & ~AREA_NOROOF); break;
            case AT_NOROOF: *A = (uint8_t)((*A | AREA_NOROOF) & ~AREA_ROOF); break;
            case AT_ROOF_DEL: *A &= (uint8_t)~(AREA_ROOF | AREA_NOROOF); break;
            case AT_A1: *A |= AREA_A1; break;
            case AT_A2: *A |= AREA_A2; break;
            case AT_A3: *A |= AREA_A3; break;
            case AT_A_DEL: *A &= (uint8_t)~(AREA_A1 | AREA_A2 | AREA_A3); break;
            }
        }
    work_invalidate();
}

static void issue_drafted_move(int t) {
    int n = 0;
    for (int k = 0; k < nSelPawns; k++) {
        Pawn *p = &G->pawns[selPawns[k]];
        if (!pawn_is_colonist(p) || !p->drafted || p->downed) continue;
        int dest = t;
        if (n > 0) {
            static const int ox[] = {0, 1, -1, 0, 0, 1, -1, 1, -1, 2, -2, 0, 0, 2, -2};
            static const int oy[] = {0, 0, 0, 1, -1, 1, 1, -1, -1, 0, 0, 2, -2, 1, -1};
            int x = TX(t) + ox[n % 15], y = TY(t) + oy[n % 15];
            if (INB(x, y) && map_standable(IDX(x, y))) dest = IDX(x, y);
            else dest = map_nearest_free(t, 0, 4);
        }
        if (dest < 0) dest = t;
        ai_force_option(p, dest, OPT_GOTO);
        n++;
    }
    if (n) {
        mote_add(4, TX(t) + 0.5f, TY(t) + 0.3f, "", WHITE);
        sfx_play(SFX_CLICK, 0.7f, 0.9f);
    }
}

static void right_click_world(int t, Vector2 w) {
    if (t < 0 || G->fog[t]) return;
    int drafted = 0, cols = 0;
    for (int k = 0; k < nSelPawns; k++) {
        Pawn *p = &G->pawns[selPawns[k]];
        if (!pawn_is_colonist(p)) continue;
        cols++;
        if (p->drafted) drafted++;
    }
    if (!cols) return;
    int enemy = pawn_at_point(w, 0);
    if (drafted) {
        if (enemy >= 0) {
            Pawn *e = &G->pawns[enemy];
            int any = 0;
            for (int k = 0; k < nSelPawns; k++) {
                Pawn *p = &G->pawns[selPawns[k]];
                if (!pawn_is_colonist(p) || !p->drafted) continue;
                if (pawn_hostile_to(p, e) || (e->kind == KND_ANIMAL && !e->tame)) {
                    ai_force_option(p, pawn_tile(e), OPT_ATTACK);
                    if (p->job.type == JB_ATTACK) p->job.thA = enemy, p->target = (int16_t)enemy;
                    any = 1;
                }
            }
            if (any) return;
        }
        if (nSelPawns == 1 || drafted > 1) {
            if (drafted == 1 && nSelPawns == 1) {
                Pawn *p = &G->pawns[selPawns[0]];
                char labels[16][64];
                int types[16];
                int n = ai_float_options(p, t, labels, types, 16);
                if (n > 1) {
                    int codes[16];
                    for (int i = 0; i < n; i++) codes[i] = types[i];
                    ui_float_menu_open((const char(*)[64])labels, codes, n, 0, t);
                    return;
                }
            }
            issue_drafted_move(t);
            return;
        }
    }
    if (cols == 1 || nSelPawns == 1) {
        Pawn *p = &G->pawns[selPawns[0]];
        if (!pawn_is_colonist(p)) return;
        char labels[16][64];
        int types[16];
        int n = ai_float_options(p, t, labels, types, 16);
        if (n > 0) {
            int codes[16];
            for (int i = 0; i < n; i++) codes[i] = types[i];
            ui_float_menu_open((const char(*)[64])labels, codes, n, 0, t);
        }
    } else if (cols > 1) {
        char labels[1][64] = {"Go here"};
        int codes[1] = {OPT_GOTO};
        ui_float_menu_open((const char(*)[64])labels, codes, 1, 0, t);
    }
}

static void handle_float_result(void) {
    if (fmResultKind != 0) return;
    int kind = fmResultKind, code = fmResultCode, arg = fmResultArg;
    fmResultKind = -1;
    if (kind == 0) {
        for (int k = 0; k < nSelPawns; k++) {
            Pawn *p = &G->pawns[selPawns[k]];
            if (!pawn_is_colonist(p)) continue;
            if (code == OPT_TRADE) {
                int pi = pawn_at(arg, selPawns[k]);
                ai_force_option(p, arg, OPT_TRADE);
                (void)pi;
                break;
            }
            ai_force_option(p, arg, code);
            if (code != OPT_GOTO) break;
        }
    }
}

static void toggle_draft(void) {
    int anyUndrafted = 0;
    for (int k = 0; k < nSelPawns; k++) {
        Pawn *p = &G->pawns[selPawns[k]];
        if (pawn_is_colonist(p) && !p->drafted && !p->downed && !p->mental) anyUndrafted = 1;
    }
    for (int k = 0; k < nSelPawns; k++) {
        Pawn *p = &G->pawns[selPawns[k]];
        if (!pawn_is_colonist(p) || p->downed || p->mental) continue;
        p->drafted = (uint8_t)anyUndrafted;
        ai_interrupt(p);
    }
    sfx_play(anyUndrafted ? SFX_DRAFT : SFX_CANCEL, 0.8f, 1);
}

void ui_toggle_draft(void) { toggle_draft(); }

void ui_world_input(Camera2D *cam, float dt) {
    handle_float_result();
    sel_pawns_clean();
    int blocked = ui_mouse_over_ui() || ui_float_menu_active();
    Vector2 m = GetMousePosition();
    float pan = 900.0f * dt / cam->zoom * UIS;
    if (!uiTyping && openDialog != DLG_RENAME) {
        float sp = IsKeyDown(KEY_LEFT_SHIFT) ? 2.2f : 1.0f;
        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) cam->target.y -= pan * sp;
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) cam->target.y += pan * sp;
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) cam->target.x -= pan * sp;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) cam->target.x += pan * sp;
    }
    if (SV.edgePan && IsWindowFocused()) {
        float e = 6;
        if (m.x <= e) cam->target.x -= pan;
        if (m.x >= SW - e) cam->target.x += pan;
        if (m.y <= e) cam->target.y -= pan;
        if (m.y >= SH - e) cam->target.y += pan;
    }
    if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
        Vector2 d = GetMouseDelta();
        cam->target.x -= d.x / cam->zoom;
        cam->target.y -= d.y / cam->zoom;
    }
    float wheel = blocked ? 0 : GetMouseWheelMove();
    if (wheel != 0) {
        Vector2 before = GetScreenToWorld2D(m, *cam);
        float z = cam->zoom * powf(1.13f, wheel);
        cam->zoom = clampf(z, 9.0f * UIS, 150.0f * UIS);
        cam->offset = (Vector2){SW * 0.5f, SH * 0.5f};
        Vector2 after = GetScreenToWorld2D(m, *cam);
        cam->target.x += before.x - after.x;
        cam->target.y += before.y - after.y;
    }
    cam->offset = (Vector2){SW * 0.5f, SH * 0.5f};
    cam->target.x = clampf(cam->target.x, -2, G->W + 2);
    cam->target.y = clampf(cam->target.y, -2, G->H + 2);
    if (!uiTyping) {
        if (IsKeyPressed(KEY_SPACE)) {
            static int lastSpeed = 1;
            if (G->speed) { lastSpeed = G->speed; G->speed = 0; }
            else G->speed = lastSpeed;
            sfx_play(SFX_CLICK, 0.7f, G->speed ? 1.1f : 0.9f);
        }
        if (IsKeyPressed(KEY_ONE)) G->speed = 1;
        if (IsKeyPressed(KEY_TWO)) G->speed = 2;
        if (IsKeyPressed(KEY_THREE)) G->speed = 3;
        if (IsKeyPressed(KEY_FOUR) && G->devMode) G->speed = 4;
        if (IsKeyPressed(KEY_R) && nSelPawns) toggle_draft();
        if (IsKeyPressed(KEY_Q)) toolRot = (toolRot + 3) & 3;
        if (IsKeyPressed(KEY_E)) toolRot = (toolRot + 1) & 3;
        if (IsKeyPressed(KEY_F1)) openTab = openTab == TAB_WORK ? TAB_NONE : TAB_WORK;
        if (IsKeyPressed(KEY_F2)) openTab = openTab == TAB_SCHED ? TAB_NONE : TAB_SCHED;
        if (IsKeyPressed(KEY_F3)) openTab = openTab == TAB_ASSIGN ? TAB_NONE : TAB_ASSIGN;
        if (IsKeyPressed(KEY_F4)) openTab = openTab == TAB_ANIMALS ? TAB_NONE : TAB_ANIMALS;
        if (IsKeyPressed(KEY_F5)) openTab = openTab == TAB_WILD ? TAB_NONE : TAB_WILD;
        if (IsKeyPressed(KEY_F6)) openTab = openTab == TAB_RESEARCH ? TAB_NONE : TAB_RESEARCH;
        if (IsKeyPressed(KEY_F7)) openTab = openTab == TAB_FACTIONS ? TAB_NONE : TAB_FACTIONS;
        if (IsKeyPressed(KEY_F8)) openTab = openTab == TAB_HISTORY ? TAB_NONE : TAB_HISTORY;
        if (IsKeyPressed(KEY_TAB)) openTab = openTab == TAB_ARCH ? TAB_NONE : TAB_ARCH;
        int c;
        static char typed[5];
        while ((c = GetCharPressed()) > 0) {
            memmove(typed, typed + 1, 3);
            typed[3] = (char)c;
            typed[4] = 0;
            if (!strcmp(typed, "2323")) {
                G->devMode = !G->devMode;
                message_add(G->devMode ? "Dev mode on." : "Dev mode off.", C_INFO);
                if (!G->devMode) { G->godMode = 0; if (G->speed > 3) G->speed = 3; }
                memset(typed, 0, sizeof typed);
            }
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            if (ui_float_menu_active()) {
            } else if (toolMode != TOOL_NONE) toolMode = TOOL_NONE, dragging = 0;
            else if (openDialog) openDialog = DLG_NONE;
            else if (openTab) openTab = TAB_NONE;
            else if (nSelPawns || selItem >= 0 || selBld >= 0 || selZone >= 0 || selPlant >= 0) ui_clear_selection();
            else openTab = TAB_MENU;
        }
    }
    uiTyping = 0;
    int t = mouse_tile(*cam);
    Vector2 w = GetScreenToWorld2D(m, *cam);
    if (toolMode != TOOL_NONE) {
        if (!blocked && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && t >= 0) {
            dragging = 1;
            dragStart = t;
            dragButton = 0;
            sfx_play(SFX_DRAG, 0.6f, 1);
        }
        if (dragging && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            dragging = 0;
            int end = t >= 0 ? t : dragStart;
            if (dragStart >= 0) {
                if (toolMode == TOOL_BUILD) {
                    static int tiles[2048];
                    int n = drag_tiles(dragStart, end, toolArg, tiles, 2048);
                    int placed = 0;
                    for (int i = 0; i < n; i++) {
                        if (build_valid(toolArg, tiles[i], toolRot)) { do_build(toolArg, toolArg2, tiles[i], toolRot); placed++; }
                    }
                    sfx_play(placed ? SFX_PLACE : SFX_ERROR, 0.7f, 1);
                    if (placed) work_invalidate();
                } else if (toolMode == TOOL_FLOOR) {
                    static int tiles[MAXT / 4];
                    int n = drag_tiles(dragStart, end, 0, tiles, MAXT / 4), placed = 0;
                    for (int i = 0; i < n; i++) {
                        int tt = tiles[i];
                        if (!floor_valid(toolArg, tt)) continue;
                        if (G->godMode) {
                            G->floor[tt] = (uint8_t)toolArg;
                            G->floorStuff[tt] = (uint8_t)toolArg2;
                            texDirty = pathDirty = roomsDirty = 1;
                        } else {
                            G->fbDef[tt] = (uint8_t)toolArg;
                            G->fbStuff[tt] = (uint8_t)toolArg2;
                            G->fbHave[tt] = 0;
                            G->fbWork[tt] = 0;
                        }
                        placed++;
                    }
                    sfx_play(placed ? SFX_PLACE : SFX_ERROR, 0.7f, 1);
                    work_invalidate();
                } else if (toolMode == TOOL_ORDER) {
                    int x0, y0, x1, y1;
                    tile_rect(dragStart, end, &x0, &y0, &x1, &y1);
                    if (toolArg == ORD_HUNT || toolArg == ORD_TAME || toolArg == ORD_SLAUGHTER) apply_pawn_order(toolArg, x0, y0, x1, y1);
                    else {
                        if (toolArg == ORD_CANCEL) apply_pawn_order(ORD_CANCEL, x0, y0, x1, y1);
                        for (int y = y0; y <= y1; y++)
                            for (int x = x0; x <= x1; x++) apply_order(toolArg, IDX(x, y));
                    }
                    sfx_play(SFX_PLACE, 0.6f, 1.1f);
                    work_invalidate();
                } else if (toolMode == TOOL_ZONE) {
                    apply_zone(toolArg, dragStart, end);
                    sfx_play(SFX_PLACE, 0.6f, 1);
                } else if (toolMode == TOOL_AREA) {
                    apply_area(toolArg, dragStart, end);
                    sfx_play(SFX_PLACE, 0.6f, 1);
                }
            }
        }
        if (!blocked && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            if (dragging) dragging = 0;
            else toolMode = TOOL_NONE;
            sfx_play(SFX_CANCEL, 0.6f, 1);
        }
        return;
    }
    if (!blocked && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        boxSel = 1;
        dragScreen0 = m;
    }
    if (boxSel && IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        boxSel = 0;
        float dx = m.x - dragScreen0.x, dy = m.y - dragScreen0.y;
        if (dx * dx + dy * dy > 64) box_select(dragScreen0, m);
        else click_select(t, w, IsKeyDown(KEY_LEFT_SHIFT));
        if (nSelPawns || selItem >= 0 || selBld >= 0) sfx_play(SFX_CLICK, 0.5f, 1.15f);
    }
    if (!blocked && IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) right_click_world(t, w);
}

static void bracket(float x, float y, float w, float h, Color c, float th) {
    float l = fminf(w, h) * 0.28f;
    DrawRectangleRec((Rectangle){x, y, l, th}, c);
    DrawRectangleRec((Rectangle){x, y, th, l}, c);
    DrawRectangleRec((Rectangle){x + w - l, y, l, th}, c);
    DrawRectangleRec((Rectangle){x + w - th, y, th, l}, c);
    DrawRectangleRec((Rectangle){x, y + h - th, l, th}, c);
    DrawRectangleRec((Rectangle){x, y + h - l, th, l}, c);
    DrawRectangleRec((Rectangle){x + w - l, y + h - th, l, th}, c);
    DrawRectangleRec((Rectangle){x + w - th, y + h - l, th, l}, c);
}

static Color zone_color(int z) {
    const Zone *Z = &G->zones[z];
    if (Z->type == ZN_GROW) return (Color){120, 220, 90, 255};
    if (Z->type == ZN_DUMP) return (Color){200, 150, 90, 255};
    static const Color pal[] = {{250, 210, 90, 255}, {120, 200, 255, 255}, {250, 140, 200, 255}, {170, 240, 210, 255}, {255, 170, 110, 255}, {200, 170, 255, 255}};
    return pal[z % 6];
}

static void draw_tiles_overlay(int x0, int y0, int x1, int y1, int (*pred)(int), Color fill, Color edge) {
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int t = IDX(x, y);
            if (!pred(t)) continue;
            DrawRectangleRec((Rectangle){(float)x, (float)y, 1, 1}, fill);
            float th = 0.06f;
            if (y == 0 || !pred(t - G->W)) DrawRectangleRec((Rectangle){(float)x, (float)y, 1, th}, edge);
            if (y == G->H - 1 || !pred(t + G->W)) DrawRectangleRec((Rectangle){(float)x, y + 1 - th, 1, th}, edge);
            if (x == 0 || !pred(t - 1)) DrawRectangleRec((Rectangle){(float)x, (float)y, th, 1}, edge);
            if (x == G->W - 1 || !pred(t + 1)) DrawRectangleRec((Rectangle){x + 1 - th, (float)y, th, 1}, edge);
        }
}

static int predZoneKey;
static int pred_zone(int t) { return G->zone[t] == predZoneKey; }
static int pred_home(int t) { return (G->area[t] & AREA_HOME) != 0; }
static int pred_roofA(int t) { return (G->area[t] & AREA_ROOF) != 0; }
static int pred_noroofA(int t) { return (G->area[t] & AREA_NOROOF) != 0; }
static int predAreaBit;
static int pred_areabit(int t) { return (G->area[t] & predAreaBit) != 0; }

void ui_draw_world_tools(Camera2D cam) {
    BeginMode2D(cam);
    Vector2 tl = GetScreenToWorld2D((Vector2){0, 0}, cam), br = GetScreenToWorld2D((Vector2){(float)SW, (float)SH}, cam);
    int x0 = clampi((int)tl.x - 1, 0, G->W - 1), y0 = clampi((int)tl.y - 1, 0, G->H - 1);
    int x1 = clampi((int)br.x + 1, 0, G->W - 1), y1 = clampi((int)br.y + 1, 0, G->H - 1);
    int showZones = 1;
    if (showZones) {
        for (int z = 0; z < MAXZONE; z++) {
            if (!G->zones[z].used) continue;
            Color c = zone_color(z);
            int sel = selZone == z || toolMode == TOOL_ZONE;
            predZoneKey = z + 1;
            Color fill = c, edge = c;
            fill.a = sel ? 60 : 26;
            edge.a = sel ? 200 : 90;
            draw_tiles_overlay(x0, y0, x1, y1, pred_zone, fill, edge);
        }
    }
    if (toolMode == TOOL_AREA || openTab == TAB_ASSIGN) {
        int at = toolArg;
        if (toolMode != TOOL_AREA || at == AT_HOME_ADD || at == AT_HOME_DEL) draw_tiles_overlay(x0, y0, x1, y1, pred_home, (Color){80, 140, 255, 40}, (Color){110, 170, 255, 190});
        if (toolMode == TOOL_AREA && (at == AT_ROOF || at == AT_NOROOF || at == AT_ROOF_DEL)) {
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++) {
                    int t = IDX(x, y);
                    if (G->roof[t] == ROOF_THICK) DrawRectangle(x, y, 1, 1, (Color){40, 40, 60, 90});
                    else if (G->roof[t] == ROOF_THIN) DrawRectangle(x, y, 1, 1, (Color){90, 90, 120, 70});
                    else if (G->roof[t] == ROOF_BUILT) DrawRectangle(x, y, 1, 1, (Color){120, 150, 220, 60});
                }
            draw_tiles_overlay(x0, y0, x1, y1, pred_roofA, (Color){120, 220, 120, 45}, (Color){140, 240, 140, 190});
            draw_tiles_overlay(x0, y0, x1, y1, pred_noroofA, (Color){240, 110, 90, 45}, (Color){255, 130, 110, 190});
        }
        if (toolMode == TOOL_AREA && at >= AT_A1) {
            static const Color ac[3] = {{240, 220, 90, 255}, {90, 230, 230, 255}, {230, 120, 230, 255}};
            for (int k = 0; k < 3; k++) {
                predAreaBit = AREA_A1 << k;
                Color f = ac[k], e = ac[k];
                f.a = 32;
                e.a = 180;
                draw_tiles_overlay(x0, y0, x1, y1, pred_areabit, f, e);
            }
        }
    }
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int t = IDX(x, y);
            if (G->fbDef[t] == FL_SMOOTH) render_sprite(SP_ic_floor, x + 0.5f, y + 0.5f, 0.4f, 0.4f, 0, (Color){255, 255, 255, 170}, 0);
        }
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!p->used || p->dead || p->pdesig == PD_NONE || G->fog[pawn_tile(p)]) continue;
        int spr = p->pdesig == PD_HUNT ? SP_ic_hunt : p->pdesig == PD_TAME ? SP_ic_tame : SP_ic_slaughter;
        render_sprite(spr, p->fx, p->fy - 0.8f, 0.42f, 0.42f, 0, (Color){255, 255, 255, 230}, 0);
    }
    float th = 0.045f;
    for (int k = 0; k < nSelPawns; k++) {
        Pawn *p = &G->pawns[selPawns[k]];
        float s = p->kind == KND_ANIMAL ? fmaxf(0.8f, SPECIES[p->species].scale * 0.75f) : 1.0f;
        bracket(p->fx - 0.5f * s, p->fy - 0.62f * s, s, s * 1.08f, (Color){255, 255, 255, 220}, th);
        if (p->plen > p->ppos && (p->drafted || nSelPawns == 1) && p->faction == FAC_PLAYER) {
            Vector2 prev = {p->fx, p->fy};
            for (int i = p->ppos; i < p->plen; i++) {
                int pt = p->path[i];
                Vector2 c = {TX(pt) + 0.5f, TY(pt) + 0.5f};
                DrawLineEx(prev, c, 0.05f, (Color){255, 255, 255, 90});
                prev = c;
            }
            DrawCircleV(prev, 0.12f, (Color){255, 255, 255, 140});
        }
        if (p->target >= 0 && p->target < MAXPAWN && G->pawns[p->target].used && (p->aimT > 0 || p->burst > 0)) {
            Pawn *q = &G->pawns[p->target];
            DrawLineEx((Vector2){p->fx, p->fy}, (Vector2){q->fx, q->fy}, 0.04f, (Color){255, 120, 100, 120});
        }
    }
    if (selBld >= 0) {
        Bld *b = &G->blds[selBld];
        bracket(b->x - 0.05f, b->y - 0.05f, b->w + 0.1f, b->h + 0.1f, (Color){255, 255, 255, 220}, th);
        int it = bld_interact_tile(b);
        if (it >= 0) DrawRectangleLinesEx((Rectangle){(float)TX(it) + 0.1f, (float)TY(it) + 0.1f, 0.8f, 0.8f}, 0.04f, (Color){255, 230, 120, 200});
        if (b->def == BD_TURRET) {
            DrawCircleLines(0, 0, 0, BLANK);
            DrawRing((Vector2){b->x + 0.5f, b->y + 0.5f}, 25.9f, 26.0f, 0, 360, 96, (Color){255, 255, 255, 60});
        }
        if (b->def == BD_SUNLAMP) DrawRing((Vector2){b->x + 0.5f, b->y + 0.5f}, 5.8f, 5.9f, 0, 360, 64, (Color){255, 240, 160, 90});
    }
    if (selItem >= 0 && G->items[selItem].tile >= 0) {
        int t = G->items[selItem].tile;
        bracket(TX(t) + 0.05f, TY(t) + 0.05f, 0.9f, 0.9f, (Color){255, 255, 255, 220}, th);
    }
    if (selPlant >= 0) bracket(TX(selPlant) + 0.05f, TY(selPlant) + 0.05f, 0.9f, 0.9f, (Color){255, 255, 255, 220}, th);
    if (nSelPawns == 1) {
        Pawn *p = &G->pawns[selPawns[0]];
        if (pawn_is_colonist(p) && p->drafted) {
            float r = combat_range(p);
            if (r > 2) DrawRing((Vector2){p->fx, p->fy}, r - 0.03f, r, 0, 360, 96, (Color){255, 255, 255, 40});
        }
    }
    int mt = mouse_tile(cam);
    if (toolMode != TOOL_NONE && mt >= 0 && !ui_mouse_over_ui()) {
        static int tiles[MAXT / 4];
        int n;
        if (dragging) n = drag_tiles(dragStart, mt, toolArg, tiles, MAXT / 4);
        else {
            tiles[0] = mt;
            n = 1;
        }
        if (toolMode == TOOL_BUILD) {
            int def = toolArg;
            const BldDef *d = &BLDS[def];
            for (int i = 0; i < n && i < 2048; i++) {
                int t = tiles[i];
                int ok = build_valid(def, t, toolRot);
                int ox, oy, w, h;
                place_origin(def, toolRot, t, &ox, &oy);
                bld_footprint(def, toolRot, &w, &h);
                Color gc = ok ? (Color){120, 200, 255, 150} : (Color){255, 90, 80, 150};
                if (def == BD_WALL || def == BD_SANDBAGS) render_sprite((def == BD_WALL ? SPG_WALL : SPG_SANDBAG), ox + 0.5f, oy + 0.5f, 1, 1, 0, gc, 0);
                else if (def == BD_CONDUIT) DrawRectangleRec((Rectangle){ox + 0.38f, oy + 0.38f, 0.24f, 0.24f}, gc);
                else if (def == BD_DOOR || def == BD_AUTODOOR) {
                    render_sprite(d->spr, ox + 0.25f, oy + 0.5f, 0.53f, 0.31f, 0, gc, 0);
                    render_sprite(d->spr, ox + 0.75f, oy + 0.5f, 0.53f, 0.31f, 180, gc, 0);
                } else if (d->spr) {
                    float sw = SPR[d->spr][2] / 64.0f, sh = SPR[d->spr][3] / 64.0f;
                    render_sprite(d->spr, ox + w * 0.5f, oy + h * 0.5f, sw, sh, toolRot * 90.0f * ((d->flags & BF_ROTATE) ? 1 : 0), gc, 0);
                    if (d->spr2 && (d->flags & BF_BED)) render_sprite(d->spr2, ox + w * 0.5f, oy + h * 0.5f, SPR[d->spr2][2] / 64.0f, SPR[d->spr2][3] / 64.0f, toolRot * 90.0f, gc, 0);
                    if (def == BD_TURRET) render_sprite(d->spr2, ox + 0.5f, oy + 0.45f, 1, 1, 0, gc, 0);
                }
                DrawRectangleLinesEx((Rectangle){(float)ox, (float)oy, (float)w, (float)h}, 0.04f, ok ? (Color){150, 220, 255, 160} : (Color){255, 100, 90, 160});
                if (d->flags & (BF_BENCH | BF_JOY)) {
                    Bld tmp;
                    memset(&tmp, 0, sizeof tmp);
                    tmp.def = (uint8_t)def;
                    tmp.rot = (uint8_t)toolRot;
                    tmp.x = (int16_t)ox;
                    tmp.y = (int16_t)oy;
                    tmp.w = (int16_t)w;
                    tmp.h = (int16_t)h;
                    int it = bld_interact_tile(&tmp);
                    if (it >= 0) DrawRectangleLinesEx((Rectangle){TX(it) + 0.15f, TY(it) + 0.15f, 0.7f, 0.7f}, 0.05f, (Color){255, 230, 120, 200});
                }
                if (def == BD_COOLER || def == BD_VENT) {
                    float rad = toolRot * 90 * DEG2RAD;
                    float hx = -sinf(rad), hy = cosf(rad);
                    DrawCircleV((Vector2){ox + 0.5f - hx * 0.8f, oy + 0.5f - hy * 0.8f}, 0.12f, (Color){120, 170, 255, 200});
                    DrawCircleV((Vector2){ox + 0.5f + hx * 0.8f, oy + 0.5f + hy * 0.8f}, 0.12f, (Color){255, 140, 90, 200});
                }
            }
            if (def == BD_SUNLAMP) DrawRing((Vector2){TX(mt) + 0.5f, TY(mt) + 0.5f}, 5.8f, 5.9f, 0, 360, 64, (Color){255, 240, 160, 120});
            if (def == BD_TURRET) DrawRing((Vector2){TX(mt) + 0.5f, TY(mt) + 0.5f}, 25.9f, 26.0f, 0, 360, 96, (Color){255, 255, 255, 80});
        } else if (toolMode == TOOL_FLOOR) {
            for (int i = 0; i < n; i++) {
                int t = tiles[i];
                int ok = floor_valid(toolArg, t);
                DrawRectangleRec((Rectangle){(float)TX(t) + 0.04f, (float)TY(t) + 0.04f, 0.92f, 0.92f}, ok ? (Color){120, 200, 255, 70} : (Color){255, 90, 80, 50});
            }
        } else {
            Color c = toolMode == TOOL_ZONE ? (toolArg == ZT_DELETE ? (Color){255, 120, 100, 60} : (Color){255, 255, 255, 50}) : toolMode == TOOL_ORDER && toolArg == ORD_CANCEL ? (Color){255, 120, 100, 50} : (Color){255, 255, 255, 40};
            int a = dragging ? dragStart : mt;
            int x0r, y0r, x1r, y1r;
            tile_rect(a, mt, &x0r, &y0r, &x1r, &y1r);
            DrawRectangleRec((Rectangle){(float)x0r, (float)y0r, (float)(x1r - x0r + 1), (float)(y1r - y0r + 1)}, c);
            DrawRectangleLinesEx((Rectangle){(float)x0r, (float)y0r, (float)(x1r - x0r + 1), (float)(y1r - y0r + 1)}, 0.05f, (Color){255, 255, 255, 170});
            if (dragging && toolMode == TOOL_ORDER) {
                for (int y = y0r; y <= y1r; y++)
                    for (int x = x0r; x <= x1r; x++) {
                        int t = IDX(x, y);
                        int hit = 0;
                        switch (toolArg) {
                        case ORD_MINE: hit = G->rock[t] && !G->fog[t]; break;
                        case ORD_CHOP: hit = G->plant[t] && PLANTS[G->plant[t]].kind == PK_TREE; break;
                        case ORD_HARVEST: hit = G->plant[t] && PLANTS[G->plant[t]].harvestItem && G->growth[t] >= 0.95f; break;
                        case ORD_CUT: hit = G->plant[t] != 0; break;
                        case ORD_DECON: hit = G->bldAt[t] != 0 || G->conduit[t]; break;
                        case ORD_FORBID: case ORD_ALLOW: hit = G->itemAt[t] != 0; break;
                        case ORD_SMOOTH: hit = G->terrain[t] == TR_ROUGH && !G->floor[t] && !G->rock[t]; break;
                        }
                        if (hit) DrawRectangleLinesEx((Rectangle){x + 0.12f, y + 0.12f, 0.76f, 0.76f}, 0.04f, (Color){255, 255, 255, 160});
                    }
            }
        }
    }
    EndMode2D();
    if (boxSel) {
        Vector2 m = GetMousePosition();
        float dx = m.x - dragScreen0.x, dy = m.y - dragScreen0.y;
        if (dx * dx + dy * dy > 64) {
            Rectangle r = {fminf(m.x, dragScreen0.x), fminf(m.y, dragScreen0.y), fabsf(dx), fabsf(dy)};
            DrawRectangleRec(r, (Color){255, 255, 255, 18});
            DrawRectangleLinesEx(r, 1, (Color){255, 255, 255, 160});
        }
    }
    if (dragging && toolMode != TOOL_NONE && mt >= 0) {
        int x0r, y0r, x1r, y1r;
        tile_rect(dragStart, mt, &x0r, &y0r, &x1r, &y1r);
        Vector2 m = GetMousePosition();
        const char *s = tfmt("%d x %d", x1r - x0r + 1, y1r - y0r + 1);
        ui_text_b(s, m.x + S(18), m.y + S(2), S(14), WHITE);
    }
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!p->used || p->dead || p->carried || G->fog[pawn_tile(p)]) continue;
        if (!(pawn_is_colonist(p) || (p->faction == FAC_PLAYER && p->kind == KND_ANIMAL && p->first[0]) || pawn_selected(i))) continue;
        Vector2 sp = GetWorldToScreen2D((Vector2){p->fx, p->fy + 0.42f}, cam);
        if (sp.x < -50 || sp.y < -20 || sp.x > SW + 50 || sp.y > SH + 20) continue;
        if (cam.zoom < 18 * UIS) continue;
        const char *nm = pawn_name(p);
        float fs = S(12.5f);
        float w = ui_text_w(nm, fs);
        DrawRectangle((int)(sp.x - w * 0.5f - S(3)), (int)(sp.y), (int)(w + S(6)), (int)(fs + S(3)), (Color){0, 0, 0, 120});
        Color nc = p->drafted ? (Color){255, 210, 140, 255} : p->mental ? C_BAD : WHITE;
        if (p->faction != FAC_PLAYER) nc = p->prisoner ? C_WARN : (G->fac[p->faction].hostile ? C_BAD : C_DIM);
        ui_text(nm, sp.x - w * 0.5f, sp.y + 1, fs, nc);
        if (p->bubbleT > 0 && p->kind == KND_HUMAN) {
            Vector2 bp = GetWorldToScreen2D((Vector2){p->fx + 0.35f, p->fy - 1.05f}, cam);
            float bs = S(22) * fminf(1.6f, cam.zoom / (40 * UIS));
            float a = clampf(p->bubbleT / 40.0f, 0, 1);
            render_sprite_fit(SP_fx_bubble, (Rectangle){bp.x - bs * 0.5f, bp.y - bs * 0.5f, bs, bs}, (Color){255, 255, 255, (unsigned char)(230 * a)});
            int ic = p->bubbleKind == 1 ? SP_ic_heart : p->bubbleKind == 2 ? SP_ic_skull : p->bubbleKind == 3 ? SP_ic_star : SP_ic_joy;
            render_sprite_fit(ic, (Rectangle){bp.x - bs * 0.28f, bp.y - bs * 0.34f, bs * 0.56f, bs * 0.56f}, (Color){255, 255, 255, (unsigned char)(255 * a)});
        }
    }
}
