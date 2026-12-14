#include "game.h"
#include <stdarg.h>

const int AREA_BITS[5] = {0, AREA_HOME, AREA_A1, AREA_A2, AREA_A3};
static const Color SKINS[] = {{246, 220, 198, 255}, {236, 196, 166, 255}, {214, 166, 126, 255}, {192, 142, 102, 255}, {156, 104, 72, 255}, {116, 76, 54, 255}, {88, 60, 44, 255}};
static const Color HAIRS[] = {{38, 30, 26, 255}, {66, 46, 30, 255}, {108, 72, 42, 255}, {140, 66, 36, 255}, {176, 74, 40, 255}, {212, 172, 104, 255}, {232, 220, 186, 255}, {170, 168, 164, 255}, {228, 226, 222, 255}};
static const int HAIR_MALE[] = {0, 1, 2, 3, 13, 9, 10, 8, 12, 1, 2};
static const int HAIR_FEMALE[] = {4, 5, 6, 7, 11, 12, 8, 1, 3, 5, 4};

int pawn_tile(const Pawn *p) { return IDX(p->x, p->y); }
int pawn_has_trait(const Pawn *p, int tr) {
    for (int i = 0; i < p->ntraits; i++)
        if (p->traits[i] == tr) return 1;
    return 0;
}
int pawn_is_colonist(const Pawn *p) { return p->used && !p->dead && p->kind == KND_HUMAN && p->faction == FAC_PLAYER && !p->prisoner; }
int pawn_capable_violence(const Pawn *p) { return p->kind != KND_HUMAN || !(p->noWork & (1u << WK_HUNT)); }
int pawn_can_work(const Pawn *p, int wk) { return !(p->noWork & (1u << wk)) && p->pri[wk] > 0; }

int pawn_hostile_to(const Pawn *a, const Pawn *b) {
    if (a == b || !a->used || !b->used || a->dead || b->dead) return 0;
    if (a->mental == MS_BERSERK || b->mental == MS_BERSERK) return 1;
    if (a->mental == MS_MANHUNTER) return b->kind == KND_HUMAN;
    if (b->mental == MS_MANHUNTER) return a->kind == KND_HUMAN;
    if (a->prisoner || b->prisoner) return 0;
    int fa = a->faction, fb = b->faction;
    if (fa == FAC_WILD || fb == FAC_WILD) return 0;
    if (fa == fb) return 0;
    if (fa == FAC_MECH || fb == FAC_MECH) return 1;
    int other = fa == FAC_PLAYER ? fb : fb == FAC_PLAYER ? fa : -1;
    if (other >= 0) return G->fac[other].hostile;
    return G->fac[fa].hostile != G->fac[fb].hostile;
}

void pawn_log(const char *fmt, ...) {
    char buf[96];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    for (int i = MAXLOG - 1; i > 0; i--) {
        memcpy(G->logText[i], G->logText[i - 1], 80);
        G->logTick[i] = G->logTick[i - 1];
    }
    str_copy(G->logText[0], buf, 80);
    G->logTick[0] = (int)G->tick;
    if (G->nlog < MAXLOG) G->nlog++;
}

void pawn_set_status(Pawn *p, const char *s) { str_copy(p->status, s, sizeof p->status); }

static int skill_disabled(const Pawn *p, int sk) {
    static const int map[SK_COUNT][3] = {{-1, -1, -1}, {-1, -1, -1}, {WK_CONSTRUCT, -1, -1}, {WK_MINE, -1, -1}, {WK_COOK, -1, -1}, {WK_GROW, WK_PLANTCUT, -1},
                                          {WK_HANDLE, -1, -1}, {WK_CRAFT, WK_SMITH, WK_TAILOR}, {WK_ART, -1, -1}, {WK_DOCTOR, -1, -1}, {WK_WARDEN, -1, -1}, {WK_RESEARCH, -1, -1}};
    if (sk == SK_SHOOT || sk == SK_MELEE) return !pawn_capable_violence(p);
    int any = 0, all = 1;
    for (int k = 0; k < 3; k++) {
        if (map[sk][k] < 0) continue;
        any = 1;
        if (!(p->noWork & (1u << map[sk][k]))) all = 0;
    }
    return any && all;
}

static void base_init(Pawn *p, int kind, int species, int faction) {
    memset(p, 0, sizeof *p);
    p->used = 1;
    p->kind = (uint8_t)kind;
    p->species = (uint8_t)species;
    p->faction = (uint8_t)faction;
    p->weapon = p->carry = p->bed = p->master = p->lord = p->target = p->lover = -1;
    for (int s = 0; s < AP_SLOTS; s++) p->apparel[s] = -1;
    p->food = rnd_range(0.7f, 1.0f);
    p->rest = rnd_range(0.7f, 1.0f);
    p->joy = rnd_range(0.6f, 1.0f);
    p->comfort = 0.5f;
    p->beauty = 0.5f;
    p->outdoors = 0.8f;
    p->mood = p->moodTarget = 0.6f;
    p->conscious = p->moving = p->manip = p->sight = p->breath = 1;
    for (int b = 0; b < BP_COUNT; b++) p->partHP[b] = BODY[b].maxHP;
    for (int w = 0; w < WK_COUNT; w++) p->pri[w] = 3;
    for (int h = 0; h < 24; h++) p->sched[h] = (h < 6 || h >= 22) ? SCH_SLEEP : SCH_ANY;
    p->medPolicy = MED_BEST;
    p->fireAtWill = 1;
    p->bodySize = 1;
    p->lastAttacker = -1;
    p->dir = 0;
}

int pawn_create(int kind, int species, int faction) {
    for (int i = 0; i < MAXPAWN; i++) {
        if (G->pawns[i].used) continue;
        Pawn *p = &G->pawns[i];
        base_init(p, kind, species, faction);
        if (kind == KND_HUMAN) pawn_generate_human(p, faction, 18, 62);
        else if (kind == KND_ANIMAL) pawn_generate_animal(p, species);
        else pawn_generate_mech(p, species);
        return i;
    }
    return -1;
}

static int pick_backstory(int adult, int tribal) {
    int n = adult ? NADULT : NCHILD;
    const Backstory *B = adult ? ADULTHOODS : CHILDHOODS;
    for (int k = 0; k < 40; k++) {
        int i = rndi(n);
        int isTribal = strstr(B[i].title, "Trib") != NULL || strstr(B[i].title, "Herbal") != NULL;
        if (tribal && !isTribal && chance(0.85f)) continue;
        if (!tribal && isTribal && chance(0.9f)) continue;
        return i;
    }
    return rndi(n);
}

void pawn_generate_human(Pawn *p, int faction, int minAge, int maxAge) {
    int kind = p->kind, sp = p->species;
    base_init(p, kind, sp, faction);
    p->gender = (uint8_t)rndi(2);
    if (p->gender == 0) {
        int r = rndi(100);
        p->body = r < 60 ? 0 : r < 75 ? 2 : r < 87 ? 3 : 4;
        p->hair = (uint8_t)HAIR_MALE[rndi(sizeof HAIR_MALE / sizeof(int))];
        str_copy(p->first, MALE_NAMES[rndi(NMALE)], 16);
    } else {
        int r = rndi(100);
        p->body = r < 75 ? 1 : r < 90 ? 2 : 3;
        p->hair = (uint8_t)HAIR_FEMALE[rndi(sizeof HAIR_FEMALE / sizeof(int))];
        str_copy(p->first, FEMALE_NAMES[rndi(NFEMALE)], 16);
    }
    p->head = (uint8_t)rndi(6);
    str_copy(p->last, LAST_NAMES[rndi(NLAST)], 16);
    if (chance(0.35f)) str_copy(p->nick, NICKNAMES[rndi(NNICK)], 16);
    int span = maxAge - minAge;
    p->age = (int16_t)(minAge + (int)(span * powf(rndf(), 1.6f)));
    p->skin = SKINS[rndi(7)];
    p->hairc = p->age > 50 && chance(0.6f) ? HAIRS[7 + rndi(2)] : HAIRS[rndi(7)];
    int tribal = faction == FAC_TRIBE || (faction == FAC_PLAYER && G && G->scenario == SCN_TRIBE);
    p->child = (int16_t)pick_backstory(0, tribal);
    p->adult = p->age >= 20 ? (int16_t)pick_backstory(1, tribal) : -1;
    p->noWork = CHILDHOODS[p->child].noWork | (p->adult >= 0 ? ADULTHOODS[p->adult].noWork : 0);
    int nt = chance(0.3f) ? 1 : chance(0.7f) ? 2 : 3;
    p->ntraits = 0;
    for (int k = 0; k < 40 && p->ntraits < nt; k++) {
        int t = 1 + rndi(TRT_COUNT - 1);
        int ok = 1;
        for (int j = 0; j < p->ntraits; j++) {
            if (p->traits[j] == t) ok = 0;
            if (TRAITS[t].conflictGroup && TRAITS[t].conflictGroup == TRAITS[p->traits[j]].conflictGroup) ok = 0;
        }
        if (t == TRT_FIREBUG && (p->noWork & (1u << WK_FIREFIGHT))) ok = 0;
        if (ok) p->traits[p->ntraits++] = (int8_t)t;
    }
    if (pawn_has_trait(p, TRT_FIREBUG)) p->noWork |= 1u << WK_FIREFIGHT;
    float ageF = clampf((p->age - 16) / 30.0f, 0, 1.3f);
    for (int s = 0; s < SK_COUNT; s++) p->skill[s] = (uint8_t)rndi(4) + (uint8_t)(rndf() * 4 * ageF);
    for (int k = 0; k < 3; k++) {
        const Backstory *c = &CHILDHOODS[p->child];
        if (c->skills[k] >= 0) p->skill[c->skills[k]] += (uint8_t)c->amounts[k];
        if (p->adult >= 0) {
            const Backstory *a = &ADULTHOODS[p->adult];
            if (a->skills[k] >= 0) p->skill[a->skills[k]] += (uint8_t)a->amounts[k];
        }
    }
    int majors = 0;
    for (int s = 0; s < SK_COUNT; s++) {
        p->skill[s] = (uint8_t)clampi(p->skill[s], 0, 20);
        if (skill_disabled(p, s)) { p->skill[s] = 0; p->passion[s] = 0; continue; }
        float pc = 0.12f + p->skill[s] * 0.035f;
        if (chance(pc)) {
            p->passion[s] = 1;
            if (majors < 2 && chance(0.3f)) { p->passion[s] = 2; majors++; }
        }
        p->xp[s] = rndf() * 800;
    }
    p->food = rnd_range(0.7f, 1);
    p->rest = rnd_range(0.75f, 1);
    p->medPolicy = MED_BEST;
}

void pawn_generate_animal(Pawn *p, int species) {
    const SpeciesDef *s = &SPECIES[species];
    p->gender = (uint8_t)rndi(2);
    p->age = (int16_t)rndr(1, s->lifeYears / 2 + 1);
    p->bodySize = s->size;
    p->wild = s->wild;
    p->food = rnd_range(0.5f, 1);
    p->prodT = rndf();
    if (p->faction == FAC_PLAYER) p->tame = 1;
    if (chance(0.5f)) str_copy(p->first, NICKNAMES[rndi(NNICK)], 16);
    for (int h = 0; h < 24; h++) p->sched[h] = SCH_ANY;
}

void pawn_generate_mech(Pawn *p, int mk) {
    p->bodySize = MECHS[mk].size;
    p->food = p->rest = p->joy = 1;
    p->age = 0;
}

int pawn_spawn(int idx, int tile) {
    Pawn *p = &G->pawns[idx];
    if (tile < 0) tile = G->startTile;
    p->x = p->nx = (int16_t)TX(tile);
    p->y = p->ny = (int16_t)TY(tile);
    p->fx = p->x + 0.5f;
    p->fy = p->y + 0.5f;
    p->moveT = p->moveTotal = 0;
    p->plen = p->ppos = 0;
    p->job.type = JB_NONE;
    p->spawnTick = (int)G->tick;
    p->dir = (uint8_t)rndi(4);
    pawn_update_capacities(p);
    pawn_set_status(p, "Standing.");
    return idx;
}

void pawn_teleport(Pawn *p, int tile) {
    p->x = p->nx = (int16_t)TX(tile);
    p->y = p->ny = (int16_t)TY(tile);
    p->fx = p->x + 0.5f;
    p->fy = p->y + 0.5f;
    p->plen = p->ppos = 0;
    p->moveT = 0;
}

int pawn_at(int tile, int skip) {
    int x = TX(tile), y = TY(tile);
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!p->used || p->dead || i == skip) continue;
        if (p->x == x && p->y == y) return i;
    }
    return -1;
}

void pawn_despawn(Pawn *p) {
    int idx = (int)(p - G->pawns);
    ai_release_all(p);
    if (p->carry >= 0) item_destroy(p->carry);
    if (p->weapon >= 0) item_destroy(p->weapon);
    for (int s = 0; s < AP_SLOTS; s++)
        if (p->apparel[s] >= 0) item_destroy(p->apparel[s]);
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used) continue;
        if (b->owner[0] == idx) b->owner[0] = -1;
        if (b->owner[1] == idx) b->owner[1] = -1;
    }
    p->used = 0;
}

void pawn_equip(Pawn *p, int item) {
    int idx = (int)(p - G->pawns);
    if (p->weapon >= 0 && p->weapon != item) {
        int w = p->weapon;
        p->weapon = -1;
        G->items[w].holder = -1;
        int t = map_nearest_free(pawn_tile(p), 0, 8);
        if (t >= 0) item_place(w, t);
        else item_destroy(w);
    }
    Item *it = &G->items[item];
    item_unplace(item);
    it->holder = (int16_t)idx;
    it->resv = 0;
    it->forbidden = 0;
    p->weapon = (int16_t)item;
}

void pawn_wear(Pawn *p, int item) {
    int idx = (int)(p - G->pawns);
    int slot = APPAREL[G->items[item].def].slot;
    if (p->apparel[slot] >= 0 && p->apparel[slot] != item) {
        int a = p->apparel[slot];
        p->apparel[slot] = -1;
        G->items[a].holder = -1;
        int t = map_nearest_free(pawn_tile(p), 0, 8);
        if (t >= 0) item_place(a, t);
        else item_destroy(a);
    }
    Item *it = &G->items[item];
    item_unplace(item);
    it->holder = (int16_t)idx;
    it->resv = 0;
    it->forbidden = 0;
    p->apparel[slot] = (int16_t)item;
}

void pawn_drop_equipment(Pawn *p, int all) {
    int t = pawn_tile(p);
    if (p->weapon >= 0) {
        int w = p->weapon;
        p->weapon = -1;
        G->items[w].holder = -1;
        int nt = map_nearest_free(t, 0, 8);
        if (nt >= 0) item_place(w, nt);
        else item_destroy(w);
    }
    if (all) {
        for (int s = 0; s < AP_SLOTS; s++) {
            int a = p->apparel[s];
            if (a < 0) continue;
            p->apparel[s] = -1;
            G->items[a].holder = -1;
            G->items[a].hp = (int16_t)clampi(G->items[a].hp - rndi(30), 10, 100);
            int nt = map_nearest_free(t, 0, 8);
            if (nt >= 0) item_place(a, nt);
            else item_destroy(a);
        }
    }
    haul_drop_carry(p);
}

float pawn_temp_min(const Pawn *p) {
    if (p->kind == KND_MECH) return -100;
    if (p->kind == KND_ANIMAL) {
        int sp = p->species;
        if (sp == SPC_POLARBEAR || sp == SPC_ARCTICFOX || sp == SPC_WOOLOX || sp == SPC_CARIBOU || sp == SPC_GLIMMERHORN) return -55;
        if (sp == SPC_CAMEL || sp == SPC_TORTOISE) return -5;
        return -25;
    }
    float ins = 0;
    for (int s = 0; s < AP_SLOTS; s++) {
        int a = p->apparel[s];
        if (a < 0) continue;
        const Item *it = &G->items[a];
        float f = APPAREL[it->def].stuffCats & SC_FABRIC ? STUFF[it->stuff].insCold : 1.0f;
        if (f <= 0) f = 1;
        ins += APPAREL[it->def].insCold * f;
    }
    return 16 - ins;
}
float pawn_temp_max(const Pawn *p) {
    if (p->kind == KND_MECH) return 200;
    if (p->kind == KND_ANIMAL) {
        int sp = p->species;
        if (sp == SPC_POLARBEAR || sp == SPC_ARCTICFOX || sp == SPC_WOOLOX) return 30;
        return 45;
    }
    float ins = 0;
    for (int s = 0; s < AP_SLOTS; s++) {
        int a = p->apparel[s];
        if (a >= 0) ins += APPAREL[G->items[a].def].insHeat;
    }
    return 26 + ins;
}

float pawn_armor(const Pawn *p, int part, int sharp) {
    if (p->kind != KND_HUMAN) return p->kind == KND_MECH ? (sharp ? 0.4f : 0.2f) : 0;
    float total = 0;
    for (int s = 0; s < AP_SLOTS; s++) {
        int a = p->apparel[s];
        if (a < 0) continue;
        const Item *it = &G->items[a];
        int d = it->def;
        int covers = 0;
        int torsoish = part == BP_TORSO || part == BP_NECK || part >= BP_HEART && part <= BP_SPINE;
        int arm = part >= BP_LARM && part <= BP_RHAND;
        int leg = part >= BP_LLEG && part <= BP_RFOOT;
        int head = part >= BP_HEAD && part <= BP_REYE;
        switch (APPAREL[d].slot) {
        case AP_SKIN: covers = torsoish || arm; break;
        case AP_LEGS: covers = leg; break;
        case AP_MIDDLE: covers = torsoish; break;
        case AP_OUTER: covers = torsoish || arm || (leg && d != IT_JACKET); break;
        case AP_HEAD: covers = head && part != BP_LEYE && part != BP_REYE; break;
        }
        if (!covers) continue;
        float r;
        if (APPAREL[d].stuffCats && it->stuff) {
            float k = APPAREL[d].slot == AP_HEAD ? 0.9f : 0.45f;
            r = (sharp ? STUFF[it->stuff].armorSharp : STUFF[it->stuff].armorBlunt) * k;
        } else r = sharp ? APPAREL[d].armorSharp : APPAREL[d].armorBlunt;
        r *= 0.8f + it->quality * 0.07f;
        total += r;
    }
    return total;
}

static int hd_for_dmg(int dmgType) {
    switch (dmgType) {
    case DM_CUT: return HD_CUT;
    case DM_STAB: return HD_STAB;
    case DM_BULLET: return HD_GUNSHOT;
    case DM_BLUNT: return HD_BRUISE;
    case DM_BURN: return HD_BURN;
    case DM_BITE: return HD_BITE;
    case DM_SCRATCH: return HD_SCRATCH;
    case DM_BOMB: return HD_CRUSH;
    case DM_FROST: return HD_FROSTBITE;
    }
    return HD_BRUISE;
}

int pawn_find_hediff(const Pawn *p, int type) {
    for (int i = 0; i < p->nhd; i++)
        if (p->hd[i].type == type) return i;
    return -1;
}

static int is_injury(int t) { return t >= HD_CUT && t <= HD_FROSTBITE; }
static int is_disease(int t) { return t == HD_INFECTION || t == HD_FLU || t == HD_PLAGUE; }

void pawn_add_hediff(Pawn *p, int type, int part, float sev) {
    if (!is_injury(type) && type != HD_MISSING) {
        for (int i = 0; i < p->nhd; i++)
            if (p->hd[i].type == type && (part < 0 || p->hd[i].part == part)) {
                p->hd[i].sev += sev;
                return;
            }
    }
    if (p->nhd >= MAXHEDIFF) {
        for (int i = 0; i < p->nhd; i++)
            if (p->hd[i].type == type && p->hd[i].part == part) { p->hd[i].sev += sev; return; }
        return;
    }
    Hediff *h = &p->hd[p->nhd++];
    memset(h, 0, sizeof *h);
    h->type = (uint8_t)type;
    h->part = (uint8_t)(part < 0 ? 255 : part);
    h->sev = sev;
    h->infT = rndr(TICKS_DAY / 3, TICKS_DAY);
}

static void remove_hediff(Pawn *p, int i) {
    p->hd[i] = p->hd[--p->nhd];
}

static int part_destroyed(const Pawn *p, int part) {
    for (int i = 0; i < p->nhd; i++)
        if (p->hd[i].type == HD_MISSING && p->hd[i].part == part) return 1;
    int par = BODY[part].parent;
    if (par >= 0 && par != BP_TORSO) return part_destroyed(p, par);
    return 0;
}

static int pick_part(Pawn *p) {
    float r = rndf();
    int outer[] = {BP_TORSO, BP_NECK, BP_HEAD, BP_LEYE, BP_REYE, BP_LARM, BP_RARM, BP_LLEG, BP_RLEG};
    float w[] = {0.52f, 0.075f, 0.08f, 0.015f, 0.015f, 0.077f, 0.077f, 0.07f, 0.07f};
    float tot = 0;
    for (int i = 0; i < 9; i++) tot += w[i];
    r *= tot;
    int part = BP_TORSO;
    for (int i = 0; i < 9; i++) {
        r -= w[i];
        if (r <= 0) { part = outer[i]; break; }
    }
    if (part == BP_LARM && chance(0.14f)) part = BP_LHAND;
    if (part == BP_RARM && chance(0.14f)) part = BP_RHAND;
    if (part == BP_LLEG && chance(0.12f)) part = BP_LFOOT;
    if (part == BP_RLEG && chance(0.12f)) part = BP_RFOOT;
    if (part_destroyed(p, part)) part = BODY[part].parent >= 0 ? BODY[part].parent : BP_TORSO;
    if (part_destroyed(p, part)) part = BP_TORSO;
    return part;
}

static void destroy_part(Pawn *p, int part) {
    for (int i = 0; i < p->nhd; i++)
        if (p->hd[i].part == part && is_injury(p->hd[i].type)) { remove_hediff(p, i); i--; }
    pawn_add_hediff(p, HD_MISSING, part, BODY[part].maxHP);
    p->hd[p->nhd - 1].sev = BODY[part].maxHP * 0.4f;
    for (int c = 0; c < BP_COUNT; c++)
        if (BODY[c].parent == part) {
            for (int i = 0; i < p->nhd; i++)
                if (p->hd[i].part == c) { remove_hediff(p, i); i--; }
        }
}

static float body_scale(const Pawn *p) {
    if (p->kind == KND_ANIMAL) return SPECIES[p->species].hp;
    if (p->kind == KND_MECH) return MECHS[p->species].hp;
    return 1;
}

void pawn_damage(Pawn *p, float dmg, int dmgType, int attacker, float ap, int part) {
    if (!p->used || p->dead || dmg <= 0) return;
    if (G->godMode && p->faction == FAC_PLAYER && p->kind == KND_HUMAN) return;
    if (pawn_has_trait(p, TRT_THICKSKIN)) dmg *= 0.5f;
    if (part < 0) part = pick_part(p);
    int sharp = dmgType == DM_CUT || dmgType == DM_STAB || dmgType == DM_BULLET || dmgType == DM_BITE || dmgType == DM_SCRATCH;
    float arm = pawn_armor(p, part, sharp) - ap;
    if (arm > 0 && dmgType != DM_BURN && dmgType != DM_FROST) {
        float r = rndf();
        if (r < arm * 0.5f) {
            return;
        }
        if (r < arm) { dmg *= 0.5f; if (sharp) dmgType = DM_BLUNT; }
    }
    if ((part == BP_TORSO) && (dmgType == DM_BULLET || dmgType == DM_STAB) && chance(0.3f)) {
        int inner[] = {BP_HEART, BP_LLUNG, BP_RLUNG, BP_LIVER, BP_STOMACH, BP_KIDNEYS, BP_SPINE};
        int c = inner[rndi(7)];
        if (!part_destroyed(p, c)) part = c;
    }
    if (part == BP_HEAD && (dmgType == DM_BULLET || dmgType == DM_BLUNT || dmgType == DM_STAB) && chance(0.35f)) {
        part = chance(0.5f) ? BP_BRAIN : BP_SKULL;
        if (part_destroyed(p, part)) part = BP_HEAD;
    }
    float scale = body_scale(p);
    float maxhp = BODY[part].maxHP * scale;
    int ht = hd_for_dmg(dmgType);
    if (p->kind == KND_MECH && (ht == HD_CUT || ht == HD_STAB || ht == HD_GUNSHOT || ht == HD_BITE || ht == HD_SCRATCH)) ht = HD_CRUSH;
    pawn_add_hediff(p, ht, part, dmg);
    float sum = 0;
    for (int i = 0; i < p->nhd; i++)
        if (p->hd[i].part == part && is_injury(p->hd[i].type)) sum += p->hd[i].sev;
    if (sum >= maxhp) {
        destroy_part(p, part);
        if (p->kind == KND_HUMAN && p->faction == FAC_PLAYER)
            pawn_log("%s lost their %s", pawn_name(p), BODY[part].label);
    }
    p->hitFlash = 1;
    p->lastAttacker = (int16_t)attacker;
    p->lastHitT = (int)G->tick;
    if (p->kind != KND_MECH && (sharp || dmg > 8)) map_add_filth(pawn_tile(p), 2, 20 + (int)dmg * 2);
    (void)0;
    if (p->job.type == JB_SLEEP) { p->job.type = JB_NONE; }
    pawn_update_capacities(p);
    int vital = part == BP_BRAIN || part == BP_HEART || part == BP_NECK || part == BP_HEAD || part == BP_TORSO || part == BP_LIVER;
    if (vital && part_destroyed(p, part)) {
        pawn_kill(p, attacker, tfmt("destroyed %s", BODY[part].label));
        return;
    }
    if (part_destroyed(p, BP_LLUNG) && part_destroyed(p, BP_RLUNG)) {
        pawn_kill(p, attacker, "lungs destroyed");
        return;
    }
    if (p->kind == KND_ANIMAL && attacker >= 0 && attacker < MAXPAWN && !p->tame && G->pawns[attacker].kind == KND_HUMAN && !p->downed && p->mental != MS_MANHUNTER) {
        const SpeciesDef *S = &SPECIES[p->species];
        if (chance(S->manhunt) || S->predator && chance(0.4f)) {
            pawn_start_mental(p, MS_MANHUNTER);
            p->target = (int16_t)attacker;
        }
    }
}

void pawn_update_capacities(Pawn *p) {
    float scale = body_scale(p);
    float sum[BP_COUNT] = {0};
    p->pain = 0;
    p->bleed = 0;
    float bloodloss = 0, cons = 1;
    for (int i = 0; i < p->nhd; i++) {
        Hediff *h = &p->hd[i];
        const HediffDef *D = &HEDIFFS[h->type];
        if (is_injury(h->type) || h->type == HD_MISSING) {
            if (h->part < BP_COUNT) sum[h->part] += is_injury(h->type) ? h->sev : BODY[h->part].maxHP * scale;
            float pf = D->pain * 1.6f * h->sev / scale;
            if (h->tendQ > 0) pf *= 0.6f;
            p->pain += pf;
            if (h->tendQ <= 0) p->bleed += D->bleed * h->sev / scale * (h->type == HD_MISSING ? 0.4f : 1);
        } else {
            p->pain += D->pain * fminf(h->sev, 1);
            switch (h->type) {
            case HD_BLOODLOSS: bloodloss = h->sev; break;
            case HD_INFECTION: case HD_FLU: case HD_PLAGUE: cons -= h->sev * 0.25f; break;
            case HD_MALNUTRITION: cons -= h->sev * 0.35f; break;
            case HD_HYPOTHERMIA: case HD_HEATSTROKE: if (h->sev > 0.3f) cons -= (h->sev - 0.3f) * 1.1f; break;
            case HD_FOODPOISON: cons -= h->sev * 0.15f; break;
            case HD_ASHSICK: if (h->sev > 0.4f) cons -= (h->sev - 0.4f); break;
            case HD_SCAR: p->pain += 0.01f; break;
            }
        }
    }
    if (p->kind == KND_MECH) { p->pain = 0; p->bleed = 0; }
    if (pawn_has_trait(p, TRT_DELICATE)) p->pain *= 1.5f;
    for (int b = 0; b < BP_COUNT; b++) p->partHP[b] = fmaxf(0, BODY[b].maxHP - sum[b] / scale);
    float brain = p->partHP[BP_BRAIN] / BODY[BP_BRAIN].maxHP;
    if (part_destroyed(p, BP_BRAIN)) brain = 0;
    cons *= brain;
    if (bloodloss > 0.25f) cons -= (bloodloss - 0.25f) * 1.1f;
    cons -= clampf(p->pain - 0.15f, 0, 1) * 0.35f;
    p->conscious = clampf(cons, 0, 1);
    float legs[2];
    for (int s = 0; s < 2; s++) {
        int leg = s ? BP_RLEG : BP_LLEG, foot = s ? BP_RFOOT : BP_LFOOT;
        float l = part_destroyed(p, leg) ? 0 : p->partHP[leg] / BODY[leg].maxHP;
        if (part_destroyed(p, foot)) l *= 0.5f;
        else l *= 0.7f + 0.3f * p->partHP[foot] / BODY[foot].maxHP;
        legs[s] = l;
    }
    float mv = (legs[0] + legs[1]) * 0.5f;
    if (part_destroyed(p, BP_SPINE)) mv = 0;
    p->moving = clampf(mv * fminf(1, p->conscious * 1.1f), 0, 1);
    float arms[2];
    for (int s = 0; s < 2; s++) {
        int arm = s ? BP_RARM : BP_LARM, hand = s ? BP_RHAND : BP_LHAND;
        float a = part_destroyed(p, arm) ? 0 : p->partHP[arm] / BODY[arm].maxHP;
        if (part_destroyed(p, hand)) a *= 0.3f;
        arms[s] = a;
    }
    p->manip = clampf((arms[0] + arms[1]) * 0.5f * fminf(1, p->conscious * 1.1f), 0, 1);
    p->sight = clampf(((part_destroyed(p, BP_LEYE) ? 0 : 1) + (part_destroyed(p, BP_REYE) ? 0 : 1)) * 0.5f, 0, 1);
    p->breath = clampf((p->partHP[BP_LLUNG] / BODY[BP_LLUNG].maxHP + p->partHP[BP_RLUNG] / BODY[BP_RLUNG].maxHP) * 0.5f, 0, 1);
    float painLimit = pawn_has_trait(p, TRT_DELICATE) ? 0.65f : 0.8f;
    int down = p->conscious < 0.3f || p->moving < 0.16f || (p->kind != KND_MECH && p->pain > painLimit);
    if (down && !p->downed) {
        p->downed = 1;
        p->drafted = 0;
        haul_drop_carry(p);
        if (p->job.type != JB_NONE) ai_interrupt(p);
        if (p->kind == KND_MECH) { pawn_kill(p, p->lastAttacker, "destroyed"); return; }
        if (p->mental && p->mental != MS_MANHUNTER) pawn_end_mental(p);
        if (pawn_is_colonist(p)) message_add(tfmt("%s is down.", pawn_name(p)), (Color){255, 160, 100, 255});
        pawn_set_status(p, "Downed.");
    } else if (!down && p->downed) {
        p->downed = 0;
        pawn_set_status(p, "Standing.");
    }
}

float pawn_move_speed(const Pawn *p) {
    float base = p->kind == KND_HUMAN ? 4.6f : p->kind == KND_ANIMAL ? SPECIES[p->species].speed : MECHS[p->species].speed;
    if (pawn_has_trait(p, TRT_SWIFT)) base *= 1.25f;
    if (pawn_has_trait(p, TRT_PLODDER)) base *= 0.8f;
    base *= 0.25f + 0.75f * p->moving;
    if (p->kind == KND_HUMAN && p->carry >= 0) base *= 0.92f;
    if (p->mental == MS_SADWANDER || p->mental == MS_DAZE) base *= 0.7f;
    return fmaxf(base, 0.4f);
}

float pawn_work_speed(const Pawn *p, int skill) {
    float s = 1.0f;
    if (skill >= 0) s = 0.3f + p->skill[skill] * 0.085f;
    if (pawn_has_trait(p, TRT_WORKHORSE)) s *= 1.35f;
    if (pawn_has_trait(p, TRT_DILIGENT)) s *= 1.2f;
    if (pawn_has_trait(p, TRT_IDLER)) s *= 0.8f;
    if (pawn_has_trait(p, TRT_SLUGGARD)) s *= 0.65f;
    if (pawn_has_trait(p, TRT_ANXIOUS)) s *= 1.2f;
    s *= 0.3f + 0.7f * fminf(p->manip, p->conscious);
    int t = pawn_tile(p);
    float glow = map_glow(t);
    if (glow < 0.3f) s *= 0.8f;
    if (G->godMode) s *= 20;
    return s;
}

void pawn_learn(Pawn *p, int sk, float xp) {
    if (sk < 0 || p->kind != KND_HUMAN) return;
    static const float pf[3] = {0.35f, 1.0f, 1.5f};
    xp *= pf[p->passion[sk]];
    if (pawn_has_trait(p, TRT_PRODIGY)) xp *= 1.75f;
    p->xp[sk] += xp;
    float need = 1000 + 1500.0f * p->skill[sk];
    while (p->xp[sk] >= need && p->skill[sk] < 20) {
        p->xp[sk] -= need;
        p->skill[sk]++;
        if (pawn_is_colonist(p)) message_add(tfmt("%s's %s skill rose to %d.", pawn_name(p), SKILL_NAMES[sk], p->skill[sk]), (Color){160, 220, 160, 255});
        need = 1000 + 1500.0f * p->skill[sk];
    }
}

void pawn_add_thought(Pawn *p, int th, int other) {
    if (p->kind != KND_HUMAN || p->dead) return;
    if (pawn_has_trait(p, TRT_COLDHEARTED) && (th == TH_COLONIST_DIED || th == TH_FRIEND_DIED || th == TH_WITNESS_DEATH)) return;
    if (pawn_has_trait(p, TRT_BLOODTHIRSTY) && (th == TH_OBSERVED_CORPSE || th == TH_WITNESS_DEATH)) return;
    if (pawn_has_trait(p, TRT_SPARTAN) && (th == TH_ATE_RAW || th == TH_ATE_NOTABLE || th == TH_SLEPT_GROUND)) return;
    const ThoughtDef *D = &THOUGHTS[th];
    for (int i = 0; i < p->nth; i++) {
        Thought *t = &p->th[i];
        if (t->type == th && t->other == other) {
            t->ticks = D->duration;
            if (t->stack < D->stackMax) t->stack++;
            return;
        }
    }
    if (p->nth >= MAXTHOUGHT) {
        int worst = 0;
        for (int i = 1; i < p->nth; i++)
            if (p->th[i].ticks < p->th[worst].ticks) worst = i;
        p->th[worst] = p->th[--p->nth];
    }
    Thought *t = &p->th[p->nth++];
    t->type = (uint8_t)th;
    t->other = (int16_t)other;
    t->ticks = D->duration;
    t->stack = 1;
}

float pawn_thought_mood(const Pawn *p, int i) {
    const Thought *t = &p->th[i];
    float m = THOUGHTS[t->type].mood;
    if (t->stack > 1) m *= 1 + 0.5f * (t->stack - 1);
    if (pawn_has_trait(p, TRT_SPARTAN) && t->type == TH_ATE_LAVISH) m = 0;
    return m;
}

static float expectation(float wealth, int *level) {
    static const float lim[] = {15000, 35000, 70000, 120000, 190000};
    static const float val[] = {30, 24, 18, 12, 6, 0};
    int i = 0;
    while (i < 5 && wealth > lim[i]) i++;
    if (level) *level = i;
    return val[i];
}

int pawn_situational(Pawn *p, int *ths, float *vals, int max) {
    int n = 0;
#define ADD(th, v) do { if (n < max) { ths[n] = (th); vals[n] = (v); n++; } } while (0)
    if (p->kind != KND_HUMAN) return 0;
    int t = pawn_tile(p);
    if (p->food <= 0) ADD(TH_STARVING, THOUGHTS[TH_STARVING].mood);
    else if (p->food < 0.12f) ADD(TH_RAVENOUS, THOUGHTS[TH_RAVENOUS].mood);
    else if (p->food < 0.3f) ADD(TH_HUNGRY, THOUGHTS[TH_HUNGRY].mood);
    if (p->rest < 0.1f) ADD(TH_EXHAUSTED, THOUGHTS[TH_EXHAUSTED].mood);
    else if (p->rest < 0.28f) ADD(TH_TIRED, THOUGHTS[TH_TIRED].mood);
    if (p->joy < 0.05f) ADD(TH_JOYSTARVED, THOUGHTS[TH_JOYSTARVED].mood);
    else if (p->joy < 0.25f) ADD(TH_BORED, THOUGHTS[TH_BORED].mood);
    else if (p->joy > 0.9f) ADD(TH_RECREATION_GOOD, THOUGHTS[TH_RECREATION_GOOD].mood);
    if (!pawn_has_trait(p, TRT_SPARTAN)) {
        if (p->comfort < 0.25f) ADD(TH_UNCOMFORTABLE, THOUGHTS[TH_UNCOMFORTABLE].mood);
        if (p->beauty < 0.35f) ADD(TH_UGLY, -2 - (0.35f - p->beauty) * 30);
    }
    if (p->beauty > 0.65f) ADD(TH_PRETTY, 2 + (p->beauty - 0.65f) * 25);
    if (!pawn_has_trait(p, TRT_MOLE) && p->outdoors < 0.2f) ADD(TH_CABINFEVER, THOUGHTS[TH_CABINFEVER].mood);
    if (pawn_has_trait(p, TRT_MOLE) && map_roofed(t) && G->roof[t] == ROOF_THICK) ADD(TH_UNDERGROUND, THOUGHTS[TH_UNDERGROUND].mood);
    if (!p->downed && p->job.type != JB_SLEEP && map_glow(t) < 0.3f && !pawn_has_trait(p, TRT_NOCTURNAL)) ADD(TH_DARKNESS, THOUGHTS[TH_DARKNESS].mood);
    if (p->pain > 0.4f) ADD(TH_PAIN_BAD, THOUGHTS[TH_PAIN_BAD].mood);
    else if (p->pain > 0.15f) ADD(TH_PAIN_MED, THOUGHTS[TH_PAIN_MED].mood);
    else if (p->pain > 0.01f) ADD(TH_PAIN_MILD, THOUGHTS[TH_PAIN_MILD].mood);
    for (int i = 0; i < p->nhd; i++)
        if (is_disease(p->hd[i].type) && p->hd[i].sev > 0.1f) { ADD(TH_SICK, THOUGHTS[TH_SICK].mood); break; }
    float T = map_temp(t), mn = pawn_temp_min(p), mx = pawn_temp_max(p);
    if (T < mn) ADD(TH_COLD, -clampf((mn - T) / 2.5f + 2, 2, 20));
    if (T > mx) ADD(TH_HOT, -clampf((T - mx) / 2.5f + 2, 2, 20));
    int wet = (G->weather == WX_RAIN || G->weather == WX_THUNDER) && !map_roofed(t);
    if (wet) ADD(TH_SOAKED, THOUGHTS[TH_SOAKED].mood);
    if (G->cond[CD_DREAD] > 0) ADD(TH_DREADPULSE, THOUGHTS[TH_DREADPULSE].mood);
    if (G->cond[CD_CALM] > 0) ADD(TH_CALMPULSE, THOUGHTS[TH_CALMPULSE].mood);
    if (G->cond[CD_ASH] > 0 && !map_roofed(t)) ADD(TH_ASH, THOUGHTS[TH_ASH].mood);
    int lvl;
    float ex = expectation((float)(G->wealthItems + G->wealthBlds), &lvl);
    if (ex > 0) ADD(TH_EXPECT, ex);
    for (int i = 0; i < p->ntraits; i++)
        if (TRAITS[p->traits[i]].mood != 0) ADD(TH_TRAIT_MOOD, TRAITS[p->traits[i]].mood);
    if (p->bed >= 0 && G->blds[p->bed].used) {
        Bld *b = &G->blds[p->bed];
        int r = G->roomOf[IDX(b->x, b->y)];
        if (r >= 0 && r < nRooms && !ROOMS[r].outdoors) {
            if (ROOMS[r].role == 1) {
                float imp = ROOMS[r].imp;
                if (imp >= 40) ADD(TH_BEDROOM_GOOD, clampf(2 + (imp - 40) / 15, 2, 9));
                else if (imp < 0) ADD(TH_BEDROOM_AWFUL, THOUGHTS[TH_BEDROOM_AWFUL].mood);
                if (pawn_has_trait(p, TRT_GRASPING) && imp < 50) ADD(TH_NO_BEDROOM_GREEDY, THOUGHTS[TH_NO_BEDROOM_GREEDY].mood);
            } else if (pawn_has_trait(p, TRT_GRASPING)) ADD(TH_NO_BEDROOM_GREEDY, THOUGHTS[TH_NO_BEDROOM_GREEDY].mood);
        }
    } else if (pawn_has_trait(p, TRT_GRASPING)) ADD(TH_NO_BEDROOM_GREEDY, THOUGHTS[TH_NO_BEDROOM_GREEDY].mood);
    return n;
#undef ADD
}

void pawn_mood_target(Pawn *p) {
    float sum = 0;
    for (int i = 0; i < p->nth; i++) sum += pawn_thought_mood(p, i);
    int ths[40];
    float vals[40];
    int n = pawn_situational(p, ths, vals, 40);
    for (int i = 0; i < n; i++) sum += vals[i];
    float diff = 0;
    if (G->difficulty <= 1) diff = 10;
    else if (G->difficulty >= 4) diff = -10;
    p->moodTarget = clampf((40 + sum + diff) / 100.0f, 0, 1);
}

float pawn_break_threshold(const Pawn *p, int level) {
    float base = level == 0 ? 0.35f : level == 1 ? 0.2f : 0.05f;
    if (pawn_has_trait(p, TRT_UNBREAKABLE)) base -= 0.18f;
    if (pawn_has_trait(p, TRT_STEADY)) base -= 0.09f;
    if (pawn_has_trait(p, TRT_JITTERY)) base += 0.08f;
    if (pawn_has_trait(p, TRT_FRAGILE)) base += 0.15f;
    if (pawn_has_trait(p, TRT_ANXIOUS)) base += 0.08f;
    if (pawn_has_trait(p, TRT_PRODIGY)) base += 0.03f;
    return base;
}

void pawn_start_mental(Pawn *p, int ms) {
    p->mental = (uint8_t)ms;
    static const float dur[MS_COUNT] = {0, 0.5f, 0.35f, 0.4f, 0.3f, 0.12f, 0.35f, 0.3f, 1.5f};
    p->mentalT = (int)(dur[ms] * TICKS_DAY * rnd_range(0.7f, 1.3f));
    p->drafted = 0;
    haul_drop_carry(p);
    if (p->job.type != JB_NONE) ai_interrupt(p);
    if (p->kind == KND_HUMAN && pawn_is_colonist(p)) {
        static const char *desc[MS_COUNT] = {"", "is wandering around in a daze of sadness", "is going on a food binge", "is hiding in their room, refusing to come out",
                                             "is throwing a tantrum and smashing things", "has gone berserk and is attacking everyone nearby", "is wandering in a daze",
                                             "is compelled to start fires", ""};
        int lt = ms == MS_BERSERK || ms == MS_FIRESTART ? LT_THREAT : LT_NEUTRAL;
        letter_add(lt, tfmt("Mental break: %s", pawn_name(p)), tfmt("%s %s.\n\nTheir mood has been too low for too long. Things that help: good food, a nice bedroom, recreation, and fewer reasons to be unhappy.\n\n(%s)",
                   pawn_name(p), desc[ms], MENTAL_NAMES[ms]), pawn_tile(p), (int)(p - G->pawns), LC_NONE);
    }
}

void pawn_end_mental(Pawn *p) {
    int was = p->mental;
    p->mental = MS_NONE;
    p->mentalT = 0;
    if (p->job.type != JB_NONE) ai_interrupt(p);
    if (p->kind == KND_HUMAN && was != MS_MANHUNTER) {
        pawn_add_thought(p, TH_CATHARSIS, -1);
        if (pawn_is_colonist(p)) message_add(tfmt("%s is no longer %s.", pawn_name(p), MENTAL_NAMES[was]), (Color){200, 200, 200, 255});
    }
}

static void mental_check(Pawn *p) {
    if (p->kind != KND_HUMAN || p->mental || p->downed || p->faction != FAC_PLAYER || p->prisoner) return;
    if ((int)G->tick - p->spawnTick < TICKS_DAY / 2) return;
    float m = p->mood;
    int level = -1;
    if (m < pawn_break_threshold(p, 2)) level = 2;
    else if (m < pawn_break_threshold(p, 1)) level = 1;
    else if (m < pawn_break_threshold(p, 0)) level = 0;
    if (level < 0) return;
    static const float mtb[3] = {3.5f, 1.5f, 0.6f};
    float pr = 150.0f / (mtb[level] * TICKS_DAY);
    if (!chance(pr)) return;
    int ms;
    if (level == 0) {
        int r = rndi(3);
        ms = r == 0 ? MS_SADWANDER : r == 1 ? (pawn_has_trait(p, TRT_GLUTTON) || chance(0.5f) ? MS_BINGE : MS_HIDE) : MS_HIDE;
    } else if (level == 1) {
        int r = rndi(3);
        ms = r == 0 ? MS_TANTRUM : r == 1 ? MS_DAZE : MS_SADWANDER;
    } else {
        ms = chance(0.4f) ? MS_BERSERK : MS_TANTRUM;
    }
    if (pawn_has_trait(p, TRT_FIREBUG) && chance(0.4f)) ms = MS_FIRESTART;
    if (ms == MS_BERSERK && !pawn_capable_violence(p)) ms = MS_DAZE;
    pawn_start_mental(p, ms);
}

static void social_tick(Pawn *p) {
    if (p->kind != KND_HUMAN || p->downed || p->job.type == JB_SLEEP || p->mental) return;
    if (p->interactT > 0) return;
    p->interactT = rndr(2200, 5200);
    int t = pawn_tile(p);
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *o = &G->pawns[i];
        if (o == p || !o->used || o->dead || o->kind != KND_HUMAN || o->downed || o->job.type == JB_SLEEP) continue;
        if (pawn_hostile_to(p, o)) continue;
        if (dist2_t(t, pawn_tile(o)) > 16) continue;
        if (!combat_los(t, pawn_tile(o))) continue;
        int idx = (int)(o - G->pawns);
        float insult = pawn_has_trait(p, TRT_BLUNT) ? 0.12f : pawn_has_trait(p, TRT_GENTLE) ? 0 : 0.03f;
        if (chance(insult)) {
            pawn_add_thought(o, TH_INSULTED, (int)(p - G->pawns));
            p->bubbleKind = 2;
            pawn_log("%s insulted %s", pawn_name(p), pawn_name(o));
        } else if (chance(0.12f + (p->skill[SK_SOCIAL] + o->skill[SK_SOCIAL]) * 0.004f)) {
            pawn_add_thought(p, TH_DEEPTALK, idx);
            pawn_add_thought(o, TH_DEEPTALK, (int)(p - G->pawns));
            p->bubbleKind = 1;
        } else {
            pawn_add_thought(p, TH_CHAT, idx);
            pawn_add_thought(o, TH_CHAT, (int)(p - G->pawns));
            p->bubbleKind = 0;
        }
        p->bubbleT = 150;
        pawn_learn(p, SK_SOCIAL, 12);
        if (p->joyKind == JOY_SOCIAL || p->job.type == JB_JOY) p->joy = fminf(1, p->joy + 0.03f);
        break;
    }
}

int pawn_in_bed(const Pawn *p) {
    if (p->job.type != JB_SLEEP && p->job.type != JB_LAYDOWN) return 0;
    int b = G->bldAt[pawn_tile(p)] - 1;
    return b >= 0 && G->blds[b].state == BS_DONE && (BLDS[G->blds[b].def].flags & BF_BED);
}

int pawn_needs_tend(const Pawn *p) {
    for (int i = 0; i < p->nhd; i++) {
        const Hediff *h = &p->hd[i];
        if ((is_injury(h->type) || h->type == HD_MISSING) && h->tendQ <= 0 && h->sev > 0.5f) return 1;
        if (is_disease(h->type) && h->tendT <= 0) return 1;
        if (h->type == HD_FOODPOISON && h->tendQ <= 0 && h->sev > 0.5f) return 0;
    }
    return 0;
}

void pawn_tend(Pawn *p, Pawn *doc, int medItem) {
    float pot = 0.3f;
    if (medItem >= 0 && G->items[medItem].used) {
        int d = G->items[medItem].def;
        pot = d == IT_HERBALMED ? 0.6f : d == IT_MEDICINE ? 1.0f : d == IT_NANOMED ? 1.6f : 0.3f;
        Item *m = &G->items[medItem];
        m->count--;
        if (m->count <= 0) item_destroy(medItem);
    }
    float sk = doc ? 0.2f + doc->skill[SK_MEDICAL] * 0.065f : 0.4f;
    if (doc == p) sk *= 0.7f;
    float bedF = 1;
    int b = G->bldAt[pawn_tile(p)] - 1;
    if (b >= 0 && G->blds[b].def == BD_HBED) bedF = 1.15f;
    float q = clampf(sk * pot * bedF + rnd_range(-0.1f, 0.12f), 0.05f, 1.0f);
    int n = 0;
    for (int i = 0; i < p->nhd; i++) {
        Hediff *h = &p->hd[i];
        if ((is_injury(h->type) || h->type == HD_MISSING) && h->tendQ <= 0) { h->tendQ = q; n++; }
        if (is_disease(h->type) && h->tendT <= 0) { h->tendQ = q; h->tendT = TICKS_DAY / 2; n++; }
    }
    if (doc) pawn_learn(doc, SK_MEDICAL, 120.0f + n * 40);
    pawn_update_capacities(p);
    mote_add(4, p->fx, p->fy - 0.6f, tfmt("tended %d%%", (int)(q * 100)), (Color){160, 230, 160, 255});
}

void pawn_kill(Pawn *p, int killer, const char *cause) {
    if (p->dead) return;
    int idx = (int)(p - G->pawns);
    int t = pawn_tile(p);
    p->dead = 1;
    p->downed = 0;
    p->drafted = 0;
    ai_release_all(p);
    p->job.type = JB_NONE;
    haul_drop_carry(p);
    pawn_drop_equipment(p, p->kind == KND_HUMAN);
    int c = item_spawn(IT_CORPSE, 1, -1, 0, 0);
    if (c >= 0) {
        G->items[c].corpse = (int16_t)idx;
        int nt = G->itemAt[t] ? map_nearest_free(t, 0, 8) : t;
        if (nt >= 0) item_place(c, nt);
        if (p->faction == FAC_PLAYER && p->kind != KND_ANIMAL) G->items[c].forbidden = 0;
    }
    for (int i = 0; i < MAXBLD; i++) {
        Bld *b = &G->blds[i];
        if (!b->used) continue;
        if (b->owner[0] == idx) b->owner[0] = -1;
        if (b->owner[1] == idx) b->owner[1] = -1;
    }
    if (killer >= 0 && killer < MAXPAWN && G->pawns[killer].used) {
        Pawn *k = &G->pawns[killer];
        if (pawn_has_trait(k, TRT_BLOODTHIRSTY) && p->kind == KND_HUMAN) pawn_add_thought(k, TH_KILLED, idx);
        if (k->target == idx) k->target = -1;
    }
    if (p->kind == KND_HUMAN) {
        if (pawn_is_colonist(p) || (p->faction == FAC_PLAYER && !p->prisoner)) {
            G->deaths++;
            letter_add(LT_DEATH, tfmt("Death: %s", pawn_name(p)), tfmt("%s has died (%s).\n\nThe colony mourns.", pawn_full_name(p), cause), t, idx, LC_NONE);
            for (int i = 0; i < MAXPAWN; i++) {
                Pawn *o = &G->pawns[i];
                if (!pawn_is_colonist(o) || o == p) continue;
                pawn_add_thought(o, o->lover == idx ? TH_FRIEND_DIED : TH_COLONIST_DIED, idx);
            }
            pawn_log("%s died (%s)", pawn_name(p), cause);
        } else pawn_log("%s was killed", pawn_name(p));
        for (int i = 0; i < MAXPAWN; i++) {
            Pawn *o = &G->pawns[i];
            if (!pawn_is_colonist(o) || o == p) continue;
            if (dist2_t(pawn_tile(o), t) < 100 && combat_los(pawn_tile(o), t)) pawn_add_thought(o, TH_WITNESS_DEATH, idx);
        }
    } else if (p->kind == KND_ANIMAL && p->tame) {
        message_add(tfmt("%s (%s) has died.", pawn_name(p), SPECIES[p->species].name), (Color){230, 160, 120, 255});
    }
    if (p->kind == KND_ANIMAL && p->species == SPC_BLASTBACK) combat_explode(t, 3.5f, 20, DM_BURN, -1);
    if (p->lord >= 0 && p->lord < MAXLORD) G->lords[p->lord].lost++;
    p->lord = -1;
    sfx_at(SFX_DEATH, p->fx, p->fy, p->kind == KND_HUMAN ? 0.7f : 0.4f);
}

void pawn_recruit(Pawn *p) {
    p->faction = FAC_PLAYER;
    p->prisoner = 0;
    p->guest = 0;
    p->lord = -1;
    p->resistance = 0;
    p->medPolicy = MED_BEST;
    for (int w = 0; w < WK_COUNT; w++) p->pri[w] = 3;
    for (int h = 0; h < 24; h++) p->sched[h] = (h < 6 || h >= 22) ? SCH_SLEEP : SCH_ANY;
    if (p->bed >= 0 && G->blds[p->bed].used) {
        Bld *b = &G->blds[p->bed];
        if (b->forPrisoners) {
            for (int k = 0; k < 2; k++)
                if (b->owner[k] == (int)(p - G->pawns)) b->owner[k] = -1;
            p->bed = -1;
        }
    }
    G->joins++;
    for (int i = 0; i < MAXPAWN; i++)
        if (pawn_is_colonist(&G->pawns[i]) && &G->pawns[i] != p) pawn_add_thought(&G->pawns[i], TH_PRISONER_RECRUITED, -1);
}

int pawn_sched_now(const Pawn *p) { return p->sched[hour_of(G->tick)]; }

int pawn_comfort_seat(const Pawn *p) {
    int b = G->bldAt[pawn_tile(p)] - 1;
    if (b < 0) return 0;
    return G->blds[b].state == BS_DONE && BLDS[G->blds[b].def].comfort > 0;
}

float pawn_market_value(const Pawn *p) {
    float v = 800;
    for (int s = 0; s < SK_COUNT; s++) v += p->skill[s] * 18;
    return v;
}

void pawn_needs_tick(Pawn *p, int dt) {
    if (p->kind == KND_MECH) return;
    float day = (float)dt / TICKS_DAY;
    int sleeping = p->job.type == JB_SLEEP || p->job.type == JB_LAYDOWN || p->downed;
    float hunger = p->kind == KND_HUMAN ? 1.6f : 1.6f * SPECIES[p->species].hunger / fmaxf(0.2f, SPECIES[p->species].size);
    if (p->kind == KND_HUMAN && pawn_has_trait(p, TRT_GLUTTON)) hunger *= 1.25f;
    if (sleeping) hunger *= 0.6f;
    if (p->kind == KND_ANIMAL && !p->tame) hunger *= 0.55f;
    p->food = fmaxf(0, p->food - hunger * day);
    if (sleeping && p->job.type == JB_SLEEP) {
        float eff = 0.8f;
        int b = G->bldAt[pawn_tile(p)] - 1;
        if (b >= 0 && G->blds[b].state == BS_DONE && (BLDS[G->blds[b].def].flags & BF_BED)) eff = 1.0f;
        if (pawn_has_trait(p, TRT_LIGHTSLEEPER)) eff *= 1.4f;
        p->rest = fminf(1, p->rest + 3.6f * eff * day);
    } else if (!p->downed) {
        p->rest = fmaxf(0, p->rest - 1.45f * day * (pawn_has_trait(p, TRT_LIGHTSLEEPER) ? 0.8f : 1.0f));
    } else p->rest = fminf(1, p->rest + 1.2f * day);
    if (p->kind != KND_HUMAN) return;
    if (p->job.type == JB_JOY && p->job.stage >= 1) {
        static const float jr[JOY_COUNT] = {0.9f, 1.0f, 0.9f, 1.2f, 1.35f, 1.4f, 1.3f, 1.0f};
        p->joy = fminf(1, p->joy + 3.6f * jr[clampi(p->joyKind, 0, JOY_COUNT - 1)] * day);
    } else if (!sleeping) p->joy = fmaxf(0, p->joy - 0.85f * day);
    float ct = 0.35f;
    int b = G->bldAt[pawn_tile(p)] - 1;
    if (b >= 0 && G->blds[b].state == BS_DONE) ct = fmaxf(ct, BLDS[G->blds[b].def].comfort);
    if (p->job.type == JB_SLEEP && b < 0) ct = 0.15f;
    p->comfort += (ct - p->comfort) * clampf(day * 10, 0, 1);
    int out = map_outdoors(pawn_tile(p));
    if (pawn_has_trait(p, TRT_MOLE)) p->outdoors = 1;
    else if (out) p->outdoors = fminf(1, p->outdoors + 4.0f * day);
    else if (!sleeping) p->outdoors = fmaxf(0, p->outdoors - (G->roof[pawn_tile(p)] == ROOF_THICK ? 1.6f : 0.9f) * day);
}

void pawn_health_tick(Pawn *p, int dt) {
    float day = (float)dt / TICKS_DAY;
    int changed = 0;
    if (p->kind != KND_MECH && p->bleed > 0.0001f) {
        int bi = pawn_find_hediff(p, HD_BLOODLOSS);
        if (bi < 0) { pawn_add_hediff(p, HD_BLOODLOSS, -1, 0); bi = p->nhd - 1; }
        p->hd[bi].sev += p->bleed * day;
        changed = 1;
        if ((int)G->tick % 300 < dt) map_add_filth(pawn_tile(p), 2, 10);
    }
    float T = map_temp(pawn_tile(p));
    float mn = pawn_temp_min(p) - 10, mx = pawn_temp_max(p) + 10;
    for (int i = 0; i < p->nhd; i++) {
        Hediff *h = &p->hd[i];
        const HediffDef *D = &HEDIFFS[h->type];
        if (is_injury(h->type)) {
            float heal = h->tendQ > 0 ? D->heal * (0.5f + h->tendQ) : (D->bleed > 0 ? 0 : D->heal * 0.35f);
            if (p->kind == KND_MECH) heal = 0;
            if (pawn_in_bed(p)) heal *= 1.3f;
            h->sev -= heal * day;
            if (h->tendQ <= 0 && D->bleed > 0 && p->kind != KND_MECH) {
                h->infT -= dt;
                if (h->infT <= 0) {
                    h->infT = 999999999;
                    if (chance(0.35f) && pawn_find_hediff(p, HD_INFECTION) < 0) {
                        pawn_add_hediff(p, HD_INFECTION, h->part, 0.05f);
                        if (pawn_is_colonist(p)) message_add(tfmt("%s's %s wound has become infected.", pawn_name(p), BODY[h->part < BP_COUNT ? h->part : 0].label), (Color){255, 180, 120, 255});
                    }
                }
            } else if (h->tendQ > 0 && h->infT < 999999999) {
                h->infT = 999999999;
                if (chance(0.25f * (1 - h->tendQ)) && pawn_find_hediff(p, HD_INFECTION) < 0) pawn_add_hediff(p, HD_INFECTION, h->part, 0.05f);
            }
            if (h->sev <= 0) {
                if (D->bleed > 0 && h->tendQ < 0.4f && chance(0.08f)) { h->type = HD_SCAR; h->sev = 1; h->perm = 1; }
                else { remove_hediff(p, i); i--; }
                changed = 1;
            }
            continue;
        }
        switch (h->type) {
        case HD_MISSING:
            break;
        case HD_INFECTION:
        case HD_FLU:
        case HD_PLAGUE: {
            float rate = h->type == HD_INFECTION ? 0.84f : h->type == HD_FLU ? 0.25f : 0.66f;
            float imm = h->type == HD_INFECTION ? 0.62f : h->type == HD_FLU ? 0.24f : 0.52f;
            if (h->tendT > 0) { h->tendT -= dt; rate -= h->tendQ * (h->type == HD_INFECTION ? 0.53f : 0.32f); }
            if (pawn_in_bed(p)) imm *= 1.1f;
            if (pawn_has_trait(p, TRT_HARDY)) imm *= 1.35f;
            if (pawn_has_trait(p, TRT_SICKLY)) imm *= 0.75f;
            if (p->food <= 0) imm *= 0.7f;
            h->sev += rate * day;
            h->immune += imm * day;
            if (h->immune >= 1) {
                if (pawn_is_colonist(p)) message_add(tfmt("%s has recovered from %s.", pawn_name(p), HEDIFFS[h->type].name), (Color){160, 230, 160, 255});
                remove_hediff(p, i);
                i--;
            } else if (h->sev >= 1) {
                pawn_kill(p, -1, HEDIFFS[h->type].name);
                return;
            }
            changed = 1;
            break;
        }
        case HD_MALNUTRITION:
            h->sev += (p->food <= 0 ? 0.5f : -0.4f) * day;
            if (h->sev <= 0) { remove_hediff(p, i); i--; }
            else if (h->sev >= 1) { pawn_kill(p, -1, "starvation"); return; }
            changed = 1;
            break;
        case HD_HYPOTHERMIA:
            h->sev += (T < mn ? (mn - T) / 10.0f * 4.0f : -2.5f) * day;
            if (h->sev <= 0) { remove_hediff(p, i); i--; }
            else if (h->sev >= 1) { pawn_kill(p, -1, "hypothermia"); return; }
            changed = 1;
            break;
        case HD_HEATSTROKE:
            h->sev += (T > mx ? (T - mx) / 10.0f * 4.0f : -2.5f) * day;
            if (h->sev <= 0) { remove_hediff(p, i); i--; }
            else if (h->sev >= 1) { pawn_kill(p, -1, "heatstroke"); return; }
            changed = 1;
            break;
        case HD_BLOODLOSS:
            if (p->bleed <= 0.0001f) h->sev -= 0.33f * day;
            if (h->sev <= 0) { remove_hediff(p, i); i--; }
            else if (h->sev >= 1) { pawn_kill(p, -1, "blood loss"); return; }
            changed = 1;
            break;
        case HD_FOODPOISON:
            h->sev -= 1.0f * day;
            if (chance(dt / 3000.0f)) map_add_filth(pawn_tile(p), 3, 40);
            if (h->sev <= 0) { remove_hediff(p, i); i--; }
            changed = 1;
            break;
        case HD_ASHSICK:
            h->sev += ((G->cond[CD_ASH] > 0 && !map_roofed(pawn_tile(p))) ? 0.35f : -0.12f) * day;
            if (h->sev <= 0) { remove_hediff(p, i); i--; }
            else if (h->sev >= 1) { pawn_kill(p, -1, "ash sickness"); return; }
            changed = 1;
            break;
        }
    }
    if (p->kind != KND_MECH) {
        if (p->food <= 0 && pawn_find_hediff(p, HD_MALNUTRITION) < 0) pawn_add_hediff(p, HD_MALNUTRITION, -1, 0.01f);
        if (T < mn && pawn_find_hediff(p, HD_HYPOTHERMIA) < 0) pawn_add_hediff(p, HD_HYPOTHERMIA, -1, 0.01f);
        if (T > mx && pawn_find_hediff(p, HD_HEATSTROKE) < 0) pawn_add_hediff(p, HD_HEATSTROKE, -1, 0.01f);
        if (G->cond[CD_ASH] > 0 && !map_roofed(pawn_tile(p)) && pawn_find_hediff(p, HD_ASHSICK) < 0) pawn_add_hediff(p, HD_ASHSICK, -1, 0.01f);
    }
    if (p->burnT > 0) {
        p->burnT -= dt;
        pawn_damage(p, 3.5f, DM_BURN, -1, 0, -1);
        if (p->dead) return;
        int t = pawn_tile(p);
        if (G->terrain[t] == TR_SHALLOW || ((G->weather == WX_RAIN || G->weather == WX_THUNDER) && !map_roofed(t))) p->burnT = 0;
        changed = 1;
    }
    if (changed) pawn_update_capacities(p);
}

void pawn_tick(Pawn *p) {
    if (!p->used || p->dead) return;
    int idx = (int)(p - G->pawns);
    if (p->hitFlash > 0) p->hitFlash -= 0.05f;
    if (p->bubbleT > 0) p->bubbleT--;
    if (p->interactT > 0) p->interactT--;
    if (p->cooldown > 0) p->cooldown--;
    if ((G->tick + idx) % 60 == 0) {
        pawn_needs_tick(p, 60);
        pawn_health_tick(p, 60);
        if (p->dead || !p->used) return;
        for (int i = 0; i < p->nth; i++) {
            p->th[i].ticks -= 60;
            if (p->th[i].ticks <= 0) { p->th[i] = p->th[--p->nth]; i--; }
        }
        if (p->mental) {
            p->mentalT -= 60;
            if (p->mentalT <= 0) pawn_end_mental(p);
        }
    }
    if (p->kind == KND_HUMAN && (G->tick + idx) % 250 == 0) {
        pawn_mood_target(p);
        int t = pawn_tile(p);
        float b = map_beauty_at(t);
        p->beauty += (clampf(0.5f + b / 12.0f, 0, 1) - p->beauty) * 0.3f;
        if (p->faction == FAC_PLAYER && !p->prisoner && !p->downed && p->job.type != JB_SLEEP) {
            for (int dy = -5; dy <= 5; dy++)
                for (int dx = -5; dx <= 5; dx++) {
                    int x = p->x + dx, y = p->y + dy;
                    if (!INB(x, y)) continue;
                    int it = G->itemAt[IDX(x, y)] - 1;
                    if (it < 0 || G->items[it].def != IT_CORPSE) continue;
                    if (G->items[it].corpse >= 0 && G->pawns[G->items[it].corpse].kind == KND_ANIMAL) continue;
                    if (!combat_los(t, IDX(x, y))) continue;
                    pawn_add_thought(p, G->items[it].rot > 2.5f * TICKS_DAY ? TH_OBSERVED_ROTTEN : TH_OBSERVED_CORPSE, it);
                }
        }
    }
    if (p->kind == KND_HUMAN) {
        float k = 1.0f / 4000.0f;
        p->mood += (p->moodTarget - p->mood) * k * 1.0f;
        if ((G->tick + idx) % 150 == 0) mental_check(p);
        if ((G->tick + idx) % 30 == 0) social_tick(p);
    }
    if (p->kind == KND_ANIMAL && p->tame && SPECIES[p->species].product && (G->tick + idx) % 250 == 0) {
        const SpeciesDef *S = &SPECIES[p->species];
        if (p->prodT < 1) p->prodT = fminf(1, p->prodT + 250.0f / (S->productDays * TICKS_DAY));
        if (S->product == IT_EGGS && p->prodT >= 1 && p->gender == 1) {
            p->prodT = 0;
            item_spawn_near(IT_EGGS, 1, pawn_tile(p), 0, 0);
        }
    }
    if (p->downed) {
        p->job.type = p->job.type == JB_LAYDOWN || pawn_in_bed(p) ? p->job.type : JB_NONE;
        if (p->carry >= 0) haul_drop_carry(p);
        if (p->job.type == JB_SLEEP || p->job.type == JB_LAYDOWN) {
            int b = G->bldAt[pawn_tile(p)] - 1;
            if (b < 0 || !(BLDS[G->blds[b].def].flags & BF_BED)) p->job.type = JB_NONE;
        }
        if (p->moveT > 0) {
            p->moveT = 0;
            p->nx = p->x;
            p->ny = p->y;
        }
        p->fx += (p->x + 0.5f - p->fx) * 0.2f;
        p->fy += (p->y + 0.5f - p->fy) * 0.2f;
        return;
    }
    if (p->job.type == JB_NONE) ai_think(p);
    if (p->job.type != JB_NONE) ai_job_tick(p);
    combat_tick(p);
}

const char *pawn_activity(Pawn *p) {
    if (p->dead) return "Dead.";
    if (p->downed) return pawn_in_bed(p) ? "Lying in bed, recovering." : "Downed.";
    if (p->mental) return tfmt("%s.", MENTAL_NAMES[p->mental]);
    if (p->drafted && p->job.type == JB_NONE) return "Drafted, standing by.";
    return p->status[0] ? p->status : "Standing.";
}
