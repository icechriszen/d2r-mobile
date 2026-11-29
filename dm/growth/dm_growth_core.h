/* Portable leveling rules. No game-memory, file, network or point-spending APIs. */
#pragma once
#include <stddef.h>
#include <stdint.h>
#define GG_MAX_GOALS 16
#define GG_MAX_SKILLS 512
#define GG_MAX_STEPS 160
#define GG_RUNES 33
#define GG_SCOPES 6
#define GG_GEMS 32
/* covered = complete scope; observed = known lower bound (loaded pages only). */
enum { GG_BAG, GG_CUBE, GG_PERSONAL, GG_SHARED, GG_MATERIALS, GG_POUCH };
enum { GG_OK, GG_UNKNOWN, GG_NO_POINTS, GG_LEVEL, GG_PREREQUISITE, GG_CAP, GG_WRONG_CLASS, GG_VERSION, GG_INVALID, GG_COMPLETE };
typedef struct { int id, class_id, level, cap, prerequisites[3]; } gg_skill;
typedef struct { int skill, target, from_level, through_level; } gg_skill_step;
typedef struct { int id, class_id, required_mode, base[4]; size_t step_count; const gg_skill_step *steps; } gg_route;
typedef struct {
 int valid, class_id, mode, level, difficulty, stat_points, skill_points, area, act;
 int base_known, base_stats[4], total_stats[4], skills[GG_MAX_SKILLS];
 /* From the game's current validator; -1 if not probed. Never inferred from item skill levels. */
 int add_block[GG_MAX_SKILLS];
} gg_character;
typedef struct { int skill, reason, target, learned, available; } gg_skill_advice;
typedef struct { int required[4], target[4], next, remaining, reason; } gg_stat_advice;
typedef struct { unsigned covered,observed; int rune[GG_SCOPES][GG_RUNES],gem[GG_SCOPES][GG_GEMS]; } gg_inventory;
typedef struct { int key, done, rune_count, rune[6]; } gg_goal;
typedef struct { int assigned[GG_MAX_GOALS][GG_RUNES],missing[GG_MAX_GOALS][GG_RUNES],free[GG_RUNES],known; } gg_allocation;
int gg_skill_allowed(const gg_skill *s,const gg_character *c);
gg_skill_advice gg_recommend_skill(const gg_route *r,const gg_skill *skills,size_t count,const gg_character *c);
/* Attribute requirements are BASE goals. Item bonuses never consume point budget. */
gg_stat_advice gg_recommend_stats(const gg_route *r,const gg_character *c,const int requirements[4]);
int gg_allocate_runes(const gg_goal *goals,size_t n,const gg_inventory *inventory,gg_allocation *out);
/* A recipe is an advisory for one transaction, never an automatic recursive upgrade. */
int gg_recipe_available(int input_rune,int input_count,int output_rune,int output_count,const gg_allocation *a,int *can_make);
/* Native taps carry stable IDs + a generation; stale confirmations cannot affect another goal. */
int gg_confirmation_valid(uint64_t expected,uint64_t actual,int expected_id,int actual_id);

/* Feasible stage targets: level-earned points plus already earned extra rewards. */
int gg_stage_targets(const gg_route *route,const gg_skill *skills,size_t count,const gg_character *current,int level,int targets[GG_MAX_SKILLS]);

/* Totals sampled from hard/base points. Extras include only already earned points. */
int gg_point_budget(const gg_route *route,const gg_skill *skills,size_t count,const gg_character *character,int *skill_extra,int *stat_extra);
gg_stat_advice gg_stage_stats(const gg_route *route,const gg_character *character,const int requirements[4],int target_level);

/* Convert the game tooltip's reverse line order and color codes for normal text widgets. */
void gg_tooltip_plain(const char *source,char *out,size_t size);

/* Ideal level-only sequence. Quest rewards are intentionally excluded. */
typedef struct {int level,skill,rank;} gg_skill_plan_entry;
int gg_skill_timeline(const gg_route *route,const gg_skill *skills,size_t count,int max_level,gg_skill_plan_entry *entries,size_t capacity,size_t *written);
