#ifndef AI_INT_H
#define AI_INT_H
#include "game.h"

static inline int pidx(const Pawn *p) { return (int)(p - G->pawns); }
int rt(Pawn *p, int t);
int ri(Pawn *p, int i);
int rb(Pawn *p, int b);
int rp(Pawn *p, int o);
int pawn_taken(int o, Pawn *by);
void job_set(Pawn *p, int type, const char *status);
int go(Pawn *p, int tile, int adj);
int area_allowed(const Pawn *p, int t);
int bed_slot_tile(const Bld *b, int slot);
int best_food(Pawn *eater, Pawn *fetcher, int binge, int roomOnly);
int work_find(Pawn *p);
int work_job_tick(Pawn *p);
int find_med(Pawn *doc, Pawn *patient);
int carry_take(Pawn *p, int item, int count);
void lord_think(Pawn *p);
int item_nutrition_units(int item, float need);
void eat_finish(Pawn *p, int item, int notable);
extern int pathGoal[MAXPAWN];
#endif
