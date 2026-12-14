#include "ui.h"

float ui_text_wb(const char *s, float size);
void ui_toggle_draft(void);
extern int fmResultKind, fmResultCode, fmResultArg;
extern int inspTab, archCat;
extern char msgHistory[60][160];
extern int nMsgHistory;

static float tabScroll;
static const char *PRIO_NAMES[5] = {"Very low", "Low", "Normal", "Important", "Critical"};
static const char *MED_NAMES[4] = {"No medicine", "Herbal or worse", "Normal or worse", "Best available"};
static const char *AREA_NAMES[5] = {"Unrestricted", "Home", "Area 1", "Area 2", "Area 3"};

const char *stuff_name(int st) { return st > 0 && st < ST_COUNT ? STUFF[st].name : ""; }

int stuff_options(int def, int *out, int max) {
    int n = 0;
    int cats = BLDS[def].stuffCats;
    for (int s = 1; s < ST_COUNT && n < max; s++) {
        if (!(STUFF[s].cats & cats)) continue;
        out[n++] = s;
    }
    return n;
}

int bld_stuff_choice(int def, int idx) {
    int opts[ST_COUNT];
    int n = stuff_options(def, opts, ST_COUNT);
    if (!n) return 0;
    int best = -1, bestC = -1;
    for (int k = 0; k < n; k++) {
        if (opts[k] == idx) return idx;
        int c = count_item(STUFF[opts[k]].itemDef);
        if (c > bestC) { bestC = c; best = opts[k]; }
    }
    return best;
}

const char *bld_cost_text(int def, int stuff) {
    static char buf[200];
    buf[0] = 0;
    const BldDef *d = &BLDS[def];
    if (def == BD_CONDUIT) return "1 steel";
    if ((d->flags & BF_STUFF) && d->stuffCost) snprintf(buf, sizeof buf, "%d %s", d->stuffCost, stuff ? ITEMS[STUFF[stuff].itemDef].name : "material");
    for (int k = 0; k < 3; k++) {
        if (d->costItem[k] <= 0 || d->costCount[k] <= 0) continue;
        if (buf[0]) strcat(buf, ", ");
        strcat(buf, tfmt("%d %s", d->costCount[k], d->costCount[k] == 1 ? ITEMS[d->costItem[k]].name : ITEMS[d->costItem[k]].plural));
    }
    if (!buf[0]) strcpy(buf, "free");
    return buf;
}

int can_afford_hint(int def, int stuff) {
    const BldDef *d = &BLDS[def];
    if ((d->flags & BF_STUFF) && stuff && count_item(STUFF[stuff].itemDef) < d->stuffCost) return 0;
    for (int k = 0; k < 3; k++)
        if (d->costItem[k] > 0 && count_item(d->costItem[k]) < d->costCount[k]) return 0;
    return 1;
}

static Rectangle insp_rect(void) { return (Rectangle){S(6), SH - S(34) - S(170) - S(6), S(440), S(170)}; }

static void line_kv(float x, float *y, const char *k, const char *v, Color vc) {
    float fs = S(13.5f);
    ui_text(k, x, *y, fs, C_DIM);
    ui_text(v, x + S(130), *y, fs, vc);
    *y += S(18);
}

static void health_summary(const Pawn *p, char *out, int n) {
    if (p->dead) { snprintf(out, n, "Dead"); return; }
    if (p->downed) { snprintf(out, n, "Downed"); return; }
    int inj = 0, ill = 0;
    for (int i = 0; i < p->nhd; i++) {
        int t = p->hd[i].type;
        if (t == HD_SCAR || t == HD_MISSING) continue;
        if (t >= HD_INFECTION) ill++;
        else inj++;
    }
    if (p->bleed > 0.01f) snprintf(out, n, "Bleeding (%.0f%%/day)", p->bleed * 100);
    else if (ill) snprintf(out, n, "Sick");
    else if (inj) snprintf(out, n, "Injured");
    else snprintf(out, n, "Healthy");
}

static const char *TAB_LABELS[6] = {"Bio", "Health", "Needs", "Gear", "Social", "Log"};

static int pawn_tab_count(const Pawn *p) {
    if (p->kind == KND_HUMAN) return 6;
    return 3;
}
static int pawn_tab_id(const Pawn *p, int k) {
    if (p->kind == KND_HUMAN) return k;
    static const int a[3] = {0, 1, 2};
    return a[k];
}

static void skill_rows(Pawn *p, float x, float y, float w) {
    float rh = S(20), fs = S(13.5f);
    for (int s = 0; s < SK_COUNT; s++) {
        Rectangle r = {x, y + s * rh, w, rh - S(2)};
        int dis = 0;
        if ((s == SK_SHOOT || s == SK_MELEE) && !pawn_capable_violence(p)) dis = 1;
        static const int wk[SK_COUNT] = {-1, -1, WK_CONSTRUCT, WK_MINE, WK_COOK, WK_GROW, WK_HANDLE, WK_CRAFT, WK_ART, WK_DOCTOR, WK_WARDEN, WK_RESEARCH};
        if (wk[s] >= 0 && (p->noWork & (1u << wk[s]))) dis = 1;
        ui_text(SKILL_NAMES[s], r.x, r.y + S(2), fs, dis ? C_DIM2 : C_TXT);
        float bx = r.x + S(110), bw = w - S(110) - S(4);
        if (p->passion[s]) render_sprite_fit(p->passion[s] == 2 ? SP_ic_passion2 : SP_ic_passion1, (Rectangle){r.x + S(88), r.y + S(1), S(17), S(17)}, WHITE);
        if (dis) {
            ui_text("-", bx + S(4), r.y + S(2), fs, C_DIM2);
            continue;
        }
        float f = p->skill[s] / 20.0f;
        DrawRectangleRec((Rectangle){bx, r.y + S(2), bw, rh - S(6)}, (Color){30, 32, 35, 255});
        DrawRectangleRec((Rectangle){bx, r.y + S(2), bw * f, rh - S(6)}, (Color){92, 100, 110, 255});
        ui_text(tfmt("%d", p->skill[s]), bx + S(6), r.y + S(2), fs, WHITE);
        static const char *lvl[] = {"Useless", "Dabbling", "Dabbling", "Novice", "Novice", "Adequate", "Adequate", "Competent", "Competent", "Skilled", "Skilled", "Expert", "Expert", "Accomplished", "Accomplished", "Great", "Great", "Master", "Master", "Grand master", "Legendary"};
        ui_text_r(lvl[clampi(p->skill[s], 0, 20)], bx + bw - S(6), r.y + S(2), S(12), C_DIM);
        ui_tip(r, tfmt("%s %d (%s)\n%s\n\nLearning: %.0f / %.0f xp to next level.", SKILL_NAMES[s], p->skill[s], lvl[clampi(p->skill[s], 0, 20)],
                       p->passion[s] == 2 ? "Burning passion: learns very fast and enjoys this work." : p->passion[s] == 1 ? "Interested: learns faster and enjoys this work." : "No passion.",
                       p->xp[s], 1000.0f + 1500 * p->skill[s]));
    }
}

static void tab_bio(Pawn *p, Rectangle r) {
    float x = r.x + S(14), y = r.y + S(40);
    if (p->kind != KND_HUMAN) {
        const SpeciesDef *S_ = p->kind == KND_ANIMAL ? &SPECIES[p->species] : &MECHS[p->species];
        ui_text_b(S_->name, x, y, S(16), C_TXT);
        y += S(26);
        line_kv(x, &y, "Age", tfmt("%d years", p->age), C_TXT);
        line_kv(x, &y, "Gender", p->gender ? "female" : "male", C_TXT);
        if (p->kind == KND_ANIMAL) {
            line_kv(x, &y, "Body size", tfmt("%.2f", S_->size), C_TXT);
            line_kv(x, &y, "Wildness", tfmt("%.0f%%", S_->wild * 100), C_TXT);
            line_kv(x, &y, "Diet", S_->herbivore ? "herbivore" : S_->predator ? "carnivore" : "omnivore", C_TXT);
            line_kv(x, &y, "Meat yield", tfmt("%.0f", S_->meat), C_TXT);
            if (S_->product) line_kv(x, &y, "Produces", tfmt("%d %s every %d days", S_->productCount, ITEMS[S_->product].plural, S_->productDays), C_TXT);
            if (S_->manhunt > 0) line_kv(x, &y, "Revenge chance", tfmt("%.0f%%", S_->manhunt * 100), S_->manhunt > 0.2f ? C_BAD : C_TXT);
            if (p->tame && p->master >= 0 && G->pawns[p->master].used) line_kv(x, &y, "Master", pawn_name(&G->pawns[p->master]), C_TXT);
            line_kv(x, &y, "Market value", tfmt("%.0f silver", pawn_market_value(p)), C_TXT);
        }
        return;
    }
    ui_text_b(pawn_full_name(p), x, y, S(17), C_TXT);
    y += S(22);
    ui_text(tfmt("%s, age %d", p->gender ? "Female" : "Male", p->age), x, y, S(13.5f), C_DIM);
    y += S(26);
    ui_text_b("Backstory", x, y, S(14.5f), C_TXT);
    y += S(20);
    const Backstory *c = &CHILDHOODS[p->child];
    Rectangle cr = {x, y, S(200), S(18)};
    ui_text(tfmt("Childhood:  %s", c->title), x, y, S(13.5f), C_TXT);
    ui_tip(cr, tfmt("%s\n\n%s", c->title, c->desc));
    y += S(18);
    if (p->adult >= 0) {
        const Backstory *a = &ADULTHOODS[p->adult];
        Rectangle ar = {x, y, S(200), S(18)};
        ui_text(tfmt("Adulthood:  %s", a->title), x, y, S(13.5f), C_TXT);
        ui_tip(ar, tfmt("%s\n\n%s", a->title, a->desc));
        y += S(18);
    }
    y += S(10);
    ui_text_b("Traits", x, y, S(14.5f), C_TXT);
    y += S(20);
    float tx = x;
    for (int i = 0; i < p->ntraits; i++) {
        const TraitDef *T = &TRAITS[p->traits[i]];
        float w = ui_text_w(T->name, S(13.5f)) + S(14);
        Rectangle tr = {tx, y, w, S(20)};
        DrawRectangleRec(tr, (Color){52, 56, 62, 255});
        DrawRectangleLinesEx(tr, 1, (Color){90, 96, 104, 255});
        ui_text(T->name, tx + S(7), y + S(3), S(13.5f), C_TXT);
        ui_tip(tr, tfmt("%s\n\n%s", T->name, T->desc));
        tx += w + S(6);
    }
    if (!p->ntraits) ui_text("None", x, y + S(2), S(13.5f), C_DIM);
    y += S(30);
    char inc[200] = "";
    for (int w = 0; w < WK_COUNT; w++)
        if (p->noWork & (1u << w)) {
            if (inc[0]) strcat(inc, ", ");
            strcat(inc, WORKS[w].name);
        }
    if (inc[0]) {
        ui_text_b("Incapable of", x, y, S(14.5f), C_TXT);
        y += S(20);
        y += ui_text_wrap(inc, (Rectangle){x, y, S(200), 999}, S(13), C_BAD, 1) + S(6);
    }
    float sx = r.x + S(228), sy = r.y + S(40);
    ui_text_b("Skills", sx, sy, S(14.5f), C_TXT);
    skill_rows(p, sx, sy + S(22), r.width - S(242));
}

static void tab_health(Pawn *p, Rectangle r) {
    float x = r.x + S(14), y = r.y + S(40);
    char hs[64];
    health_summary(p, hs, 64);
    ui_text_b(hs, x, y, S(16), p->downed || p->bleed > 0.01f ? C_BAD : C_GOOD);
    y += S(28);
    struct { const char *n; float v; } caps[] = {{"Consciousness", p->conscious}, {"Moving", p->moving}, {"Manipulation", p->manip}, {"Sight", p->sight}, {"Breathing", p->breath}};
    for (int i = 0; i < 5; i++) {
        Color c = caps[i].v >= 0.99f ? C_TXT : caps[i].v > 0.6f ? C_WARN : C_BAD;
        line_kv(x, &y, caps[i].n, tfmt("%.0f%%", caps[i].v * 100), c);
    }
    line_kv(x, &y, "Pain", p->pain < 0.01f ? "none" : tfmt("%.0f%%", p->pain * 100), p->pain > 0.4f ? C_BAD : p->pain > 0.1f ? C_WARN : C_TXT);
    if (p->bleed > 0) line_kv(x, &y, "Blood loss rate", tfmt("%.0f%%/day", p->bleed * 100), C_BAD);
    line_kv(x, &y, "Comfortable temp", tfmt("%.0f to %.0f\xc2\xb0" "C", pawn_temp_min(p), pawn_temp_max(p)), C_TXT);
    if (p->kind == KND_HUMAN && p->faction == FAC_PLAYER) {
        y += S(8);
        ui_text("Medical care", x, y + S(4), S(13.5f), C_DIM);
        Rectangle b = {x + S(110), y, S(190), S(24)};
        if (ui_button(b, MED_NAMES[clampi(p->medPolicy, 0, 3)], 1)) {
            char labels[4][64];
            int codes[4];
            for (int i = 0; i < 4; i++) {
                str_copy(labels[i], MED_NAMES[i], 64);
                codes[i] = i;
            }
            ui_float_menu_open((const char(*)[64])labels, codes, 4, 3, (int)(p - G->pawns));
        }
        y += S(30);
        if (ui_checkbox((Rectangle){x, y, S(300), S(24)}, p->selfTend, "Self-tend when no doctor is around")) p->selfTend = !p->selfTend;
        y += S(30);
    }
    float hx = r.x + S(320), hy = r.y + S(40);
    ui_text_b("Conditions", hx, hy, S(14.5f), C_TXT);
    hy += S(22);
    Rectangle list = {hx, hy, r.x + r.width - hx - S(10), r.y + r.height - hy - S(10)};
    ui_scissor(list);
    if (!p->nhd) ui_text("None", hx, hy, S(13.5f), C_DIM);
    for (int i = 0; i < p->nhd; i++) {
        const Hediff *h = &p->hd[i];
        const HediffDef *D = &HEDIFFS[h->type];
        const char *part = h->part < BP_COUNT ? BODY[h->part].label : "whole body";
        int isIll = h->type >= HD_INFECTION;
        const char *sev = isIll ? tfmt("%.0f%%", h->sev * 100) : tfmt("%.0f", h->sev);
        Color c = h->type == HD_SCAR || h->perm ? C_DIM : isIll ? C_WARN : C_BAD;
        Rectangle row = {hx, hy, list.width, S(34)};
        ui_text_fit(tfmt("%s: %s", part, D->label ? D->label : D->name), hx, hy, list.width - S(50), S(13.5f), c);
        ui_text_r(sev, hx + list.width - S(4), hy, S(13), C_DIM);
        const char *tend = h->tendT > 0 ? tfmt("tended (%.0f%%)", h->tendQ * 100) : (D->bleed > 0 || isIll) && h->type != HD_SCAR && !h->perm ? "needs tending" : "";
        if (h->type == HD_BLOODLOSS || h->type == HD_MALNUTRITION || h->type == HD_HYPOTHERMIA || h->type == HD_HEATSTROKE) tend = "";
        ui_text(tend, hx + S(10), hy + S(16), S(12), h->tendT > 0 ? C_GOOD : C_WARN);
        if (isIll && h->immune > 0) {
            ui_bar((Rectangle){hx + list.width - S(84), hy + S(18), S(80), S(8)}, h->immune, (Color){120, 190, 120, 255});
            ui_tip(row, tfmt("%s\nSeverity %.0f%%, immunity %.0f%%. Recover when immunity reaches 100%% first.", D->name, h->sev * 100, h->immune * 100));
        } else ui_tip(row, tfmt("%s on %s\nSeverity %.1f.%s", D->name, part, h->sev, D->bleed > 0 && h->tendT <= 0 ? " Bleeding." : ""));
        hy += S(36);
    }
    ui_unscissor();
}

static void tab_needs(Pawn *p, Rectangle r) {
    float x = r.x + S(14), y = r.y + S(40);
    float bw = S(180);
    if (p->kind == KND_HUMAN) {
        ui_text_b(tfmt("Mood  %.0f%%", p->mood * 100), x, y, S(15), mood_color(p->mood));
        y += S(22);
        Rectangle mb = {x, y, bw, S(16)};
        ui_bar(mb, p->mood, mood_color(p->mood));
        for (int l = 0; l < 3; l++) {
            float th = pawn_break_threshold(p, l);
            DrawRectangle((int)(mb.x + bw * th), (int)mb.y - 2, 2, (int)mb.height + 4, l == 0 ? C_WARN : C_BAD);
        }
        DrawTriangle((Vector2){mb.x + bw * p->moodTarget, mb.y - S(1)}, (Vector2){mb.x + bw * p->moodTarget - S(4), mb.y - S(7)}, (Vector2){mb.x + bw * p->moodTarget + S(4), mb.y - S(7)}, WHITE);
        ui_tip(mb, tfmt("Mood %.0f%%, heading toward %.0f%%.\nBreak thresholds: minor %.0f%%, major %.0f%%, extreme %.0f%%.", p->mood * 100, p->moodTarget * 100,
                        pawn_break_threshold(p, 0) * 100, pawn_break_threshold(p, 1) * 100, pawn_break_threshold(p, 2) * 100));
        y += S(28);
    }
    struct { const char *n, *tip; float v; int show; } needs[] = {
        {"Food", "Hunger. When this runs out, colonists start starving.", p->food, 1},
        {"Rest", "Tiredness. Colonists sleep when this gets low.", p->rest, p->kind != KND_MECH},
        {"Recreation", "Fun. Chatting, games, walks and skygazing restore it.", p->joy, p->kind == KND_HUMAN},
        {"Comfort", "Sitting on chairs and lying in good beds.", p->comfort, p->kind == KND_HUMAN},
        {"Beauty", "How nice the surroundings are. Dirt and corpses are ugly.", p->beauty, p->kind == KND_HUMAN},
        {"Outdoors", "Being outside. Miners and indoor workers need breaks outside.", p->outdoors, p->kind == KND_HUMAN},
    };
    for (int i = 0; i < 6; i++) {
        if (!needs[i].show) continue;
        Rectangle row = {x, y, bw, S(34)};
        ui_text(needs[i].n, x, y, S(13.5f), C_TXT);
        ui_bar((Rectangle){x, y + S(17), bw, S(11)}, needs[i].v, (Color){130, 160, 190, 255});
        ui_tip(row, tfmt("%s: %.0f%%\n%s", needs[i].n, needs[i].v * 100, needs[i].tip));
        y += S(36);
    }
    if (p->kind != KND_HUMAN) return;
    float tx = r.x + S(220), ty = r.y + S(40), tw = r.x + r.width - tx - S(12);
    ui_text_b("Thoughts", tx, ty, S(14.5f), C_TXT);
    ty += S(22);
    Rectangle list = {tx, ty, tw, r.y + r.height - ty - S(10)};
    ui_scissor(list);
    int ths[32];
    float vals[32];
    int ns = pawn_situational(p, ths, vals, 32);
    for (int i = 0; i < ns; i++) {
        float v = vals[i];
        ui_text_fit(THOUGHTS[ths[i]].label, tx, ty, tw - S(40), S(13), C_TXT);
        ui_text_r(tfmt("%+.0f", v), tx + tw - S(4), ty, S(13), v > 0 ? C_GOOD : v < 0 ? C_BAD : C_DIM);
        ty += S(18);
    }
    for (int i = 0; i < p->nth; i++) {
        const Thought *T = &p->th[i];
        float v = pawn_thought_mood(p, i);
        const char *lab = THOUGHTS[T->type].label;
        if (T->other >= 0 && T->other < MAXPAWN && THOUGHTS[T->type].social) lab = tfmt("%s (%s)", lab, pawn_name(&G->pawns[T->other]));
        if (T->stack > 1) lab = tfmt("%s x%d", lab, T->stack);
        Rectangle row = {tx, ty, tw, S(18)};
        ui_text_fit(lab, tx, ty, tw - S(40), S(13), C_TXT);
        ui_text_r(tfmt("%+.0f", v), tx + tw - S(4), ty, S(13), v > 0 ? C_GOOD : v < 0 ? C_BAD : C_DIM);
        ui_tip(row, tfmt("%s\n%.1f days left.", lab, T->ticks / (float)TICKS_DAY));
        ty += S(18);
    }
    if (G->difficulty <= 1) {
        ui_text_fit("Easy storyteller bonus", tx, ty, tw - S(40), S(13), C_DIM);
        ui_text_r("+", tx + tw - S(4), ty, S(13), C_GOOD);
    }
    ui_unscissor();
}

static void tab_gear(Pawn *p, Rectangle r) {
    float x = r.x + S(14), y = r.y + S(40), w = r.width - S(28);
    ui_text_b("Equipment", x, y, S(14.5f), C_TXT);
    y += S(22);
    int me = (int)(p - G->pawns);
    if (p->weapon >= 0) {
        Item *it = &G->items[p->weapon];
        render_item_icon(it->def, it->stuff, (Rectangle){x, y, S(28), S(28)});
        ui_text(item_label(it), x + S(36), y + S(6), S(13.5f), C_TXT);
        const WeaponDef *W = &WEAPONS[it->def];
        ui_tip((Rectangle){x, y, w, S(30)}, W->melee ? tfmt("%s\nMelee damage %d.", item_label(it), W->dmg) : tfmt("%s\nDamage %d, range %d, %d shot%s per burst.", item_label(it), W->dmg, W->range, W->burst, W->burst > 1 ? "s" : ""));
        if (p->faction == FAC_PLAYER && ui_button((Rectangle){x + w - S(60), y + S(3), S(60), S(22)}, "Drop", 1)) {
            int wi = p->weapon;
            p->weapon = -1;
            G->items[wi].holder = -1;
            int t = map_nearest_free(pawn_tile(p), 0, 6);
            if (t >= 0) item_place(wi, t);
            G->items[wi].forbidden = 1;
        }
        y += S(32);
    } else {
        ui_text("No weapon", x, y, S(13.5f), C_DIM);
        y += S(22);
    }
    y += S(8);
    ui_text_b("Apparel", x, y, S(14.5f), C_TXT);
    y += S(22);
    static const char *slotN[AP_SLOTS] = {"Skin", "Legs", "Middle", "Outer", "Head"};
    for (int s = 0; s < AP_SLOTS; s++) {
        int a = p->apparel[s];
        if (a < 0) continue;
        Item *it = &G->items[a];
        render_item_icon(it->def, it->stuff, (Rectangle){x, y, S(28), S(28)});
        ui_text(item_label(it), x + S(36), y + S(1), S(13.5f), C_TXT);
        ui_text(tfmt("%s layer, %d%% hp", slotN[s], it->hp), x + S(36), y + S(16), S(11.5f), C_DIM);
        if (p->faction == FAC_PLAYER && ui_button((Rectangle){x + w - S(60), y + S(3), S(60), S(22)}, "Drop", 1)) {
            p->apparel[s] = -1;
            it->holder = -1;
            int t = map_nearest_free(pawn_tile(p), 0, 6);
            if (t >= 0) item_place(a, t);
            it->forbidden = 1;
            (void)me;
        }
        y += S(32);
    }
    y += S(8);
    ui_text_b("Protection", x, y, S(14.5f), C_TXT);
    y += S(22);
    line_kv(x, &y, "Sharp armor (torso)", tfmt("%.0f%%", pawn_armor(p, BP_TORSO, 1) * 100), C_TXT);
    line_kv(x, &y, "Blunt armor (torso)", tfmt("%.0f%%", pawn_armor(p, BP_TORSO, 0) * 100), C_TXT);
    line_kv(x, &y, "Comfortable temp", tfmt("%.0f to %.0f\xc2\xb0" "C", pawn_temp_min(p), pawn_temp_max(p)), C_TXT);
    if (p->carry >= 0) line_kv(x, &y, "Carrying", item_label(&G->items[p->carry]), C_TXT);
}

static void tab_social(Pawn *p, Rectangle r) {
    float x = r.x + S(14), y = r.y + S(40), w = r.width - S(28);
    int me = (int)(p - G->pawns);
    if (p->lover >= 0 && G->pawns[p->lover].used) {
        ui_text(tfmt("Lover: %s", pawn_name(&G->pawns[p->lover])), x, y, S(14), C_GOOD);
        y += S(24);
    }
    ui_text_b("Opinions", x, y, S(14.5f), C_TXT);
    y += S(22);
    int any = 0;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *o = &G->pawns[i];
        if (i == me || !o->used || o->dead || o->kind != KND_HUMAN || o->faction != FAC_PLAYER) continue;
        float op = 0;
        for (int k = 0; k < p->nth; k++)
            if (p->th[k].other == i && THOUGHTS[p->th[k].type].social) op += pawn_thought_mood(p, k) * 4;
        if (p->lover == i) op += 40;
        any = 1;
        ui_text(pawn_name(o), x, y, S(13.5f), C_TXT);
        Color c = op > 10 ? C_GOOD : op < -10 ? C_BAD : C_DIM;
        ui_text_r(tfmt("%+.0f", op), x + w - S(10), y, S(13.5f), c);
        ui_text(op > 30 ? "friend" : op < -30 ? "rival" : "acquaintance", x + S(170), y, S(12.5f), C_DIM);
        y += S(20);
        if (y > r.y + r.height - S(20)) break;
    }
    if (!any) ui_text("Nobody to talk to.", x, y, S(13.5f), C_DIM);
}

static void tab_log(Pawn *p, Rectangle r) {
    float x = r.x + S(14), y = r.y + S(40), w = r.width - S(28);
    const char *nm = pawn_name(p);
    int any = 0;
    for (int i = 0; i < G->nlog; i++) {
        if (!strstr(G->logText[i], nm)) continue;
        ui_text_fit(G->logText[i], x, y, w - S(80), S(13), C_TXT);
        ui_text_r(tfmt("%.1fd ago", (G->tick - G->logTick[i]) / (float)TICKS_DAY), x + w, y, S(12), C_DIM);
        y += S(19);
        any = 1;
    }
    for (int i = 0; i < nMsgHistory && y < r.y + r.height - S(20); i++) {
        if (!strstr(msgHistory[i], nm)) continue;
        ui_text_fit(msgHistory[i], x, y, w, S(13), C_DIM);
        y += S(19);
        any = 1;
    }
    if (!any) ui_text("Nothing notable yet.", x, y, S(13.5f), C_DIM);
}

static void pawn_tab_window(Pawn *p) {
    Rectangle ir = insp_rect();
    float w = inspTab == 0 ? S(640) : inspTab == 1 ? S(620) : S(520), h = S(470);
    Rectangle r = {ir.x, ir.y - S(26) - h - S(4), w, h};
    if (r.y < S(70)) r.y = S(70);
    ui_layer(L_TAB);
    if (ui_window_titled(r, TAB_LABELS[inspTab])) { inspTab = -1; ui_layer(L_HUD); return; }
    switch (inspTab) {
    case 0: tab_bio(p, r); break;
    case 1: tab_health(p, r); break;
    case 2: tab_needs(p, r); break;
    case 3: tab_gear(p, r); break;
    case 4: tab_social(p, r); break;
    case 5: tab_log(p, r); break;
    }
    ui_layer(L_HUD);
}

static void inspect_tabs(Rectangle ir, const char **labels, int n, int *cur) {
    float x = ir.x;
    for (int k = 0; k < n; k++) {
        float w = ui_text_w(labels[k], S(14)) + S(22);
        Rectangle t = {x, ir.y - S(26), w, S(26)};
        ui_claim(t);
        int act = *cur == k;
        int hot = ui_hot(t);
        DrawRectangleRec(t, act ? (Color){70, 76, 84, 250} : hot ? (Color){54, 58, 64, 245} : (Color){38, 41, 45, 240});
        DrawRectangleLinesEx(t, 1, (Color){96, 102, 110, 255});
        ui_text_c(labels[k], t, S(14), act ? WHITE : C_TXT);
        if (ui_click(t)) {
            *cur = act ? -1 : k;
            sfx_play(SFX_CLICK, 0.8f, 1);
        }
        x += w + S(2);
    }
}

static void pawn_inspect(Rectangle r) {
    Pawn *p = &G->pawns[selPawns[0]];
    float x = r.x + S(12), y = r.y + S(10);
    if (nSelPawns > 1) {
        ui_text_b(tfmt("%d selected", nSelPawns), x, y, S(17), C_TXT);
        y += S(28);
        for (int k = 0; k < nSelPawns && k < 6; k++) {
            Pawn *q = &G->pawns[selPawns[k]];
            ui_text_fit(tfmt("%s - %s", pawn_name(q), pawn_activity(q)), x, y, r.width - S(24), S(13), C_DIM);
            y += S(17);
        }
        return;
    }
    Rectangle port = {r.x + r.width - S(84), r.y + S(8), S(76), S(76)};
    DrawRectangleRec(port, (Color){40, 44, 50, 255});
    render_portrait(p, port);
    DrawRectangleLinesEx(port, 1, (Color){90, 96, 104, 255});
    ui_text_b(ui_shorten(pawn_full_name(p), r.width - S(110), S(17)), x, y, S(17), C_TXT);
    y += S(22);
    const char *sub = pawn_kind_label(p);
    if (p->kind == KND_HUMAN && p->faction != FAC_PLAYER && !p->prisoner) sub = tfmt("%s, %s", sub, G->fac[p->faction].name);
    ui_text_fit(sub, x, y, r.width - S(110), S(13), C_DIM);
    y += S(20);
    char hs[64];
    health_summary(p, hs, 64);
    if (p->kind == KND_HUMAN && (p->faction == FAC_PLAYER || p->prisoner)) {
        ui_text("Mood", x, y, S(13), C_DIM);
        ui_bar((Rectangle){x + S(52), y + S(2), S(140), S(12)}, p->mood, mood_color(p->mood));
        ui_text(tfmt("%.0f%%", p->mood * 100), x + S(198), y, S(13), C_TXT);
        y += S(18);
    }
    ui_text("Health", x, y, S(13), C_DIM);
    ui_text(hs, x + S(52), y, S(13), !strcmp(hs, "Healthy") ? C_GOOD : C_BAD);
    y += S(18);
    if (p->weapon >= 0) {
        ui_text("Weapon", x, y, S(13), C_DIM);
        ui_text_fit(item_label(&G->items[p->weapon]), x + S(52), y, r.width - S(160), S(13), C_TXT);
        y += S(18);
    }
    if (p->prisoner) {
        ui_text(tfmt("Prisoner. Resistance %.1f", p->resistance), x, y, S(13), C_WARN);
        y += S(18);
    }
    if (p->kind == KND_ANIMAL && !p->tame) {
        ui_text(tfmt("Wild. Wildness %.0f%%", SPECIES[p->species].wild * 100), x, y, S(13), C_DIM);
        y += S(18);
    }
    ui_text_fit(pawn_activity(p), x, r.y + r.height - S(24), r.width - S(24), S(13.5f), p->mental ? C_BAD : C_TXT);
    int n = pawn_tab_count(p);
    const char *labels[6];
    for (int k = 0; k < n; k++) labels[k] = TAB_LABELS[pawn_tab_id(p, k)];
    int cur = inspTab >= 0 && inspTab < n ? inspTab : -1;
    inspect_tabs(r, labels, n, &cur);
    inspTab = cur;
}

static void bld_inspect(Rectangle r) {
    Bld *b = &G->blds[selBld];
    const BldDef *d = &BLDS[b->def];
    float x = r.x + S(12), y = r.y + S(10);
    Rectangle ic = {r.x + r.width - S(72), r.y + S(10), S(60), S(60)};
    render_bld_icon(b->def, b->stuff, ic);
    ui_text_b(ui_shorten(bld_label(b), r.width - S(100), S(17)), x, y, S(17), C_TXT);
    y += S(24);
    if (b->state != BS_DONE) {
        int it, c;
        if (bld_needs_material(b, &it, &c)) ui_text(tfmt("Needs %d more %s.", c, ITEMS[it].plural), x, y, S(13.5f), C_WARN);
        else ui_text(tfmt("Construction %.0f%%", 100 * b->work / fmaxf(1, b->total)), x, y, S(13.5f), C_TXT);
        y += S(18);
        ui_text(tfmt("Cost: %s", bld_cost_text(b->def, b->stuff)), x, y, S(13), C_DIM);
        return;
    }
    if (b->faction == FAC_PLAYER || b->faction >= FAC_COUNT) {
        ui_text(tfmt("HP %.0f / %.0f", b->hp, b->hpMax), x, y, S(13), C_DIM);
        if (d->flags & BF_STUFF) ui_text(tfmt("Made of %s", stuff_name(b->stuff)), x + S(130), y, S(13), C_DIM);
        y += S(18);
    }
    if (d->power < 0 && (d->flags & BF_POWERUSE)) {
        const char *st = !b->powerOn ? "switched off" : b->powered ? "powered" : "no power";
        ui_text(tfmt("Power use %.0f W (%s)", -d->power, st), x, y, S(13), b->powered || !b->powerOn ? C_TXT : C_BAD);
        y += S(18);
    }
    if (d->flags & BF_POWERGEN) {
        float out = d->power;
        if (b->def == BD_SOLAR) out *= SKYGLOW * (G->cond[CD_ECLIPSE] > 0 ? 0.1f : 1);
        if (b->def == BD_TURBINE) out *= G->wind;
        if (b->def == BD_GEN_WOOD && b->fuel <= 0) out = 0;
        ui_text(tfmt("Power output %.0f W", out), x, y, S(13), C_GOOD);
        y += S(18);
    }
    if ((d->flags & (BF_POWERUSE | BF_POWERGEN | BF_BATTERY)) && b->net >= 0 && b->net < nNets) {
        PowerNet *N = &NETS[b->net];
        ui_text(tfmt("Grid: +%.0f W / -%.0f W, stored %.0f / %.0f Wd", N->prod, N->use, N->stored, N->cap), x, y, S(12.5f), C_DIM);
        y += S(18);
    }
    if (d->flags & BF_FUEL) {
        ui_text(tfmt("Fuel: %.1f / %.0f wood", b->fuel, d->fuelCap), x, y, S(13), b->fuel > 0 ? C_TXT : C_BAD);
        y += S(18);
    }
    if (b->def == BD_HEATER || b->def == BD_COOLER) {
        ui_text(tfmt("Target temperature %.0f\xc2\xb0" "C", b->target), x, y, S(13), C_TXT);
        y += S(18);
    }
    if (d->flags & BF_BED) {
        if (b->medical) ui_text("Medical bed", x, y, S(13), C_INFO);
        else if (b->forPrisoners) ui_text("For prisoners", x, y, S(13), C_WARN);
        else {
            const char *o0 = b->owner[0] >= 0 && G->pawns[b->owner[0]].used ? pawn_name(&G->pawns[b->owner[0]]) : "nobody";
            if (b->def == BD_DBED) {
                const char *o1 = b->owner[1] >= 0 && G->pawns[b->owner[1]].used ? pawn_name(&G->pawns[b->owner[1]]) : "nobody";
                ui_text(tfmt("Owners: %s, %s", o0, o1), x, y, S(13), C_TXT);
            } else ui_text(tfmt("Owner: %s", o0), x, y, S(13), C_TXT);
        }
        y += S(18);
    }
    if (b->def == BD_RESEARCH || b->def == BD_RESEARCH_HI) {
        if (G->curResearch >= 0) ui_text(tfmt("Researching %s: %.0f%%", RESEARCH[G->curResearch].name, 100 * G->research[G->curResearch] / RESEARCH[G->curResearch].cost), x, y, S(13), C_TXT);
        else ui_text("No research project selected.", x, y, S(13), C_WARN);
        y += S(18);
    }
    if (b->def == BD_GRAVE && b->contents >= 0 && G->items[b->contents].used && G->items[b->contents].corpse >= 0) {
        ui_text(tfmt("Grave of %s", pawn_name(&G->pawns[G->items[b->contents].corpse])), x, y, S(13), C_TXT);
        y += S(18);
    }
    int room = G->roomOf[IDX(b->x, b->y)];
    if (room >= 0 && room < nRooms && !ROOMS[room].outdoors && y < r.y + r.height - S(40)) {
        ui_text(tfmt("%s: %s, %.0f\xc2\xb0" "C", room_role_name(ROOMS[room].role), room_imp_name(ROOMS[room].imp), ROOMS[room].temp), x, y, S(13), C_DIM);
        y += S(18);
    }
    if (d->desc) ui_text_wrap(d->desc, (Rectangle){x, fmaxf(y + S(4), r.y + r.height - S(44)), r.width - S(24), S(40)}, S(12.5f), C_DIM, 1);
    if (d->flags & BF_BENCH) {
        int cur = openDialog == DLG_BILLS && dlgArg == selBld ? 0 : -1;
        const char *labels[1] = {"Bills"};
        inspect_tabs(r, labels, 1, &cur);
        if (cur == 0 && openDialog != DLG_BILLS) ui_open_dialog(DLG_BILLS, selBld, 0);
        else if (cur < 0 && openDialog == DLG_BILLS) openDialog = DLG_NONE;
    }
}

static void zone_inspect(Rectangle r) {
    Zone *Z = &G->zones[selZone];
    float x = r.x + S(12), y = r.y + S(10);
    ui_text_b(Z->name, x, y, S(17), C_TXT);
    y += S(24);
    ui_text(tfmt("%d cells", Z->cells), x, y, S(13), C_DIM);
    y += S(20);
    if (Z->type == ZN_GROW) {
        ui_text("Plant", x, y + S(4), S(13.5f), C_DIM);
        if (ui_button((Rectangle){x + S(60), y, S(200), S(24)}, PLANTS[Z->plant].name, 1)) {
            char labels[16][64];
            int codes[16], n = 0;
            for (int pl = 1; pl < PL_COUNT && n < 16; pl++) {
                const PlantDef *P = &PLANTS[pl];
                if (!P->sowable || !research_done(P->research)) continue;
                snprintf(labels[n], 64, "%s (%.1f days)", P->name, P->growDays);
                codes[n++] = pl;
            }
            ui_float_menu_open((const char(*)[64])labels, codes, n, 2, selZone);
        }
        const PlantDef *P = &PLANTS[Z->plant];
        ui_tip((Rectangle){x + S(60), y, S(200), S(24)}, tfmt("%s\nGrows in %.1f days in good conditions. Needs fertility %.0f%%.%s", P->name, P->growDays, P->minFert * 100,
                                                            P->harvestItem ? tfmt("\nYields %d %s.", P->harvestCount, ITEMS[P->harvestItem].plural) : ""));
        y += S(32);
        if (ui_checkbox((Rectangle){x, y, S(260), S(24)}, Z->allowSow, "Allow sowing")) Z->allowSow = !Z->allowSow;
        y += S(28);
        int grow = 0, total = 0;
        float sum = 0;
        int N = G->W * G->H;
        for (int t = 0; t < N; t++)
            if (G->zone[t] == selZone + 1) {
                total++;
                if (G->plant[t] == Z->plant) { grow++; sum += G->growth[t]; }
            }
        ui_text(tfmt("Planted %d/%d, average growth %.0f%%", grow, total, grow ? sum / grow * 100 : 0), x, y, S(13), C_DIM);
    } else {
        ui_text("Priority", x, y + S(4), S(13.5f), C_DIM);
        if (ui_button((Rectangle){x + S(70), y, S(140), S(24)}, PRIO_NAMES[clampi(Z->prio, 0, 4)], 1)) {
            char labels[5][64];
            int codes[5];
            for (int i = 0; i < 5; i++) {
                str_copy(labels[i], PRIO_NAMES[4 - i], 64);
                codes[i] = 4 - i;
            }
            ui_float_menu_open((const char(*)[64])labels, codes, 5, 4, selZone);
        }
        y += S(32);
        int cur = openDialog == DLG_STORAGE && dlgArg == selZone ? 0 : -1;
        const char *labels[1] = {"Storage"};
        inspect_tabs(r, labels, 1, &cur);
        if (cur == 0 && openDialog != DLG_STORAGE) ui_open_dialog(DLG_STORAGE, selZone, 0);
        else if (cur < 0 && openDialog == DLG_STORAGE) openDialog = DLG_NONE;
        ui_text_wrap("Haulers bring things here when it accepts them. Click Storage to choose what goes here.", (Rectangle){x, y, r.width - S(24), S(60)}, S(12.5f), C_DIM, 1);
    }
}

static void item_inspect(Rectangle r) {
    Item *it = &G->items[selItem];
    float x = r.x + S(12), y = r.y + S(10);
    render_item_icon(it->def, it->stuff, (Rectangle){r.x + r.width - S(70), r.y + S(10), S(58), S(58)});
    ui_text_b(ui_shorten(item_label(it), r.width - S(100), S(17)), x, y, S(17), C_TXT);
    y += S(26);
    const ItemDef *D = &ITEMS[it->def];
    if (it->def == IT_CORPSE) {
        ui_text(it->rot > 10 * TICKS_DAY ? "Desiccated" : it->rot > 2.5f * TICKS_DAY ? "Rotting" : "Fresh", x, y, S(13.5f), it->rot > 2.5f * TICKS_DAY ? C_BAD : C_TXT);
        y += S(18);
    } else {
        ui_text(tfmt("Value %.0f silver%s", item_value(it), it->count > 1 ? tfmt(" (%.1f each)", item_value(it) / it->count) : ""), x, y, S(13), C_DIM);
        y += S(18);
        if (D->cat == IC_APPAREL || D->cat == IC_RANGED || D->cat == IC_MELEE || D->cat == IC_ART) {
            ui_text(tfmt("HP %d%%", it->hp), x, y, S(13), it->hp < 50 ? C_WARN : C_DIM);
            y += S(18);
        }
        if (D->rotDays > 0) {
            float left = D->rotDays - it->rot / TICKS_DAY;
            float temp = map_temp(it->tile);
            ui_text(temp <= 0 ? "Frozen, won't spoil." : tfmt("Spoils in %.1f days%s", left, temp < 10 ? " (slowed by cold)" : ""), x, y, S(13), left < 1 ? C_WARN : C_DIM);
            y += S(18);
        }
        if (D->nutrition > 0) {
            ui_text(tfmt("Nutrition %.2f each", D->nutrition), x, y, S(13), C_DIM);
            y += S(18);
        }
        if (D->cat == IC_RANGED || D->cat == IC_MELEE) {
            const WeaponDef *W = &WEAPONS[it->def];
            ui_text(W->melee ? tfmt("Melee damage %d", W->dmg) : tfmt("Damage %d, range %d, burst %d", W->dmg, W->range, W->burst), x, y, S(13), C_DIM);
            y += S(18);
        }
    }
    if (it->forbidden) ui_text("Forbidden: colonists won't touch it.", x, y, S(13), C_BAD);
}

static void plant_inspect(Rectangle r) {
    int t = selPlant;
    const PlantDef *P = &PLANTS[G->plant[t]];
    float x = r.x + S(12), y = r.y + S(10);
    ui_text_b(P->name, x, y, S(17), C_TXT);
    y += S(26);
    ui_text(tfmt("Growth %.0f%%", G->growth[t] * 100), x, y, S(13.5f), C_TXT);
    y += S(18);
    float temp = map_temp(t), light = map_glow(t);
    const char *why = temp < P->minTemp ? "Not growing: too cold." : light < 0.5f && P->kind != PK_TREE ? "Not growing: too dark." : G->growth[t] >= 1 ? "Fully grown." : "Growing.";
    ui_text(why, x, y, S(13), strstr(why, "Not") ? C_WARN : C_DIM);
    y += S(18);
    if (P->harvestItem) {
        ui_text(tfmt("Harvest: %d %s%s", P->harvestCount, ITEMS[P->harvestItem].plural, G->growth[t] >= 0.95f ? " (ready)" : ""), x, y, S(13), C_DIM);
        y += S(18);
    }
    if (P->woodYield) {
        ui_text(tfmt("Wood: about %d", (int)(P->woodYield * G->growth[t])), x, y, S(13), C_DIM);
        y += S(18);
    }
    ui_text(tfmt("Fertility here %.0f%%", map_fertility(t) * 100), x, y, S(13), C_DIM);
    if (G->plantFlags[t] & PF_BLIGHT) ui_text("Blighted!", x + S(200), y, S(13), C_BAD);
}

static void draw_gizmos(void);
static void handle_results(void);
static void designator_panel(Rectangle r);

void hud_inspect(void) {
    handle_results();
    Rectangle r = insp_rect();
    gizmoArea = (Rectangle){r.x + r.width + S(10), r.y - S(100), SW - (r.x + r.width + S(10)) - S(260), r.height + S(100)};
    if (toolMode != TOOL_NONE) {
        ui_window(r);
        designator_panel(r);
        return;
    }
    int any = nSelPawns || selItem >= 0 || selBld >= 0 || selZone >= 0 || selPlant >= 0;
    if (!any) { inspTab = -1; return; }
    if (openTab != TAB_NONE && openTab != TAB_ARCH) return;
    ui_window(r);
    if (nSelPawns) pawn_inspect(r);
    else if (selBld >= 0) bld_inspect(r);
    else if (selZone >= 0) zone_inspect(r);
    else if (selItem >= 0) item_inspect(r);
    else if (selPlant >= 0) plant_inspect(r);
    draw_gizmos();
    if (nSelPawns == 1 && inspTab >= 0) pawn_tab_window(&G->pawns[selPawns[0]]);
}

static void handle_results(void) {
    if (fmResultKind <= 0) return;
    int kind = fmResultKind, code = fmResultCode, arg = fmResultArg;
    switch (kind) {
    case 1: {
        Bld *b = &G->blds[arg];
        if (!b->used) break;
        if (code < 0) b->owner[0] = b->owner[1] = -1;
        else {
            Pawn *p = &G->pawns[code];
            for (int i = 0; i < MAXBLD; i++) {
                Bld *o = &G->blds[i];
                if (!o->used) continue;
                if (o->owner[0] == code) o->owner[0] = -1;
                if (o->owner[1] == code) o->owner[1] = -1;
            }
            if (b->def == BD_DBED && b->owner[0] >= 0) b->owner[1] = (int16_t)code;
            else b->owner[0] = (int16_t)code;
            p->bed = (int16_t)arg;
        }
        break;
    }
    case 2: G->zones[arg].plant = (uint8_t)code; work_invalidate(); break;
    case 3: G->pawns[arg].medPolicy = (uint8_t)code; break;
    case 4: G->zones[arg].prio = (uint8_t)code; things_store_dirty(); break;
    case 5: toolArg2 = code; G->stuffSel[toolArg] = code; break;
    case 6: G->pawns[arg].areaMask = (uint8_t)code; break;
    case 7: G->pawns[arg].master = (int16_t)code; break;
    case 8: toolArg2 = code; break;
    default: return;
    }
    fmResultKind = -1;
}

static void gz_designate_toggle(int *gi, int flag, const char *label, int spr, const char *tip, int t) {
    int on = (G->plantFlags[t] & flag) != 0;
    if (ui_gizmo((*gi)++, on ? "Cancel" : label, on ? SP_ic_cancel : spr, WHITE, tip, on, 1)) {
        if (on) G->plantFlags[t] &= (uint8_t)~flag;
        else G->plantFlags[t] |= (uint8_t)flag;
        work_invalidate();
    }
}

static void draw_gizmos(void) {
    int gi = 0;
    if (nSelPawns) {
        int cols = 0, drafted = 0, animals = 0, wild = 0, prisoners = 0;
        for (int k = 0; k < nSelPawns; k++) {
            Pawn *p = &G->pawns[selPawns[k]];
            if (pawn_is_colonist(p)) { cols++; drafted += p->drafted; }
            if (p->kind == KND_ANIMAL && p->tame && p->faction == FAC_PLAYER) animals++;
            if (p->kind == KND_ANIMAL && p->faction == FAC_WILD) wild++;
            if (p->prisoner) prisoners++;
        }
        if (cols) {
            int allD = drafted == cols;
            if (ui_gizmo(gi++, allD ? "Undraft" : "Draft", SP_ic_draft, WHITE, "Draft colonists to control them directly in combat. Drafted colonists stop working. (R)", allD, 1)) ui_toggle_draft();
            if (drafted) {
                Pawn *p0 = &G->pawns[selPawns[0]];
                int faw = p0->fireAtWill;
                if (ui_gizmo(gi++, "Fire at will", SP_ic_attack, WHITE, "If on, drafted colonists shoot at enemies on their own.", faw, 1))
                    for (int k = 0; k < nSelPawns; k++) G->pawns[selPawns[k]].fireAtWill = !faw;
            }
            if (cols == 1) {
                Pawn *p = &G->pawns[selPawns[0]];
                if (p->carry >= 0 && ui_gizmo(gi++, "Drop", SP_ic_haul, WHITE, "Drop what this colonist is carrying.", 0, 1)) haul_drop_carry(p);
            }
        }
        if (wild) {
            Pawn *p = &G->pawns[selPawns[0]];
            if (ui_gizmo(gi++, p->pdesig == PD_HUNT ? "Cancel hunt" : "Hunt", SP_ic_hunt, WHITE, "Mark to be hunted by colonists with Hunting work enabled and a ranged weapon.", p->pdesig == PD_HUNT, 1)) {
                int v = p->pdesig == PD_HUNT ? PD_NONE : PD_HUNT;
                for (int k = 0; k < nSelPawns; k++)
                    if (G->pawns[selPawns[k]].faction == FAC_WILD) G->pawns[selPawns[k]].pdesig = (uint8_t)v;
            }
            if (ui_gizmo(gi++, p->pdesig == PD_TAME ? "Cancel tame" : "Tame", SP_ic_tame, WHITE, "Mark to be tamed by a handler. Bring food: handlers feed it while taming.", p->pdesig == PD_TAME, 1)) {
                int v = p->pdesig == PD_TAME ? PD_NONE : PD_TAME;
                for (int k = 0; k < nSelPawns; k++)
                    if (G->pawns[selPawns[k]].faction == FAC_WILD) G->pawns[selPawns[k]].pdesig = (uint8_t)v;
            }
        }
        if (animals) {
            Pawn *p = &G->pawns[selPawns[0]];
            if (ui_gizmo(gi++, p->pdesig == PD_SLAUGHTER ? "Cancel" : "Slaughter", SP_ic_slaughter, WHITE, "Mark to be slaughtered by a handler for meat and leather.", p->pdesig == PD_SLAUGHTER, 1)) {
                int v = p->pdesig == PD_SLAUGHTER ? PD_NONE : PD_SLAUGHTER;
                for (int k = 0; k < nSelPawns; k++)
                    if (G->pawns[selPawns[k]].tame) G->pawns[selPawns[k]].pdesig = (uint8_t)v;
            }
        }
        if (prisoners == 1) {
            Pawn *p = &G->pawns[selPawns[0]];
            if (ui_gizmo(gi++, "Release", SP_ic_flee, WHITE, "Let this prisoner go. Their faction will like you more.", 0, 1)) {
                p->prisoner = 0;
                p->guest = 1;
                int fac = p->faction;
                if (fac > FAC_PLAYER && fac < FAC_MECH) G->fac[fac].goodwill = clampi(G->fac[fac].goodwill + 12, -100, 100);
                int L = lord_create(LORD_FLEE, fac, pawn_tile(p));
                if (L >= 0) p->lord = (int16_t)L;
                p->faction = FAC_WILD;
                ai_interrupt(p);
                message_add(tfmt("%s was released.", pawn_name(p)), C_INFO);
            }
        }
        if (G->devMode && nSelPawns) {
            Pawn *p = &G->pawns[selPawns[0]];
            if (ui_gizmo(gi++, "Dev: heal", SP_ic_heart, C_INFO, "Remove all injuries and illness.", 0, 1)) {
                p->nhd = 0;
                for (int b = 0; b < BP_COUNT; b++) p->partHP[b] = BODY[b].maxHP;
                p->downed = 0;
                p->bleed = 0;
                pawn_update_capacities(p);
            }
            if (ui_gizmo(gi++, "Dev: kill", SP_ic_skull, C_INFO, "Kill instantly.", 0, 1)) pawn_kill(p, -1, "dev");
            if (p->kind == KND_HUMAN && ui_gizmo(gi++, "Dev: break", SP_ic_alert, C_INFO, "Start a random mental break.", 0, 1)) pawn_start_mental(p, 1 + rndi(MS_FIRESTART));
            if (p->kind == KND_HUMAN && p->faction != FAC_PLAYER && ui_gizmo(gi++, "Dev: recruit", SP_ic_plus, C_INFO, "Join the colony.", 0, 1)) pawn_recruit(p);
        }
        return;
    }
    if (selBld >= 0) {
        Bld *b = &G->blds[selBld];
        const BldDef *d = &BLDS[b->def];
        if (b->state != BS_DONE) {
            if (ui_gizmo(gi++, "Cancel", SP_ic_cancel, WHITE, "Cancel this blueprint. Delivered materials are dropped.", 0, 1)) {
                bld_destroy(selBld, 1, 0);
                selBld = -1;
            }
            if (G->devMode && ui_gizmo(gi++, "Dev: finish", SP_ic_star, C_INFO, "Finish construction now.", 0, 1)) bld_finish(selBld);
            return;
        }
        int own = b->faction == FAC_PLAYER || b->faction >= FAC_COUNT;
        if (own && ui_gizmo(gi++, b->decon ? "Cancel" : "Deconstruct", b->decon ? SP_ic_cancel : SP_ic_deconstruct, WHITE, "Tear this down and get back most of the materials.", b->decon, 1)) {
            b->decon = !b->decon;
            work_invalidate();
        }
        if (b->faction != FAC_PLAYER) return;
        if ((d->flags & BF_POWERUSE) || b->def == BD_SWITCH) {
            if (ui_gizmo(gi++, b->powerOn ? "Switch off" : "Switch on", b->powerOn ? SP_ic_power : SP_ic_nopower, WHITE, "Turn this on or off.", b->powerOn, 1)) {
                b->powerOn = !b->powerOn;
                powerDirty = 1;
                lightDirty = 1;
            }
        }
        if (b->def == BD_HEATER || b->def == BD_COOLER) {
            if (ui_gizmo(gi++, "-1\xc2\xb0" "C", SP_ic_minus, WHITE, "Lower the target temperature. Shift: -10.", 0, 1)) b->target -= IsKeyDown(KEY_LEFT_SHIFT) ? 10 : 1;
            if (ui_gizmo(gi++, "+1\xc2\xb0" "C", SP_ic_plus, WHITE, "Raise the target temperature. Shift: +10.", 0, 1)) b->target += IsKeyDown(KEY_LEFT_SHIFT) ? 10 : 1;
            b->target = clampf(b->target, -40, 60);
        }
        if (d->flags & BF_BED) {
            if (!b->medical && !b->forPrisoners && ui_gizmo(gi++, "Assign", SP_ic_claim, WHITE, "Choose who sleeps here.", 0, 1)) {
                char labels[24][64];
                int codes[24], n = 0;
                str_copy(labels[n], "Nobody", 64);
                codes[n++] = -1;
                for (int i = 0; i < MAXPAWN && n < 24; i++)
                    if (pawn_is_colonist(&G->pawns[i])) {
                        str_copy(labels[n], pawn_name(&G->pawns[i]), 64);
                        codes[n++] = i;
                    }
                ui_float_menu_open((const char(*)[64])labels, codes, n, 1, selBld);
            }
            if (ui_gizmo(gi++, "Medical", SP_ic_medical, WHITE, "Medical beds are only used by patients. Doctors tend better here.", b->medical, 1)) {
                b->medical = !b->medical;
                if (b->medical) b->forPrisoners = 0, b->owner[0] = b->owner[1] = -1;
                roomsDirty = 1;
            }
            if (ui_gizmo(gi++, "Prisoners", SP_ic_prisoner, WHITE, "Make this a prisoner bed. Captured enemies are kept here.", b->forPrisoners, 1)) {
                b->forPrisoners = !b->forPrisoners;
                if (b->forPrisoners) b->medical = 0, b->owner[0] = b->owner[1] = -1;
                roomsDirty = 1;
            }
        }
        if (d->flags & BF_DOOR) {
            if (ui_gizmo(gi++, "Hold open", SP_ic_door, WHITE, "Keep this door open. Lets heat and cold through.", b->holdOpen, 1)) b->holdOpen = !b->holdOpen;
        }
        if (d->flags & BF_FUEL) {
            if (G->devMode && ui_gizmo(gi++, "Dev: fuel", SP_ic_fuel, C_INFO, "Fill fuel.", 0, 1)) b->fuel = d->fuelCap;
        }
        if (d->flags & BF_BENCH) {
            if (ui_gizmo(gi++, "Bills", SP_ic_bills, WHITE, "Add and manage jobs for this workbench.", openDialog == DLG_BILLS, 1)) ui_open_dialog(DLG_BILLS, selBld, 0);
        }
        return;
    }
    if (selZone >= 0) {
        if (ui_gizmo(gi++, "Delete", SP_ic_erase, WHITE, "Remove this zone.", 0, 1)) {
            zone_delete(selZone);
            selZone = -1;
            work_invalidate();
            return;
        }
        if (ui_gizmo(gi++, "Expand", SP_ic_plus, WHITE, "Drag to add more cells to this zone.", 0, 1)) {
            Zone *Z = &G->zones[selZone];
            toolMode = TOOL_ZONE;
            toolArg = Z->type == ZN_STOCK ? ZT_STOCK : Z->type == ZN_DUMP ? ZT_DUMP : ZT_GROW;
        }
        if (ui_gizmo(gi++, "Shrink", SP_ic_minus, WHITE, "Drag to remove cells from zones.", 0, 1)) {
            toolMode = TOOL_ZONE;
            toolArg = ZT_DELETE;
        }
        return;
    }
    if (selItem >= 0) {
        Item *it = &G->items[selItem];
        if (ui_gizmo(gi++, it->forbidden ? "Allow" : "Forbid", it->forbidden ? SP_ic_allow : SP_ic_forbid, WHITE, "Forbidden things are left alone by colonists.", it->forbidden, 1)) {
            it->forbidden = !it->forbidden;
            work_invalidate();
        }
        if (G->devMode && ui_gizmo(gi++, "Dev: x10", SP_ic_plus, C_INFO, "Multiply stack.", 0, 1)) it->count = (int16_t)clampi(it->count * 10, 1, ITEMS[it->def].stack);
        if (G->devMode && ui_gizmo(gi++, "Dev: delete", SP_ic_cancel, C_INFO, "Destroy.", 0, 1)) {
            item_destroy(selItem);
            selItem = -1;
        }
        return;
    }
    if (selPlant >= 0) {
        int t = selPlant;
        const PlantDef *P = &PLANTS[G->plant[t]];
        if (P->harvestItem && G->growth[t] >= 0.95f) gz_designate_toggle(&gi, PF_HARVEST, "Harvest", SP_ic_harvest, "Harvest this plant when it's ready.", t);
        gz_designate_toggle(&gi, PF_CUT, P->kind == PK_TREE ? "Chop" : "Cut", P->kind == PK_TREE ? SP_ic_chop : SP_ic_cut, "Cut this plant down.", t);
        if (G->devMode && ui_gizmo(gi++, "Dev: grow", SP_ic_grow, C_INFO, "Grow fully.", 0, 1)) G->growth[t] = 1;
    }
}

int architect_grid_items(int cat, int *out, int max) {
    int n = 0;
    if (cat == AC_FLOORS) {
        for (int f = 1; f < FL_COUNT && n < max; f++) {
            if (f == FL_SMOOTH) continue;
            out[n++] = 1000 + f;
        }
        return n;
    }
    for (int d = 1; d < BD_COUNT && n < max; d++) {
        const BldDef *D = &BLDS[d];
        if (D->flags & BF_NOPLAYER) continue;
        if (D->cat != cat) continue;
        out[n++] = d;
    }
    return n;
}

static const char *ORDER_NAMES[ORD_COUNT] = {"Mine", "Chop wood", "Harvest", "Cut plants", "Hunt", "Tame", "Slaughter", "Deconstruct", "Cancel", "Forbid", "Allow", "Haul", "Smooth floor", "Claim"};
static const int ORDER_SPR[ORD_COUNT] = {SP_ic_mine, SP_ic_chop, SP_ic_harvest, SP_ic_cut, SP_ic_hunt, SP_ic_tame, SP_ic_slaughter, SP_ic_deconstruct, SP_ic_cancel, SP_ic_forbid, SP_ic_allow, SP_ic_haul, SP_ic_floor, SP_ic_claim};
static const char *ORDER_TIPS[ORD_COUNT] = {"Mark rock to be dug out. Ore yields resources, rock yields stone chunks.", "Mark trees to be cut down for wood.", "Mark grown plants to be harvested.",
                                            "Mark plants to be cut. Clears space for building.", "Mark wild animals to be hunted for meat and leather.", "Mark wild animals to be tamed.",
                                            "Mark tame animals for slaughter.", "Mark buildings to be torn down. Returns most materials.", "Remove designations and blueprints in an area.",
                                            "Forbid items so colonists ignore them.", "Allow forbidden items.", "", "Smooth rough stone floors so they're beautiful.", ""};
static const int ORDER_LIST[] = {ORD_MINE, ORD_CHOP, ORD_HARVEST, ORD_CUT, ORD_HUNT, ORD_TAME, ORD_SLAUGHTER, ORD_DECON, ORD_CANCEL, ORD_FORBID, ORD_ALLOW, ORD_SMOOTH};
static const char *ZONE_NAMES[ZT_COUNT] = {"Stockpile", "Dumping zone", "Growing zone", "Delete zone"};
static const int ZONE_SPR[ZT_COUNT] = {SP_ic_stockpile, SP_ic_dump, SP_ic_grow, SP_ic_erase};
static const char *ZONE_TIPS[ZT_COUNT] = {"Haulers carry items here to store them. Drag to place.", "Where stone chunks and corpses get dumped. Drag to place.",
                                          "Growers sow crops here. Pick the crop in the zone's info panel. Needs fertile soil.", "Remove zone cells."};
static const char *AREA_TOOL_NAMES[AT_COUNT] = {"Expand home", "Clear home", "Build roof", "No roof", "Clear roof area", "Expand area 1", "Expand area 2", "Expand area 3", "Clear areas"};
static const int AREA_SPR[AT_COUNT] = {SP_ic_home, SP_ic_erase, SP_ic_roof, SP_ic_noroof, SP_ic_erase, SP_ic_area, SP_ic_area, SP_ic_area, SP_ic_erase};
static const char *AREA_TIPS[AT_COUNT] = {"The home area is where colonists clean, fight fires and repair.", "Remove tiles from the home area.", "Colonists will build roofs here.",
                                          "Colonists will remove roofs here and never roof it.", "Clear roof build and no-roof marks.", "Allowed areas limit where colonists can go. Set them in the Assign tab.",
                                          "", "", "Remove tiles from all allowed areas."};

static int archHover = -1;

static void select_tool_bld(int d) {
    toolMode = TOOL_BUILD;
    toolArg = d;
    toolArg2 = (BLDS[d].flags & BF_STUFF) ? bld_stuff_choice(d, G->stuffSel[d]) : 0;
    ui_clear_selection();
}

void hud_architect(void) {
    float cw = S(150), rh = S(30);
    float listH = AC_COUNT * rh + S(8);
    Rectangle cr = {0, SH - S(34) - listH, cw, listH};
    ui_window(cr);
    for (int c = 0; c < AC_COUNT; c++) {
        Rectangle r = {cr.x + S(4), cr.y + S(4) + c * rh, cw - S(8), rh - S(2)};
        if (ui_button_flat(r, AC_NAMES[c], archCat == c)) archCat = c;
    }
    int items[64], n = 0;
    float bw = S(84), bh = S(94), gap = S(4);
    if (archCat == AC_ORDERS) n = (int)(sizeof ORDER_LIST / sizeof ORDER_LIST[0]);
    else if (archCat == AC_ZONE) n = ZT_COUNT + AT_COUNT;
    else n = architect_grid_items(archCat, items, 64);
    int cols = (int)((SW - cw - S(260)) / (bw + gap));
    if (cols > 8) cols = 8;
    if (cols < 3) cols = 3;
    int rows = (n + cols - 1) / cols;
    Rectangle gr = {cw + S(4), SH - S(34) - rows * (bh + gap) - S(8), cols * (bw + gap) + S(8), rows * (bh + gap) + S(8)};
    if (n) ui_window(gr);
    int hover = -1;
    for (int i = 0; i < n; i++) {
        Rectangle r = {gr.x + S(4) + (i % cols) * (bw + gap), gr.y + S(4) + (i / cols) * (bh + gap), bw, bh};
        const char *label = "";
        int spr = -1, active = 0, avail = 1;
        const char *tip = "";
        int bdef = 0;
        if (archCat == AC_ORDERS) {
            int o = ORDER_LIST[i];
            label = ORDER_NAMES[o];
            spr = ORDER_SPR[o];
            tip = ORDER_TIPS[o];
            active = toolMode == TOOL_ORDER && toolArg == o;
        } else if (archCat == AC_ZONE) {
            if (i < ZT_COUNT) {
                label = ZONE_NAMES[i];
                spr = ZONE_SPR[i];
                tip = ZONE_TIPS[i];
                active = toolMode == TOOL_ZONE && toolArg == i;
            } else {
                int a = i - ZT_COUNT;
                label = AREA_TOOL_NAMES[a];
                spr = AREA_SPR[a];
                tip = AREA_TIPS[a];
                active = toolMode == TOOL_AREA && toolArg == a;
            }
        } else {
            int it = items[i];
            if (it >= 1000) {
                int f = it - 1000;
                label = FLOOR_NAMES[f];
                avail = floor_available(f);
                active = toolMode == TOOL_FLOOR && toolArg == f;
                tip = tfmt("%s\nCost: %d %s per tile. Beauty %+.0f.%s", FLOOR_NAMES[f], FLOOR_COST[f], FLOOR_COST_ITEM[f] > 0 ? ITEMS[FLOOR_COST_ITEM[f]].plural : "stone blocks",
                           FLOOR_BEAUTY[f], avail ? "" : tfmt("\nNeeds research: %s", RESEARCH[FLOOR_RESEARCH[f]].name));
            } else {
                bdef = it;
                const BldDef *D = &BLDS[it];
                label = D->name;
                avail = bld_available(it);
                active = toolMode == TOOL_BUILD && toolArg == it;
                int st = (D->flags & BF_STUFF) ? bld_stuff_choice(it, G->stuffSel[it]) : 0;
                tip = tfmt("%s\n\n%s\n\nCost: %s%s%s", D->name, D->desc ? D->desc : "", bld_cost_text(it, st), D->power < 0 ? tfmt("\nPower: %.0f W", -D->power) : D->power > 0 ? tfmt("\nGenerates up to %.0f W", D->power) : "",
                           avail ? "" : tfmt("\n\nNeeds research: %s", RESEARCH[D->research].name));
            }
        }
        int hot = ui_hot(r);
        if (hot) hover = i;
        Color base = active ? (Color){80, 98, 72, 255} : !avail ? (Color){40, 42, 45, 255} : hot ? (Color){74, 80, 88, 255} : (Color){52, 56, 61, 255};
        DrawRectangleRec(r, base);
        DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)(r.height * 0.4f), (Color){255, 255, 255, 14}, (Color){255, 255, 255, 0});
        DrawRectangleLinesEx(r, 1, hot ? (Color){180, 186, 190, 255} : (Color){92, 98, 104, 255});
        Rectangle icr = {r.x + S(10), r.y + S(6), r.width - S(20), r.height - S(36)};
        Color tint = avail ? WHITE : (Color){120, 120, 120, 160};
        if (archCat == AC_ORDERS || archCat == AC_ZONE) render_sprite_fit(spr, icr, tint);
        else if (items[i] >= 1000) {
            int f = items[i] - 1000;
            DrawRectangleRec((Rectangle){icr.x + S(6), icr.y + S(4), icr.width - S(12), icr.height - S(8)}, (Color){0, 0, 0, 60});
            static const int tt[FL_COUNT] = {0, TT_WOODFLOOR, TT_STRAW, TT_CONCRETE, TT_STEEL, TT_CARPET, TT_CARPET, TT_CARPET, TT_STONETILE, TT_FLAGSTONE, TT_STERILE, TT_BRIDGE, TT_SMOOTHSTONE};
            int id = tt[f];
            Rectangle src = {(float)((id % TERR_COLS) * TERR_CELL + TERR_PAD), (float)((id / TERR_COLS) * TERR_CELL + TERR_PAD), 128, 128};
            Color c = f == FL_CARPET_RED ? (Color){200, 80, 74, 255} : f == FL_CARPET_BLUE ? (Color){80, 104, 180, 255} : f == FL_CARPET_GREEN ? (Color){84, 140, 88, 255} : WHITE;
            if (!avail) c = (Color){c.r / 2, c.g / 2, c.b / 2, 255};
            DrawTexturePro(TERRTEX, src, (Rectangle){icr.x + S(8), icr.y + S(6), icr.width - S(16), icr.height - S(12)}, (Vector2){0, 0}, 0, c);
        } else render_bld_icon(bdef, (BLDS[bdef].flags & BF_STUFF) ? bld_stuff_choice(bdef, G->stuffSel[bdef]) : 0, icr);
        float fs = S(12);
        Rectangle lr = {r.x + S(2), r.y + r.height - S(30), r.width - S(4), S(28)};
        ui_text_wrap(label, (Rectangle){lr.x + S(2), lr.y, lr.width - S(4), lr.height}, fs, avail ? C_TXT : C_DIM2, 1);
        if (tip && tip[0]) ui_tip(r, tip);
        if (ui_click(r)) {
            sfx_play(SFX_CLICK, 1, 1);
            if (!avail) { sfx_play(SFX_ERROR, 0.6f, 1); continue; }
            if (archCat == AC_ORDERS) { toolMode = TOOL_ORDER; toolArg = ORDER_LIST[i]; }
            else if (archCat == AC_ZONE) {
                if (i < ZT_COUNT) { toolMode = TOOL_ZONE; toolArg = i; }
                else { toolMode = TOOL_AREA; toolArg = i - ZT_COUNT; }
            } else if (items[i] >= 1000) {
                toolMode = TOOL_FLOOR;
                toolArg = items[i] - 1000;
                toolArg2 = FLOOR_COST_ITEM[toolArg] < 0 ? ST_GRANITE : 0;
                if (FLOOR_COST_ITEM[toolArg] < 0) {
                    int best = ST_GRANITE, bc = -1;
                    for (int s = ST_GRANITE; s <= ST_SLATE; s++) {
                        int c = count_item(STUFF[s].itemDef);
                        if (c > bc) { bc = c; best = s; }
                    }
                    toolArg2 = best;
                }
            } else select_tool_bld(items[i]);
            ui_clear_selection();
        }
    }
    archHover = hover;
}

static void designator_panel(Rectangle r) {
    float x = r.x + S(12), y = r.y + S(10);
    if (toolMode == TOOL_BUILD) {
        const BldDef *d = &BLDS[toolArg];
        ui_text_b(d->name, x, y, S(17), C_TXT);
        render_bld_icon(toolArg, toolArg2, (Rectangle){r.x + r.width - S(70), r.y + S(10), S(58), S(58)});
        y += S(24);
        ui_text_fit(tfmt("Cost: %s", bld_cost_text(toolArg, toolArg2)), x, y, r.width - S(100), S(13), can_afford_hint(toolArg, toolArg2) ? C_DIM : C_WARN);
        y += S(18);
        if (d->flags & BF_ROTATE) {
            ui_text("Rotate with Q / E", x, y, S(12.5f), C_DIM);
            y += S(18);
        }
        if (d->desc) y += ui_text_wrap(d->desc, (Rectangle){x, y, r.width - S(100), S(50)}, S(12.5f), C_DIM, 1);
        if (d->flags & BF_STUFF) {
            Rectangle b = {x, r.y + r.height - S(32), S(200), S(24)};
            const char *lab = tfmt("Material: %s (%d)", stuff_name(toolArg2), count_item(STUFF[toolArg2].itemDef));
            if (ui_button(b, lab, 1)) {
                int opts[ST_COUNT];
                int n = stuff_options(toolArg, opts, ST_COUNT);
                char labels[ST_COUNT][64];
                int codes[ST_COUNT];
                for (int k = 0; k < n; k++) {
                    snprintf(labels[k], 64, "%s (%d)", STUFF[opts[k]].name, count_item(STUFF[opts[k]].itemDef));
                    codes[k] = opts[k];
                }
                ui_float_menu_open((const char(*)[64])labels, codes, n, 5, 0);
            }
            ui_tip(b, "What it's made of. Stone is tough and doesn't burn but builds slowly. Wood is quick but flammable.");
        }
        ui_text_r("Right-click to stop", r.x + r.width - S(10), r.y + r.height - S(24), S(12), C_DIM2);
        return;
    }
    if (toolMode == TOOL_FLOOR) {
        ui_text_b(FLOOR_NAMES[toolArg], x, y, S(17), C_TXT);
        y += S(24);
        ui_text(tfmt("Cost per tile: %d %s", FLOOR_COST[toolArg], FLOOR_COST_ITEM[toolArg] > 0 ? ITEMS[FLOOR_COST_ITEM[toolArg]].plural : ITEMS[STUFF[toolArg2].itemDef].plural), x, y, S(13), C_DIM);
        y += S(18);
        ui_text(tfmt("Beauty %+.0f. Drag to place.", FLOOR_BEAUTY[toolArg]), x, y, S(13), C_DIM);
        if (FLOOR_COST_ITEM[toolArg] < 0) {
            Rectangle b = {x, r.y + r.height - S(32), S(220), S(24)};
            if (ui_button(b, tfmt("Stone: %s (%d)", stuff_name(toolArg2), count_item(STUFF[toolArg2].itemDef)), 1)) {
                char labels[5][64];
                int codes[5];
                for (int k = 0; k < 5; k++) {
                    snprintf(labels[k], 64, "%s blocks (%d)", STUFF[ST_GRANITE + k].name, count_item(STUFF[ST_GRANITE + k].itemDef));
                    codes[k] = ST_GRANITE + k;
                }
                ui_float_menu_open((const char(*)[64])labels, codes, 5, 8, 0);
            }
        }
        ui_text_r("Right-click to stop", r.x + r.width - S(10), r.y + r.height - S(24), S(12), C_DIM2);
        return;
    }
    const char *nm = toolMode == TOOL_ORDER ? ORDER_NAMES[toolArg] : toolMode == TOOL_ZONE ? ZONE_NAMES[toolArg] : AREA_TOOL_NAMES[toolArg];
    const char *tip = toolMode == TOOL_ORDER ? ORDER_TIPS[toolArg] : toolMode == TOOL_ZONE ? ZONE_TIPS[toolArg] : AREA_TIPS[toolArg];
    ui_text_b(nm, x, y, S(17), C_TXT);
    y += S(26);
    ui_text_wrap(tip, (Rectangle){x, y, r.width - S(24), S(80)}, S(13), C_DIM, 1);
    ui_text_r("Drag to mark. Right-click to stop.", r.x + r.width - S(10), r.y + r.height - S(24), S(12), C_DIM2);
}
