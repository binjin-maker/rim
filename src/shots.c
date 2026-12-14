#include "ui.h"
#include <time.h>

extern char shotPath[256];
extern int inspTab, archCat;
void game_tick(void);

static void frames(int n) {
    for (int i = 0; i < n; i++) {
        float dt = 1.0f / 60;
        realTime += dt;
        SW = GetScreenWidth();
        SH = GetScreenHeight();
        UIS = SV.uiScale;
        game_frame(dt);
    }
}

static void shot(const char *name) {
    snprintf(shotPath, sizeof shotPath, "shots/%s.png", name);
    frames(1);
    printf("shot %s\n", name);
    fflush(stdout);
}

static void sim(int ticks) {
    double t0 = GetTime();
    for (int i = 0; i < ticks; i++) game_tick();
    double dt = GetTime() - t0;
    render_settle();
    printf("sim %d ticks in %.2fs (%.3f ms/tick) day %d hour %d\n", ticks, dt, dt * 1000 / ticks, (int)(G->tick / TICKS_DAY), hour_of(G->tick));
    fflush(stdout);
}

int best_food(Pawn *eater, Pawn *fetcher, int binge, int roomOnly);
static void food_debug(void) {
    int n = 0;
    for (int i = 0; i < MAXITEM; i++) {
        Item *it = &G->items[i];
        if (!it->used || !(ITEMS[it->def].flags & IF_HUMANEDIBLE)) continue;
        if (n++ < 8) printf("   food item %d %s x%d tile %d holder %d resv %d forb %d fog %d inBld %d\n", i, ITEMS[it->def].name, it->count, it->tile, it->holder, it->resv, it->forbidden, it->tile >= 0 ? G->fog[it->tile] : -1, it->inBld);
    }
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!pawn_is_colonist(p)) continue;
        int f = best_food(p, p, 0, 0);
        printf("   %s best_food %d reach %d area %d\n", pawn_name(p), f, f >= 0 ? map_reachable(pawn_tile(p), G->items[f].tile) : -1, p->areaMask);
    }
}
static void grow_debug(void) {
    int N = G->W * G->H, n = 0, pl = 0, want = 0, resv = 0, fert = 0, cold = 0;
    for (int t = 0; t < N; t++) {
        int z = G->zone[t];
        if (z <= 0 || G->zones[z - 1].type != ZN_GROW) continue;
        n++;
        if (G->plant[t]) pl++;
        if (G->plant[t] == G->zones[z - 1].plant) want++;
        if (G->resv[t]) resv++;
        if (map_fertility(t) < 0.3f) fert++;
        if (map_temp(t) < 1) cold++;
    }
    printf("   grow zone: cells %d planted %d target %d resv %d lowfert %d cold %d\n", n, pl, want, resv, fert, cold);
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (pawn_is_colonist(p)) printf("   %s pri grow %d plantcut %d noWork %x skillPlants %d\n", pawn_name(p), p->pri[WK_GROW], p->pri[WK_PLANTCUT], p->noWork, p->skill[SK_PLANTS]);
    }
}
static void report(void) {
    grow_debug();
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!pawn_is_colonist(p)) continue;
        printf("  %-10s food %.2f rest %.2f joy %.2f mood %.2f job %2d  %s\n", pawn_name(p), p->food, p->rest, p->joy, p->mood, p->job.type, pawn_activity(p));
    }
    int bp = 0, done = 0;
    for (int b = 0; b < MAXBLD; b++)
        if (G->blds[b].used && G->blds[b].faction == FAC_PLAYER) {
            if (G->blds[b].state == BS_DONE) done++;
            else bp++;
        }
    int rb = 0, ru = 0;
    for (int t = 0; t < G->W * G->H; t++)
        if (G->roof[t] == ROOF_BUILT) { rb++; if (!map_roof_supported(t)) ru++; }
    printf("  buildings done %d pending %d, items wealth %d, letters %d, roofs %d unsupported %d\n", done, bp, G->wealthItems, G->nletters, rb, ru);
    static int seenL;
    for (; seenL < G->nletters; seenL++) printf("  LETTER: %s -- %.120s\n", G->letters[seenL].title, G->letters[seenL].text);
    static int seenLog;
    (void)seenLog;
    for (int i = G->nlog - 1; i >= 0; i--) if (G->logTick[i] > (int)G->tick - 60000) printf("  log: %s\n", G->logText[i]);
    fflush(stdout);
}

static int place(int def, int stuff, int x, int y, int rot) {
    if (!bld_can_place(def, x, y, rot, 1)) return -1;
    return bld_create(def, stuff, x, y, rot, BS_BLUEPRINT, FAC_PLAYER);
}

static void zone_rect(int type, int x0, int y0, int w, int h) {
    int z = zone_create(type);
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++) {
            if (!INB(x, y)) continue;
            int t = IDX(x, y);
            if (G->rock[t] || G->bldAt[t] || G->terrain[t] == TR_DEEP || G->terrain[t] == TR_SHALLOW) continue;
            if (type == ZN_GROW && map_fertility(t) < 0.5f) continue;
            G->zone[t] = (uint8_t)(z + 1);
            G->zones[z].cells++;
        }
    things_store_dirty();
}

static int clear_area(int x0, int y0, int w, int h) {
    int bad = 0;
    for (int y = y0; y < y0 + h; y++)
        for (int x = x0; x < x0 + w; x++) {
            if (!INB(x, y)) return 99999;
            int t = IDX(x, y);
            if (G->rock[t] || G->terrain[t] == TR_DEEP || G->terrain[t] == TR_SHALLOW || G->terrain[t] == TR_MARSH || G->bldAt[t]) bad++;
            if (G->plant[t] && PLANTS[G->plant[t]].kind == PK_TREE) bad++;
        }
    return bad;
}

static void setup_colony(void) {
    int sx = TX(G->startTile), sy = TY(G->startTile);
    int bx = sx + 4, by = sy - 3, best = 1 << 30;
    for (int dy = -12; dy <= 12; dy += 2)
        for (int dx = -12; dx <= 12; dx += 2) {
            int c = clear_area(sx + dx, sy + dy, 9, 7);
            int d = abs(dx) + abs(dy);
            if (c * 10 + d < best) { best = c * 10 + d; bx = sx + dx; by = sy + dy; }
        }
    printf("room at %d,%d (start %d,%d) badness %d\n", bx, by, sx, sy, best);
    for (int x = bx; x < bx + 9; x++) {
        place(BD_WALL, ST_WOOD, x, by, 0);
        place(BD_WALL, ST_WOOD, x, by + 6, 0);
    }
    for (int y = by + 1; y < by + 6; y++) {
        place(BD_WALL, ST_WOOD, bx, y, 0);
        if (y != by + 3) place(BD_WALL, ST_WOOD, bx + 8, y, 0);
    }
    place(BD_DOOR, ST_WOOD, bx + 8, by + 3, 0);
    for (int k = 0; k < 3; k++) place(BD_BED, ST_WOOD, bx + 1 + k * 2, by + 1, 0);
    place(BD_TORCH, 0, bx + 7, by + 1, 0);
    int c = place(BD_CAMPFIRE, 0, bx + 11, by + 3, 0);
    if (c >= 0) bill_create(c, RC_MEAL_SIMPLE);
    int bs = place(BD_BUTCHERSPOT, 0, bx + 11, by + 6, 0);
    if (bs >= 0) bill_create(bs, RC_BUTCHER);
    place(BD_RESEARCH, ST_WOOD, bx + 1, by + 8, 0);
    zone_rect(ZN_STOCK, bx + 10, by - 4, 6, 4);
    zone_rect(ZN_GROW, bx - 8, by + 9, 7, 6);
    G->curResearch = RS_STONECUT;
    int hunted = 0;
    for (int i = 0; i < MAXPAWN && hunted < 3; i++) {
        Pawn *q = &G->pawns[i];
        if (q->used && !q->dead && q->kind == KND_ANIMAL && q->faction == FAC_WILD && SPECIES[q->species].manhunt < 0.15f && !G->fog[pawn_tile(q)]) {
            q->pdesig = PD_HUNT;
            hunted++;
        }
    }
    {
        int N2 = G->W * G->H;
        for (int t = 0; t < N2; t++)
            if (G->plant[t] == PL_BERRY && dist_t(t, G->startTile) < 30) G->plantFlags[t] |= PF_HARVEST;
    }
    int N = G->W * G->H, trees = 0;
    for (int t = 0; t < N && trees < 12; t++)
        if (G->plant[t] && PLANTS[G->plant[t]].kind == PK_TREE && dist_t(t, G->startTile) < 18) {
            G->plantFlags[t] |= PF_CUT;
            trees++;
        }
    work_invalidate();
}

static int first_colonist(void) {
    for (int i = 0; i < MAXPAWN; i++)
        if (pawn_is_colonist(&G->pawns[i])) return i;
    return -1;
}

void shots_run(void) {
    SV.volMaster = 0;
    system("mkdir -p shots");
    frames(30);
    shot("01_title");
    screen = SCR_STORY;
    frames(2);
    shot("02_story");
    screen = SCR_SITE;
    newSeed = 12345;
    frames(40);
    shot("03_site");
    newScenario = SCN_CRASH;
    nNewColonists = 3;
    G->scenario = newScenario;
    for (int i = 0; i < 3; i++) {
        memset(&NEWCOLONISTS[i], 0, sizeof(Pawn));
        NEWCOLONISTS[i].kind = KND_HUMAN;
        pawn_generate_human(&NEWCOLONISTS[i], FAC_PLAYER, 18, 50);
    }
    screen = SCR_CHARS;
    frames(2);
    shot("04_chars");
    newBiome = BIO_TEMPERATE;
    newMapSize = 1;
    newSeed = 777;
    newSeason = 0;
    game_new();
    frames(3);
    shot("05_start");
    openDialog = DLG_NONE;
    for (int i = 0; i < G->nletters; i++) G->letters[i].read = 2;
    setup_colony();
    frames(2);
    shot("06_blueprints");
    sim(2500 * 4);
    report();
    sim(2500 * 6);
    report();
    CAM.target = (Vector2){TX(G->startTile) + 6.0f, TY(G->startTile) + 1.0f};
    CAM.zoom = 52;
    shot("07_midday");
    int c = first_colonist();
    if (c >= 0) {
        CAM.target = (Vector2){G->pawns[c].fx, G->pawns[c].fy};
        CAM.zoom = 120;
        shot("07b_closeup");
        CAM.zoom = 52;
        CAM.target = (Vector2){TX(G->startTile) + 6.0f, TY(G->startTile) + 1.0f};
        ui_select_pawn(c);
        inspTab = 0;
        frames(2);
        shot("08_bio");
        inspTab = 1;
        shot("09_health");
        inspTab = 2;
        shot("10_needs");
        inspTab = -1;
    }
    ui_clear_selection();
    openTab = TAB_ARCH;
    archCat = AC_FURNITURE;
    frames(2);
    shot("11_architect");
    openTab = TAB_WORK;
    shot("12_work");
    openTab = TAB_RESEARCH;
    shot("13_research");
    openTab = TAB_NONE;
    {
        int camp = -1, stock = -1;
        for (int i = 0; i < MAXBLD; i++)
            if (G->blds[i].used && G->blds[i].def == BD_CAMPFIRE) camp = i;
        for (int z = 0; z < MAXZONE; z++)
            if (G->zones[z].used && G->zones[z].type == ZN_STOCK) stock = z;
        if (camp >= 0) {
            ui_clear_selection();
            selBld = camp;
            ui_open_dialog(DLG_BILLS, camp, 0);
            frames(2);
            shot("13b_bills");
            openDialog = DLG_NONE;
        }
        if (stock >= 0) {
            ui_clear_selection();
            selZone = stock;
            ui_open_dialog(DLG_STORAGE, stock, 0);
            frames(2);
            shot("13c_storage");
            openDialog = DLG_NONE;
        }
        ui_clear_selection();
        ui_open_dialog(DLG_LETTER, 0, 0);
        frames(2);
        shot("13d_letter");
        openDialog = DLG_NONE;
        toolMode = TOOL_BUILD;
        toolArg = BD_BED;
        toolArg2 = ST_WOOD;
        toolRot = 1;
        Vector2 sp = GetWorldToScreen2D((Vector2){TX(G->startTile) + 10.5f, TY(G->startTile) + 5.5f}, CAM);
        SetMousePosition((int)sp.x, (int)sp.y);
        frames(3);
        shot("13e_ghost");
        toolMode = TOOL_NONE;
        incident_fire(8, 0, 1);
        sim(600);
        if (G->tradeLord >= 0) {
            ui_open_trade();
            frames(2);
            shot("13f_trade");
            openDialog = DLG_NONE;
        }
        G->devMode = 1;
        frames(2);
        shot("13g_dev");
        G->devMode = 0;
        openTab = TAB_HISTORY;
        frames(2);
        shot("13h_history");
        openTab = TAB_NONE;
        SetMousePosition(SW / 2, SH / 2);
    }
    sim(2500 * 14);
    report();
    CAM.zoom = 40;
    shot("14_day2");
    while (hour_of(G->tick) != 22) game_tick();
    shot("15_night");
    sim(2500 * 30);
    report();
    while (hour_of(G->tick) != 13) game_tick();
    CAM.zoom = 30;
    shot("16_day4");
    incident_fire(0, 260, 1);
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (pawn_is_colonist(p)) { p->drafted = 1; ai_interrupt(p); }
    }
    for (int k = 0; k < 60; k++) {
        sim(600);
        int enemies = 0;
        for (int i = 0; i < MAXPAWN; i++) {
            Pawn *p = &G->pawns[i];
            if (p->used && !p->dead && p->faction == FAC_PIRATE && !p->downed && !p->prisoner) enemies++;
        }
        if (k % 5 == 0) printf("raid step %d enemies %d\n", k, enemies);
        int col = first_colonist();
        if (col >= 0 && enemies) {
            for (int i = 0; i < MAXPAWN; i++) {
                Pawn *p = &G->pawns[i];
                if (p->used && !p->dead && p->faction == FAC_PIRATE && !p->downed) {
                    float d = dist_t(pawn_tile(p), pawn_tile(&G->pawns[col]));
                    if (d < 22) {
                        CAM.target = (Vector2){(p->fx + G->pawns[col].fx) * 0.5f, (p->fy + G->pawns[col].fy) * 0.5f};
                        CAM.zoom = 36;
                        shot("17_raid");
                        k = 1000;
                        break;
                    }
                }
            }
        }
    }
    sim(2500 * 20);
    report();
    CAM.target = (Vector2){TX(G->startTile) + 6.0f, TY(G->startTile) + 1.0f};
    shot("18_after");
    if (save_game(3)) printf("saved ok\n");
    if (load_game(3)) printf("loaded ok\n");
    frames(2);
    shot("19_loaded");
    sim(2500 * 4);
    report();
    for (int d = 0; d < 20; d++) {
        sim(TICKS_DAY);
        report();
    }
    shot("20_late");
}

void stress_run(void) {
    SV.volMaster = 0;
    system("mkdir -p shots");
    static const int scn[3] = {SCN_CRASH, SCN_TRIBE, SCN_RICH};
    for (int b = 0; b < BIO_COUNT; b++) {
        newBiome = b;
        newScenario = scn[b % 3];
        newMapSize = 2;
        newSeed = 1000 + b * 77;
        newSeason = b % 4;
        newDifficulty = 3;
        G->scenario = newScenario;
        nNewColonists = newScenario == SCN_CRASH ? 3 : newScenario == SCN_TRIBE ? 5 : 1;
        for (int i = 0; i < nNewColonists; i++) {
            memset(&NEWCOLONISTS[i], 0, sizeof(Pawn));
            NEWCOLONISTS[i].kind = KND_HUMAN;
            pawn_generate_human(&NEWCOLONISTS[i], FAC_PLAYER, 18, 50);
        }
        double t0 = GetTime();
        game_new();
        printf("biome %s: generated in %.2fs\n", BIOMES[b].name, GetTime() - t0);
        fflush(stdout);
        openDialog = DLG_NONE;
        setup_colony();
        for (int d = 0; d < 12; d++) {
            extern long pathExpandTotal;
            pathExpandTotal = 0;
            double t1 = GetTime();
            for (int k = 0; k < TICKS_DAY; k++) game_tick();
            int col = 0, pawns = 0, items = 0;
            for (int i = 0; i < MAXPAWN; i++) {
                if (pawn_is_colonist(&G->pawns[i])) col++;
                if (G->pawns[i].used && !G->pawns[i].dead) pawns++;
            }
            for (int i = 0; i < MAXITEM; i++) items += G->items[i].used;
            printf("  day %2d: %.3f ms/tick, path exp/tick %ld, colonists %d pawns %d items %d letters %d temp %.0f weather %s\n", d + 1, (GetTime() - t1) * 1000 / TICKS_DAY, pathExpandTotal / TICKS_DAY, col, pawns, items, G->nletters,
                   G->outdoorTemp, WEATHER_NAMES[G->weather]);
            fflush(stdout);
        }
        CAM.target = (Vector2){TX(G->startTile) + 0.5f, TY(G->startTile) + 0.5f};
        CAM.zoom = 34;
        char nm[64];
        snprintf(nm, sizeof nm, "stress_%d", b);
        double tr = GetTime();
        frames(5);
        printf("  render 5 frames %.1f ms/frame\n", (GetTime() - tr) * 200);
        shot(nm);
        for (int i = 0; i < G->nletters; i++) printf("   L: %s%s%.60s\n", G->letters[i].title, strncmp(G->letters[i].title, "Death", 5) ? "" : " -- ", strncmp(G->letters[i].title, "Death", 5) ? "" : G->letters[i].text);
    }
}
