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
static const u8 sTxtEnemyTurn[] = _("ENEMY TURN");
static const u8 sTxtFinish[]    = _("A/B: RETURN TO FIELD");
static const u8 sTxtBegin[]     = _("ROCKET ENCOUNTER");
/* Pokemon-free Fighter vs Goblin presentation (no Pokemon actor present). */
static const u8 sTxtFighter[]   = _("FIGHTER");
static const u8 sTxtGoblin[]    = _("GOBLIN");
static const u8 sTxtFgBegin[]   = _("GOBLIN ENCOUNTER");
static const u8 sTxtFgControls[] = _("START:ATTACK PAD:MOVE B:END");
static const u8 sTxtFgExtra[]   = _("L+START:DASH SELECT:EXIT");
static const u8 sTxtRoll[]      = _(" d20:");
static const u8 sTxtHit[]       = _(" HIT ");
static const u8 sTxtCrit[]      = _(" CRIT ");
static const u8 sTxtMiss[]      = _(" MISSED");
static const u8 sTxtIllegal[]   = _(" NOT READY");

static EWRAM_DATA bool8 sHudOpen;
static EWRAM_DATA u8 sHudWindowId;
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

/* Compact field plan: tiles are live collision/occupancy, not decoration.
 * The main overworld camera is never moved just to preview an action. */
static void DrawPlan(const D20Battle *b, const D20Ui *ui)
{
    const D20Unit *actor = &b->units[ui->actor], *target = &b->units[ui->target];
    for (u8 y = 0; y < D20_H; ++y)
        for (u8 x = 0; x < D20_W; ++x) {
            u8 color = b->map[y][x] == '#' ? TEXT_COLOR_LIGHT_GRAY : TEXT_COLOR_DARK_GRAY;
            bool8 cursor = (ui->mode == D20_UI_MOVE_PREVIEW && ui->cursorX == x && ui->cursorY == y)
                        || (ui->mode == D20_UI_ATTACK_PREVIEW && target->x == x && target->y == y);
            u16 px = 151 + 6 * x, py = 3 + 5 * y;
            if (ui->mode == D20_UI_MOVE_PREVIEW && ui->dist[y][x] != D20_UNREACHABLE)
                color = TEXT_COLOR_LIGHT_GREEN;
            if (actor->x == x && actor->y == y)
                color = TEXT_COLOR_BLUE;
            if (target->x == x && target->y == y)
                color = TEXT_COLOR_RED;
            if (cursor)
                FillWindowPixelRect(sHudWindowId, TEXT_COLOR_WHITE, px, py, 6, 5);
            FillWindowPixelRect(sHudWindowId, color, px + 1, py + 1, 4, 3);
        }
}

void PokeDnD_HudTactical(const D20Battle *b, const D20Ui *ui)
{
    static const u8 *const items[] = {
        COMPOUND_STRING("MOVE"), COMPOUND_STRING("STRIKE"),
        COMPOUND_STRING("DASH  1 ACTION"), COMPOUND_STRING("END TURN"),
    };
    u8 line[66];
    if (!sHudOpen || !b || !ui || ui->actor < 0 || ui->target < 0 ||
        ui->actor >= b->count || ui->target >= b->count)
        return;
    const D20Unit *actor = &b->units[ui->actor], *target = &b->units[ui->target];
    FillWindowPixelBuffer(sHudWindowId, PIXEL_FILL(TEXT_COLOR_DARK_GRAY));
    StringCopy(line, COMPOUND_STRING("FIGHTER "));
    AppendHp(line, actor);
    StringAppend(line, COMPOUND_STRING("   GOBLIN "));
    AppendHp(line, target);
    PrintLine(line, 0);
    StringCopy(line, COMPOUND_STRING("MOVE "));
    AppendNumber(line, actor->movement);
    StringAppend(line, COMPOUND_STRING("   ACTION "));
    AppendNumber(line, actor->action);
    PrintLine(line, 11);
    if (ui->mode == D20_UI_MOVE_PREVIEW) {
        u8 cost = ui->dist[ui->cursorY][ui->cursorX];
        PrintLine(COMPOUND_STRING("CHOOSE A GREEN TILE"), 25);
        if (cost == D20_UNREACHABLE)
            StringCopy(line, COMPOUND_STRING("OUT OF REACH"));
        else {
            StringCopy(line, COMPOUND_STRING("COST "));
            AppendNumber(line, cost);
            StringAppend(line, COMPOUND_STRING(" MOVE"));
        }
        PrintLine(line, 37);
        PrintLine(COMPOUND_STRING("A:MOVE   B:CANCEL"), 48);
    } else if (ui->mode == D20_UI_ATTACK_PREVIEW) {
        PrintLine(COMPOUND_STRING("TARGET: GOBLIN"), 25);
        StringCopy(line, COMPOUND_STRING("1 ACTION   AC "));
        AppendNumber(line, target->ac);
        PrintLine(line, 37);
        PrintLine(COMPOUND_STRING("A:STRIKE   B:CANCEL"), 48);
    } else {
        for (u8 i = 0; i < 4; ++i) {
            StringCopy(line, ui->item == i ? COMPOUND_STRING("> ") : COMPOUND_STRING("  "));
            StringAppend(line, items[i]);
            PrintLine(line, 20 + i * 9);
        }
    }
    PrintLine(sHudMessage, 58);
    DrawPlan(b, ui);
    AddTextPrinterParameterized4(sHudWindowId, FONT_SMALL, 150, 56, 0, 0,
                                 sHudColors, TEXT_SKIP_DRAW,
                                 COMPOUND_STRING("FIGHTER TURN"));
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

    FillWindowPixelBuffer(sHudWindowId, PIXEL_FILL(TEXT_COLOR_DARK_GRAY));
    if (pokemon == NULL)
    {
        StringCopy(line, sTxtRound);
        AppendNumber(line, battle->round);
        StringAppend(line, sTxtTurn);
        StringAppend(line, d20_current(battle) == sEnemyId ? sTxtGoblin : sTxtFighter);
        if (actor >= 0 && actor < battle->count)
        {
            StringAppend(line, sTxtMove);
            AppendNumber(line, battle->units[actor].movement);
        }
        PrintLine(line, 0);
        StringCopy(line, sTxtFighter);
        StringAppend(line, sTxtSpace);
        AppendHp(line, human);
        StringAppend(line, sTxtSpace);
        StringAppend(line, sTxtGoblin);
        StringAppend(line, sTxtSpace);
        AppendHp(line, rocket);
        PrintLine(line, 12);
        StringCopy(line, sTxtAction);
        AppendNumber(line, human->action);
        PrintLine(line, 24);
        if (battle->outcome != FIGHTING)
            PrintLine(sTxtFinish, 36);
        else if (d20_current(battle) == sEnemyId)
            PrintLine(sTxtEnemyTurn, 36);
        else
            PrintLine(sTxtFgControls, 36);
        PrintLine(battle->outcome == FIGHTING && d20_current(battle) != sEnemyId
                      ? sTxtFgExtra : sTxtEnemyExtra, 48);
        PrintLine(sHudMessage, 60);
        CopyWindowToVram(sHudWindowId, COPYWIN_GFX);
        return;
    }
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
    id = AddWindow(&sHudWindow);
    if (id == WINDOW_NONE)
        return FALSE;
    if (!HudWindowOwnsTiles(id))
    {
        RemoveWindow(id);
        return FALSE;
    }
    sHudWindowId = id;
    sHumanId = human;
    sPokemonId = pokemon;
    sEnemyId = enemy;
    sHudOpen = TRUE;
    StringCopy(sHudMessage, pokemon < 0 ? sTxtFgBegin : sTxtBegin);
    PutWindowTilemap(sHudWindowId);
    PokeDnD_HudRedraw(battle);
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
    RemoveWindow(sHudWindowId);
    PokeDnD_HudAbandon();
}

/* A map reload can reset the whole BG0/window heap. Never call RemoveWindow
 * on an old index after the engine has replaced that heap. */
void PokeDnD_HudAbandon(void)
{
    sHudWindowId = WINDOW_NONE;
    sHudOpen = FALSE;
}
