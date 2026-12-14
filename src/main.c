#include "game.h"
#include "rlgl.h"

Game *G;
int SW = 1600, SH = 900;
float UIS = 1;
int devTyped;
int screen = SCR_TITLE;
float realTime;
int simTicksThisFrame;
Settings SV = {0.8f, 0.6f, 0.8f, 1.0f, 0, 1, 0, 0, 0};
Camera2D CAM;
Pawn NEWCOLONISTS[8];
int nNewColonists;
int newStoryteller = STY_CASSIA, newDifficulty = 2, newBiome = BIO_TEMPERATE, newMapSize = 1, newScenario = SCN_CRASH, newSeason = 0;
char newColonyName[32] = "New Haven";
int newSeed = 1;
int quitRequested;
float simLoad;
char shotPath[256];

static const char VERSION_MARK[] = "FSVERSION:" GAME_VERSION ":END";
static const char *volatile vmark = VERSION_MARK;
const char *upd_local_version(void) { return vmark[0] ? GAME_VERSION : "0"; }

#if defined(_WIN32)
#define MN_RSEC ".section .rdata,\"dr\"\n"
#else
#define MN_RSEC ".section .rodata\n"
#endif
__asm__(MN_RSEC ".balign 16\n.globl res_icon\nres_icon:\n.incbin \"res/icon64.png\"\n.globl res_icon_end\nres_icon_end:\n.byte 0\n.text\n");
extern const unsigned char res_icon[], res_icon_end[];

static double tickAcc;
static float itemsTimer;

void game_title_map(void) {
    memset(G, 0, sizeof *G);
    G->magic = SAVE_MAGIC;
    G->tick = (int64_t)(TICKS_DAY * 0.42f) + TICKS_DAY * 20;
    G->storyteller = STY_CASSIA;
    G->difficulty = 2;
    str_copy(G->colonyName, "Farstead", 32);
    rnd_seed(4242);
    faction_init();
    map_generate(BIO_TEMPERATE, 110, 72, 917);
    int N = G->W * G->H;
    for (int t = 0; t < N; t++) G->fog[t] = 0;
    G->startTile = IDX(G->W / 2, G->H / 2);
    pathDirty = roomsDirty = powerDirty = lightDirty = texDirty = 1;
    map_tick();
    G->weather = WX_CLEAR;
    G->curResearch = -1;
}

static void items_tick(int dt) {
    for (int i = 0; i < itemsHigh; i++) {
        Item *it = &G->items[i];
        if (!it->used) continue;
        const ItemDef *d = &ITEMS[it->def];
        int t = it->tile;
        if (t < 0 && !(it->def == IT_CORPSE && it->holder >= 0)) continue;
        if (t < 0) t = pawn_tile(&G->pawns[it->holder]);
        if (d->rotDays > 0) {
            float temp = map_temp(t);
            float rate = temp <= 0 ? 0 : temp < 10 ? temp / 10.0f : 1;
            it->rot += dt * rate;
            if (it->def == IT_CORPSE) {
                if (it->rot > 25.0f * TICKS_DAY && it->holder < 0 && it->resv == 0) item_destroy(i);
                continue;
            }
            if (it->rot >= d->rotDays * TICKS_DAY && it->resv == 0 && it->holder < 0 && it->inBld < 0) {
                if (it->tile >= 0 && !G->fog[it->tile]) map_add_filth(it->tile, 1, 20);
                item_destroy(i);
                continue;
            }
        }
        if (it->tile >= 0 && !G->roof[it->tile] && it->def != IT_CORPSE) {
            int c = d->cat;
            if (c == IC_APPAREL || c == IC_RANGED || c == IC_MELEE || c == IC_TEXTILE || c == IC_MEDICINE || c == IC_ART) {
                int b = G->bldAt[it->tile] - 1;
                if (b >= 0 && (BLDS[G->blds[b].def].flags & BF_STORAGE)) continue;
                if (rndf() < dt / (float)(TICKS_DAY * 1.6f)) {
                    it->hp -= 1;
                    if (it->hp <= 0) item_destroy(i);
                }
            }
        }
    }
}

void game_tick(void) {
    G->tick++;
    map_tick();
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (p->used && !p->dead) pawn_tick(p);
    }
    proj_tick();
    for (int i = 0; i < bldsHigh; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || b->state != BS_DONE || !(BLDS[b->def].flags & BF_DOOR)) continue;
        if (b->openT > 0) {
            b->openT--;
            b->open = fminf(1, b->open + (b->def == BD_AUTODOOR && b->powered ? 0.25f : 0.09f));
        } else if (b->holdOpen) b->open = fminf(1, b->open + 0.09f);
        else if (b->open > 0) {
            if (pawn_at(IDX(b->x, b->y), -1) >= 0) b->openT = 8;
            else {
                b->open = fmaxf(0, b->open - 0.07f);
                if (b->open <= 0) lightDirty = 1;
            }
        }
    }
    if (G->tick % 2 == 0)
        for (int i = 0; i < bldsHigh; i++) {
            Bld *b = &G->blds[i];
            if (b->used && b->def == BD_TURRET && b->state == BS_DONE) turret_tick(b);
        }
    lord_tick();
    story_tick();
    if (G->tick % 250 == 31) items_tick(250);
    if (G->tick % 250 == 113)
        for (int i = 0; i < bldsHigh; i++) {
            Bld *b = &G->blds[i];
            if (!b->used || b->state != BS_DONE || !(BLDS[b->def].flags & BF_FUEL) || b->fuel <= 0) continue;
            int burn = b->def == BD_TORCH || b->def == BD_CAMPFIRE || b->def == BD_PCOOLER || (b->def == BD_GEN_WOOD && b->powerOn);
            if (!burn) continue;
            b->fuel -= BLDS[b->def].fuelRate * 250.0f / TICKS_DAY;
            if (b->fuel <= 0) {
                b->fuel = 0;
                lightDirty = powerDirty = 1;
            }
        }
    if (G->tick % 600 == 0) work_invalidate();
    int day = (int)(G->tick / TICKS_DAY);
    if (SV.autosaveDays > 0 && G->tick % TICKS_DAY == TICKS_HOUR * 5 && day - G->lastAutosaveDay >= SV.autosaveDays) {
        G->lastAutosaveDay = day;
        save_game(0);
        message_add("Autosaved.", (Color){180, 180, 180, 255});
    }
}

void game_new(void) {
    memset(G, 0, sizeof *G);
    G->magic = SAVE_MAGIC;
    G->version = 1;
    G->size = sizeof(Game);
    str_copy(G->colonyName, newColonyName[0] ? newColonyName : "New Haven", 32);
    G->seed = newSeed;
    G->storyteller = newStoryteller;
    G->difficulty = newDifficulty;
    G->biome = newBiome;
    G->scenario = newScenario;
    static const int sizes[3] = {150, 200, 250};
    int S = sizes[clampi(newMapSize, 0, 2)];
    G->tick = (int64_t)newSeason * DAYS_SEASON * TICKS_DAY + (int64_t)(6.5f * TICKS_HOUR);
    G->curResearch = -1;
    G->tradeLord = -1;
    G->tradeTrader = -1;
    rnd_seed((uint32_t)newSeed * 31u + 7u);
    faction_init();
    map_generate(newBiome, S, S, newSeed);
    G->tempDrift = 0;
    map_spawn_initial();
    story_init();
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (pawn_is_colonist(p)) pawn_add_thought(p, TH_NEWCOLONY, -1);
    }
    G->speed = 1;
    G->camX = TX(G->startTile) + 0.5f;
    G->camY = TY(G->startTile) + 0.5f;
    G->camZoom = 46;
    G->lastAutosaveDay = 0;
    for (int b = 0; b < BD_COUNT; b++) G->stuffSel[b] = 0;
    const char *intro;
    if (G->scenario == SCN_CRASH)
        intro = "Your ship broke apart in orbit. You and the other survivors made it down in escape pods, with whatever you could grab on the way out.\n\n"
                "There's no rescue coming. Find shelter, food and a way to stay warm. Build a home on this world, and keep it standing.\n\n"
                "Tip: start with the Architect menu at the bottom of the screen. Make a stockpile zone, build some walls and beds, and set up a campfire with a cooking bill.";
    else if (G->scenario == SCN_TRIBE)
        intro = "Your village burned. The ones who lived through it packed up what they could carry and walked until the land looked kind.\n\n"
                "You have bows, spears and trail rations, and not much else. Build huts, plant crops and learn new skills. Research is slow for tribal people, so pick projects carefully.\n\n"
                "Tip: the crafting spot (Architect > Production) can make tribalwear and clubs without power.";
    else
        intro = "You sold everything you owned for a private landing on the frontier, with a good gun, armor, a loyal dog and a pile of silver.\n\n"
                "You're alone out here. Recruit others to join you, trade with caravans and build something worth all that money.\n\n"
                "Tip: alone, every colonist counts. Build a bed first, then a farm, and buy what you can't make.";
    letter_add(LT_NEUTRAL, tfmt("Welcome to %s", G->colonyName), intro, G->startTile, -1, LC_NONE);
    G->letters[0].read = 1;
    ui_open_dialog_ext(1, 0);
    CAM.target = (Vector2){G->camX, G->camY};
    CAM.zoom = G->camZoom * UIS;
    CAM.offset = (Vector2){SW * 0.5f, SH * 0.5f};
    screen = SCR_GAME;
    tickAcc = 0;
    ui_clear_selection();
}

void game_start_map(void) {
    CAM.target = (Vector2){G->camX, G->camY};
    CAM.zoom = G->camZoom > 1 ? G->camZoom * UIS : 46 * UIS;
    CAM.offset = (Vector2){SW * 0.5f, SH * 0.5f};
    screen = SCR_GAME;
    tickAcc = 0;
    ui_clear_selection();
}

static int combat_now(void) {
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!p->used || p->dead || p->downed || p->prisoner) continue;
        if (p->faction != FAC_PLAYER && p->faction != FAC_WILD && G->fac[p->faction].hostile && !G->fog[pawn_tile(p)]) return 1;
        if (p->mental == MS_MANHUNTER && !G->fog[pawn_tile(p)]) return 1;
    }
    return 0;
}

static void title_frame(float dt) {
    static float pan;
    pan += dt;
    G->tick += (int64_t)(dt * 60);
    SKYGLOW = sun_level(G->tick);
    if (G->tick % 30 == 0) map_tick();
    Camera2D c = {0};
    float z = 30.0f * fmaxf(SW / 1600.0f, SH / 900.0f);
    c.zoom = z;
    c.offset = (Vector2){SW * 0.5f, SH * 0.5f};
    float vw = SW / z, vh = SH / z;
    float x = G->W * 0.5f + sinf(pan * 0.03f) * fmaxf(0, (G->W - vw) * 0.5f - 1);
    float y = G->H * 0.5f + cosf(pan * 0.021f) * fmaxf(0, (G->H - vh) * 0.5f - 1);
    c.target = (Vector2){x, y};
    render_world(c);
    mote_tick(dt);
}

void game_frame(float dt) {
    BeginDrawing();
    ClearBackground((Color){18, 20, 22, 255});
    if (screen == SCR_GAME) {
        int combat = combat_now();
        int tps[5] = {0, 60, 180, 360, 900};
        int sp = clampi(G->speed, 0, G->devMode ? 4 : 3);
        if (sp && !ui_blocked()) {
            tickAcc += dt * tps[sp];
            if (tickAcc > tps[sp] * 0.25) tickAcc = tps[sp] * 0.25;
            double t0 = GetTime();
            int n = 0;
            while (tickAcc >= 1) {
                game_tick();
                tickAcc -= 1;
                n++;
                if (GetTime() - t0 > 0.028) { tickAcc = 0; break; }
            }
            simTicksThisFrame = n;
            simLoad = (float)((GetTime() - t0) / fmax(dt, 0.001));
        } else simTicksThisFrame = 0;
        mote_tick(sp ? dt * (sp >= 2 ? 2.0f : 1.0f) : 0);
        ui_world_input(&CAM, dt);
        render_world(CAM);
        ui_draw_world_tools(CAM);
        render_world_overlays(CAM);
        ui_game(dt, &CAM);
        music_frame(dt, combat, 1);
    } else {
        if (screen == SCR_TITLE || screen == SCR_LOADING) title_frame(dt);
        else DrawRectangle(0, 0, SW, SH, (Color){24, 26, 28, 255});
        ui_frame(dt);
        music_frame(dt, 0, 0);
    }
    audio_frame(dt);
    if (shotPath[0]) {
        rlDrawRenderBatchActive();
        Image im = LoadImageFromScreen();
        ExportImage(im, shotPath);
        UnloadImage(im);
        shotPath[0] = 0;
    }
    EndDrawing();
}

int main(int argc, char **argv) {
    upd_boot();
    settings_load();
    int shots = 0;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--shots")) shots = 1;
        if (!strcmp(argv[i], "--stress")) shots = 2;
    }
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_HIGHDPI * 0);
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1600, 900, "Farstead");
    SetWindowMinSize(1100, 640);
    SetExitKey(0);
    if (!shots) {
        int mon = GetCurrentMonitor();
        int mw = GetMonitorWidth(mon), mh = GetMonitorHeight(mon);
        if (mw > 1700 && mh > 1000) {
            SetWindowSize(mw * 85 / 100, mh * 85 / 100);
            SetWindowPosition(mw * 75 / 1000, mh * 6 / 100);
        }
        if (SV.fullscreen) ToggleBorderlessWindowed();
    }
    Image icon = LoadImageFromMemory(".png", res_icon, (int)(res_icon_end - res_icon));
    if (icon.data) {
        SetWindowIcon(icon);
        UnloadImage(icon);
    }
    InitAudioDevice();
    G = calloc(1, sizeof(Game));
    defs_init();
    render_init();
    ui_init();
    audio_init();
    music_init();
    upd_start();
    game_title_map();
    SetTargetFPS(144);
    if (shots) {
        extern void shots_run(void);
        extern void stress_run(void);
        if (shots == 2) stress_run();
        else shots_run();
        CloseWindow();
        return 0;
    }
    while (!WindowShouldClose() && !quitRequested) {
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;
        realTime += dt;
        SW = GetScreenWidth();
        SH = GetScreenHeight();
        UIS = SV.uiScale * (SH >= 1350 ? 1.25f : 1.0f);
        game_frame(dt);
    }
    if (screen == SCR_GAME && G->tick > 600) save_game(0);
    settings_save();
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
