#ifndef POKEDND_D20_H
#define POKEDND_D20_H
#include <stdbool.h>
#include <stdint.h>
#define D20_W 12
#define D20_H 10
#define D20_MAX 20
/* Tactical scale: one orthogonal map tile is five feet. */
#define D20_FEET_PER_TILE 5
typedef enum { STR, DEX, CON, INT, WIS, CHA, ABILITIES } D20Stat;
typedef enum { HUMAN, POKEMON, ENEMY } D20Role;
typedef enum { TACKLE, QUICK_ATTACK, THUNDERBOLT, SLEEP_POWDER, VINE_WHIP, D20_MOVE_COUNT } D20Move;
typedef enum { FIGHTING, ALLIES_WIN, ENEMIES_WIN } D20Result;
typedef struct {
    int8_t x, y, owner;
    uint8_t role, team, stats[ABILITIES], speed, proficiency;
    int16_t hp, max_hp, ac, initiative;
    uint8_t deployed, asleep, action, bonus, reaction, movement;
    uint8_t commanded, dodging; /* Pokemon: commanded once per trainer turn, else Dodge */
    uint16_t ready_round;
    uint8_t healing_potions; /* encounter inventory; not a turn resource */
} D20Unit;
typedef struct {
    char map[D20_H][D20_W];
    D20Unit units[D20_MAX];
    int8_t order[D20_MAX], cursor;
    int8_t selected; /* human/enemy turn owner, or commanded Pokemon */
    uint8_t count, order_count, started, outcome;
    uint8_t max_trainers, max_pokemon_per_trainer; /* Campaign policy, not fixed rules. */
    uint16_t round;
    uint32_t rng;
} D20Battle;
typedef struct {
    bool legal, hit, crit;
    int natural, total, damage;
    int second_roll; /* 0 normally; the second d20 when Dodge imposed disadvantage */
    /* Presentation evidence. Store faces before disadvantage and HP caps. */
    uint8_t first_roll, damage_count, damage_sides, faces[4];
    int8_t damage_mod;
    int16_t threshold;
    bool saving_throw;
} D20Attack;
typedef struct {
    D20Attack result;
    uint8_t target, move;
    bool active;
} D20PendingAttack;
/* Creator-defined actor template. No species or copyrighted rules data embedded. */
typedef struct {
    uint8_t stats[ABILITIES];
    uint8_t speed_feet, proficiency;
    int16_t hp, ac;
} D20ActorTemplate;
/* Only before combat. Invalid templates leave the actor unchanged. */
bool d20_apply_template(D20Battle *b, int actor, const D20ActorTemplate *template_data);
void d20_init(D20Battle *b, uint32_t seed);
/* Set before adding actors; limits are validated against the current roster. */
bool d20_party_limits(D20Battle *b, unsigned int trainers, unsigned int pokemon_per_trainer);
int d20_add(D20Battle *b, D20Role role, int owner, int x, int y, bool deployed);
bool d20_wall(D20Battle *b, int x, int y, bool blocked);
int d20_mod(int ability_score);
int d20_roll(D20Battle *b, int sides);
bool d20_start(D20Battle *b);
int d20_current(const D20Battle *b);
int d20_actor(const D20Battle *b);
bool d20_select(D20Battle *b, int actor);
bool d20_command(D20Battle *b, int owner, int pokemon, bool spendBonus);
bool d20_next(D20Battle *b);
/* Read-only scheduler preview: the current turn owner followed by the owners
 * d20_next would hand control to, one pass over the order and never more than
 * max. Mirrors d20_next eligibility; changes no state and rolls no dice. */
unsigned d20_turn_preview(const D20Battle *b, int8_t *units, unsigned max);
bool d20_deploy(D20Battle *b, int owner, int pokemon, int x, int y);
/* Convert a speed in feet to whole traversable tiles (round down). */
uint8_t d20_speed_tiles(unsigned int feet);
bool d20_dodge(D20Battle *b, int actor);
bool d20_dash(D20Battle *b, int actor);
bool d20_walk(D20Battle *b, int actor, int x, int y);
/* Read-only preview of d20_walk: dist[y][x] is the walking cost of every tile
 * the actor can enter with its remaining movement, else D20_UNREACHABLE. The
 * actor's own tile is not reachable. Returns the reachable tile count. */
#define D20_UNREACHABLE 255
int d20_reach(const D20Battle *b, int actor, uint8_t dist[D20_H][D20_W]);
/* Take one legal step along a shortest traversable route toward a target. */
bool d20_approach(D20Battle *b, int actor, int target);
/* Shortest traversable distance to an adjacent attack tile; -1 if unreachable. */
int d20_engagement_distance(const D20Battle *b, int actor, int target);
bool d20_los(const D20Battle *b, int x0, int y0, int x1, int y1);
typedef enum {
    D20_ATTACK_OK, D20_ATTACK_INVALID, D20_ATTACK_NOT_TURN,
    D20_ATTACK_NO_ACTION, D20_ATTACK_INVALID_TARGET,
    D20_ATTACK_OUT_OF_RANGE, D20_ATTACK_BLOCKED
} D20AttackStatus;
/* Orthogonal tile distance for a move; 0 means an invalid move. */
uint8_t d20_move_reach(D20Move move);
/* Pure legality query: never consumes an action or advances the RNG. */
D20AttackStatus d20_attack_status(const D20Battle *b, int actor, int target, D20Move move);
/* Count success in 400 equally likely d20 pairs, including both Dodge dice.
 * For saves success means the target fails. Damage is before crit and HP cap. */
typedef struct {
    int16_t modifier, threshold;
    uint16_t successes;
    int8_t damage_mod;
    uint8_t dice, sides;
    bool save, disadvantage;
} D20Forecast;
D20AttackStatus d20_forecast(const D20Battle *b, int actor, int target, D20Move move, D20Forecast *out);
/* Begin commits the action and rolls but leaves target HP/status untouched.
 * Resolve consumes the pending attack once. Initialize pending to zero. */
bool d20_attack_begin(D20Battle *b, int actor, int target, D20Move move, D20PendingAttack *pending);
bool d20_attack_resolve(D20Battle *b, D20PendingAttack *pending);
D20Attack d20_attack(D20Battle *b, int actor, int target, D20Move move);
#endif
