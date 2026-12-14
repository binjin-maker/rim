#include "ai_int.h"

typedef struct { int tiles[6], nt, items[8], ni, blds[3], nb, pawns[2], np; } Resv;
static Resv RS[MAXPAWN];
static int16_t pawnResv[MAXPAWN];
int pathGoal[MAXPAWN];

static const int DX8[8] = {0, 1, 0, -1, 1, 1, -1, -1};
static const int DY8[8] = {-1, 0, 1, 0, -1, 1, 1, -1};

void ai_reset_reservations(void) {
    memset(RS, 0, sizeof RS);
    memset(pawnResv, 0, sizeof pawnResv);
    for (int i = 0; i < MAXPAWN; i++) pathGoal[i] = -1;
}

int rt(Pawn *p, int t) {
    int me = pidx(p) + 1;
    if (G->resv[t] && G->resv[t] != me) return 0;
    if (G->resv[t] == me) return 1;
    Resv *R = &RS[me - 1];
    if (R->nt >= 6) return 0;
    G->resv[t] = (int16_t)me;
    R->tiles[R->nt++] = t;
    return 1;
}
int ri(Pawn *p, int i) {
    int me = pidx(p) + 1;
    Item *it = &G->items[i];
    if (it->resv && it->resv != me) return 0;
    if (it->resv == me) return 1;
    Resv *R = &RS[me - 1];
    if (R->ni >= 8) return 0;
    it->resv = (int16_t)me;
    R->items[R->ni++] = i;
    return 1;
}
int rb(Pawn *p, int b) {
    int me = pidx(p) + 1;
    Bld *B = &G->blds[b];
    if (B->resv && B->resv != me) return 0;
    if (B->resv == me) return 1;
    Resv *R = &RS[me - 1];
    if (R->nb >= 3) return 0;
    B->resv = (int16_t)me;
    R->blds[R->nb++] = b;
    return 1;
}
int rp(Pawn *p, int o) {
    int me = pidx(p) + 1;
    if (pawnResv[o] && pawnResv[o] != me) {
        Pawn *q = &G->pawns[pawnResv[o] - 1];
        if (q->used && !q->dead && q->job.type != JB_NONE) return 0;
    }
    if (pawnResv[o] == me) return 1;
    Resv *R = &RS[me - 1];
    if (R->np >= 2) return 0;
    pawnResv[o] = (int16_t)me;
    R->pawns[R->np++] = o;
    return 1;
}
int pawn_taken(int o, Pawn *by) {
    int r = pawnResv[o];
    if (!r || r == pidx(by) + 1) return 0;
    Pawn *q = &G->pawns[r - 1];
    return q->used && !q->dead && q->job.type != JB_NONE;
}
int ai_reserved(int tile) { return G->resv[tile] != 0; }

void ai_release_all(Pawn *p) {
    int me = pidx(p) + 1;
    Resv *R = &RS[me - 1];
    for (int i = 0; i < R->nt; i++)
        if (G->resv[R->tiles[i]] == me) G->resv[R->tiles[i]] = 0;
    for (int i = 0; i < R->ni; i++) {
        Item *it = &G->items[R->items[i]];
        if (it->used && it->resv == me) it->resv = 0;
    }
    for (int i = 0; i < R->nb; i++) {
        Bld *b = &G->blds[R->blds[i]];
        if (b->used && b->resv == me) b->resv = 0;
    }
    for (int i = 0; i < R->np; i++)
        if (pawnResv[R->pawns[i]] == me) pawnResv[R->pawns[i]] = 0;
    memset(R, 0, sizeof *R);
}

int ai_ignored(Pawn *p, int tile) {
    for (int i = 0; i < 6; i++)
        if (p->ignTile[i] == tile && p->ignT[i] > (int)G->tick) return 1;
    return 0;
}
void ai_ignore(Pawn *p, int tile) {
    int w = 0;
    for (int i = 1; i < 6; i++)
        if (p->ignT[i] < p->ignT[w]) w = i;
    p->ignTile[w] = tile;
    p->ignT[w] = (int)G->tick + 2500;
}

void job_set(Pawn *p, int type, const char *status) {
    ai_release_all(p);
    memset(&p->job, 0, sizeof p->job);
    p->job.type = type;
    p->job.thA = p->job.thB = p->job.bill = -1;
    p->job.tileA = p->job.tileB = p->job.tileC = -1;
    p->plen = p->ppos = 0;
    pathGoal[pidx(p)] = -1;
    if (status) pawn_set_status(p, status);
}

void ai_end_job(Pawn *p, int success) {
    (void)success;
    ai_release_all(p);
    int keepCarry = p->carry >= 0 && p->job.type == JB_GOTO;
    if (!keepCarry && p->carry >= 0 && p->kind == KND_HUMAN) haul_drop_carry(p);
    p->job.type = JB_NONE;
    p->plen = p->ppos = 0;
    pathGoal[pidx(p)] = -1;
    if (!p->drafted) pawn_set_status(p, "Standing.");
}

void ai_interrupt(Pawn *p) {
    if (p->job.type == JB_RESCUE || p->job.type == JB_CAPTURE) {
        int o = p->job.thA;
        if (o >= 0 && G->pawns[o].carried) {
            G->pawns[o].carried = 0;
            int t = map_nearest_free(pawn_tile(p), 0, 4);
            pawn_teleport(&G->pawns[o], t >= 0 ? t : pawn_tile(p));
        }
    }
    haul_drop_carry(p);
    ai_end_job(p, 0);
}

int area_allowed(const Pawn *p, int t) {
    if (p->faction != FAC_PLAYER || p->areaMask == 0) return 1;
    return (G->area[t] & AREA_BITS[clampi(p->areaMask, 0, 4)]) != 0;
}

static int pathFailUntil[MAXPAWN];

int ai_path_to(Pawn *p, int tile, int adjacent) {
    int from = IDX(p->x, p->y);
    int me = pidx(p);
    if (from == tile && !adjacent) { p->plen = p->ppos = 0; pathGoal[me] = tile * 4 + adjacent; return 1; }
    if (adjacent && abs(TX(from) - TX(tile)) <= 1 && abs(TY(from) - TY(tile)) <= 1 && from != tile) {
        if (adjacent != 2 || TX(from) == TX(tile) || TY(from) == TY(tile)) { p->plen = p->ppos = 0; pathGoal[me] = tile * 4 + adjacent; return 1; }
    }
    if (pathFailUntil[me] > (int)G->tick + 200) pathFailUntil[me] = 0;
    if ((int)G->tick < pathFailUntil[me]) return 0;
    int fac = p->faction;
    if (p->prisoner) fac = -2;
    if (p->kind == KND_ANIMAL && !p->tame && p->lord < 0) fac = FAC_WILD;
    if (p->mental == MS_BERSERK || p->mental == MS_MANHUNTER) fac = FAC_PIRATE;
    int len = 0;
    extern int pathMaxExpand;
    pathMaxExpand = p->faction == FAC_PLAYER && p->kind == KND_HUMAN ? 70000 : p->kind == KND_ANIMAL && !p->tame && p->mental != MS_MANHUNTER ? 5000 : 30000;
    int r = path_find(from, tile, adjacent, fac, p->path, MAXPATH, &len);
    pathMaxExpand = 70000;
    if (!r) pathFailUntil[me] = (int)G->tick + 40 + rndi(40);
    if (!r) return 0;
    p->plen = (int16_t)len;
    p->ppos = 0;
    pathGoal[me] = tile * 4 + adjacent + (r == 2 ? 1000000000 : 0);
    if (r == 2) pathGoal[me] = -2 - (tile * 4 + adjacent);
    return 1;
}

static void enter_tile(Pawn *p, int prev) {
    int t = pawn_tile(p);
    if (p->kind == KND_HUMAN && G->floor[t] && !G->floor[prev] && G->terrain[prev] <= TR_MUD && chance(0.05f)) map_add_filth(t, 1, 12);
    int b = G->bldAt[t] - 1;
    if (b >= 0 && G->blds[b].def == BD_SPIKETRAP && G->blds[b].state == BS_DONE && p->faction != FAC_PLAYER && !p->tame && chance(0.7f)) {
        float dmg = 22 * (G->blds[b].stuff ? STUFF[G->blds[b].stuff].hp * 0.7f : 1);
        for (int k = 0; k < 3; k++) pawn_damage(p, dmg / 3, DM_STAB, -1, 0.1f, -1);
        bld_destroy(b, 0, 0);
        message_add("A spike trap was sprung.", (Color){230, 200, 120, 255});
    }
    if (G->fire[t] && chance(0.3f)) p->burnT = 240;
    if (p->kind == KND_HUMAN && G->terrain[t] == TR_SHALLOW && p->burnT > 0) p->burnT = 0;
}

int ai_move_tick(Pawn *p) {
    if (p->moveT > 0) {
        p->moveT += 1;
        float f = clampf(p->moveT / p->moveTotal, 0, 1);
        p->fx = lerpf(p->x + 0.5f, p->nx + 0.5f, f);
        p->fy = lerpf(p->y + 0.5f, p->ny + 0.5f, f);
        if (p->moveT >= p->moveTotal) {
            int prev = pawn_tile(p);
            p->x = p->nx;
            p->y = p->ny;
            p->fx = p->x + 0.5f;
            p->fy = p->y + 0.5f;
            p->moveT = 0;
            p->ppos++;
            enter_tile(p, prev);
        }
        return 0;
    }
    p->fx += (p->x + 0.5f - p->fx) * 0.3f;
    p->fy += (p->y + 0.5f - p->fy) * 0.3f;
    int me = pidx(p);
    if (p->ppos >= p->plen) {
        if (pathGoal[me] < -1) {
            int g = -2 - pathGoal[me];
            if (!ai_path_to(p, g / 4, g % 4)) return -1;
            if (p->plen == 0) return 1;
            return 0;
        }
        return 1;
    }
    int next = p->path[p->ppos];
    if (PATHCOST[next] == 255) {
        int g = pathGoal[me];
        if (g < -1) g = -2 - g;
        if (g < 0 || !ai_path_to(p, g / 4, g % 4)) return -1;
        if (p->plen == 0) return 1;
        next = p->path[p->ppos];
    }
    int b = G->bldAt[next] - 1;
    if (b >= 0 && G->blds[b].state == BS_DONE && (BLDS[G->blds[b].def].flags & BF_DOOR)) {
        Bld *D = &G->blds[b];
        int hostile = D->faction == FAC_PLAYER && p->faction != FAC_PLAYER && !p->tame && !p->guest;
        if (p->mental == MS_BERSERK || p->mental == MS_MANHUNTER) hostile = 1;
        if (p->prisoner) return -1;
        if (hostile && p->kind == KND_ANIMAL && p->mental != MS_MANHUNTER && D->open < 0.9f) return -1;
        if (hostile && D->open < 0.9f) {
            if (p->cooldown <= 0) {
                float dmg = p->kind == KND_ANIMAL ? SPECIES[p->species].attack : p->kind == KND_MECH ? MECHS[p->species].attack : 10;
                bld_damage(b, dmg, pidx(p));
                p->cooldown = 90;
                sfx_at(SFX_IMPACT, next % G->W + 0.5f, next / G->W + 0.5f, 0.5f);
            }
            return 0;
        }
        D->openT = 50;
        if (D->def == BD_AUTODOOR && D->powered) D->open = 1;
        if (D->open < 0.95f && D->def != BD_AUTODOOR) {
            if (D->open < 0.05f) sfx_at(SFX_DOOR, D->x + 0.5f, D->y + 0.5f, 0.3f);
            return 0;
        }
    }
    int dx = TX(next) - p->x, dy = TY(next) - p->y;
    if (abs(dx) > 1 || abs(dy) > 1) {
        int g = pathGoal[me];
        if (g < -1) g = -2 - g;
        if (g < 0 || !ai_path_to(p, g / 4, g % 4)) return -1;
        return 0;
    }
    p->nx = (int16_t)TX(next);
    p->ny = (int16_t)TY(next);
    if (dx > 0) p->dir = 1;
    else if (dx < 0) p->dir = 3;
    else if (dy > 0) p->dir = 0;
    else if (dy < 0) p->dir = 2;
    float spd = pawn_move_speed(p);
    float base = (dx && dy) ? 18.0f : 13.0f;
    p->moveTotal = (base + PATHCOST[next]) * (4.6f / spd);
    if (p->moveTotal < 3) p->moveTotal = 3;
    p->moveT = 1;
    return 0;
}

int go(Pawn *p, int tile, int adj) {
    int me = pidx(p);
    int want = tile * 4 + adj;
    int g = pathGoal[me];
    if (g < -1) g = -2 - g;
    if (g != want) {
        if (p->moveT > 0) { ai_move_tick(p); return 0; }
        if (!ai_path_to(p, tile, adj)) {
            ai_ignore(p, tile);
            return -1;
        }
    }
    return ai_move_tick(p);
}

int bed_slot_tile(const Bld *b, int slot) {
    const BldDef *d = &BLDS[b->def];
    float cx = (d->w - 1) * 0.5f, cy = (d->h - 1) * 0.5f;
    float dx = slot - cx, dy = 0 - cy;
    for (int r = 0; r < b->rot; r++) { float t = dx; dx = -dy; dy = t; }
    float ncx = (b->w - 1) * 0.5f, ncy = (b->h - 1) * 0.5f;
    int x = b->x + (int)lroundf(ncx + dx), y = b->y + (int)lroundf(ncy + dy);
    return IDX(clampi(x, b->x, b->x + b->w - 1), clampi(y, b->y, b->y + b->h - 1));
}

static int bed_slots(const Bld *b) { return b->def == BD_DBED ? 2 : 1; }

int ai_find_bed(Pawn *p, int forPatient) {
    int me = pidx(p), from = pawn_tile(p);
    if (p->bed >= 0 && G->blds[p->bed].used && G->blds[p->bed].state == BS_DONE && !forPatient) {
        Bld *b = &G->blds[p->bed];
        if (b->forPrisoners == p->prisoner && map_reachable(from, IDX(b->x, b->y))) return p->bed;
    }
    int best = -1;
    float bd = 1e9f;
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE || !(BLDS[b->def].flags & BF_BED)) continue;
        if (b->forPrisoners != (p->prisoner ? 1 : 0)) continue;
        if (b->faction != FAC_PLAYER) continue;
        if (p->kind == KND_ANIMAL) continue;
        int free = 0;
        for (int s = 0; s < bed_slots(b); s++)
            if (b->owner[s] < 0 || b->owner[s] == me || !G->pawns[b->owner[s]].used || G->pawns[b->owner[s]].dead) free = 1;
        if (b->medical && !forPatient) continue;
        if (!free && !(forPatient && b->medical)) continue;
        if (!free) continue;
        int t = IDX(b->x, b->y);
        if (!map_reachable(from, t) || G->fog[t]) continue;
        if (!area_allowed(p, t)) continue;
        float d = dist_t(from, t) - (forPatient && b->medical ? 30 : 0) - (b->def == BD_HBED && forPatient ? 20 : 0);
        if (d < bd) { bd = d; best = i; }
    }
    if (best >= 0 && !forPatient) {
        Bld *b = &G->blds[best];
        for (int s = 0; s < bed_slots(b); s++)
            if (b->owner[s] < 0 || b->owner[s] == me || !G->pawns[b->owner[s]].used || G->pawns[b->owner[s]].dead) {
                if (p->bed >= 0 && p->bed != best && G->blds[p->bed].used) {
                    for (int k = 0; k < 2; k++)
                        if (G->blds[p->bed].owner[k] == me) G->blds[p->bed].owner[k] = -1;
                }
                b->owner[s] = (int16_t)me;
                p->bed = (int16_t)best;
                break;
            }
    }
    return best;
}

static int bed_tile_for(Pawn *p, int b) {
    Bld *B = &G->blds[b];
    int me = pidx(p);
    for (int s = 0; s < bed_slots(B); s++) {
        int t = bed_slot_tile(B, s);
        if (B->owner[s] == me) return t;
    }
    for (int s = 0; s < bed_slots(B); s++) {
        int t = bed_slot_tile(B, s);
        if (pawn_at(t, me) < 0) return t;
    }
    return bed_slot_tile(B, 0);
}

int item_nutrition_units(int item, float need) {
    const Item *it = &G->items[item];
    float n = ITEMS[it->def].nutrition;
    if (it->def == IT_CORPSE) return 1;
    if (n <= 0) return 1;
    int u = (int)ceilf(need / n);
    if (ITEMS[it->def].cat == IC_MEAL && n >= 0.5f) u = 1;
    return clampi(u, 1, it->count);
}

static float food_pref(const Pawn *eater, const Item *it) {
    int d = it->def;
    int f = ITEMS[d].flags;
    if (!(f & IF_FOOD) && d != IT_CORPSE) return -1;
    if (eater->kind == KND_HUMAN) {
        if (!(f & IF_HUMANEDIBLE)) return -1;
        if (d == IT_SUNFRUIT) return eater->joy < 0.8f ? 6 : 1;
        switch (ITEMS[d].cat) {
        case IC_MEAL: return d == IT_MEAL_LAVISH ? 10 : d == IT_MEAL_FINE ? 9 : d == IT_MEAL_SIMPLE ? 8 : 6;
        default: break;
        }
        if (d == IT_BERRIES || d == IT_STRAWBERRY) return 5;
        if (f & IF_VEG) return 3;
        if (d == IT_EGGS) return 3;
        return 2;
    }
    if (eater->kind != KND_ANIMAL) return -1;
    const SpeciesDef *S = &SPECIES[eater->species];
    int herb = S->herbivore;
    if (d == IT_CORPSE) {
        if (herb == 1 || it->corpse < 0) return -1;
        if (G->pawns[it->corpse].kind == KND_MECH) return -1;
        return it->rot > 6 * TICKS_DAY ? -1 : 5;
    }
    if (!eater->tame) return -1;
    if (d == IT_KIBBLE) return 8;
    if (d == IT_HAY) return herb ? 8 : -1;
    if (ITEMS[d].cat == IC_MEAL) return eater->food < 0.15f ? 2 : -1;
    if (f & IF_MEATY) return herb == 1 ? -1 : 7;
    if (f & IF_VEG) return herb ? 6 : -1;
    return -1;
}

int best_food(Pawn *eater, Pawn *fetcher, int binge, int roomOnly) {
    int from = pawn_tile(fetcher);
    int room = roomOnly ? G->roomOf[pawn_tile(eater)] : -2;
    int best = -1;
    float bs = -1e9f;
    for (int i = 0; i < MAXITEM; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->tile < 0 || it->resv) continue;
        if (it->forbidden && !roomOnly && fetcher->faction == FAC_PLAYER) continue;
        if (G->fog[it->tile]) continue;
        if (roomOnly && G->roomOf[it->tile] != room) continue;
        float pref = food_pref(eater, it);
        if (pref < 0) continue;
        float d = dist_t(from, it->tile);
        float s = pref - d * 0.05f;
        if (binge) s = pref * 2 - d * 0.02f;
        if (s <= bs) continue;
        if (!map_reachable(from, it->tile)) continue;
        if (!area_allowed(fetcher, it->tile) && fetcher->faction == FAC_PLAYER && !roomOnly) continue;
        if (ai_ignored(fetcher, it->tile)) continue;
        bs = s;
        best = i;
    }
    return best;
}

int carry_take(Pawn *p, int item, int count) {
    Item *it = &G->items[item];
    if (!it->used) return -1;
    if (count >= it->count) {
        item_unplace(item);
        it->holder = (int16_t)pidx(p);
        it->resv = 0;
        p->carry = (int16_t)item;
        return item;
    }
    int n = item_split(item, count);
    if (n < 0) return -1;
    G->items[n].holder = (int16_t)pidx(p);
    p->carry = (int16_t)n;
    return n;
}

void eat_finish(Pawn *p, int item, int notable) {
    Item *it = &G->items[item];
    if (!it->used) return;
    if (it->def == IT_CORPSE && it->corpse >= 0 && p->kind == KND_ANIMAL) {
        Pawn *dead = &G->pawns[it->corpse];
        float total = fmaxf(0.3f, (dead->kind == KND_ANIMAL ? SPECIES[dead->species].meat : 60) * ITEMS[IT_MEAT].nutrition);
        float left = total * (1 - it->quality / 100.0f);
        float cap = fmaxf(0.2f, SPECIES[p->species].size);
        float e = fminf(left, fmaxf(0, 1.0f - p->food) * cap);
        p->food = fminf(1, p->food + e / cap);
        left -= e;
        if (p->carry == item) p->carry = -1;
        if (left <= total * 0.05f) {
            item_destroy(item);
            if (dead->dead) dead->used = 0;
        } else it->quality = (uint8_t)clampi((int)((1 - left / total) * 100 + 0.5f), 1, 99);
        return;
    }
    float nutr = ITEMS[it->def].nutrition * it->count;
    if (it->def == IT_CORPSE) nutr = 0.6f;
    p->food = fminf(1.0f, p->food + nutr);
    if (p->kind == KND_HUMAN) {
        int d = it->def;
        int raw = (ITEMS[d].flags & IF_RAWFOOD) && d != IT_EGGS ? 1 : 0;
        if (d == IT_MILK) raw = 0;
        if (raw) pawn_add_thought(p, TH_ATE_RAW, -1);
        if (d == IT_MEAL_FINE) pawn_add_thought(p, TH_ATE_FINE, -1);
        if (d == IT_MEAL_LAVISH) pawn_add_thought(p, TH_ATE_LAVISH, -1);
        if (d == IT_RATION) pawn_add_thought(p, TH_ATE_RATION, -1);
        if (d == IT_SUNFRUIT) { pawn_add_thought(p, TH_DRANK_SUNFRUIT, -1); p->joy = fminf(1, p->joy + 0.4f); }
        if (notable && !p->prisoner) pawn_add_thought(p, TH_ATE_NOTABLE, -1);
        float poison = ITEMS[d].cat == IC_MEAL ? (d == IT_RATION || d == IT_TRAILMIX ? 0 : 0.015f) : raw && (ITEMS[d].flags & IF_MEATY) ? 0.04f : 0;
        if (chance(poison)) {
            pawn_add_hediff(p, HD_FOODPOISON, -1, 1.0f);
            pawn_add_thought(p, TH_FOODPOISON, -1);
            if (pawn_is_colonist(p)) message_add(tfmt("%s has food poisoning.", pawn_name(p)), (Color){230, 200, 120, 255});
        }
    }
    if (p->carry == item) p->carry = -1;
    if (it->def == IT_CORPSE && it->corpse >= 0) {
        Pawn *dead = &G->pawns[it->corpse];
        item_destroy(item);
        if (dead->dead) dead->used = 0;
    } else item_destroy(item);
}

static int find_table_spot(Pawn *p, int *outTile) {
    int from = pawn_tile(p);
    int best = -1;
    float bd = 30;
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE || !(BLDS[b->def].flags & BF_TABLE)) continue;
        float d0 = dist_t(from, IDX(b->x, b->y));
        if (d0 > bd + 4) continue;
        for (int y = b->y - 1; y <= b->y + b->h; y++)
            for (int x = b->x - 1; x <= b->x + b->w; x++) {
                if (!INB(x, y)) continue;
                if (x >= b->x && x < b->x + b->w && y >= b->y && y < b->y + b->h) continue;
                if ((x < b->x || x >= b->x + b->w) && (y < b->y || y >= b->y + b->h)) continue;
                int t = IDX(x, y);
                if (!map_standable(t) || G->resv[t]) continue;
                if (pawn_at(t, pidx(p)) >= 0) continue;
                float d = dist_t(from, t);
                int sb = G->bldAt[t] - 1;
                if (sb >= 0 && (BLDS[G->blds[sb].def].flags & BF_SEAT)) d -= 3;
                if (d < bd && map_reachable(from, t) && area_allowed(p, t)) { bd = d; best = t; }
            }
    }
    if (outTile) *outTile = best;
    return best >= 0;
}

static int start_eat(Pawn *p, int binge) {
    int roomOnly = p->prisoner;
    int f = best_food(p, p, binge, roomOnly);
    if (f < 0) {
        if (p->kind == KND_ANIMAL || (p->kind == KND_HUMAN && p->faction == FAC_WILD)) return 0;
        return 0;
    }
    job_set(p, JB_EAT, p->kind == KND_HUMAN ? tfmt("Going to eat %s.", ITEMS[G->items[f].def].name) : "Looking for food.");
    if (!ri(p, f)) { p->job.type = JB_NONE; return 0; }
    p->job.thA = f;
    p->job.extra = binge;
    return 1;
}

static int graze(Pawn *p) {
    int from = pawn_tile(p), best = -1;
    float bd = 1e9f;
    for (int k = 0; k < 60; k++) {
        int x = p->x + rndr(-12, 12), y = p->y + rndr(-12, 12);
        if (!INB(x, y)) continue;
        int t = IDX(x, y);
        int pl = G->plant[t];
        if (!pl || G->growth[t] < 0.2f || PLANTS[pl].nutrition <= 0 || G->fog[t]) continue;
        if (PLANTS[pl].kind == PK_TREE || PLANTS[pl].kind == PK_CROP && p->tame) continue;
        if (G->resv[t] || !map_standable(t)) continue;
        if (p->tame && !area_allowed(p, t)) continue;
        float d = dist_t(from, t);
        if (d < bd && map_reachable(from, t)) { bd = d; best = t; }
    }
    if (best < 0) return 0;
    job_set(p, JB_GRAZE, "Grazing.");
    rt(p, best);
    p->job.tileA = best;
    return 1;
}

static int start_sleep(Pawn *p, int patient) {
    int b = p->kind == KND_HUMAN ? ai_find_bed(p, patient) : -1;
    job_set(p, JB_SLEEP, patient ? "Resting in bed." : "Going to sleep.");
    p->job.extra = patient;
    if (b >= 0) {
        p->job.thA = b;
        p->job.tileA = bed_tile_for(p, b);
    } else {
        int t = pawn_tile(p);
        if (p->kind == KND_HUMAN && p->faction == FAC_PLAYER && !p->prisoner) {
            int bestT = -1;
            float bd = 1e9f;
            for (int k = 0; k < 40; k++) {
                int x = p->x + rndr(-8, 8), y = p->y + rndr(-8, 8);
                if (!INB(x, y)) continue;
                int u = IDX(x, y);
                if (!map_standable(u) || G->resv[u] || !map_reachable(t, u)) continue;
                float s = dist_t(t, u) - (map_roofed(u) ? 10 : 0);
                if (s < bd) { bd = s; bestT = u; }
            }
            if (bestT >= 0) t = bestT;
        }
        p->job.tileA = t;
    }
    rt(p, p->job.tileA);
    return 1;
}

static int start_wander(Pawn *p, int radius, int center) {
    int from = pawn_tile(p);
    int c = center >= 0 ? center : from;
    for (int k = 0; k < 20; k++) {
        int x = TX(c) + rndr(-radius, radius), y = TY(c) + rndr(-radius, radius);
        if (!INB(x, y)) continue;
        int t = IDX(x, y);
        if (!map_standable(t) || G->fog[t] || G->fire[t]) continue;
        if (!area_allowed(p, t) && p->faction == FAC_PLAYER) continue;
        if (p->prisoner && G->roomOf[t] != G->roomOf[from]) continue;
        if (!map_reachable(from, t)) continue;
        job_set(p, JB_WANDER, p->kind == KND_HUMAN ? "Wandering." : "Wandering.");
        p->job.tileA = t;
        p->job.timer = rndr(120, 600);
        return 1;
    }
    job_set(p, JB_WAIT, "Standing.");
    p->job.timer = 180;
    return 1;
}

static int home_center(void) {
    int sx = 0, sy = 0, n = 0;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *q = &G->pawns[i];
        if (!pawn_is_colonist(q)) continue;
        sx += q->x;
        sy += q->y;
        n++;
    }
    if (!n) return G->startTile;
    return IDX(sx / n, sy / n);
}

static int start_joy(Pawn *p) {
    int from = pawn_tile(p);
    int opts[16], kinds[16], n = 0;
    for (int i = 0; i < MAXBLD && n < 10; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE || !BLDS[b->def].joy) continue;
        if (b->resv && b->def != BD_TV && b->def != BD_CAMPFIRE) continue;
        if (b->def == BD_TV && !b->powered) continue;
        if (b->def == BD_CAMPFIRE && b->fuel <= 0) continue;
        int it = bld_interact_tile(b);
        if (it < 0) it = IDX(b->x, b->y);
        if (dist_t(from, it) > 45 || !map_reachable(from, it) || !area_allowed(p, it)) continue;
        opts[n] = i;
        kinds[n] = BLDS[b->def].joy;
        n++;
    }
    int pick = -1;
    if (n > 0 && chance(0.7f)) pick = rndi(n);
    if (pick >= 0) {
        Bld *b = &G->blds[opts[pick]];
        int it = bld_interact_tile(b);
        if (it < 0 || !map_standable(it)) {
            int adj;
            if (!map_adjacent_standable(from, IDX(b->x, b->y), &adj)) return 0;
            it = adj;
        }
        if (b->def == BD_TV || b->def == BD_CAMPFIRE) {
            for (int k = 0; k < 8; k++) {
                int x = TX(it) + rndr(-1, 1), y = TY(it) + rndr(-1, 1);
                if (INB(x, y) && map_standable(IDX(x, y)) && !G->resv[IDX(x, y)]) { it = IDX(x, y); break; }
            }
        }
        job_set(p, JB_JOY, NULL);
        pawn_set_status(p, tfmt("%c%s.", JOY_NAMES[kinds[pick]][0] - 32, JOY_NAMES[kinds[pick]] + 1));
        if (b->def != BD_TV && b->def != BD_CAMPFIRE) rb(p, opts[pick]);
        p->job.thA = opts[pick];
        p->job.tileA = it;
        p->joyKind = kinds[pick];
        p->job.timer = rndr(3000, 6000);
        rt(p, it);
        return 1;
    }
    int kind = chance(0.5f) ? JOY_WALK : JOY_SKYGAZE;
    for (int i = 0; i < MAXPAWN && chance(0.5f); i++) {
        Pawn *q = &G->pawns[i];
        if (q == p || !pawn_is_colonist(q) || q->job.type != JB_JOY || q->downed) continue;
        if (dist_t(from, pawn_tile(q)) > 30) continue;
        int adj;
        if (!map_adjacent_standable(from, pawn_tile(q), &adj)) continue;
        job_set(p, JB_JOY, "Socializing.");
        p->joyKind = JOY_SOCIAL;
        p->job.tileA = adj;
        p->job.timer = rndr(2500, 4500);
        rt(p, adj);
        return 1;
    }
    for (int k = 0; k < 30; k++) {
        int x = p->x + rndr(-16, 16), y = p->y + rndr(-16, 16);
        if (!INB(x, y)) continue;
        int t = IDX(x, y);
        if (!map_standable(t) || map_roofed(t) || G->fog[t] || G->resv[t] || G->fire[t]) continue;
        if (!area_allowed(p, t) || !map_reachable(from, t)) continue;
        if (G->weather == WX_RAIN || G->weather == WX_THUNDER || G->weather == WX_BLIZZARD) kind = JOY_WALK;
        job_set(p, JB_JOY, kind == JOY_SKYGAZE ? (sun_level(G->tick) > 0.3f ? "Cloudwatching." : "Stargazing.") : "Going for a walk.");
        p->joyKind = kind;
        p->job.tileA = t;
        p->job.timer = rndr(2500, 5000);
        p->job.thA = -1;
        rt(p, t);
        return 1;
    }
    return 0;
}

static int enemy_near(Pawn *p, int r) {
    int t = pawn_tile(p);
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *q = &G->pawns[i];
        if (!q->used || q->dead || q->downed || q->prisoner) continue;
        if (!pawn_hostile_to(p, q)) continue;
        if (q->kind == KND_ANIMAL && q->mental != MS_MANHUNTER && q->target != pidx(p)) continue;
        if (dist2_t(t, pawn_tile(q)) < r * r && combat_los(t, pawn_tile(q))) return i;
    }
    return -1;
}

static int start_flee(Pawn *p, int from) {
    int t = pawn_tile(p);
    int fx = G->pawns[from].x, fy = G->pawns[from].y;
    float dx = p->x - fx, dy = p->y - fy;
    float l = sqrtf(dx * dx + dy * dy);
    if (l < 0.1f) { dx = rndf() - 0.5f; dy = rndf() - 0.5f; l = sqrtf(dx * dx + dy * dy); }
    dx /= l;
    dy /= l;
    for (int k = 0; k < 16; k++) {
        float d = 10 + rndi(10);
        int x = (int)(p->x + dx * d + rndr(-4, 4)), y = (int)(p->y + dy * d + rndr(-4, 4));
        if (!INB(x, y)) continue;
        int u = IDX(x, y);
        if (!map_standable(u) || !map_reachable(t, u)) continue;
        job_set(p, JB_FLEE, "Fleeing.");
        p->job.tileA = u;
        return 1;
    }
    return 0;
}

static int mental_think(Pawn *p) {
    int t = pawn_tile(p);
    switch (p->mental) {
    case MS_SADWANDER:
    case MS_DAZE:
        start_wander(p, 12, -1);
        pawn_set_status(p, p->mental == MS_DAZE ? "Wandering in a daze." : "Wandering sadly.");
        return 1;
    case MS_BINGE:
        if (start_eat(p, 1)) { pawn_set_status(p, "Binging on food."); return 1; }
        start_wander(p, 8, -1);
        return 1;
    case MS_HIDE:
        if (p->bed >= 0 && G->blds[p->bed].used) {
            int bt = IDX(G->blds[p->bed].x, G->blds[p->bed].y);
            if (G->roomOf[bt] != G->roomOf[t] || dist_t(t, bt) > 6) {
                job_set(p, JB_GOTO, "Hiding in room.");
                p->job.tileA = bed_slot_tile(&G->blds[p->bed], 0);
                return 1;
            }
            start_wander(p, 2, -1);
            pawn_set_status(p, "Hiding in room.");
            return 1;
        }
        start_wander(p, 3, -1);
        return 1;
    case MS_TANTRUM: {
        int best = -1;
        float bd = 1e9f;
        for (int i = 0; i < MAXBLD; i++) {
            Bld *b = &G->blds[i];
            if (!b->used || b->state != BS_DONE || b->faction != FAC_PLAYER || (BLDS[b->def].flags & BF_WALL) || b->def == BD_DOOR) continue;
            float d = dist_t(t, IDX(b->x, b->y));
            if (d < bd && d < 25 && map_reachable(t, IDX(b->x, b->y))) { bd = d; best = i; }
        }
        if (best >= 0) {
            job_set(p, JB_TANTRUM, "Throwing a tantrum.");
            p->job.thA = best;
            return 1;
        }
        start_wander(p, 8, -1);
        return 1;
    }
    case MS_BERSERK: {
        int tg = -1;
        float bd = 1e9f;
        for (int i = 0; i < MAXPAWN; i++) {
            Pawn *q = &G->pawns[i];
            if (q == p || !q->used || q->dead || q->downed) continue;
            float d = dist_t(t, pawn_tile(q));
            if (d < bd && d < 40) { bd = d; tg = i; }
        }
        if (tg >= 0) {
            job_set(p, JB_ATTACK, "Berserk!");
            p->job.thA = tg;
            p->job.extra = 1;
            return 1;
        }
        start_wander(p, 8, -1);
        return 1;
    }
    case MS_FIRESTART: {
        for (int k = 0; k < 30; k++) {
            int x = p->x + rndr(-15, 15), y = p->y + rndr(-15, 15);
            if (!INB(x, y)) continue;
            int u = IDX(x, y);
            if (!map_standable(u) || !(G->area[u] & AREA_HOME) || !map_reachable(t, u)) continue;
            job_set(p, JB_MENTAL, "Starting a fire.");
            p->job.tileA = u;
            return 1;
        }
        start_wander(p, 8, -1);
        return 1;
    }
    case MS_MANHUNTER: {
        int tg = -1;
        float bd = 1e9f;
        if (p->target >= 0 && G->pawns[p->target].used && !G->pawns[p->target].dead && !G->pawns[p->target].downed) tg = p->target;
        else {
            for (int i = 0; i < MAXPAWN; i++) {
                Pawn *q = &G->pawns[i];
                if (q == p || !q->used || q->dead || q->downed || q->kind != KND_HUMAN) continue;
                float d = dist_t(t, pawn_tile(q));
                if (d < bd && map_reachable(t, pawn_tile(q))) { bd = d; tg = i; }
            }
        }
        if (tg >= 0) {
            job_set(p, JB_ATTACK, "Hunting humans.");
            p->job.thA = tg;
            p->job.extra = 1;
            return 1;
        }
        start_wander(p, 10, -1);
        return 1;
    }
    }
    return 0;
}

static void think_prisoner(Pawn *p) {
    int t = pawn_tile(p);
    if (p->food < 0.3f && start_eat(p, 0)) return;
    int h = hour_of(G->tick);
    if ((h >= 22 || h < 6 || p->rest < 0.25f) && p->rest < 0.95f) { start_sleep(p, 0); return; }
    if (pawn_needs_tend(p) && p->bed >= 0) { start_sleep(p, 1); return; }
    (void)t;
    start_wander(p, 3, -1);
}

static void think_animal(Pawn *p) {
    int t = pawn_tile(p);
    const SpeciesDef *S = &SPECIES[p->species];
    if (p->mental) { mental_think(p); return; }
    if (!p->tame && !S->predator && p->lastAttacker >= 0 && (int)G->tick - p->lastHitT < 900) {
        if (start_flee(p, p->lastAttacker)) return;
    }
    if (p->food < 0.3f) {
        if (S->predator && !p->tame && (int)G->tick >= pathFailUntil[pidx(p)]) {
            if (start_eat(p, 0)) return;
            int prey = -1;
            float bd = 1e9f, bs = -1e9f;
            for (int i = 0; i < MAXPAWN; i++) {
                Pawn *q = &G->pawns[i];
                if (q == p || !q->used || q->dead || q->kind != KND_ANIMAL || q->tame) continue;
                if (q->bodySize > p->bodySize * 1.5f || q->species == p->species) continue;
                float d = dist_t(t, pawn_tile(q));
                if (d >= 40) continue;
                float sc = fminf(q->bodySize, p->bodySize * 1.2f) * 40 - d - (q->bodySize < p->bodySize * 0.35f ? 15 : 0);
                if (sc > bs && map_reachable(t, pawn_tile(q))) { bs = sc; bd = d; prey = i; }
            }
            static int lastHumanHunt = -999999;
            if (lastHumanHunt > (int)G->tick) lastHumanHunt = -999999;
            if (prey < 0 && p->food < 0.03f && S->size >= 0.8f && chance(0.05f) && (int)G->tick - lastHumanHunt > TICKS_DAY * 3) {
                for (int i = 0; i < MAXPAWN; i++) {
                    Pawn *q = &G->pawns[i];
                    if (!pawn_is_colonist(q) && !(q->kind == KND_ANIMAL && q->tame)) continue;
                    if (q->dead || q->downed || q->drafted) continue;
                    int company = 0;
                    for (int o = 0; o < MAXPAWN && !company; o++) {
                        Pawn *w = &G->pawns[o];
                        if (w != q && pawn_is_colonist(w) && dist2_t(pawn_tile(w), pawn_tile(q)) < 100) company = 1;
                    }
                    if (company) continue;
                    float d = dist_t(t, pawn_tile(q));
                    if (d < bd && d < 30 && map_reachable(t, pawn_tile(q))) { bd = d; prey = i; }
                }
                if (prey >= 0 && G->pawns[prey].kind == KND_HUMAN && p->target != prey && pawn_is_colonist(&G->pawns[prey]))
                    letter_add(LT_THREAT, "Predator", tfmt("A hungry %s is hunting %s!", S->name, pawn_name(&G->pawns[prey])), pawn_tile(p), pidx(p), LC_NONE);
            }
            if (prey >= 0) {
                if (G->pawns[prey].kind == KND_HUMAN || G->pawns[prey].tame) lastHumanHunt = (int)G->tick;
                job_set(p, JB_PREDATE, "Hunting.");
                p->job.thA = prey;
                p->target = (int16_t)prey;
                return;
            }
        }
        if (start_eat(p, 0)) return;
        if (S->herbivore && graze(p)) return;
    }
    int h = hour_of(G->tick);
    if ((h >= 22 || h < 5) && p->rest < 0.9f) { start_sleep(p, 0); return; }
    if (p->rest < 0.2f) { start_sleep(p, 0); return; }
    if (p->tame) {
        int c = home_center();
        start_wander(p, 8, dist_t(t, c) > 20 ? c : -1);
        return;
    }
    start_wander(p, 10, -1);
}

static int patient_think(Pawn *p) {
    if (p->noWork & (1u << WK_PATIENT)) return 0;
    int bleeding = p->bleed > 0.0001f;
    int bad = pawn_needs_tend(p) || bleeding || p->pain > 0.25f;
    for (int i = 0; i < p->nhd; i++) {
        int ty = p->hd[i].type;
        if ((ty == HD_INFECTION || ty == HD_FLU || ty == HD_PLAGUE) && p->hd[i].sev > 0.15f) bad = 1;
    }
    if (!bad) return 0;
    if (p->pri[WK_PATIENT] == 0) return 0;
    int doctorExists = 0;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *q = &G->pawns[i];
        if (q != p && pawn_is_colonist(q) && !q->downed && pawn_can_work(q, WK_DOCTOR)) doctorExists = 1;
    }
    if (!doctorExists && pawn_needs_tend(p) && pawn_can_work(p, WK_DOCTOR)) {
        int med = find_med(p, p);
        job_set(p, JB_TEND, "Tending to own wounds.");
        p->job.thA = pidx(p);
        p->job.thB = med;
        if (med >= 0) ri(p, med);
        return 1;
    }
    if (ai_find_bed(p, 1) < 0) return 0;
    start_sleep(p, 1);
    return 1;
}

static float apparel_score(const Pawn *p, const Item *it) {
    const ApparelDef *A = &APPAREL[it->def];
    float sf = (A->stuffCats & SC_FABRIC) && it->stuff ? STUFF[it->stuff].insCold : 1.0f;
    if (sf <= 0) sf = 1;
    float season = season_temp(G->tick - (G->tick % TICKS_DAY) + TICKS_DAY / 2);
    float coldNeed = clampf((14 - season) / 14.0f, 0, 2.5f), heatNeed = clampf((season - 26) / 10.0f, 0, 2);
    float s = 0.4f + (A->armorSharp + A->armorBlunt) * 0.6f + coldNeed * A->insCold * sf * 0.06f + heatNeed * A->insHeat * 0.08f;
    s *= 0.55f + 0.45f * it->hp / 100.0f;
    s *= 0.8f + it->quality * 0.07f;
    (void)p;
    return s;
}

static int optimize_apparel(Pawn *p) {
    static int lastCheck[MAXPAWN];
    int me = pidx(p);
    if (lastCheck[me] > (int)G->tick) lastCheck[me] = 0;
    if ((int)G->tick - lastCheck[me] < 3000) return 0;
    lastCheck[me] = (int)G->tick;
    int from = pawn_tile(p), best = -1;
    float bestGain = 0.12f;
    for (int i = 0; i < itemsHigh; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->tile < 0 || it->forbidden || it->resv || G->fog[it->tile]) continue;
        if (ITEMS[it->def].cat != IC_APPAREL || it->hp < 35) continue;
        int slot = APPAREL[it->def].slot;
        float cur = p->apparel[slot] >= 0 ? apparel_score(p, &G->items[p->apparel[slot]]) : 0;
        float gain = apparel_score(p, it) - cur;
        if (cur > 0 && gain < cur * 0.25f) continue;
        gain -= dist_t(from, it->tile) * 0.004f;
        if (gain <= bestGain) continue;
        if (!map_reachable(from, it->tile) || !area_allowed(p, it->tile) || ai_ignored(p, it->tile)) continue;
        bestGain = gain;
        best = i;
    }
    if (best < 0) return 0;
    job_set(p, JB_WEAR, tfmt("Putting on %s.", ITEMS[G->items[best].def].name));
    if (!ri(p, best)) { p->job.type = JB_NONE; return 0; }
    p->job.thA = best;
    return 1;
}

static void think_human(Pawn *p) {
    int t = pawn_tile(p);
    if (p->prisoner) { think_prisoner(p); return; }
    if (p->mental) { mental_think(p); return; }
    if (p->faction != FAC_PLAYER) { lord_think(p); return; }
    if (p->drafted) return;
    int en = enemy_near(p, 9);
    if (en >= 0 && (int)G->tick > p->dangerT) {
        p->dangerT = (int)G->tick + 300;
        if (start_flee(p, en)) return;
    }
    if (p->food < 0.12f && start_eat(p, 0)) return;
    if (p->rest < 0.08f) { start_sleep(p, 0); return; }
    if (patient_think(p)) return;
    int sch = pawn_sched_now(p);
    if (sch == SCH_SLEEP && p->rest < 0.97f) { start_sleep(p, 0); return; }
    if (p->food < 0.3f && start_eat(p, 0)) return;
    if (sch == SCH_JOY && p->joy < 0.98f && start_joy(p)) return;
    if (sch == SCH_ANY) {
        if (p->rest < 0.28f) { start_sleep(p, 0); return; }
        if (p->joy < 0.3f && start_joy(p)) return;
    }
    if (sch != SCH_SLEEP && optimize_apparel(p)) return;
    if (sch != SCH_JOY && sch != SCH_SLEEP && work_find(p)) { p->idleT = 0; return; }
    if (sch == SCH_JOY && start_joy(p)) return;
    p->idleT += 1;
    int c = home_center();
    start_wander(p, 6, dist_t(t, c) > 18 ? c : -1);
    pawn_set_status(p, "Wandering.");
}

void ai_think(Pawn *p) {
    if (p->carried || p->downed) return;
    if (p->jobFailT > 0) { p->jobFailT--; return; }
    if (p->kind == KND_HUMAN) think_human(p);
    else if (p->kind == KND_ANIMAL) {
        if (p->lord >= 0 && !p->tame) lord_think(p);
        else think_animal(p);
    } else lord_think(p);
    if (p->job.type == JB_NONE) p->jobFailT = 30;
}

void ai_start(Pawn *p, int type) { job_set(p, type, NULL); }

static void needs_interrupt(Pawn *p) {
    if (p->kind != KND_HUMAN || p->faction != FAC_PLAYER || p->drafted || p->mental || p->prisoner) return;
    int jt = p->job.type;
    if (jt == JB_EAT || jt == JB_SLEEP || jt == JB_FLEE || jt == JB_RESCUE || jt == JB_TEND || jt == JB_FIREFIGHT) return;
    if (p->job.forced) return;
    if ((p->food < 0.12f || p->rest < 0.08f)) { ai_interrupt(p); return; }
    int sch = pawn_sched_now(p);
    if (sch == SCH_SLEEP && jt != JB_SLEEP && p->rest < 0.85f && jt != JB_BILL && jt != JB_BUILD) { ai_interrupt(p); return; }
    if (sch == SCH_JOY && jt != JB_JOY && p->joy < 0.9f) { ai_interrupt(p); return; }
    int en = enemy_near(p, 8);
    if (en >= 0 && jt != JB_FLEE) { p->dangerT = 0; ai_interrupt(p); return; }
    if (pawn_needs_tend(p) && p->bleed > 0.1f && jt != JB_SLEEP) ai_interrupt(p);
}

static void sleep_wake_thoughts(Pawn *p) {
    if (p->kind != KND_HUMAN) return;
    int t = pawn_tile(p);
    int b = G->bldAt[t] - 1;
    int inBed = b >= 0 && G->blds[b].state == BS_DONE && (BLDS[G->blds[b].def].flags & BF_BED);
    if (!inBed) pawn_add_thought(p, TH_SLEPT_GROUND, -1);
    float T = map_temp(t);
    if (T < pawn_temp_min(p) - 2) pawn_add_thought(p, TH_SLEPT_COLD, -1);
    if (T > pawn_temp_max(p) + 2) pawn_add_thought(p, TH_SLEPT_HOT, -1);
    if (map_outdoors(t)) pawn_add_thought(p, TH_SLEPT_OUTSIDE, -1);
    int r = G->roomOf[t];
    if (inBed && r >= 0 && r < nRooms && ROOMS[r].role == 2) pawn_add_thought(p, TH_SLEPT_BARRACKS, -1);
}

static int patient_done(Pawn *p) {
    if (p->downed) return 0;
    if (pawn_needs_tend(p) || p->bleed > 0.0001f) return 0;
    for (int i = 0; i < p->nhd; i++) {
        int ty = p->hd[i].type;
        if ((ty >= HD_CUT && ty <= HD_FROSTBITE) && p->hd[i].sev > 2) return 0;
        if ((ty == HD_INFECTION || ty == HD_FLU || ty == HD_PLAGUE) && p->hd[i].sev > 0.05f) return 0;
        if (ty == HD_BLOODLOSS && p->hd[i].sev > 0.2f) return 0;
    }
    return 1;
}

void ai_job_tick(Pawn *p) {
    Job *j = &p->job;
    if ((G->tick + pidx(p)) % 120 == 0) needs_interrupt(p);
    if (j->type == JB_NONE) return;
    int r;
    switch (j->type) {
    case JB_GOTO:
    case JB_FLEE:
        r = go(p, j->tileA, 0);
        if (r != 0) {
            if (p->drafted) pawn_set_status(p, "Drafted, standing by.");
            ai_end_job(p, r > 0);
        }
        return;
    case JB_WANDER:
        if (j->stage == 0) {
            r = go(p, j->tileA, 0);
            if (r < 0) { ai_end_job(p, 0); return; }
            if (r > 0) j->stage = 1;
        } else if (--j->timer <= 0) ai_end_job(p, 1);
        return;
    case JB_WAIT:
        if (--j->timer <= 0) ai_end_job(p, 1);
        return;
    case JB_EXIT:
        r = go(p, j->tileA, 0);
        if (r > 0 || (r < 0 && (TX(pawn_tile(p)) <= 1 || TY(pawn_tile(p)) <= 1 || TX(pawn_tile(p)) >= G->W - 2 || TY(pawn_tile(p)) >= G->H - 2))) {
            pawn_despawn(p);
            return;
        }
        if (r < 0) ai_end_job(p, 0);
        return;
    case JB_EAT: {
        int f = j->thA;
        if (f < 0 || !G->items[f].used) { ai_end_job(p, 0); return; }
        Item *it = &G->items[f];
        if (j->stage == 0) {
            if (it->tile < 0 && it->holder != pidx(p)) { ai_end_job(p, 0); return; }
            r = go(p, it->tile, 0);
            if (r < 0) { ai_end_job(p, 0); return; }
            if (r == 0) return;
            if (p->kind != KND_HUMAN) {
                j->stage = 4;
                j->timer = 300;
                pawn_set_status(p, "Eating.");
                return;
            }
            int n = item_nutrition_units(f, 1.0f - p->food + 0.05f);
            int c = carry_take(p, f, n);
            if (c < 0) { ai_end_job(p, 0); return; }
            j->thA = c;
            int spot = -1;
            if (!p->prisoner && !j->extra && find_table_spot(p, &spot)) {
                j->tileB = spot;
                rt(p, spot);
                j->stage = 3;
            } else {
                j->tileB = pawn_tile(p);
                j->stage = 4;
                j->extra |= 2;
                j->timer = ITEMS[G->items[c].def].cat == IC_MEAL ? 500 : 350;
                pawn_set_status(p, tfmt("Eating %s.", ITEMS[G->items[c].def].name));
            }
            return;
        }
        if (j->stage == 3) {
            r = go(p, j->tileB, 0);
            if (r < 0) {
                j->stage = 4;
                j->extra |= 2;
                j->timer = 500;
                return;
            }
            if (r > 0) {
                j->stage = 4;
                j->timer = ITEMS[it->def].cat == IC_MEAL ? 500 : 350;
                pawn_set_status(p, tfmt("Eating %s.", ITEMS[it->def].name));
            }
            return;
        }
        if (j->stage == 4) {
            if (--j->timer > 0) {
                if (j->timer % 120 == 0) sfx_at(SFX_EAT, p->fx, p->fy, 0.25f);
                return;
            }
            if (p->kind != KND_HUMAN) {
                if (it->tile >= 0 || it->holder == pidx(p)) {
                    int n = item_nutrition_units(f, 1.0f - p->food);
                    if (it->def == IT_CORPSE) {
                        eat_finish(p, f, 0);
                    } else if (n >= it->count) eat_finish(p, f, 0);
                    else {
                        it->count -= n;
                        p->food = fminf(1, p->food + ITEMS[it->def].nutrition * n);
                    }
                }
                ai_end_job(p, 1);
                return;
            }
            eat_finish(p, f, (j->extra & 2) != 0);
            ai_end_job(p, 1);
            if (p->mental == MS_BINGE) p->food = 0.4f;
        }
        return;
    }
    case JB_GRAZE:
        if (j->stage == 0) {
            r = go(p, j->tileA, 0);
            if (r < 0) { ai_end_job(p, 0); return; }
            if (r > 0) { j->stage = 1; j->timer = 300; }
            return;
        }
        if (--j->timer <= 0) {
            int t = j->tileA;
            if (G->plant[t]) {
                float n = PLANTS[G->plant[t]].nutrition * G->growth[t];
                p->food = fminf(1, p->food + n * 1.5f / fmaxf(0.3f, p->bodySize));
                G->growth[t] *= 0.35f;
                if (PLANTS[G->plant[t]].kind == PK_GRASS || G->growth[t] < 0.08f) map_kill_plant(t);
            }
            ai_end_job(p, 1);
        }
        return;
    case JB_SLEEP: {
        if (j->stage == 0) {
            if (j->thA >= 0 && (!G->blds[j->thA].used || G->blds[j->thA].state != BS_DONE)) { ai_end_job(p, 0); return; }
            r = go(p, j->tileA, 0);
            if (r < 0) {
                j->tileA = pawn_tile(p);
                j->thA = -1;
                j->stage = 1;
                return;
            }
            if (r > 0) {
                j->stage = 1;
                pawn_set_status(p, j->extra ? "Resting in bed, recovering." : "Sleeping.");
            }
            return;
        }
        if ((G->tick + pidx(p)) % 60 != 0) return;
        if (j->extra) {
            if (patient_done(p)) { ai_end_job(p, 1); return; }
            if (++j->timer > 3 * TICKS_DAY / 60) { ai_end_job(p, 1); return; }
            return;
        }
        int sch = p->kind == KND_HUMAN ? pawn_sched_now(p) : SCH_SLEEP;
        int wake = p->rest >= 0.999f || (sch != SCH_SLEEP && p->rest > 0.85f);
        if (p->kind == KND_ANIMAL) {
            int h = hour_of(G->tick);
            wake = p->rest >= 0.99f && h >= 5 && h < 22;
            if (p->food < 0.15f) wake = 1;
        }
        if (p->food < 0.08f) wake = 1;
        if (wake) {
            sleep_wake_thoughts(p);
            ai_end_job(p, 1);
        }
        return;
    }
    case JB_LAYDOWN:
        return;
    case JB_JOY: {
        if (j->stage == 0) {
            r = go(p, j->tileA, 0);
            if (r < 0) { ai_end_job(p, 0); return; }
            if (r > 0) j->stage = 1;
            return;
        }
        if (j->thA >= 0 && G->blds[j->thA].used) {
            Bld *b = &G->blds[j->thA];
            int dx = b->x + b->w / 2 - p->x, dy = b->y + b->h / 2 - p->y;
            if (abs(dx) > abs(dy)) p->dir = dx > 0 ? 1 : 3;
            else p->dir = dy > 0 ? 0 : 2;
            if (b->def == BD_TV && !b->powered) { ai_end_job(p, 0); return; }
            if (b->def == BD_HORSESHOES && j->timer % 240 == 0) mote_add(7, p->fx, p->fy, "", WHITE);
        }
        if (p->joyKind == JOY_WALK && j->timer % 200 == 0) {
            int t = pawn_tile(p);
            for (int k = 0; k < 10; k++) {
                int x = p->x + rndr(-6, 6), y = p->y + rndr(-6, 6);
                if (INB(x, y) && map_standable(IDX(x, y)) && !map_roofed(IDX(x, y)) && map_reachable(t, IDX(x, y))) {
                    j->tileA = IDX(x, y);
                    j->stage = 0;
                    break;
                }
            }
        }
        if (--j->timer <= 0 || p->joy >= 0.999f) {
            if (p->joyKind == JOY_SKYGAZE && G->cond[CD_AURORA] > 0) pawn_add_thought(p, TH_AURORA, -1);
            ai_end_job(p, 1);
        }
        return;
    }
    case JB_TANTRUM: {
        Bld *b = &G->blds[j->thA];
        if (!b->used) { ai_end_job(p, 1); return; }
        if (j->stage == 0) {
            r = go(p, IDX(b->x, b->y), 1);
            if (r < 0) { ai_end_job(p, 0); return; }
            if (r > 0) j->stage = 1;
            return;
        }
        if (++j->timer % 80 == 0) {
            bld_damage(j->thA, 8, pidx(p));
            sfx_at(SFX_IMPACT, b->x + 0.5f, b->y + 0.5f, 0.6f);
            if (j->timer > 800) ai_end_job(p, 1);
        }
        return;
    }
    case JB_MENTAL:
        r = go(p, j->tileA, 0);
        if (r < 0) { ai_end_job(p, 0); return; }
        if (r > 0) {
            map_set_fire(j->tileA, 80);
            ai_end_job(p, 1);
        }
        return;
    case JB_PREDATE: {
        Pawn *q = &G->pawns[j->thA];
        if (!q->used) { ai_end_job(p, 0); return; }
        if (q->dead) {
            int c = -1;
            for (int i = 0; i < MAXITEM; i++)
                if (G->items[i].used && G->items[i].def == IT_CORPSE && G->items[i].corpse == j->thA && G->items[i].tile >= 0) { c = i; break; }
            if (c >= 0) {
                job_set(p, JB_EAT, "Eating.");
                p->job.thA = c;
                ri(p, c);
                return;
            }
            ai_end_job(p, 1);
            return;
        }
        if (dist_t(pawn_tile(p), pawn_tile(q)) > 1.5f) {
            if (j->stage == 0 || (G->tick + pidx(p)) % 30 == 0) {
                if (!ai_path_to(p, pawn_tile(q), 1)) { ai_end_job(p, 0); return; }
                j->stage = 1;
            }
            if (ai_move_tick(p) < 0) ai_end_job(p, 0);
            return;
        }
        if (p->cooldown <= 0) combat_melee(p, q);
        return;
    }
    case JB_ATTACK:
        return;
    default:
        if (!work_job_tick(p)) ai_end_job(p, 0);
        return;
    }
}

int ai_float_options(Pawn *p, int tile, char labels[][64], int *types, int max) {
    int n = 0;
#define OPT(type, ...) do { if (n < max) { snprintf(labels[n], 64, __VA_ARGS__); types[n] = type; n++; } } while (0)
    int pi = pawn_at(tile, pidx(p));
    if (pi >= 0) {
        Pawn *q = &G->pawns[pi];
        if (q->downed && !q->dead) {
            if (q->faction == FAC_PLAYER || q->guest || (q->kind == KND_ANIMAL && q->tame)) OPT(OPT_RESCUE, "Rescue %s", pawn_name(q));
            else if (q->kind == KND_HUMAN && !q->prisoner) OPT(OPT_CAPTURE, "Capture %s", pawn_name(q));
        }
        if (pawn_needs_tend(q) && !p->downed && !(p->noWork & (1u << WK_DOCTOR)) && (q->downed || pawn_in_bed(q) || q == p || q->kind == KND_ANIMAL))
            OPT(OPT_TEND, "Tend %s", pawn_name(q));
        if (q->lord >= 0 && G->lords[q->lord].type == LORD_TRADE && q->lord == G->tradeLord && pi == G->tradeTrader) OPT(OPT_TRADE, "Trade with %s", pawn_name(q));
        if (q->prisoner && !(p->noWork & (1u << WK_WARDEN))) OPT(OPT_CHAT, "Chat with prisoner %s", pawn_name(q));
        if (pawn_hostile_to(p, q) && pawn_capable_violence(p) && !q->dead) OPT(OPT_ATTACK, "Attack %s", pawn_name(q));
    }
    int it = G->itemAt[tile] - 1;
    if (it >= 0) {
        Item *I = &G->items[it];
        int cat = ITEMS[I->def].cat;
        if ((cat == IC_RANGED || cat == IC_MELEE) && pawn_capable_violence(p)) OPT(OPT_EQUIP, "Equip %s", item_label(I));
        if (cat == IC_APPAREL) OPT(OPT_WEAR, "Wear %s", item_label(I));
        if ((ITEMS[I->def].flags & IF_HUMANEDIBLE) && p->food < 0.95f) OPT(OPT_EAT, "Eat %s", ITEMS[I->def].name);
        OPT(OPT_HAUL, "Haul %s", item_label(I));
    }
    if (G->rock[tile] && !G->fog[tile] && !(p->noWork & (1u << WK_MINE))) OPT(OPT_MINE, "Mine %s", G->ore[tile] ? ORE_NAMES[G->ore[tile]] : ROCK_NAMES[G->rockType[tile]]);
    int b = G->bldAt[tile] - 1;
    if (b >= 0 && G->blds[b].state != BS_DONE && !(p->noWork & (1u << WK_CONSTRUCT))) OPT(OPT_BUILD, "Prioritize building %s", BLDS[G->blds[b].def].name);
    if (G->plant[tile]) {
        const PlantDef *P = &PLANTS[G->plant[tile]];
        if (P->harvestItem && G->growth[tile] >= 0.95f && !(p->noWork & (1u << WK_PLANTCUT))) OPT(OPT_HARVEST, "Harvest %s", P->name);
        if (!(p->noWork & (1u << WK_PLANTCUT))) OPT(OPT_CUT, "%s %s", P->kind == PK_TREE ? "Chop down" : "Cut", P->name);
    }
    if (p->carry >= 0) OPT(OPT_DROPCARRY, "Drop %s", item_label(&G->items[p->carry]));
    OPT(OPT_GOTO, "Go here");
#undef OPT
    return n;
}
