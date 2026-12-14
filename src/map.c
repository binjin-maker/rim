#include "game.h"

uint8_t PATHCOST[MAXT];
int REACH[MAXT];
float GLOW[MAXT];
float SKYGLOW;
int pathDirty = 1, roomsDirty = 1, powerDirty = 1, lightDirty = 1, texDirty = 1, nRooms;
Room ROOMS[MAXROOM];
PowerNet NETS[MAXNET];
int nNets;
static int16_t NETOF[MAXT];
static int fireList[4096], nFire;
static int queue[MAXT];

static const int DX8[8] = {0, 1, 0, -1, 1, 1, -1, -1};
static const int DY8[8] = {-1, 0, 1, 0, -1, 1, 1, -1};

void map_dirty_path(void) { pathDirty = 1; }
void map_dirty_rooms(void) { roomsDirty = 1; }
void map_dirty_power(void) { powerDirty = 1; }
void map_dirty_light(void) { lightDirty = 1; }
void map_dirty_tex(void) { texDirty = 1; }

int bld_at(int t) { return G->bldAt[t] - 1; }
int item_at(int t) { return G->itemAt[t] - 1; }

static int bld_done_flag(int t, int flag) {
    int b = G->bldAt[t] - 1;
    if (b < 0) return 0;
    Bld *B = &G->blds[b];
    return B->state == BS_DONE && (BLDS[B->def].flags & flag);
}

int map_is_wall(int t) {
    if (G->rock[t]) return 1;
    int b = G->bldAt[t] - 1;
    if (b < 0) return 0;
    Bld *B = &G->blds[b];
    return B->state == BS_DONE && (BLDS[B->def].flags & BF_WALL);
}
int map_blocks_sight(int t) {
    if (G->rock[t]) return 1;
    int b = G->bldAt[t] - 1;
    if (b < 0) return 0;
    Bld *B = &G->blds[b];
    if (B->state != BS_DONE) return 0;
    if (BLDS[B->def].flags & BF_DOOR) return B->open < 0.5f;
    return (BLDS[B->def].flags & BF_BLOCKSIGHT) != 0;
}
int map_passable(int t) {
    if (G->rock[t]) return 0;
    if (G->terrain[t] == TR_DEEP && G->floor[t] != FL_BRIDGE) return 0;
    int b = G->bldAt[t] - 1;
    if (b >= 0) {
        Bld *B = &G->blds[b];
        if (B->state == BS_DONE && (BLDS[B->def].flags & BF_IMPASS)) return 0;
        if (B->state == BS_FRAME && (BLDS[B->def].flags & BF_WALL)) return 0;
    }
    return 1;
}
int map_standable(int t) {
    if (!map_passable(t)) return 0;
    int b = G->bldAt[t] - 1;
    if (b >= 0 && G->blds[b].state == BS_DONE && (BLDS[G->blds[b].def].flags & BF_DOOR)) return 0;
    return 1;
}
int map_walkcost(int t) { return PATHCOST[t]; }
int map_roofed(int t) { return G->roof[t] != ROOF_NONE; }
int map_room(int t) { return G->roomOf[t]; }
int map_outdoors(int t) {
    int r = G->roomOf[t];
    if (r < 0 || r >= nRooms) return !map_roofed(t);
    return ROOMS[r].outdoors;
}
float map_temp(int t) {
    int r = G->roomOf[t];
    if (r < 0 || r >= nRooms || ROOMS[r].outdoors) return G->outdoorTemp;
    return ROOMS[r].temp;
}
float map_sky_glow(void) { return SKYGLOW; }
float map_glow(int t) {
    float g = GLOW[t];
    if (!map_roofed(t) && SKYGLOW > g) g = SKYGLOW;
    return g;
}
float map_fertility(int t) {
    int b = G->bldAt[t] - 1;
    if (b >= 0 && G->blds[b].def == BD_HYDROPONICS && G->blds[b].state == BS_DONE) return 2.8f;
    if (G->floor[t] != FL_NONE) return 0;
    return TERRAIN_FERT[G->terrain[t]];
}
int map_reach(int t) { return REACH[t]; }
int map_reachable(int from, int to) {
    if (from < 0 || to < 0) return 0;
    if (REACH[from] && REACH[from] == REACH[to]) return 1;
    if (!map_passable(to)) {
        int x = TX(to), y = TY(to);
        for (int k = 0; k < 8; k++) {
            int nx = x + DX8[k], ny = y + DY8[k];
            if (!INB(nx, ny)) continue;
            int n = IDX(nx, ny);
            if (REACH[n] && REACH[n] == REACH[from]) return 1;
        }
    }
    return 0;
}
int map_adjacent_standable(int from, int target, int *out) {
    int x = TX(target), y = TY(target), best = -1;
    float bd = 1e9f;
    for (int k = 0; k < 8; k++) {
        int nx = x + DX8[k], ny = y + DY8[k];
        if (!INB(nx, ny)) continue;
        int n = IDX(nx, ny);
        if (!map_standable(n)) continue;
        if (from >= 0 && REACH[n] != REACH[from]) continue;
        float d = from >= 0 ? dist_t(from, n) + (k >= 4 ? 0.3f : 0) : (float)k;
        if (d < bd) { bd = d; best = n; }
    }
    if (out) *out = best;
    return best >= 0;
}

int map_nearest_free(int t, int def, int maxR) {
    if (t < 0) return -1;
    int cx = TX(t), cy = TY(t);
    for (int r = 0; r <= maxR; r++) {
        for (int dy = -r; dy <= r; dy++)
            for (int dx = -r; dx <= r; dx++) {
                if (abs(dx) != r && abs(dy) != r) continue;
                int x = cx + dx, y = cy + dy;
                if (!INB(x, y)) continue;
                int n = IDX(x, y);
                if (!map_standable(n) || G->fog[n]) continue;
                int b = G->bldAt[n] - 1;
                if (b >= 0 && G->blds[b].state != BS_BLUEPRINT && !(BLDS[G->blds[b].def].flags & BF_STORAGE)) continue;
                int i = G->itemAt[n] - 1;
                if (i < 0) return n;
                if (def > 0 && G->items[i].def == def && G->items[i].count < ITEMS[def].stack && ITEMS[def].stack > 1) return n;
            }
    }
    return -1;
}

static void recompute_path(void) {
    int N = G->W * G->H;
    for (int t = 0; t < N; t++) {
        if (!map_passable(t)) { PATHCOST[t] = 255; continue; }
        int c = G->floor[t] && G->floor[t] != FL_BRIDGE ? 0 : TERRAIN_COST[G->terrain[t]];
        if (G->floor[t] == FL_BRIDGE) c = 1;
        if (c > 200) c = 200;
        c += G->snow[t] / 20;
        if (G->plant[t] && G->growth[t] > 0.3f) c += (int)PLANTS[G->plant[t]].pathCost;
        int b = G->bldAt[t] - 1;
        if (b >= 0 && G->blds[b].state == BS_DONE) c += (int)BLDS[G->blds[b].def].pathCost;
        PATHCOST[t] = (uint8_t)clampi(c, 0, 250);
    }
    memset(REACH, 0, sizeof(int) * N);
    int id = 0;
    for (int s = 0; s < N; s++) {
        if (REACH[s] || PATHCOST[s] == 255) continue;
        id++;
        int qh = 0, qt = 0;
        queue[qt++] = s;
        REACH[s] = id;
        while (qh < qt) {
            int t = queue[qh++];
            int x = TX(t), y = TY(t);
            for (int k = 0; k < 4; k++) {
                int nx = x + DX8[k], ny = y + DY8[k];
                if (!INB(nx, ny)) continue;
                int n = IDX(nx, ny);
                if (REACH[n] || PATHCOST[n] == 255) continue;
                REACH[n] = id;
                queue[qt++] = n;
            }
        }
    }
    pathDirty = 0;
}

static float bld_value_est(const Bld *b) {
    const BldDef *d = &BLDS[b->def];
    float v = 0;
    if (d->flags & BF_STUFF) v += d->stuffCost * STUFF[b->stuff].value;
    for (int k = 0; k < 3; k++)
        if (d->costItem[k] > 0) v += d->costCount[k] * ITEMS[d->costItem[k]].value;
    v += d->work * 0.004f;
    return v;
}

const char *room_role_name(int role) {
    static const char *n[] = {"Room", "Bedroom", "Barracks", "Prison cell", "Hospital", "Kitchen", "Dining room", "Rec room", "Workshop", "Storeroom", "Outdoors", "Laboratory"};
    return n[clampi(role, 0, 11)];
}
const char *room_imp_name(float imp) {
    if (imp < 0) return "awful";
    if (imp < 20) return "dull";
    if (imp < 30) return "mediocre";
    if (imp < 40) return "decent";
    if (imp < 50) return "slightly impressive";
    if (imp < 65) return "somewhat impressive";
    if (imp < 85) return "very impressive";
    if (imp < 120) return "extremely impressive";
    if (imp < 170) return "unbelievably impressive";
    return "wondrously impressive";
}

static int is_room_sep(int t) {
    if (G->rock[t]) return 1;
    int b = G->bldAt[t] - 1;
    if (b < 0) return 0;
    Bld *B = &G->blds[b];
    if (B->state != BS_DONE) return 0;
    return (BLDS[B->def].flags & (BF_WALL | BF_DOOR)) != 0;
}

void map_update_rooms(void) {
    int N = G->W * G->H;
    static float oldTemp[MAXROOM];
    static int oldCx[MAXROOM], oldCy[MAXROOM];
    int oldN = nRooms;
    for (int r = 0; r < oldN && r < MAXROOM; r++) { oldTemp[r] = ROOMS[r].temp; oldCx[r] = ROOMS[r].cx; oldCy[r] = ROOMS[r].cy; }
    static int16_t oldOf[MAXT];
    memcpy(oldOf, G->roomOf, sizeof(int16_t) * N);
    for (int t = 0; t < N; t++) G->roomOf[t] = -1;
    nRooms = 0;
    for (int s = 0; s < N; s++) {
        if (G->roomOf[s] >= 0 || is_room_sep(s)) continue;
        if (nRooms >= MAXROOM - 1) break;
        int id = nRooms++;
        Room *R = &ROOMS[id];
        memset(R, 0, sizeof *R);
        int qh = 0, qt = 0, edge = 0, unroof = 0, playerWall = 0;
        long sx = 0, sy = 0;
        queue[qt++] = s;
        G->roomOf[s] = (int16_t)id;
        float tempSum = 0;
        int tempN = 0;
        while (qh < qt) {
            int t = queue[qh++];
            int x = TX(t), y = TY(t);
            sx += x;
            sy += y;
            if (x == 0 || y == 0 || x == G->W - 1 || y == G->H - 1) edge = 1;
            if (!G->roof[t]) unroof++;
            int o = oldOf[t];
            if (o >= 0 && o < oldN) { tempSum += oldTemp[o]; tempN++; }
            for (int k = 0; k < 4; k++) {
                int nx = x + DX8[k], ny = y + DY8[k];
                if (!INB(nx, ny)) continue;
                int n = IDX(nx, ny);
                if (is_room_sep(n)) {
                    if (!playerWall && G->bldAt[n] && G->blds[G->bldAt[n] - 1].faction == FAC_PLAYER) playerWall = 1;
                    continue;
                }
                if (G->roomOf[n] >= 0) continue;
                G->roomOf[n] = (int16_t)id;
                queue[qt++] = n;
            }
        }
        if (!edge && playerWall && qt <= 400) {
            int added = 0;
            for (int k = 0; k < qt; k++) {
                int t = queue[k];
                if (!G->roof[t] && !(G->area[t] & (AREA_ROOF | AREA_NOROOF))) { G->area[t] |= AREA_ROOF; added = 1; }
            }
            if (added) work_invalidate();
        }
        R->cells = qt;
        R->roofed = qt - unroof;
        R->outdoors = edge || qt > 2500 || unroof * 4 > qt;
        R->cx = (int)(sx / qt);
        R->cy = (int)(sy / qt);
        R->temp = tempN ? tempSum / tempN : G->outdoorTemp;
    }
    for (int r = 0; r < nRooms; r++) {
        Room *R = &ROOMS[r];
        if (R->outdoors) { R->role = 10; continue; }
        int beds = 0, dbeds = 0, medBeds = 0, prisBeds = 0, tables = 0, stoves = 0, joy = 0, benches = 0, research = 0, stock = 0;
        float beauty = 0, filth = 0, wealth = 0;
        for (int i = 0; i < MAXBLD; i++) {
            Bld *b = &G->blds[i];
            if (!b->used || b->state != BS_DONE) continue;
            int t = IDX(b->x, b->y);
            if (G->roomOf[t] != r) continue;
            int f = BLDS[b->def].flags;
            if (f & BF_BED) {
                if (b->forPrisoners) prisBeds++;
                else if (b->medical) medBeds++;
                else if (b->def == BD_DBED) dbeds++;
                else beds++;
            }
            if (f & BF_TABLE) tables++;
            if (b->def == BD_STOVE_FUEL || b->def == BD_STOVE_ELEC || b->def == BD_BUTCHER) stoves++;
            if (BLDS[b->def].joy) joy++;
            if ((f & BF_BENCH) && b->def != BD_CAMPFIRE) benches++;
            if (b->def == BD_RESEARCH || b->def == BD_RESEARCH_HI) research++;
            float bb = BLDS[b->def].beauty;
            if (f & BF_STUFF) bb *= STUFF[b->stuff].beauty;
            if (b->def == BD_SCULPT_S || b->def == BD_SCULPT_L) {
                static const float qb[QL_COUNT] = {-0.5f, 0.5f, 1, 1.5f, 2.2f, 3.5f, 5.0f};
                bb *= qb[b->quality] * STUFF[b->stuff].beauty;
            }
            beauty += bb;
            wealth += bld_value_est(b);
        }
        for (int t = 0; t < N; t++) {
            if (G->roomOf[t] != r) continue;
            if (G->floor[t]) {
                float fb = FLOOR_BEAUTY[G->floor[t]];
                if (G->floor[t] == FL_TILE || G->floor[t] == FL_FLAG) fb *= STUFF[G->floorStuff[t]].beauty;
                beauty += fb;
                wealth += FLOOR_COST[G->floor[t]] * 1.5f;
            }
            if (G->filthAmt[t]) filth += G->filthAmt[t] / 50.0f + 0.5f;
            int z = G->zone[t];
            if (z > 0 && G->zones[z - 1].type == ZN_STOCK) stock++;
            int it = G->itemAt[t] - 1;
            if (it >= 0 && G->items[it].def == IT_CORPSE) beauty -= 15;
        }
        beauty -= filth * 2;
        float cells = (float)R->cells;
        R->beauty = beauty / cells;
        R->clean = -filth / cells;
        R->wealth = wealth;
        float ws = clampf(wealth / 1500.0f, 0, 5), bs = clampf(R->beauty / 2.0f, -2, 5), ss = clampf(cells / 30.0f, 0, 3), cs = clampf(1 + R->clean * 2, -2, 1);
        float mn = fminf(fminf(ws, bs), fminf(ss, cs));
        R->imp = (ws + bs + ss + cs) * 25 * 0.7f + 0.3f * mn * 100;
        if (prisBeds) R->role = 3;
        else if (medBeds) R->role = 4;
        else if (beds + dbeds == 1) R->role = 1;
        else if (beds + dbeds > 1) R->role = 2;
        else if (stoves) R->role = 5;
        else if (tables) R->role = 6;
        else if (joy) R->role = 7;
        else if (research) R->role = 11;
        else if (benches) R->role = 8;
        else if (stock * 2 > R->cells) R->role = 9;
        else R->role = 0;
    }
    for (int r = nRooms; r < MAXROOM && r < oldN; r++) memset(&ROOMS[r], 0, sizeof(Room));
    roomsDirty = 0;
    lightDirty = 1;
}

void map_update_power(void) {
    int N = G->W * G->H;
    for (int t = 0; t < N; t++) NETOF[t] = -1;
    static uint8_t cell[MAXT];
    memset(cell, 0, N);
    for (int t = 0; t < N; t++) if (G->conduit[t]) cell[t] = 1;
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE) continue;
        int f = BLDS[b->def].flags;
        if (!(f & (BF_POWERGEN | BF_POWERUSE | BF_BATTERY | BF_TRANSMIT))) continue;
        if (b->def == BD_SWITCH && !b->powerOn) continue;
        for (int y = b->y; y < b->y + b->h; y++)
            for (int x = b->x; x < b->x + b->w; x++) cell[IDX(x, y)] = 1;
    }
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (b->used && b->def == BD_SWITCH && b->state == BS_DONE && !b->powerOn) cell[IDX(b->x, b->y)] = 0;
    }
    nNets = 0;
    for (int s = 0; s < N; s++) {
        if (!cell[s] || NETOF[s] >= 0 || nNets >= MAXNET) continue;
        int id = nNets++;
        memset(&NETS[id], 0, sizeof(PowerNet));
        int qh = 0, qt = 0;
        queue[qt++] = s;
        NETOF[s] = (int16_t)id;
        while (qh < qt) {
            int t = queue[qh++];
            int x = TX(t), y = TY(t);
            for (int k = 0; k < 4; k++) {
                int nx = x + DX8[k], ny = y + DY8[k];
                if (!INB(nx, ny)) continue;
                int n = IDX(nx, ny);
                if (!cell[n] || NETOF[n] >= 0) continue;
                NETOF[n] = (int16_t)id;
                queue[qt++] = n;
            }
        }
    }
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used) continue;
        b->net = -1;
        if (b->state != BS_DONE) continue;
        int f = BLDS[b->def].flags;
        if (!(f & (BF_POWERGEN | BF_POWERUSE | BF_BATTERY))) continue;
        for (int y = b->y; y < b->y + b->h && b->net < 0; y++)
            for (int x = b->x; x < b->x + b->w; x++) {
                int t = IDX(x, y);
                if (NETOF[t] >= 0) { b->net = NETOF[t]; break; }
            }
    }
    powerDirty = 0;
}

static void power_tick(void) {
    for (int n = 0; n < nNets; n++) { NETS[n].prod = NETS[n].use = NETS[n].stored = NETS[n].cap = 0; NETS[n].nbat = 0; }
    int flare = G->cond[CD_SOLARFLARE] > 0;
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE || b->net < 0) continue;
        PowerNet *N = &NETS[b->net];
        const BldDef *d = &BLDS[b->def];
        if (d->flags & BF_POWERGEN) {
            float p = 0;
            if (b->def == BD_SOLAR) p = d->power * sun_level(G->tick) * (G->weather == WX_RAIN || G->weather == WX_THUNDER || G->weather == WX_SNOW ? 0.6f : 1.0f);
            else if (b->def == BD_TURBINE) p = d->power * G->wind;
            else if (b->def == BD_GEN_WOOD) p = (b->fuel > 0 && b->powerOn) ? d->power : 0;
            if (flare) p = 0;
            N->prod += p;
        }
        if (d->flags & BF_POWERUSE) {
            if (b->powerOn) N->use += -d->power;
        }
        if (d->flags & BF_BATTERY) {
            N->stored += b->stored;
            N->cap += 600;
            N->nbat++;
        }
    }
    for (int n = 0; n < nNets; n++) {
        PowerNet *N = &NETS[n];
        float dt = 60.0f / TICKS_DAY;
        float bal = (N->prod - N->use) * dt;
        if (flare) { N->ok = 0; continue; }
        if (bal >= 0) {
            N->ok = 1;
            float room = N->cap - N->stored;
            float add = fminf(bal, room);
            N->stored += add;
            if (N->nbat) {
                for (int i = 0; i < MAXBLD; i++) {
                    Bld *b = &G->blds[i];
                    if (b->used && b->net == n && (BLDS[b->def].flags & BF_BATTERY) && b->state == BS_DONE) b->stored = fminf(600, b->stored + add / N->nbat);
                }
            }
        } else {
            float need = -bal;
            if (N->stored >= need && N->nbat) {
                N->ok = 1;
                N->stored -= need;
                float left = need;
                for (int i = 0; i < MAXBLD && left > 0; i++) {
                    Bld *b = &G->blds[i];
                    if (b->used && b->net == n && (BLDS[b->def].flags & BF_BATTERY) && b->state == BS_DONE) {
                        float take = fminf(b->stored, left);
                        b->stored -= take;
                        left -= take;
                    }
                }
            } else N->ok = 0;
        }
    }
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used) continue;
        if (BLDS[b->def].flags & BF_POWERUSE) {
            int was = b->powered;
            b->powered = b->state == BS_DONE && b->powerOn && b->net >= 0 && b->net < nNets && NETS[b->net].ok;
            if (was != b->powered && (BLDS[b->def].flags & BF_LIGHT)) lightDirty = 1;
        }
    }
}

int bld_is_powered(const Bld *b) {
    if (!(BLDS[b->def].flags & BF_POWERUSE)) return 1;
    return b->powered;
}

static int light_active(const Bld *b) {
    if (b->state != BS_DONE) return 0;
    const BldDef *d = &BLDS[b->def];
    if (!(d->flags & BF_LIGHT)) return 0;
    if (d->flags & BF_POWERUSE) return b->powered;
    if (d->flags & BF_FUEL) return b->fuel > 0;
    return 1;
}

static void glow_from(int t0, float radius, float strength) {
    static int stamp[MAXT], cur = 0;
    cur++;
    int qh = 0, qt = 0;
    queue[qt++] = t0;
    stamp[t0] = cur;
    int r2 = (int)(radius * radius);
    while (qh < qt) {
        int t = queue[qh++];
        float d = dist_t(t, t0);
        float g = clampf((1.15f - d / radius) * strength, 0, 1);
        if (g > GLOW[t]) GLOW[t] = g;
        if (t != t0 && map_blocks_sight(t)) continue;
        int x = TX(t), y = TY(t);
        for (int k = 0; k < 8; k++) {
            int nx = x + DX8[k], ny = y + DY8[k];
            if (!INB(nx, ny)) continue;
            int n = IDX(nx, ny);
            if (stamp[n] == cur) continue;
            if (dist2_t(n, t0) > r2) continue;
            stamp[n] = cur;
            queue[qt++] = n;
        }
    }
}

void map_update_light(void) {
    int N = G->W * G->H;
    memset(GLOW, 0, sizeof(float) * N);
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || !light_active(b)) continue;
        glow_from(IDX(b->x, b->y), BLDS[b->def].light, b->def == BD_SUNLAMP ? 1.0f : 0.95f);
    }
    for (int k = 0; k < nFire; k++) glow_from(fireList[k], 5, 0.8f);
    lightDirty = 0;
}

void map_unfog(int t) {
    if (!G->fog[t]) return;
    G->fog[t] = 0;
    texDirty = 1;
}

void map_reveal_from(int t0) {
    int qh = 0, qt = 0;
    if (G->rock[t0]) { map_unfog(t0); return; }
    queue[qt++] = t0;
    G->fog[t0] = 0;
    static int stamp[MAXT], cur = 0;
    cur++;
    stamp[t0] = cur;
    while (qh < qt) {
        int t = queue[qh++];
        int x = TX(t), y = TY(t);
        for (int k = 0; k < 8; k++) {
            int nx = x + DX8[k], ny = y + DY8[k];
            if (!INB(nx, ny)) continue;
            int n = IDX(nx, ny);
            if (stamp[n] == cur) continue;
            stamp[n] = cur;
            if (G->rock[n]) { G->fog[n] = 0; continue; }
            if (!G->fog[n]) continue;
            G->fog[n] = 0;
            queue[qt++] = n;
        }
    }
    texDirty = 1;
}

static void initial_fog(int start) {
    int N = G->W * G->H;
    for (int t = 0; t < N; t++) G->fog[t] = 1;
    int qh = 0, qt = 0;
    queue[qt++] = start;
    G->fog[start] = 0;
    while (qh < qt) {
        int t = queue[qh++];
        int x = TX(t), y = TY(t);
        for (int k = 0; k < 8; k++) {
            int nx = x + DX8[k], ny = y + DY8[k];
            if (!INB(nx, ny)) continue;
            int n = IDX(nx, ny);
            if (!G->fog[n]) continue;
            G->fog[n] = 0;
            if (!G->rock[n]) queue[qt++] = n;
        }
    }
}

void map_set_plant(int t, int def, float growth, int flags) {
    G->plant[t] = (uint8_t)def;
    G->growth[t] = growth;
    G->plantFlags[t] = (uint8_t)flags;
    if (PLANTS[def].pathCost > 0) pathDirty = 1;
}
void map_kill_plant(int t) {
    if (!G->plant[t]) return;
    if (PLANTS[G->plant[t]].pathCost > 0) pathDirty = 1;
    G->plant[t] = 0;
    G->growth[t] = 0;
    G->plantFlags[t] = 0;
}

void map_add_filth(int t, int type, int amt) {
    if (t < 0 || G->rock[t] || G->terrain[t] == TR_DEEP || G->terrain[t] == TR_SHALLOW) return;
    if (G->filthAmt[t] && G->filth[t] != type && G->filthAmt[t] > amt) return;
    G->filth[t] = (uint8_t)type;
    G->filthAmt[t] = (uint8_t)clampi(G->filthAmt[t] + amt, 0, 255);
}

float map_beauty_at(int t) {
    int x0 = TX(t), y0 = TY(t), r = G->roomOf[t];
    float sum = 0;
    int n = 0;
    for (int dy = -4; dy <= 4; dy++)
        for (int dx = -4; dx <= 4; dx++) {
            int x = x0 + dx, y = y0 + dy;
            if (!INB(x, y) || dx * dx + dy * dy > 20) continue;
            int u = IDX(x, y);
            if (G->roomOf[u] != r && G->roomOf[u] >= 0) continue;
            n++;
            if (G->rock[u]) continue;
            float b = 0;
            if (G->floor[u]) b += FLOOR_BEAUTY[G->floor[u]];
            if (G->filthAmt[u]) b -= 3 + G->filthAmt[u] / 40.0f;
            if (G->plant[u]) b += PLANTS[G->plant[u]].beauty * clampf(G->growth[u], 0, 1);
            int bi = G->bldAt[u] - 1;
            if (bi >= 0 && G->blds[bi].state == BS_DONE) {
                const Bld *B = &G->blds[bi];
                float bb = BLDS[B->def].beauty;
                if (BLDS[B->def].flags & BF_STUFF) bb *= STUFF[B->stuff].beauty;
                if (B->def == BD_SCULPT_S || B->def == BD_SCULPT_L) bb *= (0.5f + B->quality * 0.6f) * STUFF[B->stuff].beauty;
                b += bb / (B->w * B->h);
            }
            int ii = G->itemAt[u] - 1;
            if (ii >= 0) {
                const Item *I = &G->items[ii];
                if (I->def == IT_CORPSE) b -= 30;
                else if (ITEMS[I->def].cat == IC_CHUNK) b -= 6;
                else if (ITEMS[I->def].cat == IC_ART) b += 8 + I->quality * 6;
                else b -= 0.5f;
            }
            sum += b;
        }
    return n ? sum / n : 0;
}

int map_fire_count(void) { return nFire; }
int map_fire_tile(int k) { return fireList[k]; }

void map_set_fire(int t, int amt) {
    if (t < 0 || G->rock[t] || G->terrain[t] == TR_DEEP || G->terrain[t] == TR_SHALLOW || G->terrain[t] == TR_MARSH) return;
    if (!G->fire[t]) {
        if (nFire >= 4096) return;
        fireList[nFire++] = t;
        lightDirty = 1;
    }
    G->fire[t] = (uint8_t)clampi(G->fire[t] + amt, 0, 255);
}

static float tile_fuel(int t) {
    float f = 0;
    if (G->plant[t]) f += PLANTS[G->plant[t]].flam * clampf(G->growth[t], 0.2f, 1);
    int b = G->bldAt[t] - 1;
    if (b >= 0 && G->blds[b].state != BS_BLUEPRINT) {
        Bld *B = &G->blds[b];
        if ((BLDS[B->def].flags & BF_FLAMMABLE) || ((BLDS[B->def].flags & BF_STUFF) && STUFF[B->stuff].flam > 0)) f += 1.0f;
    }
    int i = G->itemAt[t] - 1;
    if (i >= 0 && (ITEMS[G->items[i].def].flags & IF_FLAMMABLE)) f += 0.8f;
    if (G->floor[t] == FL_WOOD || G->floor[t] >= FL_CARPET_RED && G->floor[t] <= FL_CARPET_GREEN || G->floor[t] == FL_STRAW) f += 0.4f;
    return f;
}

void fire_tick(void) {
    int rainy = G->weather == WX_RAIN || G->weather == WX_THUNDER || G->weather == WX_SNOW || G->weather == WX_BLIZZARD;
    for (int k = 0; k < nFire; k++) {
        int t = fireList[k];
        float fuel = tile_fuel(t);
        int f = G->fire[t];
        if (fuel <= 0.01f) f -= 18;
        else f += (int)(fuel * 6) - 2;
        if (rainy && !map_roofed(t)) f -= 30;
        if (G->plant[t]) {
            G->growth[t] -= 0.06f;
            if (G->growth[t] <= 0.02f) { map_kill_plant(t); map_add_filth(t, 4, 40); }
        }
        int b = G->bldAt[t] - 1;
        if (b >= 0 && G->blds[b].state != BS_BLUEPRINT && fuel > 0) bld_damage(b, 4, -1);
        int i = G->itemAt[t] - 1;
        if (i >= 0 && (ITEMS[G->items[i].def].flags & IF_FLAMMABLE)) {
            Item *I = &G->items[i];
            if (ITEMS[I->def].stack > 1) {
                I->count -= 1 + I->count / 10;
                if (I->count <= 0) item_destroy(i);
            } else {
                I->hp -= 8;
                if (I->hp <= 0) item_destroy(i);
            }
        }
        if (fuel > 0 && f > 40) {
            int x = TX(t), y = TY(t);
            for (int d = 0; d < 8; d++) {
                int nx = x + DX8[d], ny = y + DY8[d];
                if (!INB(nx, ny)) continue;
                int n = IDX(nx, ny);
                if (G->fire[n]) continue;
                float nf = tile_fuel(n);
                if (nf <= 0) continue;
                float c = 0.035f * nf * (rainy ? 0.2f : 1.0f) * (G->weather == WX_FIRESTORM ? 2 : 1);
                if (G->plant[n] && PLANTS[G->plant[n]].kind == PK_GRASS && G->snow[n] > 60) c *= 0.1f;
                if (chance(c)) map_set_fire(n, 30);
            }
        }
        if (f <= 0) {
            G->fire[t] = 0;
            fireList[k] = fireList[--nFire];
            k--;
            lightDirty = 1;
            continue;
        }
        G->fire[t] = (uint8_t)clampi(f, 1, 255);
    }
}

static int temp_tick_counter;
static void temps_tick(void) {
    for (int r = 0; r < nRooms; r++) {
        Room *R = &ROOMS[r];
        if (R->outdoors) { R->temp = G->outdoorTemp; continue; }
        float unroofFrac = (R->cells - R->roofed) / (float)R->cells;
        R->temp += (G->outdoorTemp - R->temp) * (0.010f + 0.3f * unroofFrac);
    }
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE) continue;
        const BldDef *d = &BLDS[b->def];
        int t = IDX(b->x, b->y);
        if (b->def == BD_COOLER || b->def == BD_VENT) {
            int dx = 0, dy = 1;
            if (b->rot == 1) { dx = -1; dy = 0; }
            if (b->rot == 2) { dx = 0; dy = -1; }
            if (b->rot == 3) { dx = 1; dy = 0; }
            int fx = b->x + dx, fy = b->y + dy, bx = b->x - dx, by = b->y - dy;
            if (!INB(fx, fy) || !INB(bx, by)) continue;
            int rf = G->roomOf[IDX(fx, fy)], rb = G->roomOf[IDX(bx, by)];
            if (rf < 0 || rb < 0 || rf == rb) continue;
            Room *F = &ROOMS[rf], *B = &ROOMS[rb];
            if (b->def == BD_VENT) {
                float avg = (F->temp * F->cells + B->temp * B->cells) / (F->cells + B->cells);
                if (!F->outdoors) F->temp += (avg - F->temp) * 0.08f;
                if (!B->outdoors) B->temp += (avg - B->temp) * 0.08f;
                continue;
            }
            if (!b->powered) continue;
            float fT = F->outdoors ? G->outdoorTemp : F->temp;
            if (fT > b->target) {
                float amt = 24.0f;
                if (!F->outdoors) F->temp -= amt / F->cells;
                if (!B->outdoors) B->temp += amt * 1.25f / B->cells;
            }
            continue;
        }
        if (!(d->flags & BF_HEAT) || d->heat == 0) continue;
        int r = G->roomOf[t];
        if (r < 0) {
            int it = bld_interact_tile(b);
            if (it >= 0) r = G->roomOf[it];
        }
        if (r < 0 || ROOMS[r].outdoors) continue;
        Room *R = &ROOMS[r];
        float h = d->heat;
        if (b->def == BD_HEATER) {
            if (!b->powered || R->temp >= b->target) continue;
        } else if (d->flags & BF_FUEL) {
            if (b->fuel <= 0) continue;
            if (b->def == BD_STOVE_FUEL || b->def == BD_SMITHY) { if (b->anim <= 0) continue; }
            if (h > 0 && R->temp > 28) continue;
            if (h < 0 && R->temp < 15) continue;
        } else if (d->flags & BF_POWERGEN) {
            if (b->fuel <= 0) continue;
        }
        R->temp += h / R->cells;
    }
    for (int k = 0; k < nFire; k++) {
        int r = G->roomOf[fireList[k]];
        if (r >= 0 && !ROOMS[r].outdoors) ROOMS[r].temp += G->fire[fireList[k]] / 40.0f / ROOMS[r].cells * 5;
    }
    for (int r = 0; r < nRooms; r++) ROOMS[r].temp = clampf(ROOMS[r].temp, -100, 300);
}

static void door_equalize(void) {
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE || !(BLDS[b->def].flags & BF_DOOR) || b->open < 0.3f) continue;
        int t = IDX(b->x, b->y);
        int ra = -1, rb = -1;
        int x = TX(t), y = TY(t);
        for (int k = 0; k < 4; k++) {
            int nx = x + DX8[k], ny = y + DY8[k];
            if (!INB(nx, ny)) continue;
            int r = G->roomOf[IDX(nx, ny)];
            if (r < 0) continue;
            if (ra < 0) ra = r;
            else if (r != ra) rb = r;
        }
        if (ra < 0 || rb < 0) continue;
        Room *A = &ROOMS[ra], *B = &ROOMS[rb];
        float ta = A->outdoors ? G->outdoorTemp : A->temp, tb = B->outdoors ? G->outdoorTemp : B->temp;
        float avg = (ta + tb) * 0.5f;
        if (!A->outdoors) A->temp += (avg - ta) * 0.25f * fminf(1, 20.0f / A->cells);
        if (!B->outdoors) B->temp += (avg - tb) * 0.25f * fminf(1, 20.0f / B->cells);
    }
}

static void plants_tick(int step) {
    int N = G->W * G->H;
    float sun = sun_level(G->tick);
    int seasonCold = season_temp(G->tick - (G->tick % TICKS_DAY) + TICKS_DAY / 2) < 2;
    for (int t = 0; t < N; t++) {
        int p = G->plant[t];
        if (!p) continue;
        const PlantDef *P = &PLANTS[p];
        float T = map_temp(t);
        if (T < P->minTemp - 3 && P->kind != PK_TREE) {
            G->growth[t] -= 0.004f * step / 250.0f;
            G->plantFlags[t] |= PF_DYING;
            if (G->growth[t] <= 0.02f) { map_kill_plant(t); continue; }
            continue;
        }
        if (T < P->minTemp && P->kind != PK_TREE) continue;
        G->plantFlags[t] &= ~PF_DYING;
        if (G->plantFlags[t] & PF_BLIGHT) {
            G->growth[t] -= 0.004f * step / 250.0f;
            if (G->growth[t] <= 0.02f) { map_kill_plant(t); continue; }
            if (chance(0.002f * step / 250.0f)) {
                int x = TX(t) + rndr(-1, 1), y = TY(t) + rndr(-1, 1);
                if (INB(x, y)) {
                    int n = IDX(x, y);
                    if (G->plant[n] && PLANTS[G->plant[n]].kind == PK_CROP) G->plantFlags[n] |= PF_BLIGHT;
                }
            }
            continue;
        }
        if (G->growth[t] >= 1.0f) continue;
        float light = map_roofed(t) ? GLOW[t] : fmaxf(GLOW[t], sun);
        int hb = G->bldAt[t] - 1;
        if (hb >= 0 && G->blds[hb].def == BD_HYDROPONICS && !G->blds[hb].powered) continue;
        if (light < 0.5f) continue;
        if (G->snow[t] > 150 && P->kind != PK_TREE) continue;
        float tf = T < 0 ? 0 : T < 10 ? T / 10.0f : T < 42 ? 1 : T < 58 ? (58 - T) / 16.0f : 0;
        if (tf <= 0) continue;
        float fert = map_fertility(t);
        float ff = P->kind == PK_CROP ? clampf(fert, 0.3f, 3.0f) : clampf(0.5f + fert * 0.5f, 0.5f, 1.5f);
        if (P->kind == PK_TREE && seasonCold && P->leafless) continue;
        float rate = (float)step / (P->growDays * TICKS_DAY) / 0.55f;
        G->growth[t] = fminf(1.0f, G->growth[t] + rate * tf * ff);
    }
    const BiomeDef *B = &BIOMES[G->biome];
    int tries = N / 900 * step / 250;
    int wsum = 0;
    for (int i = 0; i < 12; i++) wsum += B->plantW[i];
    for (int k = 0; k < tries && wsum > 0; k++) {
        int t = rndi(N);
        if (G->plant[t] || G->rock[t] || G->floor[t] || G->bldAt[t] || G->itemAt[t] || G->zone[t] || G->fog[t]) continue;
        if ((G->area[t] & AREA_HOME) && chance(0.8f)) continue;
        float fert = map_fertility(t);
        if (fert <= 0 && G->terrain[t] != TR_SAND) continue;
        if (!chance(B->plantDensity * 0.6f)) continue;
        int r = rndi(wsum), pick = 0;
        for (int i = 0; i < 12; i++) { r -= B->plantW[i]; if (r < 0) { pick = B->plants[i]; break; } }
        if (!pick || fert < PLANTS[pick].minFert) continue;
        if (PLANTS[pick].kind == PK_TREE) {
            int near = 0, x = TX(t), y = TY(t);
            for (int k2 = 0; k2 < 8; k2++) {
                int nx = x + DX8[k2], ny = y + DY8[k2];
                if (INB(nx, ny) && G->plant[IDX(nx, ny)] && PLANTS[G->plant[IDX(nx, ny)]].kind == PK_TREE) near = 1;
            }
            if (near) continue;
        }
        map_set_plant(t, pick, 0.05f, 0);
    }
}

static void snow_tick(int step) {
    int N = G->W * G->H;
    float T = G->outdoorTemp;
    int snowing = (G->weather == WX_SNOW || G->weather == WX_BLIZZARD) && T < 1;
    float add = snowing ? (G->weather == WX_BLIZZARD ? 7.0f : 3.0f) * step / 250.0f : 0;
    float melt = T > 0 ? (0.5f + T * 0.4f) * step / 250.0f : 0;
    int changed = 0;
    for (int t = 0; t < N; t++) {
        if (G->rock[t] || G->roof[t] || G->terrain[t] == TR_DEEP || G->terrain[t] == TR_SHALLOW) {
            if (G->snow[t]) { G->snow[t] = 0; changed = 1; }
            continue;
        }
        if (G->area[t] & AREA_SNOWCLEAR && G->snow[t] > 0) {}
        int s = G->snow[t];
        if (add > 0) s += (int)(add + rndf());
        if (melt > 0) s -= (int)(melt + rndf());
        s = clampi(s, 0, 255);
        if (s != G->snow[t]) { G->snow[t] = (uint8_t)s; changed = 1; }
    }
    if (changed) { texDirty = 1; pathDirty = 1; }
}

static void weather_tick(int step) {
    G->weatherT += step;
    G->weatherBlend = fminf(1, G->weatherBlend + step / 4000.0f);
    G->wind = clampf(G->wind + rnd_range(-0.02f, 0.02f) * step / 60.0f, 0.05f, 1.0f);
    if (G->weather == WX_BLIZZARD || G->weather == WX_THUNDER) G->wind = fmaxf(G->wind, 0.7f);
    G->tempDrift = clampf(G->tempDrift + rnd_range(-0.05f, 0.05f) * step / 60.0f, -5, 5);
    if (G->weatherT < G->weatherDur) return;
    const BiomeDef *B = &BIOMES[G->biome];
    float T = season_temp(G->tick);
    int nw = WX_CLEAR;
    float r = rndf();
    float rain = B->rain;
    if (r < 0.1f) nw = WX_FOG;
    else if (r < 0.1f + rain) {
        if (T < 0) nw = chance(0.25f) ? WX_BLIZZARD : WX_SNOW;
        else nw = chance(0.3f) ? WX_THUNDER : WX_RAIN;
    } else if (r < 0.13f + rain && (G->biome == BIO_DESERT || G->biome == BIO_ARID)) nw = WX_FIRESTORM;
    if (G->weather != WX_CLEAR && nw != WX_CLEAR && chance(0.5f)) nw = WX_CLEAR;
    G->prevWeather = G->weather;
    G->weather = nw;
    G->weatherBlend = 0;
    G->weatherT = 0;
    G->weatherDur = rnd_range(0.25f, 1.1f) * TICKS_DAY;
    if (nw == WX_CLEAR) G->weatherDur *= 1.6f;
}

static int lastLightUpdate;
void map_tick(void) {
    int64_t tk = G->tick;
    float base = season_temp(tk) + G->tempDrift;
    if (G->cond[CD_HEATWAVE] > 0) base += 18;
    if (G->cond[CD_COLDSNAP] > 0) base -= 20;
    G->outdoorTemp = base;
    SKYGLOW = sun_level(tk);
    if (pathDirty) recompute_path();
    if (roomsDirty) map_update_rooms();
    if (powerDirty) map_update_power();
    if (tk % 15 == 0) fire_tick();
    if (tk % 60 == 0) {
        power_tick();
        temps_tick();
        door_equalize();
        weather_tick(60);
        if (++temp_tick_counter % 4 == 0) lightDirty |= nFire > 0;
    }
    if (tk % 250 == 7) plants_tick(250);
    if (tk % 250 == 113) snow_tick(250);
    if (lightDirty && ((int)(tk - lastLightUpdate) >= 30 || (int)tk < lastLightUpdate)) { map_update_light(); lastLightUpdate = (int)tk; }
    if (tk % 2500 == 0) roomsDirty = 1;
    if (G->weather == WX_THUNDER || G->weather == WX_FIRESTORM) {
        if (tk % 60 == 0 && chance(G->weather == WX_FIRESTORM ? 0.03f : 0.008f)) {
            int t = rndi(G->W * G->H);
            if (!G->roof[t] && !G->rock[t]) {
                if (G->weather == WX_FIRESTORM || chance(0.5f)) map_set_fire(t, 120);
                mote_add(9, TX(t) + 0.5f, TY(t) + 0.5f, "", WHITE);
                sfx_at(SFX_THUNDER, TX(t) + 0.5f, TY(t) + 0.5f, 1.0f);
            }
        }
    }
}

void map_mine_tile(int t, Pawn *byp) {
    if (!G->rock[t]) return;
    int ore = G->ore[t], rk = G->rockType[t];
    float yieldF = byp ? clampf(0.6f + byp->skill[SK_MINING] * 0.02f, 0.6f, 1.0f) : 1.0f;
    if (ore) {
        static const int oreItem[ORE_COUNT] = {0, IT_STEEL, IT_SILVER, IT_GOLD, IT_DURAPLATE, IT_URANIUM, IT_JADE, IT_COMPONENT};
        static const int oreAmt[ORE_COUNT] = {0, 40, 40, 25, 35, 30, 30, 2};
        int amt = (int)(oreAmt[ore] * yieldF + 0.5f);
        if (amt > 0) item_spawn_near(oreItem[ore], amt, t, 0, 0);
    } else if (chance(0.25f + yieldF * 0.1f)) {
        item_spawn_near(chunk_for_rock(rk), 1, t, 0, 0);
    }
    G->rock[t] = 0;
    G->ore[t] = 0;
    G->terrain[t] = TR_ROUGH;
    G->desig[t] = 0;
    pathDirty = roomsDirty = 1;
    texDirty = 1;
    map_reveal_from(t);
    int x = TX(t), y = TY(t);
    for (int k = 0; k < 8; k++) {
        int nx = x + DX8[k], ny = y + DY8[k];
        if (!INB(nx, ny)) continue;
        int n = IDX(nx, ny);
        if (G->fog[n] && !G->rock[n]) map_reveal_from(n);
        else map_unfog(n);
    }
    if (G->roof[t] == ROOF_THIN) map_roof_collapse_check(t);
    for (int k = 0; k < 3; k++) mote_add(2, x + rndf(), y + rndf(), "", (Color){150, 140, 130, 200});
}

int map_roof_supported(int t) {
    int x = TX(t), y = TY(t);
    for (int sy = -6; sy <= 6; sy++)
        for (int sx = -6; sx <= 6; sx++) {
            int ax = x + sx, ay = y + sy;
            if (INB(ax, ay) && map_is_wall(IDX(ax, ay))) return 1;
        }
    return 0;
}

void map_roof_collapse_check(int t0) {
    int x0 = TX(t0), y0 = TY(t0);
    for (int dy = -7; dy <= 7; dy++)
        for (int dx = -7; dx <= 7; dx++) {
            int x = x0 + dx, y = y0 + dy;
            if (!INB(x, y)) continue;
            int t = IDX(x, y);
            if (G->roof[t] != ROOF_BUILT && G->roof[t] != ROOF_THIN) continue;
            if (!map_roof_supported(t)) {
                int thin = G->roof[t] == ROOF_THIN;
                G->roof[t] = ROOF_NONE;
                roomsDirty = 1;
                int pi = pawn_at(t, -1);
                if (pi >= 0) pawn_damage(&G->pawns[pi], thin ? 25 : 12, DM_BLUNT, -1, 0, -1);
                map_add_filth(t, 5, 60);
                mote_add(2, x + 0.5f, y + 0.5f, "", (Color){160, 150, 140, 220});
            }
        }
}

static void place_vein(int ore, int count, int size) {
    int N = G->W * G->H;
    for (int v = 0; v < count; v++) {
        int t = -1;
        for (int k = 0; k < 400; k++) {
            int c = rndi(N);
            if (G->rock[c] && !G->ore[c]) { t = c; break; }
        }
        if (t < 0) return;
        int x = TX(t), y = TY(t);
        int n = rndr(size / 2 + 1, size);
        for (int i = 0; i < n; i++) {
            if (INB(x, y)) {
                int c = IDX(x, y);
                if (G->rock[c]) G->ore[c] = (uint8_t)ore;
            }
            int d = rndi(4);
            x += DX8[d];
            y += DY8[d];
        }
    }
}

void map_generate(int biome, int W, int H, int seed) {
    G->W = W;
    G->H = H;
    G->biome = biome;
    int N = W * H;
    memset(G->terrain, 0, N);
    memset(G->rockType, 0, N);
    memset(G->rock, 0, N);
    memset(G->ore, 0, N);
    memset(G->floor, 0, N);
    memset(G->floorStuff, 0, N);
    memset(G->roof, 0, N);
    memset(G->fog, 0, N);
    memset(G->zone, 0, N);
    memset(G->area, 0, N);
    memset(G->desig, 0, N);
    memset(G->plant, 0, N);
    memset(G->plantFlags, 0, N);
    memset(G->filth, 0, N);
    memset(G->filthAmt, 0, N);
    memset(G->snow, 0, N);
    memset(G->fire, 0, N);
    memset(G->conduit, 0, N);
    memset(G->fbDef, 0, N);
    memset(G->fbStuff, 0, N);
    memset(G->fbHave, 0, N);
    memset(G->roofWork, 0, N);
    for (int t = 0; t < N; t++) {
        G->growth[t] = 0;
        G->bldAt[t] = 0;
        G->itemAt[t] = 0;
        G->roomOf[t] = -1;
        G->resv[t] = 0;
        G->fbWork[t] = 0;
        G->rockHP[t] = 0;
    }
    nFire = 0;
    rnd_seed((uint32_t)seed);
    const BiomeDef *B = &BIOMES[biome];
    float cx = W * 0.5f, cy = H * 0.5f;
    int river = biome != BIO_DESERT && chance(0.55f);
    float riverPhase = rndf() * 10, riverX = W * rnd_range(0.25f, 0.75f);
    int riverVert = chance(0.5f);
    float mountainThresh = 0.64f - B->hills * 0.12f;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int t = IDX(x, y);
            float e = fbm2(x * 0.018f, y * 0.018f, 5, seed);
            e += (fbm2(x * 0.06f, y * 0.06f, 3, seed + 5) - 0.5f) * 0.12f;
            float dc = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy));
            if (dc < 24) e -= (24 - dc) / 24 * 0.25f;
            float edge = fminf(fminf(x, y), fminf(W - 1 - x, H - 1 - y));
            if (edge < 8) e += (8 - edge) * 0.004f;
            G->elevation[t] = (uint8_t)clampi((int)(e * 255), 0, 255);
            float rk = fbm2(x * 0.03f, y * 0.03f, 2, seed + 77);
            int ri = rk < 0.42f ? 0 : rk < 0.58f ? 1 : 2;
            G->rockType[t] = (uint8_t)B->rocks[ri];
            if (e > mountainThresh) {
                G->rock[t] = 1;
                G->terrain[t] = TR_ROUGH;
                float cave = fbm2(x * 0.045f, y * 0.045f, 3, seed + 31);
                if (e > mountainThresh + 0.05f && fabsf(cave - 0.5f) < 0.022f) G->rock[t] = 0;
                continue;
            }
            float m = fbm2(x * 0.025f, y * 0.025f, 4, seed + 11);
            float f = fbm2(x * 0.05f, y * 0.05f, 3, seed + 21);
            float sn = fbm2(x * 0.03f, y * 0.03f, 3, seed + 41);
            int tr = TR_SOIL;
            if (biome == BIO_DESERT) tr = sn < 0.55f ? TR_SAND : TR_HARDPAN;
            else if (biome == BIO_ARID) tr = sn < 0.38f ? TR_SAND : sn < 0.55f ? TR_HARDPAN : TR_SOIL;
            else if (biome == BIO_TUNDRA) tr = f < 0.5f ? TR_STONY : TR_SOIL;
            else if (biome == BIO_BOREAL && f < 0.38f) tr = TR_STONY;
            if (tr == TR_SOIL && f > 0.66f) tr = TR_RICHSOIL;
            if (sn > 1.0f - B->sand * 0.8f) tr = TR_SAND;
            if (e > mountainThresh - 0.035f && f < 0.6f) tr = TR_GRAVEL;
            else if (f < 0.32f + B->gravel * 0.5f && f > 0.28f) tr = TR_GRAVEL;
            if (m > 0.72f - B->marsh * 0.6f && biome != BIO_DESERT) {
                tr = m > 0.78f ? TR_MARSH : TR_MUD;
                if (m > 0.84f) tr = TR_SHALLOW;
                if (m > 0.9f) tr = TR_DEEP;
            }
            if (biome == BIO_TUNDRA && m > 0.8f) tr = TR_ICE;
            if (river) {
                float along = riverVert ? (float)y : (float)x;
                float across = riverVert ? (float)x : (float)y;
                float center = riverX + sinf(along * 0.035f + riverPhase) * 18 + (fbm2(along * 0.02f, 3.3f, 2, seed + 99) - 0.5f) * 30;
                float d = fabsf(across - center);
                if (d < 2.2f) tr = TR_DEEP;
                else if (d < 5.2f) tr = TR_SHALLOW;
                else if (d < 6.5f && tr != TR_MARSH) tr = chance(0.5f) ? TR_SAND : TR_MUD;
                else if (d < 8.5f && tr == TR_SOIL) tr = TR_RICHSOIL;
            }
            G->terrain[t] = (uint8_t)tr;
        }
    for (int t = 0; t < N; t++) {
        if (G->terrain[t] != TR_DEEP || G->rock[t]) continue;
        int x = TX(t), y = TY(t), shore = 0;
        for (int k = 0; k < 8; k++) {
            int nx = x + DX8[k], ny = y + DY8[k];
            if (INB(nx, ny) && G->terrain[IDX(nx, ny)] != TR_DEEP && G->terrain[IDX(nx, ny)] != TR_SHALLOW) shore = 1;
        }
        if (shore) G->terrain[t] = TR_SHALLOW;
    }
    {
        static int16_t dist[MAXT];
        int qh = 0, qt = 0;
        for (int t = 0; t < N; t++) {
            dist[t] = G->rock[t] ? -1 : 0;
            if (!G->rock[t]) queue[qt++] = t;
        }
        while (qh < qt) {
            int t = queue[qh++];
            int x = TX(t), y = TY(t);
            for (int k = 0; k < 4; k++) {
                int nx = x + DX8[k], ny = y + DY8[k];
                if (!INB(nx, ny)) continue;
                int n = IDX(nx, ny);
                if (dist[n] >= 0) continue;
                dist[n] = dist[t] + 1;
                queue[qt++] = n;
            }
        }
        for (int t = 0; t < N; t++) {
            if (G->rock[t]) G->roof[t] = dist[t] > 4 ? ROOF_THICK : ROOF_THIN;
            else {
                int x = TX(t), y = TY(t), rocky = 0;
                for (int dy = -3; dy <= 3; dy++)
                    for (int dx = -3; dx <= 3; dx++) {
                        int ax = x + dx, ay = y + dy;
                        if (INB(ax, ay) && G->rock[IDX(ax, ay)]) rocky++;
                    }
                if (rocky >= 40) G->roof[t] = ROOF_THICK;
            }
            if (G->rock[t]) G->rockHP[t] = 1600;
        }
    }
    int rockCount = 0;
    for (int t = 0; t < N; t++) rockCount += G->rock[t];
    float rs = rockCount / 1000.0f;
    place_vein(ORE_STEEL, (int)(rs * 1.6f) + 2, 14);
    place_vein(ORE_SILVER, (int)(rs * 0.35f) + 1, 8);
    place_vein(ORE_GOLD, (int)(rs * 0.15f) + 1, 5);
    place_vein(ORE_DURAPLATE, (int)(rs * 0.25f) + 1, 7);
    place_vein(ORE_URANIUM, (int)(rs * 0.2f), 6);
    place_vein(ORE_JADE, (int)(rs * 0.15f), 6);
    place_vein(ORE_COMPONENT, (int)(rs * 0.45f) + 2, 4);
    int wsum = 0;
    for (int i = 0; i < 12; i++) wsum += B->plantW[i];
    for (int t = 0; t < N; t++) {
        if (G->rock[t] || G->roof[t] == ROOF_THICK) continue;
        float fert = map_fertility(t);
        int tr = G->terrain[t];
        if (tr == TR_DEEP || tr == TR_SHALLOW || tr == TR_ICE) continue;
        if (fert <= 0 && tr != TR_SAND && tr != TR_MARSH) continue;
        float dens = B->plantDensity * (0.55f + fert * 0.45f) * (0.6f + fbm2(TX(t) * 0.05f, TY(t) * 0.05f, 2, seed + 55) * 0.8f);
        if (tr == TR_SAND) dens *= 0.25f;
        if (!chance(dens)) continue;
        int r = rndi(wsum), pick = 0;
        for (int i = 0; i < 12; i++) { r -= B->plantW[i]; if (r < 0) { pick = B->plants[i]; break; } }
        if (!pick) continue;
        if (fert < PLANTS[pick].minFert && tr != TR_SAND) continue;
        if (tr == TR_SAND && PLANTS[pick].kind == PK_GRASS && biome != BIO_DESERT && biome != BIO_ARID) continue;
        if (PLANTS[pick].kind == PK_TREE) {
            int x = TX(t), y = TY(t), near = 0;
            for (int k = 0; k < 8; k++) {
                int nx = x + DX8[k], ny = y + DY8[k];
                if (INB(nx, ny) && G->plant[IDX(nx, ny)] && PLANTS[G->plant[IDX(nx, ny)]].kind == PK_TREE) near++;
            }
            if (near > 1) continue;
        }
        float g = PLANTS[pick].kind == PK_TREE ? rnd_range(0.45f, 1.0f) : rnd_range(0.3f, 1.0f);
        if (chance(0.5f)) g = 1.0f;
        map_set_plant(t, pick, g, 0);
    }
    G->outdoorTemp = season_temp(G->tick);
    pathDirty = roomsDirty = powerDirty = lightDirty = texDirty = 1;
}

int map_choose_start(void) {
    int W = G->W, H = G->H;
    int best = -1;
    float bs = -1e9f;
    for (int k = 0; k < 2500; k++) {
        int x = W / 2 + rndr(-W / 5, W / 5), y = H / 2 + rndr(-H / 5, H / 5);
        if (!INB(x, y)) continue;
        int t = IDX(x, y), bad = 0;
        float s = 0;
        for (int dy = -7; dy <= 7 && !bad; dy++)
            for (int dx = -7; dx <= 7; dx++) {
                int ax = x + dx, ay = y + dy;
                if (!INB(ax, ay)) { bad = 1; break; }
                int u = IDX(ax, ay);
                if (G->rock[u] || G->terrain[u] == TR_DEEP || G->terrain[u] == TR_SHALLOW || G->terrain[u] == TR_MARSH || G->roof[u]) { bad = 1; break; }
                s += TERRAIN_FERT[G->terrain[u]];
            }
        if (bad) continue;
        s -= (abs(x - W / 2) + abs(y - H / 2)) * 0.3f;
        if (s > bs) { bs = s; best = t; }
    }
    if (best < 0) {
        for (int t = 0; t < W * H; t++)
            if (!G->rock[t] && G->terrain[t] != TR_DEEP) { best = t; break; }
    }
    return best;
}

void map_spawn_wildlife(int count) {
    const BiomeDef *B = &BIOMES[G->biome];
    int wsum = 0;
    for (int i = 0; i < 10; i++) wsum += B->animalW[i];
    for (int k = 0; k < count && wsum > 0; k++) {
        int r = rndi(wsum), sp = 0;
        for (int i = 0; i < 10; i++) { r -= B->animalW[i]; if (r < 0) { sp = B->animals[i]; break; } }
        int herd = SPECIES[sp].predator ? rndr(1, 2) : (SPECIES[sp].size > 1.5f ? rndr(1, 4) : rndr(1, 3));
        int t = -1;
        for (int tries = 0; tries < 200; tries++) {
            int c = rndi(G->W * G->H);
            if (map_standable(c) && !G->fog[c] && dist_t(c, G->startTile) > 25) { t = c; break; }
        }
        if (t < 0) continue;
        for (int h = 0; h < herd; h++) {
            int idx = pawn_create(KND_ANIMAL, sp, FAC_WILD);
            if (idx < 0) return;
            int tt = map_nearest_free(t, 0, 4);
            pawn_spawn(idx, tt >= 0 ? tt : t);
        }
    }
}

void map_spawn_initial(void) {
    int start = map_choose_start();
    G->startTile = start;
    initial_fog(start);
    pathDirty = roomsDirty = 1;
    map_tick();
    int sx = TX(start), sy = TY(start);
    for (int dy = -9; dy <= 9; dy++)
        for (int dx = -9; dx <= 9; dx++)
            if (INB(sx + dx, sy + dy)) G->area[IDX(sx + dx, sy + dy)] |= AREA_HOME;
    for (int i = 0; i < nNewColonists; i++) {
        int idx = -1;
        for (int k = 0; k < MAXPAWN; k++)
            if (!G->pawns[k].used) { idx = k; break; }
        if (idx < 0) break;
        G->pawns[idx] = NEWCOLONISTS[i];
        G->pawns[idx].used = 1;
        Pawn *p = &G->pawns[idx];
        p->weapon = -1;
        for (int s = 0; s < AP_SLOTS; s++) p->apparel[s] = -1;
        p->carry = -1;
        p->bed = -1;
        p->master = -1;
        p->lord = -1;
        p->target = -1;
        p->lover = -1;
        int t = map_nearest_free(IDX(sx + rndr(-3, 3), sy + rndr(-3, 3)), 0, 6);
        pawn_spawn(idx, t >= 0 ? t : start);
        int sc = G->scenario;
        int slots[3] = {IT_TSHIRT, IT_PANTS, -1};
        if (sc == SCN_TRIBE) { slots[0] = IT_TRIBAL; slots[1] = -1; }
        if (G->biome == BIO_TUNDRA || G->biome == BIO_BOREAL) slots[2] = sc == SCN_TRIBE ? -1 : IT_PARKA;
        else if (G->biome == BIO_DESERT || G->biome == BIO_ARID) slots[2] = chance(0.5f) ? IT_DUSTER : IT_WIDEHAT;
        else slots[2] = chance(0.4f) ? IT_JACKET : (chance(0.3f) ? IT_SHIRT : -1);
        for (int s = 0; s < 3; s++) {
            if (slots[s] < 0) continue;
            int st = ITEMS[slots[s]].flags & IF_STUFFED ? (sc == SCN_TRIBE ? ST_LEATHER : (chance(0.6f) ? ST_CLOTH : ST_LEATHER)) : 0;
            if (slots[s] == IT_PARKA) st = ST_WOOL;
            int it = item_spawn(slots[s], 1, -1, st, QL_NORMAL);
            if (it >= 0) pawn_wear(p, it);
        }
        static const int crashW[] = {IT_REVOLVER, IT_BOLTRIFLE, IT_KNIFE, IT_AUTOPISTOL, IT_SHOTGUN};
        static const int tribeW[] = {IT_SHORTBOW, IT_SPEAR, IT_CLUB, IT_SHORTBOW, IT_KNIFE};
        int w = -1;
        if (sc == SCN_CRASH) w = crashW[i % 5];
        else if (sc == SCN_TRIBE) w = tribeW[i % 5];
        else w = IT_PULSE;
        if (w > 0 && pawn_capable_violence(p)) {
            int st = (ITEMS[w].flags & IF_STUFFED) ? (w == IT_CLUB ? ST_WOOD : ST_STEEL) : 0;
            int it = item_spawn(w, 1, -1, st, QL_NORMAL);
            if (it >= 0) pawn_equip(p, it);
        }
        if (sc == SCN_RICH) {
            int it = item_spawn(IT_FLAKVEST, 1, -1, 0, QL_GOOD);
            if (it >= 0) pawn_wear(p, it);
        }
    }
    int c = start;
    if (G->scenario == SCN_CRASH) {
        item_spawn_near(IT_STEEL, 450, c, 0, 0);
        item_spawn_near(IT_WOOD, 300, c, 0, 0);
        item_spawn_near(IT_COMPONENT, 30, c, 0, 0);
        item_spawn_near(IT_SILVER, 800, c, 0, 0);
        item_spawn_near(IT_MEDICINE, 30, c, 0, 0);
        item_spawn_near(IT_RATION, 30, c, 0, 0);
        for (int k = 0; k < 3; k++) {
            int t = map_nearest_free(IDX(sx + rndr(-6, 6), sy + rndr(-6, 6)), 0, 5);
            if (t >= 0 && !G->bldAt[t]) bld_create(BD_DROPPOD, 0, TX(t), TY(t), 0, BS_DONE, FAC_COUNT);
        }
        if (chance(0.6f)) {
            int idx = pawn_create(KND_ANIMAL, chance(0.5f) ? SPC_DOG : SPC_CAT, FAC_PLAYER);
            if (idx >= 0) {
                G->pawns[idx].tame = 1;
                pawn_spawn(idx, map_nearest_free(c, 0, 5));
            }
        }
    } else if (G->scenario == SCN_TRIBE) {
        item_spawn_near(IT_TRAILMIX, 450, c, 0, 0);
        item_spawn_near(IT_WOOD, 400, c, 0, 0);
        item_spawn_near(IT_HERBALMED, 25, c, 0, 0);
        item_spawn_near(IT_SILVER, 200, c, 0, 0);
        item_spawn_near(IT_LEATHER, 60, c, 0, 0);
    } else {
        item_spawn_near(IT_SILVER, 3000, c, 0, 0);
        item_spawn_near(IT_STEEL, 300, c, 0, 0);
        item_spawn_near(IT_WOOD, 250, c, 0, 0);
        item_spawn_near(IT_COMPONENT, 20, c, 0, 0);
        item_spawn_near(IT_MEDICINE, 15, c, 0, 0);
        item_spawn_near(IT_RATION, 20, c, 0, 0);
        item_spawn_near(IT_DURAPLATE, 60, c, 0, 0);
        int idx = pawn_create(KND_ANIMAL, SPC_DOG, FAC_PLAYER);
        if (idx >= 0) {
            G->pawns[idx].tame = 1;
            pawn_spawn(idx, map_nearest_free(c, 0, 5));
        }
    }
    map_spawn_wildlife(G->W * G->H / 2300 + 6);
    pathDirty = roomsDirty = powerDirty = lightDirty = texDirty = 1;
    map_tick();
}

void map_after_load(void) {
    nFire = 0;
    int N = G->W * G->H;
    for (int t = 0; t < N && nFire < 4096; t++)
        if (G->fire[t]) fireList[nFire++] = t;
    pathDirty = roomsDirty = powerDirty = lightDirty = texDirty = 1;
}
