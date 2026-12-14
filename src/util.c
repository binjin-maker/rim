#include "game.h"
#include <stdarg.h>

static uint64_t rs = 0x9E3779B97F4A7C15ull;

void rnd_seed(uint32_t s) { rs = (uint64_t)s * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull; if (!rs) rs = 1; }
uint32_t rnd_u32(void) {
    rs ^= rs << 13;
    rs ^= rs >> 7;
    rs ^= rs << 17;
    return (uint32_t)(rs >> 16);
}
float rndf(void) { return (rnd_u32() & 0xFFFFFF) / 16777216.0f; }
int rndi(int n) { return n <= 0 ? 0 : (int)(rnd_u32() % (uint32_t)n); }
int rndr(int a, int b) { return b <= a ? a : a + rndi(b - a + 1); }
float rnd_range(float a, float b) { return a + (b - a) * rndf(); }
int chance(float p) { return rndf() < p; }

static float hash2(int x, int y, int seed) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xFFFFFF) / 16777216.0f;
}
float noise2(float x, float y, int seed) {
    int xi = (int)floorf(x), yi = (int)floorf(y);
    float fx = x - xi, fy = y - yi;
    float u = fx * fx * (3 - 2 * fx), v = fy * fy * (3 - 2 * fy);
    float a = hash2(xi, yi, seed), b = hash2(xi + 1, yi, seed), c = hash2(xi, yi + 1, seed), d = hash2(xi + 1, yi + 1, seed);
    return lerpf(lerpf(a, b, u), lerpf(c, d, u), v);
}
float fbm2(float x, float y, int oct, int seed) {
    float s = 0, a = 0.5f, f = 1, n = 0;
    for (int i = 0; i < oct; i++) {
        s += noise2(x * f, y * f, seed + i * 131) * a;
        n += a;
        a *= 0.5f;
        f *= 2.03f;
    }
    return s / n;
}
float dist_t(int a, int b) {
    float dx = (float)(TX(a) - TX(b)), dy = (float)(TY(a) - TY(b));
    return sqrtf(dx * dx + dy * dy);
}
int dist2_t(int a, int b) {
    int dx = TX(a) - TX(b), dy = TY(a) - TY(b);
    return dx * dx + dy * dy;
}

const char *tfmt(const char *fmt, ...) {
    static char buf[24][640];
    static int k;
    char *b = buf[k = (k + 1) % 24];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, 640, fmt, ap);
    va_end(ap);
    return b;
}
void str_copy(char *dst, const char *src, int n) {
    if (n <= 0) return;
    int i = 0;
    for (; i < n - 1 && src[i]; i++) dst[i] = src[i];
    dst[i] = 0;
}

const char *item_def_name(int def, int stuff) {
    if (def <= 0 || def >= IT_COUNT) return "?";
    if ((ITEMS[def].flags & IF_STUFFED) && stuff > 0) return tfmt("%s %s", STUFF[stuff].name, ITEMS[def].name);
    return ITEMS[def].name;
}

const char *item_label(const Item *it) {
    if (!it || !it->used) return "";
    if (it->def == IT_CORPSE) {
        if (it->corpse >= 0 && it->corpse < MAXPAWN) {
            const Pawn *p = &G->pawns[it->corpse];
            const char *rot = it->rot > 2.5f * TICKS_DAY ? (it->rot > 10.0f * TICKS_DAY ? " (desiccated)" : " (rotting)") : it->quality ? " (partly eaten)" : "";
            if (p->kind == KND_HUMAN) return tfmt("corpse of %s%s", pawn_name(p), rot);
            if (p->kind == KND_ANIMAL) return tfmt("%s corpse%s", SPECIES[p->species].name, rot);
            return tfmt("%s wreck", MECHS[p->species].name);
        }
        return "corpse";
    }
    const char *nm = item_def_name(it->def, it->stuff);
    char q[32] = "";
    if (ITEMS[it->def].flags & IF_QUALITY) snprintf(q, sizeof q, " (%s)", QUALITY_NAMES[it->quality]);
    if (it->count > 1) return tfmt("%s x%d%s", nm, it->count, q);
    return tfmt("%s%s", nm, q);
}

float item_value(const Item *it) {
    if (!it || !it->used) return 0;
    float v = ITEMS[it->def].value;
    if (it->def == IT_CORPSE) return 0;
    if ((ITEMS[it->def].flags & IF_STUFFED) && it->stuff) {
        int cost = 0;
        for (int r = 0; r < RC_COUNT; r++)
            if (RECIPES[r].outItem == it->def) { cost = RECIPES[r].ingCount[0]; break; }
        v += STUFF[it->stuff].value * cost * 0.6f;
    }
    if (ITEMS[it->def].flags & IF_QUALITY) {
        static const float qm[QL_COUNT] = {0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 2.5f, 5.0f};
        v *= qm[it->quality];
    }
    if (ITEMS[it->def].stack <= 1 && it->hp > 0) {
        float mhp = ITEMS[it->def].cat == IC_APPAREL ? 100 : 100;
        v *= clampf(it->hp / mhp, 0.2f, 1.0f);
    }
    return v * it->count;
}

int item_cat(const Item *it) {
    if (it->def == IT_CORPSE && it->corpse >= 0) return G->pawns[it->corpse].kind == KND_HUMAN ? IC_CORPSE_HUMAN : IC_CORPSE_ANIMAL;
    return ITEMS[it->def].cat;
}

const char *pawn_name(const Pawn *p) {
    if (p->kind == KND_HUMAN) return p->nick[0] ? p->nick : p->first;
    if (p->kind == KND_ANIMAL) return p->tame && p->first[0] ? p->first : SPECIES[p->species].name;
    return MECHS[p->species].name;
}
const char *pawn_full_name(const Pawn *p) {
    if (p->kind != KND_HUMAN) return pawn_name(p);
    if (p->nick[0]) return tfmt("%s '%s' %s", p->first, p->nick, p->last);
    return tfmt("%s %s", p->first, p->last);
}
const char *pawn_kind_label(const Pawn *p) {
    if (p->kind == KND_ANIMAL) return p->tame ? tfmt("%s, tame", SPECIES[p->species].name) : SPECIES[p->species].name;
    if (p->kind == KND_MECH) return "hive machine";
    if (p->prisoner) return "prisoner";
    if (p->faction == FAC_PLAYER) return "colonist";
    if (p->guest) return tfmt("visitor from %s", G->fac[p->faction].name);
    switch (p->faction) {
    case FAC_PIRATE: return "raider";
    case FAC_TRIBE: return "tribal";
    case FAC_OUTLANDER: return "settler";
    default: return "wanderer";
    }
}

const char *bld_label(const Bld *b) {
    const BldDef *d = &BLDS[b->def];
    const char *base = d->name;
    if (b->def == BD_SCULPT_S || b->def == BD_SCULPT_L) base = tfmt("%s %s (%s)", STUFF[b->stuff].name, d->name, QUALITY_NAMES[b->quality]);
    else if ((d->flags & BF_STUFF) && b->stuff) base = tfmt("%s %s", STUFF[b->stuff].name, d->name);
    if (b->state == BS_BLUEPRINT) return tfmt("%s (blueprint)", base);
    if (b->state == BS_FRAME) return tfmt("%s (frame)", base);
    return base;
}

int day_of_year(int64_t tick) { return (int)((tick / TICKS_DAY) % DAYS_YEAR); }
int season_of(int64_t tick) { return day_of_year(tick) / DAYS_SEASON; }
int hour_of(int64_t tick) { return (int)((tick % TICKS_DAY) / TICKS_HOUR); }
int year_of(int64_t tick) { return 3201 + (int)(tick / ((int64_t)TICKS_DAY * DAYS_YEAR)); }

const char *date_string(int64_t tick) {
    int d = day_of_year(tick) % DAYS_SEASON + 1;
    const char *suf = (d % 10 == 1 && d != 11) ? "st" : (d % 10 == 2 && d != 12) ? "nd" : (d % 10 == 3 && d != 13) ? "rd" : "th";
    return tfmt("%d%s of %s, %d", d, suf, SEASON_NAMES[season_of(tick)], year_of(tick));
}

float season_temp(int64_t tick) {
    const BiomeDef *b = &BIOMES[G->biome];
    float doy = (float)((tick % ((int64_t)TICKS_DAY * DAYS_YEAR)) / (double)TICKS_DAY);
    float t = b->tempAvg + b->tempAmp * sinf(2 * PI * (doy - 3.75f) / DAYS_YEAR);
    float hr = (float)(tick % TICKS_DAY) / TICKS_HOUR;
    t += -4.5f * cosf(2 * PI * (hr - 3.0f) / 24.0f);
    return t;
}

float sun_level(int64_t tick) {
    float hr = (float)(tick % TICKS_DAY) / TICKS_HOUR;
    float s;
    if (hr < 4.5f || hr > 19.5f) s = 0;
    else if (hr < 6.5f) s = (hr - 4.5f) / 2.0f;
    else if (hr > 17.5f) s = (19.5f - hr) / 2.0f;
    else s = 1;
    s = s * s * (3 - 2 * s);
    if (G->cond[CD_ECLIPSE] > 0) s *= 0.05f;
    return s;
}
