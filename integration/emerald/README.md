# POC-02 — actual Emerald overworld tactical hook (experimental)

Independent of Pokémon: Shattered. The 2024 D&D 5e SRD 5.2.1 is the
rules starting point, not a complete Pokémon×D&D implementation.

## Exact upstream baseline

- https://github.com/rh-hideout/pokeemerald-expansion
- Pinned commit: `4da9230cf7c1f1d7b0d47b45783b202666fffece`
- `apply.py` refuses a mismatching SHA, overwritten destination file, or changed
  overworld callback source anchor. The upstream source is fetched into
  ephemeral GitHub Actions build storage, never vendored here.

## Implemented inside native Emerald

The portable C99 rules engine is compiled into actual Emerald and called by
`CB1_Overworld` before regular field input:

- Debug entry: hold L + R and press START while field controls are unlocked
  and a valid encounter area exists.
- Map projection: the 12×10 combat grid samples real Emerald metatile
  collision, existing object events and map boundaries.
- Independent human / stowed Pikachu / Rocket test combatants, using existing
  `OBJ_EVENT_GFX_ROCKET_M` and `OBJ_EVENT_GFX_PIKACHU` sprites.
- Trainer-shared initiative, movement and basic attacks. Human spends an Action
  or Bonus Action to command Pikachu; an uncommanded Pokémon automatically Dodges
  and attack rolls against it have disadvantage. Pikachu deployment costs the
  human's Action only after its sprite has successfully spawned.
- Simple enemy turn; normal overworld input resumes after the encounter.
- Existing NPCs are temporarily frozen and individually restored afterward.
- SELECT cancellation restores the player's original tile; temporary sprites
  are deleted only when their object local ID and original map identity match.

## Prototype controls

| Game Boy button | In combat |
| --- | --- |
| D-pad | Move active friendly unit on the grid |
| A | Human deploys Pikachu / Pikachu uses Thunderbolt |
| L | Human spends Action to command Pikachu |
| R | Human spends Bonus Action to command Pikachu; selected Pikachu uses Quick Attack |
| START | Human uses Tackle (Action) |
| B | Switch from selected Pikachu to trainer; trainer ends shared turn |
| SELECT | Cancel and return player to original tile |

**Unimplemented:** dedicated turn HUD, cover mechanics, complex AI, actual
class/subclass progression, six deployed Pokémon, type chart, full 5.5e spell
conditions and concentration, animations, quest outcomes, XP, saving and
gameplay persistence. The native tactical inputs now have real mGBA memory
evidence, but the graphical combat presentation and a polished playable loop
still require work.

## Reproducible evidence

Host GCC/Clang/sanitizer and portable map projection tests run through
`make test`. Native CI fetches the pinned upstream, adds the source-only
integration, cross-compiles and checks actual linked ARM ELF symbols, then
boots the ROM in mGBA.

`integration/emerald/ci_field_replay.sh` captures genuine mGBA SDL frames
from an **exact-HEAD source build**, not a stale ROM artifact. Emerald's native
SELECT quickstart normally skips Birch's introduction but still starts inside
the moving truck; repeatedly pressing SELECT cannot bypass that map script.
Only the replay workflow uses `apply.py upstream --field-replay`, which
fail-closed patches the exact pinned `WarpToTruck` source to spawn outdoors
at Oldale Town (10, 12), clear of scripted trigger coordinates and NPCs.
Normal adapter builds preserve Emerald's original new-game warp.

## Play the native overworld slice locally

On Ubuntu 24.04 or Windows WSL2 with Ubuntu, install the same compiler used in
CI, then run from the PokéDND repository root:

```sh
sudo apt-get update
sudo apt-get install -y binutils-arm-none-eabi gcc-arm-none-eabi \
  libnewlib-arm-none-eabi libpng-dev python3 build-essential mgba-sdl
bash tools/build_emerald_demo.sh "$HOME/pokednd-emerald-demo"
mgba "$HOME/pokednd-emerald-demo/PokeDnD-Emerald-Overworld-Demo.gba"
```

This source build fetches the exact pinned expansion, applies the replay map
entry and compiles the complete Emerald image locally. It never uploads the ROM.
At the title screen wait for the prompt, then press **SELECT** to quickstart
outside in Oldale. On the field, hold **R** and press **SELECT** to place the
Rocket test NPC in front of you; press **A** facing it to enter combat. Use
the on-screen combat controls. **SELECT** retreats, and victory or defeat
requires a separate **A** to acknowledge before field movement resumes.
The fixture may fail if another object occupies its tile; move to a clear tile
and try again. The source and native mGBA replay are on draft PR #2.

The replay workflow runs Python regressions for the default/replay boots
and a mock GDB remote peer, then connects directly to the **running mGBA
debugger stub** (`mgba -g`) and reads the exact ARM-linked EWRAM variables.
A real, exact-head mGBA run at commit `d5c5df86521e6570f79d0c5fecc77a3914e64458`
passed 4/4 workflows and returned the following ordered live samples:

| Input checkpoint | Trigger | Failure | Sticky bits | Native state |
| --- | ---: | ---: | ---: | ---: |
| Field baseline | 0 | 0 | 0 | 0 |
| L+R+START encounter | 1 | 0 | 1 | 1 |
| A deploy Pikachu | 1 | 0 | 3 | 2 |
| B advance turn | 1 | 0 | 135 | 3 |
| SELECT cancel | 1 | 0 | 239 | 4 |

The sticky bits at cancellation also confirm a trainer command, legal Pokémon
attack and automatic Dodge were processed. The subsequent fail-closed replay
checks now require distinct live samples for command and attack before
cancellation; these stronger checks must pass at their own exact HEAD.
Evidence: https://github.com/xbaconator9000x/PokeDnD/actions/runs/43707170926

Later exact-head native replay acceptance at commit `1accaf7eebb7b56d5587ff6c4a43d3e0147b03c5` passed all four workflows, including input-driven debug, natural Rocket retreat, victory and defeat. The native outcome validator requires separate attack/turn checkpoints, HP-based terminal damage, result acknowledgement, sprite hit-reaction counters, cleanup and one subsequent overworld movement step. Evidence: https://github.com/xbaconator9000x/PokeDnD/actions/runs/44098534974

**Acceptance boundary:** GitHub reports native input/EWRAM validation success, but the uploaded LCD frames have not yet been independently inspected. The replay-only Oldale warp and victory/defeat modifiers are test fixtures, not default production gameplay. Runtime heap and stack budgets now have automated evidence; independent LCD review and remaining resource measurements are still outstanding. A passing validator or compilation is not a substitute for reviewing native LCD images.

No private ROM bytes, Shattered assets, saves, keys or copyrighted sprite
assets are committed here. Build artifacts are held privately for seven days.

## GBA linked-memory budget (new acceptance gate)

The native integration workflow now runs `tests/test_emerald_gba_memory.py` and
`integration/emerald/audit_gba_memory.py` against the **actual pinned-upstream
ARM ELF**. Its JSON evidence reports allocated EWRAM (256 KiB), IWRAM (32 KiB),
VRAM (96 KiB) and OAM (1 KiB) section ranges, overlapping/overflowing allocations,
and the sizes of named PokéDND RAM objects including `sBattle`. The audit fails
closed if core combat or diagnostic symbols are absent. The JSON is source-derived
build metadata, not proprietary ROM content.

## Runtime resource acceptance

The replay workflow requires matching checkpoint labels for gameplay, heap, OAM,
stack pointer and both stack watermarks in all four scenarios. At exact commit
`816c5fd71fb54cff3438d86194cba40a2a34022d`, the [native replay](https://github.com/xbaconator9000x/PokeDnD/actions/runs/44613633091) and portable core passed; the separate hardware demo and source integration jobs were cancelled.

| Resource | Enforced replay gate |
| --- | --- |
| Heap | Zero allocation failures; stable capacity and reset epoch; monotonic peak; at least 256 bytes remaining at peak |
| System stack | Linker-derived lower bound, top 0x03007E40; at least 256 untouched bytes; minimum capacity 1024 bytes |
| IRQ stack | 0x03007E40–0x03007FA0 (352 bytes); at least 32 untouched bytes |
| OAM | Sampled enabled entries within 128 hardware entries |

Watermarks measure overwritten words, not unwritten stack reservations. Heap
and stack peaks may occur at different times. OAM samples do not establish
peak dynamic sprite allocation. Runtime VRAM ownership, VBlank timing and
independent LCD review remain outstanding. The linked ELF audit is a separate gate.

**Rules provenance:** trainer-group initiative, paid Pokémon commands, automatic
Dodge, species statistics and current encounter balance are experimental
PokéDND prototype rules, **not** asserted to be D&D 2024 SRD 5.2.1 or
source-verified Pokémon 5e (2024) mechanics. The C99 core must remain usable
without Pokémon content; future optional-module rules require independent
source/licence verification before being labelled canonical.

### Rule-by-rule prototype provenance

Reference: [SRD 5.2.1](https://www.dndbeyond.com/srd), CC BY 4.0. The following is a source-code classification, not certification of full SRD fidelity.

| Implementation | Classification and limits |
| --- | --- |
| `d20_mod`, `d20_start`, `d20_attack` | SRD-derived ability modifiers, Dexterity initiative, attack vs AC, natural 1/20 and doubled critical damage dice. Dexterity tie-break is a prototype policy. |
| `d20_dash`, `d20_walk` | SRD-derived movement and Dash; orthogonal five-foot grid, BFS and blocked tiles are implementation choices, not complete movement rules. |
| `d20_command`, `d20_deploy`, `d20_next` | Homebrew trainer-linked initiative, paid commands, deployment delay and automatic Dodge; not verified Pokémon 5e rules. |
| `d20_attack` / Dodge | Partial disadvantage mechanic; does not implement the full SRD Dodge action or its saving-throw benefits and exceptions. |
| Tackle, Quick Attack, Thunderbolt, Sleep Powder | Prototype move definitions and balance. Sleep Powder's CON save and one missed turn are homebrew, not the SRD Sleep spell. |
| `resolve_victory`, party limits | Prototype encounter termination and roster policy, not universal D&D rules. |

No Pokémon 5e 2024 rule is promoted to canonical status by this table. No third-party rules text or compendium is reproduced.

### Battle Menu (Fighter vs Goblin)

The native field prototype keeps both Emerald actors on the overworld. D-pad
navigates the two-column command menu, A selects/previews/confirms, and B
backs out without spending a resource. Move keeps the blue/red projected
board and animates each confirmed traversable cell with its native facing.

- **Action:** Attack previews the Goblin and confirms a real d20 roll;
  Dash spends an action and adds the Fighter's speed in tiles. Dodge spends
  one action and imposes disadvantage on incoming attack rolls until
  the start of your next turn. It requires nonzero speed, even if you
  have already used all movement. With a follower, scroll down past
  Command Follower to find Dodge. Bonus commands remain available if
  you still have a bonus action. Saving throws are unchanged.
- **Bonus:** Second Wind heals up to 1d10 + 1 HP, spending one bonus action
  only on confirmation. This prototype allows one use per encounter; it
  does not model rests. Full HP, an already-spent bonus or an expended use
  refuses confirmation. Off-hand Attack and Bonus Command are unavailable.
- **Move / Items / Inspect / End Turn:** Move spends only the confirmed
  tile cost; Items opens the Fighter’s encounter inventory; Inspect shows AC/HP at
  no cost; End Turn passes to the enemy and refreshes turn resources on
  the next Fighter turn. Reaction is displayed separately, but this
  encounter doesn't implement reaction triggers or spending.

The older Rocket encounter retains its existing controls. The field replay
still requires a real move, target cancellation, d20 action, victory and
native field control; the additional menu presses are physical inputs.

The Fighter starts this encounter with one Potion of Healing. Following the
[2024 D&D Basic Rules](https://www.dndbeyond.com/sources/dnd/br-2024/equipment),
drinking it restores 2d4 + 2 HP, capped at max HP, for one dose and one bonus
action. The submenu shows stock and refusal reasons; confirmation identifies
the Fighter as the recipient. Cancel or refusal leaves stock, HP, dice state,
and turn resources untouched. The empty bag persists across turns and does
not consume Second Wind's independent use. This slice is self-use only;
the encounter loadout is not yet a campaign Bag or save-persistent. At full
HP, the demo disables use so a potion cannot be wasted.

### Opt-in native party follower (Oldale replay)

Install into a disposable pinned pokeemerald-expansion checkout and build:

```sh
python3 integration/emerald/apply.py UPSTREAM --field-replay --follower-replay --follower-species bulbasaur
make -C UPSTREAM -j4 all
```

`pikachu` is the default replay lead. It gets Thunderbolt and Quick Attack
in its actual party slots solely for the developer replay. The Bulbasaur
variant places a fainted Pikachu in slot one and a level 8 Bulbasaur in slot
two, using Expansion's ordinary initial learnset. The adapter takes the
same eligible conscious lead as the native follower, checks that its live
graphics match, and borrows its existing object and sprite. It reads the
party nickname and four known move slots rather than substituting an actor.

The mapped moves are **Tackle, Vine Whip, Quick Attack and Thunderbolt**.
Vine Whip uses the D20 prototype's Strength attack and 1d6 + Strength
modifier on a hit, with two-tile reach and ordinary line of sight. This
lets Bulbasaur hit a target it cannot Tackle without moving nearer.
The others, including Growl and Growth, are still omitted rather than
renamed or replaced. HP, speed, ability scores, rolls and damage still
use the D20 prototype templates. The adapter neither
rewrites moves nor syncs combat damage, stats, status or PP to the party.

Boot the developer fixture with title SELECT. In Oldale press Right, Left,
Down, allowing field movement to complete between inputs, then A to
start the Rocket encounter. At the initial Move cell, press Up,
Right, A to open Bonus, Down twice to highlight Bonus Command, A to
preview the cost, then B to cancel or A to pay. For Action use Up, A
(no Right) and choose Command Follower. The visible counters show exactly
which trainer resource was paid. Pikachu and Bulbasaur both open a separate
follower menu; selecting them again in the same turn does not pay twice
or refresh their movement or action.

From the follower's Move row, select A to preview a path. Pikachu can
move one tile north and select Thunderbolt; Bulbasaur can move one tile
south and select Tackle against the adjacent Rocket. Down, A, A
from the follower's Move row previews then confirms its first known
attack. For Bulbasaur, Down twice instead selects Vine Whip. B returns to
trainer commands and SELECT is the developer
retreat shortcut. On the next field step, the same sprite resumes
following. L+A instead of A **at encounter entry only** selects the
existing one-HP Rocket fixture for a repeatable victory replay; the move
must still land through the rules engine.

Vine Whip plays on the tactical map. A traveling vine uses the pinned
Expansion `Vine2` tiles/palette; its hit reuses the stock Vine Whip script's
`SlamHit` tiles, `WhipHit` palette, four frame offsets/timings, and its
sound effects. The field uses its own OAM and timer, not the battle script
or battle renderer. Confirm spends the follower action and rolls once.
Target HP and hit/KO are applied at contact, not on confirmation; cancel
before confirmation is free. Other commands wait for the short animation.
A miss ends the vine short of the target without an impact or damage. If
OBJ resources are full, the timed rules result still completes without a
visual. Cleanup releases only this effect's sprite resources.

Thunderbolt uses the stock battle script's `Spark` atlas and palette: a
staggered, target-centred bolt descends in sections, then briefly sparks
around the target on a hit. A miss strikes off to the side, without
contact frames or damage; it does not alter the map's brightness. The
same commit/contact/cleanup code as Vine Whip applies; no more than six
16×16 OBJs share the one 24-tile sheet and palette.

Tackle and Quick Attack cue motion on the existing follower sprite. Tackle
pulls back and lunges; Quick Attack uses a shorter snap and a direction-aware
speed streak. Their hit uses the stock basic hitsplat art and each attack's
native sound. The lunge is a render offset only, not movement or collision:
the follower stays on its real tile and the offset is restored afterward.
Missing the target creates no contact hitsplat. The tactical
human attacks and any other unmapped Pokémon moves are unchanged.

Local native mGBA passes cover both payment pools, cancellation without
spending, actual follower movement and the two species' different move
lists, then field control after retreat or victory. The two-unit
Fighter/Goblin fixture remains separate. This is not yet a party swap
menu, a campaign stat conversion, or validation of warps, interiors,
surfing or cold saves.

### Dice log

In a tactical encounter press **L** on your turn or at the victory or
defeat screen. Left shows older rolls, right shows newer rolls and B or L
returns to the same screen. The log captures up to eight events per
encounter. Walking and move effects finish before the log can open.

Initiative uses the initiative total and the starting DEX modifier.
Attack cards show the kept d20, signed modifier, total and AC. Low shows
both physical rolls when Dodge imposes disadvantage. A CON save compares
against DC. Damage dice include critical dice, with the actual HP change
shown separately after the HP cap. Healing shows the dice and modifier
before the HP cap. The log never rolls dice and is cleared on battle entry.

### Animated dice

In the tactical menu, press L then R to cycle Full, Quick and Off. B or L
closes the log. The setting lasts until reset. Full rolls d20s for 36 frames
and damage or healing for 24. A lands the current dice early, then A again
advances. Quick displays just the settled faces. Off keeps the log.
Dodge shows both rolls, fading the discarded die. A critical d20 is gold.
Initiative stays in the log. The rules engine determines all faces.
Player and enemy strikes and heals keep their existing resolution timing.
Deferred follower effects start after the dice, with damage applied at contact.

The OBJ slot is shared with move effects. Up to four 32x32 sprites use one
palette and at most 4096 bytes of OBJ tiles. The numbered sheet reserves
2048 bytes in EWRAM. On allocation failure the text panel still works.
Regenerate the packed d4/d6/d8/d10/d12/d20 sheets with
`node integration/emerald/dice.cjs`. The d12 is ready for future moves.

### Attack forecast

Select an attack in the tactical menu to see its chance of hitting, roll
modifier, target AC, reach in tiles and ordinary damage dice. The forecast
includes natural 1 and 20 rules and both rolls when Dodge applies. Damage
is shown before critical dice and HP limits. Sleep Powder instead shows
the chance of putting the target to sleep, its CON modifier and the save DC.
A confirms the roll and B cancels. Previewing consumes no actions or RNG.

### Initiative and health

The left card is the active turn, marked by a pointer. The right card
shows the next turn. The number beside each name is its initiative total.
The centre tracks the round, movement in tiles, Action (A), Bonus Action
(B) and Reaction (R). In the follower encounter the ally shares its
trainer's card. Both fixtures currently have two initiative slots.

Green ally and red enemy bars track field objects. A gold marker indicates
the acting unit. Health remains at its pre-roll value during dice playback.
The cards remain available if the sprite engine has no free slots.

The Oldale replay maps local event 6 to the original PokéDnD R9 Goblin
Spearman sheet at spawn. The map token remains a compatibility placeholder.
The remap is confined to the test build and leaves other NPCs unchanged.
