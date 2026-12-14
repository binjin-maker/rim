#ifndef UI_H
#define UI_H
#include "game.h"

#define S(x) ((x) * UIS)

extern const Color C_WIN, C_WIN2, C_HEAD, C_BORDER, C_BTN, C_BTNH, C_BTND, C_BTNB, C_TXT, C_DIM, C_DIM2, C_GOOD, C_BAD, C_WARN, C_INFO, C_SEL, C_GOLD;

enum { L_HUD, L_TAB, L_DLG, L_DLG2, L_MENU, L_TIP };
enum { TAB_NONE, TAB_ARCH, TAB_WORK, TAB_SCHED, TAB_ASSIGN, TAB_ANIMALS, TAB_WILD, TAB_RESEARCH, TAB_FACTIONS, TAB_HISTORY, TAB_MENU, TAB_COUNT };
enum { DLG_NONE, DLG_LETTER, DLG_TRADE, DLG_SAVE, DLG_LOAD, DLG_OPTIONS, DLG_BILLS, DLG_STORAGE, DLG_DEV, DLG_RENAME, DLG_CONFIRM_QUIT, DLG_CONFIRM_MENU, DLG_BILLCFG };
enum { TOOL_NONE, TOOL_BUILD, TOOL_FLOOR, TOOL_ZONE, TOOL_ORDER, TOOL_AREA };
enum { ORD_MINE, ORD_CHOP, ORD_HARVEST, ORD_CUT, ORD_HUNT, ORD_TAME, ORD_SLAUGHTER, ORD_DECON, ORD_CANCEL, ORD_FORBID, ORD_ALLOW, ORD_HAUL, ORD_SMOOTH, ORD_CLAIM, ORD_COUNT };
enum { ZT_STOCK, ZT_DUMP, ZT_GROW, ZT_DELETE, ZT_COUNT };
enum { AT_HOME_ADD, AT_HOME_DEL, AT_ROOF, AT_NOROOF, AT_ROOF_DEL, AT_A1, AT_A2, AT_A3, AT_A_DEL, AT_COUNT };

void ui_begin(void);
void ui_end(void);
void ui_layer(int l);
void ui_claim(Rectangle r);
int ui_hot(Rectangle r);
int ui_click(Rectangle r);
int ui_rclick(Rectangle r);
int ui_wheel(Rectangle r, float *scroll, float maxScroll);
int ui_mouse_over_ui(void);
void ui_tip(Rectangle r, const char *text);
void ui_tip_now(const char *text);
void ui_window(Rectangle r);
int ui_window_titled(Rectangle r, const char *title);
void ui_panel(Rectangle r, Color c);
void ui_frame_rect(Rectangle r, Color c, float th);
int ui_button(Rectangle r, const char *label, int enabled);
int ui_button_flat(Rectangle r, const char *label, int active);
int ui_icon_button(Rectangle r, int spr, Color tint, const char *tip, int active);
int ui_gizmo(int i, const char *label, int spr, Color tint, const char *tip, int active, int enabled);
int ui_checkbox(Rectangle r, int on, const char *label);
float ui_slider(Rectangle r, float v, float lo, float hi);
int ui_textfield(Rectangle r, char *buf, int n, int id);
void ui_bar(Rectangle r, float f, Color fill);
void ui_text_c(const char *s, Rectangle r, float size, Color c);
void ui_text_r(const char *s, float right, float y, float size, Color c);
void ui_text_fit(const char *s, float x, float y, float w, float size, Color c);
int ui_dropdown_open(int id);
void ui_set_dropdown(int id, Rectangle anchor);
void ui_scissor(Rectangle r);
void ui_unscissor(void);
const char *ui_shorten(const char *s, float w, float size);

extern int uiTyping, uiActiveField, openDialog, openTab, toolMode, toolArg, toolArg2, toolRot, dlgArg, dlgArg2;
extern float uiTime;
extern int gizmoCount;
extern Rectangle gizmoArea;
extern int dropdownId;
extern Rectangle dropdownAnchor;

void ui_float_menu_open(const char labels[][64], const int *codes, int n, int kind, int arg);
int ui_float_menu_active(void);
void ui_float_menu_draw(void);

void hud_draw(float dt, Camera2D *cam);
void hud_inspect(void);
void hud_architect(void);
void tabs_draw(void);
void dialogs_draw(void);
void menus_dialog_common(void);
void dev_panel(void);
int pawn_selected(int i);
int first_selected(void);
void sel_pawns_clean(void);
const char *need_label(float v);
Color mood_color(float m);
int bld_stuff_choice(int def, int idx);
int stuff_options(int def, int *out, int max);
const char *stuff_name(int st);
void ui_open_dialog(int d, int a, int b);
void ui_storage_window(Rectangle r, uint64_t *filter, int *prio);
int architect_grid_items(int cat, int *out, int max);
const char *bld_cost_text(int def, int stuff);
int can_afford_hint(int def, int stuff);
void ui_letter_window(void);
float ui_scale_px(float v);

#endif
