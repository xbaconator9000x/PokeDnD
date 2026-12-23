#ifndef POKEDND_EMERALD_HUD_H
#define POKEDND_EMERALD_HUD_H

#include "d20.h"
#include "pokednd_roll_anim.h"
u8 PokeDnD_DiceMode(void);
void PokeDnD_DicePanel(const DiceShow *show, bool8 land);
#include "d20_field.h"

/* Field-only display: no new Pokémon assets, menus or persistent state.
 * battleMenu selects the shared Emerald-style tactical presentation. */
bool8 PokeDnD_HudOpen(const D20Battle *battle, int human, int pokemon, int enemy, bool8 battleMenu, const u8 *followerName);
const u8 *PokeDnD_HudMoveName(D20Move move);
u32 PokeDnD_HudNameTag(bool8 enemy);
void PokeDnD_HudTactical(const D20Battle *battle, const D20Ui *ui);
void PokeDnD_HudRedraw(const D20Battle *battle);
void PokeDnD_HudMoveStage(D20Move move, const D20Unit *target);
void PokeDnD_HudMessage(const u8 *message);
void PokeDnD_HudAttack(const u8 *move, D20Attack attack);
void PokeDnD_LogAttack(u16 round, int actor, int target, D20Move move, const D20Attack *attack);
void PokeDnD_LogHeal(u16 round, const D20Ui *ui);
bool8 PokeDnD_RollInput(u16 keys, const D20Battle *b, const D20Ui *ui);
void PokeDnD_HudClose(void);
void PokeDnD_HudAbandon(void);

#endif // POKEDND_EMERALD_HUD_H
