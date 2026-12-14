#include "ui.h"

float ui_text_wb(const char *s, float size);
void messages_draw(float x, float y, float dt);
void ui_toggle_draft(void);
extern int fmResultKind, fmResultCode, fmResultArg;

int inspTab = -1;
static float alertTimer;
static int lastColClick = -1;
static float lastColClickT;
int archCat = AC_ORDERS;

static const char *TAB_NAMES[TAB_COUNT] = {"", "Architect", "Work", "Schedule", "Assign", "Animals", "Wildlife", "Research", "Factions", "History", "Menu"};
static const char *TAB_TIPS[TAB_COUNT] = {"", "Plan and build structures, zones and orders. (Tab)", "Set which jobs each colonist does, and in what order. (F1)",
                                          "Set when colonists sleep, work and relax. (F2)", "Set allowed areas and medicine for each colonist. (F3)",
                                          "Manage your tame animals. (F4)", "See and mark the wild animals on the map. (F5)", "Choose what to research next. (F6)",
                                          "See the other factions and how they feel about you. (F7)", "Past messages and letters, and colony stats. (F8)", "Save, load, options and quit."};

Color mood_color(float m) {
    if (m < 0.2f) return (Color){230, 80, 70, 255};
    if (m < 0.35f) return (Color){230, 150, 70, 255};
    if (m < 0.5f) return (Color){220, 200, 90, 255};
    return (Color){120, 200, 110, 255};
}

const char *need_label(float v) {
    if (v < 0.1f) return "critical";
    if (v < 0.3f) return "low";
    if (v < 0.7f) return "ok";
    return "good";
}

static void tab_bar(void) {
    float h = S(34);
    Rectangle bar = {0, SH - h, (float)SW, h};
    ui_panel(bar, (Color){26, 28, 31, 250});
    DrawRectangle(0, (int)(SH - h), SW, 1, (Color){90, 95, 102, 255});
    int n = TAB_COUNT - 1;
    float w = (float)SW / n;
    for (int i = 1; i < TAB_COUNT; i++) {
        Rectangle r = {(i - 1) * w, SH - h, w - 1, h};
        int act = openTab == i;
        int hot = ui_hot(r);
        DrawRectangleRec(r, act ? (Color){74, 80, 88, 255} : hot ? (Color){56, 61, 67, 255} : (Color){40, 43, 47, 255});
        DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)(r.height * 0.5f), (Color){255, 255, 255, 12}, (Color){255, 255, 255, 0});
        DrawRectangle((int)(r.x + r.width), (int)r.y, 1, (int)r.height, (Color){20, 22, 24, 255});
        ui_text_c(TAB_NAMES[i], r, S(15), act ? WHITE : C_TXT);
        ui_tip(r, TAB_TIPS[i]);
        if (ui_click(r)) {
            openTab = act ? TAB_NONE : i;
            if (openTab != TAB_ARCH && toolMode != TOOL_NONE) toolMode = TOOL_NONE;
            sfx_play(SFX_CLICK, 1, 1);
        }
    }
}

static int resCountCache[IT_COUNT];
static float resTimer;
static void resource_readout(void) {
    resTimer -= GetFrameTime();
    if (resTimer <= 0) {
        resTimer = 0.5f;
        memset(resCountCache, 0, sizeof resCountCache);
        for (int i = 0; i < itemsHigh; i++) {
            Item *it = &G->items[i];
            if (!it->used || it->tile < 0 || G->fog[it->tile]) continue;
            if (!G->zone[it->tile] && !(G->bldAt[it->tile] && (BLDS[G->blds[G->bldAt[it->tile] - 1].def].flags & BF_STORAGE)) && !(G->area[it->tile] & AREA_HOME)) continue;
            resCountCache[it->def] += it->count;
        }
    }
    static const int order[] = {IT_SILVER, IT_MEAL_SIMPLE, IT_MEAL_FINE, IT_MEAL_LAVISH, IT_RATION, IT_TRAILMIX, IT_MEAT, IT_RICE, IT_POTATO, IT_CORN, IT_BERRIES, IT_STRAWBERRY,
                                IT_MILK, IT_EGGS, IT_SUNFRUIT, IT_HAY, IT_KIBBLE, IT_HERBALMED, IT_MEDICINE, IT_NANOMED, IT_WOOD, IT_STEEL, IT_COMPONENT, IT_BLOCK_GRANITE,
                                IT_BLOCK_LIMESTONE, IT_BLOCK_SANDSTONE, IT_BLOCK_MARBLE, IT_BLOCK_SLATE, IT_CLOTH, IT_LEATHER, IT_WOOL, IT_IRONSILK, IT_GOLD, IT_DURAPLATE,
                                IT_URANIUM, IT_JADE};
    float x = S(8), y = S(8), rh = S(21), fs = S(14);
    int n = 0;
    for (unsigned k = 0; k < sizeof order / sizeof order[0]; k++)
        if (resCountCache[order[k]] > 0) n++;
    if (!n) return;
    Rectangle bg = {0, 0, S(150), y + n * rh + S(6)};
    ui_claim(bg);
    DrawRectangleGradientH(0, 0, (int)bg.width, (int)bg.height, (Color){0, 0, 0, 90}, (Color){0, 0, 0, 0});
    for (unsigned k = 0; k < sizeof order / sizeof order[0]; k++) {
        int d = order[k];
        int c = resCountCache[d];
        if (c <= 0) continue;
        Rectangle row = {x, y, S(140), rh};
        render_item_icon(d, 0, (Rectangle){x, y + S(1), S(19), S(19)});
        const char *s = tfmt("%d", c);
        ui_text(s, x + S(26), y + S(3), fs, C_TXT);
        ui_tip(row, tfmt("%s: %d\nValue %.1f each.", ITEMS[d].name, c, ITEMS[d].value));
        y += rh;
    }
}

static void time_panel(void) {
    float w = S(230), h = S(84);
    Rectangle r = {SW - w - S(6), SH - S(34) - h - S(6), w, h};
    ui_panel(r, (Color){24, 26, 29, 220});
    DrawRectangleLinesEx(r, 1, (Color){70, 74, 80, 255});
    int hr = hour_of(G->tick);
    const char *date = date_string(G->tick);
    ui_text_r(tfmt("%dh", hr), r.x + r.width - S(10), r.y + S(8), S(15), C_TXT);
    ui_text_fit(date, r.x + S(10), r.y + S(8), r.width - S(56), S(14.5f), C_TXT);
    float T = G->outdoorTemp;
    const char *wx = WEATHER_NAMES[G->weather];
    ui_text(tfmt("%s   %.0f\xc2\xb0" "C", wx, T), r.x + S(10), r.y + S(30), S(14), C_DIM);
    char cond[120] = "";
    for (int c = 0; c < CD_COUNT; c++)
        if (G->cond[c] > 0) {
            if (cond[0]) strcat(cond, ", ");
            strcat(cond, COND_NAMES[c]);
        }
    if (cond[0]) ui_text_fit(cond, r.x + S(10), r.y + S(47), r.width - S(20), S(13), C_WARN);
    ui_tip((Rectangle){r.x, r.y, r.width, S(46)}, tfmt("%s\nDay %d of the colony. %s.\nOutdoor temperature %.1f\xc2\xb0" "C. Wind %.0f%%.\nSeason: %s.", date, (int)(G->tick / TICKS_DAY) + 1,
                                                       hr < 6 || hr >= 20 ? "Night" : hr < 12 ? "Morning" : hr < 17 ? "Afternoon" : "Evening", T, G->wind * 100, SEASON_NAMES[season_of(G->tick)]));
    float bs = S(26), bx = r.x + r.width - S(4 * 30 + 6), by = r.y + h - bs - S(6);
    int maxs = G->devMode ? 5 : 4;
    if (G->devMode) bx -= S(30);
    for (int s = 0; s < maxs; s++) {
        Rectangle b = {bx + s * S(30), by, bs, bs};
        int act = G->speed == s;
        int hot = ui_hot(b);
        DrawRectangleRec(b, act ? (Color){92, 100, 110, 255} : hot ? (Color){68, 74, 80, 255} : (Color){46, 50, 55, 255});
        DrawRectangleLinesEx(b, 1, act ? WHITE : (Color){100, 106, 112, 255});
        Color ic = act ? WHITE : C_DIM;
        float cx = b.x + bs * 0.5f, cy = b.y + bs * 0.5f;
        if (s == 0) {
            DrawRectangle((int)(cx - S(6)), (int)(cy - S(6)), (int)S(4), (int)S(12), ic);
            DrawRectangle((int)(cx + S(2)), (int)(cy - S(6)), (int)S(4), (int)S(12), ic);
        } else {
            float tw = S(7), total = tw * s - S(1) * (s - 1);
            float sx = cx - total * 0.5f;
            for (int k = 0; k < s; k++) {
                float ax = sx + k * (tw - S(1));
                DrawTriangle((Vector2){ax, cy - S(6)}, (Vector2){ax, cy + S(6)}, (Vector2){ax + tw, cy}, ic);
            }
        }
        static const char *tips[] = {"Pause (Space)", "Normal speed (1)", "Fast speed (2)", "Superfast speed (3)", "Ultrafast speed (4, dev)"};
        ui_tip(b, tips[s]);
        if (ui_click(b)) {
            G->speed = s;
            sfx_play(SFX_CLICK, 0.8f, 1);
        }
    }
    if (G->speed == 0 && ((int)(uiTime * 1.4f) & 1)) ui_text("PAUSED", r.x + S(10), by + S(5), S(14), C_WARN);
    if (SV.showFps) ui_text(tfmt("%d fps  tps %d", GetFPS(), simTicksThisFrame * GetFPS()), r.x + S(10), r.y - S(18), S(12), C_DIM);
}

static void alerts_draw(float bottom) {
    alertTimer -= GetFrameTime();
    if (alertTimer <= 0) {
        alertTimer = 0.6f;
        alerts_update();
    }
    int n = alerts_count();
    float rh = S(24), fs = S(14);
    float y = bottom - rh;
    for (int i = 0; i < n; i++) {
        Color c;
        int tile;
        char tip[200];
        const char *t = alert_text(i, &c, &tile, tip, 200);
        float w = ui_text_w(t, fs) + S(18);
        Rectangle r = {SW - w - S(6), y, w, rh - S(2)};
        ui_claim(r);
        int hot = ui_hot(r);
        Color bg = c.r > 240 && c.g < 140 ? (Color){120, 30, 26, 210} : (Color){34, 36, 40, 210};
        if (hot) bg = (Color){(unsigned char)(bg.r + 30), (unsigned char)(bg.g + 30), (unsigned char)(bg.b + 30), 230};
        DrawRectangleRec(r, bg);
        ui_text_r(t, r.x + r.width - S(9), r.y + (r.height - fs) * 0.5f - 1, fs, c.r > 240 && c.g < 140 ? WHITE : c);
        ui_tip(r, tip);
        if (ui_click(r) && tile >= 0) ui_jump(tile);
        y -= rh;
    }
}

static Color letter_color(const Letter *L) {
    switch (L->type) {
    case LT_THREAT: return (Color){196, 58, 46, 255};
    case LT_DEATH: return (Color){70, 70, 74, 255};
    case LT_GOOD: return (Color){74, 150, 210, 255};
    default: return (Color){196, 190, 170, 255};
    }
}

static void letters_draw(float bottom) {
    float lw = S(46), lh = S(32), gap = S(6);
    float x = SW - lw - S(8), y = bottom - lh;
    int shown = 0, maxShown = (int)((bottom - S(120)) / (lh + gap));
    if (maxShown > 12) maxShown = 12;
    for (int i = G->nletters - 1; i >= 0 && shown < maxShown; i--) {
        Letter *L = &G->letters[i];
        if (!L->used || L->read >= 2) continue;
        Rectangle r = {x, y, lw, lh};
        float bounce = L->read ? 0 : fabsf(sinf(uiTime * 5 + i)) * S(3) * (realTime - L->tick < 0 ? 0 : 1);
        r.x -= bounce;
        ui_claim(r);
        int hot = ui_hot(r);
        Color c = letter_color(L);
        if (hot) c = (Color){(unsigned char)fminf(255, c.r + 30), (unsigned char)fminf(255, c.g + 30), (unsigned char)fminf(255, c.b + 30), 255};
        DrawRectangleRec((Rectangle){r.x + 2, r.y + 3, r.width, r.height}, (Color){0, 0, 0, 80});
        DrawRectangleRec(r, c);
        DrawTriangle((Vector2){r.x, r.y}, (Vector2){r.x + r.width * 0.5f, r.y + r.height * 0.55f}, (Vector2){r.x + r.width, r.y}, (Color){0, 0, 0, 40});
        DrawLineEx((Vector2){r.x, r.y}, (Vector2){r.x + r.width * 0.5f, r.y + r.height * 0.55f}, 1.5f, (Color){255, 255, 255, 90});
        DrawLineEx((Vector2){r.x + r.width * 0.5f, r.y + r.height * 0.55f}, (Vector2){r.x + r.width, r.y}, 1.5f, (Color){255, 255, 255, 90});
        DrawRectangleLinesEx(r, 1, (Color){0, 0, 0, 120});
        if (!L->read) DrawCircleV((Vector2){r.x + S(4), r.y + S(4)}, S(3.5f), WHITE);
        if (hot) {
            float fs = S(14);
            float tw = ui_text_w(L->title, fs);
            DrawRectangle((int)(r.x - tw - S(18)), (int)(r.y + S(4)), (int)(tw + S(12)), (int)(fs + S(8)), (Color){20, 22, 24, 235});
            ui_text(L->title, r.x - tw - S(12), r.y + S(8), fs, C_TXT);
            ui_tip_now(tfmt("%s\n\nClick to read. Right-click to dismiss.", L->title));
        }
        if (ui_click(r)) {
            L->read = 1;
            ui_open_dialog(DLG_LETTER, i, 0);
        }
        if (ui_rclick(r)) {
            L->read = 2;
            sfx_play(SFX_CANCEL, 0.6f, 1);
        }
        y -= lh + gap;
        shown++;
    }
}

static void colonist_bar(void) {
    int idx[64], n = 0;
    for (int i = 0; i < MAXPAWN && n < 64; i++)
        if (pawn_is_colonist(&G->pawns[i])) idx[n++] = i;
    if (!n) return;
    float pw = S(54), ph = S(54), gap = S(8);
    float scale = 1;
    float total = n * (pw + gap);
    float maxW = SW - S(420);
    if (total > maxW) scale = maxW / total;
    pw *= scale;
    ph *= scale;
    gap *= scale;
    total = n * (pw + gap) - gap;
    float x = (SW - total) * 0.5f, y = S(8);
    for (int k = 0; k < n; k++) {
        Pawn *p = &G->pawns[idx[k]];
        Rectangle r = {x + k * (pw + gap), y, pw, ph};
        ui_claim((Rectangle){r.x, r.y, r.width, r.height + S(16)});
        int hot = ui_hot((Rectangle){r.x, r.y, r.width, r.height + S(16)});
        int sel = pawn_selected(idx[k]);
        Color bg = {44, 50, 58, 200};
        if (p->mental) bg = (Color){140, 40, 36, 220};
        else if (p->mood < pawn_break_threshold(p, 1)) bg = (Color){120, 56, 40, 210};
        else if (p->mood < pawn_break_threshold(p, 0)) bg = (Color){110, 90, 46, 210};
        if (p->downed) bg = (Color){70, 70, 70, 220};
        DrawRectangleRec(r, bg);
        DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)r.height, (Color){255, 255, 255, 18}, (Color){0, 0, 0, 30});
        render_portrait(p, r);
        DrawRectangleLinesEx(r, sel ? S(2) : 1, sel ? WHITE : hot ? (Color){200, 200, 200, 255} : (Color){90, 96, 104, 255});
        float mf = clampf(p->mood, 0, 1);
        DrawRectangle((int)(r.x + 1), (int)(r.y + r.height - S(4)), (int)((r.width - 2) * mf), (int)S(3), mood_color(p->mood));
        const char *nm = pawn_name(p);
        float fs = S(12) * fminf(1, scale + 0.15f);
        float nw = ui_text_w(nm, fs);
        if (nw > pw + gap) nm = ui_shorten(nm, pw + gap, fs), nw = ui_text_w(nm, fs);
        ui_text(nm, r.x + (pw - nw) * 0.5f, r.y + ph + S(2), fs, sel ? WHITE : C_TXT);
        float ix = r.x + S(2);
        if (p->drafted) { render_sprite_fit(SP_ic_draft, (Rectangle){ix, r.y + S(2), S(15), S(15)}, WHITE); ix += S(15); }
        if (p->job.type == JB_SLEEP && p->job.stage >= 1) { render_sprite_fit(SP_ic_sleep, (Rectangle){ix, r.y + S(2), S(15), S(15)}, WHITE); ix += S(15); }
        if (pawn_needs_tend(p) || p->downed) { render_sprite_fit(SP_ic_medical, (Rectangle){ix, r.y + S(2), S(15), S(15)}, WHITE); ix += S(15); }
        if (p->food < 0.12f) { render_sprite_fit(SP_ic_food, (Rectangle){ix, r.y + S(2), S(15), S(15)}, C_BAD); ix += S(15); }
        if (p->idleT > 20 && !p->drafted && !p->downed) ui_text("idle", r.x + S(3), r.y + ph - S(17), S(11), C_WARN);
        ui_tip((Rectangle){r.x, r.y, r.width, r.height + S(16)},
               tfmt("%s\n%s\nMood: %.0f%%\n%s", pawn_full_name(p), p->mental ? MENTAL_NAMES[p->mental] : p->status, p->mood * 100, "Click to select, double-click to jump."));
        if (ui_click((Rectangle){r.x, r.y, r.width, r.height + S(16)})) {
            if (IsKeyDown(KEY_LEFT_SHIFT)) {
                if (!pawn_selected(idx[k]) && nSelPawns < 64) selPawns[nSelPawns++] = idx[k];
            } else ui_select_pawn(idx[k]);
            if (lastColClick == idx[k] && realTime - lastColClickT < 0.4f) ui_jump(pawn_tile(p));
            lastColClick = idx[k];
            lastColClickT = realTime;
            sfx_play(SFX_CLICK, 0.8f, 1.1f);
        }
    }
}

static void tile_readout(Camera2D cam) {
    if (ui_mouse_over_ui()) return;
    Vector2 w = GetScreenToWorld2D(GetMousePosition(), cam);
    int x = (int)floorf(w.x), y = (int)floorf(w.y);
    if (!INB(x, y)) return;
    int t = IDX(x, y);
    if (G->fog[t]) return;
    char lines[8][96];
    int n = 0;
    float light = map_glow(t);
    if (G->rock[t]) snprintf(lines[n++], 96, "%s%s", G->ore[t] ? ORE_NAMES[G->ore[t]] : ROCK_NAMES[G->rockType[t]], G->ore[t] ? " (ore)" : " (rock)");
    else {
        snprintf(lines[n++], 96, "%s%s", G->floor[t] ? FLOOR_NAMES[G->floor[t]] : TERRAIN_NAMES[G->terrain[t]],
                 !G->floor[t] && TERRAIN_FERT[G->terrain[t]] > 0 ? tfmt(" (fertility %.0f%%)", map_fertility(t) * 100) : "");
        snprintf(lines[n++], 96, "%.0f\xc2\xb0" "C   light %.0f%% (%s)", map_temp(t), light * 100, light < 0.3f ? "dark" : light < 0.5f ? "dim" : "lit");
    }
    if (G->roof[t]) snprintf(lines[n++], 96, "%s", G->roof[t] == ROOF_THICK ? "Overhead mountain" : G->roof[t] == ROOF_THIN ? "Thin rock roof" : "Roofed");
    if (G->snow[t] > 20) snprintf(lines[n++], 96, "Snow: %s", G->snow[t] > 160 ? "thick" : G->snow[t] > 80 ? "medium" : "light");
    int r = G->roomOf[t];
    if (r >= 0 && r < nRooms && !ROOMS[r].outdoors && !G->rock[t]) {
        Room *R = &ROOMS[r];
        snprintf(lines[n++], 96, "%s (%s)", room_role_name(R->role), room_imp_name(R->imp));
        snprintf(lines[n++], 96, "Space %d  beauty %.1f  clean %.1f", R->cells, R->beauty, R->clean);
    }
    if (G->zone[t]) snprintf(lines[n++], 96, "%s", G->zones[G->zone[t] - 1].name);
    float fs = S(13);
    float h = n * S(17) + S(10);
    float x0 = S(8), y0 = SH - S(34) - h - S(8);
    float wmax = 0;
    for (int i = 0; i < n; i++) wmax = fmaxf(wmax, ui_text_w(lines[i], fs));
    DrawRectangle((int)x0 - (int)S(4), (int)y0, (int)(wmax + S(16)), (int)h, (Color){0, 0, 0, 120});
    for (int i = 0; i < n; i++) ui_text(lines[i], x0 + S(4), y0 + S(5) + i * S(17), fs, i == 0 ? C_TXT : C_DIM);
}

void hud_draw(float dt, Camera2D *cam) {
    tab_bar();
    resource_readout();
    colonist_bar();
    time_panel();
    float bottom = SH - S(34) - S(84) - S(14);
    alerts_draw(bottom);
    letters_draw(bottom - alerts_count() * S(24) - S(10));
    messages_draw(S(170), S(10), dt);
    int anySel = nSelPawns || selItem >= 0 || selBld >= 0 || selZone >= 0 || selPlant >= 0;
    if (toolMode == TOOL_NONE && !anySel && openTab == TAB_NONE) tile_readout(*cam);
    if (G->devMode) ui_text("DEV MODE", S(170), SH - S(34) - S(22), S(13), C_INFO);
}

void ui_game(float dt, Camera2D *cam) {
    ui_begin();
    ui_layer(L_HUD);
    hud_draw(dt, cam);
    hud_inspect();
    if (openTab == TAB_ARCH) hud_architect();
    ui_layer(L_TAB);
    tabs_draw();
    ui_layer(L_DLG);
    dialogs_draw();
    if (G->devMode) dev_panel();
    ui_float_menu_draw();
    ui_end();
}

int ui_blocked(void) { return openDialog == DLG_TRADE || openDialog == DLG_SAVE || openDialog == DLG_LOAD || openDialog == DLG_OPTIONS || openDialog == DLG_CONFIRM_MENU || openDialog == DLG_CONFIRM_QUIT || (openTab == TAB_MENU); }
