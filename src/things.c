#include "game.h"

static int itemHint, bldHint;
int itemsHigh = MAXITEM, bldsHigh = MAXBLD;
static int storeCells[MAXT], nStore, storeDirty = 1;

void things_store_dirty(void) { storeDirty = 1; }

static void rebuild_store(void) {
    nStore = 0;
    int N = G->W * G->H;
    for (int t = 0; t < N; t++) {
        int z = G->zone[t];
        int st = 0;
        if (z > 0 && G->zones[z - 1].used && (G->zones[z - 1].type == ZN_STOCK || G->zones[z - 1].type == ZN_DUMP)) st = 1;
        int b = G->bldAt[t] - 1;
        if (b >= 0 && G->blds[b].state == BS_DONE && (BLDS[G->blds[b].def].flags & BF_STORAGE)) st = 1;
        if (st) storeCells[nStore++] = t;
    }
    storeDirty = 0;
}

int item_alloc(void) {
    for (int k = 0; k < MAXITEM; k++) {
        int i = (itemHint + k) % MAXITEM;
        if (!G->items[i].used) {
            itemHint = i + 1;
            memset(&G->items[i], 0, sizeof(Item));
            G->items[i].used = 1;
            G->items[i].tile = -1;
            G->items[i].holder = -1;
            G->items[i].corpse = -1;
            G->items[i].inBld = -1;
            G->items[i].hp = 100;
            return i;
        }
    }
    return -1;
}

void item_place(int i, int tile) {
    Item *it = &G->items[i];
    if (tile < 0) return;
    it->tile = tile;
    it->holder = -1;
    it->inBld = -1;
    G->itemAt[tile] = (int16_t)(i + 1);
}
void item_unplace(int i) {
    Item *it = &G->items[i];
    if (it->tile >= 0 && G->itemAt[it->tile] == i + 1) G->itemAt[it->tile] = 0;
    it->tile = -1;
}

int item_spawn(int def, int count, int tile, int stuff, int quality) {
    int i = item_alloc();
    if (i < 0) return -1;
    Item *it = &G->items[i];
    it->def = (uint8_t)def;
    it->count = (int16_t)count;
    it->stuff = (uint8_t)stuff;
    it->quality = (uint8_t)quality;
    it->hp = 100;
    if (tile >= 0) {
        if (G->itemAt[tile]) {
            it->used = 0;
            return item_spawn_near(def, count, tile, stuff, quality);
        }
        item_place(i, tile);
    }
    return i;
}

static int can_merge(const Item *a, int def, int stuff, int quality) {
    return a->def == def && ITEMS[def].stack > 1 && a->stuff == stuff && a->quality == quality && a->count < ITEMS[def].stack;
}

int item_spawn_near(int def, int count, int tile, int stuff, int quality) {
    int last = -1;
    int stack = ITEMS[def].stack > 0 ? ITEMS[def].stack : 1;
    int guard = 0;
    while (count > 0 && guard++ < 200) {
        int t = map_nearest_free(tile, def, 14);
        if (t < 0) t = map_nearest_free(tile, 0, 40);
        if (t < 0) return last;
        int ex = G->itemAt[t] - 1;
        if (ex >= 0 && can_merge(&G->items[ex], def, stuff, quality)) {
            int room = stack - G->items[ex].count;
            int add = count < room ? count : room;
            G->items[ex].count += add;
            count -= add;
            last = ex;
            continue;
        }
        if (ex >= 0) {
            int t2 = map_nearest_free(t, 0, 40);
            if (t2 < 0 || G->itemAt[t2]) return last;
            t = t2;
        }
        int n = count < stack ? count : stack;
        int i = item_alloc();
        if (i < 0) return last;
        Item *it = &G->items[i];
        it->def = (uint8_t)def;
        it->count = (int16_t)n;
        it->stuff = (uint8_t)stuff;
        it->quality = (uint8_t)quality;
        item_place(i, t);
        count -= n;
        last = i;
    }
    return last;
}

void item_destroy(int i) {
    if (i < 0 || i >= MAXITEM || !G->items[i].used) return;
    Item *it = &G->items[i];
    item_unplace(i);
    if (it->holder >= 0) {
        Pawn *p = &G->pawns[it->holder];
        if (p->carry == i) p->carry = -1;
        if (p->weapon == i) p->weapon = -1;
        for (int s = 0; s < AP_SLOTS; s++)
            if (p->apparel[s] == i) p->apparel[s] = -1;
    }
    if (it->inBld >= 0) {
        Bld *b = &G->blds[it->inBld];
        if (b->contents == i) b->contents = -1;
    }
    for (int k = 0; k < MAXBLD; k++)
        if (G->blds[k].used && G->blds[k].contents == i && G->blds[k].state != BS_DONE) G->blds[k].contents = -1;
    it->used = 0;
}

int item_split(int i, int count) {
    Item *it = &G->items[i];
    if (count >= it->count) return i;
    int n = item_alloc();
    if (n < 0) return -1;
    it = &G->items[i];
    Item *ni = &G->items[n];
    ni->def = it->def;
    ni->stuff = it->stuff;
    ni->quality = it->quality;
    ni->hp = it->hp;
    ni->rot = it->rot;
    ni->count = (int16_t)count;
    it->count -= count;
    return n;
}

void haul_drop_carry(Pawn *p) {
    if (p->carry < 0) return;
    int i = p->carry;
    p->carry = -1;
    Item *it = &G->items[i];
    if (!it->used) return;
    it->holder = -1;
    it->resv = 0;
    int t = pawn_tile(p);
    int ex = G->itemAt[t] - 1;
    if (ex < 0 && map_standable(t)) { item_place(i, t); return; }
    if (ex >= 0 && can_merge(&G->items[ex], it->def, it->stuff, it->quality)) {
        int room = ITEMS[it->def].stack - G->items[ex].count;
        if (room >= it->count) {
            G->items[ex].count += it->count;
            it->used = 0;
            return;
        }
        G->items[ex].count += room;
        it->count -= room;
    }
    int nt = map_nearest_free(t, it->def, 12);
    if (nt < 0) nt = map_nearest_free(t, 0, 40);
    if (nt < 0) { it->used = 0; return; }
    ex = G->itemAt[nt] - 1;
    if (ex >= 0 && can_merge(&G->items[ex], it->def, it->stuff, it->quality)) {
        int room = ITEMS[it->def].stack - G->items[ex].count;
        int add = it->count < room ? it->count : room;
        G->items[ex].count += add;
        it->count -= add;
        if (it->count <= 0) { it->used = 0; return; }
        nt = map_nearest_free(nt, 0, 40);
        if (nt < 0) { it->used = 0; return; }
    }
    item_place(i, nt);
}

int find_item(Pawn *p, int (*pred)(const Item *, void *), void *ud, int maxDist, int *bestOut) {
    int from = pawn_tile(p), best = -1;
    float bd = 1e18f;
    int md2 = maxDist > 0 ? maxDist * maxDist : 0x7fffffff;
    for (int i = 0; i < MAXITEM; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->tile < 0 || it->forbidden || it->resv) continue;
        if (G->fog[it->tile]) continue;
        int d2 = dist2_t(from, it->tile);
        if (d2 > md2 || d2 >= bd) continue;
        if (!pred(it, ud)) continue;
        if (!map_reachable(from, it->tile)) continue;
        if (ai_ignored(p, it->tile)) continue;
        bd = (float)d2;
        best = i;
    }
    if (bestOut) *bestOut = best;
    return best;
}

void bld_footprint(int def, int rot, int *w, int *h) {
    int bw = BLDS[def].w, bh = BLDS[def].h;
    if (rot & 1) { *w = bh; *h = bw; }
    else { *w = bw; *h = bh; }
}

int bld_interact_tile(const Bld *b) {
    const BldDef *d = &BLDS[b->def];
    if (!(d->flags & (BF_BENCH | BF_JOY)) && !d->joy && b->def != BD_COMMS) return -1;
    float cx = (d->w - 1) * 0.5f, cy = (d->h - 1) * 0.5f;
    float dx = d->iox - cx, dy = d->ioy - cy;
    for (int r = 0; r < b->rot; r++) { float t = dx; dx = -dy; dy = t; }
    float ncx = (b->w - 1) * 0.5f, ncy = (b->h - 1) * 0.5f;
    int ix = b->x + (int)lroundf(ncx + dx), iy = b->y + (int)lroundf(ncy + dy);
    if (!INB(ix, iy)) return -1;
    return IDX(ix, iy);
}

int bld_cost_item(const Bld *b, int slot) {
    const BldDef *d = &BLDS[b->def];
    if (d->flags & BF_STUFF) {
        if (slot == 0) return STUFF[b->stuff].itemDef;
        return slot - 1 < 3 ? d->costItem[slot - 1] : 0;
    }
    return d->costItem[slot];
}
int bld_cost_count(const Bld *b, int slot) {
    const BldDef *d = &BLDS[b->def];
    if (d->flags & BF_STUFF) {
        if (slot == 0) return d->stuffCost;
        return slot - 1 < 3 ? d->costCount[slot - 1] : 0;
    }
    return d->costCount[slot];
}
int bld_needs_material(const Bld *b, int *item, int *count) {
    if (b->state == BS_DONE) return 0;
    for (int s = 0; s < 3; s++) {
        int it = bld_cost_item(b, s), c = bld_cost_count(b, s);
        if (it <= 0 || c <= 0) continue;
        if (b->have[s] < c) {
            if (item) *item = it;
            if (count) *count = c - b->have[s];
            return s + 1;
        }
    }
    return 0;
}

int bld_can_place(int def, int x, int y, int rot, int forBlueprint) {
    int w, h;
    bld_footprint(def, rot, &w, &h);
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++) {
            if (!INB(xx, yy)) return 0;
            int t = IDX(xx, yy);
            if (G->fog[t]) return 0;
            if (def == BD_CONDUIT) {
                if (G->conduit[t] || G->rock[t]) return 0;
                continue;
            }
            if (G->rock[t]) return 0;
            if (G->terrain[t] == TR_DEEP && G->floor[t] != FL_BRIDGE) return 0;
            if (G->terrain[t] == TR_SHALLOW && G->floor[t] != FL_BRIDGE && (BLDS[def].flags & (BF_IMPASS | BF_WALL))) return 0;
            if (G->terrain[t] == TR_MARSH && def != BD_SANDBAGS && G->floor[t] != FL_BRIDGE && (BLDS[def].flags & BF_WALL)) return 0;
            if (G->bldAt[t]) return 0;
            if (G->zone[t] && G->zones[G->zone[t] - 1].type == ZN_GROW && (BLDS[def].flags & BF_IMPASS)) return 0;
            if (def == BD_GRAVE && G->floor[t]) return 0;
        }
    (void)forBlueprint;
    return 1;
}

static int bld_alloc(void) {
    for (int k = 0; k < MAXBLD; k++) {
        int i = (bldHint + k) % MAXBLD;
        if (!G->blds[i].used) {
            bldHint = i + 1;
            return i;
        }
    }
    return -1;
}

int bld_create(int def, int stuff, int x, int y, int rot, int state, int faction) {
    if (def == BD_CONDUIT) {
        int t = IDX(x, y);
        G->conduit[t] = state == BS_DONE ? 1 : 2;
        if (state == BS_DONE) powerDirty = 1;
        return -1;
    }
    int b = bld_alloc();
    if (b < 0) return -1;
    Bld *B = &G->blds[b];
    memset(B, 0, sizeof *B);
    B->used = 1;
    B->def = (uint8_t)def;
    B->stuff = (uint8_t)stuff;
    B->rot = (uint8_t)(BLDS[def].flags & BF_ROTATE ? rot & 3 : 0);
    int w, h;
    bld_footprint(def, B->rot, &w, &h);
    B->x = (int16_t)x;
    B->y = (int16_t)y;
    B->w = (int16_t)w;
    B->h = (int16_t)h;
    B->state = (uint8_t)state;
    B->faction = (uint8_t)faction;
    B->powerOn = 1;
    B->net = -1;
    B->owner[0] = B->owner[1] = -1;
    B->contents = -1;
    B->turretTarget = -1;
    B->target = def == BD_COOLER ? 18 : 21;
    B->color = (uint8_t)rndi(5);
    float hpf = (BLDS[def].flags & BF_STUFF) && stuff ? STUFF[stuff].hp : 1.0f;
    B->hpMax = BLDS[def].hp * hpf;
    B->hp = state == BS_DONE ? B->hpMax : B->hpMax * 0.1f;
    float wf = (BLDS[def].flags & BF_STUFF) && stuff ? STUFF[stuff].work : 1.0f;
    B->total = BLDS[def].work * wf;
    B->quality = QL_NORMAL;
    B->built = (int)G->tick;
    if (def == BD_HBED) B->medical = 1;
    for (int yy = y; yy < y + h; yy++)
        for (int xx = x; xx < x + w; xx++) G->bldAt[IDX(xx, yy)] = (int16_t)(b + 1);
    if (state == BS_DONE) bld_finish(b);
    return b;
}

void bld_finish(int b) {
    Bld *B = &G->blds[b];
    B->state = BS_DONE;
    B->hp = B->hpMax;
    B->work = B->total;
    const BldDef *d = &BLDS[B->def];
    for (int y = B->y; y < B->y + B->h; y++)
        for (int x = B->x; x < B->x + B->w; x++) {
            int t = IDX(x, y);
            if (G->plant[t] && (d->flags & (BF_IMPASS | BF_WALL | BF_BED | BF_TABLE | BF_BENCH)) ) map_kill_plant(t);
            if (G->plant[t] && B->def != BD_HYDROPONICS && B->def != BD_SPIKETRAP && B->def != BD_GRAVE) map_kill_plant(t);
            if (B->def == BD_HYDROPONICS && G->plant[t]) map_kill_plant(t);
            int it = G->itemAt[t] - 1;
            if (it >= 0 && !(d->flags & BF_STORAGE) && B->def != BD_GRAVE) {
                item_unplace(it);
                int nt = map_nearest_free(t, G->items[it].def, 10);
                if (nt >= 0 && !G->itemAt[nt]) item_place(it, nt);
                else if (nt >= 0) {
                    int ex = G->itemAt[nt] - 1;
                    G->items[ex].count += G->items[it].count;
                    G->items[it].used = 0;
                } else G->items[it].used = 0;
            }
            if (d->flags & (BF_IMPASS | BF_WALL)) {
                for (int pi = 0; pi < MAXPAWN; pi++) {
                    Pawn *p = &G->pawns[pi];
                    if (!p->used || p->dead) continue;
                    if (p->x == x && p->y == y) {
                        int nt = map_nearest_free(t, 0, 6);
                        if (nt >= 0) pawn_teleport(p, nt);
                    }
                }
            }
        }
    if (d->flags & BF_FUEL) B->fuel = d->fuelCap * 0.0f;
    if (B->def == BD_DROPPOD || B->def == BD_SHIPCHUNK) B->fuel = 0;
    if (B->faction == FAC_PLAYER && B->def != BD_DROPPOD && B->def != BD_SHIPCHUNK)
        for (int y = B->y - 3; y < B->y + B->h + 3; y++)
            for (int x = B->x - 3; x < B->x + B->w + 3; x++)
                if (INB(x, y)) G->area[IDX(x, y)] |= AREA_HOME;
    pathDirty = roomsDirty = powerDirty = lightDirty = texDirty = 1;
    things_store_dirty();
}

void bld_destroy(int b, int leaveResources, int byDamage) {
    Bld *B = &G->blds[b];
    if (!B->used) return;
    const BldDef *d = &BLDS[B->def];
    int cx = B->x + B->w / 2, cy = B->y + B->h / 2;
    int ct = IDX(cx, cy);
    for (int y = B->y; y < B->y + B->h; y++)
        for (int x = B->x; x < B->x + B->w; x++) {
            int t = IDX(x, y);
            if (G->bldAt[t] == b + 1) G->bldAt[t] = 0;
            if (byDamage && B->state == BS_DONE) map_add_filth(t, 5, 80);
        }
    if (leaveResources) {
        float frac = B->state == BS_DONE ? (byDamage ? 0.25f : 0.75f) : 1.0f;
        for (int s = 0; s < 3; s++) {
            int it = bld_cost_item(B, s);
            int c = B->state == BS_DONE ? bld_cost_count(B, s) : B->have[s];
            int n = (int)(c * frac);
            if (it > 0 && n > 0) item_spawn_near(it, n, ct, 0, 0);
        }
    }
    if (B->contents >= 0 && B->contents < MAXITEM && G->items[B->contents].used) {
        Item *it = &G->items[B->contents];
        if (it->inBld == b || B->state == BS_DONE) {
            it->inBld = -1;
            it->resv = 0;
            if (it->tile < 0 && it->holder < 0) {
                int nt = map_nearest_free(ct, it->def, 10);
                if (nt >= 0 && !G->itemAt[nt]) item_place(B->contents, nt);
            }
        } else it->resv = 0;
    }
    for (int i = 0; i < MAXITEM; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->inBld != b) continue;
        it->inBld = -1;
        int nt = map_nearest_free(ct, it->def, 10);
        if (nt >= 0 && !G->itemAt[nt]) item_place(i, nt);
        else if (nt >= 0) {
            int ex = G->itemAt[nt] - 1;
            if (G->items[ex].def == it->def) { G->items[ex].count += it->count; it->used = 0; }
            else it->used = 0;
        } else it->used = 0;
    }
    for (int k = 0; k < B->nbills; k++) {
        int bi = B->bills[k];
        if (bi >= 0 && bi < MAXBILL) G->bills[bi].used = 0;
    }
    for (int pi = 0; pi < MAXPAWN; pi++) {
        Pawn *p = &G->pawns[pi];
        if (!p->used) continue;
        if (p->bed == b) p->bed = -1;
        if (p->job.type != JB_NONE && (p->job.thA == b || p->job.thB == b)) {
            int jt = p->job.type;
            if (jt == JB_BUILD || jt == JB_DELIVER || jt == JB_DECONSTRUCT || jt == JB_BILL || jt == JB_RESEARCH || jt == JB_SLEEP ||
                jt == JB_JOY || jt == JB_REFUEL || jt == JB_REPAIR || jt == JB_BURY || jt == JB_RESCUE || jt == JB_CAPTURE)
                ai_interrupt(p);
        }
    }
    if (B->def == BD_TURRET && byDamage && B->state == BS_DONE) combat_explode(ct, 2.5f, 15, DM_BOMB, -1);
    if (B->def == BD_BATTERY && byDamage && B->stored > 100) map_set_fire(ct, 100);
    B->used = 0;
    pathDirty = roomsDirty = powerDirty = lightDirty = texDirty = 1;
    things_store_dirty();
    if (d->flags & BF_WALL) map_roof_collapse_check(ct);
}

void bld_damage(int b, float dmg, int attacker) {
    Bld *B = &G->blds[b];
    if (!B->used) return;
    B->hp -= dmg;
    (void)attacker;
    if (B->hp <= 0) {
        if (B->state != BS_DONE) bld_destroy(b, 1, 0);
        else bld_destroy(b, 1, 1);
    }
}

int bld_link_mask(int t, int def) {
    int x = TX(t), y = TY(t), m = 0;
    static const int dx[4] = {0, 1, 0, -1}, dy[4] = {-1, 0, 1, 0};
    for (int k = 0; k < 4; k++) {
        int nx = x + dx[k], ny = y + dy[k];
        if (!INB(nx, ny)) continue;
        int b = G->bldAt[IDX(nx, ny)] - 1;
        if (b < 0) continue;
        int nd = G->blds[b].def;
        if (nd == def || (def == BD_WALL && (nd == BD_COOLER || nd == BD_VENT || nd == BD_DOOR || nd == BD_AUTODOOR) && G->blds[b].state == BS_DONE))
            m |= 1 << k;
    }
    return m;
}

int zone_create(int type) {
    for (int z = 0; z < MAXZONE; z++) {
        Zone *Z = &G->zones[z];
        if (Z->used) continue;
        memset(Z, 0, sizeof *Z);
        Z->used = 1;
        Z->type = (uint8_t)type;
        Z->prio = 2;
        int num = 1;
        for (int k = 0; k < MAXZONE; k++)
            if (G->zones[k].used && G->zones[k].type == type && k != z) num++;
        if (type == ZN_STOCK) {
            snprintf(Z->name, sizeof Z->name, "Stockpile %d", num);
            for (int i = 1; i < IT_COUNT; i++) {
                int c = ITEMS[i].cat;
                if (c == IC_CHUNK || i == IT_CORPSE) continue;
                Z->filter[i >> 6] |= 1ull << (i & 63);
            }
        } else if (type == ZN_DUMP) {
            snprintf(Z->name, sizeof Z->name, "Dumping zone %d", num);
            Z->prio = 1;
            for (int i = IT_CHUNK_GRANITE; i <= IT_CHUNK_SLATE; i++) Z->filter[i >> 6] |= 1ull << (i & 63);
            Z->filter[IT_CORPSE >> 6] |= 1ull << (IT_CORPSE & 63);
            Z->filter[1] |= 1ull << 63;
        } else {
            snprintf(Z->name, sizeof Z->name, "Growing zone %d", num);
            Z->plant = PL_POTATO;
            Z->allowSow = 1;
        }
        storeDirty = 1;
        return z;
    }
    return -1;
}

void zone_delete(int z) {
    int N = G->W * G->H;
    for (int t = 0; t < N; t++)
        if (G->zone[t] == z + 1) G->zone[t] = 0;
    G->zones[z].used = 0;
    storeDirty = 1;
    roomsDirty = 1;
}

static int filter_has(const uint64_t *f, int bit) { return (f[bit >> 6] >> (bit & 63)) & 1; }

int zone_accepts(int z, const Item *it) {
    const Zone *Z = &G->zones[z];
    if (!Z->used || Z->type == ZN_GROW) return 0;
    int bit = it->def;
    if (it->def == IT_CORPSE && it->corpse >= 0 && G->pawns[it->corpse].kind != KND_HUMAN) bit = 127;
    return filter_has(Z->filter, bit);
}

int stock_priority_at(int t, const Item *it) {
    int b = G->bldAt[t] - 1;
    if (b >= 0 && G->blds[b].state == BS_DONE && (BLDS[G->blds[b].def].flags & BF_STORAGE)) {
        if (it->def == IT_CORPSE || ITEMS[it->def].cat == IC_CHUNK) return 0;
        return 3;
    }
    int z = G->zone[t];
    if (z <= 0) return 0;
    if (!zone_accepts(z - 1, it)) return 0;
    return G->zones[z - 1].prio + 1;
}

int stock_best_cell(const Item *it, int from, int minPrio, int *prio) {
    if (storeDirty) rebuild_store();
    int best = -1, bp = minPrio;
    float bd = 1e18f;
    for (int k = 0; k < nStore; k++) {
        int t = storeCells[k];
        if (G->fog[t]) continue;
        int p = stock_priority_at(t, it);
        if (p <= minPrio || p < bp) continue;
        if (G->resv[t]) continue;
        int ex = G->itemAt[t] - 1;
        if (ex >= 0) {
            const Item *e = &G->items[ex];
            if (e == it) continue;
            if (!(e->def == it->def && ITEMS[it->def].stack > 1 && e->stuff == it->stuff && e->quality == it->quality && e->count < ITEMS[it->def].stack)) continue;
        }
        if (!map_standable(t) && !(G->bldAt[t] && (BLDS[G->blds[G->bldAt[t] - 1].def].flags & BF_STORAGE))) continue;
        float d = (float)dist2_t(from, t);
        if (p > bp || d < bd) {
            if (!map_reachable(from, t)) continue;
            bp = p;
            bd = d;
            best = t;
        }
    }
    if (prio) *prio = bp;
    return best;
}

int count_item(int def) {
    int n = 0;
    for (int i = 0; i < MAXITEM; i++) {
        Item *it = &G->items[i];
        if (it->used && it->def == def && it->tile >= 0 && !G->fog[it->tile]) n += it->count;
    }
    return n;
}
int count_food(void) {
    float n = 0;
    for (int i = 0; i < MAXITEM; i++) {
        Item *it = &G->items[i];
        if (it->used && it->tile >= 0 && (ITEMS[it->def].flags & IF_HUMANEDIBLE) && !it->forbidden) n += ITEMS[it->def].nutrition * it->count;
    }
    return (int)n;
}

float colony_wealth(void) {
    float w = 0;
    for (int i = 0; i < MAXITEM; i++) {
        Item *it = &G->items[i];
        if (!it->used) continue;
        if (it->tile >= 0 && !G->fog[it->tile]) w += item_value(it);
        else if (it->holder >= 0 && G->pawns[it->holder].faction == FAC_PLAYER) w += item_value(it);
    }
    G->wealthItems = (int)w;
    float bw = 0;
    for (int b = 0; b < MAXBLD; b++) {
        Bld *B = &G->blds[b];
        if (!B->used || B->state != BS_DONE || B->faction != FAC_PLAYER) continue;
        const BldDef *d = &BLDS[B->def];
        float v = 0;
        if (d->flags & BF_STUFF) v += d->stuffCost * STUFF[B->stuff].value;
        for (int k = 0; k < 3; k++)
            if (d->costItem[k] > 0) v += d->costCount[k] * ITEMS[d->costItem[k]].value;
        bw += v + d->work * 0.006f;
    }
    G->wealthBlds = (int)bw;
    return w + bw;
}

int bill_create(int bench, int recipe) {
    Bld *B = &G->blds[bench];
    if (B->nbills >= MAXBENCHBILL) return -1;
    for (int i = 0; i < MAXBILL; i++) {
        Bill *b = &G->bills[i];
        if (b->used) continue;
        memset(b, 0, sizeof *b);
        b->used = 1;
        b->recipe = (uint8_t)recipe;
        b->bench = (int16_t)bench;
        b->radius = 999;
        int out = RECIPES[recipe].outItem;
        if (recipe == RC_BUTCHER || recipe == RC_BLOCKS) b->mode = BILL_FOREVER;
        else if (ITEMS[out].cat == IC_MEAL || ITEMS[out].cat == IC_FEED || recipe == RC_COMPONENT || recipe == RC_MEDICINE) {
            b->mode = BILL_UNTIL;
            b->target = recipe == RC_TRAILMIX || recipe == RC_KIBBLE ? 75 : 10;
        } else {
            b->mode = BILL_COUNT;
            b->count = 1;
        }
        B->bills[B->nbills++] = (int16_t)i;
        return i;
    }
    return -1;
}

void bill_delete(int bill) {
    Bill *b = &G->bills[bill];
    if (!b->used) return;
    Bld *B = &G->blds[b->bench];
    for (int k = 0; k < B->nbills; k++)
        if (B->bills[k] == bill) {
            for (int j = k; j < B->nbills - 1; j++) B->bills[j] = B->bills[j + 1];
            B->nbills--;
            break;
        }
    b->used = 0;
    for (int pi = 0; pi < MAXPAWN; pi++) {
        Pawn *p = &G->pawns[pi];
        if (p->used && p->job.type == JB_BILL && p->job.bill == bill) ai_interrupt(p);
    }
}

int research_done(int r) { return r < 0 || G->researched[r]; }
int research_available(int r) {
    if (G->researched[r]) return 0;
    for (int k = 0; k < 2; k++)
        if (RESEARCH[r].pre[k] >= 0 && !G->researched[RESEARCH[r].pre[k]]) return 0;
    return 1;
}
int recipe_available(int r) { return research_done(RECIPES[r].research); }
int bench_accepts_recipe(int bench, int r) { return (RECIPES[r].benches >> G->blds[bench].def) & 1ULL; }
int bld_available(int def) { return research_done(BLDS[def].research); }
int floor_available(int f) { return research_done(FLOOR_RESEARCH[f]); }
