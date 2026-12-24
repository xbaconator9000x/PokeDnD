#ifndef POKEDND_ROLL_ANIM_H
#define POKEDND_ROLL_ANIM_H

#include "d20.h"

/* The animation consumes a copy. There is deliberately no RNG or battle pointer. */
enum DiceMode { DICE_FULL, DICE_QUICK, DICE_OFF };
enum DiceStep { DICE_SPIN, DICE_LAND, DICE_HOLD, DICE_DONE };
typedef struct {
    D20Attack result;
    uint8_t mode, time, count, sides, face[4], actor, target;
    bool active, heal, damage;
} DiceShow;

static inline bool DiceBegin(DiceShow *s, unsigned mode, int actor, int target,
                             const D20Attack *r, bool heal)
{
    if (mode >= DICE_OFF || s->active || (!heal && !r->legal)) return false;
    *s = (DiceShow){.result = *r, .mode = mode, .actor = actor, .target = target,
                    .active = true, .heal = heal, .damage = heal};
    return true;
}

static inline enum DiceStep DiceTick(DiceShow *s, bool skip)
{
    if (!s->active) return DICE_DONE;
    const int spin = s->mode == DICE_QUICK ? 0 : s->damage ? 24 : 36;
    const int end = spin + (s->mode == DICE_QUICK ? 30 : 42);
    const D20Attack *r = &s->result;
    if (skip && s->time < spin) s->time = spin;
    else if (skip && s->time > spin) s->time = end;
    if (s->time >= end) {
        if (s->damage || !r->damage_count) {
            s->active = false;
            return DICE_DONE;
        }
        s->damage = true;
        s->time = 0;
        s->count = 0;
        return DICE_HOLD;
    }
    if (!s->time || !s->count) {
        s->count = s->damage ? r->damage_count : r->second_roll ? 2 : 1;
        s->sides = s->damage ? r->damage_sides : 20;
        if (!s->count || s->count > 4 ||
            !(s->sides == 4 || s->sides == 6 || s->sides == 8 ||
              s->sides == 10 || s->sides == 12 || s->sides == 20)) {
            s->active = false;
            return DICE_DONE;
        }
        for (unsigned i = 0; i < s->count; i++) {
            s->face[i] = s->damage ? r->faces[i] : i ? r->second_roll : r->first_roll;
            if (!s->face[i] || s->face[i] > s->sides) {
                s->active = false;
                return DICE_DONE;
            }
        }
    }
    int frame = s->time++;
    return frame == spin ? DICE_LAND : frame < spin ? DICE_SPIN : DICE_HOLD;
}
#endif
