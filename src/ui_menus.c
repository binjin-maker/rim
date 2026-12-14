#include "ui.h"
#include <time.h>

float ui_text_wb(const char *s, float size);
float ui_text_wt(const char *s, float size);
void ui_text_title(const char *s, float x, float y, float size, Color c);
extern int quitRequested;

static int selCol;
static Texture2D previewTex;
static int previewKey = -1, previewDirty = 1;
static float previewDelay;
static char seedBuf[16] = "";
static int loadingFrames;

static void backdrop(float a) {
    DrawRectangleGradientH(0, 0, (int)(SW * 0.62f), SH, (Color){10, 12, 14, (unsigned char)(230 * a)}, (Color){10, 12, 14, (unsigned char)(40 * a)});
    DrawRectangle((int)(SW * 0.62f), 0, SW, SH, (Color){10, 12, 14, (unsigned char)(40 * a)});
    DrawRectangleGradientV(0, SH - (int)S(120), SW, (int)S(120), (Color){0, 0, 0, 0}, (Color){0, 0, 0, (unsigned char)(140 * a)});
}

static void logo(float x, float y, float size) {
    const char *t = "FARSTEAD";
    ui_text_title(t, x + S(3), y + S(4), size, (Color){0, 0, 0, 140});
    ui_text_title(t, x, y, size, (Color){238, 228, 208, 255});
    float w = ui_text_wt(t, size);
    DrawRectangle((int)x, (int)(y + size * 1.02f), (int)w, (int)S(3), (Color){206, 160, 92, 255});
    ui_text("a frontier colony sim", x + S(2), y + size * 1.02f + S(12), S(17), (Color){200, 194, 180, 255});
}

static void dress_preview(Pawn *p, int k) {
    for (int s = 0; s < AP_SLOTS; s++) p->apparel[s] = -1;
    p->weapon = -1;
    int base = MAXITEM - 1 - k * 3;
    int tribe = newScenario == SCN_TRIBE;
    int cold = newBiome == BIO_TUNDRA || newBiome == BIO_BOREAL;
    int defs[3] = {tribe ? IT_TRIBAL : IT_TSHIRT, tribe ? -1 : IT_PANTS, cold && !tribe ? IT_PARKA : (newBiome == BIO_DESERT || newBiome == BIO_ARID) ? IT_WIDEHAT : -1};
    static const uint8_t stuffs[8] = {ST_CLOTH, ST_LEATHER, ST_CLOTH, ST_WOOL, ST_CLOTH, ST_LEATHER, ST_CLOTH, ST_CLOTH};
    for (int s = 0; s < 3; s++) {
        int idx = base - s;
        Item *it = &G->items[idx];
        if (defs[s] < 0) continue;
        memset(it, 0, sizeof *it);
        it->used = 1;
        it->def = (uint8_t)defs[s];
        it->stuff = tribe ? ST_LEATHER : defs[s] == IT_PARKA ? ST_WOOL : stuffs[(k + s) & 7];
        it->count = 1;
        it->hp = 100;
        it->tile = -1;
        it->holder = -1;
        it->corpse = -1;
        it->inBld = -1;
        p->apparel[APPAREL[defs[s]].slot] = (int16_t)idx;
    }
}

static void gen_colonists(void) {
    G->scenario = newScenario;
    nNewColonists = newScenario == SCN_CRASH ? 3 : newScenario == SCN_TRIBE ? 5 : 1;
    for (int i = 0; i < nNewColonists; i++) {
        Pawn *p = &NEWCOLONISTS[i];
        memset(p, 0, sizeof *p);
        p->kind = KND_HUMAN;
        int tries = 0;
        do {
            pawn_generate_human(p, FAC_PLAYER, 18, 55);
            tries++;
        } while (tries < 12 && i == 0 && (p->noWork & ((1u << WK_HUNT) | (1u << WK_CONSTRUCT) | (1u << WK_GROW))));
    }
    selCol = 0;
}

void ui_title(float dt) {
    (void)dt;
    backdrop(1);
    logo(S(80), SH * 0.18f, S(110));
    float bw = S(300), bh = S(44), x = S(86), y = SH * 0.18f + S(240);
    char info[160];
    int hasAuto = save_info(0, info, sizeof info);
    if (hasAuto) {
        if (ui_button((Rectangle){x, y, bw, bh}, "Continue", 1)) {
            if (!load_game(0)) message_add("Couldn't load the autosave.", C_BAD);
        }
        ui_tip((Rectangle){x, y, bw, bh}, info);
        y += bh + S(10);
    }
    if (ui_button((Rectangle){x, y, bw, bh}, "New colony", 1)) {
        screen = SCR_STORY;
        newSeed = (int)(GetTime() * 1000) ^ (int)time(NULL);
        if (newSeed < 0) newSeed = -newSeed;
        newSeed %= 1000000;
        snprintf(seedBuf, sizeof seedBuf, "%d", newSeed);
    }
    y += bh + S(10);
    if (ui_button((Rectangle){x, y, bw, bh}, "Load game", 1)) ui_open_dialog(DLG_LOAD, 0, 0);
    y += bh + S(10);
    if (ui_button((Rectangle){x, y, bw, bh}, "Options", 1)) ui_open_dialog(DLG_OPTIONS, 0, 0);
    y += bh + S(10);
    if (ui_button((Rectangle){x, y, bw, bh}, "Quit", 1)) quitRequested = 1;
    int us = upd_state();
    const char *ut = us == U_CHECKING ? "Checking for updates..." : us == U_DOWNLOADING ? tfmt("Downloading update %s...", upd_remote()) : us == U_READY ? tfmt("Update %s is ready.", upd_remote()) : us == U_UPTODATE ? "Up to date." : us == U_OFFLINE ? "Offline." : us == U_FAILED ? "Update check failed." : "";
    ui_text(tfmt("Version %s   %s", GAME_VERSION, ut), S(16), SH - S(28), S(13.5f), C_DIM);
    if (us == U_READY && ui_button((Rectangle){S(16), SH - S(72), S(220), S(34)}, "Restart and update", 1)) upd_restart();
    ui_text_r("Music and sounds: see README for credits", SW - S(16), SH - S(28), S(12.5f), C_DIM2);
}

static void storyteller_emblem(int i, Rectangle r, int sel) {
    Color bg = sel ? (Color){66, 74, 84, 255} : (Color){44, 48, 54, 255};
    DrawRectangleRec(r, bg);
    float cx = r.x + r.width * 0.5f, cy = r.y + r.height * 0.42f, R = r.width * 0.3f;
    DrawCircleV((Vector2){cx, cy}, R + S(6), (Color){30, 33, 37, 255});
    if (i == STY_CASSIA) {
        DrawCircleV((Vector2){cx, cy}, R, (Color){150, 70, 64, 255});
        Vector2 pts[7];
        for (int k = 0; k < 7; k++) pts[k] = (Vector2){cx - R * 0.8f + k * R * 0.27f, cy + R * 0.35f - (k % 2 ? R * 0.15f : 0) - k * R * 0.08f};
        for (int k = 0; k < 6; k++) DrawLineEx(pts[k], pts[k + 1], S(4), (Color){250, 230, 210, 255});
        DrawTriangle((Vector2){pts[6].x + S(6), pts[6].y - S(2)}, (Vector2){pts[6].x - S(4), pts[6].y - S(8)}, (Vector2){pts[6].x - S(2), pts[6].y + S(6)}, (Color){250, 230, 210, 255});
    } else if (i == STY_PIA) {
        DrawCircleV((Vector2){cx, cy}, R, (Color){74, 128, 92, 255});
        for (int k = 0; k < 5; k++) {
            float a = k * 72 * DEG2RAD - PI / 2;
            DrawCircleV((Vector2){cx + cosf(a) * R * 0.42f, cy + sinf(a) * R * 0.42f}, R * 0.3f, (Color){230, 240, 210, 255});
        }
        DrawCircleV((Vector2){cx, cy}, R * 0.22f, (Color){240, 200, 90, 255});
    } else {
        DrawCircleV((Vector2){cx, cy}, R, (Color){76, 86, 150, 255});
        Rectangle d = {cx - R * 0.5f, cy - R * 0.5f, R, R};
        DrawRectanglePro((Rectangle){cx, cy, R, R}, (Vector2){R * 0.5f, R * 0.5f}, 18, (Color){240, 238, 230, 255});
        (void)d;
        float o = R * 0.22f;
        float ca = cosf(18 * DEG2RAD), sa = sinf(18 * DEG2RAD);
        Vector2 dots[5] = {{-o, -o}, {o, -o}, {0, 0}, {-o, o}, {o, o}};
        for (int k = 0; k < 5; k++) {
            float x = dots[k].x * ca - dots[k].y * sa, y = dots[k].x * sa + dots[k].y * ca;
            DrawCircleV((Vector2){cx + x, cy + y}, R * 0.08f, (Color){40, 44, 60, 255});
        }
    }
    ui_text_c(STORY_NAMES[i], (Rectangle){r.x, r.y + r.height * 0.78f, r.width, S(24)}, S(16), WHITE);
    DrawRectangleLinesEx(r, sel ? S(2) : 1, sel ? WHITE : (Color){90, 96, 104, 255});
}

void ui_story(float dt) {
    (void)dt;
    DrawRectangleGradientV(0, 0, SW, SH, (Color){30, 34, 38, 255}, (Color){18, 20, 22, 255});
    float w = fminf(S(1100), SW - S(40)), h = fminf(S(720), SH - S(40));
    Rectangle r = {(SW - w) * 0.5f, (SH - h) * 0.5f, w, h};
    ui_window(r);
    ui_text_b("Choose a storyteller", r.x + S(24), r.y + S(18), S(24), C_TXT);
    float cw = S(170), ch = S(200), cx = r.x + S(24), cy = r.y + S(66);
    for (int i = 0; i < STORY_COUNT; i++) {
        Rectangle c = {cx + i * (cw + S(14)), cy, cw, ch};
        storyteller_emblem(i, c, newStoryteller == i);
        if (ui_click(c)) {
            newStoryteller = i;
            sfx_play(SFX_CLICK, 1, 1);
        }
    }
    float dx = cx + 3 * (cw + S(14)) + S(10);
    ui_text_b(STORY_NAMES[newStoryteller], dx, cy, S(18), C_TXT);
    ui_text_wrap(STORY_DESC[newStoryteller], (Rectangle){dx, cy + S(28), r.x + r.width - dx - S(24), S(170)}, S(14), C_DIM, 1);
    float y = cy + ch + S(26);
    ui_text_b("Difficulty", r.x + S(24), y, S(18), C_TXT);
    ui_text_b("Scenario", r.x + w * 0.5f + S(10), y, S(18), C_TXT);
    y += S(30);
    for (int d = 0; d < 6; d++) {
        Rectangle b = {r.x + S(24), y + d * S(40), w * 0.5f - S(40), S(36)};
        int act = newDifficulty == d;
        DrawRectangleRec(b, act ? (Color){70, 80, 92, 255} : ui_hot(b) ? (Color){52, 57, 63, 255} : (Color){40, 43, 47, 255});
        if (act) DrawRectangleLinesEx(b, 1, WHITE);
        ui_text_b(DIFF_NAMES[d], b.x + S(12), b.y + S(4), S(14.5f), C_TXT);
        ui_text_fit(DIFF_DESC[d], b.x + S(12), b.y + S(20), b.width - S(20), S(12), C_DIM);
        if (ui_click(b)) newDifficulty = d;
    }
    for (int s = 0; s < SCN_COUNT; s++) {
        Rectangle b = {r.x + w * 0.5f + S(10), y + s * S(80), w * 0.5f - S(34), S(74)};
        int act = newScenario == s;
        DrawRectangleRec(b, act ? (Color){70, 80, 92, 255} : ui_hot(b) ? (Color){52, 57, 63, 255} : (Color){40, 43, 47, 255});
        if (act) DrawRectangleLinesEx(b, 1, WHITE);
        ui_text_b(SCN_NAMES[s], b.x + S(12), b.y + S(6), S(15), C_TXT);
        ui_text_wrap(SCN_DESC[s], (Rectangle){b.x + S(12), b.y + S(26), b.width - S(20), S(48)}, S(12.5f), C_DIM, 1);
        if (ui_click(b)) newScenario = s;
    }
    float by = r.y + h - S(56);
    if (ui_button((Rectangle){r.x + S(24), by, S(160), S(38)}, "Back", 1)) {
        screen = SCR_TITLE;
        game_title_map();
    }
    if (ui_button((Rectangle){r.x + w - S(184), by, S(160), S(38)}, "Next", 1)) {
        screen = SCR_SITE;
        previewDirty = 1;
    }
}

static void build_preview(void) {
    static const int sizes[3] = {150, 200, 250};
    int S_ = sizes[clampi(newMapSize, 0, 2)];
    G->scenario = newScenario;
    map_generate(newBiome, S_, S_, newSeed);
    Image img = GenImageColor(S_, S_, BLACK);
    Color *px = (Color *)img.data;
    const BiomeDef *B = &BIOMES[newBiome];
    for (int t = 0; t < S_ * S_; t++) {
        Color c;
        if (G->rock[t]) {
            int v = 70 + G->elevation[t] / 6;
            c = (Color){(unsigned char)v, (unsigned char)(v - 2), (unsigned char)(v - 6), 255};
            if (G->ore[t]) c = (Color){180, 150, 90, 255};
        } else {
            switch (G->terrain[t]) {
            case TR_DEEP: c = (Color){40, 70, 110, 255}; break;
            case TR_SHALLOW: c = (Color){70, 110, 140, 255}; break;
            case TR_MARSH: c = (Color){80, 96, 70, 255}; break;
            case TR_MUD: c = (Color){96, 80, 60, 255}; break;
            case TR_SAND: c = (Color){200, 180, 130, 255}; break;
            case TR_ICE: c = (Color){200, 220, 235, 255}; break;
            case TR_GRAVEL: case TR_STONY: case TR_ROUGH: c = (Color){140, 132, 120, 255}; break;
            case TR_RICHSOIL: c = (Color){96, 76, 50, 255}; break;
            case TR_HARDPAN: c = (Color){170, 140, 100, 255}; break;
            default: c = (Color){122, 100, 70, 255}; break;
            }
            c.r = (unsigned char)(c.r * B->tint.r / 255);
            c.g = (unsigned char)(c.g * B->tint.g / 255);
            c.b = (unsigned char)(c.b * B->tint.b / 255);
            if (G->plant[t]) {
                const PlantDef *P = &PLANTS[G->plant[t]];
                if (P->kind == PK_TREE) c = (Color){(unsigned char)(c.r * 0.45f), (unsigned char)(c.g * 0.62f + 30), (unsigned char)(c.b * 0.4f), 255};
                else if (P->kind == PK_GRASS || P->kind == PK_BUSH) c = (Color){(unsigned char)(c.r * 0.7f + 10), (unsigned char)(c.g * 0.8f + 30), (unsigned char)(c.b * 0.6f), 255};
            }
        }
        px[t] = c;
    }
    if (previewTex.id) UnloadTexture(previewTex);
    previewTex = LoadTextureFromImage(img);
    SetTextureFilter(previewTex, TEXTURE_FILTER_BILINEAR);
    UnloadImage(img);
    previewDirty = 0;
}

void ui_site(float dt) {
    DrawRectangleGradientV(0, 0, SW, SH, (Color){30, 34, 38, 255}, (Color){18, 20, 22, 255});
    float w = fminf(S(1180), SW - S(40)), h = fminf(S(760), SH - S(40));
    Rectangle r = {(SW - w) * 0.5f, (SH - h) * 0.5f, w, h};
    ui_window(r);
    ui_text_b("Choose a landing site", r.x + S(24), r.y + S(18), S(24), C_TXT);
    float lx = r.x + S(24), y = r.y + S(64), lw = S(360);
    ui_text_b("Biome", lx, y, S(16), C_TXT);
    y += S(26);
    int key = newBiome * 7919 + newMapSize * 31 + newSeed;
    for (int b = 0; b < BIO_COUNT; b++) {
        Rectangle br = {lx, y + b * S(48), lw, S(44)};
        int act = newBiome == b;
        DrawRectangleRec(br, act ? (Color){70, 80, 92, 255} : ui_hot(br) ? (Color){52, 57, 63, 255} : (Color){40, 43, 47, 255});
        if (act) DrawRectangleLinesEx(br, 1, WHITE);
        DrawRectangle((int)br.x, (int)br.y, (int)S(6), (int)br.height, BIOMES[b].tint);
        ui_text_b(BIOMES[b].name, br.x + S(16), br.y + S(5), S(15), C_TXT);
        ui_text_fit(tfmt("Average %.0f\xc2\xb0" "C, swings %.0f\xc2\xb0", BIOMES[b].tempAvg, BIOMES[b].tempAmp), br.x + S(16), br.y + S(24), lw - S(24), S(12.5f), C_DIM);
        if (ui_click(br)) {
            newBiome = b;
            previewDirty = 1;
            previewDelay = 0.15f;
        }
    }
    y += BIO_COUNT * S(48) + S(10);
    ui_text_wrap(BIOMES[newBiome].desc, (Rectangle){lx, y, lw, S(90)}, S(13), C_DIM, 1);
    float mx = lx + lw + S(30), my = r.y + S(64);
    ui_text_b("Map size", mx, my, S(15), C_TXT);
    static const char *sz[3] = {"Small (150)", "Medium (200)", "Large (250)"};
    for (int k = 0; k < 3; k++)
        if (ui_button_flat((Rectangle){mx + k * S(122), my + S(24), S(118), S(28)}, sz[k], newMapSize == k)) newMapSize = k, previewDirty = 1, previewDelay = 0.15f;
    my += S(66);
    ui_text_b("Starting season", mx, my, S(15), C_TXT);
    for (int k = 0; k < 4; k++)
        if (ui_button_flat((Rectangle){mx + k * S(92), my + S(24), S(88), S(28)}, SEASON_NAMES[k], newSeason == k)) newSeason = k;
    my += S(66);
    ui_text_b("Colony name", mx, my, S(15), C_TXT);
    ui_textfield((Rectangle){mx, my + S(24), S(250), S(30)}, newColonyName, 28, 101);
    ui_text_b("Seed", mx + S(270), my, S(15), C_TXT);
    if (ui_textfield((Rectangle){mx + S(270), my + S(24), S(110), S(30)}, seedBuf, 9, 102)) {
        newSeed = atoi(seedBuf);
        previewDirty = 1;
        previewDelay = 0.4f;
    }
    if (ui_button((Rectangle){mx + S(388), my + S(24), S(30), S(30)}, "?", 1)) {
        newSeed = rndi(999999);
        snprintf(seedBuf, sizeof seedBuf, "%d", newSeed);
        previewDirty = 1;
    }
    ui_tip((Rectangle){mx + S(388), my + S(24), S(30), S(30)}, "Random seed");
    my += S(70);
    float pw = fminf(r.x + r.width - mx - S(24), r.y + r.height - my - S(80));
    Rectangle pr = {mx, my, pw, pw};
    DrawRectangleRec(pr, (Color){12, 14, 16, 255});
    if (previewDirty) {
        previewDelay -= dt;
        if (previewDelay <= 0 && key != previewKey) {
            ui_text_c("Generating...", pr, S(16), C_DIM);
            build_preview();
            previewKey = key;
        } else if (key == previewKey) previewDirty = 0;
    }
    if (previewTex.id && !previewDirty) DrawTexturePro(previewTex, (Rectangle){0, 0, (float)previewTex.width, (float)previewTex.height}, pr, (Vector2){0, 0}, 0, WHITE);
    DrawRectangleLinesEx(pr, 1, C_BORDER);
    float by = r.y + h - S(56);
    if (ui_button((Rectangle){r.x + S(24), by, S(160), S(38)}, "Back", 1)) screen = SCR_STORY;
    if (ui_button((Rectangle){r.x + w - S(184), by, S(160), S(38)}, "Next", 1)) {
        gen_colonists();
        screen = SCR_CHARS;
    }
}

static void skills_panel(Pawn *p, float x, float y, float w) {
    float rh = S(22);
    for (int s = 0; s < SK_COUNT; s++) {
        float ry = y + s * rh;
        int dis = 0;
        if ((s == SK_SHOOT || s == SK_MELEE) && !pawn_capable_violence(p)) dis = 1;
        static const int wk[SK_COUNT] = {-1, -1, WK_CONSTRUCT, WK_MINE, WK_COOK, WK_GROW, WK_HANDLE, WK_CRAFT, WK_ART, WK_DOCTOR, WK_WARDEN, WK_RESEARCH};
        if (wk[s] >= 0 && (p->noWork & (1u << wk[s]))) dis = 1;
        ui_text(SKILL_NAMES[s], x, ry + S(3), S(14), dis ? C_DIM2 : C_TXT);
        if (p->passion[s]) render_sprite_fit(p->passion[s] == 2 ? SP_ic_passion2 : SP_ic_passion1, (Rectangle){x + S(92), ry + S(2), S(18), S(18)}, WHITE);
        float bx = x + S(116), bw = w - S(116);
        if (dis) {
            ui_text("-", bx + S(4), ry + S(3), S(14), C_DIM2);
            continue;
        }
        DrawRectangleRec((Rectangle){bx, ry + S(3), bw, rh - S(6)}, (Color){30, 32, 35, 255});
        DrawRectangleRec((Rectangle){bx, ry + S(3), bw * p->skill[s] / 20.0f, rh - S(6)}, (Color){96, 104, 114, 255});
        ui_text(tfmt("%d", p->skill[s]), bx + S(6), ry + S(4), S(13), WHITE);
    }
}

void ui_chars(float dt) {
    (void)dt;
    DrawRectangleGradientV(0, 0, SW, SH, (Color){30, 34, 38, 255}, (Color){18, 20, 22, 255});
    float w = fminf(S(1180), SW - S(40)), h = fminf(S(760), SH - S(40));
    Rectangle r = {(SW - w) * 0.5f, (SH - h) * 0.5f, w, h};
    ui_window(r);
    ui_text_b("Create characters", r.x + S(24), r.y + S(18), S(24), C_TXT);
    ui_text("Randomize until you're happy with your crew.", r.x + S(24), r.y + S(50), S(14), C_DIM);
    float lx = r.x + S(24), ly = r.y + S(84), lw = S(230);
    for (int i = 0; i < nNewColonists; i++) {
        Pawn *p = &NEWCOLONISTS[i];
        Rectangle row = {lx, ly + i * S(70), lw, S(64)};
        int act = selCol == i;
        DrawRectangleRec(row, act ? (Color){70, 80, 92, 255} : ui_hot(row) ? (Color){52, 57, 63, 255} : (Color){40, 43, 47, 255});
        if (act) DrawRectangleLinesEx(row, 1, WHITE);
        Pawn tmp = *p;
        dress_preview(&tmp, i);
        render_portrait(&tmp, (Rectangle){row.x + S(4), row.y + S(4), S(56), S(56)});
        ui_text_b(pawn_name(p), row.x + S(68), row.y + S(10), S(15), C_TXT);
        ui_text_fit(p->adult >= 0 ? ADULTHOODS[p->adult].title : CHILDHOODS[p->child].title, row.x + S(68), row.y + S(32), lw - S(74), S(12.5f), C_DIM);
        if (ui_click(row)) selCol = i;
    }
    Pawn *p = &NEWCOLONISTS[clampi(selCol, 0, nNewColonists - 1)];
    float dx = lx + lw + S(24), dy = r.y + S(84);
    Rectangle port = {dx, dy, S(150), S(150)};
    DrawRectangleRec(port, (Color){40, 44, 50, 255});
    Pawn dressed = *p;
    dress_preview(&dressed, selCol);
    render_portrait(&dressed, port);
    DrawRectangleLinesEx(port, 1, C_BORDER);
    float nx = dx + S(170);
    ui_text("First", nx, dy, S(12.5f), C_DIM);
    ui_textfield((Rectangle){nx, dy + S(16), S(140), S(28)}, p->first, 15, 201);
    ui_text("Nickname", nx + S(150), dy, S(12.5f), C_DIM);
    ui_textfield((Rectangle){nx + S(150), dy + S(16), S(130), S(28)}, p->nick, 15, 202);
    ui_text("Last", nx + S(290), dy, S(12.5f), C_DIM);
    ui_textfield((Rectangle){nx + S(290), dy + S(16), S(140), S(28)}, p->last, 15, 203);
    ui_text(tfmt("%s, age %d", p->gender ? "Female" : "Male", p->age), nx, dy + S(56), S(14.5f), C_TXT);
    if (ui_button((Rectangle){nx, dy + S(90), S(160), S(34)}, "Randomize", 1)) {
        memset(p, 0, sizeof *p);
        p->kind = KND_HUMAN;
        G->scenario = newScenario;
        pawn_generate_human(p, FAC_PLAYER, 18, 55);
    }
    float by = dy + S(170);
    ui_text_b("Backstory", dx, by, S(16), C_TXT);
    by += S(24);
    const Backstory *c = &CHILDHOODS[p->child];
    ui_text_b(tfmt("Childhood: %s", c->title), dx, by, S(14), C_TXT);
    by += S(20);
    by += ui_text_wrap(c->desc, (Rectangle){dx, by, S(420), S(80)}, S(12.5f), C_DIM, 1) + S(8);
    if (p->adult >= 0) {
        const Backstory *a = &ADULTHOODS[p->adult];
        ui_text_b(tfmt("Adulthood: %s", a->title), dx, by, S(14), C_TXT);
        by += S(20);
        by += ui_text_wrap(a->desc, (Rectangle){dx, by, S(420), S(80)}, S(12.5f), C_DIM, 1) + S(8);
    }
    by += S(6);
    ui_text_b("Traits", dx, by, S(16), C_TXT);
    by += S(24);
    for (int i = 0; i < p->ntraits; i++) {
        const TraitDef *T = &TRAITS[p->traits[i]];
        Rectangle tr = {dx, by, S(420), S(20)};
        ui_text_b(T->name, dx, by, S(14), C_TXT);
        ui_text_fit(T->desc, dx + S(120), by + S(1), S(300), S(12.5f), C_DIM);
        ui_tip(tr, tfmt("%s\n\n%s", T->name, T->desc));
        by += S(22);
    }
    char inc[200] = "";
    for (int k = 0; k < WK_COUNT; k++)
        if (p->noWork & (1u << k)) {
            if (inc[0]) strcat(inc, ", ");
            strcat(inc, WORKS[k].name);
        }
    if (inc[0]) {
        by += S(8);
        ui_text_b("Incapable of", dx, by, S(14), C_BAD);
        by += S(20);
        ui_text_wrap(inc, (Rectangle){dx, by, S(420), S(60)}, S(13), C_BAD, 1);
    }
    float sx = dx + S(630), sy = r.y + S(84);
    ui_text_b("Skills", sx, sy, S(16), C_TXT);
    skills_panel(p, sx, sy + S(28), r.x + r.width - sx - S(24));
    float bby = r.y + h - S(56);
    if (ui_button((Rectangle){r.x + S(24), bby, S(160), S(38)}, "Back", 1)) screen = SCR_SITE;
    if (ui_button((Rectangle){r.x + w - S(184), bby, S(160), S(38)}, "Start", 1)) {
        screen = SCR_LOADING;
        loadingFrames = 0;
    }
}

void ui_frame(float dt) {
    ui_begin();
    ui_layer(L_HUD);
    switch (screen) {
    case SCR_TITLE: ui_title(dt); break;
    case SCR_STORY: ui_story(dt); break;
    case SCR_SITE: ui_site(dt); break;
    case SCR_CHARS: ui_chars(dt); break;
    case SCR_LOADING: {
        backdrop(1);
        ui_text_b("Landing...", SW * 0.5f - S(60), SH * 0.5f - S(12), S(26), C_TXT);
        if (++loadingFrames >= 2) game_new();
        break;
    }
    }
    ui_layer(L_DLG);
    menus_dialog_common();
    ui_float_menu_draw();
    ui_end();
}
