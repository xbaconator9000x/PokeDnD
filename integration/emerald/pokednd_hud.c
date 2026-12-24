/*
 * Small GBA-native combat HUD for the prototype's live Emerald overworld.
 * Uses existing Emerald font/window tiles. No ROM art or external assets.
 */
#include "global.h"
#include "d20.h"
#include "menu.h"
#include "palette.h"
#include "constants/rgb.h"
#include "pokednd_hud.h"
#include "string_util.h"
#include "text.h"
#include "window.h"

/* BG0 tile pool 0x40..0x13b, disjoint from Emerald's persistent dialogue
 * window at 0x194. This overlay exists only with field input owned by D20. */
static const struct WindowTemplate sHudWindow = {
    .bg = 0,
    .tilemapLeft = 1,
    .tilemapTop = 0,
    .width = 28,
#ifdef POKEDND_NATIVE_FOLLOWER
    .height = 4, /* Keep the real encounter actors below a 32-px panel. */
#else
    .height = 9,
#endif
    .paletteNum = 15,
    .baseBlock = 0x40
};
static const u8 sHudColors[] = {
    TEXT_COLOR_DARK_GRAY, TEXT_COLOR_WHITE, TEXT_COLOR_LIGHT_GRAY
};
static const u8 sTxtRound[]     = _("D20 R");
static const u8 sTxtTurn[]      = _("   TURN ");
static const u8 sTxtMove[]      = _(" MV");
static const u8 sTxtHuman[]     = _("HUMAN");
static const u8 sTxtPokemon[]   = _("PIKACHU");
static const u8 sTxtRocket[]    = _("ROCKET");
static const u8 sTxtH[]         = _("H ");
static const u8 sTxtP[]         = _("  P ");
static const u8 sTxtR[]         = _("  R ");
static const u8 sTxtSlash[]     = _("/");
static const u8 sTxtSpace[]     = _("  ");
static const u8 sTxtStowed[]    = _("STOWED");
static const u8 sTxtDeploy[]    = _("A:DEPLOY START:HIT B:END");
static const u8 sTxtTrainer[]   = _("A:PIKA START:HIT B:END");
static const u8 sTxtPokemonAct[]= _("A:BOLT R:QUICK B:HUMAN");
static const u8 sTxtTrainerExtra[] = _("L:ACTION R:BONUS L+ST:DASH");
static const u8 sTxtPokemonExtra[] = _("L+START:DASH SELECT:EXIT");
static const u8 sTxtEnemyExtra[] = _("SELECT:EXIT");
static const u8 sTxtAction[] = _(" ACT:");
static const u8 sTxtBonus[] = _(" BON:");
static const u8 sTxtPokemonAction[] = _(" P:ACT:");
static const u8 sTxtDodge[] = _(" P:DODGE");
static const u8 sTxtFinish[]    = _("A/B: RETURN TO FIELD");
static const u8 sTxtBegin[]     = _("ROCKET ENCOUNTER");
/* Pokemon-free Fighter vs Goblin presentation (no Pokemon actor present). */
static const u8 sTxtFighter[]   = _("FIGHTER");
static const u8 sTxtGoblin[]    = _("GOBLIN");
static const u8 sTxtFgBegin[]   = _("GOBLIN ENCOUNTER");
static const u8 sTxtEnemyTurn[] = _("ENEMY TURN");
static const u8 sTxtRoll[]      = _(" d20:");
static const u8 sTxtHit[]       = _(" HIT ");
static const u8 sTxtCrit[]      = _(" CRIT ");
static const u8 sTxtMiss[]      = _(" MISSED");
static const u8 sTxtIllegal[]   = _(" NOT READY");

static EWRAM_DATA bool8 sHudOpen;
static EWRAM_DATA u8 sHudWindowId;
static EWRAM_DATA bool8 sBorrowedBoardWindow;
static EWRAM_DATA s8 sHumanId;
static EWRAM_DATA s8 sPokemonId;
static EWRAM_DATA s8 sEnemyId;
static EWRAM_DATA u8 sHudMessage[48];

/* Render a complete line synchronously: ephemeral stack text is never kept
 * by a deferred printer, avoiding stale pointers on the next field frame. */
static void PrintLine(const u8 *str, u8 y)
{
    AddTextPrinterParameterized4(sHudWindowId, FONT_SMALL, 2, y, 0, 0,
                                 sHudColors, TEXT_SKIP_DRAW, str);
}

static void AppendNumber(u8 *dest, int number)
{
    u8 digits[12];
    if (number < 0)
        number = 0;
    ConvertIntToDecimalStringN(digits, number, STR_CONV_MODE_LEFT_ALIGN, 4);
    StringAppend(dest, digits);
}

static void AppendHp(u8 *dest, const D20Unit *unit)
{
    AppendNumber(dest, unit->hp);
    StringAppend(dest, sTxtSlash);
    AppendNumber(dest, unit->max_hp);
}

/* Existing field UI inks, arranged as small combat cards. No new palette
 * bank, asset or map overlay. The actual 104 px centre remains unobscured. */
static const struct WindowTemplate sBoardStatusWindow = {
    .bg = 0, .tilemapLeft = 2, .tilemapTop = 0,
    .width = 27, .height = 4, .paletteNum = 15, .baseBlock = 0x40
};
static EWRAM_DATA u8 sBoardStatusId;
#define UI_TEAL TEXT_DYNAMIC_COLOR_4
#define UI_FOCUS TEXT_DYNAMIC_COLOR_5
#define UI_COLOUR_OFFSET (15 * 16 + UI_TEAL)
static const u16 sBattleMenuColours[] = {RGB(4, 12, 15), RGB(24, 28, 31)};
static EWRAM_DATA u16 sPreviousMenuColours[2];
static const u8 sBoardInk[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY};
static const u8 sBoardLightInk[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY};

static void BoardText(u8 id, const u8 *text, u8 x, u8 y, bool8 light)
{
    AddTextPrinterParameterized4(id, FONT_SMALL, x, y, 0, 0,
                                 light ? sBoardLightInk : sBoardInk, TEXT_SKIP_DRAW, text);
}

static void BoardHealth(u8 id, u8 x, const u8 *name, const D20Unit *unit, u8 color)
{
    u8 line[28];
    StringCopy(line, name);
    StringAppend(line, COMPOUND_STRING("  "));
    AppendHp(line, unit);
    BoardText(id, line, x, 1, FALSE);
    FillWindowPixelRect(id, TEXT_COLOR_LIGHT_GRAY, x, 12, 63, 2);
    if (unit->hp > 0 && unit->max_hp > 0)
        FillWindowPixelRect(id, color, x, 12, 63 * unit->hp / unit->max_hp, 2);
}

static void Pane(u8 id, u8 x, u8 y, u8 w, u8 h, u8 fill)
{
    FillWindowPixelRect(id, TEXT_COLOR_DARK_GRAY, x, y, w, h);
    FillWindowPixelRect(id, TEXT_COLOR_LIGHT_GRAY, x + 1, y + 1, w - 2, h - 2);
    FillWindowPixelRect(id, fill, x + 2, y + 2, w - 4, h - 4);
}

static void MenuRow(u8 x, u8 y, u8 width, const u8 *label, bool8 selected, bool8 enabled)
{
    static const u8 muted[] = {TEXT_COLOR_TRANSPARENT, TEXT_COLOR_LIGHT_GRAY, TEXT_COLOR_WHITE};
    if (selected) {
        FillWindowPixelRect(sHudWindowId, TEXT_COLOR_DARK_GRAY, x, y + 1, width, 8);
        FillWindowPixelRect(sHudWindowId, UI_FOCUS, x + 1, y + 1, width - 2, 8);
        BoardText(sHudWindowId, COMPOUND_STRING(">"), x + 2, y, FALSE);
    }
    if (!enabled && !selected)
        AddTextPrinterParameterized4(sHudWindowId, FONT_SMALL, x + 9, y, 0, 0,
                                      muted, TEXT_SKIP_DRAW, label);
    else
        BoardText(sHudWindowId, label, x + 9, y, FALSE);
}

static const u8 *LastPlayerResult(const D20Ui *ui, u8 *line)
{
    if (!ui->spentAction || !ui->attack.legal || ui->item != D20_UI_ITEM_END)
        return NULL;
    StringCopy(line, COMPOUND_STRING("d20 "));
    AppendNumber(line, ui->attack.natural);
    if (ui->attack.hit) {
        StringAppend(line, ui->attack.crit ? COMPOUND_STRING(" CRIT ") : COMPOUND_STRING(" HIT "));
        AppendNumber(line, ui->attack.damage);
    } else {
        StringAppend(line, COMPOUND_STRING(" MISS"));
    }
    return line;
}

static EWRAM_DATA u8 sFollowerName[POKEMON_NAME_LENGTH + 8];

const u8 *PokeDnD_HudMoveName(D20Move move)
{
    switch (move) {
    case TACKLE: return COMPOUND_STRING("Tackle");
    case VINE_WHIP: return COMPOUND_STRING("Vine Whip");
    case QUICK_ATTACK: return COMPOUND_STRING("Quick Attack");
    case THUNDERBOLT: return COMPOUND_STRING("Thunderbolt");
    case SLEEP_POWDER: return COMPOUND_STRING("Sleep Powder");
    default: return COMPOUND_STRING("Unknown move");
    }
}

/* Read-only encounter history. Never sample the RNG or hold pointers to
 * mutable actors. A deferred hit becomes visible only at contact. */
enum RollKind { ROLL_INIT, ROLL_STRIKE, ROLL_HEAL };
struct RollEntry {
    D20Attack roll;
    u16 round;
    u8 kind, actor, target, move;
};
#define ROLL_CAP 8
static EWRAM_DATA struct RollEntry sRollLog[ROLL_CAP];
static EWRAM_DATA u8 sRollNext, sRollCount, sRollAge;
static EWRAM_DATA bool8 sRollOpen;

static struct RollEntry *NewRoll(u8 kind, u16 round, int actor)
{
    struct RollEntry *e = &sRollLog[sRollNext];
    *e = (struct RollEntry){.kind = kind, .round = round, .actor = actor};
    sRollNext = (sRollNext + 1) % ROLL_CAP;
    if (sRollCount < ROLL_CAP) ++sRollCount;
    return e;
}

static void LogInitiative(const D20Battle *battle, int actor)
{
    if (actor < 0 || actor >= battle->count) return;
    const D20Unit *unit = &battle->units[actor];
    const int face = unit->initiative - d20_mod(unit->stats[DEX]);
    if (face < 1 || face > 20) return;
    struct RollEntry *e = NewRoll(ROLL_INIT, battle->round, actor);
    e->roll.first_roll = e->roll.natural = face;
    e->roll.total = unit->initiative;
}

void PokeDnD_LogAttack(u16 round, int actor, int target, D20Move move, const D20Attack *attack)
{
    if (!attack->legal) return;
    struct RollEntry *e = NewRoll(ROLL_STRIKE, round, actor);
    e->target = target;
    e->move = move;
    e->roll = *attack;
}

void PokeDnD_LogHeal(u16 round, const D20Ui *ui)
{
    struct RollEntry *e = NewRoll(ROLL_HEAL, round, ui->actor);
    D20Attack *r = &e->roll;
    r->damage = ui->healed;
    r->faces[0] = ui->healFaces[0];
    r->faces[1] = ui->healFaces[1];
    r->damage_count = r->faces[1] ? 2 : 1;
    r->damage_sides = r->faces[1] ? 4 : 10;
    r->damage_mod = r->damage_count;
}

static const u8 *RollName(int id)
{
    if (id == sPokemonId) return sFollowerName;
    if (id == sEnemyId) return sPokemonId < 0 ? COMPOUND_STRING("Goblin") : COMPOUND_STRING("Rocket");
    return sPokemonId < 0 ? COMPOUND_STRING("Fighter") : COMPOUND_STRING("Trainer");
}

static void RollNumber(u8 *line, int n, bool8 sign)
{
    if (n < 0) StringAppend(line, COMPOUND_STRING("-"));
    else if (sign) StringAppend(line, COMPOUND_STRING("+"));
    AppendNumber(line, n < 0 ? -n : n);
}

static EWRAM_DATA u8 sDiceMode;
u8 PokeDnD_DiceMode(void)
{
    return sDiceMode;
}

void PokeDnD_DicePanel(const DiceShow *show, bool8 land)
{
    const D20Attack *r = &show->result;
    u8 line[48];
    if (!sHudOpen || sBoardStatusId == WINDOW_NONE) return;
    Pane(sHudWindowId, 0, 0, 76, 32, UI_TEAL);
    Pane(sHudWindowId, 76, 0, 140, 32, TEXT_COLOR_WHITE);
    BoardText(sHudWindowId, RollName(r->saving_throw ? show->target : show->actor), 5, 3, TRUE);
    BoardText(sHudWindowId, show->heal ? COMPOUND_STRING("Healing") :
              show->damage ? COMPOUND_STRING("Damage") :
              r->saving_throw ? COMPOUND_STRING("CON save") :
              r->second_roll ? COMPOUND_STRING("Dodge") : COMPOUND_STRING("Attack"), 5, 15, TRUE);
    StringCopy(line, COMPOUND_STRING(""));
    AppendNumber(line, show->count);
    StringAppend(line, COMPOUND_STRING("d"));
    AppendNumber(line, show->sides);
    if (!land) {
        StringAppend(line, COMPOUND_STRING(" ..."));
        BoardText(sHudWindowId, COMPOUND_STRING("A: Fast forward"), 82, 15, FALSE);
    } else if (show->damage) {
        StringAppend(line, COMPOUND_STRING("  "));
        int sum = r->damage_mod;
        for (int i = 0; i < show->count; i++) {
            sum += show->face[i];
            RollNumber(line, show->face[i], i != 0);
        }
        if (r->damage_mod) RollNumber(line, r->damage_mod, TRUE);
        StringAppend(line, COMPOUND_STRING("="));
        RollNumber(line, sum < 0 ? 0 : sum, FALSE);
        BoardText(sHudWindowId, show->heal ? COMPOUND_STRING("Healing rolled") :
                  r->crit ? COMPOUND_STRING("Critical damage") : COMPOUND_STRING("Damage rolled"), 82, 15, FALSE);
    } else {
        StringAppend(line, COMPOUND_STRING("  "));
        AppendNumber(line, r->natural);
        RollNumber(line, r->total - r->natural, TRUE);
        StringAppend(line, COMPOUND_STRING("="));
        RollNumber(line, r->total, FALSE);
        StringAppend(line, r->saving_throw ? COMPOUND_STRING("  DC ") : COMPOUND_STRING("  AC "));
        RollNumber(line, r->threshold, FALSE);
        BoardText(sHudWindowId, r->saving_throw ? (r->hit ? COMPOUND_STRING("Asleep") : COMPOUND_STRING("Saved")) :
                  r->crit ? COMPOUND_STRING("Critical hit!") : r->natural == 1 ? COMPOUND_STRING("Natural 1 - Miss") :
                  r->hit ? COMPOUND_STRING("Hit") : COMPOUND_STRING("Miss"), 82, 15, FALSE);
    }
    BoardText(sHudWindowId, line, 82, 3, FALSE);
    CopyWindowToVram(sHudWindowId, COPYWIN_GFX);
}

static void DrawRoll(void)
{
    const struct RollEntry *e = &sRollLog[(sRollNext + ROLL_CAP - 1 - sRollAge) % ROLL_CAP];
    const D20Attack *r = &e->roll;
    const bool8 heal = e->kind == ROLL_HEAL;
    const bool8 init = e->kind == ROLL_INIT;
    u8 line[48];
    const u8 top = sBoardStatusId, bottom = sHudWindowId;
    Pane(top, 0, 0, 73, 32, UI_TEAL);
    Pane(top, 73, 0, 143, 32, TEXT_COLOR_WHITE);
    BoardText(top, COMPOUND_STRING("DICE LOG"), 6, 3, TRUE);
    StringCopy(line, COMPOUND_STRING("Round "));
    AppendNumber(line, e->round);
    BoardText(top, line, 6, 15, TRUE);
    BoardText(top, RollName(e->actor), 78, 3, FALSE);
    if (e->kind == ROLL_STRIKE) {
        BoardText(top, COMPOUND_STRING(">"), 140, 3, FALSE);
        BoardText(top, RollName(e->target), 150, 3, FALSE);
    }
    BoardText(top, init ? COMPOUND_STRING("Initiative") :
              heal ? (r->damage_count == 2 ? COMPOUND_STRING("Potion") : COMPOUND_STRING("Second Wind")) :
              e->actor == sPokemonId ? PokeDnD_HudMoveName(e->move) :
              COMPOUND_STRING("Attack"), 78, 15, FALSE);
    StringCopy(line, COMPOUND_STRING("< "));
    AppendNumber(line, sRollCount - sRollAge);
    StringAppend(line, sTxtSlash);
    AppendNumber(line, sRollCount);
    StringAppend(line, COMPOUND_STRING(" >"));
    BoardText(top, line, 168, 15, FALSE);

    Pane(bottom, 0, 0, 40, 32, UI_TEAL);
    Pane(bottom, 40, 0, 105, 32, TEXT_COLOR_WHITE);
    Pane(bottom, 145, 0, 71, 32, UI_FOCUS);
    BoardText(bottom, !heal ? COMPOUND_STRING("d20") :
              r->damage_count == 2 ? COMPOUND_STRING("2d4") : COMPOUND_STRING("d10"), 9, 3, TRUE);
    StringCopy(line, COMPOUND_STRING(""));
    if (heal) AppendNumber(line, r->faces[0] + r->faces[1]);
    else AppendNumber(line, r->natural);
    BoardText(bottom, line, 13, 15, TRUE);
    StringCopy(line, COMPOUND_STRING(""));
    if (heal) {
        AppendNumber(line, r->faces[0]);
        if (r->faces[1]) RollNumber(line, r->faces[1], TRUE);
        RollNumber(line, r->damage_mod, TRUE);
        StringAppend(line, COMPOUND_STRING("="));
        AppendNumber(line, r->faces[0] + r->faces[1] + r->damage_mod);
    } else {
        AppendNumber(line, r->natural);
        RollNumber(line, r->total - r->natural, TRUE);
        StringAppend(line, COMPOUND_STRING("="));
        RollNumber(line, r->total, FALSE);
        if (!init) {
            StringAppend(line, r->saving_throw ? COMPOUND_STRING("  DC ") : COMPOUND_STRING("  AC "));
            RollNumber(line, r->threshold, FALSE);
        }
    }
    BoardText(bottom, line, 45, 0, FALSE);
    if (r->second_roll) {
        StringCopy(line, COMPOUND_STRING("Low "));
        AppendNumber(line, r->first_roll);
        StringAppend(line, sTxtSlash);
        AppendNumber(line, r->second_roll);
    } else StringCopy(line, init ? COMPOUND_STRING("DEX modifier") :
                       heal ? COMPOUND_STRING("Healing roll") :
                       r->saving_throw ? COMPOUND_STRING("CON save") :
                       r->natural == 1 ? COMPOUND_STRING("Natural 1") : COMPOUND_STRING("Attack roll"));
    BoardText(bottom, line, 45, 9, FALSE);
    if (!heal && r->damage_count) {
        StringCopy(line, COMPOUND_STRING(""));
        AppendNumber(line, r->damage_count);
        StringAppend(line, COMPOUND_STRING("d"));
        AppendNumber(line, r->damage_sides);
        StringAppend(line, COMPOUND_STRING(" "));
        for (u8 i = 0; i < r->damage_count; i++)
            RollNumber(line, r->faces[i], i != 0);
        if (r->damage_mod) RollNumber(line, r->damage_mod, TRUE);
        BoardText(bottom, line, 45, 18, FALSE);
    }
    BoardText(bottom, init ? COMPOUND_STRING("INIT") : heal ? COMPOUND_STRING("HEAL") :
              r->saving_throw ? (r->hit ? COMPOUND_STRING("ASLEEP") : COMPOUND_STRING("SAVED")) :
              r->crit ? COMPOUND_STRING("CRITICAL") : r->hit ? COMPOUND_STRING("HIT") :
              COMPOUND_STRING("MISS"), 150, 0, FALSE);
    if (r->damage_count) {
        StringCopy(line, heal ? COMPOUND_STRING("+") : COMPOUND_STRING("-"));
        AppendNumber(line, r->damage);
        StringAppend(line, COMPOUND_STRING(" HP"));
        BoardText(bottom, line, 150, 9, FALSE);
    }
    BoardText(bottom, sDiceMode == DICE_FULL ? COMPOUND_STRING("R: Full") :
              sDiceMode == DICE_QUICK ? COMPOUND_STRING("R: Quick") :
              COMPOUND_STRING("R: Off"), 150, 18, FALSE);
    if (!r->damage_count || heal)
        BoardText(bottom, COMPOUND_STRING("B: Back"), 45, 18, FALSE);
    CopyWindowToVram(top, COPYWIN_GFX);
    CopyWindowToVram(bottom, COPYWIN_GFX);
}

bool8 PokeDnD_RollInput(u16 keys, const D20Battle *b, const D20Ui *ui)
{
    if (!sHudOpen || sBoardStatusId == WINDOW_NONE || !sRollCount) return FALSE;
    if (!sRollOpen) {
        if (!(keys & L_BUTTON)) return FALSE;
        sRollOpen = TRUE;
        sRollAge = 0;
    } else if (keys & (L_BUTTON | B_BUTTON)) {
        sRollOpen = FALSE;
        PokeDnD_HudTactical(b, ui);
        return TRUE;
    } else if (keys & R_BUTTON) {
        sDiceMode = (sDiceMode + 1) % 3;
    } else if ((keys & DPAD_LEFT) && sRollAge + 1 < sRollCount) {
        ++sRollAge;
    } else if ((keys & DPAD_RIGHT) && sRollAge) {
        --sRollAge;
    } else return TRUE;
    DrawRoll();
    return TRUE;
}

/* Each card represents a real initiative slot. Commanded followers share
 * their owner's slot. Draw the acting slot first, including round rollover. */
static void TurnCard(const D20Battle *b, const D20Ui *ui, int id, u8 x, bool8 now)
{
    const D20Unit *u = &b->units[id];
    const bool8 linked = id == ui->owner && ui->follower >= 0 &&
                         ui->follower < b->count && b->units[ui->follower].deployed;
    const bool8 enemy = id == ui->target;
    u8 line[40];
    Pane(sBoardStatusId, x, 0, 75, 32, now ? UI_TEAL : TEXT_COLOR_WHITE);
    StringCopy(line, now ? COMPOUND_STRING("> ") : COMPOUND_STRING(""));
    StringAppend(line, RollName(id));
    BoardText(sBoardStatusId, line, x + 4, 0, now);
    StringCopy(line, COMPOUND_STRING(""));
    RollNumber(line, u->initiative, FALSE);
    BoardText(sBoardStatusId, line, x + 57, 0, now);
    StringCopy(line, COMPOUND_STRING(""));
    AppendHp(line, u);
    StringAppend(line, COMPOUND_STRING(" AC"));
    AppendNumber(line, u->ac);
    BoardText(sBoardStatusId, line, x + 4, 9, now);
    if (linked) {
        const D20Unit *p = &b->units[ui->follower];
        StringCopy(line, sFollowerName);
        StringAppend(line, COMPOUND_STRING(" "));
        AppendHp(line, p);
        if (GetStringWidth(FONT_SMALL, line, 0) > 67) {
            StringCopy(line, COMPOUND_STRING("Ally "));
            AppendHp(line, p);
        }
    } else if (u->hp <= 0) StringCopy(line, COMPOUND_STRING("Down"));
    else if (u->asleep) StringCopy(line, COMPOUND_STRING("Asleep"));
    else if (u->dodging) StringCopy(line, COMPOUND_STRING("Dodging"));
    else if (b->outcome != FIGHTING) StringCopy(line, COMPOUND_STRING("Standing"));
    else StringCopy(line, now ? COMPOUND_STRING("NOW") : COMPOUND_STRING("NEXT"));
    BoardText(sBoardStatusId, line, x + 4, 18, now);
    int hp = u->hp > 0 && u->max_hp > 0 ? (67 * u->hp + u->max_hp - 1) / u->max_hp : 0;
    FillWindowPixelRect(sBoardStatusId, TEXT_COLOR_LIGHT_GRAY, x + 4, 28, 67, 2);
    if (hp) FillWindowPixelRect(sBoardStatusId, enemy ? TEXT_COLOR_RED : TEXT_COLOR_GREEN,
                                x + 4, 28, hp > 67 ? 67 : hp, 2);
}

static void TurnRibbon(const D20Battle *b, const D20Ui *ui)
{
    int8_t order[2] = {ui->owner, ui->target};
    if (d20_turn_preview(b, order, 2) != 2) {
        order[0] = ui->owner;
        order[1] = ui->target;
    }
    TurnCard(b, ui, order[0], 0, b->outcome == FIGHTING);
    TurnCard(b, ui, order[1], 141, FALSE);
    const D20Unit *u = &b->units[order[0]];
    u8 line[32];
    Pane(sBoardStatusId, 76, 0, 64, 32, UI_FOCUS);
    StringCopy(line, COMPOUND_STRING("Round "));
    AppendNumber(line, b->round);
    BoardText(sBoardStatusId, line, 81, 0, FALSE);
    StringCopy(line, COMPOUND_STRING("Move "));
    AppendNumber(line, u->movement);
    BoardText(sBoardStatusId, line, 81, 9, FALSE);
    StringCopy(line, COMPOUND_STRING("A"));
    AppendNumber(line, u->action);
    StringAppend(line, COMPOUND_STRING(" B"));
    AppendNumber(line, u->bonus);
    StringAppend(line, COMPOUND_STRING(" R"));
    AppendNumber(line, u->reaction);
    BoardText(sBoardStatusId, line, 81, 18, FALSE);
}

void PokeDnD_HudTactical(const D20Battle *b, const D20Ui *ui)
{
    static const u8 *const cmds[] = {
        COMPOUND_STRING("Action"), COMPOUND_STRING("Bonus"), COMPOUND_STRING("Move"),
        COMPOUND_STRING("Items"), COMPOUND_STRING("Inspect"), COMPOUND_STRING("End Turn"),
    };
    static const u8 *const action[] = {
        COMPOUND_STRING("Attack"), COMPOUND_STRING("Dash"),
        COMPOUND_STRING("Dodge"), COMPOUND_STRING("Back"),
    };
    static const u8 *const bonus[] = {
        COMPOUND_STRING("Second Wind"), COMPOUND_STRING("Off-hand Attack"),
        COMPOUND_STRING("Bonus Command"), COMPOUND_STRING("Back"),
    };
    static const u8 *const followerAction[] = {
        COMPOUND_STRING("Attack"), COMPOUND_STRING("Dash"),
        COMPOUND_STRING("Command Follower"), COMPOUND_STRING("Dodge"), COMPOUND_STRING("Back"),
    };
    u8 potionLabel[28];
    const u8 *items[] = {potionLabel, COMPOUND_STRING("Back")};
    static const u8 *const inspect[] = {COMPOUND_STRING("Goblin"), COMPOUND_STRING("Back")};
    u8 line[48];
    if (!sHudOpen || sBoardStatusId == WINDOW_NONE || !b || !ui ||
        ui->actor < 0 || ui->target < 0 || ui->owner < 0 ||
        ui->actor >= b->count || ui->target >= b->count || ui->owner >= b->count)
        return;
    const D20Unit *actor = &b->units[ui->actor], *target = &b->units[ui->target];
    const bool8 hasFollower = ui->follower >= 0 && ui->follower < b->count;
    const bool8 controllingFollower = hasFollower && ui->actor == ui->follower;
    const u8 *foeName = hasFollower ? COMPOUND_STRING("Rocket") : COMPOUND_STRING("Goblin");
    const D20UiReason potion = d20_ui_potion_status(ui, b);
    const D20UiReason wind = d20_ui_wind_status(ui, b);
    const D20AttackStatus strike = d20_attack_status(b, ui->actor, ui->target, TACKLE);
    /* Live scheduler state: the Goblin's own turn is drawn while it holds it. */
    const bool8 enemyTurn = !hasFollower && b->outcome == FIGHTING &&
                            d20_current(b) == ui->target;
    TurnRibbon(b, ui);
    CopyWindowToVram(sBoardStatusId, COPYWIN_GFX);

    FillWindowPixelBuffer(sHudWindowId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    if (b->outcome != FIGHTING) {
        BoardText(sHudWindowId, COMPOUND_STRING("L: Dice log"), 7, 0, TRUE);
        Pane(sHudWindowId, 0, 13, 216, 18, TEXT_COLOR_WHITE);
        const u8 *roll = LastPlayerResult(ui, line);
        if (roll) BoardText(sHudWindowId, roll, 54, 15, FALSE);
        BoardText(sHudWindowId, b->outcome == ALLIES_WIN ? COMPOUND_STRING("Victory") : COMPOUND_STRING("Defeat"), 7, 15, FALSE);
        BoardText(sHudWindowId, COMPOUND_STRING("A/B: Return to field"), 112, 15, FALSE);
    } else if (enemyTurn) {
        Pane(sHudWindowId, 0, 0, 91, 32, UI_TEAL);
        Pane(sHudWindowId, 93, 0, 123, 32, TEXT_COLOR_WHITE);
        BoardText(sHudWindowId, COMPOUND_STRING("Goblin's turn"), 5, 0, TRUE);
        StringCopy(line, COMPOUND_STRING("Move "));
        AppendNumber(line, target->movement);
        StringAppend(line, sTxtSlash);
        AppendNumber(line, target->speed);
        StringAppend(line, COMPOUND_STRING(" tiles"));
        BoardText(sHudWindowId, line, 5, 9, TRUE);
        BoardText(sHudWindowId, COMPOUND_STRING("Acting..."), 5, 18, TRUE);
        BoardText(sHudWindowId, COMPOUND_STRING("Enemy turn in progress"), 99, 0, FALSE);
        StringCopy(line, COMPOUND_STRING("Round "));
        AppendNumber(line, b->round);
        BoardText(sHudWindowId, line, 99, 9, FALSE);
        BoardText(sHudWindowId, COMPOUND_STRING("Next: Fighter"), 99, 18, FALSE);
    } else if (ui->page == D20_PAGE_COMMAND_CONFIRM) {
        Pane(sHudWindowId, 0, 13, 216, 18, TEXT_COLOR_WHITE);
        StringCopy(line, sFollowerName);
        StringAppend(line, ui->commandUsesBonus ? COMPOUND_STRING(": 1 Bonus") :
                     COMPOUND_STRING(": 1 Action"));
        BoardText(sHudWindowId, line, 7, 15, FALSE);
        BoardText(sHudWindowId, COMPOUND_STRING("A: Confirm  B: Back"), 119, 15, FALSE);
    } else if (ui->page == D20_PAGE_POTION_CONFIRM) {
        Pane(sHudWindowId, 0, 0, 105, 32, TEXT_COLOR_WHITE);
        Pane(sHudWindowId, 107, 0, 109, 32, TEXT_COLOR_WHITE);
        BoardText(sHudWindowId, COMPOUND_STRING("Potion of Healing"), 5, 0, FALSE);
        BoardText(sHudWindowId, COMPOUND_STRING("Target: Self"), 5, 9, FALSE);
        BoardText(sHudWindowId, COMPOUND_STRING("Heal 2d4 + 2 HP"), 5, 18, FALSE);
        StringCopy(line, COMPOUND_STRING("In bag: "));
        AppendNumber(line, actor->healing_potions);
        BoardText(sHudWindowId, line, 112, 0, FALSE);
        BoardText(sHudWindowId, COMPOUND_STRING("1 dose + 1 bonus"), 112, 9, FALSE);
        BoardText(sHudWindowId, COMPOUND_STRING("A: Drink  B: Back"), 112, 18, FALSE);
    } else if (ui->mode == D20_UI_ATTACK_PREVIEW) {
        D20Forecast odds;
        D20Move move = controllingFollower ? ui->selectedMove : TACKLE;
        Pane(sHudWindowId, 0, 0, 103, 32, UI_TEAL);
        Pane(sHudWindowId, 105, 0, 111, 32, TEXT_COLOR_WHITE);
        BoardText(sHudWindowId, controllingFollower ? PokeDnD_HudMoveName(move) :
                  hasFollower ? COMPOUND_STRING("Strike Rocket") : COMPOUND_STRING("Strike Goblin"), 5, 0, TRUE);
        if (d20_forecast(b, ui->actor, ui->target, move, &odds) == D20_ATTACK_OK) {
            StringCopy(line, odds.save ? COMPOUND_STRING("Sleep ") : COMPOUND_STRING("Hit "));
            AppendNumber(line, odds.successes / 4);
            switch (odds.successes % 4) {
            case 1: StringAppend(line, COMPOUND_STRING(".25")); break;
            case 2: StringAppend(line, COMPOUND_STRING(".5")); break;
            case 3: StringAppend(line, COMPOUND_STRING(".75")); break;
            }
            StringAppend(line, COMPOUND_STRING("%"));
            BoardText(sHudWindowId, line, 5, 9, TRUE);
            StringCopy(line, odds.disadvantage ? COMPOUND_STRING("Dodge  R") : COMPOUND_STRING("Reach "));
            AppendNumber(line, d20_move_reach(move));
            BoardText(sHudWindowId, line, 5, 18, TRUE);
            StringCopy(line, odds.save ? COMPOUND_STRING("CON") : COMPOUND_STRING("d20"));
            RollNumber(line, odds.modifier, TRUE);
            StringAppend(line, odds.save ? COMPOUND_STRING("  DC ") : COMPOUND_STRING("  AC "));
            RollNumber(line, odds.threshold, FALSE);
            BoardText(sHudWindowId, line, 110, 0, FALSE);
            if (odds.save) StringCopy(line, COMPOUND_STRING("Sleep on fail"));
            else {
                StringCopy(line, COMPOUND_STRING("Damage "));
                AppendNumber(line, odds.dice);
                StringAppend(line, COMPOUND_STRING("d"));
                AppendNumber(line, odds.sides);
                if (odds.damage_mod) RollNumber(line, odds.damage_mod, TRUE);
            }
            BoardText(sHudWindowId, line, 110, 9, FALSE);
            BoardText(sHudWindowId, COMPOUND_STRING("A: Roll  B: Back"), 110, 18, FALSE);
        } else BoardText(sHudWindowId, COMPOUND_STRING("B: Back"), 110, 9, FALSE);
    } else if (ui->mode != D20_UI_MENU || ui->page == D20_PAGE_WIND_CONFIRM) {
        const u8 *hint = COMPOUND_STRING("A: Confirm   B: Back");
        if (ui->mode == D20_UI_MOVE_PREVIEW) {
            u8 cost = ui->dist[ui->cursorY][ui->cursorX];
            StringCopy(line, cost != D20_UNREACHABLE ? COMPOUND_STRING("Move: ") :
                ui->cursorX == actor->x && ui->cursorY == actor->y ? COMPOUND_STRING("Choose a tile") :
                COMPOUND_STRING("Tile blocked"));
            if (cost != D20_UNREACHABLE) {
                AppendNumber(line, cost); StringAppend(line, cost == 1 ? COMPOUND_STRING(" tile") : COMPOUND_STRING(" tiles"));
            }
        } else {
            StringCopy(line, COMPOUND_STRING("Heal 1d10 + 1 HP"));
        }
        Pane(sHudWindowId, 0, 13, 216, 18, TEXT_COLOR_WHITE);
        BoardText(sHudWindowId, line, 7, 15, FALSE);
        BoardText(sHudWindowId, hint, 119, 15, FALSE);
    } else if (ui->page == D20_PAGE_FOLLOWER) {
        Pane(sHudWindowId, 0, 0, 103, 32, UI_TEAL);
        Pane(sHudWindowId, 105, 0, 111, 32, TEXT_COLOR_WHITE);
        BoardText(sHudWindowId, sFollowerName, 5, 0, TRUE);
        StringCopy(line, COMPOUND_STRING("Move "));
        AppendNumber(line, actor->movement);
        StringAppend(line, COMPOUND_STRING("  Action "));
        StringAppend(line, actor->action ? COMPOUND_STRING("1/1") : COMPOUND_STRING("0/1"));
        BoardText(sHudWindowId, line, 5, 9, TRUE);
        const u8 *roll = LastPlayerResult(ui, line);
        const u8 *hint = COMPOUND_STRING("B: Back to Trainer");
        if (!ui->followerMoveCount) {
            hint = COMPOUND_STRING("No supported attacks");
        } else if (!roll && ui->row > 0 && ui->row <= ui->followerMoveCount) {
            D20Move move = ui->followerMoves[ui->row - 1];
            D20AttackStatus status = d20_attack_status(b, ui->actor, ui->target, move);
            if (status == D20_ATTACK_OUT_OF_RANGE)
                hint = COMPOUND_STRING("Out of reach");
            else if (status == D20_ATTACK_BLOCKED)
                hint = COMPOUND_STRING("Blocked by terrain");
            else if (status == D20_ATTACK_NO_ACTION)
                hint = COMPOUND_STRING("Action already spent");
            else if (status == D20_ATTACK_OK) {
                StringCopy(line, COMPOUND_STRING("Reach: "));
                u8 reach = d20_move_reach(move);
                AppendNumber(line, reach);
                StringAppend(line, reach == 1 ? COMPOUND_STRING(" tile") : COMPOUND_STRING(" tiles"));
                hint = line;
            }
        }
        BoardText(sHudWindowId, roll ? roll : hint, 5, 18, TRUE);
        const u8 rows = ui->followerMoveCount + 2;
        const u8 top = ui->row >= 3 ? ui->row - 2 : 0;
        for (u8 i = top; i < rows && i < top + 3; ++i) {
            const bool8 attack = i > 0 && i < rows - 1;
            const u8 *label = attack ? PokeDnD_HudMoveName(ui->followerMoves[i - 1]) :
                i == 0 ? COMPOUND_STRING("Move") : COMPOUND_STRING("Back to Trainer");
            const bool8 enabled = attack ?
                d20_attack_status(b, ui->actor, ui->target, ui->followerMoves[i - 1]) == D20_ATTACK_OK :
                i != 0 || actor->movement != 0;
            MenuRow(109, (i - top) * 9, 99, label, ui->row == i, enabled);
        }
        if (rows > 3)
            BoardText(sHudWindowId, top + 3 < rows ? COMPOUND_STRING("Dn") :
                      COMPOUND_STRING("Up"), 204, 9, FALSE);
    } else if (ui->page == D20_PAGE_COMMANDS) {
        Pane(sHudWindowId, 0, 0, 91, 32, UI_TEAL);
        Pane(sHudWindowId, 93, 0, 123, 32, TEXT_COLOR_WHITE);
        BoardText(sHudWindowId, hasFollower ? COMPOUND_STRING("Trainer's turn") :
                  COMPOUND_STRING("Fighter's turn"), 5, 0, TRUE);
        StringCopy(line, COMPOUND_STRING("Move "));
        AppendNumber(line, actor->movement);
        StringAppend(line, sTxtSlash);
        AppendNumber(line, actor->speed);
        StringAppend(line, COMPOUND_STRING(" tiles"));
        BoardText(sHudWindowId, line, 5, 9, TRUE);
        const u8 *roll = LastPlayerResult(ui, line);
        if (roll) {
            BoardText(sHudWindowId, roll, 5, 18, TRUE);
        } else if (ui->healed) {
            StringCopy(line, COMPOUND_STRING("Healed "));
            AppendNumber(line, ui->healed);
            StringAppend(line, COMPOUND_STRING(" HP"));
            BoardText(sHudWindowId, line, 5, 18, TRUE);
        } else BoardText(sHudWindowId,
                  ui->command == D20_CMD_INSPECT ? COMPOUND_STRING("No cost") :
                  ui->command == D20_CMD_END ? COMPOUND_STRING("Next turn") :
                  COMPOUND_STRING("L: Dice log"), 5, 18, TRUE);
        for (u8 i = 0; i < 6; ++i)
            MenuRow(96 + (i % 2) * 58, (i / 2) * 9, 57, cmds[i], ui->command == i, TRUE);
    } else {
        const bool8 a = ui->page == D20_PAGE_ACTION, z = ui->page == D20_PAGE_BONUS;
        const bool8 info = ui->page == D20_PAGE_INSPECT;
        const bool8 bag = ui->page == D20_PAGE_ITEMS;
        StringCopy(potionLabel, COMPOUND_STRING("Healing Potion x"));
        AppendNumber(potionLabel, actor->healing_potions);
        const u8 *const *labels = a ? (hasFollower ? followerAction : action) : z ? bonus : info ? inspect : items;
        const D20UiReason command = hasFollower ? d20_ui_command_status(ui, b, z) : D20_UI_WHY_UNAVAILABLE;
        const u8 *title, *reason, *detail;
        u8 count = a ? (hasFollower ? 5 : 4) : z ? 4 : 2;
        u8 top = ui->row >= 3 ? ui->row - 2 : 0;
        Pane(sHudWindowId, 0, 0, 103, 32, TEXT_COLOR_WHITE);
        Pane(sHudWindowId, 105, 0, 111, 32, TEXT_COLOR_WHITE);
        title = a ? COMPOUND_STRING("Action") : z ? COMPOUND_STRING("Bonus action") :
                info ? (hasFollower ? COMPOUND_STRING("Inspect Rocket") :
                        COMPOUND_STRING("Inspect Goblin")) : COMPOUND_STRING("Items / Bag");
        detail = COMPOUND_STRING("A: Select  B: Back");
        if (info && ui->row == 0) {
            StringCopy(line, COMPOUND_STRING("AC "));
            AppendNumber(line, target->ac);
            StringAppend(line, COMPOUND_STRING("   HP "));
            AppendHp(line, target);
            reason = line;
            detail = COMPOUND_STRING("Reactions not in demo");
        } else if (ui->row == count - 1) {
            reason = COMPOUND_STRING("Return to commands");
        } else if (hasFollower && (a || z) && ui->row == 2) {
            reason = command == D20_UI_WHY_USED ? COMPOUND_STRING("Already commanded") :
                     command == D20_UI_WHY_NO_ACTION ? COMPOUND_STRING("Action spent") :
                     command == D20_UI_WHY_NO_BONUS ? COMPOUND_STRING("Bonus spent") :
                     command == D20_UI_WHY_NONE ? sFollowerName :
                     COMPOUND_STRING("No follower ready");
            detail = command == D20_UI_WHY_USED ? COMPOUND_STRING("Select at no cost") :
                     z ? COMPOUND_STRING("Cost: 1 bonus") : COMPOUND_STRING("Cost: 1 action");
        } else if (a && ui->row == count - 2) {
            reason = !actor->action ? COMPOUND_STRING("Action spent") :
                     !actor->speed ? COMPOUND_STRING("Speed is zero") :
                     COMPOUND_STRING("Foes roll lower");
            detail = COMPOUND_STRING("Cost: 1 action");
        } else if (a && ui->row < 2) {
            reason = !actor->action ? COMPOUND_STRING("Action spent") :
                     ui->row == 1 ? COMPOUND_STRING("+Speed in tiles") :
                     strike == D20_ATTACK_OUT_OF_RANGE ? COMPOUND_STRING("Move closer first") :
                     strike == D20_ATTACK_BLOCKED ? COMPOUND_STRING("Target blocked") :
                     COMPOUND_STRING("Roll d20 vs AC");
            detail = COMPOUND_STRING("Cost: 1 action");
        } else if (z && ui->row == 0) {
            reason = wind == D20_UI_WHY_USED ? COMPOUND_STRING("Already used") :
                     wind == D20_UI_WHY_FULL_HP ? COMPOUND_STRING("Already at full HP") :
                     wind == D20_UI_WHY_NO_BONUS ? COMPOUND_STRING("Bonus spent") :
                     COMPOUND_STRING("Heal 1d10 + 1 HP");
            detail = COMPOUND_STRING("1 bonus; 1 use/fight");
        } else if (bag) {
            reason = potion == D20_UI_WHY_NO_STOCK ? COMPOUND_STRING("Out of stock") :
                     potion == D20_UI_WHY_NO_BONUS ? COMPOUND_STRING("Bonus spent") :
                     potion == D20_UI_WHY_FULL_HP ? COMPOUND_STRING("Already at full HP") :
                     COMPOUND_STRING("Heal 2d4 + 2 HP");
            detail = COMPOUND_STRING("1 dose + 1 bonus");
        } else {
            reason = info ? COMPOUND_STRING("No cost") : COMPOUND_STRING("Unavailable in demo");
        }
        BoardText(sHudWindowId, title, 5, 0, FALSE);
        BoardText(sHudWindowId, reason, 5, 9, FALSE);
        BoardText(sHudWindowId, detail, 5, 18, FALSE);
        for (u8 i = top; i < count && i < top + 3; ++i) {
            const bool8 enabled = i == count - 1 || info ||
                (a && (i == 0 ? strike == D20_ATTACK_OK : i == 1 && actor->action)) ||
                (a && i == count - 2 && actor->action && actor->speed) ||
                (z && i == 0 && wind == D20_UI_WHY_NONE) ||
                (bag && i == 0 && potion == D20_UI_WHY_NONE) ||
                ((a || z) && i == 2 && (command == D20_UI_WHY_NONE || command == D20_UI_WHY_USED));
            const u8 *label = info && i == 0 ? foeName : labels[i];
            if ((a || z) && i == 2 && command == D20_UI_WHY_USED)
                label = COMPOUND_STRING("Select Follower");
            MenuRow(109, (i - top) * 9, 99, label, ui->row == i, enabled);
        }
        if (count > 3)
            BoardText(sHudWindowId, top ? COMPOUND_STRING("Up") : COMPOUND_STRING("Dn"), 204, 9, FALSE);
    }
    CopyWindowToVram(sHudWindowId, COPYWIN_GFX);
}
void PokeDnD_HudRedraw(const D20Battle *battle)
{
    u8 line[76];
    const D20Unit *human;
    const D20Unit *pokemon;
    const D20Unit *rocket;
    int actor;
    if (!sHudOpen || battle == NULL)
        return;
    if (sHumanId < 0 || sEnemyId < 0 ||
        sHumanId >= battle->count || sPokemonId >= battle->count ||
        sEnemyId >= battle->count)
        return;

    human = &battle->units[sHumanId];
    pokemon = sPokemonId >= 0 ? &battle->units[sPokemonId] : NULL;
    rocket = &battle->units[sEnemyId];
    actor = d20_actor(battle);

    if (pokemon == NULL || sBorrowedBoardWindow) return;
#ifdef POKEDND_NATIVE_FOLLOWER
    /* The test keeps the proven Rocket controls, but not the debug-sized HUD
     * that could cover Pikachu or the opposing actor on the field. */
    FillWindowPixelBuffer(sHudWindowId, PIXEL_FILL(TEXT_COLOR_DARK_GRAY));
    StringCopy(line, actor == sPokemonId ? COMPOUND_STRING("PIKACHU  HP ") : COMPOUND_STRING("TRAINER  HP "));
    AppendHp(line, actor == sPokemonId ? pokemon : human);
    StringAppend(line, COMPOUND_STRING("   ROCKET "));
    AppendHp(line, rocket);
    PrintLine(line, 0);
    if (battle->outcome != FIGHTING)
        PrintLine(sTxtFinish, 10);
    else if (d20_current(battle) == sEnemyId)
        PrintLine(sTxtEnemyTurn, 10);
    else if (actor == sPokemonId)
        PrintLine(sTxtPokemonAct, 10);
    else
        PrintLine(pokemon->deployed ? COMPOUND_STRING("L:ACTION R:BONUS ST:HIT B:END")
                                     : sTxtDeploy, 10);
    PrintLine(sHudMessage, 20);
    CopyWindowToVram(sHudWindowId, COPYWIN_GFX);
    return;
#endif
    FillWindowPixelBuffer(sHudWindowId, PIXEL_FILL(TEXT_COLOR_DARK_GRAY));
    StringCopy(line, sTxtRound);
    AppendNumber(line, battle->round);
    StringAppend(line, sTxtTurn);
    if (d20_current(battle) == sEnemyId)
        StringAppend(line, sTxtRocket);
    else if (actor == sPokemonId)
        StringAppend(line, sTxtPokemon);
    else
        StringAppend(line, sTxtHuman);
    if (actor >= 0 && actor < battle->count) {
        StringAppend(line, sTxtMove);
        AppendNumber(line, battle->units[actor].movement);
    }
    PrintLine(line, 0);

    StringCopy(line, sTxtH);
    AppendHp(line, human);
    StringAppend(line, sTxtP);
    if (pokemon->deployed)
        AppendHp(line, pokemon);
    else
        StringAppend(line, sTxtStowed);
    StringAppend(line, sTxtR);
    AppendHp(line, rocket);
    PrintLine(line, 12);

    StringCopy(line, sTxtAction);
    AppendNumber(line, human->action);
    StringAppend(line, sTxtBonus);
    AppendNumber(line, human->bonus);
    if (pokemon->deployed && pokemon->dodging)
        StringAppend(line, sTxtDodge);
    else if (pokemon->deployed && pokemon->commanded) {
        StringAppend(line, sTxtPokemonAction);
        AppendNumber(line, pokemon->action);
    }
    PrintLine(line, 24);

    if (battle->outcome != FIGHTING)
        PrintLine(sTxtFinish, 36);
    else if (d20_current(battle) == sEnemyId)
        PrintLine(sTxtEnemyTurn, 36);
    else if (actor == sPokemonId)
        PrintLine(sTxtPokemonAct, 36);
    else if (!pokemon->deployed)
        PrintLine(sTxtDeploy, 36);
    else
        PrintLine(sTxtTrainer, 36);
    if (battle->outcome == FIGHTING && d20_current(battle) != sEnemyId)
        PrintLine(actor == sPokemonId ? sTxtPokemonExtra : sTxtTrainerExtra, 48);
    else
        PrintLine(sTxtEnemyExtra, 48);
    PrintLine(sHudMessage, 60);
    CopyWindowToVram(sHudWindowId, COPYWIN_GFX);
}

/* Update only the affected fields while native OBJ animation is running.
 * A full tactical pane redraw costs several LCD refreshes. */
void PokeDnD_HudMoveStage(D20Move move, const D20Unit *target)
{
    if (!sHudOpen || sBoardStatusId == WINDOW_NONE)
        return;
    if (target) {
        FillWindowPixelRect(sBoardStatusId, TEXT_COLOR_WHITE, 149, 3, 65, 9);
        BoardHealth(sBoardStatusId, 150, COMPOUND_STRING("Rocket"), target, TEXT_COLOR_GREEN);
        CopyWindowToVram(sBoardStatusId, COPYWIN_GFX);
    } else {
        FillWindowPixelRect(sHudWindowId, TEXT_COLOR_WHITE, 3, 15, 210, 13);
        u8 line[24];
        StringCopy(line, PokeDnD_HudMoveName(move));
        StringAppend(line, COMPOUND_STRING("!"));
        BoardText(sHudWindowId, line, 7, 15, FALSE);
        CopyWindowToVram(sHudWindowId, COPYWIN_GFX);
    }
}

void PokeDnD_HudMessage(const u8 *message)
{
    if (sHudOpen && message != NULL)
        StringCopy(sHudMessage, message);
}

void PokeDnD_HudAttack(const u8 *move, D20Attack attack)
{
    if (!sHudOpen || move == NULL)
        return;
    StringCopy(sHudMessage, move);
    if (!attack.legal) {
        StringAppend(sHudMessage, sTxtIllegal);
        return;
    }
    /* Show the actual natural d20 roll, not an invented animation result. */
    StringAppend(sHudMessage, sTxtRoll);
    AppendNumber(sHudMessage, attack.natural);
    if (!attack.hit) {
        StringAppend(sHudMessage, sTxtMiss);
    } else {
        StringAppend(sHudMessage, attack.crit ? sTxtCrit : sTxtHit);
        AppendNumber(sHudMessage, attack.damage);
    }
}

/* Inspect the actual allocation: upstream AddWindow can replace baseBlock
 * when automatic allocation is enabled. Do not draw over another BG0 window. */
static bool8 HudWindowOwnsTiles(u32 id)
{
    const struct WindowTemplate *hud;
    u32 end, i;
    if (id >= WINDOWS_MAX)
        return FALSE;
    hud = &gWindows[id].window;
    end = hud->baseBlock + hud->width * hud->height;
    /* Field BG0 uses a 32x32 text tilemap. Reject invalid geometry. */
    if (hud->bg != 0 || gWindows[id].tileData == NULL || end > 1024
        || hud->width == 0 || hud->height == 0
        || hud->tilemapLeft + hud->width > 32
        || hud->tilemapTop + hud->height > 32)
        return FALSE;
    for (i = 0; i < WINDOWS_MAX; i++)
    {
        const struct WindowTemplate *other = &gWindows[i].window;
        u32 otherEnd;
        if (i == id || other->bg != hud->bg)
            continue;
        otherEnd = other->baseBlock + other->width * other->height;
        if (hud->baseBlock < otherEnd && other->baseBlock < end)
            return FALSE;
        if (hud->tilemapLeft < other->tilemapLeft + other->width
            && other->tilemapLeft < hud->tilemapLeft + hud->width
            && hud->tilemapTop < other->tilemapTop + other->height
            && other->tilemapTop < hud->tilemapTop + hud->height)
            return FALSE;
    }
    return TRUE;
}

bool8 PokeDnD_HudOpen(const D20Battle *battle, int human, int pokemon, int enemy, bool8 battleMenu, const u8 *followerName)
{
    u32 id;
    if (sHudOpen || battle == NULL)
        return FALSE;
    sHudWindowId = WINDOW_NONE;
    sBoardStatusId = WINDOW_NONE;
    sBorrowedBoardWindow = battleMenu;
    if (sBorrowedBoardWindow) {
        /* Field admission already excludes active dialog/scripts. Own only the
         * pixels of the verified stock idle dialogue window; don't free it. */
        const struct WindowTemplate *w = &gWindows[0].window;
        if (!gWindows[0].tileData || w->bg != 0 || w->tilemapLeft != 2 ||
            w->tilemapTop != 15 || w->width != 27 || w->height != 4 ||
            w->paletteNum != 15 || w->baseBlock != 0x194)
            return FALSE;
        id = 0;
    } else {
        id = AddWindow(&sHudWindow);
    }
    if (id == WINDOW_NONE)
        return FALSE;
    if (!HudWindowOwnsTiles(id))
    {
        if (!sBorrowedBoardWindow) RemoveWindow(id);
        return FALSE;
    }
    if (sBorrowedBoardWindow) {
        sBoardStatusId = AddWindow(&sBoardStatusWindow);
        if (sBoardStatusId == WINDOW_NONE) return FALSE;
        if (!HudWindowOwnsTiles(sBoardStatusId)) {
            RemoveWindow(sBoardStatusId);
            sBoardStatusId = WINDOW_NONE;
            return FALSE;
        }
        for (u8 i = 0; i < 2; ++i)
            sPreviousMenuColours[i] = gPlttBufferUnfaded[UI_COLOUR_OFFSET + i];
        LoadPalette(sBattleMenuColours, UI_COLOUR_OFFSET, sizeof(sBattleMenuColours));
        FillWindowPixelBuffer(sBoardStatusId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
        PutWindowTilemap(sBoardStatusId);
        CopyWindowToVram(sBoardStatusId, COPYWIN_FULL);
    }
    sHudWindowId = id;
    sHumanId = human;
    sPokemonId = pokemon;
    sEnemyId = enemy;
    sHudOpen = TRUE;
    sRollOpen = FALSE;
    sRollCount = sRollNext = 0;
    if (battleMenu) {
        LogInitiative(battle, human);
        LogInitiative(battle, enemy);
    }
    StringCopy(sFollowerName, followerName ? followerName : COMPOUND_STRING("Follower"));
    StringCopy(sHudMessage, pokemon < 0 ? sTxtFgBegin : sTxtBegin);
    PutWindowTilemap(sHudWindowId);
    if (!battleMenu) PokeDnD_HudRedraw(battle);
    else FillWindowPixelBuffer(sHudWindowId, PIXEL_FILL(TEXT_COLOR_DARK_GRAY));
    CopyWindowToVram(sHudWindowId, COPYWIN_FULL);
    return TRUE;
}

/* First four charmap bytes of the actor name actually printed by the
 * Pokemon-free HUD; native evidence decodes these instead of trusting labels. */
u32 PokeDnD_HudNameTag(bool8 enemy)
{
    const u8 *name = enemy ? sTxtGoblin : sTxtFighter;
    return name[0] | (name[1] << 8) | (name[2] << 16) | ((u32)name[3] << 24);
}

void PokeDnD_HudClose(void)
{
    if (!sHudOpen)
        return;
    ClearWindowTilemap(sHudWindowId);
    CopyWindowToVram(sHudWindowId, COPYWIN_MAP);
    if (!sBorrowedBoardWindow) RemoveWindow(sHudWindowId);
    if (sBoardStatusId != WINDOW_NONE) {
        ClearWindowTilemap(sBoardStatusId);
        CopyWindowToVram(sBoardStatusId, COPYWIN_MAP);
        RemoveWindow(sBoardStatusId);
        /* Restore only if this map still owns our colours; never overwrite a
         * palette that Emerald replaced during a map/fade change. */
        if (gPlttBufferUnfaded[UI_COLOUR_OFFSET] == sBattleMenuColours[0] &&
            gPlttBufferUnfaded[UI_COLOUR_OFFSET + 1] == sBattleMenuColours[1])
            LoadPalette(sPreviousMenuColours, UI_COLOUR_OFFSET, sizeof(sPreviousMenuColours));
    }
    PokeDnD_HudAbandon();
}

/* A map reload can reset the whole BG0/window heap. Never call RemoveWindow
 * on an old index after the engine has replaced that heap. */
void PokeDnD_HudAbandon(void)
{
    sHudWindowId = WINDOW_NONE;
    sBoardStatusId = WINDOW_NONE;
    sHudOpen = FALSE;
}
