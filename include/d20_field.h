#ifndef POKEDND_D20_FIELD_H
#define POKEDND_D20_FIELD_H
#include "d20.h"

typedef bool (*D20Blocked)(int worldX, int worldY, void *ctx);
typedef struct {
    int originX, originY;
    int centerX, centerY;
} D20FieldProjection;
typedef struct {
    int human, pokemon, enemy;
} D20FieldEncounter;

/* Metatile conversion and collision projection; independent of rendering. */
bool d20_field_project(D20Battle *b, D20FieldProjection *p,
                       int worldX, int worldY, D20Blocked blocked, void *ctx);
bool d20_field_to_world(const D20FieldProjection *p, int x, int y, int *wx, int *wy);
bool d20_field_to_local(const D20FieldProjection *p, int wx, int wy, int *x, int *y);
/* Bind an encounter to an existing world NPC tile, never a fabricated spawn. */
bool d20_field_spawn_existing(D20Battle *b, const D20FieldProjection *p,
                              D20FieldEncounter *ids, int enemyWorldX,
                              int enemyWorldY);
/* Pokemon-free variant of the above: Fighter vs Goblin, ids->pokemon == -1. */
bool d20_field_spawn_existing_human(D20Battle *b, const D20FieldProjection *p,
                                    D20FieldEncounter *ids, int enemyWorldX,
                                    int enemyWorldY);
bool d20_field_spawn_demo(D20Battle *b, const D20FieldProjection *p,
                          D20FieldEncounter *ids);

/* Pokemon-free host fixture (not an Emerald map): Fighter vs Goblin using only
 * HUMAN and ENEMY actors. ids->pokemon is set to -1. Needs a clear area
 * around the projection centre; otherwise nothing is added. */
typedef enum { D20_FIELD_FIXTURE_WIN, D20_FIELD_FIXTURE_LOSE } D20FieldFixture;
typedef struct {
    unsigned int turns, ally_turns, enemy_turns, attacks;
    unsigned int ally_moved, enemy_moved; /* tiles of movement spent */
} D20FieldReport;
typedef struct {
    int outcome;               /* D20Result */
    bool hero_alive, foe_alive;
    int hero_hp;
    int hero_world_x, hero_world_y; /* tile the field adapter restores the player to */
    int foe_world_x, foe_world_y;   /* foe's final tile; keep the NPC only if foe_alive */
} D20FieldReturn;
bool d20_field_spawn_human_fixture(D20Battle *b, const D20FieldProjection *p,
                                   D20FieldEncounter *ids, D20FieldFixture fixture);
/* Scripted turn for the current actor (approach nearest foe, attack, end turn). */
bool d20_field_auto_turn(D20Battle *b, D20FieldReport *report);
/* Run auto turns until a terminal outcome or maxTurns; false if still fighting. */
bool d20_field_run(D20Battle *b, unsigned int maxTurns, D20FieldReport *report);
/* Hand terminal state back to the field adapter; false while still fighting. */
bool d20_field_finish(const D20Battle *b, const D20FieldProjection *p,
                      const D20FieldEncounter *ids, D20FieldReturn *out);
#endif
