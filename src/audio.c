#include "game.h"

#if defined(_WIN32)
#define AU_RSEC ".section .rdata,\"dr\"\n"
#else
#define AU_RSEC ".section .rodata\n"
#endif
#define INCBIN(sym, file) \
    __asm__(AU_RSEC ".balign 16\n.globl " #sym "\n" #sym ":\n.incbin \"" file "\"\n.globl " #sym "_end\n" #sym "_end:\n.byte 0\n.text\n"); \
    extern const unsigned char sym[], sym##_end[];

INCBIN(s_click, "res/sfx/click.ogg")
INCBIN(s_hover, "res/sfx/hover.ogg")
INCBIN(s_drag, "res/sfx/drag.ogg")
INCBIN(s_place, "res/sfx/place.ogg")
INCBIN(s_cancel, "res/sfx/cancel.ogg")
INCBIN(s_error, "res/sfx/error.ogg")
INCBIN(s_lgood, "res/sfx/letter_good.ogg")
INCBIN(s_lbad, "res/sfx/letter_bad.ogg")
INCBIN(s_lneut, "res/sfx/letter_neutral.ogg")
INCBIN(s_death, "res/sfx/death.ogg")
INCBIN(s_ham1, "res/sfx/hammer1.ogg")
INCBIN(s_ham2, "res/sfx/hammer2.ogg")
INCBIN(s_ham3, "res/sfx/hammer3.ogg")
INCBIN(s_saw, "res/sfx/saw.ogg")
INCBIN(s_mine1, "res/sfx/mine1.ogg")
INCBIN(s_mine2, "res/sfx/mine2.ogg")
INCBIN(s_chop1, "res/sfx/chop1.ogg")
INCBIN(s_chop2, "res/sfx/chop2.ogg")
INCBIN(s_harv, "res/sfx/harvest.ogg")
INCBIN(s_eat1, "res/sfx/eat1.ogg")
INCBIN(s_eat2, "res/sfx/eat2.ogg")
INCBIN(s_pistol, "res/sfx/pistol.ogg")
INCBIN(s_rifle, "res/sfx/rifle.ogg")
INCBIN(s_shotgun, "res/sfx/shotgun.ogg")
INCBIN(s_auto, "res/sfx/auto.ogg")
INCBIN(s_assault, "res/sfx/assault.ogg")
INCBIN(s_bow, "res/sfx/bow.ogg")
INCBIN(s_pulse, "res/sfx/pulse.ogg")
INCBIN(s_punch1, "res/sfx/punch1.ogg")
INCBIN(s_punch2, "res/sfx/punch2.ogg")
INCBIN(s_slash1, "res/sfx/slash1.ogg")
INCBIN(s_slash2, "res/sfx/slash2.ogg")
INCBIN(s_imp1, "res/sfx/impact1.ogg")
INCBIN(s_imp2, "res/sfx/impact2.ogg")
INCBIN(s_explode, "res/sfx/explode.ogg")
INCBIN(s_door, "res/sfx/door.ogg")
INCBIN(s_thunder, "res/sfx/thunder.ogg")
INCBIN(s_draft, "res/sfx/draft.ogg")
INCBIN(s_coin, "res/sfx/coin.ogg")
INCBIN(s_research, "res/sfx/research.ogg")
INCBIN(s_rain, "res/sfx/rain_loop.ogg")
INCBIN(s_fire, "res/sfx/fire_loop.ogg")

INCBIN(m_title, "res/music/title.ogg")
INCBIN(m_day1, "res/music/day1.ogg")
INCBIN(m_day2, "res/music/day2.ogg")
INCBIN(m_day3, "res/music/day3.ogg")
INCBIN(m_day4, "res/music/day4.ogg")
INCBIN(m_day5, "res/music/day5.ogg")
INCBIN(m_day6, "res/music/day6.ogg")
INCBIN(m_day7, "res/music/day7.ogg")
INCBIN(m_day8, "res/music/day8.ogg")
INCBIN(m_day9, "res/music/day9.ogg")
INCBIN(m_day10, "res/music/day10.ogg")
INCBIN(m_night1, "res/music/night1.ogg")
INCBIN(m_night2, "res/music/night2.ogg")
INCBIN(m_combat1, "res/music/combat1.ogg")
INCBIN(m_combat2, "res/music/combat2.ogg")
INCBIN(m_combat3, "res/music/combat3.ogg")
INCBIN(m_combat4, "res/music/combat4.ogg")

#define MAXVAR 3
#define NALIAS 6
typedef struct { const unsigned char *a, *b; } Blob;
typedef struct { Sound base[MAXVAR]; Sound alias[MAXVAR][NALIAS]; int nvar, next[MAXVAR]; float vol, lastT; int recent; } Sfx;
static Sfx SFX[SFX_COUNT];
static int audioOk;

#define B(x) {x, x##_end}
static int mus_ok(Music m) { return m.ctxData && m.stream.buffer && m.frameCount > 0; }
static void m_play(Music m) { if (mus_ok(m)) PlayMusicStream(m); }
static void m_stop(Music m) { if (mus_ok(m)) StopMusicStream(m); }
static void m_seek(Music m, float t) { if (mus_ok(m)) SeekMusicStream(m, t); }
static void m_vol(Music m, float v) { if (mus_ok(m)) SetMusicVolume(m, v); }
static void m_update(Music m) { if (mus_ok(m)) UpdateMusicStream(m); }
static int m_playing(Music m) { return mus_ok(m) && IsMusicStreamPlaying(m); }
static float m_len(Music m) { return mus_ok(m) ? GetMusicTimeLength(m) : 0; }
static float m_pos(Music m) { return mus_ok(m) ? GetMusicTimePlayed(m) : 0; }

static void sfx_load(int id, float vol, Blob b0, Blob b1, Blob b2) {
    Sfx *s = &SFX[id];
    Blob bs[3] = {b0, b1, b2};
    s->vol = vol;
    for (int v = 0; v < 3; v++) {
        if (!bs[v].a) continue;
        Wave w = LoadWaveFromMemory(".ogg", bs[v].a, (int)(bs[v].b - bs[v].a));
        if (!w.frameCount || !w.data) continue;
        Sound snd = LoadSoundFromWave(w);
        UnloadWave(w);
        if (!snd.stream.buffer) continue;
        s->base[s->nvar] = snd;
        for (int k = 0; k < NALIAS; k++) s->alias[s->nvar][k] = LoadSoundAlias(s->base[s->nvar]);
        s->nvar++;
    }
}

static Music ambRain, ambFire;
static float rainVol, fireVol;

typedef struct { const unsigned char *a, *b; Music m; int loaded; } Track;
enum { TK_TITLE, TK_DAY1, TK_DAY10 = TK_DAY1 + 9, TK_NIGHT1, TK_NIGHT2, TK_COMBAT1, TK_COMBAT4 = TK_COMBAT1 + 3, TK_COUNT };
static Track TRACKS[TK_COUNT];
static int curTrack = -1, nextTrack = -1, lastDay = -1, lastCombat = -1;
static float curVol, fadeDir, gapT, combatHold;
static int playingCombat;

void audio_init(void) {
    audioOk = IsAudioDeviceReady();
    if (!audioOk) return;
    Blob N = {0, 0};
    sfx_load(SFX_CLICK, 0.55f, (Blob)B(s_click), N, N);
    sfx_load(SFX_HOVER, 0.25f, (Blob)B(s_hover), N, N);
    sfx_load(SFX_DRAG, 0.35f, (Blob)B(s_drag), N, N);
    sfx_load(SFX_PLACE, 0.5f, (Blob)B(s_place), N, N);
    sfx_load(SFX_CANCEL, 0.5f, (Blob)B(s_cancel), N, N);
    sfx_load(SFX_ERROR, 0.5f, (Blob)B(s_error), N, N);
    sfx_load(SFX_LETTER_GOOD, 0.7f, (Blob)B(s_lgood), N, N);
    sfx_load(SFX_LETTER_BAD, 0.85f, (Blob)B(s_lbad), N, N);
    sfx_load(SFX_LETTER_NEUTRAL, 0.7f, (Blob)B(s_lneut), N, N);
    sfx_load(SFX_DEATH, 0.7f, (Blob)B(s_death), N, N);
    sfx_load(SFX_HAMMER, 0.42f, (Blob)B(s_ham1), (Blob)B(s_ham2), (Blob)B(s_ham3));
    sfx_load(SFX_SAW, 0.35f, (Blob)B(s_saw), N, N);
    sfx_load(SFX_MINE, 0.45f, (Blob)B(s_mine1), (Blob)B(s_mine2), N);
    sfx_load(SFX_CHOP, 0.5f, (Blob)B(s_chop1), (Blob)B(s_chop2), N);
    sfx_load(SFX_HARVEST, 0.4f, (Blob)B(s_harv), N, N);
    sfx_load(SFX_EAT, 0.35f, (Blob)B(s_eat1), (Blob)B(s_eat2), N);
    sfx_load(SFX_PISTOL, 0.75f, (Blob)B(s_pistol), N, N);
    sfx_load(SFX_RIFLE, 0.8f, (Blob)B(s_rifle), N, N);
    sfx_load(SFX_SHOTGUN, 0.85f, (Blob)B(s_shotgun), N, N);
    sfx_load(SFX_AUTO, 0.65f, (Blob)B(s_assault), (Blob)B(s_auto), N);
    sfx_load(SFX_BOW, 0.6f, (Blob)B(s_bow), N, N);
    sfx_load(SFX_PULSE, 0.65f, (Blob)B(s_pulse), N, N);
    sfx_load(SFX_PUNCH, 0.6f, (Blob)B(s_punch1), (Blob)B(s_punch2), N);
    sfx_load(SFX_SLASH, 0.6f, (Blob)B(s_slash1), (Blob)B(s_slash2), N);
    sfx_load(SFX_IMPACT, 0.45f, (Blob)B(s_imp1), (Blob)B(s_imp2), N);
    sfx_load(SFX_EXPLODE, 0.95f, (Blob)B(s_explode), N, N);
    sfx_load(SFX_DOOR, 0.3f, (Blob)B(s_door), N, N);
    sfx_load(SFX_THUNDER, 0.8f, (Blob)B(s_thunder), N, N);
    sfx_load(SFX_DRAFT, 0.55f, (Blob)B(s_draft), N, N);
    sfx_load(SFX_COIN, 0.6f, (Blob)B(s_coin), N, N);
    sfx_load(SFX_RESEARCH, 0.6f, (Blob)B(s_research), N, N);
    ambRain = LoadMusicStreamFromMemory(".ogg", s_rain, (int)(s_rain_end - s_rain));
    ambFire = LoadMusicStreamFromMemory(".ogg", s_fire, (int)(s_fire_end - s_fire));
    ambRain.looping = ambFire.looping = true;
}

void sfx_play(int id, float vol, float pitch) {
    if (!audioOk || id < 0 || id >= SFX_COUNT) return;
    Sfx *s = &SFX[id];
    if (!s->nvar) return;
    if (realTime - s->lastT < 0.04f) {
        if (++s->recent > 3) return;
    } else s->recent = 0;
    s->lastT = realTime;
    int v = rndi(s->nvar);
    Sound *snd = &s->alias[v][s->next[v]];
    s->next[v] = (s->next[v] + 1) % NALIAS;
    SetSoundVolume(*snd, clampf(vol * s->vol * SV.volSfx * SV.volMaster, 0, 1));
    SetSoundPitch(*snd, pitch * rnd_range(0.94f, 1.06f));
    SetSoundPan(*snd, 0.5f);
    PlaySound(*snd);
}

void sfx_at(int id, float x, float y, float vol) {
    if (!audioOk || screen != SCR_GAME) return;
    Vector2 sp = GetWorldToScreen2D((Vector2){x, y}, CAM);
    float dx = (sp.x - SW * 0.5f) / (SW * 0.5f), dy = (sp.y - SH * 0.5f) / (SH * 0.5f);
    float d = sqrtf(dx * dx + dy * dy);
    float att = d < 1.0f ? 1.0f : clampf(1.0f - (d - 1.0f) * 1.2f, 0, 1);
    float zf = clampf(CAM.zoom / (30.0f * UIS), 0.35f, 1.0f);
    float v = vol * att * zf;
    if (v < 0.02f) return;
    Sfx *s = &SFX[id];
    if (!s->nvar) return;
    if (realTime - s->lastT < 0.04f) {
        if (++s->recent > 3) return;
    } else s->recent = 0;
    s->lastT = realTime;
    int k = rndi(s->nvar);
    Sound *snd = &s->alias[k][s->next[k]];
    s->next[k] = (s->next[k] + 1) % NALIAS;
    SetSoundVolume(*snd, clampf(v * s->vol * SV.volSfx * SV.volMaster, 0, 1));
    SetSoundPitch(*snd, rnd_range(0.93f, 1.07f));
    SetSoundPan(*snd, clampf(0.5f - dx * 0.35f, 0.1f, 0.9f));
    PlaySound(*snd);
}

static void track_load(int k) {
    Track *t = &TRACKS[k];
    if (t->loaded) return;
    t->m = LoadMusicStreamFromMemory(".ogg", t->a, (int)(t->b - t->a));
    t->m.looping = k == TK_TITLE;
    t->loaded = 1;
}

void music_init(void) {
    if (!audioOk) return;
    const unsigned char *A[TK_COUNT] = {m_title, m_day1, m_day2, m_day3, m_day4, m_day5, m_day6, m_day7, m_day8, m_day9, m_day10, m_night1, m_night2, m_combat1, m_combat2, m_combat3, m_combat4};
    const unsigned char *E[TK_COUNT] = {m_title_end, m_day1_end, m_day2_end, m_day3_end, m_day4_end, m_day5_end, m_day6_end, m_day7_end, m_day8_end, m_day9_end, m_day10_end,
                                        m_night1_end, m_night2_end, m_combat1_end, m_combat2_end, m_combat3_end, m_combat4_end};
    for (int k = 0; k < TK_COUNT; k++) {
        TRACKS[k].a = A[k];
        TRACKS[k].b = E[k];
    }
    gapT = 2;
}

static int pick_peaceful(void) {
    int night = 0;
    if (G && G->W > 0) {
        int h = hour_of(G->tick);
        night = h >= 21 || h < 5;
    }
    if (night && chance(0.7f)) {
        int k = TK_NIGHT1 + rndi(2);
        if (k == lastDay) k = k == TK_NIGHT1 ? TK_NIGHT2 : TK_NIGHT1;
        return k;
    }
    int k;
    for (int tries = 0; tries < 8; tries++) {
        k = TK_DAY1 + rndi(10);
        if (k != lastDay) break;
    }
    return k;
}

static void start_track(int k) {
    if (curTrack >= 0 && TRACKS[curTrack].loaded) m_stop(TRACKS[curTrack].m);
    track_load(k);
    curTrack = k;
    m_seek(TRACKS[k].m, 0);
    m_play(TRACKS[k].m);
    curVol = 0;
    fadeDir = 1;
}

void music_frame(float dt, int combat, int inGame) {
    if (!audioOk) return;
    float target = SV.volMusic * SV.volMaster;
    if (!inGame) {
        if (curTrack != TK_TITLE) {
            if (curTrack >= 0 && curVol > 0.01f) {
                curVol -= dt * 0.8f;
                m_vol(TRACKS[curTrack].m, fmaxf(curVol, 0) * target);
                m_update(TRACKS[curTrack].m);
            } else start_track(TK_TITLE);
            playingCombat = 0;
        } else {
            curVol = fminf(1, curVol + dt * 0.5f);
            m_vol(TRACKS[curTrack].m, curVol * target);
            m_update(TRACKS[curTrack].m);
        }
        if (m_playing(ambRain)) m_stop(ambRain);
        if (m_playing(ambFire)) m_stop(ambFire);
        return;
    }
    if (combat) combatHold = 12;
    else if (combatHold > 0) combatHold -= dt;
    int wantCombat = combatHold > 0;
    if (curTrack == TK_TITLE) {
        curVol -= dt * 0.7f;
        if (curVol <= 0) {
            m_stop(TRACKS[TK_TITLE].m);
            curTrack = -1;
            gapT = 3;
        } else {
            m_vol(TRACKS[TK_TITLE].m, curVol * target);
            m_update(TRACKS[TK_TITLE].m);
        }
    } else if (wantCombat && !playingCombat) {
        if (curTrack >= 0 && curVol > 0.02f) curVol -= dt * 1.5f;
        else {
            int k;
            for (int tries = 0; tries < 6; tries++) {
                k = TK_COMBAT1 + rndi(4);
                if (k != lastCombat) break;
            }
            lastCombat = k;
            start_track(k);
            TRACKS[k].m.looping = true;
            playingCombat = 1;
        }
    } else if (!wantCombat && playingCombat) {
        curVol -= dt * 0.35f;
        if (curVol <= 0) {
            if (curTrack >= 0) m_stop(TRACKS[curTrack].m);
            curTrack = -1;
            playingCombat = 0;
            gapT = rnd_range(8, 20);
        }
    } else if (curTrack < 0) {
        gapT -= dt;
        if (gapT <= 0) {
            int k = pick_peaceful();
            lastDay = k;
            start_track(k);
        }
    } else {
        Track *t = &TRACKS[curTrack];
        float len = m_len(t->m), pos = m_pos(t->m);
        if (!playingCombat && (pos >= len - 0.3f || !m_playing(t->m))) {
            m_stop(t->m);
            curTrack = -1;
            gapT = rnd_range(25, 70);
        } else if (fadeDir > 0) curVol = fminf(1, curVol + dt * (playingCombat ? 1.2f : 0.4f));
    }
    if (curTrack >= 0) {
        m_vol(TRACKS[curTrack].m, clampf(curVol, 0, 1) * target * (playingCombat ? 0.9f : 0.75f));
        m_update(TRACKS[curTrack].m);
    }
    float rw = 0;
    if (G->weather == WX_RAIN) rw = 0.55f;
    else if (G->weather == WX_THUNDER) rw = 0.8f;
    rw *= G->weatherBlend;
    rainVol += (rw - rainVol) * clampf(dt * 0.8f, 0, 1);
    float fw = 0;
    int nf = map_fire_count();
    if (nf > 0) {
        Vector2 tl = GetScreenToWorld2D((Vector2){0, 0}, CAM), br = GetScreenToWorld2D((Vector2){(float)SW, (float)SH}, CAM);
        int vis = 0;
        for (int k = 0; k < nf && vis < 30; k++) {
            int t = map_fire_tile(k);
            if (TX(t) >= tl.x - 4 && TX(t) <= br.x + 4 && TY(t) >= tl.y - 4 && TY(t) <= br.y + 4) vis++;
        }
        fw = clampf(vis / 12.0f, 0, 1) * 0.8f;
    }
    fireVol += (fw - fireVol) * clampf(dt * 2, 0, 1);
    float amb = SV.volSfx * SV.volMaster;
    if (rainVol > 0.01f) {
        if (!m_playing(ambRain)) m_play(ambRain);
        m_vol(ambRain, rainVol * amb);
        m_update(ambRain);
    } else if (m_playing(ambRain)) m_stop(ambRain);
    if (fireVol > 0.01f) {
        if (!m_playing(ambFire)) m_play(ambFire);
        m_vol(ambFire, fireVol * amb);
        m_update(ambFire);
    } else if (m_playing(ambFire)) m_stop(ambFire);
}

void audio_frame(float dt) { (void)dt; }
