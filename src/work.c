#include "ai_int.h"

static int growTiles[MAXT], nGrow, mineTiles[MAXT], nMine, cutTiles[MAXT], nCut, filthTiles[MAXT], nFilth, floorTiles[MAXT], nFloorBp, roofTiles[MAXT], nRoof;
static int64_t cacheTick = -999999;

static void refresh_caches(void) {
    if (G->tick - cacheTick < 120 && G->tick >= cacheTick) return;
    cacheTick = G->tick;
    nGrow = nMine = nCut = nFilth = nFloorBp = nRoof = 0;
    int N = G->W * G->H;
    for (int t = 0; t < N; t++) {
        if (G->fog[t]) continue;
        int z = G->zone[t];
        if (z > 0 && G->zones[z - 1].type == ZN_GROW) growTiles[nGrow++] = t;
        else {
            int b = G->bldAt[t] - 1;
            if (b >= 0 && G->blds[b].def == BD_HYDROPONICS && G->blds[b].state == BS_DONE) growTiles[nGrow++] = t;
        }
        if (G->desig[t] == DS_MINE && G->rock[t]) mineTiles[nMine++] = t;
        if (G->plant[t] && (G->plantFlags[t] & (PF_CUT | PF_HARVEST))) cutTiles[nCut++] = t;
        if (G->filthAmt[t] && (G->area[t] & AREA_HOME)) filthTiles[nFilth++] = t;
        if (G->fbDef[t] || G->conduit[t] >= 2) floorTiles[nFloorBp++] = t;
        if (((G->area[t] & AREA_ROOF) && !G->roof[t] && !G->rock[t] && !map_is_wall(t) && map_roof_supported(t)) || ((G->area[t] & AREA_NOROOF) && G->roof[t] == ROOF_BUILT)) roofTiles[nRoof++] = t;
    }
    int hi = 0;
    for (int i = 0; i < MAXITEM; i++)
        if (G->items[i].used) hi = i + 1;
    itemsHigh = hi;
    hi = 0;
    for (int i = 0; i < MAXBLD; i++)
        if (G->blds[i].used) hi = i + 1;
    bldsHigh = hi;
}

void work_invalidate(void) { cacheTick = -999999; }

static int reachable_adj(Pawn *p, int t) { return map_reachable(pawn_tile(p), t); }

static int sk_of(int wk) { return WORKS[wk].skills[0]; }

int find_med(Pawn *doc, Pawn *patient) {
    int pol = patient->medPolicy;
    if (patient->kind == KND_ANIMAL) pol = MED_HERBAL;
    if (patient->prisoner) pol = MED_HERBAL;
    if (pol == MED_NONE) return -1;
    int from = pawn_tile(doc), best = -1;
    float bs = -1e9f;
    for (int i = 0; i < itemsHigh; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->tile < 0 || it->forbidden || it->resv || ITEMS[it->def].cat != IC_MEDICINE) continue;
        int lvl = it->def == IT_HERBALMED ? 1 : it->def == IT_MEDICINE ? 2 : 3;
        if (lvl > pol) continue;
        float s = lvl * 50 - dist_t(from, it->tile);
        if (s > bs && map_reachable(from, it->tile)) { bs = s; best = i; }
    }
    return best;
}

static int wg_firefight(Pawn *p) {
    int from = pawn_tile(p), best = -1;
    float bd = 1e9f;
    int n = map_fire_count();
    for (int k = 0; k < n; k++) {
        int t = map_fire_tile(k);
        if (!(G->area[t] & AREA_HOME) || G->resv[t]) continue;
        float d = dist_t(from, t);
        if (d < bd && reachable_adj(p, t)) { bd = d; best = t; }
    }
    if (best < 0) return 0;
    job_set(p, JB_FIREFIGHT, "Fighting a fire.");
    p->job.tileA = best;
    rt(p, best);
    return 1;
}

static int patient_bed(Pawn *q, int prisoner) {
    int from = pawn_tile(q), best = -1;
    float bd = 1e9f;
    for (int i = 0; i < bldsHigh; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE || !(BLDS[b->def].flags & BF_BED) || b->faction != FAC_PLAYER) continue;
        if (b->forPrisoners != prisoner) continue;
        int slots = b->def == BD_DBED ? 2 : 1, free = -1;
        for (int s = 0; s < slots; s++) {
            int st = bed_slot_tile(b, s);
            int occ = pawn_at(st, (int)(q - G->pawns));
            if (occ >= 0 && G->pawns[occ].job.type == JB_SLEEP) continue;
            if (b->owner[s] < 0 || b->owner[s] == (int)(q - G->pawns) || b->medical || !G->pawns[b->owner[s]].used || G->pawns[b->owner[s]].dead) { free = s; break; }
        }
        if (free < 0) continue;
        int t = IDX(b->x, b->y);
        if (!map_reachable(from, t)) continue;
        float d = dist_t(from, t) - (b->medical ? 25 : 0);
        if (d < bd) { bd = d; best = i * 2 + free; }
    }
    return best;
}

static int wg_doctor(Pawn *p) {
    int from = pawn_tile(p);
    int best = -1, kind = 0, bedSel = -1;
    float bd = 1e9f;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *q = &G->pawns[i];
        if (!q->used || q->dead || q == p || q->carried) continue;
        if (pawn_taken(i, p)) continue;
        int mine = q->faction == FAC_PLAYER || q->guest || (q->kind == KND_ANIMAL && q->tame) || q->prisoner;
        if (!mine) continue;
        float d = dist_t(from, pawn_tile(q));
        if (q->downed && q->kind == KND_HUMAN && !pawn_in_bed(q)) {
            int bb = patient_bed(q, q->prisoner);
            if (bb >= 0 && d < bd && map_reachable(from, pawn_tile(q))) { bd = d; best = i; kind = 1; bedSel = bb; }
            else if (bb < 0 && pawn_needs_tend(q) && d < bd && map_reachable(from, pawn_tile(q))) { bd = d; best = i; kind = 2; }
            continue;
        }
        if (pawn_needs_tend(q) && (pawn_in_bed(q) || q->kind == KND_ANIMAL || q->downed)) {
            if (d - 10 < bd && map_reachable(from, pawn_tile(q))) { bd = d - 10; best = i; kind = 2; }
            continue;
        }
        if (q->kind == KND_HUMAN && (q->downed || (pawn_in_bed(q) && q->job.extra)) && q->food < 0.3f) {
            if (d < bd && map_reachable(from, pawn_tile(q))) { bd = d; best = i; kind = 3; }
        }
    }
    if (best < 0) return 0;
    Pawn *q = &G->pawns[best];
    if (kind == 1) {
        job_set(p, JB_RESCUE, tfmt("Rescuing %s.", pawn_name(q)));
        if (!rp(p, best)) { p->job.type = JB_NONE; return 0; }
        p->job.thA = best;
        p->job.thB = bedSel / 2;
        p->job.tileA = bed_slot_tile(&G->blds[bedSel / 2], bedSel % 2);
        return 1;
    }
    if (kind == 2) {
        int med = find_med(p, q);
        job_set(p, JB_TEND, tfmt("Tending to %s.", pawn_name(q)));
        if (!rp(p, best)) { p->job.type = JB_NONE; return 0; }
        p->job.thA = best;
        p->job.thB = med;
        if (med >= 0) ri(p, med);
        return 1;
    }
    int f = best_food(q, p, 0, 0);
    if (f < 0) return 0;
    job_set(p, JB_FEED, tfmt("Feeding %s.", pawn_name(q)));
    rp(p, best);
    ri(p, f);
    p->job.thA = best;
    p->job.thB = f;
    return 1;
}

static int room_has_food(int room) {
    for (int i = 0; i < itemsHigh; i++) {
        Item *it = &G->items[i];
        if (it->used && it->tile >= 0 && G->roomOf[it->tile] == room && (ITEMS[it->def].flags & IF_HUMANEDIBLE)) return 1;
    }
    return 0;
}

static int wg_warden(Pawn *p) {
    int from = pawn_tile(p);
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *q = &G->pawns[i];
        if (!q->used || q->dead || !q->prisoner || pawn_taken(i, p)) continue;
        if (!map_reachable(from, pawn_tile(q))) continue;
        if (q->food < 0.35f && (q->downed || !room_has_food(G->roomOf[pawn_tile(q)]))) {
            int f = best_food(q, p, 0, 0);
            if (f >= 0) {
                job_set(p, JB_FEED, tfmt("Bringing food to %s.", pawn_name(q)));
                rp(p, i);
                ri(p, f);
                p->job.thA = i;
                p->job.thB = f;
                return 1;
            }
        }
        if (!q->downed && q->kidnapT <= (float)G->tick) {
            job_set(p, JB_CHAT_PRISONER, tfmt("Chatting with prisoner %s.", pawn_name(q)));
            rp(p, i);
            p->job.thA = i;
            return 1;
        }
    }
    return 0;
}

static int wg_handle(Pawn *p) {
    int from = pawn_tile(p), best = -1, kind = 0;
    float bd = 1e9f;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *q = &G->pawns[i];
        if (!q->used || q->dead || q->kind != KND_ANIMAL || pawn_taken(i, p)) continue;
        float d = dist_t(from, pawn_tile(q));
        if (d >= bd) continue;
        int k = 0;
        if (!q->tame && q->pdesig == PD_TAME && !q->mental) k = 1;
        else if (q->tame && q->pdesig == PD_SLAUGHTER) k = 2;
        else if (q->tame && SPECIES[q->species].product && SPECIES[q->species].product != IT_EGGS && q->prodT >= 1 &&
                 (SPECIES[q->species].product != IT_MILK || q->gender == 1) && !q->downed) k = 3;
        if (!k || !map_reachable(from, pawn_tile(q))) continue;
        bd = d;
        best = i;
        kind = k;
    }
    if (best < 0) return 0;
    Pawn *q = &G->pawns[best];
    if (kind == 1) {
        int f = best_food(q, p, 0, 0);
        job_set(p, JB_TAME, tfmt("Taming %s.", SPECIES[q->species].name));
        rp(p, best);
        p->job.thA = best;
        p->job.thB = f;
        if (f >= 0) ri(p, f);
        return 1;
    }
    job_set(p, kind == 2 ? JB_SLAUGHTER : JB_GATHER, kind == 2 ? tfmt("Slaughtering %s.", pawn_name(q)) : tfmt("Gathering from %s.", pawn_name(q)));
    rp(p, best);
    p->job.thA = best;
    return 1;
}

static int wg_hunt(Pawn *p) {
    int w = p->weapon >= 0 ? G->items[p->weapon].def : 0;
    if (!w || WEAPONS[w].melee) return 0;
    int from = pawn_tile(p), best = -1;
    float bd = 1e9f;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *q = &G->pawns[i];
        if (!q->used || q->dead || q->kind != KND_ANIMAL || q->pdesig != PD_HUNT || pawn_taken(i, p)) continue;
        float d = dist_t(from, pawn_tile(q));
        if (d < bd && map_reachable(from, pawn_tile(q))) { bd = d; best = i; }
    }
    if (best < 0) return 0;
    job_set(p, JB_HUNT, tfmt("Hunting %s.", SPECIES[G->pawns[best].species].name));
    rp(p, best);
    p->job.thA = best;
    return 1;
}

typedef struct { int type, item, slot, cnt, match; } IngQ;

static int ing_matches(int type, int item, const Item *it) {
    int d = it->def, f = ITEMS[d].flags;
    switch (type) {
    case ING_ITEM: return d == item;
    case ING_RAWFOOD: return (f & (IF_RAWFOOD | IF_VEG)) && ITEMS[d].cat != IC_MEAL && d != IT_HAY && d != IT_SUNFRUIT && (f & IF_HUMANEDIBLE);
    case ING_MEAT: return (f & IF_MEATY) && (f & IF_RAWFOOD);
    case ING_VEG: return (f & IF_VEG) && d != IT_SUNFRUIT && ITEMS[d].cat != IC_MEAL;
    case ING_CORPSE: return d == IT_CORPSE && it->corpse >= 0 && G->pawns[it->corpse].kind == KND_ANIMAL && it->rot < 4 * TICKS_DAY;
    case ING_CHUNK: return ITEMS[d].cat == IC_CHUNK;
    case ING_TEXTILE: return ITEMS[d].cat == IC_TEXTILE;
    case ING_METAL: { int st = ITEMS[d].stuff; return st && (STUFF[st].cats & SC_METAL) && ITEMS[d].cat == IC_RESOURCE; }
    case ING_WOODY: return d == IT_WOOD;
    case ING_ARTSTUFF: { int st = ITEMS[d].stuff; return st && (STUFF[st].cats & (SC_METAL | SC_STONE | SC_WOODY)) && ITEMS[d].cat == IC_RESOURCE; }
    }
    return 0;
}
static int ing_nutrition(int type) { return type == ING_RAWFOOD || type == ING_MEAT || type == ING_VEG; }
static float ing_have(int bench, int type, int item, int *defOut) {
    float have = 0;
    int def = 0;
    for (int i = 0; i < itemsHigh; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->inBld != bench) continue;
        if (!ing_matches(type, item, it)) continue;
        if (def && (type == ING_TEXTILE || type == ING_METAL || type == ING_ARTSTUFF) && it->def != def) continue;
        def = it->def;
        have += ing_nutrition(type) ? ITEMS[it->def].nutrition * it->count * 100 : it->count;
    }
    if (defOut) *defOut = def;
    return have;
}

static int find_ing(Pawn *p, int type, int item, int sameDef, int bench, float radius) {
    int from = pawn_tile(p), best = -1;
    float bd = 1e9f;
    Bld *B = &G->blds[bench];
    int bt = IDX(B->x, B->y);
    for (int i = 0; i < itemsHigh; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->tile < 0 || it->forbidden || it->resv || G->fog[it->tile]) continue;
        if (!ing_matches(type, item, it)) continue;
        if (sameDef && it->def != sameDef) continue;
        float d = dist_t(from, it->tile);
        if (d >= bd) continue;
        if (dist_t(bt, it->tile) > radius) continue;
        if (!map_reachable(from, it->tile) || ai_ignored(p, it->tile)) continue;
        bd = d;
        best = i;
    }
    return best;
}

static int bill_satisfiable(Pawn *p, int bench, const RecipeDef *R, float radius, int prefDef) {
    for (int s = 0; s < 3; s++) {
        int type = R->ingType[s];
        if (!type) continue;
        int def = 0;
        float have = ing_have(bench, type, R->ingItem[s], &def);
        if (!def && prefDef && s == R->stuffSlot) def = prefDef;
        float need = R->ingCount[s] - have;
        if (need <= 0.001f) continue;
        float avail = 0;
        for (int i = 0; i < itemsHigh && avail < need; i++) {
            Item *it = &G->items[i];
            if (!it->used || it->tile < 0 || it->forbidden || it->resv || G->fog[it->tile]) continue;
            if (!ing_matches(type, R->ingItem[s], it)) continue;
            if (def && (type == ING_TEXTILE || type == ING_METAL || type == ING_ARTSTUFF) && it->def != def) continue;
            if ((type == ING_TEXTILE || type == ING_METAL || type == ING_ARTSTUFF) && !def && it->count < R->ingCount[s]) continue;
            avail += ing_nutrition(type) ? ITEMS[it->def].nutrition * it->count * 100 : it->count;
        }
        if (avail < need) return 0;
    }
    (void)p;
    return 1;
}

static int bench_usable(Pawn *p, int b) {
    Bld *B = &G->blds[b];
    if (!B->used || B->state != BS_DONE || !(BLDS[B->def].flags & BF_BENCH)) return 0;
    if (B->resv && B->resv != pidx(p) + 1) return 0;
    if ((BLDS[B->def].flags & BF_POWERUSE) && !B->powered) return 0;
    if ((BLDS[B->def].flags & BF_FUEL) && B->fuel <= 0) return 0;
    int it = bld_interact_tile(B);
    if (it < 0) it = IDX(B->x, B->y);
    if (!map_standable(it) && B->def != BD_CRAFTSPOT && B->def != BD_BUTCHERSPOT) return 0;
    if (!map_reachable(pawn_tile(p), it) || G->fire[it] || G->fog[it]) return 0;
    if (!area_allowed(p, it)) return 0;
    return 1;
}

static int wg_bills(Pawn *p, int wk) {
    int from = pawn_tile(p);
    int order[64], n = 0;
    for (int i = 0; i < bldsHigh && n < 64; i++) {
        Bld *B = &G->blds[i];
        if (!B->used || B->state != BS_DONE || !B->nbills) continue;
        order[n++] = i;
    }
    for (int a = 0; a < n; a++)
        for (int b = a + 1; b < n; b++)
            if (dist2_t(from, IDX(G->blds[order[b]].x, G->blds[order[b]].y)) < dist2_t(from, IDX(G->blds[order[a]].x, G->blds[order[a]].y))) {
                int t = order[a];
                order[a] = order[b];
                order[b] = t;
            }
    for (int k = 0; k < n; k++) {
        int bi = order[k];
        Bld *B = &G->blds[bi];
        int checked = 0;
        for (int q = 0; q < B->nbills; q++) {
            Bill *L = &G->bills[B->bills[q]];
            if (!L->used || L->suspended) continue;
            const RecipeDef *R = &RECIPES[L->recipe];
            if (R->workType != wk) continue;
            if (!recipe_available(L->recipe)) continue;
            if (p->skill[R->skill] < R->minSkill) continue;
            if (L->mode == BILL_COUNT && L->count <= 0) continue;
            if (L->mode == BILL_UNTIL && count_item(R->outItem) >= L->target) continue;
            if (!checked) {
                if (!bench_usable(p, bi)) break;
                checked = 1;
            }
            if (!bill_satisfiable(p, bi, R, L->radius, L->stuff ? stuff_item(L->stuff) : 0)) continue;
            job_set(p, JB_BILL, tfmt("%c%s.", R->name[0] - 32, R->name + 1));
            if (!rb(p, bi)) { p->job.type = JB_NONE; return 0; }
            p->job.thA = bi;
            p->job.bill = B->bills[q];
            p->job.total = (int)R->work;
            return 1;
        }
    }
    return 0;
}

static int wg_construct(Pawn *p) {
    int from = pawn_tile(p);
    int best = -1, kind = 0, bestItem = -1, bestCount = 0, bestSlot = 0;
    float bd = 1e9f;
    for (int i = 0; i < bldsHigh; i++) {
        Bld *B = &G->blds[i];
        if (!B->used || B->faction != FAC_PLAYER) continue;
        int t = IDX(B->x, B->y);
        if (B->state == BS_DONE) {
            if (B->decon) {
                if (B->resv) continue;
                float d = dist_t(from, t);
                if (d < bd && map_reachable(from, t)) { bd = d; best = i; kind = 3; }
            } else if (B->hp < B->hpMax * 0.98f && (G->area[t] & AREA_HOME) && !B->resv && B->def != BD_DROPPOD) {
                float d = dist_t(from, t) + 10;
                if (d < bd && map_reachable(from, t)) { bd = d; best = i; kind = 4; }
            }
            continue;
        }
        if (B->resv) continue;
        float d = dist_t(from, t) - ((BLDS[B->def].flags & BF_DOOR) ? 25 : 0);
        if (d >= bd || !map_reachable(from, t)) continue;
        if (B->contents >= 0 && B->have[0] == 0) {
            Item *ci = &G->items[B->contents];
            if (!ci->used || ci->tile < 0) continue;
            if (!map_reachable(from, ci->tile)) continue;
            bd = d;
            best = i;
            kind = 1;
            bestItem = B->contents;
            bestCount = 1;
            bestSlot = 1;
            continue;
        }
        int needItem, needCount;
        int slot = bld_needs_material(B, &needItem, &needCount);
        if (slot) {
            int found = -1;
            float fd = 1e9f;
            for (int k = 0; k < itemsHigh; k++) {
                Item *it = &G->items[k];
                if (!it->used || it->tile < 0 || it->def != needItem || it->forbidden || it->resv || G->fog[it->tile]) continue;
                float dd = dist_t(from, it->tile);
                if (dd < fd && map_reachable(from, it->tile)) { fd = dd; found = k; }
            }
            if (found < 0) continue;
            bd = d;
            best = i;
            kind = 1;
            bestItem = found;
            bestCount = needCount;
            bestSlot = slot;
            continue;
        }
        bd = d;
        best = i;
        kind = 2;
    }
    refresh_caches();
    int bestTile = -1, tkind = 0, tItem = -1, tCount = 0;
    for (int k = 0; k < nFloorBp; k++) {
        int t = floorTiles[k];
        if (G->resv[t]) continue;
        float d = dist_t(from, t);
        if (d >= bd) continue;
        if (!map_reachable(from, t)) continue;
        int isCond = G->conduit[t] >= 2 && !G->fbDef[t];
        int needDef = 0, needCnt = 0;
        if (isCond) {
            if (G->conduit[t] == 2) { needDef = IT_STEEL; needCnt = 1; }
        } else {
            int f = G->fbDef[t];
            int cd = FLOOR_COST_ITEM[f];
            if (cd < 0) cd = stuff_item(G->fbStuff[t]);
            if (cd > 0 && G->fbHave[t] < FLOOR_COST[f]) { needDef = cd; needCnt = FLOOR_COST[f] - G->fbHave[t]; }
        }
        if (needDef) {
            int found = -1;
            float fd = 1e9f;
            for (int i = 0; i < itemsHigh; i++) {
                Item *it = &G->items[i];
                if (!it->used || it->tile < 0 || it->def != needDef || it->forbidden || it->resv || G->fog[it->tile]) continue;
                float dd = dist_t(from, it->tile);
                if (dd < fd && map_reachable(from, it->tile)) { fd = dd; found = i; }
            }
            if (found < 0) continue;
            bd = d;
            bestTile = t;
            tkind = 1;
            tItem = found;
            tCount = needCnt;
        } else {
            bd = d;
            bestTile = t;
            tkind = 2;
        }
    }
    for (int k = 0; k < nRoof; k++) {
        int t = roofTiles[k];
        if (G->resv[t]) continue;
        float d = dist_t(from, t) + 4;
        if (d >= bd || !map_reachable(from, t)) continue;
        if (!G->roof[t]) {
            int sup = 0, x0 = TX(t), y0 = TY(t);
            for (int dy = -6; dy <= 6 && !sup; dy++)
                for (int dx = -6; dx <= 6; dx++)
                    if (INB(x0 + dx, y0 + dy) && map_is_wall(IDX(x0 + dx, y0 + dy))) { sup = 1; break; }
            if (!sup) continue;
        }
        bd = d;
        bestTile = t;
        tkind = 3;
    }
    if (bestTile >= 0 && tkind) {
        int t = bestTile;
        if (tkind == 1) {
            job_set(p, JB_DELIVER_FLOOR, "Hauling materials.");
            rt(p, t);
            ri(p, tItem);
            p->job.tileA = t;
            p->job.thA = tItem;
            p->job.count = tCount;
            return 1;
        }
        if (tkind == 2) {
            job_set(p, JB_BUILD_FLOOR, G->fbDef[t] == FL_SMOOTH ? "Smoothing stone." : G->fbDef[t] ? tfmt("Building %s.", FLOOR_NAMES[G->fbDef[t]]) : "Building power conduit.");
            rt(p, t);
            p->job.tileA = t;
            return 1;
        }
        job_set(p, JB_ROOF, G->roof[t] ? "Removing roof." : "Building roof.");
        rt(p, t);
        p->job.tileA = t;
        p->job.extra = G->roof[t] ? 1 : 0;
        return 1;
    }
    if (best < 0) return 0;
    Bld *B = &G->blds[best];
    if (kind == 1) {
        job_set(p, JB_DELIVER, tfmt("Hauling materials to %s.", BLDS[B->def].name));
        if (!ri(p, bestItem)) { p->job.type = JB_NONE; return 0; }
        rb(p, best);
        p->job.thA = bestItem;
        p->job.thB = best;
        p->job.count = bestCount;
        p->job.extra = bestSlot;
        return 1;
    }
    if (kind == 2) {
        job_set(p, JB_BUILD, tfmt("Building %s.", BLDS[B->def].name));
        rb(p, best);
        p->job.thB = best;
        return 1;
    }
    if (kind == 3) {
        job_set(p, JB_DECONSTRUCT, tfmt("Deconstructing %s.", BLDS[B->def].name));
        rb(p, best);
        p->job.thA = best;
        return 1;
    }
    job_set(p, JB_REPAIR, tfmt("Repairing %s.", BLDS[B->def].name));
    rb(p, best);
    p->job.thA = best;
    return 1;
}

static int can_sow_now(int t) {
    float T = map_temp(t);
    if (T < 1 || T > 55) return 0;
    return 1;
}

static int grow_plant_for(int t) {
    int b = G->bldAt[t] - 1;
    if (b >= 0 && G->blds[b].def == BD_HYDROPONICS) return (int)G->blds[b].target > 0 && (int)G->blds[b].target < PL_COUNT ? (int)G->blds[b].target : PL_RICE;
    int z = G->zone[t];
    if (z > 0) return G->zones[z - 1].plant;
    return 0;
}

static int wg_grow(Pawn *p) {
    refresh_caches();
    int from = pawn_tile(p), best = -1, kind = 0;
    float bd = 1e9f;
    for (int k = 0; k < nGrow; k++) {
        int t = growTiles[k];
        if (G->resv[t]) continue;
        float d = dist_t(from, t);
        if (d >= bd) continue;
        int want = grow_plant_for(t);
        int z = G->zone[t];
        int pl = G->plant[t];
        int kk = 0;
        if (pl && pl == want && G->growth[t] >= 1.0f) kk = 1;
        else if (pl && pl != want) kk = 3;
        else if (!pl && want && (z <= 0 || G->zones[z - 1].allowSow) && map_fertility(t) >= PLANTS[want].minFert && !G->itemAt[t] && can_sow_now(t) &&
                 p->skill[SK_PLANTS] >= PLANTS[want].sowSkill && research_done(PLANTS[want].research)) {
            int b = G->bldAt[t] - 1;
            if (b >= 0 && G->blds[b].def != BD_HYDROPONICS) continue;
            kk = 2;
        }
        if (!kk) continue;
        if (!map_reachable(from, t)) continue;
        bd = d;
        best = t;
        kind = kk;
    }
    if (best < 0) return 0;
    int want = grow_plant_for(best);
    if (kind == 1) job_set(p, JB_HARVEST, tfmt("Harvesting %s.", PLANTS[want].name));
    else if (kind == 3) job_set(p, JB_CUT, tfmt("Cutting %s.", PLANTS[G->plant[best]].name));
    else job_set(p, JB_SOW, tfmt("Sowing %s.", PLANTS[want].name));
    rt(p, best);
    p->job.tileA = best;
    p->job.extra = want;
    return 1;
}

static int wg_mine(Pawn *p) {
    refresh_caches();
    int from = pawn_tile(p), best = -1;
    float bd = 1e9f;
    for (int k = 0; k < nMine; k++) {
        int t = mineTiles[k];
        if (G->resv[t] || !G->rock[t]) continue;
        float d = dist_t(from, t);
        if (d >= bd || ai_ignored(p, t)) continue;
        int adj;
        if (!map_adjacent_standable(from, t, &adj)) continue;
        bd = d;
        best = t;
    }
    if (best < 0) return 0;
    job_set(p, JB_MINE, tfmt("Mining %s.", G->ore[best] ? ORE_NAMES[G->ore[best]] : ROCK_NAMES[G->rockType[best]]));
    rt(p, best);
    p->job.tileA = best;
    return 1;
}

static int wg_plantcut(Pawn *p) {
    refresh_caches();
    int from = pawn_tile(p), best = -1;
    float bd = 1e9f;
    for (int k = 0; k < nCut; k++) {
        int t = cutTiles[k];
        if (G->resv[t] || !G->plant[t]) continue;
        float d = dist_t(from, t);
        if (d >= bd || ai_ignored(p, t)) continue;
        if (!map_reachable(from, t)) continue;
        bd = d;
        best = t;
    }
    if (best < 0) return 0;
    const PlantDef *P = &PLANTS[G->plant[best]];
    int harvest = (G->plantFlags[best] & PF_HARVEST) && P->harvestItem && G->growth[best] >= 0.95f;
    job_set(p, harvest ? JB_HARVEST : JB_CUT, tfmt("%s %s.", harvest ? "Harvesting" : P->kind == PK_TREE ? "Chopping down" : "Cutting", P->name));
    rt(p, best);
    p->job.tileA = best;
    p->job.extra = G->plant[best];
    return 1;
}

static int wg_clean(Pawn *p) {
    refresh_caches();
    int from = pawn_tile(p), best = -1;
    float bd = 1e9f;
    for (int k = 0; k < nFilth; k++) {
        int t = filthTiles[k];
        if (G->resv[t] || !G->filthAmt[t]) continue;
        float d = dist_t(from, t) - (map_outdoors(t) ? 0 : 15);
        if (d >= bd || !map_reachable(from, t)) continue;
        bd = d;
        best = t;
    }
    if (best < 0) return 0;
    job_set(p, JB_CLEAN, "Cleaning.");
    rt(p, best);
    p->job.tileA = best;
    return 1;
}

static int wg_research(Pawn *p) {
    if (G->curResearch < 0 || G->researched[G->curResearch]) return 0;
    int needHi = RESEARCH[G->curResearch].bench;
    int from = pawn_tile(p), best = -1;
    float bd = 1e9f;
    for (int i = 0; i < bldsHigh; i++) {
        Bld *B = &G->blds[i];
        if (!B->used || B->state != BS_DONE || (B->def != BD_RESEARCH && B->def != BD_RESEARCH_HI)) continue;
        if (needHi && B->def != BD_RESEARCH_HI) continue;
        if (B->resv) continue;
        if (B->def == BD_RESEARCH_HI && !B->powered) continue;
        int it = bld_interact_tile(B);
        if (it < 0 || !map_standable(it)) continue;
        float d = dist_t(from, it);
        if (d < bd && map_reachable(from, it) && area_allowed(p, it)) { bd = d; best = i; }
    }
    if (best < 0) return 0;
    job_set(p, JB_RESEARCH, tfmt("Researching %s.", RESEARCH[G->curResearch].name));
    rb(p, best);
    p->job.thA = best;
    return 1;
}

static int wg_haul(Pawn *p) {
    int from = pawn_tile(p);
    for (int i = 0; i < bldsHigh; i++) {
        Bld *B = &G->blds[i];
        if (!B->used || B->state != BS_DONE || !(BLDS[B->def].flags & BF_FUEL) || B->resv || B->faction != FAC_PLAYER) continue;
        float cap = BLDS[B->def].fuelCap;
        if (B->fuel > cap * 0.3f && !(B->fuel < cap - 20 && dist_t(from, IDX(B->x, B->y)) < 8)) continue;
        int t = IDX(B->x, B->y);
        if (!map_reachable(from, t)) continue;
        int wood = -1;
        float wd = 1e9f;
        for (int k = 0; k < itemsHigh; k++) {
            Item *it = &G->items[k];
            if (!it->used || it->tile < 0 || it->def != IT_WOOD || it->forbidden || it->resv || G->fog[it->tile]) continue;
            float d = dist_t(from, it->tile);
            if (d < wd && map_reachable(from, it->tile)) { wd = d; wood = k; }
        }
        if (wood < 0) break;
        job_set(p, JB_REFUEL, tfmt("Refueling %s.", BLDS[B->def].name));
        rb(p, i);
        ri(p, wood);
        p->job.thA = i;
        p->job.thB = wood;
        p->job.count = (int)(cap - B->fuel);
        return 1;
    }
    int graves[32], ng = 0;
    for (int i = 0; i < bldsHigh && ng < 32; i++) {
        Bld *B = &G->blds[i];
        if (B->used && B->def == BD_GRAVE && B->state == BS_DONE && B->contents < 0 && !B->resv) graves[ng++] = i;
    }
    int maxPrio = 0;
    for (int z = 0; z < MAXZONE; z++)
        if (G->zones[z].used && G->zones[z].type != ZN_GROW && G->zones[z].prio + 1 > maxPrio) maxPrio = G->zones[z].prio + 1;
    for (int i = 0; i < bldsHigh && maxPrio < 3; i++)
        if (G->blds[i].used && G->blds[i].state == BS_DONE && (BLDS[G->blds[i].def].flags & BF_STORAGE)) maxPrio = 3;
    if (!maxPrio && !ng) return 0;
#define NCAND 16
    int cand[NCAND], nc = 0;
    float cd[NCAND];
    for (int i = 0; i < itemsHigh; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->tile < 0 || it->forbidden || it->resv || G->fog[it->tile]) continue;
        if (G->resv[it->tile]) continue;
        float d = (float)dist2_t(from, it->tile);
        if (nc == NCAND && d >= cd[NCAND - 1]) continue;
        if (!(it->def == IT_CORPSE && ng > 0) && stock_priority_at(it->tile, it) >= maxPrio) continue;
        int pos = nc < NCAND ? nc++ : NCAND - 1;
        while (pos > 0 && cd[pos - 1] > d) {
            cand[pos] = cand[pos - 1];
            cd[pos] = cd[pos - 1];
            pos--;
        }
        cand[pos] = i;
        cd[pos] = d;
    }
    for (int k = 0; k < nc; k++) {
        int i = cand[k];
        Item *it = &G->items[i];
        if (!map_reachable(from, it->tile) || ai_ignored(p, it->tile)) continue;
        if (it->def == IT_CORPSE && ng > 0 && it->corpse >= 0 && G->pawns[it->corpse].kind == KND_HUMAN) {
            int g = graves[0];
            job_set(p, JB_BURY, "Burying a corpse.");
            ri(p, i);
            rb(p, g);
            p->job.thA = i;
            p->job.thB = g;
            return 1;
        }
        int cur = stock_priority_at(it->tile, it);
        int prio;
        int dest = stock_best_cell(it, from, cur, &prio);
        if (dest < 0) continue;
        job_set(p, JB_HAUL, tfmt("Hauling %s.", item_label(it)));
        if (!ri(p, i)) { p->job.type = JB_NONE; continue; }
        rt(p, dest);
        p->job.thA = i;
        p->job.tileB = dest;
        int room = ITEMS[it->def].stack;
        int ex = G->itemAt[dest] - 1;
        if (ex >= 0) room = ITEMS[it->def].stack - G->items[ex].count;
        p->job.count = it->count < room ? it->count : room;
        return 1;
    }
    return 0;
}

int work_find(Pawn *p) {
    refresh_caches();
    int order[WK_COUNT], n = 0;
    for (int pr = 1; pr <= 4; pr++)
        for (int w = 0; w < WK_COUNT; w++)
            if (p->pri[w] == pr && !(p->noWork & (1u << w))) order[n++] = w;
    for (int k = 0; k < n; k++) {
        int w = order[k];
        int ok = 0;
        switch (w) {
        case WK_FIREFIGHT: ok = wg_firefight(p); break;
        case WK_DOCTOR: ok = wg_doctor(p); break;
        case WK_WARDEN: ok = wg_warden(p); break;
        case WK_HANDLE: ok = wg_handle(p); break;
        case WK_COOK: ok = wg_bills(p, WK_COOK); break;
        case WK_HUNT: ok = pawn_capable_violence(p) && wg_hunt(p); break;
        case WK_CONSTRUCT: ok = wg_construct(p); break;
        case WK_GROW: ok = wg_grow(p); break;
        case WK_MINE: ok = wg_mine(p); break;
        case WK_PLANTCUT: ok = wg_plantcut(p); break;
        case WK_SMITH: ok = wg_bills(p, WK_SMITH); break;
        case WK_TAILOR: ok = wg_bills(p, WK_TAILOR); break;
        case WK_ART: ok = wg_bills(p, WK_ART); break;
        case WK_CRAFT: ok = wg_bills(p, WK_CRAFT); break;
        case WK_HAUL: ok = wg_haul(p); break;
        case WK_CLEAN: ok = wg_clean(p); break;
        case WK_RESEARCH: ok = wg_research(p); break;
        }
        if (ok) return 1;
    }
    return 0;
}

static float work_speed_for(Pawn *p, int skill) { return pawn_work_speed(p, skill); }

static int quality_roll(int skill) {
    float q = skill / 4.2f + rnd_range(-1.2f, 1.2f);
    int qi = clampi((int)floorf(q + 0.5f), 0, 5);
    if (skill >= 18 && chance(0.03f)) qi = QL_LEGENDARY;
    return qi;
}

static void deposit_carry_into(Pawn *p, int bench) {
    if (p->carry < 0) return;
    int c = p->carry;
    Item *it = &G->items[c];
    p->carry = -1;
    it->holder = -1;
    for (int i = 0; i < itemsHigh; i++) {
        Item *o = &G->items[i];
        if (i != c && o->used && o->inBld == bench && o->def == it->def && o->stuff == it->stuff && ITEMS[it->def].stack > 1) {
            o->count += it->count;
            it->used = 0;
            return;
        }
    }
    it->inBld = (int16_t)bench;
}

static void bill_complete(Pawn *p, int bench, Bill *L) {
    const RecipeDef *R = &RECIPES[L->recipe];
    Bld *B = &G->blds[bench];
    int out = R->outItem, cnt = R->outCount, stuff = 0, extraDef = 0, extraCnt = 0;
    for (int s = 0; s < 3; s++) {
        int type = R->ingType[s];
        if (!type) continue;
        float need = (float)R->ingCount[s];
        for (int i = 0; i < itemsHigh && need > 0.001f; i++) {
            Item *it = &G->items[i];
            if (!it->used || it->inBld != bench || !ing_matches(type, R->ingItem[s], it)) continue;
            if (R->stuffSlot == s && !stuff) stuff = ITEMS[it->def].stuff;
            if (type == ING_CORPSE) {
                Pawn *dead = &G->pawns[it->corpse];
                const SpeciesDef *S = &SPECIES[dead->species];
                cnt = (int)(S->meat * (1 - it->quality / 100.0f) * (it->rot > 2.5f * TICKS_DAY ? 0.3f : 1.0f) * clampf(0.75f + p->skill[SK_COOKING] * 0.02f, 0.75f, 1.1f));
                extraDef = S->leather == ST_WOOL ? IT_WOOL : IT_LEATHER;
                extraCnt = (int)(S->size * 28 + 4);
                dead->used = 0;
                item_destroy(i);
                need = 0;
                continue;
            }
            if (type == ING_CHUNK) {
                out = IT_BLOCK_GRANITE + (it->def - IT_CHUNK_GRANITE);
                item_destroy(i);
                need = 0;
                continue;
            }
            float per = ing_nutrition(type) ? ITEMS[it->def].nutrition * 100 : 1;
            int take = (int)ceilf(need / per - 0.0001f);
            if (take >= it->count) {
                need -= it->count * per;
                item_destroy(i);
            } else {
                it->count -= take;
                need -= take * per;
            }
        }
    }
    int q = (ITEMS[out].flags & IF_QUALITY) ? quality_roll(p->skill[R->skill]) : 0;
    if (!(ITEMS[out].flags & IF_STUFFED)) stuff = 0;
    int t = bld_interact_tile(B);
    if (t < 0) t = pawn_tile(p);
    if (cnt > 0) item_spawn_near(out, cnt, t, stuff, q);
    if (extraCnt > 0) item_spawn_near(extraDef, extraCnt, t, 0, 0);
    if (L->mode == BILL_COUNT && L->count > 0) L->count--;
    L->done++;
    if (q >= QL_MASTER && (ITEMS[out].flags & IF_QUALITY)) {
        letter_add(LT_GOOD, tfmt("%s %s", q == QL_LEGENDARY ? "Legendary" : "Masterwork", ITEMS[out].name),
                   tfmt("%s has crafted a %s %s.", pawn_name(p), QUALITY_NAMES[q], item_def_name(out, stuff)), t, pidx(p), LC_NONE);
    }
}

static void place_plant_yield(int t, int item, int count) {
    if (count > 0) item_spawn_near(item, count, t, 0, 0);
}

int work_job_tick(Pawn *p) {
    Job *j = &p->job;
    int r, me = pidx(p);
    switch (j->type) {
    case JB_HAUL: {
        Item *it = &G->items[j->thA];
        if (j->stage == 0) {
            if (!it->used || it->tile < 0) return 0;
            r = go(p, it->tile, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            int c = carry_take(p, j->thA, j->count > 0 ? j->count : it->count);
            if (c < 0) return 0;
            j->thA = c;
            j->stage = 1;
            return 1;
        }
        r = go(p, j->tileB, 0);
        if (r < 0) {
            haul_drop_carry(p);
            ai_end_job(p, 0);
            return 1;
        }
        if (r == 0) return 1;
        if (p->carry >= 0) {
            int c = p->carry, t = j->tileB;
            Item *ci = &G->items[c];
            int ex = G->itemAt[t] - 1;
            if (ex < 0) {
                p->carry = -1;
                ci->holder = -1;
                item_place(c, t);
            } else if (G->items[ex].def == ci->def && ITEMS[ci->def].stack > 1 && G->items[ex].stuff == ci->stuff) {
                int room = ITEMS[ci->def].stack - G->items[ex].count;
                int add = ci->count < room ? ci->count : room;
                G->items[ex].count += add;
                ci->count -= add;
                if (ci->count <= 0) { p->carry = -1; ci->used = 0; }
                else haul_drop_carry(p);
            } else haul_drop_carry(p);
        }
        ai_end_job(p, 1);
        return 1;
    }
    case JB_DELIVER: {
        Bld *B = &G->blds[j->thB];
        if (!B->used || B->state == BS_DONE) {
            if (p->carry >= 0) haul_drop_carry(p);
            return 0;
        }
        if (j->stage == 0) {
            Item *it = &G->items[j->thA];
            if (!it->used || it->tile < 0) return 0;
            r = go(p, it->tile, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            int c = carry_take(p, j->thA, B->contents == j->thA ? 1 : (j->count < it->count ? j->count : it->count));
            if (c < 0) return 0;
            j->thA = c;
            j->stage = 1;
            return 1;
        }
        r = go(p, IDX(B->x + B->w / 2, B->y + B->h / 2), 1);
        if (r < 0) { haul_drop_carry(p); ai_end_job(p, 0); return 1; }
        if (r == 0) return 1;
        if (p->carry >= 0) {
            int c = p->carry;
            Item *ci = &G->items[c];
            if (B->contents == c) {
                p->carry = -1;
                ci->holder = -1;
                ci->inBld = (int16_t)j->thB;
                B->have[0] = 1;
            } else {
                int slot = j->extra - 1;
                if (slot >= 0 && slot < 3) {
                    int need = bld_cost_count(B, slot) - B->have[slot];
                    int give = ci->count < need ? ci->count : need;
                    B->have[slot] += give;
                    ci->count -= give;
                    if (ci->count <= 0) { p->carry = -1; ci->used = 0; }
                    else haul_drop_carry(p);
                } else haul_drop_carry(p);
            }
            if (B->state == BS_BLUEPRINT) {
                B->state = BS_FRAME;
                pathDirty = 1;
                for (int y = B->y; y < B->y + B->h; y++)
                    for (int x = B->x; x < B->x + B->w; x++) {
                        int t = IDX(x, y);
                        if (G->plant[t] && PLANTS[G->plant[t]].kind != PK_GRASS) map_kill_plant(t);
                    }
            }
        }
        ai_end_job(p, 1);
        return 1;
    }
    case JB_BUILD: {
        Bld *B = &G->blds[j->thB];
        if (!B->used || B->state == BS_DONE) return 0;
        if (bld_needs_material(B, NULL, NULL)) return 0;
        if (j->stage == 0) {
            r = go(p, IDX(B->x + B->w / 2, B->y + B->h / 2), 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            if (B->state == BS_BLUEPRINT) B->state = BS_FRAME;
            return 1;
        }
        float sp = work_speed_for(p, SK_CONSTRUCT);
        B->work += sp;
        B->hp = fmaxf(B->hp, B->hpMax * clampf(B->work / B->total, 0.1f, 1));
        pawn_learn(p, SK_CONSTRUCT, 0.09f);
        if ((G->tick + me) % 34 == 0) sfx_at(chance(0.7f) ? SFX_HAMMER : SFX_SAW, B->x + B->w * 0.5f, B->y + B->h * 0.5f, 0.45f);
        int dx = B->x + B->w / 2 - p->x, dy = B->y + B->h / 2 - p->y;
        if (abs(dx) >= abs(dy)) p->dir = dx > 0 ? 1 : dx < 0 ? 3 : p->dir;
        else p->dir = dy > 0 ? 0 : 2;
        if (B->work >= B->total) {
            if (p->skill[SK_CONSTRUCT] < 3 && chance(0.08f) && !G->godMode && B->contents < 0) {
                for (int s = 0; s < 3; s++) B->have[s] /= 2;
                B->work = 0;
                message_add(tfmt("%s failed to build the %s. Some materials were wasted.", pawn_name(p), BLDS[B->def].name), (Color){230, 180, 120, 255});
                ai_end_job(p, 0);
                return 1;
            }
            if (B->contents >= 0) {
                Item *ci = &G->items[B->contents];
                if (ci->used) {
                    B->stuff = ci->stuff;
                    B->quality = ci->quality;
                    ci->inBld = -1;
                    item_destroy(B->contents);
                }
                B->contents = -1;
            }
            bld_finish(j->thB);
            work_invalidate();
            ai_end_job(p, 1);
        }
        return 1;
    }
    case JB_DECONSTRUCT: {
        Bld *B = &G->blds[j->thA];
        if (!B->used) return 0;
        if (j->stage == 0) {
            r = go(p, IDX(B->x + B->w / 2, B->y + B->h / 2), 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            j->total = (int)fmaxf(60, B->total * 0.5f);
            return 1;
        }
        j->work += (int)(work_speed_for(p, SK_CONSTRUCT) * 10);
        pawn_learn(p, SK_CONSTRUCT, 0.05f);
        if ((G->tick + me) % 40 == 0) sfx_at(SFX_HAMMER, B->x + 0.5f, B->y + 0.5f, 0.4f);
        if (j->work >= j->total * 10) {
            int def = B->def;
            bld_destroy(j->thA, 1, 0);
            if (def == BD_SHIPCHUNK || def == BD_DROPPOD) message_add("Salvaged the wreckage.", (Color){200, 220, 200, 255});
            ai_end_job(p, 1);
        }
        return 1;
    }
    case JB_REPAIR: {
        Bld *B = &G->blds[j->thA];
        if (!B->used || B->hp >= B->hpMax) return 0;
        if (j->stage == 0) {
            r = go(p, IDX(B->x, B->y), 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            return 1;
        }
        B->hp = fminf(B->hpMax, B->hp + 0.8f * work_speed_for(p, SK_CONSTRUCT));
        pawn_learn(p, SK_CONSTRUCT, 0.04f);
        if ((G->tick + me) % 40 == 0) sfx_at(SFX_HAMMER, B->x + 0.5f, B->y + 0.5f, 0.35f);
        if (B->hp >= B->hpMax) ai_end_job(p, 1);
        return 1;
    }
    case JB_MINE: {
        int t = j->tileA;
        if (!G->rock[t]) return 0;
        if (j->stage == 0) {
            r = go(p, t, 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            return 1;
        }
        float sp = work_speed_for(p, SK_MINING) * 1.1f;
        int hp = G->rockHP[t] - (int)(sp + rndf());
        G->rockHP[t] = (uint16_t)clampi(hp, 0, 65535);
        pawn_learn(p, SK_MINING, 0.08f);
        int dx = TX(t) - p->x, dy = TY(t) - p->y;
        if (abs(dx) >= abs(dy)) p->dir = dx > 0 ? 1 : 3;
        else p->dir = dy > 0 ? 0 : 2;
        if ((G->tick + me) % 45 == 0) {
            sfx_at(SFX_MINE, TX(t) + 0.5f, TY(t) + 0.5f, 0.5f);
            mote_add(2, TX(t) + 0.5f - dx * 0.4f, TY(t) + 0.5f - dy * 0.4f, "", (Color){150, 140, 130, 180});
        }
        if (G->rockHP[t] == 0) {
            map_mine_tile(t, p);
            work_invalidate();
            ai_end_job(p, 1);
        }
        return 1;
    }
    case JB_SOW:
    case JB_HARVEST:
    case JB_CUT: {
        int t = j->tileA;
        if (j->type != JB_SOW && !G->plant[t]) return 0;
        if (j->type == JB_SOW && G->plant[t]) return 0;
        if (j->stage == 0) {
            int adj = !map_standable(t) ? 1 : 0;
            r = go(p, t, adj);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            const PlantDef *P = &PLANTS[G->plant[t] ? G->plant[t] : j->extra];
            if (j->type == JB_SOW) j->total = 170;
            else if (j->type == JB_HARVEST) j->total = P->kind == PK_CROP ? 220 : 180;
            else j->total = P->kind == PK_TREE ? (int)(350 + 600 * G->growth[t]) : P->kind == PK_GRASS ? 40 : 120;
            return 1;
        }
        j->work += (int)(work_speed_for(p, SK_PLANTS) * 10);
        pawn_learn(p, SK_PLANTS, 0.06f);
        if (j->type == JB_CUT && PLANTS[G->plant[t]].kind == PK_TREE && (G->tick + me) % 50 == 0) sfx_at(SFX_CHOP, TX(t) + 0.5f, TY(t) + 0.5f, 0.5f);
        if (j->type != JB_CUT && (G->tick + me) % 60 == 0) sfx_at(SFX_HARVEST, TX(t) + 0.5f, TY(t) + 0.5f, 0.25f);
        if (j->work < j->total * 10) return 1;
        if (j->type == JB_SOW) {
            map_set_plant(t, j->extra, 0.02f, PF_SOWN);
        } else if (j->type == JB_HARVEST) {
            const PlantDef *P = &PLANTS[G->plant[t]];
            float yf = clampf(0.7f + p->skill[SK_PLANTS] * 0.025f, 0.6f, 1.2f);
            if (P->kind != PK_CROP) yf = 1;
            int cnt = (int)(P->harvestCount * clampf(G->growth[t], 0, 1) * yf + 0.5f);
            if (cnt < 1) cnt = 1;
            if (chance(0.05f - p->skill[SK_PLANTS] * 0.003f) && P->kind == PK_CROP) {
                cnt = 0;
                message_add(tfmt("%s botched the harvest.", pawn_name(p)), (Color){220, 190, 140, 255});
            }
            place_plant_yield(t, P->harvestItem, cnt);
            if (P->kind == PK_CROP) map_kill_plant(t);
            else {
                G->growth[t] = 0.55f;
                G->plantFlags[t] &= ~PF_HARVEST;
            }
        } else {
            const PlantDef *P = &PLANTS[G->plant[t]];
            int wood = (int)(P->woodYield * G->growth[t] * clampf(0.75f + p->skill[SK_PLANTS] * 0.02f, 0.7f, 1.1f));
            if (P->kind == PK_CROP && P->harvestItem && G->growth[t] > 0.5f) place_plant_yield(t, P->harvestItem, (int)(P->harvestCount * G->growth[t] * 0.5f));
            if (wood > 0) item_spawn_near(IT_WOOD, wood, t, 0, 0);
            map_kill_plant(t);
        }
        work_invalidate();
        ai_end_job(p, 1);
        return 1;
    }
    case JB_BILL: {
        int bench = j->thA;
        Bld *B = &G->blds[bench];
        if (!B->used || B->state != BS_DONE) return 0;
        if (j->bill < 0 || !G->bills[j->bill].used) return 0;
        Bill *L = &G->bills[j->bill];
        const RecipeDef *R = &RECIPES[L->recipe];
        int it = bld_interact_tile(B);
        if (it < 0) it = IDX(B->x, B->y);
        if (j->stage == 0) {
            int slotNeed = -1, sameDef = 0;
            float need = 0;
            for (int s = 0; s < 3; s++) {
                if (!R->ingType[s]) continue;
                int def = 0;
                float have = ing_have(bench, R->ingType[s], R->ingItem[s], &def);
                if (have + 0.001f < R->ingCount[s]) { slotNeed = s; need = R->ingCount[s] - have; sameDef = (R->ingType[s] == ING_TEXTILE || R->ingType[s] == ING_METAL || R->ingType[s] == ING_ARTSTUFF) ? def : 0; break; }
            }
            if (slotNeed < 0) { j->stage = 3; return 1; }
            if (!sameDef && L->stuff && slotNeed == R->stuffSlot) sameDef = stuff_item(L->stuff);
            int f = find_ing(p, R->ingType[slotNeed], R->ingItem[slotNeed], sameDef, bench, L->radius);
            if (f < 0) return 0;
            if (!ri(p, f)) return 0;
            Item *fi = &G->items[f];
            int units = ing_nutrition(R->ingType[slotNeed]) ? (int)ceilf(need / (ITEMS[fi->def].nutrition * 100) - 0.0001f) : (int)ceilf(need);
            if (units < 1) units = 1;
            j->thB = f;
            j->count = units;
            j->stage = 1;
            return 1;
        }
        if (j->stage == 1) {
            Item *fi = &G->items[j->thB];
            if (!fi->used || fi->tile < 0) { j->stage = 0; return 1; }
            r = go(p, fi->tile, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            int c = carry_take(p, j->thB, j->count < fi->count ? j->count : fi->count);
            if (c < 0) return 0;
            j->stage = 2;
            return 1;
        }
        if (j->stage == 2) {
            r = go(p, it, 0);
            if (r < 0) { haul_drop_carry(p); return 0; }
            if (r == 0) return 1;
            deposit_carry_into(p, bench);
            j->stage = 0;
            return 1;
        }
        if (j->stage == 3) {
            r = go(p, it, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 4;
            j->work = 0;
            return 1;
        }
        if ((BLDS[B->def].flags & BF_POWERUSE) && !B->powered) { pawn_set_status(p, "Waiting for power."); return 0; }
        if ((BLDS[B->def].flags & BF_FUEL) && B->fuel <= 0) return 0;
        int dx = B->x + B->w / 2 - p->x, dy = B->y + B->h / 2 - p->y;
        if (abs(dx) >= abs(dy)) p->dir = dx > 0 ? 1 : dx < 0 ? 3 : 0;
        else p->dir = dy > 0 ? 0 : 2;
        float sp = work_speed_for(p, R->skill);
        if (B->def == BD_CRAFTSPOT || B->def == BD_BUTCHERSPOT) sp *= 0.6f;
        j->work += (int)(sp * 10);
        B->anim = 60;
        if (BLDS[B->def].flags & BF_FUEL) B->fuel = fmaxf(0, B->fuel - BLDS[B->def].fuelRate / (float)TICKS_DAY * 3);
        pawn_learn(p, R->skill, 0.08f);
        if ((G->tick + me) % 50 == 0) {
            int snd = R->workType == WK_COOK ? SFX_EAT : R->workType == WK_SMITH ? SFX_HAMMER : SFX_SAW;
            sfx_at(snd, B->x + B->w * 0.5f, B->y + B->h * 0.5f, 0.3f);
        }
        if (j->work >= j->total * 10) {
            bill_complete(p, bench, L);
            ai_end_job(p, 1);
        }
        return 1;
    }
    case JB_RESEARCH: {
        Bld *B = &G->blds[j->thA];
        if (!B->used || G->curResearch < 0 || G->researched[G->curResearch]) return 0;
        int it = bld_interact_tile(B);
        if (j->stage == 0) {
            r = go(p, it, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            p->dir = 2;
            return 1;
        }
        if (B->def == BD_RESEARCH_HI && !B->powered) return 0;
        int dx = B->x + B->w / 2 - p->x, dy = B->y + B->h / 2 - p->y;
        if (abs(dx) >= abs(dy)) p->dir = dx > 0 ? 1 : dx < 0 ? 3 : 0;
        else p->dir = dy > 0 ? 0 : 2;
        float sp = work_speed_for(p, SK_INTELLECT) * (B->def == BD_RESEARCH_HI ? 1.3f : 1.0f) * 0.028f;
        if (G->scenario == SCN_TRIBE) sp *= 0.8f;
        G->research[G->curResearch] += sp;
        pawn_learn(p, SK_INTELLECT, 0.08f);
        if (G->research[G->curResearch] >= RESEARCH[G->curResearch].cost) {
            int rr = G->curResearch;
            G->researched[rr] = 1;
            G->research[rr] = (float)RESEARCH[rr].cost;
            G->curResearch = -1;
            letter_add(LT_GOOD, tfmt("Research complete: %s", RESEARCH[rr].name), tfmt("Your researchers have finished %s.\n\n%s\n\nPick a new project in the Research tab.", RESEARCH[rr].name, RESEARCH[rr].desc), -1, -1, LC_NONE);
            sfx_play(SFX_RESEARCH, 0.8f, 1);
            ai_end_job(p, 1);
            return 1;
        }
        if (++j->timer > 2500) ai_end_job(p, 1);
        return 1;
    }
    case JB_TEND: {
        Pawn *q = &G->pawns[j->thA];
        if (!q->used || q->dead) return 0;
        if (j->stage == 0) {
            if (j->thB >= 0 && G->items[j->thB].used && G->items[j->thB].tile >= 0) {
                r = go(p, G->items[j->thB].tile, 0);
                if (r < 0) { j->thB = -1; j->stage = 1; return 1; }
                if (r == 0) return 1;
                int c = carry_take(p, j->thB, 1);
                j->thB = c;
            } else j->thB = -1;
            j->stage = 1;
            return 1;
        }
        if (j->stage == 1) {
            if (q != p) {
                r = go(p, pawn_tile(q), 1);
                if (r < 0) return 0;
                if (r == 0) return 1;
            }
            j->stage = 2;
            j->total = (int)(600 / fmaxf(0.3f, work_speed_for(p, SK_MEDICAL)));
            return 1;
        }
        if (++j->work >= j->total) {
            int med = p->carry;
            if (med >= 0) { G->items[med].holder = -1; p->carry = -1; }
            pawn_tend(q, p, med);
            ai_end_job(p, 1);
        }
        return 1;
    }
    case JB_RESCUE:
    case JB_CAPTURE: {
        Pawn *q = &G->pawns[j->thA];
        if (!q->used || q->dead) { if (q->used) q->carried = 0; return 0; }
        if (!q->downed && !q->carried) return 0;
        Bld *B = &G->blds[j->thB];
        if (!B->used) { q->carried = 0; return 0; }
        if (j->stage == 0) {
            r = go(p, pawn_tile(q), 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            q->carried = 1;
            j->stage = 1;
            return 1;
        }
        q->x = p->x;
        q->y = p->y;
        q->fx = p->fx;
        q->fy = p->fy - 0.25f;
        r = go(p, j->tileA, 0);
        if (r < 0) {
            q->carried = 0;
            return 0;
        }
        if (r == 0) return 1;
        q->carried = 0;
        pawn_teleport(q, j->tileA);
        if (j->type == JB_CAPTURE) {
            q->prisoner = 1;
            q->guest = 0;
            if (q->lord >= 0) { G->lords[q->lord].lost++; q->lord = -1; }
            q->resistance = rnd_range(8, 25) + q->skill[SK_SOCIAL] * 0.5f;
            q->kidnapT = 0;
            q->drafted = 0;
            q->medPolicy = MED_HERBAL;
            if (q->faction != FAC_MECH && G->fac[q->faction].goodwill > -100) G->fac[q->faction].goodwill -= 5;
            message_add(tfmt("%s has been captured.", pawn_name(q)), (Color){200, 220, 255, 255});
        }
        int slot = 0;
        for (int s = 0; s < 2; s++)
            if (bed_slot_tile(B, s) == j->tileA) slot = s;
        if (B->owner[slot] < 0 && !B->medical) {
            B->owner[slot] = (int16_t)j->thA;
            q->bed = (int16_t)j->thB;
        }
        memset(&q->job, 0, sizeof q->job);
        q->job.type = q->downed ? JB_LAYDOWN : JB_SLEEP;
        q->job.extra = 1;
        q->job.stage = 1;
        q->job.thA = j->thB;
        q->job.tileA = j->tileA;
        if (j->type == JB_RESCUE) pawn_add_thought(q, TH_RESCUED, me);
        ai_end_job(p, 1);
        return 1;
    }
    case JB_FEED: {
        Pawn *q = &G->pawns[j->thA];
        if (!q->used || q->dead) return 0;
        if (j->stage == 0) {
            Item *f = &G->items[j->thB];
            if (!f->used || f->tile < 0) return 0;
            r = go(p, f->tile, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            int c = carry_take(p, j->thB, item_nutrition_units(j->thB, 1.0f - q->food));
            if (c < 0) return 0;
            j->thB = c;
            j->stage = 1;
            return 1;
        }
        if (j->stage == 1) {
            r = go(p, pawn_tile(q), 1);
            if (r < 0) { haul_drop_carry(p); return 0; }
            if (r == 0) return 1;
            j->stage = 2;
            j->timer = 200;
            return 1;
        }
        if (--j->timer > 0) return 1;
        if (p->carry >= 0) {
            if (q->downed || pawn_in_bed(q)) {
                int c = p->carry;
                p->carry = -1;
                G->items[c].holder = (int16_t)j->thA;
                eat_finish(q, c, 0);
            } else haul_drop_carry(p);
        }
        ai_end_job(p, 1);
        return 1;
    }
    case JB_CHAT_PRISONER: {
        Pawn *q = &G->pawns[j->thA];
        if (!q->used || q->dead || !q->prisoner) return 0;
        if (j->stage == 0) {
            r = go(p, pawn_tile(q), 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            j->timer = 300;
            p->bubbleKind = 0;
            p->bubbleT = 200;
            return 1;
        }
        if (--j->timer > 0) return 1;
        q->kidnapT = (float)(G->tick + TICKS_DAY / 3);
        pawn_learn(p, SK_SOCIAL, 150);
        if (q->resistance > 0) {
            float red = (0.6f + p->skill[SK_SOCIAL] * 0.14f) * rnd_range(0.8f, 1.2f) * (pawn_has_trait(p, TRT_STRIKING) ? 1.2f : pawn_has_trait(p, TRT_HOMELY) ? 0.8f : 1.0f);
            q->resistance = fmaxf(0, q->resistance - red);
            mote_add(4, q->fx, q->fy - 0.6f, tfmt("resistance %.1f", q->resistance), (Color){200, 220, 255, 255});
        } else {
            float ch = clampf(0.3f + p->skill[SK_SOCIAL] * 0.03f + q->mood * 0.2f, 0.1f, 0.95f);
            if (chance(ch)) {
                pawn_recruit(q);
                letter_add(LT_GOOD, tfmt("%s recruited", pawn_name(q)), tfmt("%s has been convinced to join your colony.", pawn_full_name(q)), pawn_tile(q), j->thA, LC_NONE);
            } else mote_add(4, q->fx, q->fy - 0.6f, "recruit failed", (Color){230, 200, 160, 255});
        }
        ai_end_job(p, 1);
        return 1;
    }
    case JB_HUNT: {
        Pawn *q = &G->pawns[j->thA];
        if (!q->used || q->dead) { ai_end_job(p, 1); return 1; }
        int w = p->weapon >= 0 ? G->items[p->weapon].def : 0;
        if (!w || WEAPONS[w].melee) return 0;
        float range = WEAPONS[w].range * 0.85f;
        float d = dist_t(pawn_tile(p), pawn_tile(q));
        if (p->moveT == 0 && d <= range && combat_los(pawn_tile(p), pawn_tile(q))) {
            p->target = (int16_t)j->thA;
            pawn_set_status(p, tfmt("Hunting %s.", SPECIES[q->species].name));
            return 1;
        }
        if (j->timer-- <= 0 || p->plen == 0) {
            j->timer = 60;
            if (!ai_path_to(p, pawn_tile(q), 1)) return 0;
        }
        if (ai_move_tick(p) < 0) return 0;
        return 1;
    }
    case JB_TAME:
    case JB_SLAUGHTER:
    case JB_GATHER: {
        Pawn *q = &G->pawns[j->thA];
        if (!q->used || q->dead) return 0;
        if (j->type == JB_TAME && q->tame) return 0;
        if (j->stage == 0) {
            if (j->type == JB_TAME && j->thB >= 0 && G->items[j->thB].used && G->items[j->thB].tile >= 0) {
                r = go(p, G->items[j->thB].tile, 0);
                if (r < 0) { j->thB = -1; j->stage = 1; return 1; }
                if (r == 0) return 1;
                carry_take(p, j->thB, 1);
            }
            j->stage = 1;
            return 1;
        }
        if (j->stage == 1) {
            if (dist_t(pawn_tile(p), pawn_tile(q)) <= 1.5f && p->moveT == 0) {
                j->stage = 2;
                j->timer = j->type == JB_TAME ? 250 : j->type == JB_SLAUGHTER ? 180 : 400;
                memset(&q->job, 0, sizeof q->job);
                q->job.type = JB_WAIT;
                q->job.timer = j->timer + 30;
                return 1;
            }
            if (j->timer-- <= 0 || p->plen == 0) {
                j->timer = 45;
                if (!ai_path_to(p, pawn_tile(q), 1)) return 0;
            }
            if (ai_move_tick(p) < 0) return 0;
            return 1;
        }
        if (--j->timer > 0) {
            pawn_learn(p, SK_ANIMALS, 0.05f);
            return 1;
        }
        if (j->type == JB_TAME) {
            if (p->carry >= 0) { item_destroy(p->carry); p->carry = -1; }
            float ch = clampf((1.05f - q->wild) * (0.12f + p->skill[SK_ANIMALS] * 0.045f), 0.02f, 0.95f);
            pawn_learn(p, SK_ANIMALS, 200);
            if (chance(ch)) {
                q->tame = 1;
                q->faction = FAC_PLAYER;
                q->pdesig = PD_NONE;
                q->master = (int16_t)me;
                if (!q->first[0]) str_copy(q->first, NICKNAMES[rndi(NNICK)], 16);
                letter_add(LT_GOOD, tfmt("%s tamed", SPECIES[q->species].name), tfmt("%s has tamed a %s, now named %s.", pawn_name(p), SPECIES[q->species].name, q->first), pawn_tile(q), j->thA, LC_NONE);
            } else {
                mote_add(4, q->fx, q->fy - 0.6f, "taming failed", (Color){230, 200, 160, 255});
                if (chance(SPECIES[q->species].manhunt * 0.3f)) {
                    pawn_start_mental(q, MS_MANHUNTER);
                    q->target = (int16_t)me;
                    letter_add(LT_THREAT, "Revenge", tfmt("The %s has turned on %s during a taming attempt!", SPECIES[q->species].name, pawn_name(p)), pawn_tile(q), j->thA, LC_NONE);
                }
            }
        } else if (j->type == JB_SLAUGHTER) {
            pawn_kill(q, me, "slaughtered");
            q->pdesig = PD_NONE;
        } else {
            const SpeciesDef *S = &SPECIES[q->species];
            int cnt = (int)(S->productCount * q->prodT * clampf(0.7f + p->skill[SK_ANIMALS] * 0.02f, 0.7f, 1.1f));
            if (cnt > 0) item_spawn_near(S->product, cnt, pawn_tile(q), 0, 0);
            q->prodT = 0;
            pawn_learn(p, SK_ANIMALS, 100);
        }
        ai_end_job(p, 1);
        return 1;
    }
    case JB_CLEAN: {
        int t = j->tileA;
        if (!G->filthAmt[t]) return 0;
        if (j->stage == 0) {
            r = go(p, t, map_standable(t) ? 0 : 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            return 1;
        }
        int a = G->filthAmt[t] - (int)(2 + work_speed_for(p, -1) * 1.5f);
        if (a <= 0) {
            G->filthAmt[t] = 0;
            G->filth[t] = 0;
            int best = -1;
            float bd = 1e9f;
            for (int dy = -3; dy <= 3; dy++)
                for (int dx = -3; dx <= 3; dx++) {
                    int x = TX(t) + dx, y = TY(t) + dy;
                    if (!INB(x, y)) continue;
                    int u = IDX(x, y);
                    if (!G->filthAmt[u] || !(G->area[u] & AREA_HOME) || G->resv[u] || !map_standable(u)) continue;
                    float d = (float)(dx * dx + dy * dy);
                    if (d < bd) { bd = d; best = u; }
                }
            if (best >= 0) {
                ai_release_all(p);
                rt(p, best);
                j->tileA = best;
                j->stage = 0;
                return 1;
            }
            ai_end_job(p, 1);
            return 1;
        }
        G->filthAmt[t] = (uint8_t)a;
        return 1;
    }
    case JB_FIREFIGHT: {
        int t = j->tileA;
        if (!G->fire[t]) {
            int n = map_fire_count(), best = -1;
            float bd = 6;
            for (int k = 0; k < n; k++) {
                int f = map_fire_tile(k);
                float d = dist_t(t, f);
                if (d < bd && (G->area[f] & AREA_HOME)) { bd = d; best = f; }
            }
            if (best < 0) { ai_end_job(p, 1); return 1; }
            ai_release_all(p);
            rt(p, best);
            j->tileA = best;
            j->stage = 0;
            return 1;
        }
        if (j->stage == 0) {
            r = go(p, t, 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            return 1;
        }
        if (++j->timer % 30 == 0) {
            int f = G->fire[t] - 45;
            G->fire[t] = (uint8_t)clampi(f, 0, 255);
            mote_add(2, TX(t) + 0.5f, TY(t) + 0.5f, "", (Color){200, 200, 200, 160});
        }
        return 1;
    }
    case JB_REFUEL: {
        Bld *B = &G->blds[j->thA];
        if (!B->used) return 0;
        if (j->stage == 0) {
            Item *w = &G->items[j->thB];
            if (!w->used || w->tile < 0) return 0;
            r = go(p, w->tile, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            int need = (int)(BLDS[B->def].fuelCap - B->fuel);
            if (need < 1) return 0;
            int c = carry_take(p, j->thB, need < w->count ? need : w->count);
            if (c < 0) return 0;
            j->stage = 1;
            return 1;
        }
        r = go(p, IDX(B->x, B->y), 1);
        if (r < 0) { haul_drop_carry(p); return 0; }
        if (r == 0) return 1;
        if (p->carry >= 0) {
            Item *c = &G->items[p->carry];
            float need = BLDS[B->def].fuelCap - B->fuel;
            int give = c->count < (int)need ? c->count : (int)need;
            B->fuel += give;
            c->count -= give;
            if (c->count <= 0) { c->used = 0; p->carry = -1; }
            else haul_drop_carry(p);
            if (BLDS[B->def].flags & BF_LIGHT) lightDirty = 1;
        }
        ai_end_job(p, 1);
        return 1;
    }
    case JB_BURY: {
        Bld *B = &G->blds[j->thB];
        if (!B->used || B->contents >= 0) { haul_drop_carry(p); return 0; }
        if (j->stage == 0) {
            Item *c = &G->items[j->thA];
            if (!c->used || c->tile < 0) return 0;
            r = go(p, c->tile, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            carry_take(p, j->thA, 1);
            j->stage = 1;
            return 1;
        }
        r = go(p, IDX(B->x, B->y), 1);
        if (r < 0) { haul_drop_carry(p); return 0; }
        if (r == 0) return 1;
        if (p->carry >= 0) {
            int c = p->carry;
            Item *ci = &G->items[c];
            p->carry = -1;
            ci->holder = -1;
            ci->inBld = (int16_t)j->thB;
            B->contents = (int16_t)c;
            if (ci->corpse >= 0 && G->pawns[ci->corpse].faction == FAC_PLAYER) {
                for (int i = 0; i < MAXPAWN; i++)
                    if (pawn_is_colonist(&G->pawns[i])) pawn_add_thought(&G->pawns[i], TH_BURIED, ci->corpse);
            }
        }
        ai_end_job(p, 1);
        return 1;
    }
    case JB_EQUIP:
    case JB_WEAR: {
        Item *it = &G->items[j->thA];
        if (!it->used || it->tile < 0) return 0;
        if (j->stage == 0) {
            r = go(p, it->tile, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            j->timer = j->type == JB_WEAR ? 150 : 40;
            return 1;
        }
        if (--j->timer > 0) return 1;
        if (j->type == JB_EQUIP) pawn_equip(p, j->thA);
        else pawn_wear(p, j->thA);
        ai_end_job(p, 1);
        return 1;
    }
    case JB_TRADE: {
        Pawn *q = &G->pawns[j->thA];
        if (!q->used || q->dead) return 0;
        r = go(p, pawn_tile(q), 1);
        if (r < 0) return 0;
        if (r == 0) return 1;
        trade_open(q->lord, j->thA);
        ai_end_job(p, 1);
        return 1;
    }
    case JB_ROOF: {
        int t = j->tileA;
        if (j->extra == 0 && (G->roof[t] || !map_roof_supported(t))) return 0;
        if (j->extra == 1 && G->roof[t] != ROOF_BUILT) return 0;
        if (j->stage == 0) {
            r = go(p, t, 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            return 1;
        }
        j->work += (int)(work_speed_for(p, SK_CONSTRUCT) * 10);
        pawn_learn(p, SK_CONSTRUCT, 0.03f);
        if (j->work >= 650) {
            G->roof[t] = j->extra ? ROOF_NONE : ROOF_BUILT;
            roomsDirty = 1;
            lightDirty = 1;
            work_invalidate();
            ai_end_job(p, 1);
        }
        return 1;
    }
    case JB_DELIVER_FLOOR: {
        int t = j->tileA;
        int isCond = G->conduit[t] >= 2 && !G->fbDef[t];
        if (!isCond && !G->fbDef[t]) { haul_drop_carry(p); return 0; }
        if (j->stage == 0) {
            Item *it = &G->items[j->thA];
            if (!it->used || it->tile < 0) return 0;
            r = go(p, it->tile, 0);
            if (r < 0) return 0;
            if (r == 0) return 1;
            int c = carry_take(p, j->thA, j->count < it->count ? j->count : it->count);
            if (c < 0) return 0;
            j->stage = 1;
            return 1;
        }
        r = go(p, t, 1);
        if (r < 0) { haul_drop_carry(p); return 0; }
        if (r == 0) return 1;
        if (p->carry >= 0) {
            Item *c = &G->items[p->carry];
            if (isCond) {
                G->conduit[t] = 3;
                c->count -= 1;
            } else {
                int need = FLOOR_COST[G->fbDef[t]] - G->fbHave[t];
                int give = c->count < need ? c->count : need;
                G->fbHave[t] += (uint8_t)give;
                c->count -= give;
            }
            if (c->count <= 0) { c->used = 0; p->carry = -1; }
            else haul_drop_carry(p);
        }
        work_invalidate();
        ai_end_job(p, 1);
        return 1;
    }
    case JB_BUILD_FLOOR: {
        int t = j->tileA;
        int isCond = G->conduit[t] >= 2 && !G->fbDef[t];
        if (!isCond && !G->fbDef[t]) return 0;
        if (!isCond) {
            int f = G->fbDef[t];
            int cd = FLOOR_COST_ITEM[f];
            if (cd != 0 && G->fbHave[t] < FLOOR_COST[f]) return 0;
        } else if (G->conduit[t] == 2) return 0;
        if (j->stage == 0) {
            r = go(p, t, 1);
            if (r < 0) return 0;
            if (r == 0) return 1;
            j->stage = 1;
            return 1;
        }
        float total = isCond ? 35 : FLOOR_WORK[G->fbDef[t]];
        G->fbWork[t] += work_speed_for(p, SK_CONSTRUCT);
        pawn_learn(p, SK_CONSTRUCT, 0.06f);
        if ((G->tick + me) % 40 == 0) sfx_at(SFX_HAMMER, TX(t) + 0.5f, TY(t) + 0.5f, 0.3f);
        if (G->fbWork[t] >= total) {
            if (isCond) {
                G->conduit[t] = 1;
                powerDirty = 1;
            } else {
                int f = G->fbDef[t];
                if (f == FL_SMOOTH) {
                    G->terrain[t] = TR_SMOOTH;
                    G->floor[t] = FL_NONE;
                } else {
                    G->floor[t] = (uint8_t)f;
                    G->floorStuff[t] = G->fbStuff[t];
                }
                if (G->plant[t]) map_kill_plant(t);
                G->fbDef[t] = 0;
                G->fbHave[t] = 0;
                pathDirty = roomsDirty = 1;
            }
            G->fbWork[t] = 0;
            texDirty = 1;
            work_invalidate();
            ai_end_job(p, 1);
        }
        return 1;
    }
    case JB_DROP:
        haul_drop_carry(p);
        ai_end_job(p, 1);
        return 1;
    }
    return 0;
}

void ai_force_option(Pawn *p, int tile, int opt) {
    int me = pidx(p);
    ai_interrupt(p);
    int pi = pawn_at(tile, me);
    int it = G->itemAt[tile] - 1;
    switch (opt) {
    case OPT_GOTO:
        job_set(p, JB_GOTO, p->drafted ? "Moving." : "Going somewhere.");
        p->job.tileA = map_standable(tile) ? tile : map_nearest_free(tile, 0, 3);
        if (p->job.tileA < 0) p->job.tileA = tile;
        break;
    case OPT_ATTACK:
        if (pi < 0) return;
        job_set(p, JB_ATTACK, tfmt("Attacking %s.", pawn_name(&G->pawns[pi])));
        p->job.thA = pi;
        p->target = (int16_t)pi;
        break;
    case OPT_RESCUE:
    case OPT_CAPTURE: {
        if (pi < 0) return;
        Pawn *q = &G->pawns[pi];
        int bb = patient_bed(q, opt == OPT_CAPTURE ? 1 : q->prisoner);
        if (bb < 0) { message_add(opt == OPT_CAPTURE ? "No free prisoner bed." : "No free bed.", (Color){255, 140, 120, 255}); return; }
        job_set(p, opt == OPT_CAPTURE ? JB_CAPTURE : JB_RESCUE, tfmt("%s %s.", opt == OPT_CAPTURE ? "Capturing" : "Rescuing", pawn_name(q)));
        rp(p, pi);
        p->job.thA = pi;
        p->job.thB = bb / 2;
        p->job.tileA = bed_slot_tile(&G->blds[bb / 2], bb % 2);
        break;
    }
    case OPT_TEND: {
        if (pi < 0 && tile != pawn_tile(p)) return;
        Pawn *q = pi >= 0 ? &G->pawns[pi] : p;
        int med = find_med(p, q);
        job_set(p, JB_TEND, tfmt("Tending to %s.", pawn_name(q)));
        p->job.thA = (int)(q - G->pawns);
        p->job.thB = med;
        if (med >= 0) ri(p, med);
        break;
    }
    case OPT_EQUIP:
    case OPT_WEAR:
        if (it < 0) return;
        job_set(p, opt == OPT_EQUIP ? JB_EQUIP : JB_WEAR, tfmt("%s %s.", opt == OPT_EQUIP ? "Equipping" : "Putting on", ITEMS[G->items[it].def].name));
        ri(p, it);
        p->job.thA = it;
        break;
    case OPT_EAT:
        if (it < 0) return;
        job_set(p, JB_EAT, tfmt("Going to eat %s.", ITEMS[G->items[it].def].name));
        ri(p, it);
        p->job.thA = it;
        break;
    case OPT_HAUL: {
        if (it < 0) return;
        Item *I = &G->items[it];
        int prio, dest = stock_best_cell(I, pawn_tile(p), 0, &prio);
        if (dest < 0) { message_add("No stockpile has room for that.", (Color){255, 140, 120, 255}); return; }
        job_set(p, JB_HAUL, tfmt("Hauling %s.", item_label(I)));
        ri(p, it);
        rt(p, dest);
        p->job.thA = it;
        p->job.tileB = dest;
        p->job.count = I->count;
        break;
    }
    case OPT_MINE:
        G->desig[tile] = DS_MINE;
        job_set(p, JB_MINE, "Mining.");
        rt(p, tile);
        p->job.tileA = tile;
        break;
    case OPT_BUILD: {
        int b = G->bldAt[tile] - 1;
        if (b < 0) return;
        Bld *B = &G->blds[b];
        if (bld_needs_material(B, NULL, NULL)) {
            if (!wg_construct(p)) return;
        } else {
            job_set(p, JB_BUILD, tfmt("Building %s.", BLDS[B->def].name));
            rb(p, b);
            p->job.thB = b;
        }
        break;
    }
    case OPT_CUT:
    case OPT_HARVEST:
        if (!G->plant[tile]) return;
        job_set(p, opt == OPT_CUT ? JB_CUT : JB_HARVEST, tfmt("%s %s.", opt == OPT_CUT ? "Cutting" : "Harvesting", PLANTS[G->plant[tile]].name));
        rt(p, tile);
        p->job.tileA = tile;
        p->job.extra = G->plant[tile];
        break;
    case OPT_TRADE:
        if (pi < 0) return;
        job_set(p, JB_TRADE, "Going to trade.");
        p->job.thA = pi;
        break;
    case OPT_CHAT:
        if (pi < 0) return;
        job_set(p, JB_CHAT_PRISONER, tfmt("Chatting with %s.", pawn_name(&G->pawns[pi])));
        p->job.thA = pi;
        G->pawns[pi].kidnapT = 0;
        break;
    case OPT_DROPCARRY:
        haul_drop_carry(p);
        return;
    }
    p->job.forced = 1;
}
