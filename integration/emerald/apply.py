#!/usr/bin/env python3
"""Apply the PokeDnD overworld input hook to an *external* pinned upstream checkout.

No vendor code or Pokémon assets are committed to the PokeDnD repository.
Refuse unknown revisions; exact source anchors are required.
"""
from pathlib import Path
import argparse
import subprocess
import shutil
import json

PIN = "4da9230cf7c1f1d7b0d47b45783b202666fffece"
SOURCE = Path(__file__).resolve().parents[2]



def instrument_stack(startup, linker):
    """Expose linker-grounded stack limits without touching live stack memory.

    The previous boot-time paint ran after InitializeWorkingMemory, when the
    system stack was already active. Writing from .iwram.bss to the system SP
    can overwrite live frames. No stack watermark may be claimed until a
    separately verified, pre-stack-use instrumentation point exists.
    """
    boundary = "    /* BEGIN ROM DATA */"
    if linker.count(boundary) != 1:
        raise RuntimeError("Pinned stack linker anchor mismatch")
    if (startup.count("sp_sys: .word IWRAM_END - 0x1c0") != 1
            or startup.count("sp_irq: .word IWRAM_END - 0x60") != 1
            or startup.count("sp_sys:") != 1
            or startup.count("sp_irq:") != 1):
        raise RuntimeError("Pinned system/IRQ stack tops changed")
    if "__pokednd_stack_low" in linker or "__pokednd_stack_low" in startup:
        raise RuntimeError("Stack instrumentation already installed")
    linker = linker.replace(boundary, """
    __pokednd_stack_low = ALIGN(ADDR(.iwram.bss) + SIZEOF(.iwram.bss), 4);
    __pokednd_stack_top = ORIGIN(IWRAM) + LENGTH(IWRAM) - 0x1c0;
    __pokednd_irq_low = __pokednd_stack_top;
    __pokednd_irq_top = ORIGIN(IWRAM) + LENGTH(IWRAM) - 0x60;
    ASSERT(__pokednd_stack_low >= ORIGIN(IWRAM), "System stack begins below IWRAM")
    ASSERT(__pokednd_stack_low < __pokednd_stack_top, "System stack bounds reversed")
    ASSERT((__pokednd_stack_low & 3) == 0, "System stack low is unaligned")
    ASSERT((__pokednd_stack_top & 3) == 0, "System stack top is unaligned")
    ASSERT(__pokednd_irq_low == __pokednd_stack_top, "System/IRQ stack overlap")
    ASSERT(__pokednd_irq_top <= ORIGIN(IWRAM) + LENGTH(IWRAM), "IRQ stack exceeds IWRAM")
    ASSERT((__pokednd_irq_top & 3) == 0, "IRQ stack top is unaligned")
    ASSERT(__pokednd_irq_top - __pokednd_irq_low == 352, "IRQ stack layout changed")
    ASSERT(__pokednd_stack_top - __pokednd_stack_low >= 1280, "Insufficient system stack and 256-byte safety reserve")
""" + boundary, 1)
    return startup, linker


def instrument_heap(source):
    """Count actual occupied bytes, including allocated block headers."""
    edits = [
        ("static u32 sHeapSize;", """static u32 sHeapSize;
EWRAM_DATA volatile u32 gPokeDnDHeapCurrent = 0;
EWRAM_DATA volatile u32 gPokeDnDHeapPeak = 0;
EWRAM_DATA volatile u32 gPokeDnDHeapFailures = 0;
EWRAM_DATA volatile u32 gPokeDnDHeapCapacity = 0;
EWRAM_DATA volatile u32 gPokeDnDHeapEpoch = 0;"""),
        ("// Alignment\n    if (size & 3)", """/* Never enter the upstream allocation traversal before InitHeap or\n     * after an accounting failure. An invalid epoch is terminal for this\n     * replay, including a saturated allocation-failure counter. */\n    if (gPokeDnDHeapEpoch == 0 ||\n        gPokeDnDHeapEpoch == 0xFFFFFFFFu ||\n        gPokeDnDHeapCurrent == 0xFFFFFFFFu ||\n        gPokeDnDHeapPeak == 0xFFFFFFFFu ||\n        gPokeDnDHeapFailures == 0xFFFFFFFFu ||\n        gPokeDnDHeapCapacity == 0 ||\n        gPokeDnDHeapCurrent > gPokeDnDHeapPeak ||\n        gPokeDnDHeapPeak > gPokeDnDHeapCapacity)\n    {\n        gPokeDnDHeapCurrent = 0xFFFFFFFFu;\n        gPokeDnDHeapPeak = 0xFFFFFFFFu;\n        gPokeDnDHeapFailures = 0xFFFFFFFFu;\n        gPokeDnDHeapEpoch = 0xFFFFFFFFu;\n        return NULL;\n    }\n    /* Reject alignment overflow before the upstream round-up can wrap to zero.\n     * Count this as an allocation failure even for unchecked callers. */\n    if (size > 0xFFFFFFFCu)\n    {\n        if (gPokeDnDHeapFailures == 0xFFFFFFFEu)\n        {\n            gPokeDnDHeapCurrent = 0xFFFFFFFFu;\n            gPokeDnDHeapPeak = 0xFFFFFFFFu;\n            gPokeDnDHeapFailures = 0xFFFFFFFFu;\n            gPokeDnDHeapEpoch = 0xFFFFFFFFu;\n        }\n        else\n            gPokeDnDHeapFailures++;\n        return NULL;\n    }\n\n    // Alignment\n    if (size & 3)"""),
        ("return pos->data;", """/* Account for the allocator's actual block span, including header.
                 * Saturate on corruption rather than wrap into a false low peak. */
                {
                    u32 occupied = pos->size + sizeof(struct MemBlock);
                    if (pos->magic != MALLOC_SYSTEM_ID ||
                        !pos->allocated ||
                        occupied < pos->size ||
                        occupied > gPokeDnDHeapCapacity ||
                        gPokeDnDHeapCurrent == 0xFFFFFFFFu ||
                        gPokeDnDHeapPeak == 0xFFFFFFFFu ||
                        gPokeDnDHeapPeak < gPokeDnDHeapCurrent ||
                        gPokeDnDHeapPeak > gPokeDnDHeapCapacity ||
                        gPokeDnDHeapFailures == 0xFFFFFFFFu ||
                        gPokeDnDHeapEpoch == 0 ||
                        gPokeDnDHeapEpoch == 0xFFFFFFFFu ||
                        gPokeDnDHeapCurrent > gPokeDnDHeapCapacity - occupied)
                    {
                        gPokeDnDHeapCurrent = 0xFFFFFFFFu;
                        gPokeDnDHeapPeak = 0xFFFFFFFFu;
                        gPokeDnDHeapFailures = 0xFFFFFFFFu;
                        gPokeDnDHeapEpoch = 0xFFFFFFFFu;
                        /* The upstream block is already marked allocated.
                         * Do not hand an unaccounted pointer to gameplay. */
                        return NULL;
                    }
                    else
                    {
                        gPokeDnDHeapCurrent += occupied;
                        if (gPokeDnDHeapCurrent > gPokeDnDHeapPeak)
                            gPokeDnDHeapPeak = gPokeDnDHeapCurrent;
                    }
                }
                return pos->data;"""),
        ("if (pos->next == head)\n            return NULL;", """if (pos->next == head)
        {
            /* Exhaustion is an allocator failure too. Never allow the
             * failure counter to wrap or leave a terminal sentinel with
             * an apparently healthy epoch. */
            if (gPokeDnDHeapFailures >= 0xFFFFFFFEu)
            {
                gPokeDnDHeapCurrent = 0xFFFFFFFFu;
                gPokeDnDHeapPeak = 0xFFFFFFFFu;
                gPokeDnDHeapFailures = 0xFFFFFFFFu;
                gPokeDnDHeapEpoch = 0xFFFFFFFFu;
            }
            else
                gPokeDnDHeapFailures++;
            return NULL;
        }"""),
        ("block->allocated = FALSE;\n\n        // If", """/* Preserve the invalid sentinel across subsequent frees. */
        {
            u32 occupied = block->size + sizeof(struct MemBlock);
            if (block->magic != MALLOC_SYSTEM_ID ||
                !block->allocated ||
                occupied < block->size ||
                occupied > gPokeDnDHeapCapacity ||
                gPokeDnDHeapCurrent == 0xFFFFFFFFu ||
                gPokeDnDHeapPeak == 0xFFFFFFFFu ||
                gPokeDnDHeapPeak < gPokeDnDHeapCurrent ||
                gPokeDnDHeapPeak > gPokeDnDHeapCapacity ||
                gPokeDnDHeapFailures == 0xFFFFFFFFu ||
                gPokeDnDHeapEpoch == 0 ||
                gPokeDnDHeapEpoch == 0xFFFFFFFFu ||
                occupied > gPokeDnDHeapCurrent)
            {
                /* A corrupted free is terminal: subsequent InitHeap and
                 * allocation must not present a fresh valid epoch. */
                gPokeDnDHeapCurrent = 0xFFFFFFFFu;
                gPokeDnDHeapPeak = 0xFFFFFFFFu;
                gPokeDnDHeapFailures = 0xFFFFFFFFu;
                gPokeDnDHeapEpoch = 0xFFFFFFFFu;
            }
            else
                gPokeDnDHeapCurrent -= occupied;
        }
        block->allocated = FALSE;

        // If"""),
        ("sHeapSize = heapSize;", """sHeapSize = heapSize;
    /* An invalid epoch or counter is terminal for this replay.  A later
     * InitHeap must not launder an earlier allocation-accounting failure
     * into apparently valid evidence.  Only a fresh boot clears globals. */
    if (heapSize == 0 ||
        gPokeDnDHeapCurrent != 0 ||
        (gPokeDnDHeapEpoch == 0 &&
         (gPokeDnDHeapPeak != 0 || gPokeDnDHeapFailures != 0)) ||
        gPokeDnDHeapEpoch == 0xFFFFFFFFu ||
        gPokeDnDHeapCurrent == 0xFFFFFFFFu ||
        gPokeDnDHeapPeak == 0xFFFFFFFFu ||
        gPokeDnDHeapFailures == 0xFFFFFFFFu ||
        gPokeDnDHeapPeak > gPokeDnDHeapCapacity ||
        gPokeDnDHeapPeak < gPokeDnDHeapCurrent)
    {
        gPokeDnDHeapCurrent = 0xFFFFFFFFu;
        gPokeDnDHeapPeak = 0xFFFFFFFFu;
        gPokeDnDHeapFailures = 0xFFFFFFFFu;
        gPokeDnDHeapEpoch = 0xFFFFFFFFu;
        gPokeDnDHeapCapacity = heapSize;
    }
    else
    {
        gPokeDnDHeapCurrent = 0;
        gPokeDnDHeapPeak = 0;
        gPokeDnDHeapFailures = 0;
        gPokeDnDHeapCapacity = heapSize;
        gPokeDnDHeapEpoch++;
    }"""),
    ]
    for old, new in edits:
        if source.count(old) != 1:
            raise RuntimeError("Pinned allocator anchor mismatch: " + old)
        source = source.replace(old, new, 1)
    return source


def authored_replay_map(original: str) -> str:
    """Append one map-authored opponent; never change existing map IDs/events."""
    data = json.loads(original)
    if data.get("id") != "MAP_OLDALE_TOWN":
        raise RuntimeError("Unexpected replay map identity")
    objects = data["object_events"]
    if len(objects) != 4:
        raise RuntimeError("Pinned Oldale object count changed")
    x, y = 10, 13
    for kind in ("object_events", "warp_events", "coord_events", "bg_events"):
        if any(e.get("x") == x and e.get("y") == y for e in data[kind]):
            raise RuntimeError("Replay opponent location conflicts with existing map event")
    objects.append({
        "graphics_id": "OBJ_EVENT_GFX_ROCKET_M", "x": x, "y": y,
        "elevation": 3, "movement_type": "MOVEMENT_TYPE_FACE_UP",
        "movement_range_x": 0, "movement_range_y": 0,
        "trainer_type": "TRAINER_TYPE_NONE", "trainer_sight_or_berry_tree_id": "0",
        "script": "0", "flag": "0",
    })
    return json.dumps(data, indent=2) + "\n"


def authored_fighter_goblin_map(original: str) -> str:
    """Append the separate Pokemon-free Goblin after the authored Rocket.

    It becomes local ID 6 and is only reachable through the replay-only
    adapter path; the Rocket event and every upstream event stay untouched.
    """
    data = json.loads(original)
    if data.get("id") != "MAP_OLDALE_TOWN":
        raise RuntimeError("Unexpected replay map identity")
    objects = data["object_events"]
    if len(objects) != 5 or objects[4].get("graphics_id") != "OBJ_EVENT_GFX_ROCKET_M":
        raise RuntimeError("Authored Rocket must precede the Goblin fixture")
    x, y = 10, 11
    for kind in ("object_events", "warp_events", "coord_events", "bg_events"):
        if any(e.get("x") == x and e.get("y") == y for e in data.get(kind, [])):
            raise RuntimeError("Replay Goblin location conflicts with existing map event")
    objects.append({
        "graphics_id": "OBJ_EVENT_GFX_BUG_CATCHER", "x": x, "y": y,
        "elevation": 3, "movement_type": "MOVEMENT_TYPE_FACE_DOWN",
        "movement_range_x": 0, "movement_range_y": 0,
        "trainer_type": "TRAINER_TYPE_NONE", "trainer_sight_or_berry_tree_id": "0",
        "script": "0", "flag": "0",
    })
    return json.dumps(data, indent=2) + "\n"

def goblin_graphics(source):
    """Reserve the unused ID immediately below VAR_0 for this replay event only."""
    changes = [
        ("static const struct SpritePalette sObjectEventSpritePalettes[] = {",
         '#include "pokednd_goblin.h"\nstatic const struct SpritePalette sObjectEventSpritePalettes[] = {'),
        ("{gObjectEventPaletteNeonLight,          OBJ_EVENT_PAL_TAG_NEON_LIGHT},",
         "{gObjectEventPaletteNeonLight,          OBJ_EVENT_PAL_TAG_NEON_LIGHT},\n    {sD20GoblinColors, 0xD20A},"),
        ("const struct ObjectEventGraphicsInfo *GetObjectEventGraphicsInfo(u16 graphicsId)\n{",
         "const struct ObjectEventGraphicsInfo *GetObjectEventGraphicsInfo(u16 graphicsId)\n{\n"
         "    if (graphicsId == NUM_OBJ_EVENT_GFX) return &sD20GoblinInfo;"),
        ("const struct ObjectEventTemplate objectEventTemplateLocal = TryGetObjectEventTemplateForOWE(objectEventTemplate);",
         """struct ObjectEventTemplate objectEventTemplateLocal = TryGetObjectEventTemplateForOWE(objectEventTemplate);
    if (mapGroup == MAP_GROUP(MAP_OLDALE_TOWN) && mapNum == MAP_NUM(MAP_OLDALE_TOWN)
        && objectEventTemplateLocal.localId == 6 && objectEventTemplateLocal.graphicsId == OBJ_EVENT_GFX_BUG_CATCHER)
        objectEventTemplateLocal.graphicsId = NUM_OBJ_EVENT_GFX;"""),
    ]
    for old, new in changes:
        if source.count(old) != 1:
            raise RuntimeError("Pinned event graphics anchor changed: " + old)
        source = source.replace(old, new, 1)
    return source

def install(upstream: Path, *, check_only: bool = False, field_replay: bool = False, follower_replay: bool = False,
            follower_species: str = "pikachu"):
    upstream = upstream.resolve()
    sha = subprocess.check_output(["git", "-C", str(upstream),
                                   "rev-parse", "HEAD"], text=True).strip()
    if sha != PIN:
        raise RuntimeError(f"Upstream SHA {sha} is not pinned SHA {PIN}")
    target = upstream / "src/overworld.c"
    content = target.read_text(encoding="utf-8")
    anchor = """void CB1_Overworld(void)
{
    if (gMain.callback2 == CB2_Overworld)
        DoCB1_Overworld(gMain.newKeys, gMain.heldKeys);
}"""
    modified = """void CB1_Overworld(void)
{
    if (gMain.callback2 == CB2_Overworld)
    {
        if (!PokeDnD_HandleOverworldInput(gMain.newKeys, gMain.heldKeys))
            DoCB1_Overworld(gMain.newKeys, gMain.heldKeys);
    }
}"""
    include_anchor = '#include "global.h"\n'
    include_replacement = include_anchor + '#include "pokednd_overworld.h"\n'
    if content.count(anchor) != 1 or content.count(include_anchor) != 1:
        raise RuntimeError("Emerald overworld callback/include mismatch; refusing partial patch")
    target_files = {
        upstream / "include/pokednd_dice.h": SOURCE / "integration/emerald/pokednd_dice.h",
        upstream / "include/pokednd_roll_anim.h": SOURCE / "integration/emerald/pokednd_roll_anim.h",
        upstream / "include/d20.h": SOURCE / "include/d20.h",
        upstream / "include/d20_field.h": SOURCE / "include/d20_field.h",
        upstream / "include/pokednd_overworld.h": SOURCE / "integration/emerald/pokednd_overworld.h",
        upstream / "include/pokednd_hud.h": SOURCE / "integration/emerald/pokednd_hud.h",
        upstream / "src/pokednd_hud.c": SOURCE / "integration/emerald/pokednd_hud.c",
        upstream / "src/d20.c": SOURCE / "src/d20.c",
        upstream / "src/d20_field.c": SOURCE / "src/d20_field.c",
        upstream / "src/pokednd_overworld.c": SOURCE / "integration/emerald/pokednd_overworld.c",
    }
    if field_replay:
        event_source = upstream / "src/event_object_movement.c"
        event_patch = goblin_graphics(event_source.read_text(encoding="utf-8"))
        target_files[upstream / "include/pokednd_goblin.h"] = SOURCE / "integration/emerald/pokednd_goblin.h"
    for dest, origin in target_files.items():
        if not origin.is_file():
            raise RuntimeError(f"Missing own integration source: {origin}")
        if dest.exists():
            raise RuntimeError(f"Destination exists; refusing overwrite: {dest}")
    if follower_species not in ("pikachu", "bulbasaur") or (follower_species != "pikachu" and not follower_replay):
        raise RuntimeError("Follower species is only for opt-in Pikachu/Bulbasaur replays")
    if follower_replay and not field_replay:
        raise RuntimeError("Follower replay requires the explicit outdoor fixture")
    follower_config = upstream / "include/config/overworld.h"
    if follower_replay:
        settings = follower_config.read_text(encoding="utf-8")
        anchor_follow = "#define OW_FOLLOWERS_ENABLED           FALSE"
        if settings.count(anchor_follow) != 1:
            raise RuntimeError("Pinned follower default changed")
        settings = settings.replace(anchor_follow, "#define OW_FOLLOWERS_ENABLED           TRUE", 1)
    # Native upstream quickstart skips Birch's introduction but starts in the
    # moving truck. For automated combat replay only, use a deterministic
    # outdoor spawn clear of Oldale's warps, trigger tiles and fixed NPCs.
    # Normal integration deliberately retains the original truck start.
    replay_target = upstream / "src/new_game.c"
    replay_original = None
    replay_modified = None
    if field_replay:
        if not replay_target.is_file():
            raise RuntimeError("Missing pinned upstream new-game source")
        replay_original = replay_target.read_text(encoding="utf-8")
        original_warp = ("SetWarpDestination(MAP_GROUP(MAP_INSIDE_OF_TRUCK), "
                         "MAP_NUM(MAP_INSIDE_OF_TRUCK), WARP_ID_NONE, -1, -1);")
        replay_warp = ("SetWarpDestination(MAP_GROUP(MAP_OLDALE_TOWN), "
                       "MAP_NUM(MAP_OLDALE_TOWN), WARP_ID_NONE, 10, 12);")
        if replay_original.count(original_warp) != 1:
            raise RuntimeError("Pinned truck start changed; refusing replay field warp")
        if follower_replay:
            # Opt-in replay setup only. The runtime reads these real party
            # slots and does not grant moves to a follower during encounters.
            if follower_species == "bulbasaur":
                # Put a fainted Pokémon ahead of Bulbasaur to verify that
                # tactics uses the same conscious lead as the field follower.
                party_setup = (
                    "        u16 faintedHp = 0;\n"
                    "        CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][0], SPECIES_PIKACHU, 8, 0x12345678, OTID_STRUCT_PLAYER_ID, 15);\n"
                    "        SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP, &faintedHp);\n"
                    "        CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][1], SPECIES_BULBASAUR, 8, 0x12345678, OTID_STRUCT_PLAYER_ID, 15);\n"
                    "        GiveMonInitialMoveset(&gParties[B_TRAINER_PLAYER][1]);\n"
                    "        gPartiesCount[B_TRAINER_PLAYER] = 2;\n")
            else:
                party_setup = (
                    "        CreateMonWithIVs(&gParties[B_TRAINER_PLAYER][0], SPECIES_PIKACHU, 8, 0x12345678, OTID_STRUCT_PLAYER_ID, 15);\n"
                    "        GiveMonInitialMoveset(&gParties[B_TRAINER_PLAYER][0]);\n"
                    "        SetMonMoveSlot(&gParties[B_TRAINER_PLAYER][0], MOVE_THUNDERBOLT, 0);\n"
                    "        SetMonMoveSlot(&gParties[B_TRAINER_PLAYER][0], MOVE_QUICK_ATTACK, 1);\n"
                    "        gPartiesCount[B_TRAINER_PLAYER] = 1;\n")
            replay_warp = ("{\n" + party_setup + "        FlagSet(FLAG_SYS_POKEMON_GET);\n        "
                           + replay_warp + "\n    }")
        replay_modified = replay_original.replace(original_warp, replay_warp, 1)
    replay_map = upstream / "data/maps/OldaleTown/map.json"
    if field_replay:
        map_modified = authored_fighter_goblin_map(
            authored_replay_map(replay_map.read_text(encoding="utf-8")))
    # Heap accounting is required by both native ELF audit paths.
    heap_target = upstream / "src/malloc.c"
    heap_modified = instrument_heap(heap_target.read_text(encoding="utf-8"))
    if field_replay:
        stack_target = upstream / "src/crt0.s"
        linker_target = upstream / "ld_script_modern.ld"
        stack_modified, linker_modified = instrument_stack(stack_target.read_text(), linker_target.read_text())
    if check_only:
        print("PASS: upstream SHA, hook anchors and replay warp verified")
        return
    if follower_replay:
        follower_config.write_text(settings, encoding="utf-8")
    heap_target.write_text(heap_modified, encoding="utf-8")
    if field_replay:
        stack_target.write_text(stack_modified)
        linker_target.write_text(linker_modified)
        event_source.write_text(event_patch, encoding="utf-8")
        replay_target.write_text(replay_modified, encoding="utf-8")
        replay_map.write_text(map_modified, encoding="utf-8")
    target.write_text(content.replace(include_anchor, include_replacement, 1)
                              .replace(anchor, modified, 1), encoding="utf-8")
    for dest, origin in target_files.items():
        shutil.copy2(origin, dest)
    if field_replay:
        # Replay-only source flag. The ordinary adapter never injects an NPC.
        # This is a test fixture using the upstream's own Rocket graphics.
        actor = upstream / "src/pokednd_overworld.c"
        actor.write_text("#define POKEDND_NATIVE_REPLAY_ROCKET 1\n" +
                         ("#define POKEDND_NATIVE_FOLLOWER 1\n" if follower_replay else "") +
                         actor.read_text(encoding="utf-8"), encoding="utf-8")
    if follower_replay:
        hud = upstream / "src/pokednd_hud.c"
        hud.write_text("#define POKEDND_NATIVE_FOLLOWER 1\n" + hud.read_text(encoding="utf-8"), encoding="utf-8")
    print("PASS: installed PokeDnD source adapter in pinned Emerald checkout")

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("upstream", type=Path)
    parser.add_argument("--check-only", action="store_true")
    parser.add_argument("--field-replay", action="store_true",
                        help="CI-only: start outdoors in Oldale Town instead of the moving truck")
    parser.add_argument("--follower-replay", action="store_true",
                        help="Opt-in party lead follow-and-command fixture; requires --field-replay")
    parser.add_argument("--follower-species", choices=("pikachu", "bulbasaur"), default="pikachu",
                        help="Starter Pokémon for the opt-in replay only")
    args = parser.parse_args()
    install(args.upstream, check_only=args.check_only,
            field_replay=args.field_replay, follower_replay=args.follower_replay,
            follower_species=args.follower_species)
