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

/* Platform-neutral tactical action menu for one human actor against one foe.
 * D-pad navigates, A previews/confirms, B cancels. Previews and cancels never
 * touch the battle; only a confirmed action spends movement/action. */
typedef enum { D20_UI_MENU, D20_UI_MOVE_PREVIEW, D20_UI_ATTACK_PREVIEW } D20UiMode;
typedef enum {
    D20_UI_ITEM_MOVE, D20_UI_ITEM_ATTACK, D20_UI_ITEM_DASH, D20_UI_ITEM_END,
    D20_UI_ITEM_COUNT
} D20UiItem;
typedef enum {
    D20_UI_KEY_NONE, D20_UI_KEY_UP, D20_UI_KEY_DOWN, D20_UI_KEY_LEFT,
    D20_UI_KEY_RIGHT, D20_UI_KEY_A, D20_UI_KEY_B
} D20UiKey;
typedef enum {
    D20_UI_EVENT_NONE, D20_UI_EVENT_CURSOR, D20_UI_EVENT_PREVIEW_MOVE,
    D20_UI_EVENT_PREVIEW_ATTACK, D20_UI_EVENT_CANCELLED, D20_UI_EVENT_MOVED,
    D20_UI_EVENT_ATTACKED, D20_UI_EVENT_DASHED, D20_UI_EVENT_ENDED_TURN,
    D20_UI_EVENT_REJECTED, D20_UI_EVENT_BONUS, D20_UI_EVENT_INSPECT, D20_UI_EVENT_POTION,
    D20_UI_EVENT_COMMAND, D20_UI_EVENT_FOLLOWER_SELECTED, D20_UI_EVENT_TRAINER_SELECTED,
    D20_UI_EVENT_DODGED
} D20UiEvent;
typedef enum {
    D20_UI_WHY_NONE, D20_UI_WHY_NOT_TURN, D20_UI_WHY_NO_MOVEMENT,
    D20_UI_WHY_UNREACHABLE, D20_UI_WHY_NO_ACTION, D20_UI_WHY_OUT_OF_RANGE,
    D20_UI_WHY_BLOCKED, D20_UI_WHY_NO_BONUS, D20_UI_WHY_USED, D20_UI_WHY_FULL_HP, D20_UI_WHY_UNAVAILABLE, D20_UI_WHY_NO_STOCK
} D20UiReason;
#define D20_FOLLOWER_MOVE_LIMIT 4
typedef struct {
    uint8_t mode, item, cursorX, cursorY, reachCount;
    int8_t actor, target, owner, follower;
    uint8_t selectedMove, commandUsesBonus;
    uint8_t followerMoveCount, followerMoves[D20_FOLLOWER_MOVE_LIMIT];
    uint8_t reason;
    uint8_t page, command, row, windUsed, healed, healFaces[2];
    uint8_t spentMovement, spentAction; /* last confirmed action only */
    D20Attack attack;                   /* last confirmed attack roll */
    uint8_t dist[D20_H][D20_W];         /* move preview costs */
    bool deferMoveEffects;              /* Optional native field-animation handshake. */
    D20PendingAttack pending;
} D20Ui;
void d20_ui_init(D20Ui *ui, int actor, int target);
/* Map adapters supply only supported, actually known moves, in party order. */
void d20_ui_set_follower(D20Ui *ui, int follower, const D20Move *moves, unsigned count);
/* Menu back to its start-of-turn state; keeps no preview. */
void d20_ui_new_turn(D20Ui *ui);
D20UiEvent d20_ui_press(D20Ui *ui, D20Battle *b, D20UiKey key);
typedef enum { D20_PAGE_COMMANDS, D20_PAGE_ACTION, D20_PAGE_BONUS,
               D20_PAGE_ITEMS, D20_PAGE_INSPECT, D20_PAGE_WIND_CONFIRM, D20_PAGE_POTION_CONFIRM,
               D20_PAGE_COMMAND_CONFIRM, D20_PAGE_FOLLOWER } D20UiPage;
/* Fixed row-major 2-column command grid; submenus do not mutate battle. */
typedef enum { D20_CMD_ACTION, D20_CMD_BONUS, D20_CMD_MOVE,
               D20_CMD_ITEMS, D20_CMD_INSPECT, D20_CMD_END } D20UiCommand;
D20UiEvent d20_ui_battle_menu_press(D20Ui *ui, D20Battle *b, D20UiKey key);
D20UiReason d20_ui_potion_status(const D20Ui *ui, const D20Battle *b);
D20UiReason d20_ui_wind_status(const D20Ui *ui, const D20Battle *b);
D20UiReason d20_ui_command_status(const D20Ui *ui, const D20Battle *b, bool bonus);
#endif
