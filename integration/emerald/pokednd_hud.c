/*
 * Small GBA-native combat HUD for the prototype's live Emerald overworld.
 * Uses existing Emerald font/window tiles. No ROM art or external assets.
 */
#include "global.h"
#include "d20.h"
#include "menu.h"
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
    .height = 9,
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
    .width = 27, .height = 2, .paletteNum = 15, .baseBlock = 0x40
};
static EWRAM_DATA u8 sBoardStatusId;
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

static void Card(u8 x, u8 width, const u8 *label, bool8 selected)
{
    const u8 color = selected ? TEXT_COLOR_BLUE : TEXT_COLOR_WHITE;
    FillWindowPixelRect(sHudWindowId, TEXT_COLOR_DARK_GRAY, x, 1, width, 14);
    FillWindowPixelRect(sHudWindowId, color, x + 1, 2, width - 2, 12);
    BoardText(sHudWindowId, label, x + 4, 4, selected);
}

void PokeDnD_HudTactical(const D20Battle *b, const D20Ui *ui)
{
    static const u8 *const focus[] = {
        COMPOUND_STRING("> MOVE"), COMPOUND_STRING("> ATTACK"),
        COMPOUND_STRING("> DASH"), COMPOUND_STRING("> END TURN"),
    };
    static const u8 *const idle[] = {
        COMPOUND_STRING("MOVE"), COMPOUND_STRING("ATTACK"),
        COMPOUND_STRING("DASH"), COMPOUND_STRING("END TURN"),
    };
    u8 line[72], right[20];
    if (!sHudOpen || sBoardStatusId == WINDOW_NONE || !b || !ui ||
        ui->actor < 0 || ui->target < 0 || ui->actor >= b->count || ui->target >= b->count)
        return;
    const D20Unit *actor = &b->units[ui->actor], *target = &b->units[ui->target];
    FillWindowPixelBuffer(sBoardStatusId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    FillWindowPixelRect(sBoardStatusId, TEXT_COLOR_WHITE, 0, 0, 216, 15);
    FillWindowPixelRect(sBoardStatusId, TEXT_COLOR_DARK_GRAY, 69, 1, 77, 13);
    BoardHealth(sBoardStatusId, 3, COMPOUND_STRING("FIGHTER"), actor, TEXT_COLOR_BLUE);
    BoardHealth(sBoardStatusId, 151, COMPOUND_STRING("GOBLIN"), target, TEXT_COLOR_RED);
    StringCopy(line, COMPOUND_STRING("MOVE "));
    AppendNumber(line, actor->movement);
    StringCopy(right, COMPOUND_STRING("ACT "));
    AppendNumber(right, actor->action);
    BoardText(sBoardStatusId, line, 73, 3, TRUE);
    BoardText(sBoardStatusId, right, 115, 3, TRUE);
    CopyWindowToVram(sBoardStatusId, COPYWIN_GFX);

    FillWindowPixelBuffer(sHudWindowId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
    FillWindowPixelRect(sHudWindowId, TEXT_COLOR_LIGHT_GRAY, 0, 0, 216, 16);
    FillWindowPixelRect(sHudWindowId, TEXT_COLOR_DARK_GRAY, 0, 17, 216, 13);
    if (b->outcome != FIGHTING) {
        Card(2, 83, b->outcome == ALLIES_WIN ? COMPOUND_STRING("VICTORY") : COMPOUND_STRING("DEFEAT"), TRUE);
        Card(89, 125, COMPOUND_STRING("A/B: RETURN TO FIELD"), FALSE);
    } else if (ui->mode == D20_UI_MOVE_PREVIEW) {
        u8 cost = ui->dist[ui->cursorY][ui->cursorX];
        if (cost == D20_UNREACHABLE)
            StringCopy(line, COMPOUND_STRING("TILE BLOCKED"));
        else {
            StringCopy(line, COMPOUND_STRING("MOVE COST "));
            AppendNumber(line, cost);
        }
        Card(2, 83, line, TRUE);
        Card(89, 125, COMPOUND_STRING("A: MOVE    B: CANCEL"), FALSE);
    } else if (ui->mode == D20_UI_ATTACK_PREVIEW) {
        StringCopy(line, COMPOUND_STRING("GOBLIN   AC "));
        AppendNumber(line, target->ac);
        Card(2, 83, line, TRUE);
        Card(89, 125, COMPOUND_STRING("A: ATTACK 1  B: CANCEL"), FALSE);
    } else {
        for (u8 i = 0; i < 4; ++i)
            Card(2 + i * 54, 51, ui->item == i ? focus[i] : idle[i], ui->item == i);
    }
    BoardText(sHudWindowId, sHudMessage, 4, 20, TRUE);
    if (b->outcome == FIGHTING && ui->mode == D20_UI_MENU)
        BoardText(sHudWindowId, COMPOUND_STRING("PAD: SELECT  A: OK"), 131, 20, TRUE);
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

    if (pokemon == NULL) return;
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

bool8 PokeDnD_HudOpen(const D20Battle *battle, int human, int pokemon, int enemy)
{
    u32 id;
    if (sHudOpen || battle == NULL)
        return FALSE;
    sHudWindowId = WINDOW_NONE;
    sBoardStatusId = WINDOW_NONE;
    sBorrowedBoardWindow = pokemon < 0;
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
        FillWindowPixelBuffer(sBoardStatusId, PIXEL_FILL(TEXT_COLOR_TRANSPARENT));
        PutWindowTilemap(sBoardStatusId);
        CopyWindowToVram(sBoardStatusId, COPYWIN_FULL);
    }
    sHudWindowId = id;
    sHumanId = human;
    sPokemonId = pokemon;
    sEnemyId = enemy;
    sHudOpen = TRUE;
    StringCopy(sHudMessage, pokemon < 0 ? sTxtFgBegin : sTxtBegin);
    PutWindowTilemap(sHudWindowId);
    if (pokemon >= 0) PokeDnD_HudRedraw(battle);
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
