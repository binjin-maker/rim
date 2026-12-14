#include "ai_int.h"

enum { INC_RAID_PIRATE, INC_RAID_TRIBE, INC_RAID_MECH, INC_DROPRAID, INC_MANHUNTERS, INC_MADANIMAL, INC_WANDERER, INC_CARGO, INC_TRADER,
       INC_VISITORS, INC_SELFTAME, INC_CAPSULE, INC_FUGITIVE, INC_AURORA, INC_CALMPULSE, INC_SUNFRUIT, INC_GLIMMERHORN, INC_HERD,
       INC_SHIPCHUNK, INC_METEORITE, INC_BLIGHT, INC_SOLARFLARE, INC_SHORTCIRCUIT, INC_HEATWAVE, INC_COLDSNAP, INC_ASH, INC_ECLIPSE,
       INC_DREAD, INC_FIRESTORM, INC_FLU, INC_PLAGUE, INC_COUNT };
static const char *INC_NAMES[INC_COUNT] = {"Pirate raid", "Tribal raid", "Machine raid", "Drop-pod raid", "Maddened pack", "Mad animal",
                                           "Drifter joins", "Supply drop", "Trade caravan", "Visitors", "Animal self-tames", "Escape capsule crash",
                                           "Fugitive", "Aurora", "Calm pulse", "Sunfruit bloom", "Glimmerhorns", "Herd migration", "Orbital debris",
                                           "Meteorite", "Crop blight", "Solar flare", "Short circuit", "Heat wave", "Cold snap", "Ash fallout",
                                           "Eclipse", "Dread pulse", "Firestorm", "Flu outbreak", "Plague"};

const char *incident_name(int inc) { return inc >= 0 && inc < INC_COUNT ? INC_NAMES[inc] : "?"; }
int incident_count(void) { return INC_COUNT; }

static const char *PIRATE_A[] = {"Rustjaw", "Black Tide", "Ironfang", "Ashen", "Grinning", "Red Hand", "Bonecrow", "Saltblood", "Scorch", "Gutter"};
static const char *PIRATE_B[] = {"Reavers", "Brotherhood", "Raiders", "Syndicate", "Marauders", "Cutthroats", "Wolves", "Crew"};
static const char *TRIBE_A[] = {"Stonewater", "Hollowreed", "Emberfall", "Greycloud", "Thornroot", "Mistvale", "Ravenhill", "Sunmarrow"};
static const char *TRIBE_B[] = {"Clan", "Tribe", "Kin", "People", "Circle"};
static const char *OUT_A[] = {"Halvard", "New Corran", "Brightwater", "Kestrel", "Dunmoor", "Westmark", "Ostrava", "Pell"};
static const char *OUT_B[] = {"Compact", "Union", "Free Settlers", "Republic", "Concord"};

void faction_init(void) {
    Faction *F = G->fac;
    memset(F, 0, sizeof(Faction) * FAC_COUNT);
    str_copy(F[FAC_PLAYER].name, G->colonyName, 40);
    F[FAC_PLAYER].color = (Color){120, 180, 255, 255};
    snprintf(F[FAC_PIRATE].name, 40, "%s %s", PIRATE_A[rndi(10)], PIRATE_B[rndi(8)]);
    F[FAC_PIRATE].hostile = 1;
    F[FAC_PIRATE].goodwill = -100;
    F[FAC_PIRATE].color = (Color){220, 80, 70, 255};
    snprintf(F[FAC_TRIBE].name, 40, "the %s %s", TRIBE_A[rndi(8)], TRIBE_B[rndi(5)]);
    F[FAC_TRIBE].hostile = chance(0.5f);
    F[FAC_TRIBE].goodwill = F[FAC_TRIBE].hostile ? -40 : 15;
    F[FAC_TRIBE].color = (Color){200, 150, 80, 255};
    snprintf(F[FAC_OUTLANDER].name, 40, "%s %s", OUT_A[rndi(8)], OUT_B[rndi(5)]);
    F[FAC_OUTLANDER].hostile = 0;
    F[FAC_OUTLANDER].goodwill = 25;
    F[FAC_OUTLANDER].color = (Color){120, 200, 140, 255};
    str_copy(F[FAC_MECH].name, "the Gearhive", 40);
    F[FAC_MECH].hostile = 1;
    F[FAC_MECH].goodwill = -100;
    F[FAC_MECH].color = (Color){200, 90, 200, 255};
    str_copy(F[FAC_WILD].name, "wildlife", 40);
    for (int i = 1; i < FAC_COUNT; i++) {
        const char *fn = MALE_NAMES[rndi(NMALE)];
        snprintf(F[i].leader, 32, "%s %s", fn, LAST_NAMES[rndi(NLAST)]);
    }
}

static const float DIFF_MULT[6] = {0, 0.45f, 0.8f, 1.05f, 1.45f, 2.0f};

float story_threat_points(void) {
    int col = 0;
    for (int i = 0; i < MAXPAWN; i++)
        if (pawn_is_colonist(&G->pawns[i])) col++;
    float wealth = (float)(G->wealthItems + G->wealthBlds);
    float base = wealth * 0.0045f + col * 24 + G->daysPassed * 1.6f;
    return clampf(base * DIFF_MULT[clampi(G->difficulty, 0, 5)] * G->storyAdapt, 35, 6000);
}

static int edge_spawn_tile(int near) {
    int W = G->W, H = G->H;
    for (int k = 0; k < 300; k++) {
        int side = rndi(4), x, y;
        if (side == 0) { x = 0; y = rndi(H); }
        else if (side == 1) { x = W - 1; y = rndi(H); }
        else if (side == 2) { x = rndi(W); y = 0; }
        else { x = rndi(W); y = H - 1; }
        int t = IDX(x, y);
        if (!map_standable(t)) continue;
        if (near >= 0 && !map_reachable(t, near)) continue;
        return t;
    }
    return -1;
}

static int colony_center(void) {
    long sx = 0, sy = 0;
    int n = 0;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!pawn_is_colonist(p)) continue;
        sx += p->x;
        sy += p->y;
        n++;
    }
    if (!n) return G->startTile;
    return IDX((int)(sx / n), (int)(sy / n));
}

static void give_apparel(Pawn *p, int def, int stuff, int q) {
    int it = item_spawn(def, 1, -1, stuff, q);
    if (it >= 0) {
        G->items[it].hp = (int16_t)rndr(40, 100);
        pawn_wear(p, it);
    }
}
static void give_weapon(Pawn *p, int def) {
    int st = (ITEMS[def].flags & IF_STUFFED) ? (def == IT_CLUB ? ST_WOOD : chance(0.7f) ? ST_STEEL : ST_WOOD) : 0;
    if (def == IT_CLUB) st = ST_WOOD;
    int it = item_spawn(def, 1, -1, st, rndr(QL_POOR, QL_GOOD));
    if (it >= 0) {
        G->items[it].hp = (int16_t)rndr(50, 100);
        pawn_equip(p, it);
    }
}

static int make_raider(int fac, float *points, int tile, int lord) {
    int idx;
    float cost;
    if (fac == FAC_MECH) {
        int mk = *points > 420 && chance(0.25f) ? MK_CRAWLER : chance(0.55f) ? MK_REAPER : MK_PIKEMAN;
        cost = mk == MK_CRAWLER ? 400 : mk == MK_REAPER ? 150 : 180;
        idx = pawn_create(KND_MECH, mk, FAC_MECH);
    } else {
        idx = pawn_create(KND_HUMAN, 0, fac);
        if (idx < 0) return -1;
        Pawn *p = &G->pawns[idx];
        p->skill[SK_SHOOT] = (uint8_t)clampi(p->skill[SK_SHOOT] + rndi(5), 0, 20);
        p->skill[SK_MELEE] = (uint8_t)clampi(p->skill[SK_MELEE] + rndi(5), 0, 20);
        p->noWork &= ~(1u << WK_HUNT);
        if (fac == FAC_TRIBE) {
            static const int tw[] = {IT_SHORTBOW, IT_RECURVE, IT_SPEAR, IT_CLUB, IT_KNIFE, IT_SHORTBOW};
            int w = tw[rndi(6)];
            give_weapon(p, w);
            give_apparel(p, IT_TRIBAL, chance(0.5f) ? ST_LEATHER : ST_WOOL, QL_NORMAL);
            cost = w == IT_RECURVE ? 50 : 38;
        } else {
            static const int pw[] = {IT_REVOLVER, IT_AUTOPISTOL, IT_SHOTGUN, IT_BOLTRIFLE, IT_ASSAULT, IT_LMG, IT_SNIPER, IT_KNIFE, IT_LONGSWORD, IT_MACE};
            static const float pc[] = {38, 45, 55, 58, 85, 95, 90, 32, 55, 48};
            int k = rndi(10);
            if (*points < 120 && k >= 4 && k <= 6) k = rndi(4);
            give_weapon(p, pw[k]);
            cost = pc[k];
            give_apparel(p, chance(0.6f) ? IT_TSHIRT : IT_SHIRT, ST_CLOTH, QL_NORMAL);
            give_apparel(p, IT_PANTS, ST_CLOTH, QL_NORMAL);
            if (chance(0.5f)) give_apparel(p, chance(0.5f) ? IT_DUSTER : IT_JACKET, chance(0.5f) ? ST_LEATHER : ST_CLOTH, QL_NORMAL);
            if (*points > 200 && chance(0.35f)) { give_apparel(p, IT_FLAKVEST, 0, QL_NORMAL); cost += 20; }
            if (chance(0.3f)) give_apparel(p, chance(0.5f) ? IT_HELMET : IT_FLAKHELM, ST_STEEL, QL_NORMAL);
        }
    }
    if (idx < 0) return -1;
    *points -= cost;
    Pawn *p = &G->pawns[idx];
    p->lord = (int16_t)lord;
    int t = map_nearest_free(tile, 0, 6);
    pawn_spawn(idx, t >= 0 ? t : tile);
    return idx;
}

static void spawn_raid(int fac, float points, int drop) {
    int center = colony_center();
    int lord = lord_create(LORD_ASSAULT, fac, center);
    if (lord < 0) return;
    int tile;
    if (drop) {
        tile = -1;
        for (int k = 0; k < 100; k++) {
            int x = TX(center) + rndr(-14, 14), y = TY(center) + rndr(-14, 14);
            if (INB(x, y) && map_standable(IDX(x, y)) && !G->roof[IDX(x, y)]) { tile = IDX(x, y); break; }
        }
    } else tile = edge_spawn_tile(center);
    if (tile < 0) tile = edge_spawn_tile(-1);
    if (tile < 0) return;
    int n = 0, first = -1;
    float pts = points;
    while (pts > 0 && n < 40) {
        int t = tile;
        if (drop) {
            int x = TX(tile) + rndr(-6, 6), y = TY(tile) + rndr(-6, 6);
            if (INB(x, y) && map_standable(IDX(x, y))) t = IDX(x, y);
        }
        int r = make_raider(fac, &pts, t, lord);
        if (r < 0) break;
        if (first < 0) first = r;
        if (drop) {
            mote_add(8, G->pawns[r].fx, G->pawns[r].fy, "", WHITE);
            if (chance(0.5f) && !G->bldAt[pawn_tile(&G->pawns[r])]) {}
        }
        n++;
    }
    if (n == 0) { G->lords[lord].used = 0; return; }
    G->lords[lord].members = n;
    const char *who = fac == FAC_MECH ? "Hive machines" : fac == FAC_TRIBE ? "Warriors" : "Raiders";
    const char *how = drop ? "dropped in from orbit right on top of the colony" : "arrived at the edge of the map";
    letter_add(LT_THREAT, tfmt("Raid: %s", G->fac[fac].name),
               tfmt("%s from %s have %s. There are %d of them.\n\nThey will attack the colony. Draft your colonists (R) and take cover behind walls and sandbags.",
                    who, G->fac[fac].name, how, n), first >= 0 ? pawn_tile(&G->pawns[first]) : tile, first, LC_NONE);
    G->lastThreatTick = G->tick;
    G->firstRaidDone = 1;
}

static int local_species(int predatorOnly, int herbOnly) {
    const BiomeDef *B = &BIOMES[G->biome];
    for (int k = 0; k < 50; k++) {
        int sp = B->animals[rndi(10)];
        if (B->animalW[0] == 0) continue;
        if (predatorOnly && !SPECIES[sp].predator && SPECIES[sp].manhunt < 0.1f) continue;
        if (herbOnly && !SPECIES[sp].herbivore) continue;
        return sp;
    }
    return predatorOnly ? SPC_WOLF : SPC_DEER;
}

static void spawn_manhunters(float points) {
    static const int mh[] = {SPC_WOLF, SPC_BOAR, SPC_BEAR, SPC_COUGAR, SPC_RAT, SPC_FOX, SPC_IBEX, SPC_WOOLOX};
    int sp = mh[rndi(8)];
    if (G->biome == BIO_TUNDRA && sp == SPC_BOAR) sp = SPC_POLARBEAR;
    float cost = SPECIES[sp].size * 45 + 12;
    int n = clampi((int)(points / cost), 2, 26);
    int center = colony_center();
    int tile = edge_spawn_tile(center);
    if (tile < 0) return;
    int lord = lord_create(LORD_MANHUNT, FAC_WILD, center);
    int first = -1;
    for (int i = 0; i < n; i++) {
        int idx = pawn_create(KND_ANIMAL, sp, FAC_WILD);
        if (idx < 0) break;
        Pawn *p = &G->pawns[idx];
        pawn_spawn(idx, map_nearest_free(tile, 0, 5));
        p->mental = MS_MANHUNTER;
        p->mentalT = (int)(1.5f * TICKS_DAY);
        p->lord = (int16_t)lord;
        if (first < 0) first = idx;
    }
    letter_add(LT_THREAT, tfmt("Maddened pack: %s", SPECIES[sp].plural),
               tfmt("A pack of %d maddened %s has appeared. They will attack any human they see.\n\nKeep your people indoors behind closed doors until they wander off, or fight them from cover.", n, SPECIES[sp].plural),
               tile, first, LC_NONE);
    G->lastThreatTick = G->tick;
}

static int random_open_tile_near(int c, int r) {
    for (int k = 0; k < 200; k++) {
        int x = TX(c) + rndr(-r, r), y = TY(c) + rndr(-r, r);
        if (!INB(x, y)) continue;
        int t = IDX(x, y);
        if (map_standable(t) && !G->roof[t] && !G->bldAt[t] && !G->itemAt[t] && !G->fog[t]) return t;
    }
    return -1;
}

void trade_generate(int kind, int seed) {
    rnd_seed((uint32_t)(seed * 7919 + 13));
    G->ntrade = 0;
#define TADD(d, s, q, c) do { if (G->ntrade < MAXTRADE) { TradeItem *T = &G->trade[G->ntrade++]; T->def = (uint8_t)(d); T->stuff = (uint8_t)(s); T->quality = (uint8_t)(q); T->count = (c); } } while (0)
    TADD(IT_STEEL, 0, 0, rndr(150, 600));
    TADD(IT_WOOD, 0, 0, rndr(200, 700));
    TADD(IT_COMPONENT, 0, 0, rndr(4, 20));
    TADD(IT_CLOTH, 0, 0, rndr(80, 300));
    TADD(IT_MEDICINE, 0, 0, rndr(4, 14));
    TADD(IT_HERBALMED, 0, 0, rndr(5, 20));
    TADD(IT_RATION, 0, 0, rndr(10, 40));
    TADD(IT_MEAL_SIMPLE, 0, 0, rndr(0, 20));
    TADD(IT_KIBBLE, 0, 0, rndr(0, 200));
    TADD(IT_LEATHER, 0, 0, rndr(30, 120));
    if (kind != 1) {
        TADD(IT_BLOCK_GRANITE + rndi(5), 0, 0, rndr(100, 300));
        TADD(IT_GOLD, 0, 0, rndr(0, 40));
        TADD(IT_DURAPLATE, 0, 0, rndr(10, 80));
        TADD(IT_URANIUM, 0, 0, rndr(0, 30));
        TADD(IT_JADE, 0, 0, rndr(0, 30));
    }
    static const int wpn[] = {IT_REVOLVER, IT_AUTOPISTOL, IT_BOLTRIFLE, IT_SHOTGUN, IT_ASSAULT, IT_LMG, IT_SNIPER, IT_SHORTBOW, IT_RECURVE, IT_KNIFE, IT_LONGSWORD, IT_MACE};
    int nw = kind == 1 ? rndr(4, 7) : rndr(2, 4);
    for (int i = 0; i < nw; i++) {
        int d = wpn[rndi(12)];
        int st = (ITEMS[d].flags & IF_STUFFED) ? ST_STEEL : 0;
        TADD(d, st, rndr(QL_POOR, QL_EXCELLENT), 1);
    }
    static const int app[] = {IT_PARKA, IT_DUSTER, IT_JACKET, IT_SHIRT, IT_PANTS, IT_TUQUE, IT_WIDEHAT, IT_FLAKVEST, IT_HELMET, IT_FLAKHELM};
    int na = rndr(3, 6);
    for (int i = 0; i < na; i++) {
        int d = app[rndi(10)];
        int st = APPAREL[d].stuffCats == SC_FABRIC ? (chance(0.5f) ? ST_CLOTH : chance(0.6f) ? ST_LEATHER : ST_WOOL) : APPAREL[d].stuffCats ? ST_STEEL : 0;
        TADD(d, st, rndr(QL_POOR, QL_GOOD), 1);
    }
    if (kind == 2 || chance(0.3f)) {
        TADD(IT_NANOMED, 0, 0, rndr(1, 4));
        TADD(IT_SUNFRUIT, 0, 0, rndr(2, 8));
        TADD(IT_IRONSILK, 0, 0, rndr(10, 50));
        if (chance(0.5f)) TADD(IT_PULSE, 0, rndr(QL_NORMAL, QL_GOOD), 1);
    }
#undef TADD
    rnd_seed((uint32_t)G->tick * 2654435761u + 77);
}

float trade_price(int def, int stuff, int quality, int buying) {
    Item tmp;
    memset(&tmp, 0, sizeof tmp);
    tmp.used = 1;
    tmp.def = (uint8_t)def;
    tmp.stuff = (uint8_t)stuff;
    tmp.quality = (uint8_t)quality;
    tmp.count = 1;
    tmp.hp = 100;
    float v = item_value(&tmp);
    int best = 0;
    for (int i = 0; i < MAXPAWN; i++)
        if (pawn_is_colonist(&G->pawns[i]) && G->pawns[i].skill[SK_SOCIAL] > best) best = G->pawns[i].skill[SK_SOCIAL];
    float bonus = best * 0.012f;
    if (def == IT_SILVER) return 1;
    return buying ? v * (1.45f - bonus) : v * (0.55f + bonus);
}

void trade_open(int lord, int trader) {
    if (lord < 0 || lord >= MAXLORD || !G->lords[lord].used) return;
    G->tradeLord = lord;
    G->tradeTrader = trader;
    ui_open_trade();
}

static void spawn_caravan(int visit) {
    int fac = !G->fac[FAC_OUTLANDER].hostile ? FAC_OUTLANDER : !G->fac[FAC_TRIBE].hostile ? FAC_TRIBE : -1;
    if (visit && !G->fac[FAC_TRIBE].hostile && chance(0.4f)) fac = FAC_TRIBE;
    if (fac < 0) return;
    int center = colony_center();
    int tile = edge_spawn_tile(center);
    if (tile < 0) return;
    int lord = lord_create(visit ? LORD_VISIT : LORD_TRADE, fac, center);
    if (lord < 0) return;
    int n = visit ? rndr(2, 5) : rndr(3, 5), trader = -1;
    for (int i = 0; i < n; i++) {
        int idx = pawn_create(KND_HUMAN, 0, fac);
        if (idx < 0) break;
        Pawn *p = &G->pawns[idx];
        p->guest = 1;
        p->lord = (int16_t)lord;
        p->noWork &= ~(1u << WK_HUNT);
        if (fac == FAC_TRIBE) {
            give_apparel(p, IT_TRIBAL, ST_LEATHER, QL_NORMAL);
            give_weapon(p, chance(0.5f) ? IT_SHORTBOW : IT_SPEAR);
        } else {
            give_apparel(p, IT_SHIRT, ST_CLOTH, QL_NORMAL);
            give_apparel(p, IT_PANTS, ST_CLOTH, QL_NORMAL);
            if (chance(0.5f)) give_apparel(p, IT_DUSTER, ST_LEATHER, QL_NORMAL);
            give_weapon(p, chance(0.5f) ? IT_BOLTRIFLE : IT_REVOLVER);
        }
        pawn_spawn(idx, map_nearest_free(tile, 0, 5));
        if (i == 0) trader = idx;
    }
    if (!visit) {
        for (int i = 0; i < 2; i++) {
            int sp = G->biome == BIO_DESERT || G->biome == BIO_ARID ? SPC_CAMEL : G->biome == BIO_TUNDRA || G->biome == BIO_BOREAL ? SPC_WOOLOX : SPC_ALPACA;
            int idx = pawn_create(KND_ANIMAL, sp, fac);
            if (idx < 0) break;
            G->pawns[idx].lord = (int16_t)lord;
            G->pawns[idx].guest = 1;
            pawn_spawn(idx, map_nearest_free(tile, 0, 6));
        }
        G->tradeLord = lord;
        G->tradeTrader = trader;
        G->lords[lord].traderKind = fac == FAC_TRIBE ? 1 : rndi(3);
        G->lords[lord].goodsSeed = (int)G->tick;
        trade_generate(G->lords[lord].traderKind, G->lords[lord].goodsSeed);
        letter_add(LT_GOOD, tfmt("Caravan from %s", G->fac[fac].name),
                   tfmt("A trade caravan from %s has arrived. They will stay for about a day.\n\nTo trade, select a colonist and right-click the trader, %s.", G->fac[fac].name, pawn_name(&G->pawns[trader])),
                   tile, trader, LC_TRADER);
    } else {
        letter_add(LT_GOOD, tfmt("Visitors from %s", G->fac[fac].name), tfmt("A group of %d from %s has come to visit. They'll look around for a while and then leave.", n, G->fac[fac].name), tile, trader, LC_NONE);
        G->fac[fac].goodwill = clampi(G->fac[fac].goodwill + 5, -100, 100);
    }
}

static int pick_colonist(void) {
    int c[MAXPAWN], n = 0;
    for (int i = 0; i < MAXPAWN; i++)
        if (pawn_is_colonist(&G->pawns[i])) c[n++] = i;
    return n ? c[rndi(n)] : -1;
}

void incident_fire(int inc, float points, int forced) {
    int center = colony_center();
    static const int condOf[INC_COUNT] = {[INC_SOLARFLARE] = CD_SOLARFLARE + 1, [INC_HEATWAVE] = CD_HEATWAVE + 1, [INC_COLDSNAP] = CD_COLDSNAP + 1,
                                          [INC_ASH] = CD_ASH + 1, [INC_ECLIPSE] = CD_ECLIPSE + 1, [INC_DREAD] = CD_DREAD + 1, [INC_CALMPULSE] = CD_CALM + 1,
                                          [INC_AURORA] = CD_AURORA + 1};
    if (!forced && condOf[inc] && G->cond[condOf[inc] - 1] > 0) return;
    switch (inc) {
    case INC_RAID_PIRATE: spawn_raid(FAC_PIRATE, points, 0); break;
    case INC_RAID_TRIBE:
        if (!G->fac[FAC_TRIBE].hostile && !forced) { spawn_raid(FAC_PIRATE, points, 0); break; }
        spawn_raid(FAC_TRIBE, points * 1.1f, 0);
        break;
    case INC_RAID_MECH: spawn_raid(FAC_MECH, points, 0); break;
    case INC_DROPRAID: spawn_raid(FAC_PIRATE, points * 0.8f, 1); break;
    case INC_MANHUNTERS: spawn_manhunters(points); break;
    case INC_MADANIMAL: {
        int best = -1;
        for (int k = 0; k < 60; k++) {
            int i = rndi(MAXPAWN);
            Pawn *p = &G->pawns[i];
            if (p->used && !p->dead && p->kind == KND_ANIMAL && !p->tame && !p->mental) { best = i; break; }
        }
        if (best < 0) return;
        Pawn *p = &G->pawns[best];
        pawn_start_mental(p, MS_MANHUNTER);
        letter_add(LT_THREAT, tfmt("Mad %s", SPECIES[p->species].name), tfmt("A %s has gone mad and will attack any human nearby.", SPECIES[p->species].name), pawn_tile(p), best, LC_NONE);
        break;
    }
    case INC_WANDERER: {
        int tile = edge_spawn_tile(center);
        if (tile < 0) return;
        int idx = pawn_create(KND_HUMAN, 0, FAC_PLAYER);
        if (idx < 0) return;
        Pawn *p = &G->pawns[idx];
        give_apparel(p, IT_TSHIRT, ST_CLOTH, QL_NORMAL);
        give_apparel(p, IT_PANTS, ST_CLOTH, QL_NORMAL);
        if (season_temp(G->tick) < 8) {
            give_apparel(p, IT_PARKA, ST_WOOL, QL_NORMAL);
            give_apparel(p, IT_TUQUE, ST_WOOL, QL_NORMAL);
        } else if (season_temp(G->tick) > 30) give_apparel(p, IT_WIDEHAT, ST_CLOTH, QL_NORMAL);
        if (pawn_capable_violence(p) && chance(0.5f)) give_weapon(p, chance(0.5f) ? IT_REVOLVER : IT_KNIFE);
        pawn_spawn(idx, tile);
        G->joins++;
        letter_add(LT_GOOD, tfmt("Drifter: %s", pawn_name(p)),
                   tfmt("%s, a %d-year-old %s, has wandered in and asked to join your colony.\n\nThey'll start working right away.", pawn_full_name(p), p->age,
                        p->adult >= 0 ? ADULTHOODS[p->adult].shortTitle : CHILDHOODS[p->child].shortTitle), tile, idx, LC_NONE);
        break;
    }
    case INC_CARGO: {
        int t = random_open_tile_near(center, 12);
        if (t < 0) return;
        static const int gd[] = {IT_STEEL, IT_COMPONENT, IT_SILVER, IT_MEDICINE, IT_MEAL_SIMPLE, IT_CLOTH, IT_WOOD, IT_RATION, IT_DURAPLATE, IT_GOLD};
        static const int ga[2][10] = {{80, 4, 200, 4, 8, 60, 120, 10, 20, 10}, {300, 14, 700, 14, 30, 200, 300, 30, 60, 30}};
        int k = rndi(10);
        int amt = rndr(ga[0][k], ga[1][k]);
        for (int i = 0; i < 2; i++) {
            int pt = random_open_tile_near(t, 3);
            if (pt >= 0) {
                item_spawn_near(gd[k], amt / 2, pt, 0, 0);
                mote_add(8, TX(pt) + 0.5f, TY(pt) + 0.5f, "", WHITE);
                if (!G->bldAt[pt]) {}
            }
        }
        letter_add(LT_GOOD, "Supply drop", tfmt("Cargo pods have crashed nearby, carrying %d %s.", amt, ITEMS[gd[k]].plural), t, -1, LC_NONE);
        break;
    }
    case INC_TRADER: spawn_caravan(0); break;
    case INC_VISITORS: spawn_caravan(1); break;
    case INC_SELFTAME: {
        for (int k = 0; k < 80; k++) {
            int i = rndi(MAXPAWN);
            Pawn *p = &G->pawns[i];
            if (p->used && !p->dead && p->kind == KND_ANIMAL && !p->tame && !p->mental && p->lord < 0 && SPECIES[p->species].wild < 0.9f) {
                p->tame = 1;
                p->faction = FAC_PLAYER;
                if (!p->first[0]) str_copy(p->first, NICKNAMES[rndi(NNICK)], 16);
                letter_add(LT_GOOD, tfmt("%s joins", SPECIES[p->species].name), tfmt("A wild %s has grown used to your colonists and decided to join the colony. You named it %s.", SPECIES[p->species].name, p->first), pawn_tile(p), i, LC_NONE);
                return;
            }
        }
        break;
    }
    case INC_CAPSULE: {
        int t = random_open_tile_near(center, 30);
        if (t < 0) return;
        int fac = chance(0.5f) ? FAC_OUTLANDER : FAC_PIRATE;
        int idx = pawn_create(KND_HUMAN, 0, fac);
        if (idx < 0) return;
        Pawn *p = &G->pawns[idx];
        give_apparel(p, IT_SHIRT, ST_CLOTH, QL_NORMAL);
        give_apparel(p, IT_PANTS, ST_CLOTH, QL_NORMAL);
        pawn_spawn(idx, t);
        p->guest = fac == FAC_OUTLANDER;
        for (int k = 0; k < 4; k++) pawn_damage(p, rnd_range(4, 9), DM_BLUNT, -1, 1, -1);
        p->hd[0].sev += 0;
        if (!p->downed) {
            pawn_add_hediff(p, HD_CRUSH, BP_TORSO, 18);
            pawn_update_capacities(p);
        }
        bld_create(BD_DROPPOD, 0, TX(map_nearest_free(t, 0, 3)), TY(map_nearest_free(t, 0, 3)), 0, BS_DONE, FAC_COUNT);
        letter_add(LT_NEUTRAL, "Escape capsule crash", tfmt("An escape capsule has crashed nearby. Inside is %s, badly hurt.\n\nYou can rescue them (they may want to join) or capture them as a prisoner.", pawn_full_name(p)), t, idx, LC_CAPSULE);
        break;
    }
    case INC_FUGITIVE: {
        int idx = pawn_create(KND_HUMAN, 0, FAC_OUTLANDER);
        if (idx < 0) return;
        Pawn *p = &G->pawns[idx];
        p->dead = 1;
        letter_add(LT_NEUTRAL, "Fugitive", tfmt("%s, a %d-year-old %s, is on the run from %s and asks to join your colony.\n\nIf you take them in, their pursuers will attack.\n\nSkills: shooting %d, melee %d, construction %d, plants %d.",
                   pawn_full_name(p), p->age, p->adult >= 0 ? ADULTHOODS[p->adult].shortTitle : "youth", G->fac[FAC_PIRATE].name,
                   p->skill[SK_SHOOT], p->skill[SK_MELEE], p->skill[SK_CONSTRUCT], p->skill[SK_PLANTS]), -1, idx, LC_FUGITIVE);
        G->letters[G->nletters - 1].extra = (int)(points * 0.6f);
        break;
    }
    case INC_AURORA:
        G->cond[CD_AURORA] = TICKS_DAY / 2;
        letter_add(LT_GOOD, "Aurora", "Ribbons of light are dancing across the sky. Colonists who go outside to look at it will feel much better.", -1, -1, LC_NONE);
        break;
    case INC_CALMPULSE:
        G->cond[CD_CALM] = rndr(TICKS_DAY, 2 * TICKS_DAY);
        letter_add(LT_GOOD, "Calm pulse", "A strange, soothing hum is coming from somewhere far away. Everyone feels at peace.", -1, -1, LC_NONE);
        break;
    case INC_SUNFRUIT: {
        int n = 0;
        int t0 = random_open_tile_near(center, 25);
        for (int k = 0; k < 60 && n < 3; k++) {
            int t = random_open_tile_near(t0 >= 0 ? t0 : center, 3);
            if (t < 0 || map_fertility(t) < 0.4f) continue;
            map_set_plant(t, PL_SUNFRUIT, 0.2f, 0);
            n++;
        }
        if (n) letter_add(LT_GOOD, "Sunfruit bloom", "Sunfruit bushes have sprouted nearby. In a few days they'll bear fruit that lifts the spirits.", t0, -1, LC_NONE);
        break;
    }
    case INC_GLIMMERHORN: {
        int tile = edge_spawn_tile(center);
        if (tile < 0) return;
        int n = rndr(1, 3);
        int lord = lord_create(LORD_VISIT, FAC_WILD, random_open_tile_near(center, 40) >= 0 ? random_open_tile_near(center, 40) : center);
        int first = -1;
        for (int i = 0; i < n; i++) {
            int idx = pawn_create(KND_ANIMAL, SPC_GLIMMERHORN, FAC_WILD);
            if (idx < 0) break;
            G->pawns[idx].lord = (int16_t)lord;
            pawn_spawn(idx, map_nearest_free(tile, 0, 4));
            if (first < 0) first = idx;
        }
        letter_add(LT_GOOD, "Glimmerhorns", "Rare glimmerhorns are passing through. Their horns and fur are worth a fortune, but they fight back hard. Hunting them is very dangerous.", tile, first, LC_NONE);
        break;
    }
    case INC_HERD: {
        int sp = local_species(0, 1);
        int tile = edge_spawn_tile(center);
        if (tile < 0) return;
        int dest = edge_spawn_tile(tile);
        int lord = lord_create(LORD_FLEE, FAC_WILD, dest);
        int n = rndr(6, 14);
        for (int i = 0; i < n; i++) {
            int idx = pawn_create(KND_ANIMAL, sp, FAC_WILD);
            if (idx < 0) break;
            G->pawns[idx].lord = (int16_t)lord;
            pawn_spawn(idx, map_nearest_free(tile, 0, 6));
        }
        G->lords[lord].exitTile = dest;
        letter_add(LT_NEUTRAL, tfmt("Migration: %s", SPECIES[sp].plural), tfmt("A herd of %d %s is migrating across the area. Good hunting, if you're quick.", n, SPECIES[sp].plural), tile, -1, LC_NONE);
        break;
    }
    case INC_SHIPCHUNK: {
        int t = random_open_tile_near(center, 20);
        if (t < 0) return;
        int n = rndr(1, 3), placed = 0;
        for (int k = 0; k < n; k++) {
            int u = random_open_tile_near(t, 5);
            if (u < 0) continue;
            if (bld_can_place(BD_SHIPCHUNK, TX(u), TY(u), 0, 0)) {
                bld_create(BD_SHIPCHUNK, 0, TX(u), TY(u), 0, BS_DONE, FAC_COUNT);
                mote_add(8, TX(u) + 1, TY(u) + 1, "", WHITE);
                placed++;
            }
        }
        if (placed) letter_add(LT_GOOD, "Orbital debris", "Chunks of a wrecked ship have fallen from orbit. Deconstruct them for steel and components.", t, -1, LC_NONE);
        break;
    }
    case INC_METEORITE: {
        int t = random_open_tile_near(center, 25);
        if (t < 0) return;
        static const int ores[] = {ORE_STEEL, ORE_SILVER, ORE_GOLD, ORE_DURAPLATE, ORE_URANIUM, ORE_JADE, ORE_COMPONENT};
        int ore = ores[rndi(7)];
        int x0 = TX(t), y0 = TY(t);
        for (int dy = -1; dy <= 1; dy++)
            for (int dx = -1; dx <= 1; dx++) {
                if (!INB(x0 + dx, y0 + dy)) continue;
                int u = IDX(x0 + dx, y0 + dy);
                if (G->bldAt[u] || G->itemAt[u] || pawn_at(u, -1) >= 0) continue;
                if (abs(dx) + abs(dy) == 2 && chance(0.4f)) continue;
                G->rock[u] = 1;
                G->ore[u] = (uint8_t)ore;
                G->rockHP[u] = 1800;
                map_kill_plant(u);
            }
        pathDirty = roomsDirty = 1;
        texDirty = 1;
        mote_add(6, x0 + 0.5f, y0 + 0.5f, "", WHITE);
        sfx_at(SFX_EXPLODE, x0 + 0.5f, y0 + 0.5f, 1);
        letter_add(LT_GOOD, "Meteorite", tfmt("A meteorite has landed nearby. It contains %s.", ORE_NAMES[ore]), t, -1, LC_NONE);
        break;
    }
    case INC_BLIGHT: {
        int n = 0;
        int N = G->W * G->H;
        for (int t = 0; t < N; t++)
            if (G->plant[t] && PLANTS[G->plant[t]].kind == PK_CROP && chance(0.25f)) { G->plantFlags[t] |= PF_BLIGHT; n++; }
        if (n) letter_add(LT_NEUTRAL, "Crop blight", "A blight has struck your crops. Cut the infected plants before it spreads.", -1, -1, LC_NONE);
        break;
    }
    case INC_SOLARFLARE:
        G->cond[CD_SOLARFLARE] = rndr(TICKS_DAY / 3, TICKS_DAY);
        letter_add(LT_NEUTRAL, "Solar flare", "A massive solar flare is disrupting all electrical devices. Nothing electrical will work until it passes.", -1, -1, LC_NONE);
        break;
    case INC_SHORTCIRCUIT: {
        int best = -1;
        for (int i = 0; i < MAXBLD; i++) {
            Bld *b = &G->blds[i];
            if (b->used && b->def == BD_BATTERY && b->state == BS_DONE && b->stored > 50) { best = i; break; }
        }
        if (best < 0) {
            for (int k = 0; k < 400; k++) {
                int t = rndi(G->W * G->H);
                if (G->conduit[t] == 1) { best = -2 - t; break; }
            }
        }
        if (best == -1) return;
        int t = best >= 0 ? IDX(G->blds[best].x, G->blds[best].y) : -2 - best;
        if (best >= 0) {
            for (int i = 0; i < MAXBLD; i++)
                if (G->blds[i].used && G->blds[i].def == BD_BATTERY && G->blds[i].net == G->blds[best].net) G->blds[i].stored = 0;
        }
        combat_explode(t, 2.2f, 8, DM_BURN, -1);
        letter_add(LT_THREAT, "Short circuit", "A power conduit shorted out and started a fire. The batteries on that grid were drained.", t, -1, LC_NONE);
        break;
    }
    case INC_HEATWAVE:
        G->cond[CD_HEATWAVE] = rndr(2 * TICKS_DAY, 5 * TICKS_DAY);
        letter_add(LT_NEUTRAL, "Heat wave", "A heat wave has arrived. Keep your colonists cool: build coolers, stay indoors and drink water. Heatstroke kills.", -1, -1, LC_NONE);
        break;
    case INC_COLDSNAP:
        G->cond[CD_COLDSNAP] = rndr(2 * TICKS_DAY, 5 * TICKS_DAY);
        letter_add(LT_NEUTRAL, "Cold snap", "A cold snap has hit. Temperatures will drop sharply. Crops may die and colonists need warm clothes and heated rooms.", -1, -1, LC_NONE);
        break;
    case INC_ASH:
        G->cond[CD_ASH] = rndr(3 * TICKS_DAY, 7 * TICKS_DAY);
        letter_add(LT_NEUTRAL, "Ash fallout", "Ash from a far-off eruption is falling from the sky. Anyone outdoors will slowly get sick, and plants will struggle. Stay under roofs.", -1, -1, LC_NONE);
        break;
    case INC_ECLIPSE:
        G->cond[CD_ECLIPSE] = rndr(TICKS_DAY / 2, TICKS_DAY);
        letter_add(LT_NEUTRAL, "Eclipse", "Something has passed in front of the sun. It will be dark for a while, and solar panels won't work.", -1, -1, LC_NONE);
        break;
    case INC_DREAD:
        G->cond[CD_DREAD] = rndr(TICKS_DAY, 2 * TICKS_DAY);
        letter_add(LT_NEUTRAL, "Dread pulse", "A low, maddening pulse is rolling in from somewhere distant. Everyone feels uneasy.", -1, -1, LC_NONE);
        break;
    case INC_FIRESTORM:
        G->weather = WX_FIRESTORM;
        G->weatherT = 0;
        G->weatherDur = TICKS_DAY / 3;
        G->weatherBlend = 0;
        letter_add(LT_THREAT, "Firestorm", "A dry lightning storm is rolling over the colony. Lightning will start fires. Keep firefighters ready.", -1, -1, LC_NONE);
        break;
    case INC_FLU:
    case INC_PLAGUE: {
        int n = rndr(1, 3), hit = 0;
        for (int k = 0; k < n; k++) {
            int c = pick_colonist();
            if (c < 0) break;
            Pawn *p = &G->pawns[c];
            int ty = inc == INC_FLU ? HD_FLU : HD_PLAGUE;
            if (pawn_find_hediff(p, ty) >= 0) continue;
            if (pawn_has_trait(p, TRT_HARDY) && chance(0.6f)) continue;
            pawn_add_hediff(p, ty, -1, 0.05f);
            hit++;
        }
        if (hit) letter_add(LT_NEUTRAL, inc == INC_FLU ? "Flu" : "Plague", inc == INC_FLU ? "The flu has hit the colony. Sick colonists should rest in bed and be treated daily." : "The plague is spreading through the colony. Without treatment it will be deadly. Get the sick into bed and tend them often.", -1, -1, LC_NONE);
        break;
    }
    }
}

static void story_pick_threat(void) {
    float pts = story_threat_points();
    int r = rndi(100);
    int inc;
    if (G->daysPassed < 12 && r < 70) inc = INC_RAID_PIRATE;
    else if (r < 40) inc = INC_RAID_PIRATE;
    else if (r < 55) inc = G->fac[FAC_TRIBE].hostile ? INC_RAID_TRIBE : INC_RAID_PIRATE;
    else if (r < 70) inc = INC_MANHUNTERS;
    else if (r < 82 && G->daysPassed > 25) inc = INC_RAID_MECH;
    else if (r < 90 && G->daysPassed > 18) inc = INC_DROPRAID;
    else inc = INC_RAID_PIRATE;
    if (!G->firstRaidDone) { inc = INC_RAID_PIRATE; pts = fminf(pts, 70); }
    incident_fire(inc, pts, 0);
}

static void story_pick_misc(void) {
    static const int good[] = {INC_WANDERER, INC_CARGO, INC_TRADER, INC_TRADER, INC_VISITORS, INC_SELFTAME, INC_CAPSULE, INC_FUGITIVE, INC_AURORA,
                               INC_CALMPULSE, INC_SUNFRUIT, INC_GLIMMERHORN, INC_HERD, INC_HERD, INC_SHIPCHUNK, INC_METEORITE, INC_CARGO};
    static const int bad[] = {INC_MADANIMAL, INC_BLIGHT, INC_SOLARFLARE, INC_SHORTCIRCUIT, INC_ECLIPSE, INC_DREAD, INC_FLU, INC_FIRESTORM};
    int inc;
    if (chance(G->difficulty == 0 ? 0.25f : 0.38f)) {
        inc = bad[rndi(8)];
        if (inc == INC_FIRESTORM && G->biome != BIO_DESERT && G->biome != BIO_ARID && chance(0.7f)) inc = INC_ECLIPSE;
        if (inc == INC_FLU && chance(0.25f) && G->daysPassed > 20) inc = INC_PLAGUE;
    } else inc = good[rndi(17)];
    if (inc == INC_FUGITIVE && G->difficulty == 0) inc = INC_WANDERER;
    if (inc == INC_ASH && G->difficulty < 2) return;
    incident_fire(inc, story_threat_points(), 0);
}

void story_init(void) {
    G->threatTimer = rnd_range(4.5f, 7.0f) * TICKS_DAY;
    if (G->storyteller == STY_PIA) G->threatTimer *= 1.6f;
    if (G->storyteller == STY_RORY) G->threatTimer = rnd_range(2.5f, 9.0f) * TICKS_DAY;
    G->miscTimer = rnd_range(0.8f, 1.6f) * TICKS_DAY;
    G->bigTimer = rnd_range(8, 14) * TICKS_DAY;
    G->storyAdapt = 1;
    G->tradeLord = -1;
}

void story_tick(void) {
    if (G->tick % 60) return;
    for (int c = 0; c < CD_COUNT; c++) {
        if (G->cond[c] > 0) {
            G->cond[c] -= 60;
            if (G->cond[c] <= 0) {
                G->cond[c] = 0;
                message_add(tfmt("The %s has ended.", COND_NAMES[c]), (Color){200, 200, 200, 255});
                if (c == CD_SOLARFLARE) powerDirty = 1;
            }
        }
    }
    int day = (int)(G->tick / TICKS_DAY);
    if (day != G->daysPassed) {
        G->daysPassed = day;
        colony_wealth();
        int col = 0;
        for (int i = 0; i < MAXPAWN; i++)
            if (pawn_is_colonist(&G->pawns[i])) col++;
        if (col <= 1 && G->storyAdapt > 0.6f) G->storyAdapt -= 0.05f;
        else if (G->storyAdapt < 1.2f) G->storyAdapt += 0.01f;
    }
    if (G->tick % 2500 == 0) colony_wealth();
    if (G->tick % 30000 == 1200) {
        int wild = 0;
        for (int i = 0; i < MAXPAWN; i++) {
            Pawn *q = &G->pawns[i];
            if (q->used && !q->dead && q->kind == KND_ANIMAL && q->faction == FAC_WILD) wild++;
        }
        int want = G->W * G->H / 1400 + 8;
        if (wild < want * 0.75f && G->W > 0) map_spawn_wildlife(1 + rndi(2));
    }
    G->threatTimer -= 60;
    G->miscTimer -= 60;
    G->bigTimer -= 60;
    int anyCol = 0;
    for (int i = 0; i < MAXPAWN; i++)
        if (pawn_is_colonist(&G->pawns[i])) { anyCol = 1; break; }
    if (!anyCol) {
        if (!G->colonyLostTick) {
            G->colonyLostTick = (int)G->tick;
            letter_add(LT_DEATH, "Colony lost", "Everyone in the colony is gone.\n\nThe land is quiet now. Maybe someone else will wander by and try again.", -1, -1, LC_NONE);
        } else if ((int)G->tick - G->colonyLostTick > TICKS_DAY * 2) {
            G->colonyLostTick = (int)G->tick;
            incident_fire(INC_WANDERER, 0, 1);
        }
        return;
    }
    G->colonyLostTick = 0;
    if (G->threatTimer <= 0) {
        if (G->difficulty > 0) story_pick_threat();
        float base = G->storyteller == STY_PIA ? rnd_range(7, 11) : G->storyteller == STY_RORY ? rnd_range(1.0f, 9.0f) : rnd_range(3.8f, 6.2f);
        G->threatTimer = base * TICKS_DAY;
    }
    if (G->miscTimer <= 0) {
        story_pick_misc();
        G->miscTimer = (G->storyteller == STY_RORY ? rnd_range(0.4f, 2.6f) : rnd_range(1.0f, 2.2f)) * TICKS_DAY;
    }
    if (G->bigTimer <= 0) {
        int s = season_of(G->tick);
        int inc;
        if (s == 1 && chance(0.6f)) inc = INC_HEATWAVE;
        else if (s == 3 && chance(0.6f)) inc = INC_COLDSNAP;
        else inc = chance(0.5f) ? INC_ASH : (chance(0.5f) ? INC_HEATWAVE : INC_COLDSNAP);
        if (G->difficulty <= 1 && inc == INC_ASH) inc = INC_AURORA;
        incident_fire(inc, 0, 0);
        G->bigTimer = rnd_range(9, 16) * TICKS_DAY;
    }
}

void letter_add(int type, const char *title, const char *text, int tile, int pawn, int choice) {
    if (G->nletters >= MAXLETTER) {
        int drop = 0;
        for (int i = 0; i < G->nletters; i++)
            if (G->letters[i].read) { drop = i; break; }
        for (int i = drop; i < G->nletters - 1; i++) G->letters[i] = G->letters[i + 1];
        G->nletters--;
    }
    Letter *L = &G->letters[G->nletters++];
    memset(L, 0, sizeof *L);
    L->used = 1;
    L->type = (uint8_t)type;
    L->choice = (uint8_t)choice;
    str_copy(L->title, title, sizeof L->title);
    str_copy(L->text, text, sizeof L->text);
    L->tile = tile;
    L->pawn = pawn;
    L->tick = (int)G->tick;
    sfx_play(type == LT_THREAT || type == LT_DEATH ? SFX_LETTER_BAD : type == LT_GOOD ? SFX_LETTER_GOOD : SFX_LETTER_NEUTRAL, 0.8f, 1);
    if ((type == LT_THREAT) && G->speed > 1) G->speed = 1;
}

void letter_resolve_fugitive(int li, int accept) {
    Letter *L = &G->letters[li];
    if (L->choice != LC_FUGITIVE || L->pawn < 0) return;
    Pawn *p = &G->pawns[L->pawn];
    L->choice = LC_NONE;
    if (!accept) { p->used = 0; return; }
    p->dead = 0;
    int center = colony_center();
    int tile = edge_spawn_tile(center);
    if (tile < 0) { p->used = 0; return; }
    pawn_recruit(p);
    give_apparel(p, IT_SHIRT, ST_CLOTH, QL_NORMAL);
    give_apparel(p, IT_PANTS, ST_CLOTH, QL_NORMAL);
    pawn_spawn(L->pawn, tile);
    float pts = (float)(L->extra > 40 ? L->extra : 60);
    spawn_raid(FAC_PIRATE, pts, 0);
}

typedef struct { char text[80]; Color col; int tile; char tip[200]; } Alert;
static Alert ALERTS[24];
static int nAlerts;

int alerts_count(void) { return nAlerts; }
const char *alert_text(int i, Color *c, int *tile, char *tip, int tipN) {
    if (c) *c = ALERTS[i].col;
    if (tile) *tile = ALERTS[i].tile;
    if (tip) str_copy(tip, ALERTS[i].tip, tipN);
    return ALERTS[i].text;
}

static void alert(const char *t, Color c, int tile, const char *tip) {
    if (nAlerts >= 24) return;
    Alert *A = &ALERTS[nAlerts++];
    str_copy(A->text, t, 80);
    A->col = c;
    A->tile = tile;
    str_copy(A->tip, tip, 200);
}

void alerts_update(void) {
    nAlerts = 0;
    Color red = {255, 110, 100, 255}, yel = {240, 210, 120, 255}, wht = {220, 220, 220, 255};
    int col = 0, noBed = 0, idle = 0, idleT = -1, rescue = 0, rescueT = -1, tend = 0, tendT = -1, starving = 0, minor = 0, major = 0, extreme = 0, brkT = -1;
    int hypo = 0, hypoT = -1, cold = 0;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!pawn_is_colonist(p)) continue;
        col++;
        int t = pawn_tile(p);
        if (p->bed < 0 || !G->blds[p->bed].used) noBed++;
        if (p->idleT > 20 && !p->drafted && p->job.type != JB_SLEEP) { idle++; idleT = t; }
        if (p->downed && !pawn_in_bed(p)) { rescue++; rescueT = t; }
        if (pawn_needs_tend(p)) { tend++; tendT = t; }
        if (p->food <= 0) starving++;
        if (!p->mental) {
            if (p->mood < pawn_break_threshold(p, 2)) { extreme++; brkT = t; }
            else if (p->mood < pawn_break_threshold(p, 1)) { major++; brkT = t; }
            else if (p->mood < pawn_break_threshold(p, 0)) { minor++; brkT = t; }
        }
        int h1 = pawn_find_hediff(p, HD_HYPOTHERMIA), h2 = pawn_find_hediff(p, HD_HEATSTROKE);
        if ((h1 >= 0 && p->hd[h1].sev > 0.04f) || (h2 >= 0 && p->hd[h2].sev > 0.04f)) { hypo++; hypoT = t; }
        if (G->outdoorTemp < pawn_temp_min(p) - 8) cold++;
    }
    int enemies = 0, enemyT = -1;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!p->used || p->dead || p->downed || p->prisoner) continue;
        if ((p->faction != FAC_PLAYER && p->faction != FAC_WILD && G->fac[p->faction].hostile) || p->mental == MS_MANHUNTER) {
            if (G->fog[pawn_tile(p)]) continue;
            enemies++;
            enemyT = pawn_tile(p);
        }
    }
    if (enemies) alert(tfmt("Enemies: %d", enemies), red, enemyT, "Hostiles are on the map. Draft your colonists (R) and fight from cover.");
    if (extreme) alert(tfmt("Extreme break risk: %d", extreme), red, brkT, "Someone is about to snap. Their mood is critically low. Check their Needs tab to see why.");
    if (major) alert(tfmt("Major break risk: %d", major), red, brkT, "A colonist's mood is very low and they may have a mental break.");
    if (minor) alert(tfmt("Minor break risk: %d", minor), yel, brkT, "A colonist's mood is low. They may have a minor mental break.");
    if (rescue) alert(tfmt("Colonist needs rescue: %d", rescue), red, rescueT, "A colonist is downed and needs to be carried to a bed. Make sure someone has Doctor work enabled.");
    if (starving) alert("Starvation", red, -1, "Colonists are starving. Get food now: hunt, harvest, or cook.");
    if (hypo) alert(tfmt("%s risk", G->outdoorTemp < 10 ? "Hypothermia" : "Heatstroke"), red, hypoT, "A colonist is dangerously cold or hot. Get them indoors to a heated or cooled room, and get warm clothes.");
    if (tend) alert(tfmt("Needs treatment: %d", tend), yel, tendT, "Someone has untended wounds or illness. They need a doctor and medicine.");
    int fires = 0, fireT = -1;
    for (int k = 0; k < map_fire_count(); k++)
        if (G->area[map_fire_tile(k)] & AREA_HOME) { fires++; fireT = map_fire_tile(k); }
    if (fires) alert("Fire in home area", red, fireT, "There is a fire in the home area. Colonists with Firefight enabled will put it out.");
    int cook = 0, bench = 0;
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE) continue;
        if (b->def == BD_CAMPFIRE || b->def == BD_STOVE_FUEL || b->def == BD_STOVE_ELEC) cook = 1;
        if (b->def == BD_RESEARCH || b->def == BD_RESEARCH_HI) bench = 1;
    }
    float foodDays = col ? count_food() / (col * 1.6f) : 99;
    if (col && foodDays < 4 && G->daysPassed >= 1) alert(tfmt("Low food: %.1f days", foodDays), yel, -1, "Your stored food will run out soon. Hunt, harvest, sow more crops, or buy food from traders.");
    if (!cook && col && G->tick > TICKS_DAY / 8) alert("Need meal source", yel, -1, "Build a campfire or a stove (Architect > Production) and add a bill to cook meals. Raw food makes colonists unhappy.");
    if (noBed && G->tick > TICKS_DAY / 4) alert(tfmt("Need beds: %d", noBed), yel, -1, "Some colonists don't have a bed. Sleeping on the ground hurts their mood. Build beds (Architect > Furniture).");
    if (bench && G->curResearch < 0) alert("No research project", wht, -1, "Pick a project in the Research tab so your researchers have something to work on.");
    if (idle) alert(tfmt("Idle colonist: %d", idle), wht, idleT, "A colonist has nothing to do. Give them work: zones, construction, bills, or check their work priorities.");
    if (cold && season_of(G->tick + TICKS_DAY * 5) == 3) alert("Need warm clothes", yel, -1, "Winter is coming and some colonists aren't dressed for it. Make parkas and tuques at a tailoring bench.");
    int noPower = 0, noPowT = -1, noFuel = 0, noFuelT = -1;
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE || b->faction != FAC_PLAYER) continue;
        if ((BLDS[b->def].flags & BF_POWERUSE) && b->powerOn && !b->powered && G->cond[CD_SOLARFLARE] <= 0) { noPower++; noPowT = IDX(b->x, b->y); }
        if ((BLDS[b->def].flags & BF_FUEL) && b->fuel <= 0 && b->def != BD_PCOOLER) { noFuel++; noFuelT = IDX(b->x, b->y); }
    }
    if (noPower) alert(tfmt("Unpowered: %d", noPower), wht, noPowT, "Some buildings need power. Connect them to a generator with power conduits, or build more generators and batteries.");
    if (noFuel) alert(tfmt("Out of fuel: %d", noFuel), wht, noFuelT, "Some buildings need wood to work. Haulers refuel them automatically if wood is available.");
}
