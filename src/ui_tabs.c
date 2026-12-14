#include "ui.h"

float ui_text_wb(const char *s, float size);
extern int fmResultKind, fmResultCode, fmResultArg;
extern char msgHistory[60][160];
extern int msgHistoryTick[60], nMsgHistory;
extern int quitRequested;

static const char *MED_NAMES[4] = {"No medicine", "Herbal or worse", "Normal or worse", "Best available"};
static const char *AREA_NAMES[5] = {"Unrestricted", "Home", "Area 1", "Area 2", "Area 3"};
static const char *SCH_NAMES[4] = {"Anything", "Work", "Recreation", "Sleep"};
static const Color SCH_COLS[4] = {{88, 92, 98, 255}, {200, 170, 80, 255}, {110, 150, 220, 255}, {70, 80, 150, 255}};

static float scrollWork, scrollSched, scrollAssign, scrollAnimals, scrollWild, scrollHist, scrollRes, scrollBills, scrollStore, scrollTrade, scrollFac;
static int schedBrush = SCH_WORK;
static int selResearch = -1;
static int histTab;

void ui_open_dialog(int d, int a, int b) {
    openDialog = d;
    dlgArg = a;
    dlgArg2 = b;
    scrollBills = scrollStore = scrollTrade = 0;
    sfx_play(SFX_CLICK, 0.8f, 1);
}
void ui_open_letter(int i) { ui_open_dialog(DLG_LETTER, i, 0); }
void ui_open_dialog_ext(int kind, int arg) {
    if (kind == 1) ui_open_dialog(DLG_LETTER, arg, 0);
}

static int colonists(int *out, int max) {
    int n = 0;
    for (int i = 0; i < MAXPAWN && n < max; i++)
        if (pawn_is_colonist(&G->pawns[i])) out[n++] = i;
    return n;
}

static Rectangle tab_rect(float w, float h) {
    w = fminf(w, SW - S(20));
    h = fminf(h, SH - S(34) - S(80));
    return (Rectangle){S(6), SH - S(34) - h - S(4), w, h};
}

static void name_cell(Rectangle r, int pi) {
    Pawn *p = &G->pawns[pi];
    int hot = ui_hot(r);
    if (hot) DrawRectangleRec(r, (Color){255, 255, 255, 14});
    Rectangle port = {r.x + S(2), r.y + S(1), r.height - S(2), r.height - S(2)};
    render_portrait(p, port);
    ui_text_fit(pawn_name(p), r.x + r.height + S(6), r.y + (r.height - S(14)) * 0.5f - 1, r.width - r.height - S(8), S(14), pawn_selected(pi) ? WHITE : C_TXT);
    if (ui_click(r)) {
        ui_select_pawn(pi);
        ui_jump(pawn_tile(p));
    }
}

static void tab_work(void) {
    int cols[64];
    int n = colonists(cols, 64);
    float nameW = S(150), cw = S(36), rh = S(30), headH = S(56);
    Rectangle r = tab_rect(nameW + WK_COUNT * cw + S(40), headH + n * rh + S(90));
    if (ui_window_titled(r, "Work")) { openTab = TAB_NONE; return; }
    float x0 = r.x + S(12) + nameW, y0 = r.y + S(40);
    for (int w = 0; w < WK_COUNT; w++) {
        float cx = x0 + w * cw + cw * 0.5f;
        float ly = y0 + (w % 2 ? S(20) : S(2));
        const char *nm = WORKS[w].name;
        float tw = ui_text_w(nm, S(12.5f));
        ui_text(nm, cx - tw * 0.5f, ly, S(12.5f), C_TXT);
        DrawLine((int)cx, (int)(ly + S(15)), (int)cx, (int)(y0 + headH - S(2)), (Color){90, 94, 100, 255});
        ui_tip((Rectangle){cx - tw * 0.5f, ly, tw, S(16)}, tfmt("%s\n%s", WORKS[w].name, WORKS[w].desc));
    }
    float y = y0 + headH;
    Rectangle body = {r.x, y, r.width, r.y + r.height - y - S(44)};
    ui_wheel(body, &scrollWork, n * rh - body.height);
    ui_scissor(body);
    for (int k = 0; k < n; k++) {
        Pawn *p = &G->pawns[cols[k]];
        float ry = y + k * rh - scrollWork;
        if (k & 1) DrawRectangle((int)r.x + 1, (int)ry, (int)r.width - 2, (int)rh, (Color){255, 255, 255, 6});
        name_cell((Rectangle){r.x + S(8), ry, nameW, rh}, cols[k]);
        for (int w = 0; w < WK_COUNT; w++) {
            Rectangle c = {x0 + w * cw + S(3), ry + S(3), cw - S(6), rh - S(6)};
            int dis = (p->noWork >> w) & 1;
            if (dis) {
                DrawRectangleRec(c, (Color){30, 31, 33, 255});
                ui_tip(c, tfmt("%s is incapable of %s.", pawn_name(p), WORKS[w].work));
                continue;
            }
            int hot = ui_hot(c);
            DrawRectangleRec(c, hot ? (Color){62, 66, 72, 255} : (Color){44, 47, 51, 255});
            DrawRectangleLinesEx(c, 1, (Color){80, 85, 90, 255});
            int pr = p->pri[w];
            if (pr) {
                static const Color pc[5] = {{0, 0, 0, 0}, {120, 230, 110, 255}, {220, 220, 120, 255}, {200, 190, 160, 255}, {160, 160, 160, 255}};
                ui_text_c(tfmt("%d", pr), c, S(15), pc[pr]);
            }
            int sk = WORKS[w].skills[0];
            if (sk >= 0) {
                float f = p->skill[sk] / 20.0f;
                DrawRectangle((int)(c.x + 2), (int)(c.y + c.height - S(3)), (int)((c.width - 4) * f), (int)S(2), (Color){170, 170, 120, 160});
                if (p->passion[sk]) render_sprite_fit(p->passion[sk] == 2 ? SP_ic_passion2 : SP_ic_passion1, (Rectangle){c.x + c.width - S(11), c.y + S(1), S(10), S(10)}, WHITE);
            }
            ui_tip(c, tfmt("%s: %s\nPriority %s. 1 is done first.\nClick to raise, right-click to lower.%s", pawn_name(p), WORKS[w].name, pr ? tfmt("%d", pr) : "off",
                           sk >= 0 ? tfmt("\n%s skill %d", SKILL_NAMES[sk], p->skill[sk]) : ""));
            if (ui_click(c)) p->pri[w] = (uint8_t)(pr == 0 ? 4 : pr == 1 ? 0 : pr - 1);
            if (ui_rclick(c)) p->pri[w] = (uint8_t)(pr == 0 ? 1 : pr == 4 ? 0 : pr + 1);
        }
    }
    ui_unscissor();
    ui_text_wrap("Each colonist does the job with the lowest number first. Jobs with the same number go left to right. Blank means never.",
                 (Rectangle){r.x + S(12), r.y + r.height - S(36), r.width - S(24), S(36)}, S(12.5f), C_DIM, 1);
}

static void tab_schedule(void) {
    int cols[64];
    int n = colonists(cols, 64);
    float nameW = S(150), cw = S(26), rh = S(30);
    Rectangle r = tab_rect(nameW + 24 * cw + S(40), S(110) + n * rh + S(40));
    if (ui_window_titled(r, "Schedule")) { openTab = TAB_NONE; return; }
    float bx = r.x + S(14), by = r.y + S(40);
    for (int b = 0; b < 4; b++) {
        Rectangle br = {bx + b * S(120), by, S(112), S(26)};
        DrawRectangleRec(br, SCH_COLS[b]);
        if (schedBrush == b) DrawRectangleLinesEx(br, S(2), WHITE);
        ui_text_c(SCH_NAMES[b], br, S(13.5f), WHITE);
        if (ui_click(br)) schedBrush = b;
    }
    float x0 = r.x + S(12) + nameW, y = by + S(44);
    for (int h = 0; h < 24; h++) ui_text_c(tfmt("%d", h), (Rectangle){x0 + h * cw, y, cw, S(16)}, S(12), C_DIM);
    y += S(20);
    for (int k = 0; k < n; k++) {
        Pawn *p = &G->pawns[cols[k]];
        float ry = y + k * rh;
        name_cell((Rectangle){r.x + S(8), ry, nameW, rh}, cols[k]);
        for (int h = 0; h < 24; h++) {
            Rectangle c = {x0 + h * cw + 1, ry + S(3), cw - 2, rh - S(6)};
            DrawRectangleRec(c, SCH_COLS[p->sched[h]]);
            if (ui_hot(c)) {
                DrawRectangleLinesEx(c, 1, WHITE);
                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) p->sched[h] = (uint8_t)schedBrush;
            }
        }
        int hr = hour_of(G->tick);
        DrawRectangleLinesEx((Rectangle){x0 + hr * cw, ry + S(2), cw, rh - S(4)}, 1, (Color){255, 255, 255, 90});
    }
    ui_claim(r);
}

static void tab_assign(void) {
    int cols[64];
    int n = colonists(cols, 64);
    float nameW = S(170), rh = S(32);
    Rectangle r = tab_rect(S(640), S(100) + n * rh);
    if (ui_window_titled(r, "Assign")) { openTab = TAB_NONE; return; }
    float y = r.y + S(44);
    ui_text_b("Allowed area", r.x + S(20) + nameW, y, S(14), C_TXT);
    ui_text_b("Medicine", r.x + S(20) + nameW + S(220), y, S(14), C_TXT);
    y += S(24);
    for (int k = 0; k < n; k++) {
        Pawn *p = &G->pawns[cols[k]];
        float ry = y + k * rh;
        name_cell((Rectangle){r.x + S(8), ry, nameW, rh - S(2)}, cols[k]);
        Rectangle a = {r.x + S(20) + nameW, ry + S(3), S(200), rh - S(8)};
        if (ui_button(a, AREA_NAMES[clampi(p->areaMask, 0, 4)], 1)) {
            char labels[5][64];
            int codes[5];
            for (int i = 0; i < 5; i++) {
                str_copy(labels[i], AREA_NAMES[i], 64);
                codes[i] = i;
            }
            ui_float_menu_open((const char(*)[64])labels, codes, 5, 6, cols[k]);
        }
        Rectangle m = {a.x + S(220), a.y, S(190), a.height};
        if (ui_button(m, MED_NAMES[clampi(p->medPolicy, 0, 3)], 1)) {
            char labels[4][64];
            int codes[4];
            for (int i = 0; i < 4; i++) {
                str_copy(labels[i], MED_NAMES[i], 64);
                codes[i] = i;
            }
            ui_float_menu_open((const char(*)[64])labels, codes, 4, 3, cols[k]);
        }
    }
    ui_text_wrap("Draw areas with Architect > Zone. Colonists only go inside their allowed area, unless drafted.", (Rectangle){r.x + S(12), r.y + r.height - S(30), r.width - S(24), S(30)}, S(12.5f), C_DIM, 1);
}

static void tab_animals(void) {
    int idx[MAXPAWN], n = 0;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (p->used && !p->dead && p->kind == KND_ANIMAL && p->faction == FAC_PLAYER && p->tame) idx[n++] = i;
    }
    float rh = S(30);
    Rectangle r = tab_rect(S(720), S(110) + fmaxf(1, n) * rh);
    if (ui_window_titled(r, "Animals")) { openTab = TAB_NONE; return; }
    float y = r.y + S(44);
    float c1 = r.x + S(200), c2 = c1 + S(130), c3 = c2 + S(180), c4 = c3 + S(150);
    ui_text_b("Species", c1, y, S(13.5f), C_TXT);
    ui_text_b("Master", c2, y, S(13.5f), C_TXT);
    ui_text_b("Allowed area", c3, y, S(13.5f), C_TXT);
    ui_text_b("Slaughter", c4, y, S(13.5f), C_TXT);
    y += S(24);
    if (!n) ui_text("No tame animals. Tame wild animals with Architect > Orders > Tame.", r.x + S(14), y + S(6), S(13.5f), C_DIM);
    Rectangle body = {r.x, y, r.width, r.y + r.height - y - S(8)};
    ui_wheel(body, &scrollAnimals, n * rh - body.height);
    ui_scissor(body);
    for (int k = 0; k < n; k++) {
        Pawn *p = &G->pawns[idx[k]];
        float ry = y + k * rh - scrollAnimals;
        name_cell((Rectangle){r.x + S(8), ry, S(180), rh - S(2)}, idx[k]);
        ui_text(SPECIES[p->species].name, c1, ry + S(7), S(13.5f), C_DIM);
        const char *ms = p->master >= 0 && G->pawns[p->master].used ? pawn_name(&G->pawns[p->master]) : "None";
        if (ui_button((Rectangle){c2, ry + S(3), S(160), rh - S(8)}, ms, 1)) {
            char labels[24][64];
            int codes[24], m = 0;
            str_copy(labels[m], "None", 64);
            codes[m++] = -1;
            for (int i = 0; i < MAXPAWN && m < 24; i++)
                if (pawn_is_colonist(&G->pawns[i]) && !(G->pawns[i].noWork & (1u << WK_HANDLE))) {
                    str_copy(labels[m], pawn_name(&G->pawns[i]), 64);
                    codes[m++] = i;
                }
            ui_float_menu_open((const char(*)[64])labels, codes, m, 7, idx[k]);
        }
        if (ui_button((Rectangle){c3, ry + S(3), S(130), rh - S(8)}, AREA_NAMES[clampi(p->areaMask, 0, 4)], 1)) {
            char labels[5][64];
            int codes[5];
            for (int i = 0; i < 5; i++) {
                str_copy(labels[i], AREA_NAMES[i], 64);
                codes[i] = i;
            }
            ui_float_menu_open((const char(*)[64])labels, codes, 5, 6, idx[k]);
        }
        if (ui_checkbox((Rectangle){c4, ry + S(2), S(60), rh - S(4)}, p->pdesig == PD_SLAUGHTER, NULL)) p->pdesig = p->pdesig == PD_SLAUGHTER ? PD_NONE : PD_SLAUGHTER;
    }
    ui_unscissor();
}

static void tab_wild(void) {
    int idx[MAXPAWN], n = 0;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (p->used && !p->dead && p->kind == KND_ANIMAL && p->faction == FAC_WILD && !G->fog[pawn_tile(p)]) idx[n++] = i;
    }
    float rh = S(28);
    Rectangle r = tab_rect(S(760), S(110) + fmaxf(1, n) * rh);
    if (ui_window_titled(r, "Wildlife")) { openTab = TAB_NONE; return; }
    float y = r.y + S(44);
    float c1 = r.x + S(170), c2 = c1 + S(110), c3 = c2 + S(110), c4 = c3 + S(120), c5 = c4 + S(90), c6 = c5 + S(90);
    ui_text_b("Wildness", c1, y, S(13.5f), C_TXT);
    ui_text_b("Body size", c2, y, S(13.5f), C_TXT);
    ui_text_b("Revenge", c3, y, S(13.5f), C_TXT);
    ui_text_b("Hunt", c4, y, S(13.5f), C_TXT);
    ui_text_b("Tame", c5, y, S(13.5f), C_TXT);
    ui_text_b("Status", c6, y, S(13.5f), C_TXT);
    y += S(24);
    Rectangle body = {r.x, y, r.width, r.y + r.height - y - S(8)};
    ui_wheel(body, &scrollWild, n * rh - body.height);
    ui_scissor(body);
    for (int k = 0; k < n; k++) {
        Pawn *p = &G->pawns[idx[k]];
        const SpeciesDef *S_ = &SPECIES[p->species];
        float ry = y + k * rh - scrollWild;
        Rectangle nr = {r.x + S(8), ry, S(155), rh - S(2)};
        if (ui_hot(nr)) DrawRectangleRec(nr, (Color){255, 255, 255, 14});
        ui_text_fit(p->first[0] ? tfmt("%s (%s)", p->first, S_->name) : S_->name, nr.x + S(4), ry + S(6), nr.width - S(6), S(13.5f), C_TXT);
        if (ui_click(nr)) {
            ui_select_pawn(idx[k]);
            ui_jump(pawn_tile(p));
        }
        ui_text(tfmt("%.0f%%", S_->wild * 100), c1, ry + S(6), S(13.5f), C_DIM);
        ui_text(tfmt("%.2f", S_->size), c2, ry + S(6), S(13.5f), C_DIM);
        ui_text(tfmt("%.0f%%", S_->manhunt * 100), c3, ry + S(6), S(13.5f), S_->manhunt > 0.2f ? C_BAD : C_DIM);
        if (ui_checkbox((Rectangle){c4, ry + S(2), S(50), rh - S(4)}, p->pdesig == PD_HUNT, NULL)) p->pdesig = p->pdesig == PD_HUNT ? PD_NONE : PD_HUNT;
        if (ui_checkbox((Rectangle){c5, ry + S(2), S(50), rh - S(4)}, p->pdesig == PD_TAME, NULL)) p->pdesig = p->pdesig == PD_TAME ? PD_NONE : PD_TAME;
        ui_text_fit(p->mental == MS_MANHUNTER ? "Manhunter!" : S_->predator ? "Predator" : "", c6, ry + S(6), S(100), S(13), p->mental ? C_BAD : C_WARN);
    }
    ui_unscissor();
}

static void research_unlocks(int r, char *out, int n) {
    out[0] = 0;
    int cnt = 0;
    for (int d = 1; d < BD_COUNT; d++)
        if (BLDS[d].research == r && !(BLDS[d].flags & BF_NOPLAYER)) {
            strncat(out, tfmt("%s%s", cnt++ ? ", " : "", BLDS[d].name), n - strlen(out) - 1);
        }
    for (int k = 0; k < RC_COUNT; k++)
        if (RECIPES[k].research == r) strncat(out, tfmt("%s%s", cnt++ ? ", " : "", RECIPES[k].name), n - strlen(out) - 1);
    for (int f = 1; f < FL_COUNT; f++)
        if (FLOOR_RESEARCH[f] == r) strncat(out, tfmt("%s%s", cnt++ ? ", " : "", FLOOR_NAMES[f]), n - strlen(out) - 1);
    for (int p = 1; p < PL_COUNT; p++)
        if (PLANTS[p].research == r && PLANTS[p].sowable) strncat(out, tfmt("%s%s", cnt++ ? ", " : "", PLANTS[p].name), n - strlen(out) - 1);
}

static void tab_research(void) {
    Rectangle r = tab_rect(SW - S(20), S(720));
    if (ui_window_titled(r, "Research")) { openTab = TAB_NONE; return; }
    float infoW = S(300);
    Rectangle info = {r.x + S(10), r.y + S(40), infoW, r.height - S(50)};
    DrawRectangleRec(info, (Color){36, 39, 43, 255});
    int sr = selResearch >= 0 ? selResearch : G->curResearch;
    if (sr >= 0) {
        const ResearchDef *R = &RESEARCH[sr];
        float x = info.x + S(12), y = info.y + S(12);
        ui_text_b(R->name, x, y, S(18), C_TXT);
        y += S(28);
        y += ui_text_wrap(R->desc, (Rectangle){x, y, infoW - S(24), S(200)}, S(13.5f), C_DIM, 1) + S(10);
        static const char *tech[] = {"Neolithic", "Medieval", "Industrial", "Spacer"};
        ui_text(tfmt("Tech level: %s", tech[clampi(R->tech, 0, 3)]), x, y, S(13), C_DIM);
        y += S(18);
        float cost = R->cost * (G->scenario == SCN_TRIBE && R->tech >= 2 ? 1.5f : 1.0f);
        ui_text(tfmt("Cost: %.0f", cost), x, y, S(13), C_DIM);
        y += S(18);
        if (R->bench) {
            ui_text("Needs a hi-tech research bench.", x, y, S(13), C_WARN);
            y += S(18);
        }
        for (int k = 0; k < 2; k++)
            if (R->pre[k] >= 0) {
                ui_text(tfmt("Requires: %s", RESEARCH[R->pre[k]].name), x, y, S(13), G->researched[R->pre[k]] ? C_GOOD : C_BAD);
                y += S(18);
            }
        y += S(8);
        char un[600];
        research_unlocks(sr, un, sizeof un);
        if (un[0]) {
            ui_text_b("Unlocks", x, y, S(14), C_TXT);
            y += S(20);
            y += ui_text_wrap(un, (Rectangle){x, y, infoW - S(24), S(200)}, S(13), C_TXT, 1) + S(8);
        }
        float prog = G->research[sr] / cost;
        Rectangle pb = {x, info.y + info.height - S(80), infoW - S(24), S(22)};
        ui_bar(pb, G->researched[sr] ? 1 : prog, (Color){90, 140, 200, 255});
        ui_text_c(G->researched[sr] ? "Finished" : tfmt("%.0f / %.0f", G->research[sr], cost), pb, S(13), WHITE);
        Rectangle sb = {x, info.y + info.height - S(48), infoW - S(24), S(32)};
        int can = research_available(sr);
        if (G->researched[sr]) ui_text_c("Already researched", sb, S(14), C_GOOD);
        else if (G->curResearch == sr) ui_text_c("Researching now", sb, S(14), C_INFO);
        else if (ui_button(sb, can ? "Research" : "Locked", can)) {
            G->curResearch = sr;
            sfx_play(SFX_RESEARCH, 0.6f, 1);
        }
        if (G->devMode && !G->researched[sr] && ui_button((Rectangle){sb.x, sb.y - S(70), sb.width, S(24)}, "Dev: finish now", 1)) {
            G->researched[sr] = 1;
            G->research[sr] = cost;
            if (G->curResearch == sr) G->curResearch = -1;
        }
    } else ui_text_wrap("Pick a project on the right. Researchers work on it at a research bench.", (Rectangle){info.x + S(12), info.y + S(12), infoW - S(24), S(80)}, S(13.5f), C_DIM, 1);
    Rectangle tree = {info.x + infoW + S(10), r.y + S(40), r.width - infoW - S(30), r.height - S(50)};
    DrawRectangleRec(tree, (Color){24, 26, 29, 255});
    int maxX = 0, maxY = 0;
    for (int k = 0; k < RS_COUNT; k++) {
        if (RESEARCH[k].gx > maxX) maxX = RESEARCH[k].gx;
        if (RESEARCH[k].gy > maxY) maxY = RESEARCH[k].gy;
    }
    float gx = fminf(S(200), (tree.width - S(40)) / (maxX + 0.85f));
    float nw = fminf(S(160), gx - S(28)), nh = S(46), gy = S(58);
    float contentH = (maxY + 1) * gy + S(20);
    ui_wheel(tree, &scrollRes, contentH - tree.height);
    ui_scissor(tree);
    float ox = tree.x + S(14), oy = tree.y + S(12) - scrollRes;
    for (int k = 0; k < RS_COUNT; k++) {
        const ResearchDef *R = &RESEARCH[k];
        for (int q = 0; q < 2; q++) {
            int pr = R->pre[q];
            if (pr < 0) continue;
            const ResearchDef *P = &RESEARCH[pr];
            Vector2 a = {ox + P->gx * gx + nw, oy + P->gy * gy + nh * 0.5f}, b = {ox + R->gx * gx, oy + R->gy * gy + nh * 0.5f};
            Color lc = G->researched[pr] ? (Color){150, 170, 190, 200} : (Color){80, 86, 92, 200};
            float mx = (a.x + b.x) * 0.5f;
            DrawLineEx(a, (Vector2){mx, a.y}, S(2), lc);
            DrawLineEx((Vector2){mx, a.y}, (Vector2){mx, b.y}, S(2), lc);
            DrawLineEx((Vector2){mx, b.y}, b, S(2), lc);
        }
    }
    for (int k = 0; k < RS_COUNT; k++) {
        const ResearchDef *R = &RESEARCH[k];
        Rectangle n = {ox + R->gx * gx, oy + R->gy * gy, nw, nh};
        int done = G->researched[k], av = research_available(k), cur = G->curResearch == k;
        int hot = ui_hot(n) && CheckCollisionPointRec(GetMousePosition(), tree);
        Color bg = done ? (Color){58, 92, 70, 255} : cur ? (Color){60, 90, 140, 255} : av ? (Color){58, 64, 72, 255} : (Color){38, 40, 44, 255};
        if (hot) bg = (Color){(unsigned char)(bg.r + 22), (unsigned char)(bg.g + 22), (unsigned char)(bg.b + 22), 255};
        DrawRectangleRec(n, bg);
        DrawRectangleLinesEx(n, selResearch == k ? S(2) : 1, selResearch == k ? WHITE : (Color){100, 106, 112, 255});
        ui_text_fit(R->name, n.x + S(8), n.y + S(6), nw - S(12), S(13.5f), av || done ? C_TXT : C_DIM2);
        float cost = R->cost * (G->scenario == SCN_TRIBE && R->tech >= 2 ? 1.5f : 1.0f);
        if (!done) {
            float f = G->research[k] / cost;
            DrawRectangle((int)(n.x + S(8)), (int)(n.y + nh - S(12)), (int)((nw - S(16)) * f), (int)S(4), (Color){120, 170, 230, 255});
            ui_text(tfmt("%.0f", cost), n.x + S(8), n.y + S(23), S(12), C_DIM);
        } else ui_text("done", n.x + S(8), n.y + S(23), S(12), C_GOOD);
        if (hot && ui_click(n)) {
            static float lastT;
            static int lastK = -1;
            if (lastK == k && GetTime() - lastT < 0.4 && av) {
                G->curResearch = k;
                sfx_play(SFX_RESEARCH, 0.6f, 1);
            }
            lastK = k;
            lastT = (float)GetTime();
            selResearch = k;
            sfx_play(SFX_CLICK, 0.8f, 1);
        }
    }
    ui_unscissor();
}

static void tab_factions(void) {
    Rectangle r = tab_rect(S(700), S(360));
    if (ui_window_titled(r, "Factions")) { openTab = TAB_NONE; return; }
    float y = r.y + S(46);
    for (int f = 1; f < FAC_COUNT; f++) {
        if (f == FAC_WILD) continue;
        Faction *F = &G->fac[f];
        DrawRectangle((int)(r.x + S(14)), (int)(y + S(4)), (int)S(14), (int)S(30), F->color);
        ui_text_b(F->name, r.x + S(38), y, S(16), C_TXT);
        static const char *kinds[FAC_COUNT] = {"", "Pirates", "Tribe", "Outlanders", "Machines", ""};
        ui_text(tfmt("%s, led by %s", kinds[f], f == FAC_MECH ? "nobody" : F->leader), r.x + S(38), y + S(20), S(13), C_DIM);
        const char *rel = F->hostile ? "Hostile" : F->goodwill >= 75 ? "Ally" : "Neutral";
        ui_text_b(rel, r.x + S(430), y + S(8), S(15), F->hostile ? C_BAD : F->goodwill >= 75 ? C_GOOD : C_TXT);
        ui_text(tfmt("goodwill %+d", F->goodwill), r.x + S(540), y + S(10), S(13.5f), C_DIM);
        y += S(56);
    }
    (void)scrollFac;
}

static void tab_history(void) {
    Rectangle r = tab_rect(S(760), S(560));
    if (ui_window_titled(r, "History")) { openTab = TAB_NONE; return; }
    const char *tabs[3] = {"Messages", "Letters", "Statistics"};
    for (int k = 0; k < 3; k++)
        if (ui_button_flat((Rectangle){r.x + S(14) + k * S(120), r.y + S(40), S(114), S(26)}, tabs[k], histTab == k)) histTab = k, scrollHist = 0;
    Rectangle body = {r.x + S(10), r.y + S(74), r.width - S(20), r.height - S(84)};
    DrawRectangleRec(body, (Color){24, 26, 29, 255});
    float y = body.y + S(8);
    if (histTab == 0) {
        ui_wheel(body, &scrollHist, nMsgHistory * S(20) - body.height + S(20));
        ui_scissor(body);
        for (int i = 0; i < nMsgHistory; i++) {
            float ry = y + i * S(20) - scrollHist;
            ui_text(date_string(msgHistoryTick[i]), body.x + S(10), ry, S(12), C_DIM2);
            ui_text_fit(msgHistory[i], body.x + S(190), ry, body.width - S(200), S(13), C_TXT);
        }
        ui_unscissor();
    } else if (histTab == 1) {
        ui_wheel(body, &scrollHist, G->nletters * S(26) - body.height + S(20));
        ui_scissor(body);
        for (int i = G->nletters - 1, k = 0; i >= 0; i--, k++) {
            Letter *L = &G->letters[i];
            Rectangle row = {body.x + S(4), y + k * S(26) - scrollHist, body.width - S(8), S(24)};
            int hot = ui_hot(row);
            if (hot) DrawRectangleRec(row, (Color){255, 255, 255, 14});
            Color c = L->type == LT_THREAT ? C_BAD : L->type == LT_GOOD ? C_INFO : L->type == LT_DEATH ? C_DIM : C_TXT;
            ui_text(date_string(L->tick), row.x + S(6), row.y + S(5), S(12), C_DIM2);
            ui_text_fit(L->title, row.x + S(186), row.y + S(4), row.width - S(190), S(14), c);
            if (ui_click(row)) ui_open_dialog(DLG_LETTER, i, 0);
        }
        ui_unscissor();
    } else {
        int col = 0, prisoners = 0, animals = 0;
        for (int i = 0; i < MAXPAWN; i++) {
            Pawn *p = &G->pawns[i];
            if (pawn_is_colonist(p)) col++;
            if (p->used && !p->dead && p->prisoner) prisoners++;
            if (p->used && !p->dead && p->kind == KND_ANIMAL && p->tame && p->faction == FAC_PLAYER) animals++;
        }
        float x = body.x + S(16);
        struct { const char *k; const char *v; } st[] = {
            {"Colony", G->colonyName},
            {"Days survived", tfmt("%d", (int)(G->tick / TICKS_DAY))},
            {"Date", date_string(G->tick)},
            {"Colonists", tfmt("%d", col)},
            {"Prisoners", tfmt("%d", prisoners)},
            {"Tame animals", tfmt("%d", animals)},
            {"Colony wealth", tfmt("%d silver (items %d, buildings %d)", G->wealthItems + G->wealthBlds, G->wealthItems, G->wealthBlds)},
            {"Raids survived", tfmt("%d", G->raids)},
            {"Colonists lost", tfmt("%d", G->deaths)},
            {"People who joined", tfmt("%d", G->joins)},
            {"Storyteller", tfmt("%s, %s", STORY_NAMES[G->storyteller], DIFF_NAMES[clampi(G->difficulty, 0, 5)])},
            {"Biome", BIOMES[G->biome].name},
        };
        for (unsigned i = 0; i < sizeof st / sizeof st[0]; i++) {
            ui_text(st[i].k, x, y, S(14), C_DIM);
            ui_text(st[i].v, x + S(200), y, S(14), C_TXT);
            y += S(24);
        }
    }
}

static void tab_menu(void) {
    float w = S(320), h = S(392);
    Rectangle r = {(SW - w) * 0.5f, (SH - h) * 0.5f, w, h};
    DrawRectangle(0, 0, SW, SH, (Color){0, 0, 0, 90});
    if (ui_window_titled(r, "Menu")) { openTab = TAB_NONE; return; }
    float y = r.y + S(48), bw = w - S(40), bh = S(38);
    if (ui_button((Rectangle){r.x + S(20), y, bw, bh}, "Resume", 1)) openTab = TAB_NONE;
    y += bh + S(8);
    if (ui_button((Rectangle){r.x + S(20), y, bw, bh}, "Save", 1)) { openTab = TAB_NONE; ui_open_dialog(DLG_SAVE, 0, 0); }
    y += bh + S(8);
    if (ui_button((Rectangle){r.x + S(20), y, bw, bh}, "Load", 1)) { openTab = TAB_NONE; ui_open_dialog(DLG_LOAD, 0, 0); }
    y += bh + S(8);
    if (ui_button((Rectangle){r.x + S(20), y, bw, bh}, "Options", 1)) { openTab = TAB_NONE; ui_open_dialog(DLG_OPTIONS, 0, 0); }
    y += bh + S(8);
    if (ui_button((Rectangle){r.x + S(20), y, bw, bh}, "Save and quit to title", 1)) {
        save_game(0);
        openTab = TAB_NONE;
        game_title_map();
        screen = SCR_TITLE;
    }
    y += bh + S(8);
    if (ui_button((Rectangle){r.x + S(20), y, bw, bh}, "Save and quit to desktop", 1)) {
        save_game(0);
        quitRequested = 1;
    }
    y += bh + S(14);
    int us = upd_state();
    const char *ut = us == U_READY ? tfmt("Update %s ready. Restart to install.", upd_remote()) : us == U_DOWNLOADING ? "Downloading update..." : us == U_CHECKING ? "Checking for updates..." : tfmt("Version %s", GAME_VERSION);
    ui_text_c(ut, (Rectangle){r.x, y, w, S(20)}, S(13), us == U_READY ? C_GOOD : C_DIM);
}

void tabs_draw(void) {
    switch (openTab) {
    case TAB_WORK: tab_work(); break;
    case TAB_SCHED: tab_schedule(); break;
    case TAB_ASSIGN: tab_assign(); break;
    case TAB_ANIMALS: tab_animals(); break;
    case TAB_WILD: tab_wild(); break;
    case TAB_RESEARCH: tab_research(); break;
    case TAB_FACTIONS: tab_factions(); break;
    case TAB_HISTORY: tab_history(); break;
    case TAB_MENU: tab_menu(); break;
    }
}

static void dlg_letter(void) {
    if (dlgArg < 0 || dlgArg >= G->nletters) { openDialog = DLG_NONE; return; }
    Letter *L = &G->letters[dlgArg];
    float w = S(560);
    float th = (float)ui_text_wrap(L->text, (Rectangle){0, 0, w - S(48), 9999}, S(14.5f), WHITE, 0);
    float h = S(70) + th + S(80);
    Rectangle r = {(SW - w) * 0.5f, (SH - h) * 0.42f, w, h};
    if (ui_window_titled(r, L->title)) { openDialog = DLG_NONE; return; }
    Color bar = L->type == LT_THREAT ? (Color){196, 58, 46, 255} : L->type == LT_GOOD ? (Color){74, 150, 210, 255} : L->type == LT_DEATH ? (Color){90, 90, 94, 255} : (Color){196, 190, 170, 255};
    DrawRectangle((int)r.x, (int)(r.y + S(38)), (int)r.width, (int)S(3), bar);
    ui_text_wrap(L->text, (Rectangle){r.x + S(24), r.y + S(56), w - S(48), th + S(10)}, S(14.5f), C_TXT, 1);
    float by = r.y + h - S(52), bw = S(150), bh = S(36);
    if (L->choice == LC_FUGITIVE) {
        if (ui_button((Rectangle){r.x + w - bw * 2 - S(36), by, bw, bh}, "Take them in", 1)) {
            letter_resolve_fugitive(dlgArg, 1);
            openDialog = DLG_NONE;
        }
        if (ui_button((Rectangle){r.x + w - bw - S(24), by, bw, bh}, "Turn them away", 1)) {
            letter_resolve_fugitive(dlgArg, 0);
            openDialog = DLG_NONE;
        }
        return;
    }
    if (L->tile >= 0 && ui_button((Rectangle){r.x + S(24), by, bw, bh}, "Jump to", 1)) {
        int t = L->tile;
        if (L->pawn >= 0 && L->pawn < MAXPAWN && G->pawns[L->pawn].used && !G->pawns[L->pawn].dead) {
            t = pawn_tile(&G->pawns[L->pawn]);
            ui_select_pawn(L->pawn);
        }
        ui_jump(t);
        openDialog = DLG_NONE;
        L->read = 2;
    }
    if (ui_button((Rectangle){r.x + w - bw - S(24), by, bw, bh}, "OK", 1) || IsKeyPressed(KEY_ENTER)) {
        openDialog = DLG_NONE;
        L->read = 2;
    }
}

static int bill_add_menu(int bench) {
    char labels[24][64];
    int codes[24], n = 0;
    for (int k = 0; k < RC_COUNT && n < 24; k++) {
        if (!bench_accepts_recipe(bench, k) || !recipe_available(k)) continue;
        str_copy(labels[n], RECIPES[k].name, 64);
        codes[n++] = k;
    }
    if (n) ui_float_menu_open((const char(*)[64])labels, codes, n, 9, bench);
    return n;
}

static const char *ing_desc(const RecipeDef *R) {
    static char buf[200];
    buf[0] = 0;
    for (int s = 0; s < 3; s++) {
        int t = R->ingType[s];
        if (!t) continue;
        const char *nm = t == ING_ITEM ? ITEMS[R->ingItem[s]].plural : t == ING_RAWFOOD ? "raw food" : t == ING_MEAT ? "meat" : t == ING_VEG ? "vegetables" : t == ING_CORPSE ? "a corpse" : t == ING_CHUNK ? "a stone chunk" : t == ING_TEXTILE ? "fabric" : t == ING_METAL ? "metal" : t == ING_ARTSTUFF ? "stone, wood or metal" : "wood";
        int nutr = t == ING_RAWFOOD || t == ING_MEAT || t == ING_VEG;
        if (buf[0]) strcat(buf, " + ");
        if (nutr) strcat(buf, tfmt("%.1f nutrition of %s", R->ingCount[s] / 100.0f, nm));
        else if (t == ING_CORPSE || t == ING_CHUNK) strcat(buf, nm);
        else strcat(buf, tfmt("%d %s", R->ingCount[s], nm));
    }
    return buf;
}

static void dlg_bills(void) {
    if (dlgArg < 0 || !G->blds[dlgArg].used) { openDialog = DLG_NONE; return; }
    Bld *B = &G->blds[dlgArg];
    float w = S(560), rowH = S(78);
    float h = S(110) + fmaxf(1, B->nbills) * rowH;
    if (h > SH - S(200)) h = SH - S(200);
    Rectangle r = {S(6), SH - S(34) - S(176) - S(30) - h, w, h};
    if (r.y < S(70)) r.y = S(70);
    if (ui_window_titled(r, tfmt("Bills: %s", BLDS[B->def].name))) { openDialog = DLG_NONE; return; }
    if (ui_button((Rectangle){r.x + S(14), r.y + S(42), S(150), S(30)}, "Add bill", 1))
        if (!bill_add_menu(dlgArg)) message_add("Nothing can be made here yet.", C_WARN);
    float y = r.y + S(82);
    Rectangle body = {r.x + S(6), y, r.width - S(12), r.y + r.height - y - S(8)};
    ui_wheel(body, &scrollBills, B->nbills * rowH - body.height);
    ui_scissor(body);
    for (int k = 0; k < B->nbills; k++) {
        int bi = B->bills[k];
        Bill *L = &G->bills[bi];
        const RecipeDef *R = &RECIPES[L->recipe];
        Rectangle row = {body.x + S(4), y + k * rowH - scrollBills, body.width - S(8), rowH - S(6)};
        DrawRectangleRec(row, L->suspended ? (Color){60, 40, 40, 255} : (Color){42, 46, 50, 255});
        DrawRectangleLinesEx(row, 1, (Color){80, 86, 92, 255});
        float x = row.x + S(10), ry = row.y + S(6);
        ui_text_b(R->name, x, ry, S(14.5f), C_TXT);
        ui_tip((Rectangle){x, ry, S(260), S(18)}, tfmt("%s\nNeeds %s.\nSkill: %s%s", R->name, ing_desc(R), SKILL_NAMES[R->skill], R->minSkill ? tfmt(" (at least %d)", R->minSkill) : ""));
        static const char *modes[3] = {"Do X times", "Do until you have X", "Do forever"};
        Rectangle mb = {x, ry + S(24), S(170), S(26)};
        if (ui_button(mb, modes[L->mode], 1)) L->mode = (uint8_t)((L->mode + 1) % 3);
        float cx = mb.x + mb.width + S(10);
        if (L->mode != BILL_FOREVER) {
            int v = L->mode == BILL_COUNT ? L->count : L->target;
            if (ui_button((Rectangle){cx, mb.y, S(26), S(26)}, "-", 1)) v -= IsKeyDown(KEY_LEFT_SHIFT) ? 10 : 1;
            ui_text_c(tfmt("%d", v), (Rectangle){cx + S(28), mb.y, S(48), S(26)}, S(15), C_TXT);
            if (ui_button((Rectangle){cx + S(78), mb.y, S(26), S(26)}, "+", 1)) v += IsKeyDown(KEY_LEFT_SHIFT) ? 10 : 1;
            v = clampi(v, 0, 9999);
            if (L->mode == BILL_COUNT) L->count = (int16_t)v;
            else L->target = (int16_t)v;
            if (L->mode == BILL_UNTIL) ui_text(tfmt("have %d", count_item(R->outItem)), cx + S(112), mb.y + S(6), S(12.5f), C_DIM);
        }
        if (R->stuffSlot >= 0 && R->ingType[R->stuffSlot] != ING_CHUNK) {
            Rectangle sb = {row.x + row.width - S(220), ry, S(120), S(22)};
            if (ui_button(sb, L->stuff ? STUFF[L->stuff].name : "any material", 1)) {
                char labels[ST_COUNT + 1][64];
                int codes[ST_COUNT + 1], n = 0;
                str_copy(labels[n], "any material", 64);
                codes[n++] = 0;
                int type = R->ingType[R->stuffSlot];
                for (int s = 1; s < ST_COUNT; s++) {
                    int cats = STUFF[s].cats;
                    int ok = type == ING_TEXTILE ? (cats & SC_FABRIC) : type == ING_METAL ? (cats & SC_METAL) : type == ING_WOODY ? (cats & SC_WOODY) : type == ING_ARTSTUFF ? (cats & (SC_METAL | SC_STONE | SC_WOODY)) : 0;
                    if (!ok) continue;
                    snprintf(labels[n], 64, "%s (%d)", STUFF[s].name, count_item(STUFF[s].itemDef));
                    codes[n++] = s;
                }
                ui_float_menu_open((const char(*)[64])labels, codes, n, 10, bi);
            }
        }
        if (ui_button((Rectangle){row.x + row.width - S(92), ry, S(84), S(22)}, L->suspended ? "Resume" : "Suspend", 1)) L->suspended = !L->suspended;
        if (ui_button((Rectangle){row.x + row.width - S(92), ry + S(26), S(84), S(22)}, "Delete", 1)) {
            bill_delete(bi);
            break;
        }
        if (k > 0 && ui_button((Rectangle){row.x + row.width - S(124), ry + S(26), S(26), S(22)}, "^", 1)) {
            int16_t t = B->bills[k - 1];
            B->bills[k - 1] = B->bills[k];
            B->bills[k] = t;
        }
        ui_text(L->mode == BILL_COUNT ? tfmt("%d done", L->done) : "", x, ry + S(54), S(11.5f), C_DIM);
    }
    ui_unscissor();
    if (fmResultKind == 9) {
        int bi = bill_create(fmResultArg, fmResultCode);
        if (bi < 0) message_add("This bench can't take more bills.", C_WARN);
        fmResultKind = -1;
        work_invalidate();
    }
    if (fmResultKind == 10) {
        G->bills[fmResultArg].stuff = (uint8_t)fmResultCode;
        fmResultKind = -1;
    }
}

static const char *CAT_NAMES[IC_COUNT] = {"Resources", "Stone chunks", "Textiles", "Meat", "Plant food", "Animal products", "Animal feed", "Meals", "Medicine", "Ranged weapons", "Melee weapons", "Apparel", "Art", "Corpses", "Animal corpses"};

void ui_storage_window(Rectangle r, uint64_t *filter, int *prio) {
    (void)prio;
    float y = r.y + S(44);
    if (ui_button((Rectangle){r.x + S(14), y, S(100), S(26)}, "Allow all", 1)) {
        for (int i = 1; i < IT_COUNT; i++) filter[i >> 6] |= 1ull << (i & 63);
        filter[1] |= 1ull << 63;
        things_store_dirty();
    }
    if (ui_button((Rectangle){r.x + S(122), y, S(100), S(26)}, "Clear all", 1)) {
        filter[0] = filter[1] = 0;
        things_store_dirty();
    }
    y += S(36);
    Rectangle body = {r.x + S(6), y, r.width - S(12), r.y + r.height - y - S(8)};
    int rows = IC_COUNT + IT_COUNT;
    ui_wheel(body, &scrollStore, rows * S(22) - body.height);
    ui_scissor(body);
    float yy = y - scrollStore;
    for (int c = 0; c < IC_COUNT; c++) {
        if (c == IC_CORPSE_ANIMAL) {
            int on = (filter[1] >> 63) & 1;
            if (ui_checkbox((Rectangle){body.x + S(6), yy, body.width - S(20), S(22)}, on, "Animal corpses")) {
                filter[1] ^= 1ull << 63;
                things_store_dirty();
            }
            yy += S(22);
            continue;
        }
        int all = 1, any = 0;
        for (int i = 1; i < IT_COUNT; i++) {
            if (ITEMS[i].cat != c) continue;
            int on = (filter[i >> 6] >> (i & 63)) & 1;
            all &= on;
            any |= on;
        }
        Rectangle cr = {body.x + S(6), yy, body.width - S(20), S(22)};
        DrawRectangleRec(cr, (Color){50, 54, 60, 255});
        if (ui_checkbox(cr, all, CAT_NAMES[c])) {
            for (int i = 1; i < IT_COUNT; i++)
                if (ITEMS[i].cat == c) {
                    if (all) filter[i >> 6] &= ~(1ull << (i & 63));
                    else filter[i >> 6] |= 1ull << (i & 63);
                }
            things_store_dirty();
        }
        if (any && !all) ui_text("some", cr.x + cr.width - S(70), cr.y + S(4), S(11.5f), C_DIM);
        yy += S(23);
        for (int i = 1; i < IT_COUNT; i++) {
            if (ITEMS[i].cat != c) continue;
            int on = (filter[i >> 6] >> (i & 63)) & 1;
            Rectangle ir = {body.x + S(26), yy, body.width - S(40), S(21)};
            render_item_icon(i, 0, (Rectangle){ir.x, ir.y + 1, S(19), S(19)});
            if (ui_checkbox((Rectangle){ir.x + S(24), ir.y, ir.width - S(24), ir.height}, on, ITEMS[i].name)) {
                filter[i >> 6] ^= 1ull << (i & 63);
                things_store_dirty();
            }
            yy += S(21);
        }
    }
    ui_unscissor();
}

static void dlg_storage(void) {
    if (dlgArg < 0 || dlgArg >= MAXZONE || !G->zones[dlgArg].used) { openDialog = DLG_NONE; return; }
    Zone *Z = &G->zones[dlgArg];
    float w = S(360), h = fminf(S(640), SH - S(280));
    Rectangle r = {S(6), SH - S(34) - S(176) - S(30) - h, w, h};
    if (r.y < S(70)) r.y = S(70);
    if (ui_window_titled(r, tfmt("Storage: %s", Z->name))) { openDialog = DLG_NONE; return; }
    int prio = Z->prio;
    ui_storage_window(r, Z->filter, &prio);
}

typedef struct { int def, stuff, quality, colony, trader, sel; float buy, sell; } TradeRow;
static TradeRow TR[160];
static int nTR, tradeBuilt = -1;

static void trade_build(void) {
    nTR = 0;
    for (int i = 0; i < itemsHigh; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->tile < 0 || it->forbidden || G->fog[it->tile] || it->def == IT_CORPSE) continue;
        if (!(G->area[it->tile] & AREA_HOME) && !G->zone[it->tile]) continue;
        int f = -1;
        for (int k = 0; k < nTR; k++)
            if (TR[k].def == it->def && TR[k].stuff == it->stuff && TR[k].quality == it->quality) { f = k; break; }
        if (f < 0 && nTR < 160) {
            f = nTR++;
            memset(&TR[f], 0, sizeof TR[f]);
            TR[f].def = it->def;
            TR[f].stuff = it->stuff;
            TR[f].quality = it->quality;
        }
        if (f >= 0) TR[f].colony += it->count;
    }
    for (int k = 0; k < G->ntrade; k++) {
        TradeItem *T = &G->trade[k];
        if (T->count <= 0) continue;
        int f = -1;
        for (int j = 0; j < nTR; j++)
            if (TR[j].def == T->def && TR[j].stuff == T->stuff && TR[j].quality == T->quality) { f = j; break; }
        if (f < 0 && nTR < 160) {
            f = nTR++;
            memset(&TR[f], 0, sizeof TR[f]);
            TR[f].def = T->def;
            TR[f].stuff = T->stuff;
            TR[f].quality = T->quality;
        }
        if (f >= 0) TR[f].trader += T->count;
    }
    for (int k = 0; k < nTR; k++) {
        TR[k].buy = trade_price(TR[k].def, TR[k].stuff, TR[k].quality, 1);
        TR[k].sell = trade_price(TR[k].def, TR[k].stuff, TR[k].quality, 0);
    }
    for (int a = 1; a < nTR; a++) {
        TradeRow t = TR[a];
        int j = a - 1;
        while (j >= 0 && (ITEMS[TR[j].def].cat > ITEMS[t.def].cat || (ITEMS[TR[j].def].cat == ITEMS[t.def].cat && TR[j].def > t.def))) {
            TR[j + 1] = TR[j];
            j--;
        }
        TR[j + 1] = t;
    }
}

void ui_open_trade(void) {
    tradeBuilt = -1;
    ui_open_dialog(DLG_TRADE, G->tradeLord, G->tradeTrader);
}

static void remove_colony_items(int def, int stuff, int quality, int n) {
    for (int i = 0; i < itemsHigh && n > 0; i++) {
        Item *it = &G->items[i];
        if (!it->used || it->tile < 0 || it->forbidden || it->def != def || it->stuff != stuff || it->quality != quality) continue;
        if (!(G->area[it->tile] & AREA_HOME) && !G->zone[it->tile]) continue;
        int take = it->count < n ? it->count : n;
        it->count -= (int16_t)take;
        n -= take;
        if (it->count <= 0) item_destroy(i);
    }
}

static void dlg_trade(void) {
    if (G->tradeLord < 0 || !G->lords[G->tradeLord].used) { openDialog = DLG_NONE; return; }
    if (tradeBuilt != G->tradeLord) {
        trade_build();
        tradeBuilt = G->tradeLord;
    }
    float w = fminf(S(900), SW - S(40)), h = fminf(S(680), SH - S(80));
    Rectangle r = {(SW - w) * 0.5f, (SH - h) * 0.5f, w, h};
    DrawRectangle(0, 0, SW, SH, (Color){0, 0, 0, 100});
    Lord *L = &G->lords[G->tradeLord];
    if (ui_window_titled(r, tfmt("Trade with %s", G->fac[L->faction].name))) { openDialog = DLG_NONE; tradeBuilt = -1; return; }
    int silverRow = -1;
    for (int k = 0; k < nTR; k++)
        if (TR[k].def == IT_SILVER) silverRow = k;
    int colSilver = silverRow >= 0 ? TR[silverRow].colony : 0;
    float bal = 0;
    for (int k = 0; k < nTR; k++) {
        if (TR[k].def == IT_SILVER) continue;
        if (TR[k].sel > 0) bal -= TR[k].sel * TR[k].buy;
        else bal += -TR[k].sel * TR[k].sell;
    }
    float x = r.x + S(16), y = r.y + S(44);
    float cName = x, cCol = x + S(300), cCtl = x + S(380), cTr = x + S(620), cPrice = x + S(700);
    ui_text_b("Item", cName, y, S(13.5f), C_TXT);
    ui_text_b("Colony", cCol, y, S(13.5f), C_TXT);
    ui_text_b("Sell  <   >  Buy", cCtl + S(30), y, S(13.5f), C_TXT);
    ui_text_b("Trader", cTr, y, S(13.5f), C_TXT);
    ui_text_b("Price", cPrice, y, S(13.5f), C_TXT);
    y += S(24);
    float rh = S(28);
    Rectangle body = {r.x + S(6), y, r.width - S(12), r.y + r.height - y - S(70)};
    ui_wheel(body, &scrollTrade, nTR * rh - body.height);
    ui_scissor(body);
    for (int k = 0; k < nTR; k++) {
        TradeRow *T = &TR[k];
        if (T->def == IT_SILVER) continue;
        float ry = y + k * rh - scrollTrade;
        if (ry < body.y - rh || ry > body.y + body.height) continue;
        Rectangle row = {body.x + S(4), ry, body.width - S(8), rh - S(2)};
        if (k & 1) DrawRectangleRec(row, (Color){255, 255, 255, 6});
        render_item_icon(T->def, T->stuff, (Rectangle){cName, ry + S(3), S(22), S(22)});
        Item tmp;
        memset(&tmp, 0, sizeof tmp);
        tmp.used = 1;
        tmp.def = (uint8_t)T->def;
        tmp.stuff = (uint8_t)T->stuff;
        tmp.quality = (uint8_t)T->quality;
        tmp.count = 1;
        tmp.hp = 100;
        ui_text_fit(item_label(&tmp), cName + S(28), ry + S(6), S(260), S(13.5f), C_TXT);
        ui_text(tfmt("%d", T->colony + (T->sel < 0 ? T->sel : 0)), cCol, ry + S(6), S(13.5f), T->sel < 0 ? C_WARN : C_TXT);
        int step = IsKeyDown(KEY_LEFT_SHIFT) ? 10 : IsKeyDown(KEY_LEFT_CONTROL) ? 100 : 1;
        if (ui_button((Rectangle){cCtl, ry + S(2), S(28), rh - S(6)}, "<", T->sel > -T->colony)) T->sel = clampi(T->sel - step, -T->colony, T->trader);
        ui_text_c(T->sel ? tfmt("%+d", T->sel) : "0", (Rectangle){cCtl + S(30), ry, S(160), rh}, S(14), T->sel > 0 ? C_INFO : T->sel < 0 ? C_WARN : C_DIM2);
        if (ui_button((Rectangle){cCtl + S(192), ry + S(2), S(28), rh - S(6)}, ">", T->sel < T->trader)) T->sel = clampi(T->sel + step, -T->colony, T->trader);
        ui_text(tfmt("%d", T->trader - (T->sel > 0 ? T->sel : 0)), cTr, ry + S(6), S(13.5f), T->sel > 0 ? C_INFO : C_TXT);
        ui_text(tfmt("%.1f / %.1f", T->buy, T->sell), cPrice, ry + S(6), S(12.5f), C_DIM);
        ui_tip(row, tfmt("Buy for %.1f silver each, sell for %.1f.\nShift: 10 at a time. Ctrl: 100.", T->buy, T->sell));
    }
    ui_unscissor();
    float by = r.y + r.height - S(56);
    Color bc = bal >= 0 ? C_GOOD : (-bal <= colSilver ? C_WARN : C_BAD);
    ui_text_b(tfmt("Silver: %d   Balance: %+.0f", colSilver, bal), r.x + S(16), by + S(10), S(16), bc);
    int ok = -bal <= colSilver;
    if (ui_button((Rectangle){r.x + r.width - S(320), by, S(140), S(38)}, "Reset", 1))
        for (int k = 0; k < nTR; k++) TR[k].sel = 0;
    if (ui_button((Rectangle){r.x + r.width - S(170), by, S(150), S(38)}, "Accept", ok)) {
        Pawn *tp = G->tradeTrader >= 0 ? &G->pawns[G->tradeTrader] : NULL;
        int drop = tp && tp->used ? pawn_tile(tp) : G->startTile;
        int dealt = 0;
        for (int k = 0; k < nTR; k++) {
            TradeRow *T = &TR[k];
            if (!T->sel || T->def == IT_SILVER) continue;
            dealt = 1;
            if (T->sel > 0) {
                int left = T->sel;
                while (left > 0) {
                    int c = left < ITEMS[T->def].stack ? left : ITEMS[T->def].stack;
                    item_spawn_near(T->def, c, drop, T->stuff, T->quality);
                    left -= c;
                }
                for (int j = 0; j < G->ntrade && T->sel > 0; j++) {
                    TradeItem *I = &G->trade[j];
                    if (I->def == T->def && I->stuff == T->stuff && I->quality == T->quality) {
                        int tk = I->count < T->sel ? I->count : T->sel;
                        I->count -= tk;
                    }
                }
            } else {
                remove_colony_items(T->def, T->stuff, T->quality, -T->sel);
                int f = -1;
                for (int j = 0; j < G->ntrade; j++)
                    if (G->trade[j].def == T->def && G->trade[j].stuff == T->stuff && G->trade[j].quality == T->quality) f = j;
                if (f < 0 && G->ntrade < MAXTRADE) {
                    f = G->ntrade++;
                    G->trade[f].def = (uint8_t)T->def;
                    G->trade[f].stuff = (uint8_t)T->stuff;
                    G->trade[f].quality = (uint8_t)T->quality;
                    G->trade[f].count = 0;
                }
                if (f >= 0) G->trade[f].count += -T->sel;
            }
        }
        int net = (int)lroundf(bal);
        if (net < 0) remove_colony_items(IT_SILVER, 0, 0, -net);
        else if (net > 0) {
            int left = net;
            while (left > 0) {
                int c = left < 500 ? left : 500;
                item_spawn_near(IT_SILVER, c, drop, 0, 0);
                left -= c;
            }
        }
        if (dealt) {
            sfx_play(SFX_COIN, 1, 1);
            G->fac[L->faction].goodwill = clampi(G->fac[L->faction].goodwill + 2, -100, 100);
            message_add("Trade completed.", C_GOOD);
        }
        openDialog = DLG_NONE;
        tradeBuilt = -1;
    }
}

static void dlg_saveload(int save) {
    float w = S(560), h = S(470);
    Rectangle r = {(SW - w) * 0.5f, (SH - h) * 0.5f, w, h};
    DrawRectangle(0, 0, SW, SH, (Color){0, 0, 0, 100});
    if (ui_window_titled(r, save ? "Save game" : "Load game")) { openDialog = DLG_NONE; return; }
    float y = r.y + S(48);
    for (int s = save ? 1 : 0; s <= 8; s++) {
        char info[160];
        int ok = save_info(s, info, sizeof info);
        Rectangle row = {r.x + S(16), y, w - S(32), S(38)};
        const char *lab = s == 0 ? tfmt("Autosave:  %s", info[0] ? info : "empty") : tfmt("Slot %d:  %s", s, info[0] ? info : "empty");
        if (ui_button(row, lab, save || ok)) {
            if (save) {
                if (save_game(s)) message_add(tfmt("Saved to slot %d.", s), C_GOOD);
                else message_add("Couldn't save the game.", C_BAD);
                openDialog = DLG_NONE;
            } else {
                if (load_game(s)) {
                    openDialog = DLG_NONE;
                    message_add("Game loaded.", C_GOOD);
                } else message_add("Couldn't load that save.", C_BAD);
            }
        }
        y += S(44);
    }
}

void menus_dialog_common(void) {
    if (openDialog == DLG_SAVE) dlg_saveload(1);
    else if (openDialog == DLG_LOAD) dlg_saveload(0);
    else if (openDialog == DLG_OPTIONS) {
        float w = S(520), h = S(420);
        Rectangle r = {(SW - w) * 0.5f, (SH - h) * 0.5f, w, h};
        DrawRectangle(0, 0, SW, SH, (Color){0, 0, 0, 100});
        if (ui_window_titled(r, "Options")) { openDialog = DLG_NONE; settings_save(); return; }
        float x = r.x + S(24), y = r.y + S(56), sw = S(240);
        struct { const char *n; float *v; } vols[3] = {{"Master volume", &SV.volMaster}, {"Music volume", &SV.volMusic}, {"Sound volume", &SV.volSfx}};
        for (int i = 0; i < 3; i++) {
            ui_text(vols[i].n, x, y + S(3), S(14.5f), C_TXT);
            *vols[i].v = ui_slider((Rectangle){x + S(170), y, sw, S(22)}, *vols[i].v, 0, 1);
            ui_text(tfmt("%.0f%%", *vols[i].v * 100), x + S(180) + sw, y + S(3), S(13.5f), C_DIM);
            y += S(36);
        }
        ui_text("UI scale", x, y + S(3), S(14.5f), C_TXT);
        static float uis = -1;
        if (uis < 0) uis = SV.uiScale;
        uis = ui_slider((Rectangle){x + S(170), y, sw, S(22)}, uis, 0.75f, 1.6f);
        ui_text(tfmt("%.2fx", uis), x + S(180) + sw, y + S(3), S(13.5f), C_DIM);
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT) && fabsf(uis - SV.uiScale) > 0.01f) {
            float old = UIS;
            SV.uiScale = uis;
            UIS = SV.uiScale * (SH >= 1350 ? 1.25f : 1.0f);
            if (screen == SCR_GAME) CAM.zoom *= UIS / old;
        }
        y += S(40);
        if (ui_checkbox((Rectangle){x, y, S(400), S(26)}, SV.edgePan, "Scroll the map at screen edges")) SV.edgePan = !SV.edgePan;
        y += S(32);
        if (ui_checkbox((Rectangle){x, y, S(400), S(26)}, SV.fullscreen, "Borderless fullscreen")) {
            SV.fullscreen = !SV.fullscreen;
            ToggleBorderlessWindowed();
        }
        y += S(32);
        if (ui_checkbox((Rectangle){x, y, S(400), S(26)}, SV.showFps, "Show frame rate")) SV.showFps = !SV.showFps;
        y += S(36);
        ui_text("Autosave every", x, y + S(4), S(14.5f), C_TXT);
        static const int opts[] = {0, 1, 2, 3, 5};
        for (int i = 0; i < 5; i++) {
            Rectangle b = {x + S(150) + i * S(62), y, S(58), S(26)};
            if (ui_button_flat(b, opts[i] ? tfmt("%d day%s", opts[i], opts[i] > 1 ? "s" : "") : "off", SV.autosaveDays == opts[i])) SV.autosaveDays = opts[i];
        }
    }
}

void dialogs_draw(void) {
    switch (openDialog) {
    case DLG_LETTER: dlg_letter(); break;
    case DLG_BILLS: dlg_bills(); break;
    case DLG_STORAGE: dlg_storage(); break;
    case DLG_TRADE: dlg_trade(); break;
    default: menus_dialog_common(); break;
    }
}

void dev_panel(void) {
    static int open = 0;
    Rectangle tb = {SW - S(180) - S(240), SH - S(34) - S(30), S(110), S(26)};
    if (ui_button(tb, open ? "Close dev" : "Dev tools", 1)) open = !open;
    if (!open) return;
    float w = S(330), h = S(560);
    Rectangle r = {SW - w - S(250), SH - S(34) - S(36) - h, w, h};
    ui_window(r);
    ui_text_b("Dev tools", r.x + S(12), r.y + S(10), S(16), C_INFO);
    float y = r.y + S(36), bw = w - S(24), bh = S(26);
    float x = r.x + S(12);
    if (ui_checkbox((Rectangle){x, y, bw, bh}, G->godMode, "God mode (instant build)")) G->godMode = !G->godMode;
    y += bh + S(4);
    if (ui_button((Rectangle){x, y, bw, bh}, "Finish all research", 1))
        for (int k = 0; k < RS_COUNT; k++) G->researched[k] = 1, G->research[k] = (float)RESEARCH[k].cost;
    y += bh + S(4);
    if (ui_button((Rectangle){x, y, bw, bh}, "Spawn resources", 1)) {
        int c = G->startTile;
        static const int it[] = {IT_WOOD, IT_STEEL, IT_COMPONENT, IT_MEAL_SIMPLE, IT_MEDICINE, IT_CLOTH, IT_BLOCK_GRANITE, IT_SILVER};
        static const int amt[] = {300, 300, 30, 40, 20, 200, 300, 1000};
        for (unsigned k = 0; k < 8; k++) item_spawn_near(it[k], amt[k] > ITEMS[it[k]].stack ? ITEMS[it[k]].stack : amt[k], c, 0, 0);
    }
    y += bh + S(4);
    if (ui_button((Rectangle){x, y, bw, bh}, "Add colonist", 1)) {
        int idx = pawn_create(KND_HUMAN, 0, FAC_PLAYER);
        if (idx >= 0) {
            pawn_spawn(idx, map_nearest_free(G->startTile, 0, 8));
            int a = item_spawn(IT_TSHIRT, 1, -1, ST_CLOTH, QL_NORMAL);
            if (a >= 0) pawn_wear(&G->pawns[idx], a);
            a = item_spawn(IT_PANTS, 1, -1, ST_CLOTH, QL_NORMAL);
            if (a >= 0) pawn_wear(&G->pawns[idx], a);
        }
    }
    y += bh + S(4);
    if (ui_button((Rectangle){x, y, bw, bh}, "Skip 1 day", 1)) G->tick += TICKS_DAY;
    y += bh + S(4);
    if (ui_button((Rectangle){x, y, bw, bh}, tfmt("Weather: %s", WEATHER_NAMES[G->weather]), 1)) {
        G->prevWeather = G->weather;
        G->weather = (G->weather + 1) % WX_COUNT;
        G->weatherBlend = 1;
        G->weatherT = 0;
    }
    y += bh + S(4);
    if (ui_button((Rectangle){x, y, bw, bh}, "Kill all enemies", 1)) {
        for (int i = 0; i < MAXPAWN; i++) {
            Pawn *p = &G->pawns[i];
            if (!p->used || p->dead) continue;
            int hostile = (p->faction != FAC_PLAYER && p->faction != FAC_WILD && G->fac[p->faction].hostile && !p->prisoner) || p->mental == MS_MANHUNTER;
            if (hostile) pawn_kill(p, -1, "dev");
        }
    }
    y += bh + S(4);
    if (ui_button((Rectangle){x, y, bw, bh}, "Reveal map", 1)) {
        int N = G->W * G->H;
        for (int t = 0; t < N; t++) G->fog[t] = 0;
        texDirty = 1;
    }
    y += bh + S(10);
    ui_text_b("Fire incident", x, y, S(14), C_TXT);
    y += S(20);
    Rectangle list = {x, y, bw, r.y + r.height - y - S(10)};
    static float sc;
    int n = incident_count();
    ui_wheel(list, &sc, n * S(22) - list.height);
    ui_scissor(list);
    for (int i = 0; i < n; i++) {
        Rectangle b = {x, y + i * S(22) - sc, bw, S(21)};
        if (ui_button_flat(b, incident_name(i), 0)) incident_fire(i, story_threat_points(), 1);
    }
    ui_unscissor();
}
