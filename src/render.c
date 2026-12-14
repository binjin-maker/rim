#include "game.h"
#include "rlgl.h"

Texture2D ATLAS, TERRTEX;
Shader TERRAIN_SHADER;
RenderTexture2D LIGHT_RT;
Mote MOTES[MAXMOTE];
static Texture2D WHITE1, MAPA, MAPB, LIGHTTEX;
static Image IMGA, IMGB, IMGL;
static int mapW, mapH;
static int locMapA, locMapB, locTerr, locMapSize, locTime, locTints, locTerrCells, locAtlasSize, locOreCols, locRockCols;
static float flashT;
static int lightFrame;

#if defined(_WIN32)
#define FL_RSEC ".section .rdata,\"dr\"\n"
#else
#define FL_RSEC ".section .rodata\n"
#endif
#define INCBIN(sym, file) \
    __asm__(FL_RSEC ".balign 16\n.globl " #sym "\n" #sym ":\n.incbin \"" file "\"\n.globl " #sym "_end\n" #sym "_end:\n.byte 0\n.text\n"); \
    extern const unsigned char sym[], sym##_end[];
INCBIN(res_atlas, "res/atlas.png")
INCBIN(res_terrain, "res/terrain.png")

static const char *TERRAIN_FS =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform sampler2D mapA;\n"
    "uniform sampler2D mapB;\n"
    "uniform sampler2D terr;\n"
    "uniform vec2 mapSize;\n"
    "uniform float time;\n"
    "uniform vec3 tints[24];\n"
    "uniform vec3 oreCols[8];\n"
    "uniform vec4 terrCells;\n"
    "uniform vec2 atlasSize;\n"
    "float h21(vec2 p){ p=fract(p*vec2(123.34,456.21)); p+=dot(p,p+45.32); return fract(p.x*p.y); }\n"
    "float vn(vec2 p){ vec2 i=floor(p); vec2 f=fract(p); f=f*f*(3.0-2.0*f);\n"
    "  return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y); }\n"
    "vec3 samp(int id, vec2 wp, vec2 dx, vec2 dy){\n"
    "  float cols=terrCells.x; float cell=terrCells.z; float pad=terrCells.w;\n"
    "  vec2 c=vec2(mod(float(id),cols), floor(float(id)/cols));\n"
    "  vec2 t=fract(wp*0.25);\n"
    "  vec2 px=c*cell+vec2(pad)+t*256.0;\n"
    "  return textureGrad(terr, px/atlasSize, dx*64.0/atlasSize, dy*64.0/atlasSize).rgb; }\n"
    "vec4 A(ivec2 p){ p=clamp(p,ivec2(0),ivec2(mapSize)-1); return texelFetch(mapA,p,0); }\n"
    "vec4 B(ivec2 p){ p=clamp(p,ivec2(0),ivec2(mapSize)-1); return texelFetch(mapB,p,0); }\n"
    "vec3 terrCol(vec4 a, vec4 b, vec2 wp, vec2 dx, vec2 dy){\n"
    "  int id=int(a.r*255.0+0.5);\n"
    "  vec2 w=wp;\n"
    "  if(id==6||id==7){ w+=vec2(sin(time*0.7+wp.y*0.6),cos(time*0.6+wp.x*0.5))*0.06+vec2(time*0.015,time*0.01); }\n"
    "  vec3 c=samp(id,w,dx,dy);\n"
    "  int ti=int(b.a*255.0+0.5); if(ti>0) c*=tints[ti];\n"
    "  if(id==6||id==7){ float s=vn(wp*3.0+vec2(time*0.4,time*0.3)); c+=vec3(0.12,0.16,0.18)*pow(s,6.0); }\n"
    "  return c; }\n"
    "float rockAt(ivec2 p){ return float(int(A(p).a*255.0+0.5)&1); }\n"
    "float rockCov(vec2 w){ vec2 q=w-0.5; ivec2 i=ivec2(floor(q)); vec2 f=q-floor(q);\n"
    "  vec2 n=vec2(vn(w*3.3+5.1),vn(w*3.3+9.7))-0.5; vec2 s=smoothstep(0.3,0.7,clamp(f+n*0.35,0.0,1.0));\n"
    "  return mix(mix(rockAt(i),rockAt(i+ivec2(1,0)),s.x),mix(rockAt(i+ivec2(0,1)),rockAt(i+ivec2(1,1)),s.x),s.y); }\n"
    "void main(){\n"
    "  vec2 wp=fragTexCoord*mapSize;\n"
    "  vec2 dx=dFdx(wp), dy=dFdy(wp);\n"
    "  ivec2 ip=ivec2(floor(wp));\n"
    "  vec2 q=wp-0.5; ivec2 i0=ivec2(floor(q)); vec2 f=q-floor(q);\n"
    "  vec2 nz=vec2(vn(wp*2.1),vn(wp*2.1+17.3))-0.5;\n"
    "  vec2 fe=clamp(f+nz*0.55,0.0,1.0);\n"
    "  vec2 s=smoothstep(0.2,0.8,fe);\n"
    "  vec4 a00=A(i0), a10=A(i0+ivec2(1,0)), a01=A(i0+ivec2(0,1)), a11=A(i0+ivec2(1,1));\n"
    "  vec4 b00=B(i0), b10=B(i0+ivec2(1,0)), b01=B(i0+ivec2(0,1)), b11=B(i0+ivec2(1,1));\n"
    "  float w00=(1.0-s.x)*(1.0-s.y), w10=s.x*(1.0-s.y), w01=(1.0-s.x)*s.y, w11=s.x*s.y;\n"
    "  vec4 ac=A(ip); vec4 bc=B(ip);\n"
    "  vec3 col;\n"
    "  int fl=int(ac.g*255.0+0.5);\n"
    "  if(fl>0){\n"
    "    col=samp(fl-1,wp,dx,dy);\n"
    "    int ft=int(bc.g*255.0+0.5); if(ft>0) col*=tints[ft];\n"
    "    vec2 e=fract(wp); float ed=min(min(e.x,1.0-e.x),min(e.y,1.0-e.y));\n"
    "    col*=mix(0.86,1.0,smoothstep(0.0,0.06,ed));\n"
    "  } else if(a00==a10&&a00==a01&&a00==a11&&b00.a==b10.a&&b00.a==b01.a&&b00.a==b11.a){\n"
    "    col=terrCol(a00,b00,wp,dx,dy);\n"
    "  } else {\n"
    "    col=terrCol(a00,b00,wp,dx,dy)*w00+terrCol(a10,b10,wp,dx,dy)*w10+terrCol(a01,b01,wp,dx,dy)*w01+terrCol(a11,b11,wp,dx,dy)*w11;\n"
    "  }\n"
    "  float rc=rockCov(wp);\n"
    "  int bits=int(ac.a*255.0+0.5);\n"
    "  if(rc>0.5){\n"
    "    float below=rockCov(wp+vec2(0.0,0.42));\n"
    "    int rt=int(ac.b*255.0+0.5)&7; int ore=(int(ac.b*255.0+0.5)>>3)&7;\n"
    "    if((bits&1)==0){ rt=int(b00.b*255.0+0.5)&7; }\n"
    "    vec3 rcK=samp(12,wp,dx,dy)*tints[rt>0?rt+2:3]*0.86;\n"
    "    if(ore>0 && (bits&1)!=0){ float o=vn(wp*5.5+vec2(float(ore)*3.1)); float o2=vn(wp*11.0); if(o>0.6&&o2>0.32) rcK=mix(rcK,oreCols[ore]*(0.8+0.45*o2),0.9); }\n"
    "    float hl=vn(wp*1.3);\n"
    "    if(below<0.5){\n"
    "      float face=smoothstep(0.5,0.12,below);\n"
    "      float streak=0.82+0.18*vn(vec2(wp.x*9.0,wp.y*1.2));\n"
    "      col=rcK*mix(0.62,0.40,face)*streak;\n"
    "      float lip=smoothstep(0.0,0.06,abs(below-0.5));\n"
    "      col*=mix(0.55,1.0,lip);\n"
    "    } else {\n"
    "      float edge=smoothstep(0.5,0.62,rc);\n"
    "      float above=rockCov(wp-vec2(0.0,0.12));\n"
    "      col=rcK*mix(0.3,1.0,edge)*(0.92+0.16*hl);\n"
    "      if(above<0.5) col*=1.12;\n"
    "    }\n"
    "  } else if(rc>0.2){\n"
    "    col*=1.0-(rc-0.2)*1.25;\n"
    "  }\n"
    "  float rb=rockCov(wp-vec2(0.0,0.55));\n"
    "  if(rc<=0.5 && rb>0.5) col*=0.72+0.28*smoothstep(0.5,1.0,fract(wp.y)+0.25);\n"
    "  float sn=b00.r*w00+b10.r*w10+b01.r*w01+b11.r*w11;\n"
    "  if(sn>0.01 && rc<=0.5 && fl==0){ float sa=smoothstep(0.05,0.55,sn+(vn(wp*4.0)-0.5)*0.3); col=mix(col,samp(13,wp,dx,dy),sa*0.95); }\n"
    "  else if(sn>0.01 && fl>0){ float sa=smoothstep(0.1,0.7,sn+(vn(wp*4.0)-0.5)*0.3); col=mix(col,samp(13,wp,dx,dy),sa*0.9); }\n"
    "  float g00=float((int(a00.a*255.0+0.5)>>1)&1), g10=float((int(a10.a*255.0+0.5)>>1)&1), g01=float((int(a01.a*255.0+0.5)>>1)&1), g11=float((int(a11.a*255.0+0.5)>>1)&1);\n"
    "  vec2 sf=smoothstep(0.15,0.85,clamp(f+nz*0.3,0.0,1.0));\n"
    "  float fg=g00*(1.0-sf.x)*(1.0-sf.y)+g10*sf.x*(1.0-sf.y)+g01*(1.0-sf.x)*sf.y+g11*sf.x*sf.y;\n"
    "  if(fg>0.0){ vec3 fc=vec3(0.075,0.075,0.085)*(0.9+0.2*vn(wp*0.7)); col=mix(col,fc,smoothstep(0.0,0.6,fg)); }\n"
    "  finalColor=vec4(col,1.0);\n"
    "}\n";

static int tt_of_terrain(int tr) {
    static const int m[TR_COUNT] = {TT_SOIL, TT_RICHSOIL, TT_GRAVEL, TT_SAND, TT_MARSH, TT_MUD, TT_SHALLOW, TT_DEEP, TT_ICE, TT_STONY, TT_ROUGHSTONE, TT_SMOOTHSTONE, TT_HARDPAN};
    return m[clampi(tr, 0, TR_COUNT - 1)];
}
static int tt_of_floor(int fl) {
    static const int m[FL_COUNT] = {0, TT_WOODFLOOR, TT_STRAW, TT_CONCRETE, TT_STEEL, TT_CARPET, TT_CARPET, TT_CARPET, TT_STONETILE, TT_FLAGSTONE, TT_STERILE, TT_BRIDGE, TT_SMOOTHSTONE};
    return m[clampi(fl, 0, FL_COUNT - 1)];
}

Color stuff_color(int st) { return st > 0 && st < ST_COUNT ? STUFF[st].col : (Color){210, 210, 210, 255}; }
Color item_tint(int def, int stuff) {
    if (def <= 0 || def >= IT_COUNT) return WHITE;
    if (!ITEMS[def].tint) return WHITE;
    int st = stuff ? stuff : ITEMS[def].stuff;
    if (def == IT_FLAKVEST || def == IT_FLAKHELM) return (Color){120, 128, 104, 255};
    return stuff_color(st);
}

void render_init(void) {
    Image a = LoadImageFromMemory(".png", res_atlas, (int)(res_atlas_end - res_atlas));
    ATLAS = LoadTextureFromImage(a);
    UnloadImage(a);
    GenTextureMipmaps(&ATLAS);
    SetTextureFilter(ATLAS, TEXTURE_FILTER_TRILINEAR);
    Image t = LoadImageFromMemory(".png", res_terrain, (int)(res_terrain_end - res_terrain));
    TERRTEX = LoadTextureFromImage(t);
    UnloadImage(t);
    GenTextureMipmaps(&TERRTEX);
    SetTextureFilter(TERRTEX, TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(TERRTEX, TEXTURE_WRAP_CLAMP);
    Image w = GenImageColor(1, 1, WHITE);
    WHITE1 = LoadTextureFromImage(w);
    UnloadImage(w);
    TERRAIN_SHADER = LoadShaderFromMemory(NULL, TERRAIN_FS);
    locMapA = GetShaderLocation(TERRAIN_SHADER, "mapA");
    locMapB = GetShaderLocation(TERRAIN_SHADER, "mapB");
    locTerr = GetShaderLocation(TERRAIN_SHADER, "terr");
    locMapSize = GetShaderLocation(TERRAIN_SHADER, "mapSize");
    locTime = GetShaderLocation(TERRAIN_SHADER, "time");
    locTints = GetShaderLocation(TERRAIN_SHADER, "tints");
    locTerrCells = GetShaderLocation(TERRAIN_SHADER, "terrCells");
    locAtlasSize = GetShaderLocation(TERRAIN_SHADER, "atlasSize");
    locOreCols = GetShaderLocation(TERRAIN_SHADER, "oreCols");
    (void)locRockCols;
}

static void ensure_map_tex(void) {
    if (mapW == G->W && mapH == G->H && MAPA.id) return;
    if (MAPA.id) {
        UnloadTexture(MAPA);
        UnloadTexture(MAPB);
        UnloadTexture(LIGHTTEX);
        UnloadImage(IMGA);
        UnloadImage(IMGB);
        UnloadImage(IMGL);
    }
    mapW = G->W;
    mapH = G->H;
    IMGA = GenImageColor(mapW, mapH, BLANK);
    IMGB = GenImageColor(mapW, mapH, BLANK);
    IMGL = GenImageColor(mapW, mapH, WHITE);
    MAPA = LoadTextureFromImage(IMGA);
    MAPB = LoadTextureFromImage(IMGB);
    LIGHTTEX = LoadTextureFromImage(IMGL);
    SetTextureFilter(MAPA, TEXTURE_FILTER_POINT);
    SetTextureFilter(MAPB, TEXTURE_FILTER_POINT);
    SetTextureFilter(LIGHTTEX, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(LIGHTTEX, TEXTURE_WRAP_CLAMP);
    texDirty = 1;
    lightFrame = 0;
}

static void upload_map(void) {
    Color *A = (Color *)IMGA.data, *B = (Color *)IMGB.data;
    int N = mapW * mapH;
    for (int t = 0; t < N; t++) {
        int tr = G->terrain[t];
        Color a, b;
        a.r = (unsigned char)tt_of_terrain(tr);
        int fl = G->floor[t];
        a.g = (unsigned char)(fl ? tt_of_floor(fl) + 1 : 0);
        a.b = (unsigned char)((G->rockType[t] & 7) | ((G->ore[t] & 7) << 3));
        a.a = (unsigned char)((G->rock[t] ? 1 : 0) | (G->fog[t] ? 2 : 0));
        b.r = G->snow[t];
        int ft = 0;
        if (fl == FL_TILE || fl == FL_FLAG) ft = G->floorStuff[t];
        else if (fl == FL_CARPET_RED) ft = 17;
        else if (fl == FL_CARPET_BLUE) ft = 18;
        else if (fl == FL_CARPET_GREEN) ft = 19;
        else if (fl == FL_SMOOTH) ft = stuff_for_rock(G->rockType[t]);
        b.g = (unsigned char)ft;
        b.b = (unsigned char)(G->rockType[t] & 7);
        int tint = 0;
        if (tr == TR_ROUGH || tr == TR_SMOOTH) tint = stuff_for_rock(G->rockType[t]);
        b.a = (unsigned char)tint;
        A[t] = a;
        B[t] = b;
    }
    UpdateTexture(MAPA, IMGA.data);
    UpdateTexture(MAPB, IMGB.data);
    texDirty = 0;
}

static Color ambient_color(void) {
    float s = SKYGLOW;
    Color night = {74, 80, 128, 255};
    if (G->cond[CD_AURORA] > 0) night = (Color){80, 120, 130, 255};
    float r = lerpf(night.r, 255, s), g = lerpf(night.g, 255, s), b = lerpf(night.b, 255, s);
    float hr = (float)(G->tick % TICKS_DAY) / TICKS_HOUR;
    float dusk = 0;
    if (hr > 4.5f && hr < 7.5f) dusk = 1 - fabsf(hr - 6) / 1.5f;
    if (hr > 16.5f && hr < 19.5f) dusk = 1 - fabsf(hr - 18) / 1.5f;
    dusk = clampf(dusk, 0, 1) * 0.5f;
    r = lerpf(r, 255, dusk * 0.3f);
    g = lerpf(g, 196, dusk);
    b = lerpf(b, 150, dusk);
    if (G->cond[CD_ECLIPSE] > 0) { r *= 0.85f; g *= 0.85f; b *= 0.9f; }
    if (G->cond[CD_ASH] > 0) { r *= 0.92f; g *= 0.9f; b *= 0.85f; }
    return (Color){(unsigned char)clampf(r, 0, 255), (unsigned char)clampf(g, 0, 255), (unsigned char)clampf(b, 0, 255), 255};
}

static void upload_light(void) {
    Color amb = ambient_color();
    Color *L = (Color *)IMGL.data;
    int N = mapW * mapH;
    Color indoor = {(unsigned char)(amb.r * 0.52f + 24), (unsigned char)(amb.g * 0.52f + 24), (unsigned char)(amb.b * 0.52f + 34), 255};
    Color under = {(unsigned char)(amb.r * 0.36f + 18), (unsigned char)(amb.g * 0.36f + 18), (unsigned char)(amb.b * 0.36f + 26), 255};
    for (int t = 0; t < N; t++) {
        float g = GLOW[t];
        int rf = G->roof[t];
        Color c = !rf ? amb : rf == ROOF_THICK ? under : indoor;
        if (g > 0.01f) {
            float lr = 255 * g, lg = 236 * g, lb = 200 * g;
            if (lr > c.r) c.r = (unsigned char)lr;
            if (lg > c.g) c.g = (unsigned char)lg;
            if (lb > c.b) c.b = (unsigned char)lb;
        }
        L[t] = c;
    }
    UpdateTexture(LIGHTTEX, IMGL.data);
}

void render_sprite(int spr, float x, float y, float w, float h, float rot, Color tint, int flip) {
    if (spr < 0 || spr >= SP_COUNT) return;
    const unsigned short *r = SPR[spr];
    int vflip = h < 0;
    if (vflip) h = -h;
    Rectangle src = {r[0], r[1], flip ? -(float)r[2] : (float)r[2], vflip ? -(float)r[3] : (float)r[3]};
    Rectangle dst = {x, y, w, h};
    DrawTexturePro(ATLAS, src, dst, (Vector2){w * 0.5f, h * 0.5f}, rot, tint);
}

void render_sprite_fit(int spr, Rectangle rc, Color tint) {
    if (spr < 0 || spr >= SP_COUNT) return;
    const unsigned short *r = SPR[spr];
    float sw = r[2], sh = r[3];
    float sc = fminf(rc.width / sw, rc.height / sh);
    float w = sw * sc, h = sh * sc;
    DrawTexturePro(ATLAS, (Rectangle){r[0], r[1], sw, sh}, (Rectangle){rc.x + (rc.width - w) * 0.5f, rc.y + (rc.height - h) * 0.5f, w, h}, (Vector2){0, 0}, 0, tint);
}

static float spr_w(int spr) { return SPR[spr][2] / 64.0f; }
static float spr_h(int spr) { return SPR[spr][3] / 64.0f; }

static int item_sprite(int def, int stuff) {
    (void)stuff;
    if (def <= 0 || def >= IT_COUNT) return SP_fx_white;
    return ITEMS[def].spr;
}

void render_item_icon(int def, int stuff, Rectangle r) {
    if (def == IT_CORPSE) { render_sprite_fit(SP_ic_skull, r, (Color){200, 200, 200, 255}); return; }
    render_sprite_fit(item_sprite(def, stuff), r, item_tint(def, stuff));
}

static int view_of(int dir, int *flip) {
    *flip = dir == 3;
    return dir == 3 ? 1 : dir;
}

void render_pawn(const Pawn *p, float x, float y, float scale, int dir, int portrait, Color tint) {
    int flip;
    int v = view_of(dir, &flip);
    if (p->kind == KND_ANIMAL) {
        const SpeciesDef *S = &SPECIES[p->species];
        float s = S->scale * scale;
        if (p->age < 1) s *= 0.7f;
        if (!portrait) render_sprite(SP_fx_shadow, x, y + s * 0.3f, s * 0.6f, s * 0.22f, 0, (Color){255, 255, 255, 150}, 0);
        render_sprite(S->spr + v, x, y - s * 0.05f, s * 1.3f, s * 1.3f, 0, tint, flip);
        return;
    }
    if (p->kind == KND_MECH) {
        const SpeciesDef *S = &MECHS[p->species];
        float s = S->scale * scale;
        if (!portrait) render_sprite(SP_fx_shadow, x, y + s * 0.3f, s * 0.5f, s * 0.18f, 0, (Color){255, 255, 255, 150}, 0);
        render_sprite(S->spr + v, x, y - s * 0.12f, s, s, 0, tint, flip);
        return;
    }
    float s = 1.5f * scale;
    Color skin = p->skin;
    skin.r = (unsigned char)(skin.r * tint.r / 255);
    skin.g = (unsigned char)(skin.g * tint.g / 255);
    skin.b = (unsigned char)(skin.b * tint.b / 255);
    skin.a = tint.a;
    if (!portrait) render_sprite(SP_fx_shadow, x, y + s * 0.26f, s * 0.42f, s * 0.13f, 0, (Color){255, 255, 255, (unsigned char)(130 * tint.a / 255)}, 0);
    int w = p->weapon >= 0 ? G->items[p->weapon].def : 0;
    int showW = !portrait && w && (p->drafted || p->job.type == JB_ATTACK || p->job.type == JB_HUNT || p->aimT > 0 || p->burst > 0 || p->faction != FAC_PLAYER || p->mental == MS_BERSERK) && !p->downed;
    float ang = 0;
    if (showW) {
        int tg = p->target >= 0 ? p->target : (p->job.type == JB_ATTACK ? p->job.thA : -1);
        if (tg >= 0 && G->pawns[tg].used && (p->aimT > 0 || p->burst > 0 || p->cooldown > 0) && !WEAPONS[w].melee) ang = atan2f(G->pawns[tg].fy - p->fy, G->pawns[tg].fx - p->fx) * RAD2DEG;
        else ang = dir == 0 ? 70 : dir == 1 ? 15 : dir == 2 ? -100 : 165;
    }
    float bob = 0;
    if (p->moveT > 0 && !portrait) bob = fabsf(sinf((p->moveT / fmaxf(1, p->moveTotal)) * PI)) * 0.025f;
    float by = y - bob - (p->recoil > 0 ? 0 : 0);
    if (showW && v == 2) {
        float rad = ang * DEG2RAD;
        float ws = spr_w(WEAPONS[w].spr) * 0.8f * scale, wh = spr_h(WEAPONS[w].spr) * 0.8f * scale;
        int fl = fabsf(ang) > 90;
        render_sprite(WEAPONS[w].spr, x + cosf(rad) * 0.25f * scale, by + 0.05f * scale + sinf(rad) * 0.2f * scale, ws, fl ? -wh : wh, ang, tint, 0);
    }
    render_sprite(SPG_BODY + p->body * 3 + v, x, by, s, s, 0, skin, flip);
    static const int order[] = {AP_SKIN, AP_MIDDLE, AP_OUTER};
    for (int k = 0; k < 3; k++) {
        int a = p->apparel[order[k]];
        if (a < 0) continue;
        const Item *it = &G->items[a];
        int base = APPAREL[it->def].sprBase;
        if (base < 0) continue;
        Color c = item_tint(it->def, it->stuff);
        c.r = (unsigned char)(c.r * tint.r / 255);
        c.g = (unsigned char)(c.g * tint.g / 255);
        c.b = (unsigned char)(c.b * tint.b / 255);
        c.a = tint.a;
        render_sprite(SPG_APPAREL + (base * 5 + p->body) * 3 + v, x, by, s, s, 0, c, flip);
    }
    float hx = x, hy = by;
    if (p->body == 4) hy -= 0.03f * scale;
    render_sprite(SPG_HEAD + p->head * 3 + v, hx, hy, s, s, 0, skin, flip);
    int hat = p->apparel[AP_HEAD] >= 0 ? APPAREL[G->items[p->apparel[AP_HEAD]].def].hat : -1;
    Color hc = p->hairc;
    hc.r = (unsigned char)(hc.r * tint.r / 255);
    hc.g = (unsigned char)(hc.g * tint.g / 255);
    hc.b = (unsigned char)(hc.b * tint.b / 255);
    hc.a = tint.a;
    float hw = 1.0f;
    static const float headRx[6] = {15.5f, 17.2f, 13.8f, 14.0f, 16.5f, 15.5f};
    hw = headRx[p->head] / 15.5f;
    if (hat < 0 || hat == 1) render_sprite(SPG_HAIR + p->hair * 3 + v, hx, hy, s * hw, s, 0, hc, flip);
    if (hat >= 0) {
        const Item *it = &G->items[p->apparel[AP_HEAD]];
        Color c = item_tint(it->def, it->stuff);
        c.r = (unsigned char)(c.r * tint.r / 255);
        c.g = (unsigned char)(c.g * tint.g / 255);
        c.b = (unsigned char)(c.b * tint.b / 255);
        c.a = tint.a;
        render_sprite(SPG_HAT + hat * 3 + v, hx, hy, s * fmaxf(hw, 1.0f), s, 0, c, flip);
    }
    if (showW && v != 2) {
        float rad = ang * DEG2RAD;
        float ws = spr_w(WEAPONS[w].spr) * 0.8f * scale, wh = spr_h(WEAPONS[w].spr) * 0.8f * scale;
        int fl = fabsf(ang) > 90;
        float rc = p->recoil > 0 ? p->recoil * 0.06f : 0;
        render_sprite(WEAPONS[w].spr, x + cosf(rad) * (0.28f - rc) * scale, by + 0.08f * scale + sinf(rad) * (0.2f - rc) * scale, ws, fl ? -wh : wh, ang, tint, 0);
    }
}

void render_portrait(const Pawn *p, Rectangle r) {
    BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height);
    float sc = r.height / 64.0f / 1.5f * 1.6f;
    Camera2D c = {0};
    c.zoom = 64.0f * sc;
    c.target = (Vector2){0, 0};
    c.offset = (Vector2){r.x + r.width * 0.5f, r.y + r.height * 0.78f};
    BeginMode2D(c);
    if (p->kind == KND_HUMAN) render_pawn(p, 0, 0, 1.0f, 0, 1, WHITE);
    else {
        c.zoom = r.height / (p->kind == KND_ANIMAL ? SPECIES[p->species].scale : MECHS[p->species].scale) * 0.95f;
        EndMode2D();
        c.offset = (Vector2){r.x + r.width * 0.5f, r.y + r.height * 0.5f};
        BeginMode2D(c);
        render_pawn(p, 0, 0, 1.0f, 0, 1, WHITE);
    }
    EndMode2D();
    EndScissorMode();
}

void render_bld_icon(int def, int stuff, Rectangle r) {
    const BldDef *d = &BLDS[def];
    Color tint = (d->flags & BF_STUFF) ? stuff_color(stuff ? stuff : ST_WOOD) : WHITE;
    if (def == BD_WALL) { render_sprite_fit(SPG_WALL + 0, r, tint); return; }
    if (def == BD_SANDBAGS) { render_sprite_fit(SPG_SANDBAG + 0, r, WHITE); return; }
    if (def == BD_CONDUIT) {
        DrawRectangleRec((Rectangle){r.x + r.width * 0.42f, r.y + r.height * 0.1f, r.width * 0.16f, r.height * 0.8f}, (Color){60, 60, 66, 255});
        DrawRectangleRec((Rectangle){r.x + r.width * 0.1f, r.y + r.height * 0.42f, r.width * 0.8f, r.height * 0.16f}, (Color){60, 60, 66, 255});
        return;
    }
    if (def == BD_DOOR || def == BD_AUTODOOR) {
        render_sprite_fit(d->spr, (Rectangle){r.x, r.y + r.height * 0.3f, r.width * 0.5f, r.height * 0.4f}, tint);
        render_sprite_fit(d->spr, (Rectangle){r.x + r.width * 0.5f, r.y + r.height * 0.3f, r.width * 0.5f, r.height * 0.4f}, tint);
        return;
    }
    if (def == BD_GRAVE) { render_sprite_fit(SP_grave, r, WHITE); return; }
    render_sprite_fit(d->spr, r, tint);
    if (d->spr2 && (d->flags & BF_BED)) render_sprite_fit(d->spr2, r, def == BD_HBED ? (Color){200, 220, 240, 255} : BED_COLORS[1]);
    if (def == BD_PLANTPOT) render_sprite_fit(d->spr2, r, WHITE);
    if (def == BD_TURRET) render_sprite_fit(d->spr2, r, WHITE);
}

void mote_add(int kind, float x, float y, const char *text, Color c) {
    for (int i = 0; i < MAXMOTE; i++) {
        Mote *m = &MOTES[i];
        if (m->life > 0) continue;
        memset(m, 0, sizeof *m);
        m->kind = kind;
        m->x = x;
        m->y = y;
        m->col = c;
        m->t = 0;
        switch (kind) {
        case 0: case 4: m->life = 1.6f; m->vy = -0.5f; if (text) str_copy(m->text, text, 24); break;
        case 1: m->life = 2.5f; m->vy = -0.3f; m->vx = rnd_range(-0.1f, 0.1f); m->size = 0.4f; break;
        case 2: m->life = 0.9f; m->vx = rnd_range(-0.4f, 0.4f); m->vy = rnd_range(-0.5f, -0.1f); m->size = rnd_range(0.25f, 0.45f); break;
        case 3: m->life = 0.4f; m->vx = rnd_range(-2, 2); m->vy = rnd_range(-2, 1); m->size = 0.08f; break;
        case 5: m->life = 0.08f; m->size = 0.6f; break;
        case 6: m->life = 0.6f; m->size = 0.5f; break;
        case 7: m->life = 0.8f; m->vx = rnd_range(-0.8f, 0.8f); m->vy = -1.0f; m->size = 0.2f; break;
        case 8: m->life = 0.8f; m->size = 0.5f; break;
        case 9: m->life = 0.35f; m->size = 1; flashT = 0.6f; break;
        default: m->life = 1; break;
        }
        return;
    }
}

void mote_tick(float dt) {
    for (int i = 0; i < MAXMOTE; i++) {
        Mote *m = &MOTES[i];
        if (m->life <= 0) continue;
        m->t += dt;
        m->x += m->vx * dt;
        m->y += m->vy * dt;
        if (m->kind == 7) m->vy += 3 * dt;
        if (m->t >= m->life) m->life = 0;
    }
}

static void draw_motes(void) {
    for (int i = 0; i < MAXMOTE; i++) {
        Mote *m = &MOTES[i];
        if (m->life <= 0 || m->kind == 0 || m->kind == 4) continue;
        float f = m->t / m->life;
        Color c = m->col;
        switch (m->kind) {
        case 1:
            c.a = (unsigned char)(c.a * (1 - f) * 0.7f);
            render_sprite(SP_fx_smoke, m->x, m->y, m->size * (1 + f * 2), m->size * (1 + f * 2), 0, c, 0);
            break;
        case 2:
            c.a = (unsigned char)(c.a * (1 - f));
            render_sprite(SP_fx_smoke, m->x, m->y, m->size * (1 + f), m->size * (1 + f), 0, c, 0);
            break;
        case 3:
            DrawCircleV((Vector2){m->x, m->y}, m->size, (Color){255, 210, 120, (unsigned char)(255 * (1 - f))});
            break;
        case 5:
            BeginBlendMode(BLEND_ADDITIVE);
            render_sprite(SP_fx_glow, m->x, m->y, 0.8f, 0.8f, 0, (Color){255, 200, 120, 200}, 0);
            EndBlendMode();
            break;
        case 6: {
            float s = m->size + f * 4.5f;
            c = (Color){255, 255, 255, (unsigned char)(255 * (1 - f))};
            BeginBlendMode(BLEND_ADDITIVE);
            render_sprite(SP_fx_burst, m->x, m->y, s, s, 0, c, 0);
            EndBlendMode();
            break;
        }
        case 7:
            DrawCircleV((Vector2){m->x, m->y}, 0.1f, (Color){170, 170, 175, 255});
            break;
        case 8: {
            float s = 0.5f + f * 3;
            render_sprite(SP_fx_smoke, m->x, m->y, s, s, 0, (Color){200, 190, 170, (unsigned char)(200 * (1 - f))}, 0);
            break;
        }
        case 9:
            BeginBlendMode(BLEND_ADDITIVE);
            render_sprite(SP_fx_lightning, m->x, m->y - 2, 1.0f, 4.0f, 0, (Color){230, 240, 255, (unsigned char)(255 * (1 - f))}, 0);
            render_sprite(SP_fx_glow, m->x, m->y, 3, 3, 0, (Color){200, 220, 255, (unsigned char)(200 * (1 - f))}, 0);
            EndBlendMode();
            break;
        }
    }
}

static void draw_text_motes(Camera2D cam) {
    for (int i = 0; i < MAXMOTE; i++) {
        Mote *m = &MOTES[i];
        if (m->life <= 0 || (m->kind != 0 && m->kind != 4)) continue;
        float f = m->t / m->life;
        Vector2 sp = GetWorldToScreen2D((Vector2){m->x, m->y}, cam);
        Color c = m->col;
        c.a = (unsigned char)(255 * (1 - f * f));
        float sz = 14 * UIS;
        float w = ui_text_w(m->text, sz);
        ui_text_b(m->text, sp.x - w * 0.5f + 1, sp.y + 1, sz, (Color){0, 0, 0, (unsigned char)(c.a * 0.7f)});
        ui_text_b(m->text, sp.x - w * 0.5f, sp.y, sz, c);
    }
}

static int is_low_bld(int def) {
    switch (def) {
    case BD_BED: case BD_DBED: case BD_HBED: case BD_STOOL: case BD_CHAIR: case BD_ARMCHAIR: case BD_TABLE12: case BD_TABLE22: case BD_TABLE24:
    case BD_SHELF: case BD_SPIKETRAP: case BD_GRAVE: case BD_HYDROPONICS: case BD_HORSESHOES: case BD_BUTCHERSPOT: case BD_CRAFTSPOT:
    case BD_SOLAR: case BD_ENDTABLE: case BD_CAMPFIRE:
        return 1;
    }
    return 0;
}

static unsigned hash_t(int t) {
    unsigned h = (unsigned)t * 2654435761u;
    h ^= h >> 15;
    return h;
}

static void draw_fire_at(float x, float y, float s, int seed) {
    int fr = ((int)(realTime * 12) + seed) & 3;
    render_sprite(SP_fx_fire_0 + fr, x, y - s * 0.35f, s, s * 1.25f, 0, WHITE, (seed & 1));
}

static int wallish(int t) {
    if (t < 0 || t >= G->W * G->H) return 0;
    if (G->rock[t]) return 1;
    int b = G->bldAt[t] - 1;
    return b >= 0 && (BLDS[G->blds[b].def].flags & BF_WALL) ? 1 : 0;
}

static void draw_bld(int bi, int ghostPass) {
    Bld *b = &G->blds[bi];
    const BldDef *d = &BLDS[b->def];
    if (G->fog[IDX(b->x, b->y)]) return;
    float cx = b->x + b->w * 0.5f, cy = b->y + b->h * 0.5f;
    Color tint = (d->flags & BF_STUFF) && b->stuff ? stuff_color(b->stuff) : WHITE;
    int bp = b->state == BS_BLUEPRINT, fr = b->state == BS_FRAME;
    if (bp) tint = (Color){90, 170, 255, 150};
    else if (fr) {
        float k = 0.45f + 0.4f * clampf(b->work / fmaxf(1, b->total), 0, 1);
        tint = (Color){(unsigned char)(tint.r * k + 60), (unsigned char)(tint.g * k + 60), (unsigned char)(tint.b * k + 70), 220};
    }
    (void)ghostPass;
    float rot = b->rot * 90.0f;
    float dw = d->w, dh = d->h;
    switch (b->def) {
    case BD_WALL:
    case BD_SANDBAGS: {
        int m = bld_link_mask(IDX(b->x, b->y), b->def);
        int base = b->def == BD_WALL ? SPG_WALL : SPG_SANDBAG;
        Color c = b->def == BD_SANDBAGS ? (bp ? tint : WHITE) : tint;
        render_sprite(base + m, cx, cy, 1.0f, 1.0f, 0, c, 0);
        break;
    }
    case BD_DOOR:
    case BD_AUTODOOR: {
        int t = IDX(b->x, b->y);
        int vert = b->y > 0 && b->y < G->H - 1 && wallish(t - G->W) + wallish(t + G->W) > wallish(t - 1) + wallish(t + 1);
        float o = clampf(b->open, 0, 1) * 0.46f;
        Color fc = tint;
        Color dk = {(unsigned char)(fc.r * 0.45f), (unsigned char)(fc.g * 0.45f), (unsigned char)(fc.b * 0.45f), fc.a};
        if (vert) {
            if (!bp) DrawRectangleRec((Rectangle){b->x + 0.36f, b->y + 0.02f, 0.28f, 0.96f}, (Color){20, 18, 16, (unsigned char)(120 * fc.a / 255)});
            render_sprite(d->spr, cx, b->y + 0.26f - o, 0.52f, 0.42f, 90, fc, 0);
            render_sprite(d->spr, cx, b->y + 0.74f + o, 0.52f, 0.42f, 270, fc, 0);
            if (!bp) {
                DrawRectangleRec((Rectangle){b->x + 0.24f, b->y - 0.02f, 0.52f, 0.08f}, dk);
                DrawRectangleRec((Rectangle){b->x + 0.24f, b->y + 0.94f, 0.52f, 0.08f}, dk);
            }
        } else {
            if (!bp) DrawRectangleRec((Rectangle){b->x + 0.02f, b->y + 0.36f, 0.96f, 0.28f}, (Color){20, 18, 16, (unsigned char)(120 * fc.a / 255)});
            render_sprite(d->spr, b->x + 0.26f - o, cy, 0.52f, 0.42f, 0, fc, 0);
            render_sprite(d->spr, b->x + 0.74f + o, cy, 0.52f, 0.42f, 180, fc, 0);
            if (!bp) {
                DrawRectangleRec((Rectangle){b->x - 0.02f, b->y + 0.22f, 0.08f, 0.56f}, dk);
                DrawRectangleRec((Rectangle){b->x + 0.94f, b->y + 0.22f, 0.08f, 0.56f}, dk);
            }
        }
        break;
    }
    case BD_CONDUIT:
        break;
    case BD_GRAVE:
        render_sprite(b->contents >= 0 ? SP_grave : SP_grave_open, cx, cy, dw, dh, rot, bp ? tint : WHITE, 0);
        break;
    case BD_TURBINE: {
        render_sprite(d->spr, cx, cy, 1, 1, 0, tint, 0);
        if (!bp) {
            float ph = b->anim;
            float sc = fabsf(cosf(ph));
            render_sprite(d->spr2, cx, cy - 0.1f, 5.0f * fmaxf(sc, 0.06f), 0.3f, rot, (Color){255, 255, 255, 235}, 0);
        }
        break;
    }
    case BD_TURRET:
        render_sprite(d->spr, cx, cy, 1, 1, 0, tint, 0);
        if (!bp) render_sprite(d->spr2, cx, cy - 0.05f, 1, 1, b->angle * RAD2DEG, tint, 0);
        break;
    case BD_SCULPT_S:
    case BD_SCULPT_L: {
        Color c = bp ? tint : stuff_color(b->stuff);
        render_sprite(d->spr, cx, cy - 0.1f, dw, dh, 0, c, 0);
        break;
    }
    case BD_HYDROPONICS:
        render_sprite(d->spr, cx, cy, dw, dh, rot, tint, 0);
        break;
    default:
        if (d->spr) {
            float sw = spr_w(d->spr), sh = spr_h(d->spr);
            render_sprite(d->spr, cx, cy, sw, sh, rot, tint, 0);
        }
        if (b->def == BD_PLANTPOT && !bp) render_sprite(d->spr2, cx, cy - 0.1f, 1, 1, 0, WHITE, 0);
        break;
    }
    if (d->flags & BF_BED) {
        for (int s = 0; s < (b->def == BD_DBED ? 2 : 1) && !bp && !fr; s++) {
            int st = -1;
            {
                float lcx = (d->w - 1) * 0.5f, lcy = (d->h - 1) * 0.5f;
                float dx = s - lcx, dy = 0 - lcy;
                for (int r = 0; r < b->rot; r++) { float tt = dx; dx = -dy; dy = tt; }
                float ncx = (b->w - 1) * 0.5f, ncy = (b->h - 1) * 0.5f;
                st = IDX(b->x + (int)lroundf(ncx + dx), b->y + (int)lroundf(ncy + dy));
            }
            for (int pi = 0; pi < MAXPAWN; pi++) {
                Pawn *p = &G->pawns[pi];
                if (!p->used || p->dead || p->carried || pawn_tile(p) != st) continue;
                if (!(p->job.type == JB_SLEEP && p->job.stage >= 1) && p->job.type != JB_LAYDOWN && !p->downed) continue;
                float rad = rot * DEG2RAD;
                float ox = -sinf(rad) * -0.18f, oy = cosf(rad) * -0.18f;
                if (p->kind == KND_HUMAN) render_pawn(p, TX(st) + 0.5f + ox, TY(st) + 0.5f + oy + 0.25f, 0.9f, 0, 1, WHITE);
                else render_pawn(p, TX(st) + 0.5f, TY(st) + 0.5f, 0.8f, 0, 1, WHITE);
            }
        }
        if (d->spr2) {
            Color bc = bp ? tint : (b->medical ? (Color){200, 222, 240, 255} : BED_COLORS[b->color & 7]);
            if (fr) bc = tint;
            render_sprite(d->spr2, cx, cy, spr_w(d->spr2), spr_h(d->spr2), rot, bc, 0);
        }
    }
    if (bp || fr) {
        if (fr && b->work > 0) {
            float pr = clampf(b->work / fmaxf(1, b->total), 0, 1);
            DrawRectangleRec((Rectangle){cx - 0.4f, b->y + b->h - 0.18f, 0.8f, 0.1f}, (Color){20, 20, 20, 200});
            DrawRectangleRec((Rectangle){cx - 0.4f, b->y + b->h - 0.18f, 0.8f * pr, 0.1f}, (Color){230, 200, 90, 230});
        }
        return;
    }
    if ((d->flags & BF_FUEL) && b->fuel > 0) {
        if (b->def == BD_CAMPFIRE) draw_fire_at(cx, cy + 0.05f, 0.75f, bi);
        else if (b->def == BD_TORCH) draw_fire_at(cx, cy - 0.35f, 0.38f, bi);
        else if ((b->def == BD_STOVE_FUEL || b->def == BD_SMITHY) && b->anim > 0) {
            BeginBlendMode(BLEND_ADDITIVE);
            render_sprite(SP_fx_glow, cx, cy, 1.4f, 1.0f, 0, (Color){255, 140, 60, 120}, 0);
            EndBlendMode();
        }
    }
    if (b->def == BD_BATTERY) {
        float fr2 = clampf(b->stored / 600.0f, 0, 1);
        float bx = cx - 0.18f, byy = cy + (b->rot & 1 ? 0 : 0.45f);
        if (b->rot & 1) {
            DrawRectangleRec((Rectangle){cx - 0.7f, cy + 0.2f, 1.4f, 0.12f}, (Color){30, 30, 30, 220});
            DrawRectangleRec((Rectangle){cx - 0.7f, cy + 0.2f, 1.4f * fr2, 0.12f}, (Color){120, 220, 120, 255});
        } else {
            DrawRectangleRec((Rectangle){bx, cy - 0.6f, 0.36f, 1.15f}, (Color){30, 30, 30, 200});
            DrawRectangleRec((Rectangle){bx, cy - 0.6f + 1.15f * (1 - fr2), 0.36f, 1.15f * fr2}, (Color){120, 220, 120, 230});
            (void)byy;
        }
    }
    if ((d->flags & BF_POWERUSE) && !b->powered && b->powerOn && ((int)(realTime * 2) & 1)) render_sprite(SP_ic_nopower, cx, cy - 0.2f, 0.45f, 0.45f, 0, (Color){255, 255, 255, 220}, 0);
    if ((d->flags & BF_FUEL) && b->fuel <= 0 && b->def != BD_PCOOLER && ((int)(realTime * 2) & 1)) render_sprite(SP_ic_fuel, cx, cy - 0.2f, 0.4f, 0.4f, 0, (Color){255, 255, 255, 200}, 0);
    if (b->decon) render_sprite(SP_ic_deconstruct, cx, cy, 0.5f, 0.5f, 0, (Color){255, 255, 255, 210}, 0);
    if (b->hp < b->hpMax * 0.98f && b->faction == FAC_PLAYER) {
        float pr = clampf(b->hp / b->hpMax, 0, 1);
        DrawRectangleRec((Rectangle){cx - 0.35f, b->y + b->h - 0.12f, 0.7f, 0.07f}, (Color){20, 20, 20, 180});
        DrawRectangleRec((Rectangle){cx - 0.35f, b->y + b->h - 0.12f, 0.7f * pr, 0.07f}, (Color){220, 80, 70, 220});
    }
}

static void draw_plant(int t, int lowPass) {
    int p = G->plant[t];
    const PlantDef *P = &PLANTS[p];
    int tall = P->kind == PK_TREE || (P->kind == PK_CACTUS && p == PL_SAGUARO);
    if (tall == lowPass) return;
    unsigned h = hash_t(t);
    float g = clampf(G->growth[t], 0.05f, 1);
    int spr = P->sprs[h % 3];
    if (P->kind == PK_CROP) {
        if (g < 0.25f) spr = P->sprs[1];
        else if (g < 0.55f) spr = P->sprs[2];
        else spr = P->sprs[0];
    } else if (p == PL_BERRY) spr = g >= 0.95f ? P->sprs[0] : P->sprs[1];
    else if (P->kind == PK_TREE && P->leafless && season_temp(G->tick - (G->tick % TICKS_DAY) + TICKS_DAY / 2) < 2) spr = P->sprs[1];
    else if (P->kind == PK_TREE) spr = P->sprs[0];
    float sw = spr_w(spr), sh = spr_h(spr);
    float gs = P->kind == PK_CROP ? (0.35f + 0.65f * g) : (0.3f + 0.7f * g);
    float sc = gs * (tall ? 1.0f : P->scale);
    float ox = ((int)(h >> 8) % 100 / 100.0f - 0.5f) * (tall ? 0.2f : 0.3f);
    float x = TX(t) + 0.5f + ox, y = TY(t) + (tall ? 0.85f : 0.92f);
    Color tint = WHITE;
    if (G->plantFlags[t] & PF_BLIGHT) tint = (Color){170, 140, 90, 255};
    else if (G->plantFlags[t] & PF_DYING) tint = (Color){210, 190, 130, 255};
    if (G->snow[t] > 120 && !tall) tint = (Color){(unsigned char)(tint.r * 0.9f + 25), (unsigned char)(tint.g * 0.9f + 25), (unsigned char)(tint.b * 0.9f + 30), 255};
    int flip = (h >> 4) & 1;
    if (tall) render_sprite(SP_fx_shadow, x, y - 0.05f, 1.1f * sc, 0.35f * sc, 0, (Color){255, 255, 255, 120}, 0);
    render_sprite(spr, x, y - sh * sc * 0.5f, sw * sc, sh * sc, 0, tint, flip);
    if (G->plantFlags[t] & PF_CUT) render_sprite(P->kind == PK_TREE ? SP_ic_chop : SP_ic_cut, TX(t) + 0.5f, TY(t) + 0.5f, 0.45f, 0.45f, 0, (Color){255, 255, 255, 220}, 0);
    else if (G->plantFlags[t] & PF_HARVEST) render_sprite(SP_ic_harvest, TX(t) + 0.5f, TY(t) + 0.5f, 0.45f, 0.45f, 0, (Color){255, 255, 255, 220}, 0);
}

static void draw_item(int i) {
    Item *it = &G->items[i];
    int t = it->tile;
    float x = TX(t) + 0.5f, y = TY(t) + 0.5f;
    if (it->def == IT_CORPSE) {
        if (it->corpse < 0) return;
        const Pawn *p = &G->pawns[it->corpse];
        float rot = it->rot;
        Color c = rot > 10 * TICKS_DAY ? (Color){170, 160, 140, 255} : rot > 2.5f * TICKS_DAY ? (Color){170, 190, 150, 255} : (Color){230, 220, 220, 255};
        rlPushMatrix();
        rlTranslatef(x, y, 0);
        rlRotatef(90, 0, 0, 1);
        render_pawn(p, 0, 0, 0.85f, 1, 1, c);
        rlPopMatrix();
        return;
    }
    int cat = ITEMS[it->def].cat;
    if (cat == IC_APPAREL) {
        Color c = item_tint(it->def, it->stuff);
        render_sprite(ITEMS[it->def].spr, x, y - 0.05f, 1.15f, 1.15f, 0, c, 0);
    } else if (cat == IC_RANGED || cat == IC_MELEE) {
        int s = ITEMS[it->def].spr;
        float w = spr_w(s), h = spr_h(s);
        float k = 0.95f / fmaxf(w, 0.6f);
        render_sprite(s, x, y, w * k, h * k, -20, WHITE, 0);
    } else {
        Color c = item_tint(it->def, it->stuff);
        float sz = cat == IC_CHUNK ? 0.95f : 0.9f;
        if (cat == IC_ART) sz = 1.0f;
        render_sprite(ITEMS[it->def].spr, x, y, sz, sz, 0, c, 0);
    }
    if (it->forbidden) render_sprite(SP_ic_forbid, x + 0.28f, y - 0.28f, 0.32f, 0.32f, 0, WHITE, 0);
}

void render_world(Camera2D cam) {
    ensure_map_tex();
    if (texDirty) upload_map();
    static float lastSky = -1;
    if (++lightFrame % 6 == 1 || lightDirty || fabsf(lastSky - SKYGLOW) > 0.01f) { upload_light(); lastSky = SKYGLOW; }
    float tsec = realTime;
    BeginMode2D(cam);
    BeginShaderMode(TERRAIN_SHADER);
    float ms[2] = {(float)G->W, (float)G->H};
    SetShaderValue(TERRAIN_SHADER, locMapSize, ms, SHADER_UNIFORM_VEC2);
    SetShaderValue(TERRAIN_SHADER, locTime, &tsec, SHADER_UNIFORM_FLOAT);
    float tc[4] = {TERR_COLS, TERR_ROWS, TERR_CELL, TERR_PAD};
    SetShaderValue(TERRAIN_SHADER, locTerrCells, tc, SHADER_UNIFORM_VEC4);
    float as[2] = {(float)TERRTEX.width, (float)TERRTEX.height};
    SetShaderValue(TERRAIN_SHADER, locAtlasSize, as, SHADER_UNIFORM_VEC2);
    float tints[24 * 3];
    for (int i = 0; i < 24; i++) {
        Color c = i > 0 && i < ST_COUNT ? STUFF[i].col : (Color){255, 255, 255, 255};
        if (i == 17) c = (Color){190, 70, 64, 255};
        if (i == 18) c = (Color){70, 96, 170, 255};
        if (i == 19) c = (Color){76, 130, 80, 255};
        float k = 1.0f / 200.0f;
        if (i >= 17) k = 1.0f / 190.0f;
        tints[i * 3] = c.r * k;
        tints[i * 3 + 1] = c.g * k;
        tints[i * 3 + 2] = c.b * k;
        if (i == 0) tints[0] = tints[1] = tints[2] = 1;
    }
    SetShaderValueV(TERRAIN_SHADER, locTints, tints, SHADER_UNIFORM_VEC3, 24);
    static const float ores[8 * 3] = {0, 0, 0, 0.62f, 0.36f, 0.26f, 0.88f, 0.88f, 0.92f, 1.0f, 0.82f, 0.32f, 0.42f, 0.78f, 0.84f, 0.42f, 0.58f, 0.36f, 0.36f, 0.74f, 0.48f, 0.82f, 0.76f, 0.46f};
    SetShaderValueV(TERRAIN_SHADER, locOreCols, ores, SHADER_UNIFORM_VEC3, 8);
    SetShaderValueTexture(TERRAIN_SHADER, locMapA, MAPA);
    SetShaderValueTexture(TERRAIN_SHADER, locMapB, MAPB);
    SetShaderValueTexture(TERRAIN_SHADER, locTerr, TERRTEX);
    DrawTexturePro(WHITE1, (Rectangle){0, 0, 1, 1}, (Rectangle){0, 0, (float)G->W, (float)G->H}, (Vector2){0, 0}, 0, WHITE);
    EndShaderMode();
    Vector2 tl = GetScreenToWorld2D((Vector2){0, 0}, cam), br = GetScreenToWorld2D((Vector2){(float)SW, (float)SH}, cam);
    int x0 = clampi((int)tl.x - 2, 0, G->W - 1), y0 = clampi((int)tl.y - 2, 0, G->H - 1);
    int x1 = clampi((int)br.x + 2, 0, G->W - 1), y1 = clampi((int)br.y + 4, 0, G->H - 1);
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int t = IDX(x, y);
            if (G->fog[t]) continue;
            if (G->filthAmt[t]) {
                int f = G->filth[t];
                int base = f == 2 ? SP_fx_blood_0 : f == 3 ? SP_fx_vomit_0 : f == 4 ? SP_fx_ash_0 : f == 5 ? SP_fx_rubble_0 : SP_fx_dirt_0;
                int a = clampi(70 + G->filthAmt[t], 60, 230);
                render_sprite(base + (hash_t(t) & 1), x + 0.5f, y + 0.5f, 1, 1, (float)(hash_t(t) % 4) * 90, (Color){255, 255, 255, (unsigned char)a}, 0);
            }
            if (G->conduit[t]) {
                int b = G->bldAt[t] - 1;
                if (b < 0 || !(BLDS[G->blds[b].def].flags & BF_WALL) || G->conduit[t] >= 2) {
                    Color cc = G->conduit[t] >= 2 ? (Color){90, 170, 255, 150} : (Color){54, 54, 60, 230};
                    DrawRectangleRec((Rectangle){x + 0.42f, y + 0.42f, 0.16f, 0.16f}, cc);
                    if (x + 1 < G->W && G->conduit[t + 1]) DrawRectangleRec((Rectangle){x + 0.5f, y + 0.43f, 1.0f, 0.14f}, cc);
                    if (y + 1 < G->H && G->conduit[t + G->W]) DrawRectangleRec((Rectangle){x + 0.43f, y + 0.5f, 0.14f, 1.0f}, cc);
                }
            }
            if (G->fbDef[t]) {
                Color c = {90, 170, 255, (unsigned char)(G->fbHave[t] ? 130 : 80)};
                DrawRectangleRec((Rectangle){(float)x + 0.04f, (float)y + 0.04f, 0.92f, 0.92f}, c);
            }
            if (G->plant[t]) draw_plant(t, 1);
        }
    for (int i = 0; i < bldsHigh; i++) {
        Bld *b = &G->blds[i];
        if (!b->used || !is_low_bld(b->def)) continue;
        if (b->x + b->w < x0 || b->x > x1 || b->y + b->h < y0 || b->y > y1) continue;
        draw_bld(i, 0);
    }
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
            int t = IDX(x, y);
            int i = G->itemAt[t] - 1;
            if (i >= 0 && !G->fog[t]) draw_item(i);
            if (G->desig[t] == DS_MINE && G->rock[t] && !G->fog[t]) render_sprite(SP_ic_mine, x + 0.5f, y + 0.5f, 0.5f, 0.5f, 0, (Color){255, 255, 255, 200}, 0);
        }
    static int rowStart[MAXH + 1];
    static int pawnRows[MAXPAWN];
    int npr = 0;
    for (int i = 0; i < MAXPAWN; i++) {
        Pawn *p = &G->pawns[i];
        if (!p->used || p->dead) continue;
        if (p->fx < x0 - 2 || p->fx > x1 + 2 || p->fy < y0 - 2 || p->fy > y1 + 3) continue;
        if (G->fog[pawn_tile(p)]) continue;
        pawnRows[npr++] = i;
    }
    for (int a = 1; a < npr; a++) {
        int k = pawnRows[a], j = a - 1;
        while (j >= 0 && G->pawns[pawnRows[j]].fy > G->pawns[k].fy) { pawnRows[j + 1] = pawnRows[j]; j--; }
        pawnRows[j + 1] = k;
    }
    (void)rowStart;
    int pk = 0;
    static int rowHead[MAXH + 1], bNext[MAXBLD];
    for (int y = y0; y <= y1; y++) rowHead[y] = -1;
    for (int i = bldsHigh - 1; i >= 0; i--) {
        Bld *b = &G->blds[i];
        if (!b->used || is_low_bld(b->def)) continue;
        int by = b->y + b->h - 1;
        if (by < y0 || by > y1 || b->x + b->w < x0 || b->x > x1) continue;
        bNext[i] = rowHead[by];
        rowHead[by] = i;
    }
    for (int y = y0; y <= y1; y++) {
        for (int i = rowHead[y]; i >= 0; i = bNext[i]) draw_bld(i, 0);
        for (int x = x0; x <= x1; x++) {
            int t = IDX(x, y);
            if (G->plant[t] && !G->fog[t]) draw_plant(t, 0);
        }
        while (pk < npr && G->pawns[pawnRows[pk]].fy < y + 1.0f) {
            Pawn *p = &G->pawns[pawnRows[pk++]];
            if (pawn_in_bed(p) && !p->carried) continue;
            Color tint = WHITE;
            if (p->hitFlash > 0) tint = (Color){255, (unsigned char)(255 - 120 * p->hitFlash), (unsigned char)(255 - 120 * p->hitFlash), 255};
            if (p->downed && !p->carried) {
                rlPushMatrix();
                rlTranslatef(p->fx, p->fy, 0);
                rlRotatef(90, 0, 0, 1);
                render_pawn(p, 0, 0, 1, 1, 1, tint);
                rlPopMatrix();
            } else if (p->job.type == JB_SLEEP && p->job.stage >= 1) {
                rlPushMatrix();
                rlTranslatef(p->fx, p->fy, 0);
                rlRotatef(p->kind == KND_HUMAN ? 90 : 0, 0, 0, 1);
                render_pawn(p, 0, 0, 1, p->kind == KND_HUMAN ? 1 : 1, 1, tint);
                rlPopMatrix();
            } else render_pawn(p, p->fx, p->fy, p->carried ? 0.8f : 1, p->dir, 0, tint);
            if (p->burnT > 0) draw_fire_at(p->fx, p->fy + 0.2f, 0.7f, pawnRows[pk - 1]);
        }
    }
    while (pk < npr) {
        Pawn *p = &G->pawns[pawnRows[pk++]];
        render_pawn(p, p->fx, p->fy, 1, p->dir, 0, WHITE);
    }
    int nf = map_fire_count();
    for (int k = 0; k < nf; k++) {
        int t = map_fire_tile(k);
        if (TX(t) < x0 || TX(t) > x1 || TY(t) < y0 || TY(t) > y1) continue;
        float s = 0.5f + G->fire[t] / 255.0f * 0.8f;
        draw_fire_at(TX(t) + 0.5f, TY(t) + 0.75f, s, t);
        if (((int)(realTime * 10) + t) % 37 == 0) mote_add(1, TX(t) + 0.5f, TY(t) + 0.2f, "", (Color){90, 90, 90, 160});
    }
    for (int i = 0; i < MAXPROJ; i++) {
        Proj *P = &PROJ[i];
        if (P->life <= 0) continue;
        if (P->kind == 1) render_sprite(SP_fx_arrow, P->x, P->y, 0.6f, 0.18f, P->rot * RAD2DEG, WHITE, 0);
        else {
            BeginBlendMode(BLEND_ADDITIVE);
            render_sprite(SP_fx_bullet, P->x, P->y, 0.7f, 0.12f, P->rot * RAD2DEG, P->col, 0);
            EndBlendMode();
        }
    }
    draw_motes();
    BeginBlendMode(BLEND_MULTIPLIED);
    DrawTexturePro(LIGHTTEX, (Rectangle){0, 0, (float)G->W, (float)G->H}, (Rectangle){0, 0, (float)G->W, (float)G->H}, (Vector2){0, 0}, 0, WHITE);
    EndBlendMode();
    float dark = 1 - SKYGLOW;
    if (dark > 0.15f) {
        BeginBlendMode(BLEND_ADDITIVE);
        for (int i = 0; i < bldsHigh; i++) {
            Bld *b = &G->blds[i];
            if (!b->used || b->state != BS_DONE || !(BLDS[b->def].flags & BF_LIGHT)) continue;
            if (b->x < x0 - 6 || b->x > x1 + 6 || b->y < y0 - 6 || b->y > y1 + 6) continue;
            int on = (BLDS[b->def].flags & BF_POWERUSE) ? b->powered : b->fuel > 0;
            if (!on) continue;
            float r = BLDS[b->def].light * 0.55f;
            Color c = b->def == BD_CAMPFIRE || b->def == BD_TORCH ? (Color){255, 150, 70, (unsigned char)(70 * dark)} : (Color){255, 230, 170, (unsigned char)(55 * dark)};
            if (b->def == BD_CAMPFIRE || b->def == BD_TORCH) c.a = (unsigned char)(c.a * (0.85f + 0.15f * sinf(realTime * 9 + i)));
            render_sprite(SP_fx_glow, b->x + 0.5f, b->y + 0.5f, r * 2, r * 2, 0, c, 0);
        }
        for (int k = 0; k < nf; k++) {
            int t = map_fire_tile(k);
            render_sprite(SP_fx_glow, TX(t) + 0.5f, TY(t) + 0.5f, 4, 4, 0, (Color){255, 140, 60, (unsigned char)(80 * dark)}, 0);
        }
        EndBlendMode();
    }
    EndMode2D();
}

void render_world_overlays(Camera2D cam) {
    draw_text_motes(cam);
    float wb = G->weatherBlend;
    int wx = G->weather;
    float t = realTime;
    if (wx == WX_RAIN || wx == WX_THUNDER) {
        int n = wx == WX_THUNDER ? 520 : 360;
        for (int i = 0; i < n; i++) {
            float sx = fmodf(i * 97.31f + t * 260, (float)SW + 200) - 100;
            float sy = fmodf(i * 53.17f + t * 900 + i * 13.0f, (float)SH + 100) - 50;
            DrawLineEx((Vector2){sx, sy}, (Vector2){sx - 6, sy + 22}, 1.2f, (Color){180, 200, 230, (unsigned char)(90 * wb)});
        }
        DrawRectangle(0, 0, SW, SH, (Color){40, 50, 70, (unsigned char)(40 * wb)});
    } else if (wx == WX_SNOW || wx == WX_BLIZZARD) {
        int n = wx == WX_BLIZZARD ? 700 : 300;
        float sp = wx == WX_BLIZZARD ? 3.0f : 1.0f;
        for (int i = 0; i < n; i++) {
            float sx = fmodf(i * 97.31f + t * 40 * sp + sinf(t + i) * 20, (float)SW + 100) - 50;
            float sy = fmodf(i * 53.17f + t * 60 * sp + i * 7.0f, (float)SH + 60) - 30;
            DrawCircleV((Vector2){sx, sy}, 1.5f + (i % 3) * 0.6f, (Color){240, 245, 255, (unsigned char)(190 * wb)});
        }
        if (wx == WX_BLIZZARD) DrawRectangle(0, 0, SW, SH, (Color){220, 230, 240, (unsigned char)(70 * wb)});
    } else if (wx == WX_FOG) {
        DrawRectangle(0, 0, SW, SH, (Color){190, 195, 200, (unsigned char)(85 * wb)});
    } else if (wx == WX_FIRESTORM) {
        DrawRectangle(0, 0, SW, SH, (Color){120, 60, 20, (unsigned char)(35 * wb)});
    }
    if (G->cond[CD_ASH] > 0) {
        for (int i = 0; i < 200; i++) {
            float sx = fmodf(i * 97.31f + t * 20 + sinf(t * 0.7f + i) * 30, (float)SW + 100) - 50;
            float sy = fmodf(i * 53.17f + t * 35 + i * 5.0f, (float)SH + 60) - 30;
            DrawCircleV((Vector2){sx, sy}, 1.6f, (Color){90, 85, 80, 150});
        }
        DrawRectangle(0, 0, SW, SH, (Color){90, 80, 70, 30});
    }
    if (G->cond[CD_HEATWAVE] > 0) DrawRectangle(0, 0, SW, SH, (Color){255, 140, 40, 14});
    if (G->cond[CD_COLDSNAP] > 0) DrawRectangle(0, 0, SW, SH, (Color){120, 170, 255, 14});
    if (flashT > 0) {
        DrawRectangle(0, 0, SW, SH, (Color){230, 240, 255, (unsigned char)(clampf(flashT, 0, 1) * 160)});
        flashT -= GetFrameTime();
    }
    (void)cam;
}

void render_settle(void) {
    mote_tick(30);
    flashT = 0;
}

void render_unload(void) {
    UnloadTexture(ATLAS);
    UnloadTexture(TERRTEX);
    UnloadShader(TERRAIN_SHADER);
}
