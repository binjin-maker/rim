#include "ai_int.h"

Proj PROJ[MAXPROJ];

int combat_weapon(const Pawn *p) {
    if (p->kind == KND_MECH) return p->species == MK_PIKEMAN ? IT_PULSE : p->species == MK_CRAWLER ? IT_LMG : 0;
    if (p->kind != KND_HUMAN || p->weapon < 0) return 0;
    return G->items[p->weapon].def;
}
static int is_ranged(int w) { return w > 0 && !WEAPONS[w].melee; }
float combat_range(const Pawn *p) {
    int w = combat_weapon(p);
    if (!is_ranged(w)) return 1.5f;
    float r = WEAPONS[w].range;
    if (p->kind == KND_MECH && p->species == MK_PIKEMAN) r = 27;
    return r;
}

int combat_los(int a, int b) {
    int x0 = TX(a), y0 = TY(a), x1 = TX(b), y1 = TY(b);
    int dx = abs(x1 - x0), dy = abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx - dy;
    while (1) {
        if (x0 == x1 && y0 == y1) return 1;
        int t = IDX(x0, y0);
        if (t != a && map_blocks_sight(t)) return 0;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

static float cover_at(int t, int *bldOut) {
    if (G->rock[t]) { if (bldOut) *bldOut = -1; return 0.75f; }
    int b = G->bldAt[t] - 1;
    if (b >= 0 && G->blds[b].state != BS_BLUEPRINT) {
        if (bldOut) *bldOut = b;
        float c = BLDS[G->blds[b].def].cover;
        if (G->blds[b].state == BS_FRAME) c *= 0.5f;
        return c;
    }
    if (G->plant[t] && PLANTS[G->plant[t]].cover > 0) { if (bldOut) *bldOut = -1; return PLANTS[G->plant[t]].cover * G->growth[t]; }
    int it = G->itemAt[t] - 1;
    if (it >= 0 && ITEMS[G->items[it].def].cat == IC_CHUNK) { if (bldOut) *bldOut = -1; return 0.5f; }
    if (bldOut) *bldOut = -1;
    return 0;
}

static float target_cover(int shooter, int target, int *coverBld) {
    int tx = TX(target), ty = TY(target);
    float sx = TX(shooter) - tx, sy = TY(shooter) - ty;
    float l = sqrtf(sx * sx + sy * sy);
    if (coverBld) *coverBld = -1;
    if (l < 1.6f) return 0;
    sx /= l;
    sy /= l;
    float best = 0;
    for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
            if (!dx && !dy) continue;
            float dl = sqrtf((float)(dx * dx + dy * dy));
            float dot = (dx * sx + dy * sy) / dl;
            if (dot < 0.6f) continue;
            int x = tx + dx, y = ty + dy;
            if (!INB(x, y)) continue;
            int cb;
            float c = cover_at(IDX(x, y), &cb) * (dot > 0.9f ? 1.0f : 0.6f);
            if (c > best) { best = c; if (coverBld) *coverBld = cb; }
        }
    return best;
}

static float shooter_acc(const Pawn *a) {
    if (a->kind == KND_MECH) return 0.955f;
    float s = 0.925f + a->skill[SK_SHOOT] * 0.0034f;
    if (pawn_has_trait(a, TRT_QUICKTRIGGER)) s -= 0.012f;
    if (pawn_has_trait(a, TRT_MARKSMAN)) s += 0.012f;
    return clampf(s, 0.8f, 0.995f);
}

float combat_hit_chance(Pawn *a, int targetTile, int *coverBld) {
    int w = combat_weapon(a);
    float d = dist_t(pawn_tile(a), targetTile);
    float wa;
    const float *acc = WEAPONS[w].acc;
    if (d <= 3) wa = acc[0];
    else if (d <= 12) wa = lerpf(acc[0], acc[1], (d - 3) / 9.0f);
    else if (d <= 25) wa = lerpf(acc[1], acc[2], (d - 12) / 13.0f);
    else wa = lerpf(acc[2], acc[3], clampf((d - 25) / 15.0f, 0, 1));
    float ch = powf(shooter_acc(a), d) * wa;
    if (a->kind == KND_HUMAN) ch *= 0.4f + 0.6f * a->sight;
    if (G->weather == WX_RAIN || G->weather == WX_FOG || G->weather == WX_SNOW) ch *= 0.85f;
    if (G->weather == WX_BLIZZARD || G->weather == WX_THUNDER) ch *= 0.75f;
    int tp = pawn_at(targetTile, -1);
    if (tp >= 0 && G->pawns[tp].bodySize < 1) ch *= 0.55f + 0.45f * G->pawns[tp].bodySize;
    if (tp >= 0 && G->pawns[tp].downed) ch *= 0.6f;
    float cover = target_cover(pawn_tile(a), targetTile, coverBld);
    ch *= 1 - cover;
    return clampf(ch, 0.02f, 0.98f);
}

static int proj_alloc(void) {
    for (int i = 0; i < MAXPROJ; i++)
        if (PROJ[i].life <= 0) return i;
    return -1;
}

void combat_shoot(Pawn *a, int targetTile, int targetPawn) {
    int w = combat_weapon(a);
    if (!is_ranged(w)) return;
    const WeaponDef *W = &WEAPONS[w];
    int coverBld = -1;
    float ch = combat_hit_chance(a, targetTile, &coverBld);
    float rawCh = ch;
    float cov = target_cover(pawn_tile(a), targetTile, NULL);
    if (cov < 0.99f) rawCh = ch / (1 - cov);
    int i = proj_alloc();
    if (i < 0) return;
    Proj *P = &PROJ[i];
    memset(P, 0, sizeof *P);
    float sx = a->fx, sy = a->fy - 0.15f;
    float tx = TX(targetTile) + 0.5f, ty = TY(targetTile) + 0.5f;
    float r = rndf();
    P->hit = -1;
    P->dmgType = W->dmgType;
    P->target = -1;
    if (r < ch) {
        P->hit = 1;
        P->target = targetPawn;
    } else if (r < rawCh && coverBld >= 0) {
        P->hit = 2;
        P->target = coverBld;
        Bld *cb = &G->blds[coverBld];
        tx = cb->x + cb->w * 0.5f;
        ty = cb->y + cb->h * 0.5f;
    } else {
        float ang = rnd_range(0, 2 * PI);
        float off = rnd_range(0.8f, 2.6f);
        tx += cosf(ang) * off;
        ty += sinf(ang) * off;
        P->hit = 0;
        int lt = IDX(clampi((int)tx, 0, G->W - 1), clampi((int)ty, 0, G->H - 1));
        int op = pawn_at(lt, (int)(a - G->pawns));
        if (op >= 0 && chance(0.35f)) { P->hit = 1; P->target = op; }
    }
    float dmg = (float)W->dmg;
    if (a->kind == KND_HUMAN && a->weapon >= 0) dmg *= 0.85f + G->items[a->weapon].quality * 0.06f;
    if (a->kind == KND_MECH && a->species == MK_PIKEMAN) dmg = 24;
    if (a->kind == KND_MECH && a->species == MK_CRAWLER) dmg = 10;
    P->x = sx;
    P->y = sy;
    P->tx = tx;
    P->ty = ty;
    float dx = tx - sx, dy = ty - sy, l = sqrtf(dx * dx + dy * dy);
    float spd = W->projSpeed / 60.0f;
    if (spd <= 0) spd = 1;
    P->vx = dx / l * spd;
    P->vy = dy / l * spd;
    P->life = l / spd + 1;
    P->t = 0;
    P->dmg = (int)dmg;
    P->ap = W->ap;
    P->shooter = (int)(a - G->pawns);
    P->wpn = w;
    P->kind = (w == IT_SHORTBOW || w == IT_RECURVE) ? 1 : (w == IT_PULSE ? 2 : 0);
    P->rot = atan2f(dy, dx);
    P->col = P->kind == 2 ? (Color){140, 220, 255, 255} : (Color){255, 236, 170, 255};
    int snd = W->sound;
    if (a->kind == KND_MECH && a->species == MK_PIKEMAN) snd = SFX_PULSE;
    sfx_at(snd, a->fx, a->fy, 0.9f);
    a->recoil = 1;
    mote_add(5, sx + dx / l * 0.5f, sy + dy / l * 0.5f, "", (Color){255, 220, 140, 255});
    if (W->dmgType == DM_BULLET && w == IT_SHOTGUN) P->dmg = (int)(dmg * (P->hit == 1 ? 1.0f : 0.6f));
}

void proj_tick(void) {
    for (int i = 0; i < MAXPROJ; i++) {
        Proj *P = &PROJ[i];
        if (P->life <= 0) continue;
        P->x += P->vx;
        P->y += P->vy;
        P->life -= 1;
        P->t += 1;
        if (P->life > 1) continue;
        P->life = 0;
        int tt = IDX(clampi((int)P->tx, 0, G->W - 1), clampi((int)P->ty, 0, G->H - 1));
        if (P->hit == 1 && P->target >= 0) {
            Pawn *q = &G->pawns[P->target];
            if (q->used && !q->dead && dist_t(pawn_tile(q), tt) < 1.6f) {
                float dmg = P->dmg * rnd_range(0.8f, 1.2f);
                pawn_damage(q, dmg, P->dmgType, P->shooter, P->ap, -1);
                sfx_at(SFX_IMPACT, P->tx, P->ty, 0.25f);
                if (P->shooter >= 0 && G->pawns[P->shooter].faction == FAC_PLAYER && q->kind == KND_ANIMAL && !q->tame && q->pdesig != PD_HUNT && !q->dead) {}
            }
        } else if (P->hit == 2 && P->target >= 0 && G->blds[P->target].used) {
            bld_damage(P->target, P->dmg * 0.5f, P->shooter);
            mote_add(2, P->tx, P->ty, "", (Color){200, 190, 170, 200});
            sfx_at(SFX_IMPACT, P->tx, P->ty, 0.25f);
        } else {
            int b = G->bldAt[tt] - 1;
            if (b >= 0 && G->blds[b].state != BS_BLUEPRINT && chance(0.3f)) bld_damage(b, P->dmg * 0.3f, P->shooter);
            mote_add(2, P->tx, P->ty, "", (Color){170, 160, 140, 150});
        }
    }
}

void combat_melee(Pawn *a, Pawn *b) {
    if (a->cooldown > 0) return;
    int w = combat_weapon(a);
    float dmg;
    int type;
    float ap = 0.1f;
    int cd;
    if (a->kind == KND_ANIMAL) {
        dmg = SPECIES[a->species].attack;
        type = SPECIES[a->species].dmgType;
        cd = (int)SPECIES[a->species].cooldown;
    } else if (a->kind == KND_MECH) {
        dmg = MECHS[a->species].attack;
        type = MECHS[a->species].dmgType;
        cd = (int)MECHS[a->species].cooldown;
        ap = 0.35f;
    } else if (w && WEAPONS[w].melee) {
        dmg = WEAPONS[w].dmg;
        type = WEAPONS[w].dmgType;
        cd = WEAPONS[w].cooldown;
        ap = WEAPONS[w].ap;
        if (a->weapon >= 0) {
            Item *it = &G->items[a->weapon];
            dmg *= (0.85f + it->quality * 0.06f) * (it->stuff ? clampf(STUFF[it->stuff].armorSharp + 0.3f, 0.6f, 1.6f) : 1);
        }
    } else {
        dmg = w ? 9 : 8;
        type = DM_BLUNT;
        cd = 120;
    }
    float hit = 0.6f;
    if (a->kind == KND_HUMAN) hit += a->skill[SK_MELEE] * 0.02f + (pawn_has_trait(a, TRT_SCRAPPER) ? 0.1f : 0);
    else hit += 0.15f;
    if (b->kind == KND_HUMAN) hit -= b->skill[SK_MELEE] * 0.008f + (pawn_has_trait(b, TRT_AGILE) ? 0.15f : 0);
    if (b->downed) hit = 0.98f;
    a->cooldown = cd;
    int dx = b->x - a->x, dy = b->y - a->y;
    if (abs(dx) >= abs(dy)) a->dir = dx > 0 ? 1 : dx < 0 ? 3 : a->dir;
    else a->dir = dy > 0 ? 0 : 2;
    a->recoil = 1;
    if (chance(clampf(hit, 0.1f, 0.97f))) {
        pawn_damage(b, dmg * rnd_range(0.8f, 1.2f), type, (int)(a - G->pawns), ap, -1);
        sfx_at(type == DM_BLUNT ? SFX_PUNCH : SFX_SLASH, b->fx, b->fy, 0.7f);
    } else {
        (void)0;
        sfx_at(SFX_PUNCH, b->fx, b->fy, 0.25f);
    }
    if (a->kind == KND_HUMAN) pawn_learn(a, SK_MELEE, 40);
}

void combat_explode(int tile, float radius, float dmg, int dmgType, int instigator) {
    float cx = TX(tile) + 0.5f, cy = TY(tile) + 0.5f;
    int r = (int)ceilf(radius);
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
            int x = TX(tile) + dx, y = TY(tile) + dy;
            if (!INB(x, y)) continue;
            float d = sqrtf((float)(dx * dx + dy * dy));
            if (d > radius) continue;
            int t = IDX(x, y);
            float f = 1 - d / (radius + 1);
            int b = G->bldAt[t] - 1;
            if (b >= 0) bld_damage(b, dmg * 2.5f * f, instigator);
            if (dmgType == DM_BURN && chance(0.5f)) map_set_fire(t, 90);
            if (chance(0.4f)) map_add_filth(t, 4, 30);
        }
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *q = &G->pawns[i];
        if (!q->used || q->dead) continue;
        float d = sqrtf((q->fx - cx) * (q->fx - cx) + (q->fy - cy) * (q->fy - cy));
        if (d > radius) continue;
        float f = 1 - d / (radius + 1);
        pawn_damage(q, dmg * f, dmgType == DM_BURN ? DM_BURN : DM_BOMB, instigator, 0.2f, -1);
        if (dmgType == DM_BURN && !q->dead) q->burnT = 300;
    }
    mote_add(6, cx, cy, "", WHITE);
    for (int k = 0; k < 6; k++) mote_add(2, cx + rnd_range(-radius, radius) * 0.5f, cy + rnd_range(-radius, radius) * 0.5f, "", (Color){90, 80, 70, 200});
    sfx_at(SFX_EXPLODE, cx, cy, 1.0f);
}

int combat_nearest_enemy(Pawn *p, float maxDist, int needLOS) {
    int t = pawn_tile(p), best = -1;
    float bd = maxDist * maxDist;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *q = &G->pawns[i];
        if (q == p || !q->used || q->dead || q->downed || q->carried) continue;
        if (q->prisoner) continue;
        if (!pawn_hostile_to(p, q)) continue;
        if (q->kind == KND_ANIMAL && !q->tame && q->mental != MS_MANHUNTER && p->faction != FAC_PLAYER) continue;
        if (q->kind == KND_ANIMAL && q->faction == FAC_WILD && q->mental != MS_MANHUNTER) continue;
        float d = (float)dist2_t(t, pawn_tile(q));
        if (d >= bd) continue;
        if (needLOS && !combat_los(t, pawn_tile(q))) continue;
        bd = d;
        best = i;
    }
    return best;
}

static void fire_logic(Pawn *p, int target) {
    Pawn *q = &G->pawns[target];
    int w = combat_weapon(p);
    if (!is_ranged(w)) return;
    const WeaponDef *W = &WEAPONS[w];
    int dx = q->x - p->x, dy = q->y - p->y;
    if (abs(dx) >= abs(dy)) p->dir = dx > 0 ? 1 : dx < 0 ? 3 : p->dir;
    else p->dir = dy > 0 ? 0 : 2;
    if (p->cooldown > 0) return;
    if (p->burst > 0) {
        combat_shoot(p, pawn_tile(q), target);
        p->burst--;
        p->cooldown = p->burst > 0 ? W->burstGap : W->cooldown;
        if (p->kind == KND_HUMAN) pawn_learn(p, SK_SHOOT, 30);
        return;
    }
    int warm = W->warmup;
    if (p->kind == KND_HUMAN) {
        if (pawn_has_trait(p, TRT_QUICKTRIGGER)) warm = (int)(warm * 0.6f);
        if (pawn_has_trait(p, TRT_MARKSMAN)) warm = (int)(warm * 1.25f);
        warm = (int)(warm / fmaxf(0.4f, p->manip));
    }
    if (p->aimT < warm) { p->aimT++; return; }
    p->aimT = 0;
    p->burst = p->kind == KND_MECH && p->species == MK_CRAWLER ? 6 : W->burst;
    combat_shoot(p, pawn_tile(q), target);
    p->burst--;
    p->cooldown = p->burst > 0 ? W->burstGap : W->cooldown;
    if (p->kind == KND_HUMAN) pawn_learn(p, SK_SHOOT, 30);
}

static void attack_job(Pawn *p) {
    Job *j = &p->job;
    if (j->extra == 2) {
        Bld *B = &G->blds[j->thB];
        if (!B->used) { ai_end_job(p, 1); return; }
        int bt = IDX(B->x + B->w / 2, B->y + B->h / 2);
        int w = combat_weapon(p);
        if (is_ranged(w) && dist_t(pawn_tile(p), bt) <= combat_range(p) * 0.9f && combat_los(pawn_tile(p), bt) && p->moveT == 0) {
            if (p->cooldown <= 0) {
                if (p->aimT++ >= WEAPONS[w].warmup) {
                    p->aimT = 0;
                    int pi = proj_alloc();
                    if (pi >= 0) {
                        Proj *P = &PROJ[pi];
                        memset(P, 0, sizeof *P);
                        P->x = p->fx;
                        P->y = p->fy;
                        P->tx = B->x + B->w * 0.5f;
                        P->ty = B->y + B->h * 0.5f;
                        float dx = P->tx - P->x, dy = P->ty - P->y, l = sqrtf(dx * dx + dy * dy) + 0.01f;
                        float spd = WEAPONS[w].projSpeed / 60.0f;
                        P->vx = dx / l * spd;
                        P->vy = dy / l * spd;
                        P->life = l / spd + 1;
                        P->hit = 2;
                        P->target = j->thB;
                        P->dmg = WEAPONS[w].dmg;
                        P->shooter = (int)(p - G->pawns);
                        P->rot = atan2f(dy, dx);
                        P->col = (Color){255, 236, 170, 255};
                        sfx_at(WEAPONS[w].sound, p->fx, p->fy, 0.8f);
                    }
                    p->cooldown = WEAPONS[w].cooldown;
                }
            }
            return;
        }
        if (dist_t(pawn_tile(p), bt) <= 1.6f + fmaxf(B->w, B->h) * 0.5f && p->moveT == 0) {
            if (p->cooldown <= 0) {
                float dmg = p->kind == KND_ANIMAL ? SPECIES[p->species].attack : p->kind == KND_MECH ? MECHS[p->species].attack : 10;
                bld_damage(j->thB, dmg, (int)(p - G->pawns));
                p->cooldown = 100;
                sfx_at(SFX_IMPACT, B->x + 0.5f, B->y + 0.5f, 0.5f);
            }
            return;
        }
        int r = go(p, bt, 1);
        if (r < 0) ai_end_job(p, 0);
        return;
    }
    int ti = j->thA;
    if (ti < 0) { ai_end_job(p, 0); return; }
    Pawn *q = &G->pawns[ti];
    int berserk = p->mental == MS_BERSERK || p->mental == MS_MANHUNTER;
    if (!q->used || q->dead || (q->downed && !berserk && p->faction != FAC_PLAYER) || (q->downed && p->faction == FAC_PLAYER && !p->job.forced) || q->carried) {
        p->target = -1;
        ai_end_job(p, 1);
        return;
    }
    if (q->downed && berserk && chance(0.002f)) { ai_end_job(p, 1); return; }
    int w = combat_weapon(p);
    float d = dist_t(pawn_tile(p), pawn_tile(q));
    if (is_ranged(w) && j->extra != 1) {
        if (d <= combat_range(p) * 0.92f && combat_los(pawn_tile(p), pawn_tile(q)) && p->moveT == 0) {
            p->plen = p->ppos = 0;
            pathGoal[pidx(p)] = -1;
            fire_logic(p, ti);
            return;
        }
    } else if (d <= 1.5f && p->moveT == 0) {
        combat_melee(p, q);
        return;
    }
    p->aimT = 0;
    if (j->timer-- <= 0 || (p->plen == 0 && p->moveT == 0)) {
        j->timer = 40 + rndi(20);
        if (!ai_path_to(p, pawn_tile(q), 1)) {
            ai_end_job(p, 0);
            return;
        }
    }
    if (ai_move_tick(p) < 0) ai_end_job(p, 0);
}

void combat_tick(Pawn *p) {
    if (p->recoil > 0) p->recoil -= 0.1f;
    if (p->downed || p->carried) return;
    if (p->job.type == JB_ATTACK) { attack_job(p); return; }
    int w = combat_weapon(p);
    if (!is_ranged(w)) {
        if (p->drafted && pawn_capable_violence(p) && p->job.type == JB_NONE && p->fireAtWill && (G->tick + pidx(p)) % 20 == 0) {
            int e = combat_nearest_enemy(p, 1.5f, 0);
            if (e >= 0) combat_melee(p, &G->pawns[e]);
        }
        return;
    }
    int canAuto = (p->drafted && p->fireAtWill && pawn_capable_violence(p)) || (p->job.type == JB_HUNT);
    if (!canAuto) { p->aimT = 0; p->burst = 0; return; }
    if (p->moveT > 0 && p->job.type != JB_HUNT) { p->aimT = 0; return; }
    if (p->job.type == JB_GOTO || p->job.type == JB_FLEE) return;
    int tg = p->target;
    if (tg >= 0) {
        Pawn *q = &G->pawns[tg];
        int valid = q->used && !q->dead && (!q->downed || p->job.type == JB_HUNT) && dist_t(pawn_tile(p), pawn_tile(q)) <= combat_range(p) && combat_los(pawn_tile(p), pawn_tile(q));
        if (p->job.type != JB_HUNT && !pawn_hostile_to(p, q)) valid = 0;
        if (!valid) { p->target = -1; tg = -1; }
    }
    if (tg < 0 && p->drafted && (G->tick + pidx(p)) % 15 == 0) {
        tg = combat_nearest_enemy(p, combat_range(p), 1);
        p->target = (int16_t)tg;
    }
    if (tg >= 0 && p->moveT == 0) fire_logic(p, tg);
    else p->aimT = 0;
}

void turret_tick(Bld *b) {
    if (b->state != BS_DONE) return;
    if (b->cooldown > 0) { b->cooldown--; return; }
    int t = IDX(b->x, b->y);
    int tg = b->turretTarget;
    if (tg >= 0) {
        Pawn *q = &G->pawns[tg];
        if (!q->used || q->dead || q->downed || dist_t(t, pawn_tile(q)) > 26 || !combat_los(t, pawn_tile(q))) tg = -1;
    }
    if (tg < 0 && (G->tick + (b - G->blds)) % 20 == 0) {
        float bd = 26 * 26;
        for (int i = 0; i < MAXPAWN; i++) {
            Pawn *q = &G->pawns[i];
            if (!q->used || q->dead || q->downed || q->prisoner) continue;
            int hostile = (q->faction != FAC_PLAYER && q->faction != FAC_WILD && G->fac[q->faction].hostile) || q->mental == MS_MANHUNTER || q->faction == FAC_MECH;
            if (!hostile) continue;
            float d = (float)dist2_t(t, pawn_tile(q));
            if (d < bd && combat_los(t, pawn_tile(q))) { bd = d; tg = i; }
        }
    }
    b->turretTarget = (int16_t)tg;
    if (tg < 0) return;
    Pawn *q = &G->pawns[tg];
    float want = atan2f(q->fy - (b->y + 0.5f), q->fx - (b->x + 0.5f));
    float da = want - b->angle;
    while (da > PI) da -= 2 * PI;
    while (da < -PI) da += 2 * PI;
    b->angle += clampf(da, -0.12f, 0.12f);
    if (fabsf(da) > 0.2f) return;
    int i = proj_alloc();
    if (i < 0) return;
    Proj *P = &PROJ[i];
    memset(P, 0, sizeof *P);
    float d = dist_t(t, pawn_tile(q));
    int coverB;
    float ch = powf(0.965f, d) * 0.9f * (1 - target_cover(t, pawn_tile(q), &coverB));
    P->x = b->x + 0.5f + cosf(b->angle) * 0.5f;
    P->y = b->y + 0.5f + sinf(b->angle) * 0.5f;
    P->tx = q->fx;
    P->ty = q->fy;
    P->hit = chance(ch) ? 1 : 0;
    P->target = tg;
    if (!P->hit) { P->tx += rnd_range(-2, 2); P->ty += rnd_range(-2, 2); }
    float dx = P->tx - P->x, dy = P->ty - P->y, l = sqrtf(dx * dx + dy * dy) + 0.01f;
    P->vx = dx / l * 1.1f;
    P->vy = dy / l * 1.1f;
    P->life = l / 1.1f + 1;
    P->dmg = 11;
    P->dmgType = DM_BULLET;
    P->ap = 0.15f;
    P->shooter = -1;
    P->rot = atan2f(dy, dx);
    P->col = (Color){255, 236, 170, 255};
    sfx_at(SFX_AUTO, b->x + 0.5f, b->y + 0.5f, 0.6f);
    b->burst++;
    if (b->burst >= 2) { b->burst = 0; b->cooldown = 95; }
    else b->cooldown = 8;
}

int lord_create(int type, int faction, int target) {
    for (int i = 0; i < MAXLORD; i++) {
        Lord *L = &G->lords[i];
        if (L->used) continue;
        memset(L, 0, sizeof *L);
        L->used = 1;
        L->type = (uint8_t)type;
        L->faction = (uint8_t)faction;
        L->startTick = L->stageTick = (int)G->tick;
        L->targetTile = target;
        return i;
    }
    return -1;
}

static int edge_tile_near(int t) {
    int x = TX(t), y = TY(t), W = G->W, H = G->H;
    int dl = x, dr = W - 1 - x, dt = y, db = H - 1 - y;
    int best = -1;
    for (int k = 0; k < 40; k++) {
        int ex, ey;
        int m = dl;
        int side = 0;
        if (dr < m) { m = dr; side = 1; }
        if (dt < m) { m = dt; side = 2; }
        if (db < m) { m = db; side = 3; }
        int off = rndr(-12 - k, 12 + k);
        if (side == 0) { ex = 0; ey = clampi(y + off, 0, H - 1); }
        else if (side == 1) { ex = W - 1; ey = clampi(y + off, 0, H - 1); }
        else if (side == 2) { ex = clampi(x + off, 0, W - 1); ey = 0; }
        else { ex = clampi(x + off, 0, W - 1); ey = H - 1; }
        int e = IDX(ex, ey);
        if (map_standable(e) && map_reachable(t, e)) return e;
        if (k > 20) { dl = rndi(W); dr = rndi(W); dt = rndi(H); db = rndi(H); }
    }
    return best;
}

void lord_think(Pawn *p) {
    int t = pawn_tile(p);
    Lord *L = p->lord >= 0 ? &G->lords[p->lord] : NULL;
    if (!L || !L->used) {
        if (p->kind == KND_MECH || (p->faction != FAC_WILD && G->fac[p->faction].hostile)) {
            int e = combat_nearest_enemy(p, 120, 0);
            if (e >= 0) {
                job_set(p, JB_ATTACK, "Attacking.");
                p->job.thA = e;
                return;
            }
        }
        int ex = edge_tile_near(t);
        if (ex >= 0) {
            job_set(p, JB_EXIT, "Leaving.");
            p->job.tileA = ex;
        }
        return;
    }
    if (L->stage == 1 || L->type == LORD_FLEE) {
        if (L->exitTile < 0 || !map_reachable(t, L->exitTile)) L->exitTile = edge_tile_near(t);
        int ex = edge_tile_near(t);
        if (ex < 0) ex = L->exitTile;
        if (ex >= 0) {
            job_set(p, JB_EXIT, "Leaving the area.");
            p->job.tileA = ex;
        }
        return;
    }
    if (L->type == LORD_ASSAULT || L->type == LORD_MANHUNT) {
        int e = combat_nearest_enemy(p, 160, 0);
        if (e >= 0 && map_reachable(t, pawn_tile(&G->pawns[e]))) {
            job_set(p, JB_ATTACK, "Attacking.");
            p->job.thA = e;
            p->job.extra = p->kind == KND_ANIMAL ? 1 : 0;
            return;
        }
        if (e >= 0) {
            int best = -1;
            float bd = 1e9f;
            for (int i = 0; i < bldsHigh; i++) {
                Bld *b = &G->blds[i];
                if (!b->used || b->faction != FAC_PLAYER || b->state != BS_DONE) continue;
                int bt = IDX(b->x, b->y);
                float d = dist_t(t, bt) + ((BLDS[b->def].flags & BF_DOOR) ? -15 : 0) + (b->def == BD_TURRET ? -25 : 0);
                if (d < bd && map_reachable(t, bt)) { bd = d; best = i; }
            }
            if (best >= 0) {
                job_set(p, JB_ATTACK, "Breaking in.");
                p->job.extra = 2;
                p->job.thB = best;
                return;
            }
        }
        int tgt = L->targetTile >= 0 ? L->targetTile : G->startTile;
        job_set(p, JB_GOTO, "Advancing.");
        int nt = map_nearest_free(tgt, 0, 10);
        p->job.tileA = nt >= 0 ? nt : tgt;
        return;
    }
    if (L->type == LORD_TRADE || L->type == LORD_VISIT) {
        int c = L->targetTile;
        if (p->food < 0.2f) p->food = 0.8f;
        if (dist_t(t, c) > 10) {
            job_set(p, JB_GOTO, L->type == LORD_TRADE ? "Coming to trade." : "Visiting.");
            int nt = map_nearest_free(c, 0, 6);
            p->job.tileA = nt >= 0 ? nt : c;
            return;
        }
        for (int k = 0; k < 10; k++) {
            int x = TX(c) + rndr(-7, 7), y = TY(c) + rndr(-7, 7);
            if (!INB(x, y)) continue;
            int u = IDX(x, y);
            if (!map_standable(u) || !map_reachable(t, u)) continue;
            job_set(p, JB_WANDER, L->type == LORD_TRADE ? "Waiting to trade." : "Visiting.");
            p->job.tileA = u;
            p->job.timer = rndr(300, 900);
            return;
        }
        job_set(p, JB_WAIT, "Waiting.");
        p->job.timer = 300;
        return;
    }
}

void lord_tick(void) {
    for (int i = 0; i < MAXLORD; i++) {
        Lord *L = &G->lords[i];
        if (!L->used) continue;
        int alive = 0, active = 0;
        for (int k = 0; k < MAXPAWN; k++) {
            Pawn *q = &G->pawns[k];
            if (!q->used || q->dead || q->lord != i) continue;
            alive++;
            if (!q->downed) active++;
        }
        L->members = alive;
        if (alive == 0) {
            if (L->type == LORD_ASSAULT && L->stage == 0) {
                letter_add(LT_GOOD, "Raid defeated", tfmt("The attack by %s has been beaten back. Their dead and wounded lie where they fell.", G->fac[L->faction].name), -1, -1, LC_NONE);
                G->raids++;
            }
            if (G->tradeLord == i) G->tradeLord = -1;
            L->used = 0;
            continue;
        }
        int age = (int)G->tick - L->stageTick;
        if (L->stage == 0) {
            int flee = 0;
            if (L->type == LORD_ASSAULT) {
                int startN = L->members + L->lost;
                if (L->lost * 2 >= startN && startN > 1) flee = 1;
                if (active == 0) flee = 1;
                if (age > (int)(1.3f * TICKS_DAY)) flee = 1;
            } else if (L->type == LORD_TRADE || L->type == LORD_VISIT) {
                if (age > TICKS_DAY) flee = 1;
                for (int k = 0; k < MAXPAWN; k++) {
                    Pawn *q = &G->pawns[k];
                    if (q->used && !q->dead && q->lord == i && q->lastAttacker >= 0 && G->pawns[q->lastAttacker].faction == FAC_PLAYER && (int)G->tick - q->lastHitT < 600) {
                        flee = 2;
                        break;
                    }
                }
                if (flee == 2 && !G->fac[L->faction].hostile) {
                    G->fac[L->faction].hostile = 1;
                    G->fac[L->faction].goodwill = -80;
                    letter_add(LT_THREAT, "Relations ruined", tfmt("You attacked a group from %s. They are now hostile.", G->fac[L->faction].name), -1, -1, LC_NONE);
                    for (int k = 0; k < MAXPAWN; k++) {
                        Pawn *q = &G->pawns[k];
                        if (q->used && q->lord == i) q->guest = 0;
                    }
                    L->type = LORD_ASSAULT;
                    flee = 0;
                }
            } else if (L->type == LORD_MANHUNT) {
                if (age > (int)(1.5f * TICKS_DAY)) flee = 1;
            }
            if (flee) {
                L->stage = 1;
                L->stageTick = (int)G->tick;
                L->exitTile = -1;
                if (L->type == LORD_ASSAULT) {
                    message_add(tfmt("%s are fleeing!", G->fac[L->faction].name), (Color){200, 230, 170, 255});
                    G->raids++;
                }
                if (G->tradeLord == i) G->tradeLord = -1;
                for (int k = 0; k < MAXPAWN; k++) {
                    Pawn *q = &G->pawns[k];
                    if (q->used && !q->dead && q->lord == i && !q->downed && q->job.type != JB_EXIT) {
                        if (L->type == LORD_MANHUNT && q->mental == MS_MANHUNTER) pawn_end_mental(q);
                        ai_interrupt(q);
                    }
                }
            }
        }
    }
}
