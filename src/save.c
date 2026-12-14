#include "game.h"
#include <sys/stat.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#define MKDIR(p) mkdir(p, 0755)
#endif

typedef struct {
    uint32_t magic, version, rawSize, packedSize;
    char colony[32];
    int64_t tick;
    int colonists, biome, storyteller, difficulty;
    int64_t when;
} SaveHeader;

static char dirBuf[512];

const char *save_dir(void) {
    if (dirBuf[0]) return dirBuf;
#ifdef _WIN32
    const char *base = getenv("APPDATA");
    if (!base) base = ".";
    snprintf(dirBuf, sizeof dirBuf, "%s\\Farstead", base);
#else
    const char *base = getenv("HOME");
    if (!base) base = ".";
    char tmp[512];
    snprintf(tmp, sizeof tmp, "%s/.local", base);
    MKDIR(tmp);
    snprintf(tmp, sizeof tmp, "%s/.local/share", base);
    MKDIR(tmp);
    snprintf(dirBuf, sizeof dirBuf, "%s/.local/share/farstead", base);
#endif
    MKDIR(dirBuf);
    return dirBuf;
}

static const char *slot_path(int slot) {
#ifdef _WIN32
    return tfmt("%s\\%s.sav", save_dir(), slot == 0 ? "autosave" : tfmt("save%d", slot));
#else
    return tfmt("%s/%s.sav", save_dir(), slot == 0 ? "autosave" : tfmt("save%d", slot));
#endif
}

int save_game(int slot) {
    if (!G || G->W <= 0) return 0;
    G->magic = SAVE_MAGIC;
    G->version = 1;
    G->size = sizeof(Game);
    G->camX = CAM.target.x;
    G->camY = CAM.target.y;
    G->camZoom = CAM.zoom / fmaxf(UIS, 0.1f);
    int packed = 0;
    unsigned char *data = CompressData((const unsigned char *)G, (int)sizeof(Game), &packed);
    if (!data) return 0;
    SaveHeader h;
    memset(&h, 0, sizeof h);
    h.magic = SAVE_MAGIC;
    h.version = 1;
    h.rawSize = (uint32_t)sizeof(Game);
    h.packedSize = (uint32_t)packed;
    str_copy(h.colony, G->colonyName, 32);
    h.tick = G->tick;
    for (int i = 0; i < MAXPAWN; i++)
        if (pawn_is_colonist(&G->pawns[i])) h.colonists++;
    h.biome = G->biome;
    h.storyteller = G->storyteller;
    h.difficulty = G->difficulty;
    h.when = (int64_t)time(NULL);
    const char *path = slot_path(slot);
    char tmp[600];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "wb");
    if (!f) { MemFree(data); return 0; }
    int ok = fwrite(&h, sizeof h, 1, f) == 1 && fwrite(data, 1, (size_t)packed, f) == (size_t)packed;
    fclose(f);
    MemFree(data);
    if (!ok) { remove(tmp); return 0; }
    remove(path);
    if (rename(tmp, path) != 0) return 0;
    SV.lastSlot = slot;
    return 1;
}

int save_info(int slot, char *out, int n) {
    FILE *f = fopen(slot_path(slot), "rb");
    if (!f) { if (out && n) out[0] = 0; return 0; }
    SaveHeader h;
    int ok = fread(&h, sizeof h, 1, f) == 1;
    fclose(f);
    if (!ok || h.magic != SAVE_MAGIC) { if (out && n) snprintf(out, n, "(unreadable)"); return 0; }
    if (h.rawSize != sizeof(Game)) {
        if (out && n) snprintf(out, n, "%s  -  from another version", h.colony);
        return 0;
    }
    if (out && n) snprintf(out, n, "%s  -  %s  -  %d colonist%s", h.colony, date_string(h.tick), h.colonists, h.colonists == 1 ? "" : "s");
    return 1;
}

int load_game(int slot) {
    FILE *f = fopen(slot_path(slot), "rb");
    if (!f) return 0;
    SaveHeader h;
    if (fread(&h, sizeof h, 1, f) != 1 || h.magic != SAVE_MAGIC || h.rawSize != sizeof(Game) || h.packedSize == 0) {
        fclose(f);
        return 0;
    }
    unsigned char *buf = malloc(h.packedSize);
    if (!buf) { fclose(f); return 0; }
    int ok = fread(buf, 1, h.packedSize, f) == h.packedSize;
    fclose(f);
    if (!ok) { free(buf); return 0; }
    int rawN = 0;
    unsigned char *raw = DecompressData(buf, (int)h.packedSize, &rawN);
    free(buf);
    if (!raw || rawN != (int)sizeof(Game)) { if (raw) MemFree(raw); return 0; }
    memcpy(G, raw, sizeof(Game));
    MemFree(raw);
    map_after_load();
    int N = G->W * G->H;
    for (int t = 0; t < N; t++) G->resv[t] = 0;
    for (int i = 0; i < MAXITEM; i++) G->items[i].resv = 0;
    for (int i = 0; i < MAXBLD; i++) G->blds[i].resv = 0;
    ai_reset_reservations();
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!p->used) continue;
        p->carried = 0;
        p->job.type = JB_NONE;
        p->job.stage = 0;
        p->plen = p->ppos = 0;
        p->moveT = 0;
        p->nx = p->x;
        p->ny = p->y;
        p->fx = p->x + 0.5f;
        p->fy = p->y + 0.5f;
        p->jobFailT = 0;
    }
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (p->used && !p->dead && p->carry >= 0 && p->kind == KND_HUMAN) haul_drop_carry(p);
    }
    things_store_dirty();
    work_invalidate();
    for (int i = 0; i < MAXPROJ; i++) PROJ[i].life = 0;
    for (int i = 0; i < MAXMOTE; i++) MOTES[i].life = 0;
    map_tick();
    SV.lastSlot = slot;
    game_start_map();
    return 1;
}

static const char *settings_path(void) {
#ifdef _WIN32
    return tfmt("%s\\settings.cfg", save_dir());
#else
    return tfmt("%s/settings.cfg", save_dir());
#endif
}

void settings_load(void) {
    FILE *f = fopen(settings_path(), "r");
    if (!f) return;
    char line[160];
    while (fgets(line, sizeof line, f)) {
        char k[64];
        float v;
        if (sscanf(line, "%63[^=]=%f", k, &v) != 2) continue;
        if (!strcmp(k, "master")) SV.volMaster = clampf(v, 0, 1);
        else if (!strcmp(k, "music")) SV.volMusic = clampf(v, 0, 1);
        else if (!strcmp(k, "sfx")) SV.volSfx = clampf(v, 0, 1);
        else if (!strcmp(k, "uiscale")) SV.uiScale = clampf(v, 0.75f, 1.6f);
        else if (!strcmp(k, "edgepan")) SV.edgePan = (int)v;
        else if (!strcmp(k, "autosave")) SV.autosaveDays = clampi((int)v, 0, 15);
        else if (!strcmp(k, "fullscreen")) SV.fullscreen = (int)v;
        else if (!strcmp(k, "fps")) SV.showFps = (int)v;
        else if (!strcmp(k, "lastslot")) SV.lastSlot = clampi((int)v, 0, 8);
    }
    fclose(f);
}

void settings_save(void) {
    FILE *f = fopen(settings_path(), "w");
    if (!f) return;
    fprintf(f, "master=%.2f\nmusic=%.2f\nsfx=%.2f\nuiscale=%.2f\nedgepan=%d\nautosave=%d\nfullscreen=%d\nfps=%d\nlastslot=%d\n", SV.volMaster, SV.volMusic, SV.volSfx,
            SV.uiScale, SV.edgePan, SV.autosaveDays, SV.fullscreen, SV.showFps, SV.lastSlot);
    fclose(f);
}
