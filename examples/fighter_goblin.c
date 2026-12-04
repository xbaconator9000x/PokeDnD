/* Pokemon-free tactical scenario using only the portable C99 rules core. */
#include "d20.h"
#include <stdio.h>

int main(void)
{
    D20Battle battle;
    D20ActorTemplate fighter = {{16, 12, 14, 10, 10, 10}, 30, 2, 26, 16};
    D20ActorTemplate goblin = {{8, 14, 10, 10, 8, 8}, 30, 2, 12, 13};
    int hero, foe;
    d20_init(&battle, 0xF17E);
    hero = d20_add(&battle, HUMAN, -1, 2, 4, true);
    foe = d20_add(&battle, ENEMY, -1, 7, 4, true);
    if (hero < 0 || foe < 0 || !d20_apply_template(&battle, hero, &fighter) ||
        !d20_apply_template(&battle, foe, &goblin) || !d20_start(&battle)) return 1;
    for (int turns = 0; battle.outcome == FIGHTING && turns < 30; turns++) {
        int actor = d20_current(&battle), target = actor == hero ? foe : hero;
        while (d20_engagement_distance(&battle, actor, target) > 0 &&
               d20_approach(&battle, actor, target)) { }
        if (d20_attack_status(&battle, actor, target, TACKLE) == D20_ATTACK_OK) {
            D20Attack attack = d20_attack(&battle, actor, target, TACKLE);
            printf("Round %u: %s rolls %d, hits %d, deals %d\n", battle.round,
                   actor == hero ? "Fighter" : "Goblin", attack.natural,
                   attack.hit, attack.damage);
        }
        if (battle.outcome == FIGHTING && !d20_next(&battle)) return 2;
    }
    printf("Outcome: %s (fighter HP %d, goblin HP %d)\n",
           battle.outcome == ALLIES_WIN ? "Fighter wins" :
           battle.outcome == ENEMIES_WIN ? "Goblin wins" : "Unresolved",
           battle.units[hero].hp, battle.units[foe].hp);
    return battle.outcome == FIGHTING ? 3 : 0;
}
