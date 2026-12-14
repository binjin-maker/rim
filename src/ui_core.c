#include "ui.h"

#if defined(_WIN32)
#define UC_RSEC ".section .rdata,\"dr\"\n"
#else
#define UC_RSEC ".section .rodata\n"
#endif
#define INCBIN(sym, file) \
    __asm__(UC_RSEC ".balign 16\n.globl " #sym "\n" #sym ":\n.incbin \"" file "\"\n.globl " #sym "_end\n" #sym "_end:\n.byte 0\n.text\n"); \
    extern const unsigned char sym[], sym##_end[];
INCBIN(f_reg, "res/fonts/LiberationSans-Regular.ttf")
INCBIN(f_bold, "res/fonts/LiberationSans-Bold.ttf")
INCBIN(f_title, "res/fonts/Anton-Regular.ttf")

const Color C_WIN = {29, 32, 36, 246}, C_WIN2 = {38, 42, 47, 255}, C_HEAD = {46, 51, 57, 255}, C_BORDER = {102, 108, 116, 255};
const Color C_BTN = {63, 68, 74, 255}, C_BTNH = {86, 93, 101, 255}, C_BTND = {50, 54, 59, 255}, C_BTNB = {118, 124, 131, 255};
const Color C_TXT = {236, 236, 234, 255}, C_DIM = {172, 174, 176, 255}, C_DIM2 = {120, 123, 127, 255};
const Color C_GOOD = {132, 214, 120, 255}, C_BAD = {236, 104, 92, 255}, C_WARN = {238, 202, 108, 255}, C_INFO = {140, 190, 255, 255};
const Color C_SEL = {255, 255, 255, 34}, C_GOLD = {236, 200, 90, 255};

Font FONT, FONTB;
static const unsigned char *fontData[3][2];
typedef struct { int kind, px; Font f; } FontSlot;
static FontSlot FS[40];
static int nFS;
static int *codepoints, ncp;

int uiTyping, uiActiveField, openDialog, openTab, toolMode, toolArg, toolArg2, toolRot, dlgArg, dlgArg2;
float uiTime;
int gizmoCount;
Rectangle gizmoArea;
int dropdownId;
Rectangle dropdownAnchor;

static int curLayer;
#define MAXCLAIM 400
static Rectangle claims[MAXCLAIM], prevClaims[MAXCLAIM];
static int claimL[MAXCLAIM], prevL[MAXCLAIM], nClaims, nPrev;
static int topLayer = -1, clickUsed, rclickUsed, wheelUsed;
static Vector2 MP;
static char tipText[700];
static int tipSet;
static Rectangle tipRect;
static float tipHover;
static Rectangle lastTipRect;

static void build_codepoints(void) {
    static int cps[400];
    ncp = 0;
    for (int c = 32; c < 127; c++) cps[ncp++] = c;
    for (int c = 160; c < 256; c++) cps[ncp++] = c;
    int extra[] = {8211, 8212, 8216, 8217, 8220, 8221, 8226, 8230, 8592, 8593, 8594, 8595, 8722, 9650, 9660, 9632, 9679, 8734, 8776, 8804, 8805, 8470};
    for (unsigned k = 0; k < sizeof extra / sizeof extra[0]; k++) cps[ncp++] = extra[k];
    codepoints = cps;
}

static Font font_get(int kind, float size) {
    int px = (int)(size + 0.5f);
    if (px < 6) px = 6;
    if (px > 160) px = 160;
    for (int i = 0; i < nFS; i++)
        if (FS[i].kind == kind && FS[i].px == px) return FS[i].f;
    if (nFS >= 40) {
        UnloadFont(FS[0].f);
        memmove(&FS[0], &FS[1], sizeof(FontSlot) * 39);
        nFS = 39;
    }
    Font f = LoadFontFromMemory(".ttf", fontData[kind][0], (int)(fontData[kind][1] - fontData[kind][0]), px, codepoints, ncp);
    SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
    FS[nFS].kind = kind;
    FS[nFS].px = px;
    FS[nFS].f = f;
    nFS++;
    return f;
}

void ui_init(void) {
    build_codepoints();
    fontData[0][0] = f_reg;
    fontData[0][1] = f_reg_end;
    fontData[1][0] = f_bold;
    fontData[1][1] = f_bold_end;
    fontData[2][0] = f_title;
    fontData[2][1] = f_title_end;
    FONT = font_get(0, 14);
    FONTB = font_get(1, 14);
}

static void text_k(int kind, const char *s, float x, float y, float size, Color c) {
    Font f = font_get(kind, size);
    DrawTextEx(f, s, (Vector2){floorf(x + 0.5f), floorf(y + 0.5f)}, (float)f.baseSize, 0, c);
}
void ui_text(const char *s, float x, float y, float size, Color c) { text_k(0, s, x, y, size, c); }
void ui_text_b(const char *s, float x, float y, float size, Color c) { text_k(1, s, x, y, size, c); }
void ui_text_title(const char *s, float x, float y, float size, Color c) { text_k(2, s, x, y, size, c); }
float ui_text_w(const char *s, float size) {
    Font f = font_get(0, size);
    return MeasureTextEx(f, s, (float)f.baseSize, 0).x;
}
float ui_text_wb(const char *s, float size) {
    Font f = font_get(1, size);
    return MeasureTextEx(f, s, (float)f.baseSize, 0).x;
}
float ui_text_wt(const char *s, float size) {
    Font f = font_get(2, size);
    return MeasureTextEx(f, s, (float)f.baseSize, 0).x;
}
void ui_text_c(const char *s, Rectangle r, float size, Color c) {
    float w = ui_text_w(s, size);
    ui_text(s, r.x + (r.width - w) * 0.5f, r.y + (r.height - size) * 0.5f - 1, size, c);
}
void ui_text_r(const char *s, float right, float y, float size, Color c) { ui_text(s, right - ui_text_w(s, size), y, size, c); }

const char *ui_shorten(const char *s, float w, float size) {
    if (ui_text_w(s, size) <= w) return s;
    static char buf[8][128];
    static int bi;
    char *b = buf[bi++ & 7];
    int n = (int)strlen(s);
    if (n > 120) n = 120;
    for (int k = n; k > 0; k--) {
        memcpy(b, s, k);
        strcpy(b + k, "...");
        if (ui_text_w(b, size) <= w) return b;
    }
    return "...";
}
void ui_text_fit(const char *s, float x, float y, float w, float size, Color c) { ui_text(ui_shorten(s, w, size), x, y, size, c); }

int ui_text_wrap(const char *s, Rectangle r, float size, Color c, int draw) {
    float lineH = size * 1.28f;
    float y = r.y;
    char line[512];
    const char *p = s;
    while (*p) {
        if (*p == '\n') {
            y += lineH * 0.8f;
            p++;
            continue;
        }
        int len = 0, lastSpace = -1;
        const char *q = p;
        while (*q && *q != '\n' && len < 510) {
            line[len] = *q;
            line[len + 1] = 0;
            if (*q == ' ') lastSpace = len;
            if (ui_text_w(line, size) > r.width && len > 0) {
                if (lastSpace > 0) {
                    len = lastSpace;
                    q = p + lastSpace + 1;
                } else q = p + len;
                break;
            }
            len++;
            q++;
        }
        line[len] = 0;
        if (draw) ui_text(line, r.x, y, size, c);
        y += lineH;
        p = q;
        if (*p == '\n') p++;
    }
    return (int)(y - r.y);
}

void ui_begin(void) {
    memcpy(prevClaims, claims, sizeof(Rectangle) * nClaims);
    memcpy(prevL, claimL, sizeof(int) * nClaims);
    nPrev = nClaims;
    nClaims = 0;
    MP = GetMousePosition();
    topLayer = -1;
    for (int i = 0; i < nPrev; i++)
        if (prevL[i] > topLayer && CheckCollisionPointRec(MP, prevClaims[i])) topLayer = prevL[i];
    clickUsed = rclickUsed = wheelUsed = 0;
    tipSet = 0;
    curLayer = L_HUD;
    uiTime += GetFrameTime();
}

int ui_mouse_over_ui(void) { return topLayer >= 0; }
void ui_layer(int l) { curLayer = l; }
void ui_claim(Rectangle r) {
    if (nClaims < MAXCLAIM) {
        claims[nClaims] = r;
        claimL[nClaims++] = curLayer;
    }
}
int ui_hot(Rectangle r) { return CheckCollisionPointRec(MP, r) && curLayer >= topLayer; }
int ui_click(Rectangle r) {
    if (clickUsed || !ui_hot(r) || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return 0;
    clickUsed = 1;
    return 1;
}
int ui_rclick(Rectangle r) {
    if (rclickUsed || !ui_hot(r) || !IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) return 0;
    rclickUsed = 1;
    return 1;
}
int ui_wheel(Rectangle r, float *scroll, float maxScroll) {
    if (wheelUsed || !ui_hot(r)) return 0;
    float w = GetMouseWheelMove();
    if (w == 0) return 0;
    wheelUsed = 1;
    *scroll = clampf(*scroll - w * S(60), 0, fmaxf(0, maxScroll));
    return 1;
}

void ui_tip(Rectangle r, const char *text) {
    if (!text || !text[0] || !ui_hot(r)) return;
    if (lastTipRect.x != r.x || lastTipRect.y != r.y || lastTipRect.width != r.width) {
        lastTipRect = r;
        tipHover = 0;
    }
    tipHover += GetFrameTime();
    if (tipHover < 0.28f) { tipSet = 2; return; }
    str_copy(tipText, text, sizeof tipText);
    tipSet = 1;
    tipRect = r;
}
void ui_tip_now(const char *text) {
    str_copy(tipText, text, sizeof tipText);
    tipSet = 1;
}

static void draw_tip(void) {
    if (tipSet != 1) {
        if (!tipSet) tipHover = 0, lastTipRect = (Rectangle){-1, -1, 0, 0};
        return;
    }
    float fs = S(13.5f);
    float maxW = S(330);
    float w = ui_text_w(tipText, fs);
    int multi = w > maxW || strchr(tipText, '\n');
    float tw = multi ? maxW : w;
    float th = multi ? (float)ui_text_wrap(tipText, (Rectangle){0, 0, tw, 9999}, fs, WHITE, 0) : fs * 1.3f;
    float x = MP.x + S(18), y = MP.y + S(14);
    if (x + tw + S(16) > SW) x = MP.x - tw - S(22);
    if (y + th + S(14) > SH) y = SH - th - S(16);
    Rectangle box = {x, y, tw + S(16), th + S(12)};
    DrawRectangleRec(box, (Color){24, 26, 29, 250});
    DrawRectangleLinesEx(box, 1, C_BORDER);
    ui_text_wrap(tipText, (Rectangle){x + S(8), y + S(6), tw + 2, 9999}, fs, C_TXT, 1);
}

void ui_end(void) {
    ui_layer(L_TIP);
    draw_tip();
}

void ui_panel(Rectangle r, Color c) {
    DrawRectangleRec(r, c);
    ui_claim(r);
}
void ui_frame_rect(Rectangle r, Color c, float th) { DrawRectangleLinesEx(r, th, c); }

void ui_window(Rectangle r) {
    DrawRectangleRec((Rectangle){r.x + 3, r.y + 4, r.width, r.height}, (Color){0, 0, 0, 70});
    DrawRectangleRec(r, C_WIN);
    DrawRectangleLinesEx(r, 1, C_BORDER);
    ui_claim(r);
}

int ui_window_titled(Rectangle r, const char *title) {
    ui_window(r);
    if (title) ui_text_b(title, r.x + S(14), r.y + S(10), S(19), C_TXT);
    Rectangle cb = {r.x + r.width - S(30), r.y + S(6), S(24), S(24)};
    int hot = ui_hot(cb);
    DrawLineEx((Vector2){cb.x + S(6), cb.y + S(6)}, (Vector2){cb.x + cb.width - S(6), cb.y + cb.height - S(6)}, S(2.2f), hot ? WHITE : C_DIM);
    DrawLineEx((Vector2){cb.x + cb.width - S(6), cb.y + S(6)}, (Vector2){cb.x + S(6), cb.y + cb.height - S(6)}, S(2.2f), hot ? WHITE : C_DIM);
    if (ui_click(cb)) { sfx_play(SFX_CANCEL, 0.7f, 1); return 1; }
    return 0;
}

static void bevel(Rectangle r, Color base, Color edge) {
    DrawRectangleRec(r, base);
    DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)(r.height * 0.5f), (Color){255, 255, 255, 14}, (Color){255, 255, 255, 0});
    DrawRectangleLinesEx(r, 1, edge);
}

static Rectangle lastHoverBtn;
static void hover_sound(Rectangle r) {
    if (lastHoverBtn.x != r.x || lastHoverBtn.y != r.y) {
        lastHoverBtn = r;
        sfx_play(SFX_HOVER, 0.5f, 1);
    }
}

int ui_button(Rectangle r, const char *label, int enabled) {
    int hot = enabled && ui_hot(r);
    int down = hot && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    bevel(r, !enabled ? (Color){48, 51, 55, 255} : down ? C_BTND : hot ? C_BTNH : C_BTN, hot ? (Color){170, 176, 182, 255} : C_BTNB);
    float fs = fminf(S(15), r.height * 0.55f);
    ui_text_c(ui_shorten(label, r.width - S(8), fs), r, fs, enabled ? C_TXT : C_DIM2);
    if (hot) hover_sound(r);
    if (enabled && ui_click(r)) {
        sfx_play(SFX_CLICK, 1, 1);
        return 1;
    }
    return 0;
}

int ui_button_flat(Rectangle r, const char *label, int active) {
    int hot = ui_hot(r);
    if (active) DrawRectangleRec(r, (Color){255, 255, 255, 30});
    else if (hot) DrawRectangleRec(r, (Color){255, 255, 255, 16});
    float fs = fminf(S(14.5f), r.height * 0.6f);
    ui_text(ui_shorten(label, r.width - S(12), fs), r.x + S(8), r.y + (r.height - fs) * 0.5f - 1, fs, active ? WHITE : hot ? C_TXT : C_DIM);
    if (ui_click(r)) {
        sfx_play(SFX_CLICK, 0.8f, 1);
        return 1;
    }
    return 0;
}

int ui_icon_button(Rectangle r, int spr, Color tint, const char *tip, int active) {
    int hot = ui_hot(r);
    bevel(r, active ? (Color){92, 104, 84, 255} : hot ? C_BTNH : C_BTN, hot ? (Color){170, 176, 182, 255} : C_BTNB);
    float pad = r.width * 0.14f;
    render_sprite_fit(spr, (Rectangle){r.x + pad, r.y + pad, r.width - pad * 2, r.height - pad * 2}, tint);
    if (tip) ui_tip(r, tip);
    if (hot) hover_sound(r);
    if (ui_click(r)) {
        sfx_play(SFX_CLICK, 1, 1);
        return 1;
    }
    return 0;
}

int ui_gizmo(int i, const char *label, int spr, Color tint, const char *tip, int active, int enabled) {
    float g = S(76), gap = S(6);
    int perRow = (int)((gizmoArea.width + gap) / (g + gap));
    if (perRow < 1) perRow = 1;
    int row = i / perRow, col = i % perRow;
    Rectangle r = {gizmoArea.x + col * (g + gap), gizmoArea.y + gizmoArea.height - g - row * (g + gap), g, g};
    ui_claim(r);
    int hot = enabled && ui_hot(r);
    Color base = !enabled ? (Color){44, 46, 50, 235} : active ? (Color){78, 96, 70, 240} : hot ? (Color){86, 92, 100, 240} : (Color){56, 60, 66, 235};
    DrawRectangleRec(r, base);
    DrawRectangleGradientV((int)r.x, (int)r.y, (int)r.width, (int)(r.height * 0.45f), (Color){255, 255, 255, 18}, (Color){255, 255, 255, 0});
    DrawRectangleLinesEx(r, 1, hot ? (Color){190, 196, 200, 255} : (Color){110, 116, 122, 255});
    if (spr >= 0) {
        Color t = tint;
        if (!enabled) t.a = 110;
        render_sprite_fit(spr, (Rectangle){r.x + S(12), r.y + S(6), r.width - S(24), r.height - S(28)}, t);
    }
    float fs = S(12);
    const char *l = ui_shorten(label, r.width - S(4), fs);
    float w = ui_text_w(l, fs);
    DrawRectangle((int)r.x + 1, (int)(r.y + r.height - S(19)), (int)r.width - 2, (int)S(18), (Color){0, 0, 0, 90});
    ui_text(l, r.x + (r.width - w) * 0.5f, r.y + r.height - S(17), fs, enabled ? C_TXT : C_DIM2);
    if (tip) ui_tip(r, tip);
    if (hot) hover_sound(r);
    if (enabled && ui_click(r)) {
        sfx_play(SFX_CLICK, 1, 1);
        return 1;
    }
    return 0;
}

int ui_checkbox(Rectangle r, int on, const char *label) {
    int hot = ui_hot(r);
    if (hot) DrawRectangleRec(r, (Color){255, 255, 255, 12});
    float bs = fminf(r.height - S(4), S(20));
    Rectangle b = {r.x + r.width - bs - S(4), r.y + (r.height - bs) * 0.5f, bs, bs};
    if (!label) b.x = r.x + (r.width - bs) * 0.5f;
    DrawRectangleRec(b, (Color){24, 26, 28, 255});
    DrawRectangleLinesEx(b, 1, hot ? WHITE : C_BTNB);
    if (on) {
        DrawLineEx((Vector2){b.x + bs * 0.2f, b.y + bs * 0.52f}, (Vector2){b.x + bs * 0.42f, b.y + bs * 0.76f}, S(2.4f), C_GOOD);
        DrawLineEx((Vector2){b.x + bs * 0.42f, b.y + bs * 0.76f}, (Vector2){b.x + bs * 0.82f, b.y + bs * 0.24f}, S(2.4f), C_GOOD);
    }
    if (label) {
        float fs = fminf(S(14.5f), r.height * 0.7f);
        ui_text(ui_shorten(label, r.width - bs - S(14), fs), r.x + S(4), r.y + (r.height - fs) * 0.5f - 1, fs, C_TXT);
    }
    if (ui_click(r)) {
        sfx_play(SFX_CLICK, 0.8f, on ? 0.9f : 1.1f);
        return 1;
    }
    return 0;
}

static int sliderDrag = -1;
float ui_slider(Rectangle r, float v, float lo, float hi) {
    int id = (int)(r.x * 7 + r.y * 13);
    float f = (v - lo) / (hi - lo);
    DrawRectangleRec((Rectangle){r.x, r.y + r.height * 0.5f - S(2), r.width, S(4)}, (Color){20, 22, 24, 255});
    DrawRectangleRec((Rectangle){r.x, r.y + r.height * 0.5f - S(2), r.width * f, S(4)}, (Color){150, 160, 170, 255});
    float kx = r.x + r.width * f;
    int hot = ui_hot(r);
    DrawRectangleRec((Rectangle){kx - S(5), r.y + S(2), S(10), r.height - S(4)}, hot || sliderDrag == id ? WHITE : (Color){200, 204, 208, 255});
    if (hot && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) sliderDrag = id;
    if (sliderDrag == id) {
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) sliderDrag = -1;
        else {
            f = clampf((MP.x - r.x) / r.width, 0, 1);
            v = lo + (hi - lo) * f;
        }
    }
    return v;
}

int ui_textfield(Rectangle r, char *buf, int n, int id) {
    int hot = ui_hot(r);
    int active = uiActiveField == id;
    DrawRectangleRec(r, (Color){20, 22, 24, 255});
    DrawRectangleLinesEx(r, 1, active ? (Color){200, 210, 220, 255} : hot ? C_BTNB : (Color){80, 84, 90, 255});
    if (ui_click(r)) {
        uiActiveField = id;
        active = 1;
    } else if (active && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !hot) {
        uiActiveField = 0;
        active = 0;
    }
    int changed = 0;
    if (active) {
        uiTyping = 1;
        int c;
        while ((c = GetCharPressed()) > 0) {
            int len = (int)strlen(buf);
            if (c >= 32 && c < 127 && len < n - 1) {
                buf[len] = (char)c;
                buf[len + 1] = 0;
                changed = 1;
            }
        }
        if (IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) {
            int len = (int)strlen(buf);
            if (len) buf[len - 1] = 0;
            changed = 1;
        }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE)) uiActiveField = 0;
    }
    float fs = fminf(S(15), r.height * 0.62f);
    ui_text(buf, r.x + S(7), r.y + (r.height - fs) * 0.5f - 1, fs, C_TXT);
    if (active && ((int)(uiTime * 2) & 1) == 0) {
        float w = ui_text_w(buf, fs);
        DrawRectangle((int)(r.x + S(8) + w), (int)(r.y + S(5)), (int)fmaxf(1, S(1.5f)), (int)(r.height - S(10)), C_TXT);
    }
    return changed;
}

void ui_bar(Rectangle r, float f, Color fill) {
    DrawRectangleRec(r, (Color){18, 20, 22, 230});
    DrawRectangleRec((Rectangle){r.x + 1, r.y + 1, (r.width - 2) * clampf(f, 0, 1), r.height - 2}, fill);
    DrawRectangleLinesEx(r, 1, (Color){70, 74, 80, 255});
}

void ui_scissor(Rectangle r) { BeginScissorMode((int)r.x, (int)r.y, (int)r.width, (int)r.height); }
void ui_unscissor(void) { EndScissorMode(); }

float ui_scale_px(float v) { return v * UIS; }

typedef struct { char text[160]; Color col; float t; } Message;
static Message MSGS[10];
static int nMsgs;
char msgHistory[60][160];
int msgHistoryTick[60], nMsgHistory;

void message_add(const char *text, Color c) {
    if (nMsgs >= 10) {
        memmove(&MSGS[0], &MSGS[1], sizeof(Message) * 9);
        nMsgs = 9;
    }
    str_copy(MSGS[nMsgs].text, text, 160);
    MSGS[nMsgs].col = c;
    MSGS[nMsgs].t = 0;
    nMsgs++;
    memmove(&msgHistory[1], &msgHistory[0], sizeof(msgHistory[0]) * 59);
    memmove(&msgHistoryTick[1], &msgHistoryTick[0], sizeof(int) * 59);
    str_copy(msgHistory[0], text, 160);
    msgHistoryTick[0] = G ? (int)G->tick : 0;
    if (nMsgHistory < 60) nMsgHistory++;
}

void messages_draw(float x, float y, float dt) {
    float fs = S(14);
    for (int i = 0; i < nMsgs; i++) {
        Message *m = &MSGS[i];
        m->t += dt;
        float a = m->t < 7 ? 1 : clampf(1 - (m->t - 7) / 1.5f, 0, 1);
        if (a <= 0) continue;
        float w = ui_text_w(m->text, fs);
        DrawRectangle((int)x - (int)S(4), (int)y - (int)S(2), (int)(w + S(10)), (int)(fs + S(6)), (Color){0, 0, 0, (unsigned char)(110 * a)});
        Color c = m->col;
        c.a = (unsigned char)(255 * a);
        ui_text(m->text, x + 1, y + 1, fs, (Color){0, 0, 0, (unsigned char)(160 * a)});
        ui_text(m->text, x, y, fs, c);
        y += fs + S(8);
    }
    int k = 0;
    for (int i = 0; i < nMsgs; i++)
        if (MSGS[i].t < 8.5f) MSGS[k++] = MSGS[i];
    nMsgs = k;
}

#define MAXFLOAT 24
static char fmLabels[MAXFLOAT][64];
static int fmCodes[MAXFLOAT], fmN, fmKind, fmArg, fmOpen;
static Vector2 fmPos;
int fmResultKind = -1, fmResultCode, fmResultArg;

void ui_float_menu_open(const char labels[][64], const int *codes, int n, int kind, int arg) {
    fmN = n > MAXFLOAT ? MAXFLOAT : n;
    for (int i = 0; i < fmN; i++) {
        str_copy(fmLabels[i], labels[i], 64);
        fmCodes[i] = codes[i];
    }
    fmKind = kind;
    fmArg = arg;
    fmOpen = 1;
    fmPos = GetMousePosition();
    sfx_play(SFX_CLICK, 0.7f, 1.1f);
}
int ui_float_menu_active(void) { return fmOpen; }

void ui_float_menu_draw(void) {
    if (!fmOpen) return;
    ui_layer(L_MENU);
    float fs = S(14.5f), rh = S(26);
    float w = S(160);
    for (int i = 0; i < fmN; i++) w = fmaxf(w, ui_text_w(fmLabels[i], fs) + S(30));
    float h = rh * fmN + S(6);
    float x = fmPos.x + S(4), y = fmPos.y - S(4);
    if (x + w > SW - 4) x = SW - 4 - w;
    if (y + h > SH - 4) y = SH - 4 - h;
    Rectangle box = {x, y, w, h};
    ui_window(box);
    for (int i = 0; i < fmN; i++) {
        Rectangle r = {x + S(3), y + S(3) + i * rh, w - S(6), rh};
        int hot = ui_hot(r);
        if (hot) DrawRectangleRec(r, (Color){255, 255, 255, 26});
        ui_text(fmLabels[i], r.x + S(10), r.y + (rh - fs) * 0.5f - 1, fs, hot ? WHITE : C_TXT);
        if (ui_click(r)) {
            fmResultKind = fmKind;
            fmResultCode = fmCodes[i];
            fmResultArg = fmArg;
            fmOpen = 0;
            sfx_play(SFX_CLICK, 1, 1);
        }
    }
    if (fmOpen && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) && !CheckCollisionPointRec(GetMousePosition(), box)) {
        fmOpen = 0;
        clickUsed = 1;
        rclickUsed = 1;
    }
    if (IsKeyPressed(KEY_ESCAPE)) fmOpen = 0;
    ui_layer(L_HUD);
}

int ui_dropdown_open(int id) { return dropdownId == id; }
void ui_set_dropdown(int id, Rectangle anchor) {
    dropdownId = dropdownId == id ? 0 : id;
    dropdownAnchor = anchor;
}
