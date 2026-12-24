/*
 * PokeDnD tactical overworld hook for pinned pokeemerald-expansion.
 * Original homebrew integration code. Includes original generated dice art.
 *
 * L+R+START on the field triggers a one-human/one-Pikachu/one-Rocket encounter.
 * In combat the human and Pokemon share one initiative. A human deploys with
 * A, commands via L=Action or R=Bonus Action, or attacks via START.
 * A commanded Pokemon uses A=Thunderbolt or R=Quick Attack. B selects human
 * again, then ends the trainer turn. Uncommanded Pokemon Dodges automatically.
 * SELECT cancels without changing the map or save.
 *
 * This is a debug encounter, not a replacement for normal Pokemon battles.
 */
#include "global.h"
#include "constants/rgb.h"
#include "constants/songs.h"
#include "graphics.h"
#include "sound.h"
#include "d20.h"
#include "d20_field.h"
#include "pokednd_hud.h"
#include "pokednd_dice.h"
#include "event_object_movement.h"
#include "field_control_avatar.h"
#include "field_player_avatar.h"
#include "fieldmap.h"
#include "main.h"
#include "pokemon.h"
#include "party_menu.h"
#include "constants/moves.h"
#include "sprite.h"
#include "script.h"
#include "constants/event_objects.h"
#include "constants/event_object_movement.h"

#ifdef POKEDND_NATIVE_REPLAY_ROCKET
/* Read-only stack sampling: linker symbols are emitted by instrument_stack.
 * This is the deepest SP observed at the field callback, NOT a whole-program
 * high-water mark. Never paint a live stack or claim unsampled frames. */
extern u8 __pokednd_stack_low[];
extern u8 __pokednd_stack_top[];
/* IRQ capacity is linker-grounded, but IRQ usage remains unmeasured.
 * Never switch CPU modes or paint a live IRQ stack from field code. */
extern u8 __pokednd_irq_low[];
extern u8 __pokednd_irq_top[];
EWRAM_DATA volatile u32 gPokeDnDIrqStackCapacity;
EWRAM_DATA volatile u32 gPokeDnDIrqStackBoundsInvalid;
static void PokeDnD_CheckIrqStackBounds(void)
{
    u32 low = (u32)__pokednd_irq_low;
    u32 top = (u32)__pokednd_irq_top;
    /* A changed pinned layout must invalidate native resource evidence. */
    if (low >= top || (low & 3u) || (top & 3u) ||
        top - low != 352u || low != (u32)__pokednd_stack_top)
    {
        gPokeDnDIrqStackBoundsInvalid = 1u;
        gPokeDnDIrqStackCapacity = 0u;
        return;
    }
    if (gPokeDnDIrqStackBoundsInvalid)
        return;
    if (gPokeDnDIrqStackCapacity != 0u &&
        gPokeDnDIrqStackCapacity != top - low)
    {
        gPokeDnDIrqStackBoundsInvalid = 1u;
        gPokeDnDIrqStackCapacity = 0u;
        return;
    }
    gPokeDnDIrqStackCapacity = top - low;
}

EWRAM_DATA volatile u32 gPokeDnDStackSamplePeak;
EWRAM_DATA volatile u32 gPokeDnDStackSampleCount;
EWRAM_DATA volatile u32 gPokeDnDStackSampleInvalid;
/* Minimum unused stack space at sampled field callbacks. This is not an IRQ
 * measurement or an unsampled whole-program high-water mark. */
EWRAM_DATA volatile u32 gPokeDnDStackSampleMinFree;
static void PokeDnD_SampleSystemStack(void)
{
    PokeDnD_CheckIrqStackBounds();
    /* IRQ linker-boundary corruption invalidates the entire stack sample.
     * Do not continue recording apparently healthy system-stack evidence
     * after the companion IRQ stack capacity check has failed. */
    if (gPokeDnDIrqStackBoundsInvalid || gPokeDnDIrqStackCapacity != 352u)
    {
        gPokeDnDStackSampleInvalid = 1u;
        return;
    }
    u32 sp;
    u32 low = (u32)__pokednd_stack_low;
    u32 top = (u32)__pokednd_stack_top;
    u32 depth;
    __asm__ volatile ("mov %0, sp" : "=r" (sp));
    /* The ARM system stack is word-aligned. Reject impossible bounds,
     * misaligned samples, poisoned counters and inconsistent prior peaks.
     * Never repair invalid evidence by clamping it to a plausible value. */
    if (low >= top || (low & 3u) || (top & 3u) ||
        sp < low || sp > top || (sp & 3u) ||
        gPokeDnDStackSampleCount == 0xFFFFFFFFu ||
        /* Reserve 256 bytes for transient frames below the observed SP.
         * A sample crossing this guard poisons the replay immediately;
         * host-side validation must not be the first line of defence. */
        top - low < 1280u ||
        sp - low < 256u ||
        gPokeDnDStackSamplePeak > top - low - 256u ||
        (gPokeDnDStackSampleCount == 0u &&
         (gPokeDnDStackSamplePeak != 0u || gPokeDnDStackSampleMinFree != 0u)) ||
        /* Reject corrupted prior extrema BEFORE updating either value.
         * Otherwise a later deeper sample could accidentally conceal a
         * damaged minimum-free counter and launder invalid replay data. */
        (gPokeDnDStackSampleCount != 0u &&
         (gPokeDnDStackSampleMinFree < 256u ||
          gPokeDnDStackSampleMinFree > top - low ||
          gPokeDnDStackSampleMinFree != top - low - gPokeDnDStackSamplePeak)))
    {
        gPokeDnDStackSampleInvalid = 1;
        return;
    }
    if (gPokeDnDStackSampleInvalid)
        return;
    depth = (u32)(top - sp);
    if (gPokeDnDStackSampleCount == 0u ||
        sp - low < gPokeDnDStackSampleMinFree)
        gPokeDnDStackSampleMinFree = sp - low;
    if (depth > gPokeDnDStackSamplePeak)
        gPokeDnDStackSamplePeak = depth;
    /* The two sampled extrema must describe the same downward-growing stack. */
    if (gPokeDnDStackSampleMinFree != top - low - gPokeDnDStackSamplePeak)
    {
        gPokeDnDStackSampleInvalid = 1;
        return;
    }
    gPokeDnDStackSampleCount++;
}

#endif /* POKEDND_NATIVE_REPLAY_ROCKET */

/* These local IDs are reserved only while this debug fight is active. */
#define D20_ROCKET_LOCAL_ID 231
#define D20_PIKACHU_LOCAL_ID 232
/* Replay-only authored Oldale object event (index 6 of the map, local ID 6). */
#define D20_GOBLIN_LOCAL_ID 6
#define D20_GOBLIN_GFX NUM_OBJ_EVENT_GFX
#define D20_DEBUG_CHORD (L_BUTTON | R_BUTTON | START_BUTTON)
/* Explicit optional debug variants: hold UP or DOWN with L+R+START.
 * These create low-HP *starting positions*, not scripted wins/losses.
 * Damage, accuracy and battle outcome still run through the D20 engine. */
#define D20_SCENARIO_STANDARD 0
#define D20_SCENARIO_VICTORY 1
#define D20_SCENARIO_DEFEAT 2

/* Exported native probe: 0=idle, 1=started, 2=deployed, 3=turn,
 * 4=cancelled, 5=completed. Never interpret screenshots as this state. */
EWRAM_DATA volatile u32 gPokeDnDDiagnosticState;
/* Sticky milestones: 0=start, 1=deploy, 2=turn, 3=cancel, 4=finish,
 * 5=trainer-command, 6=Pokemon attack, 7=uncommanded Dodge. Unlike the last-state register, intermediate
 * transitions remain inspectable after the replay has moved on. */
EWRAM_DATA volatile u32 gPokeDnDMilestones;
/* Nonzero rejection codes make a vanilla-only replay actionable:
 * 1 field controls locked, 2 projection/spawn, 3 world coordinate,
 * 4 Rocket ID collision, 5 Pikachu ID collision, 6 sprite allocation,
 * 7 initiative start. A successful activation clears this value. */
EWRAM_DATA volatile u32 gPokeDnDStartFailure;
/* Incremented only when the native field input hook actually sees the chord.
 * A zero value distinguishes input/hook failures from encounter rejection. */
EWRAM_DATA volatile u32 gPokeDnDTriggerCount;
/* Distinguish genuine facing-A NPC encounters from the debug chord.
 * Count accepted encounters only, not rejected inputs or nearby actors. */
EWRAM_DATA volatile u32 gPokeDnDNaturalEncounterCount;
EWRAM_DATA volatile u32 gPokeDnDLastNaturalLocalId;
/* Native lifecycle evidence: original Rocket survives cleanup on its map,
 * retaining its local ID, graphics and original tile. 1=preserved,
 * 2=identity lost, 3=map changed (not safe to inspect recycled slots). */
EWRAM_DATA volatile u32 gPokeDnDNaturalCleanupStatus;
/* Increment only after native Emerald accepts a new D-pad input following
 * D20 cancellation AND the player's true map tile subsequently changes.
 * A frame difference or key injection alone must not pass this check. */
EWRAM_DATA volatile u32 gPokeDnDPostCancelMoves;
/* Actual result is written only by the core's D20Result transition.
 * Acknowledgements occur only after a distinct confirmation input. */
EWRAM_DATA volatile u32 gPokeDnDLastOutcome;
EWRAM_DATA volatile u32 gPokeDnDLastHumanHp;
EWRAM_DATA volatile u32 gPokeDnDLastEnemyHp;
EWRAM_DATA volatile u32 gPokeDnDOutcomeAcks;
/* Native display-only hit reaction evidence; never substitute for damage. */
EWRAM_DATA volatile u32 gPokeDnDImpactStarts;
EWRAM_DATA volatile u32 gPokeDnDImpactFrames;
/* Native evidence: count successful Dash actions and resulting tile budget. */
EWRAM_DATA volatile u32 gPokeDnDDashCount;
EWRAM_DATA volatile u32 gPokeDnDLastDashMovement;
/* Pokemon-free Fighter vs Goblin evidence, written only by the live adapter.
 * State: 0 idle, 1 entered, 2 moved, 3 attacked, 4 resolved, 5 returned.
 * Roles are the D20 roles of the two actors; Pokemon id is 0xFFFFFFFF when
 * the encounter has no Pokemon unit. Name tags are the HUD's own charmap
 * bytes; steps/attacks count legal core actions, never injected inputs. */
EWRAM_DATA volatile u32 gPokeDnDFgState;
EWRAM_DATA volatile u32 gPokeDnDFgHumanRole;
EWRAM_DATA volatile u32 gPokeDnDFgEnemyRole;
EWRAM_DATA volatile u32 gPokeDnDFgPokemonId;
EWRAM_DATA volatile u32 gPokeDnDFgUnitCount;
EWRAM_DATA volatile u32 gPokeDnDFgHumanTag;
EWRAM_DATA volatile u32 gPokeDnDFgEnemyTag;
EWRAM_DATA volatile u32 gPokeDnDFgSteps;
EWRAM_DATA volatile u32 gPokeDnDFgAttacks;
EWRAM_DATA volatile u32 gPokeDnDFgEnemyAttacks;
EWRAM_DATA volatile u32 gPokeDnDFgCompletions;
EWRAM_DATA volatile u32 gPokeDnDTacticMenu;
EWRAM_DATA volatile u32 gPokeDnDTacticBudget;
EWRAM_DATA volatile u32 gPokeDnDTacticEvent;
EWRAM_DATA volatile u32 gPokeDnDTacticWorld;
/* Live scheduler mirrors, written by the native turn loop from d20 state.
 * Order: active role | next role << 8 | round << 16 | ribbon slots << 24.
 * Counts: Goblin turns begun | Goblin turns acted << 8 | Fighter turns
 * regained << 16 | Goblin HUD draws << 24. Budget words: movement | Action
 * << 8 | Bonus << 16 | movement limit << 24. Rollover is the Fighter budget
 * captured at the instant the scheduler returned control to the Fighter.
 * Ui: page | command << 8 | row << 16 | mode << 24. */
EWRAM_DATA volatile u32 gPokeDnDTurnOrder;
EWRAM_DATA volatile u32 gPokeDnDTurnCounts;
EWRAM_DATA volatile u32 gPokeDnDTurnBudget;
EWRAM_DATA volatile u32 gPokeDnDTurnRollover;
EWRAM_DATA volatile u32 gPokeDnDTurnUi;
/* Pixel-exact 4bpp OBJ corner brackets; no external art. */
static const u8 sBoardCuePixels[] ALIGNED(4) = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x11, 0x11, 0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00,
    0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x11, 0x11, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00,
    0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x11, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x11, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x22, 0x22, 0x20, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00,
    0x20, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x22, 0x22, 0x22, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00,
    0x20, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x22, 0x22, 0x22, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x02, 0x22, 0x22, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x33, 0x33, 0x00, 0x30, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00, 0x00,
    0x30, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x33, 0x33, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03,
    0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00, 0x00,
    0x30, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00, 0x00, 0x00, 0x33, 0x33, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03,
    0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x03, 0x00, 0x33, 0x33, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static EWRAM_DATA D20Ui sTactical;
static EWRAM_DATA DiceShow sDice;
static EWRAM_DATA bool8 sTacticalShown;
static EWRAM_DATA u8 sStepFrames;
static EWRAM_DATA u8 sStepSpriteId, sStepObjectId, sWalkObjectId;
static EWRAM_DATA s16 sStepBaseX, sStepBaseY, sStepDx, sStepDy;
static EWRAM_DATA u8 sWalkCells[D20_W * D20_H];
static EWRAM_DATA u8 sWalkLeft;
static EWRAM_DATA u8 sWalkX, sWalkY;
static void BeginNextWalkCell(void);
static EWRAM_DATA u16 sEnemyGfx;
static EWRAM_DATA bool8 sFighterGoblin;
static EWRAM_DATA bool8 sUsesBattleMenu;
static EWRAM_DATA u8 sImpactObjectId;
static EWRAM_DATA u8 sImpactSpriteId;
static EWRAM_DATA u8 sImpactLocalId;
static EWRAM_DATA u8 sImpactMapGroup;
static EWRAM_DATA u8 sImpactMapNum;
static EWRAM_DATA u8 sImpactRemaining;
static EWRAM_DATA bool8 sImpactCritical;
static EWRAM_DATA s16 sImpactBaseX2;
static EWRAM_DATA bool8 sResultShown;
static EWRAM_DATA bool8 sWatchPostCancelMove;
static EWRAM_DATA bool8 sSawPostCancelDpad;
static EWRAM_DATA u8 sPostCancelMapGroup;
static EWRAM_DATA u8 sPostCancelMapNum;
static EWRAM_DATA s16 sPostCancelX;
static EWRAM_DATA s16 sPostCancelY;
static EWRAM_DATA D20Battle sBattle;
static EWRAM_DATA D20FieldProjection sProjection;
static EWRAM_DATA D20FieldEncounter sUnits;
static EWRAM_DATA u8 sRocketObjectId;
static EWRAM_DATA bool8 sRocketIsExisting;
static EWRAM_DATA u8 sRocketOriginalLocalId;
static EWRAM_DATA s16 sRocketOriginalX;
static EWRAM_DATA s16 sRocketOriginalY;
static EWRAM_DATA u8 sPokemonObjectId;
static EWRAM_DATA u8 sActive;
static EWRAM_DATA u8 sMapGroup;
static EWRAM_DATA u8 sMapNum;
static EWRAM_DATA u8 sElevation;
static EWRAM_DATA s16 sEntryX;
static EWRAM_DATA s16 sEntryY;
static EWRAM_DATA bool8 sFrozenByD20[OBJECT_EVENTS_COUNT];
static EWRAM_DATA u8 sFrozenLocalId[OBJECT_EVENTS_COUNT];

/* A lightweight physical shake of the *existing* Emerald actor sprite.
 * Verify both the object-event identity and its sprite binding every frame,
 * since map warps and unrelated scripts can recycle either slot. */
static struct Sprite *GetImpactSprite(void)
{
    struct ObjectEvent *obj;
    if (!sImpactRemaining || sImpactObjectId >= OBJECT_EVENTS_COUNT)
        return NULL;
    obj = &gObjectEvents[sImpactObjectId];
    if (!obj->active || obj->localId != sImpactLocalId ||
        obj->mapGroup != sImpactMapGroup ||
        obj->mapNum != sImpactMapNum ||
        obj->spriteId != sImpactSpriteId ||
        sImpactSpriteId >= MAX_SPRITES || !gSprites[sImpactSpriteId].inUse)
        return NULL;
    return &gSprites[sImpactSpriteId];
}
static void EndImpact(void)
{
    struct Sprite *sprite = GetImpactSprite();
    if (sprite)
        sprite->x2 = sImpactBaseX2;
    sImpactRemaining = 0;
}
static void TickImpact(void)
{
    /* 32 native frames, 8-frame oscillation, with no extra assets or DMA. */
    static const s8 sOffsets[] = { 0, 1, 3, 1, 0, -1, -3, -1 };
    struct Sprite *sprite = GetImpactSprite();
    s16 offset;
    if (!sImpactRemaining)
        return;
    if (!sprite) {
        sImpactRemaining = 0;
        return;
    }
    offset = sOffsets[(32 - sImpactRemaining) % ARRAY_COUNT(sOffsets)];
    if (sImpactCritical)
        offset *= 2;
    sprite->x2 = sImpactBaseX2 + offset;
    if (offset)
        gPokeDnDImpactFrames++;
    if (--sImpactRemaining == 0)
        sprite->x2 = sImpactBaseX2;
}
static void StartImpact(int target, D20Attack attack)
{
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
    /* Observe the live system SP at this combat phase; never write stack memory. */
    PokeDnD_SampleSystemStack();
#endif
    struct ObjectEvent *obj;
    u8 objectId;
    if (!attack.legal || !attack.hit || attack.damage <= 0)
        return;
    EndImpact();
    if (target == sUnits.human)
        objectId = gPlayerAvatar.objectEventId;
    else if (target == sUnits.pokemon)
        objectId = sPokemonObjectId;
    else if (target == sUnits.enemy)
        objectId = sRocketObjectId;
    else
        return;
    if (objectId >= OBJECT_EVENTS_COUNT)
        return;
    obj = &gObjectEvents[objectId];
    if (!obj->active || obj->spriteId >= MAX_SPRITES ||
        !gSprites[obj->spriteId].inUse ||
        obj->mapGroup != sMapGroup || obj->mapNum != sMapNum)
        return;
    sImpactObjectId = objectId;
    sImpactSpriteId = obj->spriteId;
    sImpactLocalId = obj->localId;
    sImpactMapGroup = obj->mapGroup;
    sImpactMapNum = obj->mapNum;
    sImpactBaseX2 = gSprites[obj->spriteId].x2;
    sImpactCritical = attack.crit;
    sImpactRemaining = 32;
    gPokeDnDImpactStarts++;
}
static int AbsCoord(int a) { return a < 0 ? -a : a; }
static int DistanceTo(int a, int b)
{
    D20Unit *u = &sBattle.units[a];
    D20Unit *v = &sBattle.units[b];
    return AbsCoord(u->x - v->x) + AbsCoord(u->y - v->y);
}
static bool D20MapBlocked(int wx, int wy, void *ctx)
{
    (void)ctx;
    if (!AreCoordsInsidePlayerMap(wx, wy) || MapGridGetCollisionAt(wx, wy))
        return true;
    /* Honour existing world actors, not only metatile passability. */
    for (int i = 0; i < OBJECT_EVENTS_COUNT; i++) {
        const struct ObjectEvent *obj = &gObjectEvents[i];
        if (obj->active && !obj->isPlayer &&
            obj->currentCoords.x == wx && obj->currentCoords.y == wy)
            return true;
    }
    return false;
}
static void FreezeSurroundingActors(void)
{
    for (int i = 0; i < OBJECT_EVENTS_COUNT; i++) {
        struct ObjectEvent *obj = &gObjectEvents[i];
        sFrozenByD20[i] = FALSE;
        if (!obj->active || i == gPlayerAvatar.objectEventId || obj->frozen)
            continue;
        /* FreezeObjectEvent returns FALSE only when it actually froze the NPC. */
        if (!FreezeObjectEvent(obj)) {
            sFrozenByD20[i] = TRUE;
            sFrozenLocalId[i] = obj->localId;
        }
    }
}
static void ClearBoardCues(void);
static void TickTacticalStep(bool8 finish);
static void TacticalWitness(D20UiEvent event);
static void ResetTurnOrderWitness(void);
static u32 FighterBudgetWord(void);
static void ResetMoveFx(void);

/* One 16x8 marker per deployed field object. Two tiles per HP step.
 * The opening snapshot stays visible until the last die has landed. */
#define D20_HP_TAG 0xD20B
static const u16 sGaugeColors[16] = {
    0, RGB(3,4,7), RGB(13,14,17), RGB(8,27,19), RGB(30,9,9),
    RGB(31,26,9), RGB(27,31,31), RGB(4,16,13), RGB(21,4,6)
};
static const u32 sGaugeTiles[][16] = {
    {0x11111111,0x22222221,0x22222221,0x22222221,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22222231,0x22222231,0x22222271,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22222331,0x22222331,0x22222771,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22223331,0x22223331,0x22227771,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22233331,0x22233331,0x22277771,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22333331,0x22333331,0x22777771,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x23333331,0x23333331,0x27777771,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x0,0x0,0x0,0x11111111,0x12222223,0x12222223,0x12222227,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x0,0x0,0x0,0x11111111,0x12222233,0x12222233,0x12222277,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x0,0x0,0x0,0x11111111,0x12222333,0x12222333,0x12222777,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x0,0x0,0x0,0x11111111,0x12223333,0x12223333,0x12227777,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x0,0x0,0x0,0x11111111,0x12233333,0x12233333,0x12277777,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x0,0x0,0x0,0x11111111,0x12333333,0x12333333,0x12777777,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x0,0x0,0x0,0x11111111,0x13333333,0x13333333,0x17777777,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22222221,0x22222221,0x22222221,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22222241,0x22222241,0x22222281,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22222441,0x22222441,0x22222881,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22224441,0x22224441,0x22228881,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22244441,0x22244441,0x22288881,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22444441,0x22444441,0x22888881,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x24444441,0x24444441,0x28888881,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x0,0x0,0x0,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x0,0x0,0x0,0x11111111,0x12222224,0x12222224,0x12222228,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x0,0x0,0x0,0x11111111,0x12222244,0x12222244,0x12222288,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x0,0x0,0x0,0x11111111,0x12222444,0x12222444,0x12222888,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x0,0x0,0x0,0x11111111,0x12224444,0x12224444,0x12228888,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x0,0x0,0x0,0x11111111,0x12244444,0x12244444,0x12288888,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x0,0x0,0x0,0x11111111,0x12444444,0x12444444,0x12888888,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x0,0x0,0x0,0x11111111,0x14444444,0x14444444,0x18888888,0x11111111,0x0,0x0,0x0},
    {0x11111111,0x22222221,0x22222221,0x22222221,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22222231,0x22222231,0x22222271,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22222331,0x22222331,0x22222771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22223331,0x22223331,0x22227771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22233331,0x22233331,0x22277771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22333331,0x22333331,0x22777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x23333331,0x23333331,0x27777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222223,0x12222223,0x12222227,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222233,0x12222233,0x12222277,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222333,0x12222333,0x12222777,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12223333,0x12223333,0x12227777,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12233333,0x12233333,0x12277777,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12333333,0x12333333,0x12777777,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x33333331,0x33333331,0x77777771,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x13333333,0x13333333,0x17777777,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22222221,0x22222221,0x22222221,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22222241,0x22222241,0x22222281,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22222441,0x22222441,0x22222881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22224441,0x22224441,0x22228881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22244441,0x22244441,0x22288881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x22444441,0x22444441,0x22888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x24444441,0x24444441,0x28888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222222,0x12222222,0x12222222,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222224,0x12222224,0x12222228,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222244,0x12222244,0x12222288,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12222444,0x12222444,0x12222888,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12224444,0x12224444,0x12228888,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12244444,0x12244444,0x12288888,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x12444444,0x12444444,0x12888888,0x11111111,0x555,0x55,0x5},
    {0x11111111,0x44444441,0x44444441,0x88888881,0x11111111,0x55500000,0x55000000,0x50000000,0x11111111,0x14444444,0x14444444,0x18888888,0x11111111,0x555,0x55,0x5},
};
static const struct OamData sGaugeOam = {.shape = 1, .size = 0, .priority = 0};
static void FollowGauge(struct Sprite *bar);
static const struct SpriteTemplate sGaugeTemplate = {
    .tileTag = D20_HP_TAG, .paletteTag = D20_HP_TAG, .oam = &sGaugeOam,
    .anims = gDummySpriteAnimTable, .affineAnims = gDummySpriteAffineAnimTable,
    .callback = FollowGauge
};
static EWRAM_DATA bool8 sGaugesLive;
static EWRAM_DATA u8 sGaugeIds[3], sGaugePal;
static EWRAM_DATA u16 sGaugeBase;

static void DropGauges(void)
{
    if (!sGaugesLive) return;
    sGaugesLive = FALSE;
    for (int i = 0; i < 3; i++) {
        u8 id = sGaugeIds[i];
        if (id < MAX_SPRITES && gSprites[id].inUse && gSprites[id].template == &sGaugeTemplate)
            DestroySprite(&gSprites[id]);
    }
    if (GetSpriteTileStartByTag(D20_HP_TAG) == sGaugeBase)
        FreeSpriteTilesByTag(D20_HP_TAG);
    if (IndexOfSpritePaletteTag(D20_HP_TAG) == sGaugePal)
        FreeSpritePaletteByTag(D20_HP_TAG);
}

static void FollowGauge(struct Sprite *bar)
{
    int unit = bar->data[0], object = bar->data[1];
    bar->invisible = TRUE;
    if (!sGaugesLive || !sActive || unit < 0 || unit >= sBattle.count ||
        object < 0 || object >= OBJECT_EVENTS_COUNT) return;
    const struct ObjectEvent *obj = &gObjectEvents[object];
    if (!obj->active || obj->localId != bar->data[2] || obj->spriteId >= MAX_SPRITES ||
        obj->spriteId != bar->data[3] || obj->invisible) return;
    const struct Sprite *body = &gSprites[obj->spriteId];
    const D20Unit *u = &sBattle.units[unit];
    if (!body->inUse || !u->deployed || u->max_hp <= 0) return;
    if (!sDice.active && !sTactical.pending.active) {
        int fill = u->hp <= 0 ? 0 : (14 * u->hp + u->max_hp - 1) / u->max_hp;
        if (fill > 14) fill = 14;
        bool8 active = sBattle.outcome == FIGHTING && d20_actor(&sBattle) == unit;
        int bank = (unit == sUnits.enemy ? 1 : 0) + (active ? 2 : 0);
        bar->oam.tileNum = sGaugeBase + 2 * (bank * 15 + fill);
    }
    int x = body->x + body->x2 + gSpriteCoordOffsetX;
    int y = body->y + body->y2 + gSpriteCoordOffsetY;
    if (x < 0 || x >= 240 || y < 32 || y > 125) return;
    int lift = unit == sUnits.pokemon ? 17 : 11;
    /* When one tile behind another combatant, leave the face clear. */
    for (int i = 0; i < 3; i++) {
        u8 id = sGaugeIds[i];
        if (id >= MAX_SPRITES || &gSprites[id] == bar || !gSprites[id].inUse ||
            gSprites[id].template != &sGaugeTemplate) continue;
        const struct Sprite *other = &gSprites[gSprites[id].data[3]];
        int dx = body->x + body->x2 - other->x - other->x2;
        int dy = body->y + body->y2 - other->y - other->y2;
        if (dy > 0 && dy < lift + 21 && dx > -16 && dx < 16) {
            x += dx < 0 || (dx == 0 && x > 215) ? -18 : 18;
            break;
        }
    }
    if (y - lift < 36) { x += x > 215 ? -18 : 18; lift = 0; }
    bar->x = x < 8 ? 8 : x > 232 ? 232 : x;
    bar->y = y - lift;
    bar->invisible = FALSE;
}

static void SpawnGauges(void)
{
    const struct SpriteSheet sheet = {sGaugeTiles, sizeof(sGaugeTiles), D20_HP_TAG};
    if (GetSpriteTileStartByTag(D20_HP_TAG) != 0xFFFF ||
        IndexOfSpritePaletteTag(D20_HP_TAG) != 0xFF) return;
    LoadSpriteSheet(&sheet);
    sGaugeBase = GetSpriteTileStartByTag(D20_HP_TAG);
    if (sGaugeBase == 0xFFFF) return;
    sGaugePal = LoadSpritePaletteWithTag(sGaugeColors, D20_HP_TAG);
    if (sGaugePal == 0xFF) {
        FreeSpriteTilesByTag(D20_HP_TAG);
        return;
    }
    sGaugesLive = TRUE;
    const int units[] = {sUnits.human, sUnits.enemy, sUnits.pokemon};
    const u8 objects[] = {gPlayerAvatar.objectEventId, sRocketObjectId, sPokemonObjectId};
    for (int i = 0; i < 3; i++) sGaugeIds[i] = MAX_SPRITES;
    for (int i = 0; i < 3; i++) {
        if (units[i] < 0 || units[i] >= sBattle.count || !sBattle.units[units[i]].deployed ||
            objects[i] >= OBJECT_EVENTS_COUNT) continue;
        const struct ObjectEvent *obj = &gObjectEvents[objects[i]];
        if (!obj->active || obj->spriteId >= MAX_SPRITES) continue;
        u8 id = CreateSprite(&sGaugeTemplate, 0, 0, 0);
        if (id >= MAX_SPRITES) continue;
        sGaugeIds[i] = id;
        struct Sprite *bar = &gSprites[id];
        bar->animPaused = TRUE;
        bar->data[0] = units[i];
        bar->data[1] = objects[i];
        bar->data[2] = obj->localId;
        bar->data[3] = obj->spriteId;
        FollowGauge(bar);
    }
}

static void CleanupCombat(bool8 restorePlayer)
{
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
    /* Capture live SP at this nested gameplay boundary; read-only sampling. */
    PokeDnD_SampleSystemStack();
#endif
    DropGauges();
    ClearBoardCues();
    ResetMoveFx();
    sWalkLeft = 0;
    if (sMapGroup == gSaveBlock1Ptr->location.mapGroup && sMapNum == gSaveBlock1Ptr->location.mapNum)
        TickTacticalStep(TRUE);
    else
        sStepFrames = 0;
    EndImpact();
    /* Combat may end after a warp has reset the BG0 window heap. */
    if (sMapGroup == gSaveBlock1Ptr->location.mapGroup &&
        sMapNum == gSaveBlock1Ptr->location.mapNum)
        PokeDnD_HudClose();
    else
        PokeDnD_HudAbandon();
    /* Never unfreeze a pre-existing scripted actor, or an NPC slot reused
     * after a map warp. Only revert the freezes we personally installed. */
    if (sActive && sMapGroup == gSaveBlock1Ptr->location.mapGroup &&
        sMapNum == gSaveBlock1Ptr->location.mapNum) {
        for (int i = 0; i < OBJECT_EVENTS_COUNT; i++) {
            struct ObjectEvent *obj = &gObjectEvents[i];
            if (sFrozenByD20[i] && obj->active && obj->frozen &&
                obj->localId == sFrozenLocalId[i] && obj->mapGroup == sMapGroup &&
                obj->mapNum == sMapNum)
                UnfreezeObjectEvent(obj);
        }
    }
    /* Debug cancel is non-destructive. Never teleport across a map warp. */
    if (restorePlayer && sActive &&
        sMapGroup == gSaveBlock1Ptr->location.mapGroup &&
        sMapNum == gSaveBlock1Ptr->location.mapNum &&
        gPlayerAvatar.objectEventId < OBJECT_EVENTS_COUNT)
        MoveObjectEventToMapCoords(&gObjectEvents[gPlayerAvatar.objectEventId], sEntryX, sEntryY);
    /* A natural encounter borrows the original NPC. Restore its tile and
     * preserve the actor, scripts and local ID; only debug sprites are ours. */
    if (sRocketIsExisting && sActive &&
        sMapGroup == gSaveBlock1Ptr->location.mapGroup &&
        sMapNum == gSaveBlock1Ptr->location.mapNum &&
        sRocketObjectId < OBJECT_EVENTS_COUNT &&
        gObjectEvents[sRocketObjectId].active &&
        gObjectEvents[sRocketObjectId].graphicsId == sEnemyGfx &&
        gObjectEvents[sRocketObjectId].localId == sRocketOriginalLocalId &&
        gObjectEvents[sRocketObjectId].mapGroup == sMapGroup &&
        gObjectEvents[sRocketObjectId].mapNum == sMapNum)
        MoveObjectEventToMapCoords(&gObjectEvents[sRocketObjectId],
                                   sRocketOriginalX, sRocketOriginalY);
    /* Sample after restoration: the live probe must prove that the original
     * actor is still present on its starting tile, not merely that its slot
     * was occupied before cleanup. */
    if (sRocketIsExisting && sActive) {
        if (sMapGroup != gSaveBlock1Ptr->location.mapGroup ||
            sMapNum != gSaveBlock1Ptr->location.mapNum)
            gPokeDnDNaturalCleanupStatus = 3;
        else if (sRocketObjectId >= OBJECT_EVENTS_COUNT ||
                 !gObjectEvents[sRocketObjectId].active ||
                 gObjectEvents[sRocketObjectId].graphicsId != sEnemyGfx ||
                 gObjectEvents[sRocketObjectId].localId != sRocketOriginalLocalId ||
                 gObjectEvents[sRocketObjectId].mapGroup != sMapGroup ||
                 gObjectEvents[sRocketObjectId].mapNum != sMapNum ||
                 gObjectEvents[sRocketObjectId].currentCoords.x != sRocketOriginalX ||
                 gObjectEvents[sRocketObjectId].currentCoords.y != sRocketOriginalY)
            gPokeDnDNaturalCleanupStatus = 2;
        else
            gPokeDnDNaturalCleanupStatus = 1;
    }
    /* Object-event slots can be recycled after an unexpected map warp.
     * Never destroy a real map NPC merely because it reused our old slot. */
    if (!sRocketIsExisting && sRocketObjectId < OBJECT_EVENTS_COUNT &&
        gObjectEvents[sRocketObjectId].active &&
        gObjectEvents[sRocketObjectId].localId == D20_ROCKET_LOCAL_ID &&
        gObjectEvents[sRocketObjectId].mapNum == sMapNum &&
        gObjectEvents[sRocketObjectId].mapGroup == sMapGroup)
        RemoveObjectEvent(&gObjectEvents[sRocketObjectId]);
    if (sPokemonObjectId < OBJECT_EVENTS_COUNT &&
        gObjectEvents[sPokemonObjectId].active &&
        gObjectEvents[sPokemonObjectId].localId == D20_PIKACHU_LOCAL_ID &&
        gObjectEvents[sPokemonObjectId].mapNum == sMapNum &&
        gObjectEvents[sPokemonObjectId].mapGroup == sMapGroup)
        RemoveObjectEvent(&gObjectEvents[sPokemonObjectId]);
#ifdef POKEDND_NATIVE_FOLLOWER
    if (sPokemonObjectId < OBJECT_EVENTS_COUNT && sMapGroup == gSaveBlock1Ptr->location.mapGroup &&
        sMapNum == gSaveBlock1Ptr->location.mapNum) {
        struct ObjectEvent *obj = GetFollowerObject();
        if (obj && obj == &gObjectEvents[sPokemonObjectId]) {
            const struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
            if (AbsCoord(obj->currentCoords.x - player->currentCoords.x) +
                AbsCoord(obj->currentCoords.y - player->currentCoords.y) != 1) {
                /* Native following resumes from the player's current tile;
                 * first true field step reveals the same object again. */
                MoveObjectEventToMapCoords(obj, player->currentCoords.x, player->currentCoords.y);
                obj->invisible = TRUE;
            }
        }
    }
#endif
    sActive = FALSE;
    sFighterGoblin = FALSE;
    sUsesBattleMenu = FALSE;
    sRocketIsExisting = FALSE;
    sRocketObjectId = OBJECT_EVENTS_COUNT;
    sPokemonObjectId = OBJECT_EVENTS_COUNT;
}
static void MoveVisual(int id)
{
    int wx, wy;
    D20Unit *unit;
    if (id < 0 || id >= sBattle.count) return;
    unit = &sBattle.units[id];
    if (!d20_field_to_world(&sProjection, unit->x, unit->y, &wx, &wy))
        return;
    if (id == sUnits.human) {
        MoveObjectEventToMapCoords(&gObjectEvents[gPlayerAvatar.objectEventId],wx,wy);
    } else if (id == sUnits.pokemon && sPokemonObjectId < OBJECT_EVENTS_COUNT &&
               gObjectEvents[sPokemonObjectId].active) {
#ifdef POKEDND_NATIVE_FOLLOWER
        struct ObjectEvent *obj = &gObjectEvents[sPokemonObjectId];
        const int dx = wx - obj->currentCoords.x, dy = wy - obj->currentCoords.y;
        if (dx || dy)
            ObjectEventTurn(obj, dx < 0 ? DIR_WEST : dx > 0 ? DIR_EAST : dy < 0 ? DIR_NORTH : DIR_SOUTH);
#endif
        MoveObjectEventToMapCoords(&gObjectEvents[sPokemonObjectId],wx,wy);
    } else if (id == sUnits.enemy && sRocketObjectId < OBJECT_EVENTS_COUNT &&
               gObjectEvents[sRocketObjectId].active) {
        MoveObjectEventToMapCoords(&gObjectEvents[sRocketObjectId],wx,wy);
    }
}
static bool SpawnPikachu(void)
{
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
    /* Capture live SP at this nested gameplay boundary; read-only sampling. */
    PokeDnD_SampleSystemStack();
#endif
    int id = sUnits.pokemon, wx, wy;
    u8 spriteId;
    D20Unit *human = &sBattle.units[sUnits.human];
    /* Do not allocate overworld resources for an illegal action. */
    if (!human->action || sBattle.units[id].deployed || sBattle.units[id].hp <= 0)
        return false;
    const int dirX[] = {1,0,-1,0};
    const int dirY[] = {0,1,0,-1};
    for (int i = 0; i < 4; i++) {
        int x = human->x + dirX[i], y = human->y + dirY[i];
        if (x < 0 || x >= D20_W || y < 0 || y >= D20_H ||
            sBattle.map[y][x] == '#')
            continue;
        if (!d20_field_to_world(&sProjection,x,y,&wx,&wy))
            continue;
        /* Sprite allocation must succeed before the Action is committed. */
        spriteId = SpawnSpecialObjectEventParameterized(
            OBJ_EVENT_GFX_PIKACHU, MOVEMENT_TYPE_NONE,
            D20_PIKACHU_LOCAL_ID, wx, wy, sElevation);
        if (spriteId == OBJECT_EVENTS_COUNT)
            continue;
        if (!d20_deploy(&sBattle, sUnits.human, id, x, y)) {
            RemoveObjectEvent(&gObjectEvents[spriteId]);
            continue;
        }
        sPokemonObjectId = spriteId;
        gPokeDnDDiagnosticState = 2;
        gPokeDnDMilestones |= 2u;
        PokeDnD_HudMessage(COMPOUND_STRING("PIKACHU DEPLOYED"));
        return true;
    }
    return false;
}
static bool8 IsAuthoredGoblin(const struct ObjectEvent *obj)
{
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
#ifdef POKEDND_NATIVE_REPLAY_OBSTACLE
    if (obj->mapGroup == MAP_GROUP(MAP_ROUTE102) && obj->mapNum == MAP_NUM(MAP_ROUTE102))
        return obj->graphicsId == OBJ_EVENT_GFX_BUG_CATCHER && obj->localId == 10;
#endif
    return obj->graphicsId == D20_GOBLIN_GFX && obj->localId == D20_GOBLIN_LOCAL_ID;
#else
    (void)obj;
    return FALSE;
#endif
}
#ifdef POKEDND_NATIVE_FOLLOWER
/* The existing HGSS-style mover owns the sprite in the field. The tactical
 * engine borrows this exact ObjectEvent for the party lead. */
static u8 AdoptPartyFollower(const struct MapPosition *player, bool8 goblin,
                            struct Pokemon **lead)
{
    struct ObjectEvent *obj = GetFollowerObject();
    enum Species species;
    bool32 shiny, female;
    int x, y;
    if (goblin || !obj) return OBJECT_EVENTS_COUNT;
    struct Pokemon *mon = GetFirstLiveMon();
    if (!mon || !GetFollowerInfo(&species, &shiny, &female) ||
        obj->graphicsId != GetGraphicsIdForMon(species, shiny, female) ||
        obj->spriteId >= MAX_SPRITES || !gSprites[obj->spriteId].inUse ||
        obj->invisible || obj->frozen || obj->heldMovementActive ||
        (obj->singleMovementActive &&
         obj->movementActionId != GetWalkInPlaceNormalMovementAction(obj->facingDirection)) ||
        obj->currentElevation != player->elevation ||
        MapGridGetCollisionAt(obj->currentCoords.x, obj->currentCoords.y) ||
        !d20_field_to_local(&sProjection, obj->currentCoords.x, obj->currentCoords.y, &x, &y))
        return OBJECT_EVENTS_COUNT;
    D20Unit *h = &sBattle.units[sUnits.human], *p = &sBattle.units[sUnits.pokemon];
    if (AbsCoord(h->x - x) + AbsCoord(h->y - y) != 1) return OBJECT_EVENTS_COUNT;
    /* Clear only the occupied tile of the validated follower, not terrain.
     * The deployed actor now owns collision on this tile. */
    sBattle.map[y][x] = '.';
    p->x = x; p->y = y; p->deployed = TRUE;
    *lead = mon;
    return obj - gObjectEvents;
}

/* Only these implemented, accurately labelled attacks cross the boundary.
 * A different move is never silently translated to a similar D20 move. */
static bool8 MapPartyMove(enum Move move, D20Move *out)
{
    switch (move) {
    case MOVE_TACKLE: *out = TACKLE; return TRUE;
    case MOVE_VINE_WHIP: *out = VINE_WHIP; return TRUE;
    case MOVE_QUICK_ATTACK: *out = QUICK_ATTACK; return TRUE;
    case MOVE_THUNDERBOLT: *out = THUNDERBOLT; return TRUE;
    default: return FALSE;
    }
}

EWRAM_DATA volatile u16 gPokeDnDLeadSpecies;
EWRAM_DATA volatile u16 gPokeDnDLeadMoves[4];
static void CapturePartyLoadout(D20Ui *ui, int follower, struct Pokemon *lead, u8 *name)
{
    D20Move moves[4];
    unsigned count = 0;
    static const u8 slots[] = {MON_DATA_MOVE1, MON_DATA_MOVE2, MON_DATA_MOVE3, MON_DATA_MOVE4};
    GetMonNickname(lead, name);
    gPokeDnDLeadSpecies = GetMonData(lead, MON_DATA_SPECIES);
    for (unsigned i = 0; i < ARRAY_COUNT(slots); ++i) {
        enum Move move = GetMonData(lead, slots[i]);
        gPokeDnDLeadMoves[i] = move;
        if (MapPartyMove(move, &moves[count])) count++;
    }
    d20_ui_set_follower(ui, follower, moves, count);
}
#endif
static bool StartCombat(u8 scenario, u8 existingRocketId)
{
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
    /* Capture live SP at this nested gameplay boundary; read-only sampling. */
    PokeDnD_SampleSystemStack();
#endif
    struct MapPosition player;
    int wx, wy;
    bool8 goblin = FALSE;
    const u8 *followerLabel = NULL;
#ifdef POKEDND_NATIVE_FOLLOWER
    struct Pokemon *lead = NULL;
    u8 leadName[POKEMON_NAME_LENGTH + 8];
    gPokeDnDLeadSpecies = SPECIES_NONE;
    for (unsigned i = 0; i < ARRAY_COUNT(gPokeDnDLeadMoves); ++i)
        gPokeDnDLeadMoves[i] = MOVE_NONE;
#endif
    /* Avoid scripts, link rooms, active movement and accidental re-entry. */
    if (sActive)
        return false;
    /* A natural encounter must still refer to the same live Rocket (or the
     * authored replay Goblin) on the player's map. Never read a stale slot. */
    if (existingRocketId < OBJECT_EVENTS_COUNT) {
        const struct ObjectEvent *rocket = &gObjectEvents[existingRocketId];
        goblin = IsAuthoredGoblin(rocket);
        if (!rocket->active || rocket->isPlayer || rocket->invisible ||
            (rocket->graphicsId != OBJ_EVENT_GFX_ROCKET_M && !goblin) ||
            rocket->mapGroup != gSaveBlock1Ptr->location.mapGroup ||
            rocket->mapNum != gSaveBlock1Ptr->location.mapNum)
            return false;
    }
    if (goblin)
        scenario = D20_SCENARIO_STANDARD;
    sWatchPostCancelMove = FALSE;
    sSawPostCancelDpad = FALSE;
    gPokeDnDPostCancelMoves = 0;
    gPokeDnDDiagnosticState = 0;
    gPokeDnDMilestones = 0;
    gPokeDnDStartFailure = 0;
    gPokeDnDLastOutcome = FIGHTING;
    gPokeDnDImpactStarts = 0;
    gPokeDnDImpactFrames = 0;
    gPokeDnDDashCount = 0;
    gPokeDnDLastDashMovement = 0;
    sImpactRemaining = 0;
    gPokeDnDLastHumanHp = 0;
    gPokeDnDLastEnemyHp = 0;
    sResultShown = FALSE;
    if (ArePlayerFieldControlsLocked()) {
        gPokeDnDStartFailure = 1;
        return false;
    }
    GetPlayerPosition(&player);
    d20_init(&sBattle, 0x12345678u ^ (u32)(player.x * 7919 + player.y * 104729));
    if (!d20_field_project(&sBattle,&sProjection,player.x,player.y,
                           D20MapBlocked,NULL) ||
        !(existingRocketId < OBJECT_EVENTS_COUNT
          ? (goblin ? d20_field_spawn_existing_human : d20_field_spawn_existing)(
              &sBattle, &sProjection, &sUnits,
              gObjectEvents[existingRocketId].currentCoords.x,
              gObjectEvents[existingRocketId].currentCoords.y)
          : d20_field_spawn_demo(&sBattle,&sProjection,&sUnits))) {
        gPokeDnDStartFailure = 2;
        return false;
    }
    if (!d20_field_to_world(&sProjection,sBattle.units[sUnits.enemy].x,
                           sBattle.units[sUnits.enemy].y,&wx,&wy)) {
        gPokeDnDStartFailure = 3;
        return false;
    }
    /* Fail closed if the world has a conflicting reserved local ID. */
    if (existingRocketId == OBJECT_EVENTS_COUNT &&
        !TryGetObjectEventIdByLocalIdAndMap(D20_ROCKET_LOCAL_ID,
            gSaveBlock1Ptr->location.mapNum,
            gSaveBlock1Ptr->location.mapGroup, &sRocketObjectId)) {
        gPokeDnDStartFailure = 4;
        return false;
    }
    if (!goblin && !TryGetObjectEventIdByLocalIdAndMap(D20_PIKACHU_LOCAL_ID,
            gSaveBlock1Ptr->location.mapNum,
            gSaveBlock1Ptr->location.mapGroup, &sPokemonObjectId)) {
        gPokeDnDStartFailure = 5;
        return false;
    }
    sMapGroup = gSaveBlock1Ptr->location.mapGroup;
    sMapNum = gSaveBlock1Ptr->location.mapNum;
#ifdef POKEDND_NATIVE_FOLLOWER
    const u8 follower = AdoptPartyFollower(&player, goblin, &lead);
    if (!goblin && GetFollowerObject() && follower == OBJECT_EVENTS_COUNT)
        return false; /* Don't spawn a second sprite for an unready follower. */
#endif
    sElevation = player.elevation;
    sEntryX = player.x;
    sEntryY = player.y;
    sRocketIsExisting = existingRocketId < OBJECT_EVENTS_COUNT;
    if (sRocketIsExisting)
        gPokeDnDNaturalCleanupStatus = 0;
    if (sRocketIsExisting) {
        sRocketObjectId = existingRocketId;
        sRocketOriginalLocalId = gObjectEvents[existingRocketId].localId;
        sRocketOriginalX = gObjectEvents[existingRocketId].currentCoords.x;
        sRocketOriginalY = gObjectEvents[existingRocketId].currentCoords.y;
    } else {
        sRocketObjectId = SpawnSpecialObjectEventParameterized(
            OBJ_EVENT_GFX_ROCKET_M, MOVEMENT_TYPE_NONE,
            D20_ROCKET_LOCAL_ID, wx, wy, sElevation);
    }
    sPokemonObjectId = OBJECT_EVENTS_COUNT;
    if (sRocketObjectId == OBJECT_EVENTS_COUNT) {
        gPokeDnDStartFailure = 6;
        return false;
    }
    if (!goblin) {
    sBattle.units[sUnits.human].stats[DEX] = 14;
    sBattle.units[sUnits.pokemon].stats[DEX] = 16;
    sBattle.units[sUnits.pokemon].stats[CHA] = 18;
    sBattle.units[sUnits.enemy].hp = 16;
    sBattle.units[sUnits.enemy].max_hp = 16;
    if (scenario == D20_SCENARIO_VICTORY) {
        /* One real legal attack must still land to win. Natural 1 misses. */
        sBattle.units[sUnits.enemy].hp = 1;
        sBattle.units[sUnits.enemy].max_hp = 1;
        sBattle.units[sUnits.enemy].ac = 2;
    } else if (scenario == D20_SCENARIO_DEFEAT) {
        /* Real enemy AI must reach the vulnerable trainer and hit. */
        sBattle.units[sUnits.human].hp = 1;
        sBattle.units[sUnits.human].max_hp = 1;
        sBattle.units[sUnits.human].ac = 2;
        sBattle.units[sUnits.enemy].stats[STR] = 18;
    }
    }
    if (!d20_start(&sBattle)) {
        /* The encounter is not active yet: CleanupCombat cannot own this
         * sprite. Roll back the freshly allocated Rocket explicitly. */
        if (!sRocketIsExisting && sRocketObjectId < OBJECT_EVENTS_COUNT &&
            gObjectEvents[sRocketObjectId].active &&
            gObjectEvents[sRocketObjectId].localId == D20_ROCKET_LOCAL_ID &&
            gObjectEvents[sRocketObjectId].mapGroup == sMapGroup &&
            gObjectEvents[sRocketObjectId].mapNum == sMapNum)
            RemoveObjectEvent(&gObjectEvents[sRocketObjectId]);
        sRocketObjectId = OBJECT_EVENTS_COUNT;
        sRocketIsExisting = FALSE;
        gPokeDnDStartFailure = 7;
        return false;
    }
#ifdef POKEDND_NATIVE_FOLLOWER
    sPokemonObjectId = follower;
    if (follower < OBJECT_EVENTS_COUNT) {
        struct ObjectEvent *obj = &gObjectEvents[follower];
        struct Sprite *sprite = &gSprites[obj->spriteId];
        ClearObjectEventMovement(obj, sprite);
        sprite->y2 = 0; /* Finish an interrupted native idle bob. */
    }
#endif
    sActive = TRUE;
    sFighterGoblin = goblin;
    sUsesBattleMenu = goblin;
#ifdef POKEDND_NATIVE_FOLLOWER
    if (follower < OBJECT_EVENTS_COUNT)
        sUsesBattleMenu = TRUE;
#endif
    if (sUsesBattleMenu) {
        d20_ui_init(&sTactical, sUnits.human, sUnits.enemy);
#ifdef POKEDND_NATIVE_FOLLOWER
        if (lead) {
            CapturePartyLoadout(&sTactical, sUnits.pokemon, lead, leadName);
            sTactical.deferMoveEffects = true;
            followerLabel = leadName;
        }
#endif
        sTacticalShown = FALSE;
    }
    sEnemyGfx = sRocketIsExisting ? gObjectEvents[sRocketObjectId].graphicsId
                                  : OBJ_EVENT_GFX_ROCKET_M;
    if (goblin) {
        gPokeDnDFgState = 1;
        gPokeDnDFgSteps = 0;
        gPokeDnDFgAttacks = 0;
        gPokeDnDFgEnemyAttacks = 0;
        ResetTurnOrderWitness();
        gPokeDnDFgHumanRole = sBattle.units[sUnits.human].role;
        gPokeDnDFgEnemyRole = sBattle.units[sUnits.enemy].role;
        gPokeDnDFgPokemonId = (u32)sUnits.pokemon;
        gPokeDnDFgUnitCount = sBattle.count;
        gPokeDnDFgHumanTag = PokeDnD_HudNameTag(FALSE);
        gPokeDnDFgEnemyTag = PokeDnD_HudNameTag(TRUE);
    }
    gPokeDnDDiagnosticState = 1;
    gPokeDnDMilestones |= 1u;
    FreezeSurroundingActors();
    if (!PokeDnD_HudOpen(&sBattle, sUnits.human, sUnits.pokemon,
                        sUnits.enemy, sUsesBattleMenu, followerLabel)) {
        CleanupCombat(FALSE);
        gPokeDnDDiagnosticState = 0;
        gPokeDnDMilestones = 0;
        gPokeDnDFgState = 0;
        gPokeDnDStartFailure = 8; /* BG0 HUD allocation unavailable. */
        return false;
    }
    if (sUsesBattleMenu) SpawnGauges();
    return true;
}
static void DisplayBattleResult(void)
{
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
    /* Observe the live system SP at this combat phase; never write stack memory. */
    PokeDnD_SampleSystemStack();
#endif
    if (sDice.active || sResultShown || sBattle.outcome == FIGHTING)
        return;
    sResultShown = TRUE;
    /* Neither game-over case is faked by this adapter. */
    gPokeDnDLastOutcome = sBattle.outcome;
    gPokeDnDLastHumanHp = sBattle.units[sUnits.human].hp;
    gPokeDnDLastEnemyHp = sBattle.units[sUnits.enemy].hp;
    if (sFighterGoblin) {
        gPokeDnDFgState = 4;
        gPokeDnDFgCompletions++;
    }
    if (sUsesBattleMenu) {
        ClearBoardCues();
        PokeDnD_HudTactical(&sBattle, &sTactical);
        return;
    }
    PokeDnD_HudMessage(sBattle.outcome == ALLIES_WIN
                           ? COMPOUND_STRING("VICTORY - A CONTINUE")
                           : COMPOUND_STRING("DEFEAT - A CONTINUE"));
    PokeDnD_HudRedraw(&sBattle);
}
static void ArmFieldReturnProbe(void)
{
    struct MapPosition position;
    GetPlayerPosition(&position);
    sPostCancelX = position.x;
    sPostCancelY = position.y;
    sPostCancelMapGroup = gSaveBlock1Ptr->location.mapGroup;
    sPostCancelMapNum = gSaveBlock1Ptr->location.mapNum;
    sSawPostCancelDpad = FALSE;
    sWatchPostCancelMove = TRUE;
    gPokeDnDPostCancelMoves = 0;
}
/* Explain rejected inputs without consuming an action or rolling dice. */
static D20Attack AttackWithFeedback(int actor, int target, D20Move move, const u8 *name)
{
    D20AttackStatus status = d20_attack_status(&sBattle, actor, target, move);
    D20Attack result = d20_attack(&sBattle, actor, target, move);
    PokeDnD_HudAttack(name, result);
    if (!result.legal) {
        if (status == D20_ATTACK_NO_ACTION)
            PokeDnD_HudMessage(COMPOUND_STRING("ACTION ALREADY SPENT"));
        else if (status == D20_ATTACK_OUT_OF_RANGE)
            PokeDnD_HudMessage(COMPOUND_STRING("MOVE CLOSER TO TARGET"));
        else if (status == D20_ATTACK_BLOCKED)
            PokeDnD_HudMessage(COMPOUND_STRING("LINE OF SIGHT BLOCKED"));
        else
            PokeDnD_HudMessage(COMPOUND_STRING("NO VALID ATTACK TARGET"));
    }
    return result;
}
static enum Direction TacticalDirection(int dx, int dy)
{
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (dx && ax >= ay) return dx > 0 ? DIR_EAST : DIR_WEST;
    if (dy) return dy > 0 ? DIR_SOUTH : DIR_NORTH;
    return 0;
}

static void FaceTacticalActor(u8 object, int dx, int dy)
{
    enum Direction face = TacticalDirection(dx, dy);
    if (!face || object >= OBJECT_EVENTS_COUNT || !gObjectEvents[object].active ||
        gObjectEvents[object].spriteId >= MAX_SPRITES) return;
    ObjectEventTurn(&gObjectEvents[object], face);
}

static void EnemyPhase(void)
{
    int target;
    if (d20_current(&sBattle) != sUnits.enemy) return;
    /* A defeated human is not a valid target. Keep pursuing a living
     * deployed ally rather than pathfinding towards an unconscious trainer. */
    target = -1;
    if (d20_engagement_distance(&sBattle, sUnits.enemy, sUnits.human) >= 0)
        target = sUnits.human;
    if (sUnits.pokemon >= 0 &&
        d20_engagement_distance(&sBattle, sUnits.enemy, sUnits.pokemon) >= 0 &&
        (target < 0 ||
         d20_engagement_distance(&sBattle, sUnits.enemy, sUnits.pokemon) <
         d20_engagement_distance(&sBattle, sUnits.enemy, target)))
        target = sUnits.pokemon;
    if (target < 0) {
        /* The core normally resolves defeat on the finishing attack.
         * Avoid invalid indexing if an external script changes the party. */
        (void)d20_next(&sBattle);
        return;
    }
    /* The portable rules core owns collision-aware route choice. The
     * adapter only moves the existing Emerald object after a legal step. */
    const D20Unit *mover = &sBattle.units[sUnits.enemy];
    int oldX = mover->x, oldY = mover->y;
    if (d20_approach(&sBattle, sUnits.enemy, target)) {
        MoveVisual(sUnits.enemy);
        if (sUsesBattleMenu) FaceTacticalActor(sRocketObjectId, mover->x - oldX, mover->y - oldY);
        PokeDnD_HudMessage(sFighterGoblin ? COMPOUND_STRING("GOBLIN ADVANCES")
                                          : COMPOUND_STRING("ROCKET ADVANCES"));
    }
    if (DistanceTo(sUnits.enemy,target) == 1) {
        D20Attack result = d20_attack(&sBattle,sUnits.enemy,target,TACKLE);
        if (result.legal) {
            if (sUsesBattleMenu) {
                const D20Unit *a = &sBattle.units[sUnits.enemy], *b = &sBattle.units[target];
                FaceTacticalActor(sRocketObjectId, b->x - a->x, b->y - a->y);
            }
            if (sUsesBattleMenu)
                PokeDnD_LogAttack(sBattle.round, sUnits.enemy, target, TACKLE, &result);
            PokeDnD_HudAttack(sFighterGoblin ? COMPOUND_STRING("GOBLIN STRIKE")
                                             : COMPOUND_STRING("ROCKET TACKLE"), result);
            if (sFighterGoblin)
                gPokeDnDFgEnemyAttacks++;
            if (!sUsesBattleMenu || !DiceBegin(&sDice, PokeDnD_DiceMode(), sUnits.enemy, target, &result, false))
                StartImpact(target, result);
        }
    }
    if (sBattle.outcome == FIGHTING)
        (void)d20_next(&sBattle);
}
/* Hold the Goblin's real scheduler turn on screen before its AI acts. */
#define GOBLIN_TURN_HOLD_FRAMES 150
static EWRAM_DATA u8 sGoblinHold;
static EWRAM_DATA u8 sGoblinBegun, sGoblinActed, sFighterRegained, sGoblinDraws;

static void PublishTurnCounts(void)
{
    gPokeDnDTurnCounts = (u32)sGoblinBegun | ((u32)sGoblinActed << 8)
                       | ((u32)sFighterRegained << 16) | ((u32)sGoblinDraws << 24);
}

static u32 FighterBudgetWord(void)
{
    const D20Unit *u = &sBattle.units[sUnits.human];
    /* The core stores speed in tiles, just like remaining movement. */
    return (u32)u->movement | ((u32)u->action << 8) | ((u32)u->bonus << 16)
         | ((u32)u->speed << 24);
}

static void ResetTurnOrderWitness(void)
{
    sGoblinHold = 0;
    sGoblinBegun = sGoblinActed = sFighterRegained = sGoblinDraws = 0;
    gPokeDnDTurnOrder = gPokeDnDTurnBudget = gPokeDnDTurnRollover = gPokeDnDTurnUi = 0;
    PublishTurnCounts();
}

static void RunGoblinTurn(void)
{
    if (sBattle.outcome != FIGHTING || d20_current(&sBattle) != sUnits.enemy) {
        sGoblinHold = 0;
        return;
    }
    if (!sGoblinHold) {
        sGoblinHold = GOBLIN_TURN_HOLD_FRAMES;
        sGoblinBegun++;
        sGoblinDraws++;
        PublishTurnCounts();
        ClearBoardCues();
        TacticalWitness(D20_UI_EVENT_NONE);
        PokeDnD_HudTactical(&sBattle, &sTactical);
        return;
    }
    if (--sGoblinHold)
        return;
    EnemyPhase();
    sGoblinActed++;
    if (sBattle.outcome == FIGHTING && d20_current(&sBattle) == sUnits.human) {
        sFighterRegained++;
        gPokeDnDTurnRollover = FighterBudgetWord();
        ClearBoardCues();
        TacticalWitness(D20_UI_EVENT_NONE);
        if (!sDice.active) PokeDnD_HudTactical(&sBattle, &sTactical);
    }
    PublishTurnCounts();
}
static void RunEnemyPhases(void)
{
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
    /* Capture live SP at this nested gameplay boundary; read-only sampling. */
    PokeDnD_SampleSystemStack();
#endif
    if (sFighterGoblin) {
        RunGoblinTurn();
        return;
    }
    bool8 tookTurn = FALSE;
    for (int i = 0; i < 6 && sBattle.outcome == FIGHTING &&
                        d20_current(&sBattle) == sUnits.enemy; i++) {
        tookTurn = TRUE;
        EnemyPhase();
    }
    if (tookTurn && !sUsesBattleMenu)
        PokeDnD_HudRedraw(&sBattle);
}
static void MoveSelected(u16 newKeys)
{
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
    /* Observe the live system SP at this combat phase; never write stack memory. */
    PokeDnD_SampleSystemStack();
#endif
    int id = d20_actor(&sBattle), x, y;
    D20Unit *unit;
    if (id < 0 || id == sUnits.enemy) return;
    unit = &sBattle.units[id];
    x = unit->x; y = unit->y;
    if (newKeys & DPAD_UP) y--;
    else if (newKeys & DPAD_DOWN) y++;
    else if (newKeys & DPAD_LEFT) x--;
    else if (newKeys & DPAD_RIGHT) x++;
    else return;
    if (d20_walk(&sBattle,id,x,y)) {
        MoveVisual(id);
        if (sFighterGoblin) {
            gPokeDnDFgSteps++;
            if (gPokeDnDFgState < 2)
                gPokeDnDFgState = 2;
        }
    } else
        PokeDnD_HudMessage(COMPOUND_STRING("MOVE BLOCKED OR EXHAUSTED"));
}
#define D20_BOARD_TAG 0xD20F
#define D20_BOARD_MAX_CUES 32
static const u16 sBoardCueColors[16] = {0, RGB(0,13,17), RGB(31,30,10), RGB(31,8,5)};
static const struct SpriteSheet sBoardCueSheet = {sBoardCuePixels, sizeof(sBoardCuePixels), D20_BOARD_TAG};
static const struct SpritePalette sBoardCuePalette = {sBoardCueColors, D20_BOARD_TAG};
static const struct OamData sBoardCueOam = {.shape = 0, .size = 1, .priority = 2};
static const union AnimCmd sBoardCueReach[] = {ANIMCMD_FRAME(0, 1), ANIMCMD_END};
static const union AnimCmd sBoardCueSelect[] = {ANIMCMD_FRAME(4, 1), ANIMCMD_END};
static const union AnimCmd sBoardCueTarget[] = {ANIMCMD_FRAME(8, 1), ANIMCMD_END};
static const union AnimCmd *const sBoardCueAnims[] = {sBoardCueReach, sBoardCueSelect, sBoardCueTarget};
static const struct SpriteTemplate sBoardCueTemplate = {
    .tileTag = D20_BOARD_TAG, .paletteTag = D20_BOARD_TAG, .oam = &sBoardCueOam,
    .anims = sBoardCueAnims, .images = NULL, .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy
};
static EWRAM_DATA u8 sBoardIds[D20_BOARD_MAX_CUES];
static EWRAM_DATA u8 sBoardCount;
static EWRAM_DATA bool8 sBoardOwns;
EWRAM_DATA volatile u32 gPokeDnDBoardCueCount;
EWRAM_DATA volatile u32 gPokeDnDBoardCuePeak;

static void ClearBoardCues(void)
{
    while (sBoardCount) {
        u8 id = sBoardIds[--sBoardCount];
        if (gSprites[id].inUse && gSprites[id].template == &sBoardCueTemplate)
            DestroySprite(&gSprites[id]);
    }
    if (sBoardOwns) {
        if (GetSpriteTileStartByTag(D20_BOARD_TAG) != 0xFFFF) FreeSpriteTilesByTag(D20_BOARD_TAG);
        if (IndexOfSpritePaletteTag(D20_BOARD_TAG) != 0xFF) FreeSpritePaletteByTag(D20_BOARD_TAG);
        sBoardOwns = FALSE;
    }
    gPokeDnDBoardCueCount = 0;
}

/* Field-owned OBJ playback of pinned battle art. No battle script, BG
 * changes, screen flash, heap decompression, or battle globals on the map. */
#define D20_MOVE_FX_TAG 0xD20E
#define D20_MOVE_FX_MAX 6
#define D20_FX_CONTACT 10
#define D20_FX_END 25
static const u8 sVineTravelArt[] =
    INCGFX_U8("graphics/battle_anims/sprites/vine_2.png", ".4bpp");
static const u8 sVineImpactArt[] =
    INCGFX_U8("graphics/battle_anims/sprites/slam_hit.png", ".4bpp");
static const u8 sDashImpactArt[] =
    INCGFX_U8("graphics/battle_anims/sprites/impact.png", ".4bpp");
/* Two small line groups (horizontal/vertical), sharing the stock hitsplat
 * palette. Unlike an afterimage this does not copy the actor sprite. */
static const u32 sQuickDashArt[] = {
    0, 0, 0, 0, 0, 0xFFCC0000, 0, 0,
    0, 0, 0, 0, 0, 0x000CCFFF, 0, 0,
    0xFFFFFCC0, 0, 0, 0xFCC00000, 0, 0, 0, 0,
    0x0CCFFFFF, 0, 0, 0x000CCFFF, 0, 0, 0, 0,
    0, 0xC0000000, 0xC0000000, 0xF0000000, 0xF0000000, 0xF00C0000, 0xF00C0000, 0xF00F0000,
    0, 0, 0, 0, 0x00000C00, 0x00000C00, 0x00000F00, 0x00000F00,
    0xF00F0000, 0xF00F0000, 0xF00F0000, 0xF00C0000, 0xF00C0000, 0xC0000000, 0xC0000000, 0,
    0x00000F00, 0x00000F00, 0x00000F00, 0x00000C00, 0x00000C00, 0, 0, 0,
};
_Static_assert(sizeof(sDashImpactArt) == 0x200, "Basic hitsplat sheet layout changed");
static const u8 sThunderboltArt[] =
    INCBIN_U8("graphics/battle_anims/sprites/spark.4bpp");
_Static_assert(sizeof(sVineTravelArt) == 0xA00, "Vine2 sheet layout changed");
_Static_assert(sizeof(sVineImpactArt) == 0x1000, "SlamHit sheet layout changed");
_Static_assert(sizeof(sThunderboltArt) == 0x300, "Thunderbolt segment sheet layout changed");
static const struct OamData sMoveFxLargeOam = {.shape = 0, .size = 2, .priority = 1};
static const struct OamData sMoveFxSmallOam = {.shape = 0, .size = 1, .priority = 1};
static const struct SpriteTemplate sMoveFxLargeTemplate = {
    .tileTag = D20_MOVE_FX_TAG, .paletteTag = D20_MOVE_FX_TAG, .oam = &sMoveFxLargeOam,
    .anims = gDummySpriteAnimTable, .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy
};
static const struct SpriteTemplate sMoveFxSmallTemplate = {
    .tileTag = D20_MOVE_FX_TAG, .paletteTag = D20_MOVE_FX_TAG, .oam = &sMoveFxSmallOam,
    .anims = gDummySpriteAnimTable, .affineAnims = gDummySpriteAffineAnimTable,
    .callback = SpriteCallbackDummy
};
static EWRAM_DATA bool8 sMoveFxOwns, sMoveFxPositioned;
static EWRAM_DATA u8 sMoveFxFrame, sMoveFxKind, sMoveFxCount;
static EWRAM_DATA u8 sMoveFxIds[D20_MOVE_FX_MAX];
static EWRAM_DATA s16 sMoveFxX, sMoveFxY, sMoveFxEndX, sMoveFxEndY;
static EWRAM_DATA u16 sMoveFxTile;
static EWRAM_DATA u8 sMoveFxPalette;
static EWRAM_DATA bool8 sMoveFxDashBound;
static EWRAM_DATA u8 sMoveFxDashSpriteId, sMoveFxDashLocalId;
static EWRAM_DATA s16 sMoveFxDashBaseX, sMoveFxDashBaseY;
static EWRAM_DATA s8 sMoveFxDashDX, sMoveFxDashDY;

static struct Sprite *GetMoveFxDashActor(void)
{
    if (!sMoveFxDashBound || sPokemonObjectId >= OBJECT_EVENTS_COUNT)
        return NULL;
    struct ObjectEvent *obj = &gObjectEvents[sPokemonObjectId];
    if (!obj->active || obj->localId != sMoveFxDashLocalId ||
        obj->mapGroup != sMapGroup || obj->mapNum != sMapNum ||
        obj->spriteId != sMoveFxDashSpriteId || obj->spriteId >= MAX_SPRITES ||
        !gSprites[obj->spriteId].inUse)
        return NULL;
    return &gSprites[obj->spriteId];
}

static void ResetMoveFxDash(void)
{
    struct Sprite *sprite = GetMoveFxDashActor();
    if (sprite) {
        sprite->x2 = sMoveFxDashBaseX;
        sprite->y2 = sMoveFxDashBaseY;
    }
    sMoveFxDashBound = FALSE;
}


static struct Sprite *MoveFxSprite(u8 index)
{
    if (index >= sMoveFxCount || sMoveFxIds[index] >= MAX_SPRITES)
        return NULL;
    struct Sprite *sprite = &gSprites[sMoveFxIds[index]];
    if (!sprite->inUse ||
        (sprite->template != &sMoveFxLargeTemplate && sprite->template != &sMoveFxSmallTemplate))
        return NULL;
    return sprite;
}

static void ReleaseMoveFxArt(void)
{
    if (!sMoveFxOwns)
        return;
    for (u8 i = 0; i < sMoveFxCount; i++) {
        struct Sprite *sprite = MoveFxSprite(i);
        if (sprite)
            DestroySprite(sprite);
    }
    sMoveFxCount = 0;
    if (GetSpriteTileStartByTag(D20_MOVE_FX_TAG) == sMoveFxTile && sMoveFxTile != 0xFFFF)
        FreeSpriteTilesByTag(D20_MOVE_FX_TAG);
    if (IndexOfSpritePaletteTag(D20_MOVE_FX_TAG) == sMoveFxPalette && sMoveFxPalette != 0xFF)
        FreeSpritePaletteByTag(D20_MOVE_FX_TAG);
    sMoveFxOwns = FALSE;
}

static void ResetMoveFx(void)
{
    sDice.active = FALSE;
    ResetMoveFxDash();
    ReleaseMoveFxArt();
    sMoveFxFrame = 0;
    sMoveFxPositioned = FALSE;
    sTactical.pending.active = false;
}

static void LoadMoveFxArt(const u8 *art, u16 size, const u16 *pal)
{
    if (!sMoveFxPositioned || GetSpriteTileStartByTag(D20_MOVE_FX_TAG) != 0xFFFF ||
        IndexOfSpritePaletteTag(D20_MOVE_FX_TAG) != 0xFF)
        return;
    const struct SpriteSheet sheet = {art, size, D20_MOVE_FX_TAG};
    LoadSpriteSheet(&sheet);
    sMoveFxTile = GetSpriteTileStartByTag(D20_MOVE_FX_TAG);
    if (sMoveFxTile == 0xFFFF)
        return;
    sMoveFxOwns = TRUE;
    sMoveFxPalette = LoadSpritePaletteWithTag(pal, D20_MOVE_FX_TAG);
    if (sMoveFxPalette == 0xFF)
        ReleaseMoveFxArt();
}

static void AddMoveFxSprite(bool8 small, s16 x, s16 y, u8 tile, bool8 hFlip)
{
    if (!sMoveFxOwns || sMoveFxCount == D20_MOVE_FX_MAX ||
        x + gSpriteCoordOffsetX < 0 || x + gSpriteCoordOffsetX >= 240 ||
        y + gSpriteCoordOffsetY < 25 || y + gSpriteCoordOffsetY >= 124)
        return;
    const struct SpriteTemplate *template = small ? &sMoveFxSmallTemplate : &sMoveFxLargeTemplate;
    u32 id = CreateSprite(template, x, y, 0);
    if (id >= MAX_SPRITES)
        return;
    sMoveFxIds[sMoveFxCount++] = id;
    struct Sprite *sprite = &gSprites[id];
    sprite->coordOffsetEnabled = TRUE;
    sprite->animPaused = TRUE;
    SetSpriteOamFlipBits(sprite, hFlip, FALSE);
    sprite->oam.tileNum = sMoveFxTile + tile;
}

static void StartMoveFx(const D20Unit *actor, const D20Unit *target)
{
    int wx, wy;
    ClearBoardCues();
    sMoveFxFrame = 1;
    sMoveFxKind = sTactical.pending.move;
    sMoveFxPositioned = FALSE;
    PokeDnD_HudMoveStage(sMoveFxKind, NULL);
    if (!d20_field_to_world(&sProjection, actor->x, actor->y, &wx, &wy))
        return;
    SetSpritePosToMapCoords(wx, wy, &sMoveFxX, &sMoveFxY);
    if (!d20_field_to_world(&sProjection, target->x, target->y, &wx, &wy))
        return;
    SetSpritePosToMapCoords(wx, wy, &sMoveFxEndX, &sMoveFxEndY);
    sMoveFxPositioned = TRUE;
    sMoveFxX += 8; sMoveFxEndX += 8;
    sMoveFxY += 2; sMoveFxEndY += 1;
    if (sMoveFxKind == TACKLE || sMoveFxKind == QUICK_ATTACK) {
        /* The actor's real object and grid position never leave their tile. */
        if (sPokemonObjectId < OBJECT_EVENTS_COUNT) {
            const struct ObjectEvent *obj = &gObjectEvents[sPokemonObjectId];
            sMoveFxDashLocalId = obj->localId;
            sMoveFxDashSpriteId = obj->spriteId;
            sMoveFxDashBound = TRUE;
            struct Sprite *sprite = GetMoveFxDashActor();
            if (sprite) {
                sMoveFxDashBaseX = sprite->x2;
                sMoveFxDashBaseY = sprite->y2;
            } else {
                sMoveFxDashBound = FALSE;
            }
        }
        sMoveFxDashDX = target->x > actor->x ? 1 : target->x < actor->x ? -1 : 0;
        sMoveFxDashDY = target->y > actor->y ? 1 : target->y < actor->y ? -1 : 0;
        if (sMoveFxKind == QUICK_ATTACK) {
            LoadMoveFxArt((const u8 *)sQuickDashArt, sizeof(sQuickDashArt), gBattleAnimSpritePal_NewImpact);
            PlaySE(SE_M_JUMP_KICK);
        }
    } else if (sMoveFxKind == THUNDERBOLT) {
        /* A miss cracks beside the target and never plays the contact pulse. */
        if (!sTactical.pending.result.hit) {
            sMoveFxEndX += sMoveFxEndX >= sMoveFxX ? 15 : -15;
            sMoveFxEndY -= 6;
        }
        LoadMoveFxArt(sThunderboltArt, sizeof(sThunderboltArt), gBattleAnimSpritePal_Spark);
        const int lean = sMoveFxEndX < sMoveFxX ? -3 : 3;
        AddMoveFxSprite(TRUE, sMoveFxEndX + 3 * lean, sMoveFxEndY - 45, 8, FALSE);
        PlaySE(SE_M_THUNDERBOLT);
    } else {
        if (!sTactical.pending.result.hit) {
            sMoveFxEndX = (sMoveFxEndX * 3 + sMoveFxX) / 4;
            sMoveFxEndY = (sMoveFxEndY * 3 + sMoveFxY) / 4 - 6;
        }
        LoadMoveFxArt(sVineTravelArt, sizeof(sVineTravelArt), gBattleAnimSpritePal_Vine2);
        AddMoveFxSprite(FALSE, sMoveFxX, sMoveFxY, 0, sMoveFxEndX < sMoveFxX);
        PlaySE(SE_M_JUMP_KICK);
    }
}

/* Share the move-effect slot. Dice always release it before contact FX.
 * The numbered sheet uses only the faces rolled, at most four 32x32 tilesets. */
static EWRAM_DATA u32 sNumbered[4][128];
static const u16 sDicePalette[][16] = {
    {0,RGB(2,3,6),RGB(4,8,14),RGB(5,10,18),RGB(7,13,22),RGB(10,17,27),RGB(15,22,31),RGB(25,30,31),RGB(31,31,31)},
    {0,RGB(2,4,5),RGB(2,9,9),RGB(3,12,11),RGB(2,15,12),RGB(3,18,13),RGB(8,24,16),RGB(20,31,24),RGB(31,31,31)},
    {0,RGB(5,2,4),RGB(12,3,6),RGB(16,4,6),RGB(20,5,7),RGB(25,7,8),RGB(30,11,9),RGB(31,22,19),RGB(31,31,31)},
    {0,RGB(6,3,3),RGB(14,7,2),RGB(20,10,1),RGB(26,14,2),RGB(31,23,4),RGB(31,27,10),RGB(31,31,23),RGB(6,3,2)}
};

static void DrawDiceStage(bool8 land)
{
    const DiceShow *s = &sDice;
    const D20Attack *r = &s->result;
    const u8 base = sDiceStart[s->sides];
    const bool8 gold = !s->damage && r->crit;
    const u8 color = !land ? 0 : gold ? 3 : s->heal ? 1 : s->damage ? 0 :
                     (r->hit != r->saving_throw) ? 1 : 2;
    ReleaseMoveFxArt();
    sMoveFxPositioned = FALSE;
    PokeDnD_DicePanel(s, land);
    if (land && s->mode == DICE_FULL)
        PlaySE(gold ? SE_M_THUNDERBOLT2 : SE_SELECT);
    int wx, wy;
    const D20Unit *u = &sBattle.units[r->saving_throw ? s->target : s->actor];
    if (!d20_field_to_world(&sProjection, u->x, u->y, &wx, &wy)) return;
    s16 x, y;
    SetSpritePosToMapCoords(wx, wy, &x, &y);
    x += 8 + gSpriteCoordOffsetX;
    y += gSpriteCoordOffsetY;
    const int half = s->count * 16;
    if (x < half) x = half;
    if (x > 240 - half) x = 240 - half;
    y = y >= 84 ? y - 24 : y + 34;
    if (y < 59) y = 59;
    if (y > 104) y = 104;
    sMoveFxPositioned = TRUE;
    if (land) {
        for (int i = 0; i < s->count; i++)
            CpuCopy32(sDiceTiles[base + 7 + s->face[i]], sNumbered[i], 512);
        LoadMoveFxArt((const u8 *)sNumbered, 512 * s->count, sDicePalette[color]);
    } else {
        LoadMoveFxArt((const u8 *)sDiceTiles[base], 4096, sDicePalette[0]);
    }
    for (int i = 0; i < s->count; i++) {
        AddMoveFxSprite(FALSE, x - half + 16 + 32 * i - gSpriteCoordOffsetX,
                        y - gSpriteCoordOffsetY, land ? 16 * i : 0, FALSE);
        if (sMoveFxCount != i + 1) {
            ReleaseMoveFxArt(); /* Panel remains usable on OAM exhaustion. */
            break;
        }
    }
}

static bool8 TickDice(u16 keys)
{
    if (!sDice.active) return FALSE;
    enum DiceStep step = DiceTick(&sDice, keys & A_BUTTON);
    if (step == DICE_DONE) {
        ReleaseMoveFxArt();
        sMoveFxPositioned = FALSE;
        if (sTactical.pending.active)
            StartMoveFx(&sBattle.units[sDice.actor], &sBattle.units[sDice.target]);
        else {
            if (!sDice.heal) StartImpact(sDice.target, sDice.result);
            if (sBattle.outcome != FIGHTING) DisplayBattleResult();
            else PokeDnD_HudTactical(&sBattle, &sTactical);
        }
        return TRUE;
    }
    if (step == DICE_LAND || (step == DICE_SPIN && sDice.time == 1))
        DrawDiceStage(step == DICE_LAND);
    static const s8 bounce[] = {0,-3,-6,-8,-9,-10,-10,-9,-8,-6,-3,0};
    for (u8 i = 0; i < sMoveFxCount; i++) {
        struct Sprite *sp = MoveFxSprite(i);
        if (!sp) continue;
        if (step == DICE_SPIN) {
            sp->oam.tileNum = sMoveFxTile + 16 * (((sDice.time - 1) / 3 + i * 3) % 8);
            sp->y2 = bounce[(sDice.time - 1) % 12] / (1 + (sDice.time - 1) / 12);
        } else if (step == DICE_HOLD && !sDice.damage && sDice.mode == DICE_FULL) {
            int age = sDice.time - 37;
            if (sDice.count == 2 && sDice.face[i] != sDice.result.natural && age > 6)
                sp->invisible = age > 15 || (age & 2);
            if (sDice.result.natural == 1 && !sDice.result.saving_throw)
                sp->x2 = age < 12 ? ((age & 2) ? 2 : -2) : 0;
        }
    }
    return TRUE;
}

static bool8 ResolveMoveFx(void)
{
    if (!d20_attack_resolve(&sBattle, &sTactical.pending))
        return FALSE;
    sTactical.attack = sTactical.pending.result;
    PokeDnD_LogAttack(sBattle.round, sTactical.actor, sUnits.enemy, sMoveFxKind, &sTactical.attack);
    StartImpact(sUnits.enemy, sTactical.attack);
    if (sTactical.attack.hit)
        PokeDnD_HudMoveStage(sMoveFxKind, &sBattle.units[sUnits.enemy]);
    return sTactical.attack.hit;
}

static void TickThunderbolt(void)
{
    /* The stock ElectricBolt task uses the four Spark frames at tile offsets
     * 8,12,16,20. Reassemble them from the sky to the target on the field. */
    const int lean = sMoveFxEndX < sMoveFxX ? -3 : 3;
    switch (sMoveFxFrame) {
    case 4: AddMoveFxSprite(TRUE, sMoveFxEndX + 2 * lean, sMoveFxEndY - 31, 12, FALSE); break;
    case 7: AddMoveFxSprite(TRUE, sMoveFxEndX + lean, sMoveFxEndY - 16, 16, FALSE); break;
    case D20_FX_CONTACT:
        if (ResolveMoveFx()) {
            AddMoveFxSprite(TRUE, sMoveFxEndX, sMoveFxEndY - 1, 20, FALSE);
            AddMoveFxSprite(TRUE, sMoveFxEndX - 12, sMoveFxEndY + 3, 8, TRUE);
            AddMoveFxSprite(TRUE, sMoveFxEndX + 12, sMoveFxEndY - 3, 16, FALSE);
            PlaySE(SE_M_THUNDERBOLT2);
        }
        break;
    }
    if (sMoveFxFrame >= 14) {
        for (u8 i = 0; i < sMoveFxCount; i++) {
            struct Sprite *sprite = MoveFxSprite(i);
            if (sprite)
                sprite->invisible = (sMoveFxFrame + i) % 4 < 2;
        }
    }
}

static void TickVineWhip(void)
{
    struct Sprite *sprite = MoveFxSprite(0);
    if (sMoveFxFrame < D20_FX_CONTACT && sprite) {
        const int f = sMoveFxFrame;
        sprite->x = sMoveFxX + (sMoveFxEndX - sMoveFxX) * f / D20_FX_CONTACT;
        sprite->y = sMoveFxY + (sMoveFxEndY - sMoveFxY) * f / D20_FX_CONTACT
                    - f * (D20_FX_CONTACT - f) / 3;
        sprite->oam.tileNum = sMoveFxTile + (f / 2) * 16;
    } else if (sMoveFxFrame == D20_FX_CONTACT) {
        ReleaseMoveFxArt();
        if (ResolveMoveFx()) {
            /* Stock Vine Whip uses the latter four 32×32 SlamHit frames. */
            LoadMoveFxArt(sVineImpactArt + 0x800, 0x800, gBattleAnimSpritePal_WhipHit);
            AddMoveFxSprite(FALSE, sMoveFxEndX, sMoveFxEndY, 0, sMoveFxEndX < sMoveFxX);
            PlaySE(SE_M_SCRATCH);
        }
    } else if (sMoveFxFrame > D20_FX_CONTACT && sprite) {
        const int f = sMoveFxFrame - D20_FX_CONTACT;
        sprite->oam.tileNum = sMoveFxTile + min(f / 3, 3) * 16;
    }
}

static void TickDashMove(void)
{
    /* Tackle has a readable pullback and weight; Quick Attack snaps forward
     * at four ticks, with its own hit cue and no second grid move. */
    static const s8 sTackle[] = {0, -1, -3, -3, -3, -2, 1, 4, 7, 10, 11, 10, 9, 8, 6, 4, 2, 1, 0};
    static const s8 sQuick[] = {0, -1, -2, 4, 10, 13, 12, 8, 5, 2, 0};
    const bool8 quick = sMoveFxKind == QUICK_ATTACK;
    const u8 f = sMoveFxFrame;
    const u8 contact = quick ? 5 : D20_FX_CONTACT;
    s16 offset = quick ? (f < ARRAY_COUNT(sQuick) ? sQuick[f] : 0)
                       : (f < ARRAY_COUNT(sTackle) ? sTackle[f] : 0);
    if (!sTactical.pending.result.hit && offset > 0)
        offset = offset * 2 / 3;
    struct Sprite *sprite = GetMoveFxDashActor();
    if (sprite) {
        sprite->x2 = sMoveFxDashBaseX + sMoveFxDashDX * offset;
        sprite->y2 = sMoveFxDashBaseY + sMoveFxDashDY * offset;
    }
    if (quick && f == 3) {
        AddMoveFxSprite(TRUE, sMoveFxX - 7 * sMoveFxDashDX,
                        sMoveFxY - 7 * sMoveFxDashDY,
                        sMoveFxDashDY ? 4 : 0, sMoveFxDashDX < 0);
    }
    if (f == contact) {
        ReleaseMoveFxArt();
        if (ResolveMoveFx()) {
            LoadMoveFxArt(sDashImpactArt, sizeof(sDashImpactArt), gBattleAnimSpritePal_NewImpact);
            AddMoveFxSprite(FALSE, sMoveFxEndX, sMoveFxEndY, 0, FALSE);
            PlaySE(quick ? SE_M_VITAL_THROW2 : SE_M_COMET_PUNCH);
        }
    } else if (f > contact + (quick ? 4 : 6)) {
        ReleaseMoveFxArt();
    }
}

static bool8 TickMoveFx(void)
{
    if (!sMoveFxFrame)
        return FALSE;
    if (sMoveFxKind == THUNDERBOLT)
        TickThunderbolt();
    else if (sMoveFxKind == VINE_WHIP)
        TickVineWhip();
    else
        TickDashMove();
    const u8 end = sMoveFxKind == QUICK_ATTACK ? 16 : sMoveFxKind == TACKLE ? 22 : D20_FX_END;
    if (++sMoveFxFrame == end) {
        ResetMoveFxDash();
        ReleaseMoveFxArt();
        sMoveFxFrame = 0;
        if (sBattle.outcome == FIGHTING)
            PokeDnD_HudTactical(&sBattle, &sTactical);
    }
    return TRUE;
}

static void AddBoardCue(u8 x, u8 y, u8 art)
{
    int wx, wy;
    s16 sx, sy;
    if (sBoardCount == D20_BOARD_MAX_CUES || !d20_field_to_world(&sProjection, x, y, &wx, &wy))
        return;
    SetSpritePosToMapCoords(wx, wy, &sx, &sy);
    sx += 8;
    sy += 8;
    if (sx + gSpriteCoordOffsetX < 8 || sx + gSpriteCoordOffsetX > 232 ||
        sy + gSpriteCoordOffsetY < 8 || sy + gSpriteCoordOffsetY > 112)
        return;
    u32 id = CreateSprite(&sBoardCueTemplate, sx, sy, art == 2 ? 0 : 180);
    if (id >= MAX_SPRITES) return;
    sBoardIds[sBoardCount++] = id;
    gSprites[id].coordOffsetEnabled = TRUE;
    if (art == 2) gSprites[id].oam.priority = 0;
    StartSpriteAnim(&gSprites[id], art);
}

static void DrawBoardCues(void)
{
    ClearBoardCues();
    if (sTactical.mode == D20_UI_MENU || sBattle.outcome != FIGHTING) return;
    if (GetSpriteTileStartByTag(D20_BOARD_TAG) != 0xFFFF ||
        IndexOfSpritePaletteTag(D20_BOARD_TAG) != 0xFF)
        return;
    if (LoadSpriteSheet(&sBoardCueSheet) == 0xFFFF) return;
    sBoardOwns = TRUE;
    if (LoadSpritePalette(&sBoardCuePalette) == 0xFF) {
        ClearBoardCues();
        return;
    }
    if (sTactical.mode == D20_UI_ATTACK_PREVIEW) {
        const D20Unit *goblin = &sBattle.units[sUnits.enemy];
        AddBoardCue(goblin->x, goblin->y, 2);
    } else {
        AddBoardCue(sTactical.cursorX, sTactical.cursorY,
                    sTactical.dist[sTactical.cursorY][sTactical.cursorX] == D20_UNREACHABLE ? 2 : 1);
        /* Mark nearest reachable visible tiles first; never overfill native OAM. */
        for (unsigned cost = 1; cost <= sBattle.units[sTactical.actor].movement && sBoardCount < D20_BOARD_MAX_CUES; ++cost)
            for (unsigned y = 0; y < D20_H; ++y)
                for (unsigned x = 0; x < D20_W; ++x)
                    if (sTactical.dist[y][x] == cost && (sTactical.cursorX != x || sTactical.cursorY != y))
                        AddBoardCue(x, y, 0);
    }
    gPokeDnDBoardCueCount = sBoardCount;
    if (sBoardCount > gPokeDnDBoardCuePeak) gPokeDnDBoardCuePeak = sBoardCount;
}

static void TacticalWitness(D20UiEvent event)
{
    const D20Unit *u = &sBattle.units[sUnits.human];
    struct MapPosition pos;
    GetPlayerPosition(&pos);
    gPokeDnDTacticMenu = (u32)sTactical.mode | ((u32)sTactical.item << 8)
                       | ((u32)sTactical.cursorX << 16) | ((u32)sTactical.cursorY << 24);
    gPokeDnDTacticBudget = (u32)u->movement | ((u32)u->action << 8)
                         | ((u32)(u8)u->x << 16) | ((u32)(u8)u->y << 24);
    gPokeDnDTacticEvent = (u32)event | ((u32)sTactical.spentMovement << 8)
                        | ((u32)sTactical.spentAction << 16)
                        | ((u32)(u8)sTactical.attack.natural << 24);
    gPokeDnDTacticWorld = (u16)pos.x | ((u32)(u16)pos.y << 16);
    {
        int8_t order[2];
        const unsigned slots = d20_turn_preview(&sBattle, order, 2);
        const u32 active = slots ? sBattle.units[order[0]].role : 0xFF;
        const u32 next = slots > 1 ? sBattle.units[order[1]].role : 0xFF;
        gPokeDnDTurnOrder = active | (next << 8) | ((u32)(sBattle.round & 0xFF) << 16)
                          | (slots << 24);
        gPokeDnDTurnBudget = FighterBudgetWord();
        gPokeDnDTurnUi = (u32)sTactical.page | ((u32)sTactical.command << 8)
                       | ((u32)sTactical.row << 16) | ((u32)sTactical.mode << 24);
    }
}

/* Core movement owns the real tile immediately. Ease the active native
 * actor sprite over a confirmed adjacent step, never on preview/cancel. */
static void TickTacticalStep(bool8 finish)
{
    if (!sStepFrames) {
        if (!finish && sWalkLeft) BeginNextWalkCell();
        return;
    }
    if (finish) sStepFrames = 1;
    --sStepFrames;
    if (sStepObjectId >= OBJECT_EVENTS_COUNT ||
        !gObjectEvents[sStepObjectId].active ||
        gObjectEvents[sStepObjectId].spriteId != sStepSpriteId ||
        !gSprites[sStepSpriteId].inUse)
        return;
    struct Sprite *sprite = &gSprites[sStepSpriteId];
    sprite->x2 = sStepBaseX + sStepDx * sStepFrames / 8;
    sprite->y2 = sStepBaseY + sStepDy * sStepFrames / 8;
    if (!sStepFrames)
        FaceTacticalActor(sStepObjectId, -sStepDx, -sStepDy);
}

static void AnimateTacticalStep(u8 object, int dx, int dy)
{
    if (object >= OBJECT_EVENTS_COUNT ||
        (dx && dy) || dx < -1 || dx > 1 || dy < -1 || dy > 1 || (!dx && !dy))
        return;
    sStepObjectId = object;
    sStepSpriteId = gObjectEvents[object].spriteId;
    if (sStepSpriteId >= MAX_SPRITES || !gSprites[sStepSpriteId].inUse)
        return;
    struct Sprite *sprite = &gSprites[sStepSpriteId];
    sStepBaseX = sprite->x2;
    sStepBaseY = sprite->y2;
    sStepDx = dx * 16;
    sStepDy = dy * 16;
    sStepFrames = 8;
    sprite->x2 += sStepDx;
    sprite->y2 += sStepDy;
    enum Direction face = TacticalDirection(-dx, -dy);
    FaceTacticalActor(object, -dx, -dy);
    StartSpriteAnim(sprite, GetMoveDirectionAnimNum(face));
    SeekSpriteAnim(sprite, 0);
}

/* Recover a shortest path by following the same live preview's distance
 * field downhill. Never skip across blocked metres or world actors. */
static bool8 StageWalk(const D20Unit *actor, u8 object)
{
    static const s8 dx[] = {-1, 1, 0, 0}, dy[] = {0, 0, -1, 1};
    int x = sTactical.cursorX, y = sTactical.cursorY;
    unsigned cost = sTactical.dist[y][x];
    if (!cost || cost >= ARRAY_COUNT(sWalkCells) || object >= OBJECT_EVENTS_COUNT ||
        !gObjectEvents[object].active) return FALSE;
    sWalkObjectId = object;
    sWalkX = actor->x;
    sWalkY = actor->y;
    for (unsigned i = cost; i > 0; --i) {
        sWalkCells[cost - i] = y * D20_W + x;
        bool8 found = FALSE;
        for (unsigned d = 0; d < ARRAY_COUNT(dx); ++d) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx < 0 || nx >= D20_W || ny < 0 || ny >= D20_H) continue;
            if ((i == 1 && nx == actor->x && ny == actor->y) ||
                (i > 1 && sTactical.dist[ny][nx] == i - 1)) {
                x = nx; y = ny; found = TRUE; break;
            }
        }
        if (!found) return FALSE;
    }
    sWalkLeft = cost;
    return TRUE;
}

static void BeginNextWalkCell(void)
{
    if (sWalkObjectId >= OBJECT_EVENTS_COUNT || !gObjectEvents[sWalkObjectId].active) {
        sWalkLeft = 0;
        return;
    }
    unsigned cell = sWalkCells[--sWalkLeft];
    int x = cell % D20_W, y = cell / D20_W, wx, wy;
    if (!d20_field_to_world(&sProjection, x, y, &wx, &wy)) {
        sWalkLeft = 0;
        return;
    }
    MoveObjectEventToMapCoords(&gObjectEvents[sWalkObjectId], wx, wy);
    AnimateTacticalStep(sWalkObjectId, (int)sWalkX - x, (int)sWalkY - y);
    sWalkX = x; sWalkY = y;
    TacticalWitness(D20_UI_EVENT_MOVED);
}

static void HandleTactical(u16 keys)
{
    D20UiKey key = (keys & B_BUTTON) ? D20_UI_KEY_B : (keys & A_BUTTON) ? D20_UI_KEY_A
                 : (keys & DPAD_UP) ? D20_UI_KEY_UP : (keys & DPAD_DOWN) ? D20_UI_KEY_DOWN
                 : (keys & DPAD_LEFT) ? D20_UI_KEY_LEFT : (keys & DPAD_RIGHT) ? D20_UI_KEY_RIGHT
                 : D20_UI_KEY_NONE;
    if (key == D20_UI_KEY_NONE) return;
    if (sStepFrames || sWalkLeft) return;
    const bool8 directingFollower = sTactical.actor == sUnits.pokemon;
    const D20Unit *actor = &sBattle.units[sTactical.actor];
    const u8 object = directingFollower ? sPokemonObjectId : gPlayerAvatar.objectEventId;
    if (key == D20_UI_KEY_A && sTactical.mode == D20_UI_MOVE_PREVIEW &&
        sTactical.dist[sTactical.cursorY][sTactical.cursorX] != D20_UNREACHABLE &&
        !StageWalk(actor, object)) {
        PokeDnD_HudMessage(COMPOUND_STRING("NO VALID PATH"));
        PokeDnD_HudTactical(&sBattle, &sTactical);
        return;
    }
    D20UiEvent event = d20_ui_battle_menu_press(&sTactical, &sBattle, key);
    if (event != D20_UI_EVENT_MOVED) sWalkLeft = 0;
    switch (event) {
    case D20_UI_EVENT_MOVED:
        BeginNextWalkCell();
        if (sFighterGoblin) {
            gPokeDnDFgSteps += sTactical.spentMovement;
            if (gPokeDnDFgState < 2) gPokeDnDFgState = 2;
        }
        PokeDnD_HudMessage(COMPOUND_STRING("POSITION CONFIRMED"));
        break;
    case D20_UI_EVENT_ATTACKED: {
        const D20Unit *target = &sBattle.units[sUnits.enemy];
        FaceTacticalActor(object, target->x - actor->x, target->y - actor->y);
        if (sFighterGoblin) {
            gPokeDnDFgAttacks++;
            if (gPokeDnDFgState < 3) gPokeDnDFgState = 3;
        }
        if (directingFollower) gPokeDnDMilestones |= 64u;
        if (sTactical.pending.active) {
            if (!DiceBegin(&sDice, PokeDnD_DiceMode(), sTactical.actor, sUnits.enemy, &sTactical.pending.result, false))
                StartMoveFx(actor, target);
            else
                ClearBoardCues();
            TacticalWitness(event);
            return;
        } else {
            PokeDnD_LogAttack(sBattle.round, sTactical.actor, sUnits.enemy,
                              directingFollower ? sTactical.selectedMove : TACKLE, &sTactical.attack);
            PokeDnD_HudAttack(!directingFollower ? COMPOUND_STRING("ATTACK") :
                PokeDnD_HudMoveName(sTactical.selectedMove), sTactical.attack);
            if (!DiceBegin(&sDice, PokeDnD_DiceMode(), sTactical.actor, sUnits.enemy, &sTactical.attack, false))
                StartImpact(sUnits.enemy, sTactical.attack);
        }
        break;
    }
    case D20_UI_EVENT_DODGED:
        PokeDnD_HudMessage(COMPOUND_STRING("DODGE UNTIL NEXT TURN"));
        break;
    case D20_UI_EVENT_DASHED:
        gPokeDnDDashCount++;
        gPokeDnDLastDashMovement = sBattle.units[sUnits.human].movement;
        PokeDnD_HudMessage(COMPOUND_STRING("DASH: +SPEED TILES"));
        break;
    case D20_UI_EVENT_COMMAND:
        gPokeDnDMilestones |= 32u;
        PokeDnD_HudMessage(COMPOUND_STRING("FOLLOWER COMMANDED"));
        break;
    case D20_UI_EVENT_POTION:
        PokeDnD_HudMessage(COMPOUND_STRING("POTION: HP RESTORED"));
        break;
    case D20_UI_EVENT_BONUS:
        PokeDnD_HudMessage(COMPOUND_STRING("SECOND WIND: HP RESTORED"));
        break;
    case D20_UI_EVENT_REJECTED:
        PokeDnD_HudMessage(sTactical.reason == D20_UI_WHY_NO_ACTION
            ? COMPOUND_STRING("ACTION ALREADY SPENT") : sTactical.reason == D20_UI_WHY_OUT_OF_RANGE
            ? COMPOUND_STRING("MOVE CLOSER TO TARGET") : COMPOUND_STRING("NOT AVAILABLE"));
        break;
    case D20_UI_EVENT_CANCELLED:
        PokeDnD_HudMessage(COMPOUND_STRING("PREVIEW CANCELLED"));
        break;
    default:
        break;
    }
    if (event == D20_UI_EVENT_POTION || event == D20_UI_EVENT_BONUS) {
        PokeDnD_LogHeal(sBattle.round, &sTactical);
        D20Attack healing = {0};
        healing.faces[0] = sTactical.healFaces[0];
        healing.faces[1] = sTactical.healFaces[1];
        healing.damage_count = healing.faces[1] ? 2 : 1;
        healing.damage_sides = healing.faces[1] ? 4 : 10;
        healing.damage_mod = healing.damage_count;
        DiceBegin(&sDice, PokeDnD_DiceMode(), sTactical.actor, sTactical.actor, &healing, true);
    }
    if (event == D20_UI_EVENT_ENDED_TURN) {
        gPokeDnDDiagnosticState = 3;
        gPokeDnDMilestones |= 4u;
        RunEnemyPhases();
    }
    TacticalWitness(event);
    DrawBoardCues();
    if (!sDice.active) PokeDnD_HudTactical(&sBattle, &sTactical);
}
/* Native field interaction prototype: pressing A next to an existing
 * Rocket actor opens the tactical encounter without the debug chord.
 * Only the original map actor is inspected; spawned debug actors are excluded.
 * A failed admission yields to the normal Emerald interaction. */
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
/* CI-only: R+SELECT creates a native fixture without START/menu ambiguity.
 * L+R+SELECT+START is a GBA soft-reset chord and must never be sent by CI.
 * Create the object on the tile the player faces.
 * The fixture uses upstream Emerald graphics and normal A interaction; it
 * is never compiled into the normal integration or committed as ROM data. */
/* CI-only diagnostics: 0=not attempted, 1=controls locked, 2=invalid facing,
 * 3=blocked tile, 4=occupied tile, 5=allocation/identity conflict, 6=verified spawn, 7=wrong placement.
 * Capture the genuine control lock both at fixture admission and at the
 * ordinary facing-A interaction. No bypass is allowed: a locked field
 * cannot be counted as a successful native encounter. */
EWRAM_DATA volatile u32 gPokeDnDReplayFixtureStatus;
EWRAM_DATA volatile u32 gPokeDnDReplayLockObservations;
EWRAM_DATA volatile u32 gPokeDnDReplayNaturalLockObservations;
EWRAM_DATA volatile u32 gPokeDnDReplayFixtureAttemptCount;
static bool8 SpawnReplayRocket(u16 newKeys, u16 heldKeys)
{
    struct MapPosition player;
    s16 x, y;
    u8 facing;
    if (!(newKeys & SELECT_BUTTON) || !(heldKeys & R_BUTTON) ||
        (heldKeys & (L_BUTTON | START_BUTTON)))
        return FALSE;
    gPokeDnDReplayFixtureAttemptCount++;
    if (ArePlayerFieldControlsLocked()) {
        gPokeDnDReplayLockObservations++;
        gPokeDnDReplayFixtureStatus = 1;
        return TRUE;
    }
    GetPlayerPosition(&player);
    x = player.x;
    y = player.y;
    facing = GetPlayerFacingDirection();
    if (facing == DIR_NORTH) y--;
    else if (facing == DIR_SOUTH) y++;
    else if (facing == DIR_WEST) x--;
    else if (facing == DIR_EAST) x++;
    else {
        gPokeDnDReplayFixtureStatus = 2;
        return TRUE;
    }
    if (!AreCoordsInsidePlayerMap(x, y) || MapGridGetCollisionAt(x, y)) {
        gPokeDnDReplayFixtureStatus = 3;
        return TRUE;
    }
    for (int i = 0; i < OBJECT_EVENTS_COUNT; i++) {
        const struct ObjectEvent *obj = &gObjectEvents[i];
        if (obj->active && obj->mapGroup == gSaveBlock1Ptr->location.mapGroup &&
            obj->mapNum == gSaveBlock1Ptr->location.mapNum &&
            obj->currentCoords.x == x && obj->currentCoords.y == y) {
            gPokeDnDReplayFixtureStatus = 4;
            return TRUE;
        }
    }
    /* Never allocate a second actor with the same map-local identity.
     * A failed or repeated fixture request must not corrupt the object table. */
    u8 fixtureId;
    if (!TryGetObjectEventIdByLocalIdAndMap(230,
            gSaveBlock1Ptr->location.mapNum,
            gSaveBlock1Ptr->location.mapGroup, &fixtureId)) {
        gPokeDnDReplayFixtureStatus = 5;
        return TRUE;
    }
    fixtureId = SpawnSpecialObjectEventParameterized(OBJ_EVENT_GFX_ROCKET_M,
            MOVEMENT_TYPE_NONE, 230, x, y, player.elevation);
    if (fixtureId >= OBJECT_EVENTS_COUNT) {
        gPokeDnDReplayFixtureStatus = 5;
        return TRUE;
    }
    /* Allocation alone is not acceptance: verify the actual native actor
     * occupies the facing tile and belongs to this map and elevation. */
    const struct ObjectEvent *fixture = &gObjectEvents[fixtureId];
    if (!fixture->active || fixture->localId != 230 ||
        fixture->graphicsId != OBJ_EVENT_GFX_ROCKET_M ||
        fixture->mapNum != gSaveBlock1Ptr->location.mapNum ||
        fixture->mapGroup != gSaveBlock1Ptr->location.mapGroup ||
        fixture->currentElevation != player.elevation ||
        fixture->currentCoords.x != x || fixture->currentCoords.y != y) {
        RemoveObjectEvent(&gObjectEvents[fixtureId]);
        gPokeDnDReplayFixtureStatus = 7;
        return TRUE;
    }
    gPokeDnDReplayFixtureStatus = 6;
    return TRUE;
}
#endif
static bool8 TryRocketFieldEncounter(u16 newKeys)
{
    struct MapPosition player;
    s16 targetX, targetY;
    u8 facing;
    if (!(newKeys & A_BUTTON))
        return FALSE;
    if (ArePlayerFieldControlsLocked()) {
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
        gPokeDnDReplayNaturalLockObservations++;
#endif
        return FALSE;
    }
    GetPlayerPosition(&player);
    targetX = player.x;
    targetY = player.y;
    facing = GetPlayerFacingDirection();
    if (facing == DIR_NORTH) targetY--;
    else if (facing == DIR_SOUTH) targetY++;
    else if (facing == DIR_WEST) targetX--;
    else if (facing == DIR_EAST) targetX++;
    else return FALSE;
    for (int i = 0; i < OBJECT_EVENTS_COUNT; i++) {
        const struct ObjectEvent *obj = &gObjectEvents[i];
        if (!obj->active || obj->isPlayer ||
            (obj->graphicsId != OBJ_EVENT_GFX_ROCKET_M && !IsAuthoredGoblin(obj)) ||
            obj->localId == D20_ROCKET_LOCAL_ID ||
            obj->mapGroup != gSaveBlock1Ptr->location.mapGroup ||
            obj->mapNum != gSaveBlock1Ptr->location.mapNum ||
            /* Never hijack a scripted/frozen actor or an NPC on another
             * elevation. Emerald must retain its ordinary interaction. */
            obj->frozen || obj->invisible ||
            obj->currentElevation != player.elevation ||
            /* Moving actors may leave this tile before the engine processes
             * A. Let Emerald handle them rather than starting a fight with
             * an actor already walking away. */
            obj->heldMovementActive || obj->singleMovementActive ||
            obj->currentCoords.x != targetX ||
            obj->currentCoords.y != targetY)
            continue;
        /* StartCombat may allocate sprites and freeze actors. Capture the
         * source NPC identity before those allocations can reuse slots. */
        const u8 localId = obj->localId;
        /* Replay-only L+A / R+A select terminal test scenarios without
         * sending directional movement to Emerald's field controller.
         * The production encounter always uses standard statistics. */
        u8 scenario = D20_SCENARIO_STANDARD;
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
        if ((gMain.heldKeys & (L_BUTTON | R_BUTTON)) == L_BUTTON)
            scenario = D20_SCENARIO_VICTORY;
        else if ((gMain.heldKeys & (L_BUTTON | R_BUTTON)) == R_BUTTON)
            scenario = D20_SCENARIO_DEFEAT;
#endif
        if (StartCombat(scenario, i)) {
            gPokeDnDTriggerCount++;
            gPokeDnDNaturalEncounterCount++;
            gPokeDnDLastNaturalLocalId = localId;
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}
bool8 PokeDnD_HandleOverworldInput(u16 newKeys, u16 heldKeys)
{
    int id;
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
    PokeDnD_SampleSystemStack();
#endif
    if (!sActive) {
#ifdef POKEDND_NATIVE_REPLAY_ROCKET
        if (SpawnReplayRocket(newKeys, heldKeys))
            return TRUE;
#endif
        /* Observe the *real* engine's player tile after normal field input
         * has been restored. Require a new D-pad press first; changing map,
         * stepping during rollback or an idle camera animation cannot pass. */
        if (sWatchPostCancelMove) {
            if (sPostCancelMapGroup != gSaveBlock1Ptr->location.mapGroup ||
                sPostCancelMapNum != gSaveBlock1Ptr->location.mapNum) {
                sWatchPostCancelMove = FALSE;
            } else if (!ArePlayerFieldControlsLocked()) {
                struct MapPosition position;
                if (newKeys & (DPAD_UP | DPAD_DOWN | DPAD_LEFT | DPAD_RIGHT))
                    sSawPostCancelDpad = TRUE;
                GetPlayerPosition(&position);
                if (sSawPostCancelDpad &&
                    (position.x != sPostCancelX || position.y != sPostCancelY)) {
                    gPokeDnDPostCancelMoves++;
                    sWatchPostCancelMove = FALSE;
                }
            }
        }
        if ((newKeys & START_BUTTON) && (heldKeys & D20_DEBUG_CHORD) == D20_DEBUG_CHORD) {
            u8 scenario = D20_SCENARIO_STANDARD;
            if (heldKeys & DPAD_UP)
                scenario = D20_SCENARIO_VICTORY;
            else if (heldKeys & DPAD_DOWN)
                scenario = D20_SCENARIO_DEFEAT;
            gPokeDnDTriggerCount++;
            /* A rejected debug encounter must not leak START to Emerald.\n             * Otherwise the same chord unexpectedly opens the field menu,\n             * obscuring the native admission error and consuming input. */
            (void)StartCombat(scenario, OBJECT_EVENTS_COUNT);
            return TRUE;
        }
        if (TryRocketFieldEncounter(newKeys))
            return TRUE;
        return FALSE;
    }
    /* Always yield to Emerald if the map changed unexpectedly. */
    if (sMapGroup != gSaveBlock1Ptr->location.mapGroup ||
        sMapNum != gSaveBlock1Ptr->location.mapNum) {
        CleanupCombat(FALSE);
        return FALSE;
    }
    /* Field callback runs every native frame, even with no new keypress. */
    TickImpact();
    if (TickDice(newKeys)) return TRUE;
    if (TickMoveFx()) return TRUE;
    TickTacticalStep(FALSE);
    /* A result remains on screen until a separate A/START/B press.
     * A KO caused by an input on this frame cannot auto-dismiss itself. */
    if (sUsesBattleMenu && !sStepFrames && !sWalkLeft &&
        (sResultShown || (sBattle.outcome == FIGHTING && d20_current(&sBattle) == sUnits.human)) &&
        PokeDnD_RollInput(newKeys, &sBattle, &sTactical))
        return TRUE;
    if (sResultShown) {
        if (newKeys & (A_BUTTON | B_BUTTON | START_BUTTON)) {
            const bool8 fighterGoblin = sFighterGoblin;
            CleanupCombat(TRUE);
            if (fighterGoblin)
                gPokeDnDFgState = 5;
            ArmFieldReturnProbe();
            gPokeDnDOutcomeAcks++;
            gPokeDnDDiagnosticState = 5;
            gPokeDnDMilestones |= 16u;
        }
        return TRUE;
    }
    if (sBattle.outcome != FIGHTING) {
        DisplayBattleResult();
        return TRUE;
    }
    if (newKeys & SELECT_BUTTON) {
        CleanupCombat(TRUE);
        ArmFieldReturnProbe();
        gPokeDnDDiagnosticState = 4;
        gPokeDnDMilestones |= 8u;
        return TRUE;
    }
    RunEnemyPhases();
    /* Keep the pre-roll HP and turn ribbon until TickDice reveals the result. */
    if (sDice.active) return TRUE;
    if (sBattle.outcome != FIGHTING) {
        DisplayBattleResult();
        return TRUE;
    }
    if (sUsesBattleMenu && d20_current(&sBattle) == sUnits.human) {
        if (!sTacticalShown) {
            sTacticalShown = TRUE;
            TacticalWitness(D20_UI_EVENT_NONE);
            PokeDnD_HudTactical(&sBattle, &sTactical);
        }
        HandleTactical(newKeys);
        if (sBattle.outcome != FIGHTING) DisplayBattleResult();
        return TRUE;
    }
    id = d20_actor(&sBattle);
    if (d20_current(&sBattle) == sUnits.human && id >= 0 &&
        (id == sUnits.human || id == sUnits.pokemon)) {
        MoveSelected(newKeys);
        if (id == sUnits.human) {
            /* L+START spends the trainer Action to Dash, doubling the
             * remaining tile budget without resetting already-used steps. */
            if ((newKeys & START_BUTTON) && (heldKeys & L_BUTTON)) {
                if (d20_dash(&sBattle, id)) {
                    gPokeDnDDashCount++;
                    gPokeDnDLastDashMovement = sBattle.units[id].movement;
                    PokeDnD_HudMessage(COMPOUND_STRING("DASH +SPEED TILES"));
                } else
                    PokeDnD_HudMessage(COMPOUND_STRING("DASH NEEDS AN ACTION"));
            } else {
            /* Legacy Rocket controls: A deploys; command costs are paid by the trainer. */
            if (sUnits.pokemon >= 0 && (newKeys & A_BUTTON)) {
                if (!sBattle.units[sUnits.pokemon].deployed) {
                    if (!SpawnPikachu())
                        PokeDnD_HudMessage(COMPOUND_STRING("NO ACTION OR FREE TILE"));
                }
                else if (d20_select(&sBattle, sUnits.pokemon))
                    PokeDnD_HudMessage(COMPOUND_STRING("PIKACHU SELECTED"));
                else
                    PokeDnD_HudMessage(COMPOUND_STRING("COMMAND PIKACHU FIRST"));
            }
            if (sUnits.pokemon >= 0 && (newKeys & L_BUTTON)) {
                if (d20_command(&sBattle,sUnits.human,sUnits.pokemon,false)) {
                    gPokeDnDMilestones |= 32u;
                    PokeDnD_HudMessage(COMPOUND_STRING("PIKA ACTION COMMAND"));
                } else
                    PokeDnD_HudMessage(COMPOUND_STRING("ACTION COMMAND UNAVAILABLE"));
            }
            if (sUnits.pokemon >= 0 && (newKeys & R_BUTTON)) {
                if (d20_command(&sBattle,sUnits.human,sUnits.pokemon,true)) {
                    gPokeDnDMilestones |= 32u;
                    PokeDnD_HudMessage(COMPOUND_STRING("PIKA BONUS COMMAND"));
                } else
                    PokeDnD_HudMessage(COMPOUND_STRING("BONUS COMMAND UNAVAILABLE"));
            }
            if (newKeys & START_BUTTON) {
                D20Attack result = AttackWithFeedback(sUnits.human, sUnits.enemy, TACKLE,
                    sFighterGoblin ? COMPOUND_STRING("FIGHTER STRIKE")
                                   : COMPOUND_STRING("HUMAN TACKLE"));
                if (sFighterGoblin && result.legal) {
                    gPokeDnDFgAttacks++;
                    if (gPokeDnDFgState < 3)
                        gPokeDnDFgState = 3;
                }
                StartImpact(sUnits.enemy, result);
            }
            }
        } else {
            D20Attack result = {0};
            /* A commanded Pokemon spends its own Action to Dash, not the
             * trainer's already-paid command resource. */
            if ((newKeys & START_BUTTON) && (heldKeys & L_BUTTON)) {
                if (d20_dash(&sBattle, id)) {
                    gPokeDnDDashCount++;
                    gPokeDnDLastDashMovement = sBattle.units[id].movement;
                    PokeDnD_HudMessage(COMPOUND_STRING("PIKA DASH +SPEED"));
                } else
                    PokeDnD_HudMessage(COMPOUND_STRING("PIKA DASH UNAVAILABLE"));
            } else {
                if (newKeys & A_BUTTON)
                    result = AttackWithFeedback(id, sUnits.enemy, THUNDERBOLT,
                                                COMPOUND_STRING("PIKA THUNDERBOLT"));
                else if (newKeys & R_BUTTON)
                    result = AttackWithFeedback(id, sUnits.enemy, QUICK_ATTACK,
                                                COMPOUND_STRING("PIKA QUICK ATTACK"));
                if (result.legal) {
                    gPokeDnDMilestones |= 64u;
                    StartImpact(sUnits.enemy, result);
                }
            }
        }
        if ((newKeys & B_BUTTON) && sBattle.outcome == FIGHTING) {
            if (sUnits.pokemon >= 0 && id == sUnits.pokemon) {
                if (d20_select(&sBattle,sUnits.human))
                    PokeDnD_HudMessage(COMPOUND_STRING("HUMAN SELECTED"));
            } else if (d20_next(&sBattle)) {
                gPokeDnDDiagnosticState = 3;
                gPokeDnDMilestones |= 4u;
                PokeDnD_HudMessage(COMPOUND_STRING("INITIATIVE ADVANCES"));
                if (sUnits.pokemon >= 0 &&
                    sBattle.units[sUnits.pokemon].deployed &&
                    sBattle.units[sUnits.pokemon].dodging)
                    gPokeDnDMilestones |= 128u;
            }
        }
    }
    if (sBattle.outcome == FIGHTING && !sFighterGoblin)
        RunEnemyPhases();
    if (sBattle.outcome != FIGHTING)
        DisplayBattleResult();
    else if (newKeys)
        PokeDnD_HudRedraw(&sBattle);
    return TRUE; /* Suppress normal field movement and normal Pokémon battles. */
}
