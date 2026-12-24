#include "d20_field.h"
#include <string.h>

#define FIGHTER_TEMPLATE {{16, 12, 14, 10, 10, 10}, 30, 2, 26, 16}
#define GOBLIN_TEMPLATE {{8, 14, 10, 8, 8, 8}, 5, 2, 7, 10}

static int abs_int(int n) { return n < 0 ? -n : n; }
bool d20_field_to_world(const D20FieldProjection *p, int x, int y, int *wx, int *wy)
{
    if (!p || !wx || !wy || x < 0 || x >= D20_W || y < 0 || y >= D20_H) return false;
    *wx = p->originX + x; *wy = p->originY + y;
    return true;
}
bool d20_field_to_local(const D20FieldProjection *p, int wx, int wy, int *x, int *y)
{
    int lx, ly;
    if (!p || !x || !y) return false;
    lx = wx - p->originX; ly = wy - p->originY;
    if (lx < 0 || ly < 0 || lx >= D20_W || ly >= D20_H) return false;
    *x = lx; *y = ly;
    return true;
}
bool d20_field_project(D20Battle *b, D20FieldProjection *p,
                       int worldX, int worldY, D20Blocked blocked, void *ctx)
{
    if (!b || !p || !blocked || b->started || b->count) return false;
    p->centerX = 5; p->centerY = 4;
    p->originX = worldX - p->centerX;
    p->originY = worldY - p->centerY;
    for (int y = 0; y < D20_H; y++)
        for (int x = 0; x < D20_W; x++)
            b->map[y][x] = blocked(p->originX + x, p->originY + y, ctx) ? '#' : '.';
    return b->map[p->centerY][p->centerX] == '.';
}
bool d20_field_spawn_demo(D20Battle *b, const D20FieldProjection *p,
                          D20FieldEncounter *ids)
{
    int ex = -1, ey = -1;
    if (!b || !p || !ids || b->started || b->count ||
        p->centerX < 0 || p->centerX >= D20_W ||
        p->centerY < 0 || p->centerY >= D20_H ||
        b->map[p->centerY][p->centerX] != '.') return false;
    for (int distance = 3; distance <= 5 && ex < 0; distance++) {
        for (int y = 0; y < D20_H && ex < 0; y++)
            for (int x = D20_W - 1; x >= 0; x--) {
                if (abs_int(x-p->centerX) + abs_int(y-p->centerY) != distance ||
                    b->map[y][x] == '#' ||
                    !d20_los(b,p->centerX,p->centerY,x,y)) continue;
                ex = x; ey = y; break;
            }
    }
    if (ex < 0) return false;
    ids->human = d20_add(b, HUMAN, -1, p->centerX, p->centerY, true);
    if (ids->human < 0) return false;
    ids->pokemon = d20_add(b, POKEMON, ids->human,p->centerX,p->centerY,false);
    ids->enemy = d20_add(b, ENEMY, -1, ex,ey,true);
    return ids->pokemon >= 0 && ids->enemy >= 0;
}

/* Natural encounter: the world actor already occupies this blocked tile.
 * Permit only that explicit tile; do not erase walls or other collisions. */
bool d20_field_spawn_existing(D20Battle *b, const D20FieldProjection *p,
                              D20FieldEncounter *ids, int enemyWorldX,
                              int enemyWorldY)
{
    int ex, ey;
    if (!b || !p || !ids || b->started || b->count ||
        !d20_field_to_local(p, enemyWorldX, enemyWorldY, &ex, &ey) ||
        b->map[p->centerY][p->centerX] != '.' ||
        abs_int(ex - p->centerX) + abs_int(ey - p->centerY) != 1 ||
        b->map[ey][ex] != '#')
        return false;
    /* Projection marks existing actors as blocked. Only the selected NPC
     * is converted to an occupied combat tile, not a walkable empty tile. */
    b->map[ey][ex] = '.';
    ids->human = d20_add(b, HUMAN, -1, p->centerX, p->centerY, true);
    ids->pokemon = d20_add(b, POKEMON, ids->human,
                           p->centerX, p->centerY, false);
    ids->enemy = d20_add(b, ENEMY, -1, ex, ey, true);
    return ids->human >= 0 && ids->pokemon >= 0 && ids->enemy >= 0;
}

/* Pokemon-free encounter against a Goblin NPC that already stands on a
 * blocked tile of the projection; no Pokemon actor is ever added. */
bool d20_field_spawn_existing_human(D20Battle *b, const D20FieldProjection *p,
                                    D20FieldEncounter *ids, int enemyWorldX,
                                    int enemyWorldY)
{
    D20ActorTemplate fighter = FIGHTER_TEMPLATE;
    D20ActorTemplate goblin = GOBLIN_TEMPLATE;
    int ex, ey;
    if (!b || !p || !ids || b->started || b->count ||
        !d20_field_to_local(p, enemyWorldX, enemyWorldY, &ex, &ey) ||
        b->map[p->centerY][p->centerX] != '.' ||
        abs_int(ex - p->centerX) + abs_int(ey - p->centerY) != 1 ||
        b->map[ey][ex] != '#')
        return false;
    b->map[ey][ex] = '.';
    ids->pokemon = -1;
    ids->human = d20_add(b, HUMAN, -1, p->centerX, p->centerY, true);
    ids->enemy = d20_add(b, ENEMY, -1, ex, ey, true);
    if (ids->human < 0 || ids->enemy < 0 ||
        !d20_apply_template(b, ids->human, &fighter) ||
        !d20_apply_template(b, ids->enemy, &goblin))
        return false;
    b->units[ids->human].healing_potions = 1; /* Fighter encounter loadout. */
    return true;
}

static bool area_clear(const D20Battle *b, const D20FieldProjection *p)
{
    for (int y = p->centerY - 2; y <= p->centerY + 2; y++)
        for (int x = p->centerX - 2; x <= p->centerX + 4; x++)
            if (x < 0 || y < 0 || x >= D20_W || y >= D20_H || b->map[y][x] != '.')
                return false;
    return true;
}
bool d20_field_spawn_human_fixture(D20Battle *b, const D20FieldProjection *p,
                                   D20FieldEncounter *ids, D20FieldFixture fixture)
{
    D20ActorTemplate fighter = FIGHTER_TEMPLATE;
    D20ActorTemplate goblin = GOBLIN_TEMPLATE;
    int cx, cy;
    if (!b || !p || !ids || b->started || b->count ||
        (unsigned int)fixture > (unsigned int)D20_FIELD_FIXTURE_LOSE ||
        !area_clear(b, p)) return false;
    cx = p->centerX; cy = p->centerY;
    if (fixture == D20_FIELD_FIXTURE_WIN) {
        /* Wall forces a six-tile detour; the Goblin is slow (one tile/turn). */
        for (int dy = -1; dy <= 1; dy++)
            if (!d20_wall(b, cx + 2, cy + dy, true)) return false;
    } else {
        /* Deliberately weak Fighter against a tough, mobile Goblin. */
        D20ActorTemplate weakFighter = {{1, 1, 1, 10, 10, 10}, 5, 1, 1, 1};
        D20ActorTemplate toughGoblin = {{12, 14, 12, 8, 8, 8}, 30, 2, 100, 20};
        fighter = weakFighter; goblin = toughGoblin;
    }
    ids->pokemon = -1;
    ids->human = d20_add(b, HUMAN, -1, cx, cy, true);
    ids->enemy = d20_add(b, ENEMY, -1, cx + 3, cy, true);
    return ids->human >= 0 && ids->enemy >= 0 &&
           d20_apply_template(b, ids->human, &fighter) &&
           d20_apply_template(b, ids->enemy, &goblin);
}
bool d20_field_auto_turn(D20Battle *b, D20FieldReport *r)
{
    int actor, target = -1, best = 1 << 20, before;
    if (!b) return false;
    actor = d20_current(b);
    if (actor < 0 || d20_actor(b) != actor) return false;
    for (int i = 0; i < b->count; i++) {
        int d = d20_engagement_distance(b, actor, i);
        if (d >= 0 && d < best) { best = d; target = i; }
    }
    before = b->units[actor].movement;
    if (target >= 0) {
        while (d20_engagement_distance(b, actor, target) > 0 &&
               d20_approach(b, actor, target)) { }
        if (d20_attack_status(b, actor, target, TACKLE) == D20_ATTACK_OK) {
            (void)d20_attack(b, actor, target, TACKLE);
            if (r) r->attacks++;
        }
    }
    if (r) {
        unsigned int spent = (unsigned int)(before - b->units[actor].movement);
        r->turns++;
        if (b->units[actor].team) { r->enemy_turns++; r->enemy_moved += spent; }
        else { r->ally_turns++; r->ally_moved += spent; }
    }
    return b->outcome != FIGHTING || d20_next(b);
}
bool d20_field_run(D20Battle *b, unsigned int maxTurns, D20FieldReport *r)
{
    if (!b || !r || !b->started) return false;
    for (unsigned int i = 0; i < maxTurns && b->outcome == FIGHTING; i++)
        if (!d20_field_auto_turn(b, r)) return false;
    return b->outcome != FIGHTING;
}
bool d20_field_finish(const D20Battle *b, const D20FieldProjection *p,
                      const D20FieldEncounter *ids, D20FieldReturn *out)
{
    const D20Unit *h, *e;
    if (!b || !p || !ids || !out || b->outcome == FIGHTING ||
        ids->human < 0 || ids->human >= b->count ||
        ids->enemy < 0 || ids->enemy >= b->count) return false;
    h = &b->units[ids->human]; e = &b->units[ids->enemy];
    out->outcome = b->outcome; out->hero_hp = h->hp;
    out->hero_alive = h->hp > 0; out->foe_alive = e->hp > 0;
    /* The player returns to the tile that started the encounter. */
    return d20_field_to_world(p, p->centerX, p->centerY,
                              &out->hero_world_x, &out->hero_world_y) &&
           d20_field_to_world(p, e->x, e->y, &out->foe_world_x, &out->foe_world_y);
}

void d20_ui_new_turn(D20Ui *ui)
{
    if (!ui) return;
    ui->mode = D20_UI_MENU; ui->item = D20_UI_ITEM_MOVE;
    ui->reachCount = 0; ui->reason = D20_UI_WHY_NONE;
    ui->page = D20_PAGE_COMMANDS; ui->command = D20_CMD_MOVE; ui->row = 0;
}
void d20_ui_init(D20Ui *ui, int actor, int target)
{
    if (!ui) return;
    memset(ui, 0, sizeof(*ui));
    ui->owner = ui->actor = (int8_t)actor; ui->target = (int8_t)target;
    ui->follower = -1;
    d20_ui_new_turn(ui);
}
void d20_ui_set_follower(D20Ui *ui, int follower, const D20Move *moves, unsigned count)
{
    if (!ui || follower < 0 || follower >= D20_MAX || follower == ui->owner || follower == ui->target)
        return;
    ui->follower = (int8_t)follower;
    ui->followerMoveCount = 0;
    for (unsigned i = 0; moves && i < count && i < D20_FOLLOWER_MOVE_LIMIT; ++i) {
        if ((unsigned)moves[i] >= D20_MOVE_COUNT) continue;
        bool duplicate = false;
        for (unsigned j = 0; j < ui->followerMoveCount; ++j)
            if (ui->followerMoves[j] == (uint8_t)moves[i]) duplicate = true;
        if (!duplicate)
            ui->followerMoves[ui->followerMoveCount++] = (uint8_t)moves[i];
    }
}
static D20UiEvent reject(D20Ui *ui, D20UiReason why)
{
    ui->reason = (uint8_t)why;
    return D20_UI_EVENT_REJECTED;
}
static D20UiReason attack_reason(D20AttackStatus s)
{
    return s == D20_ATTACK_NO_ACTION ? D20_UI_WHY_NO_ACTION :
           s == D20_ATTACK_OUT_OF_RANGE ? D20_UI_WHY_OUT_OF_RANGE :
           s == D20_ATTACK_BLOCKED ? D20_UI_WHY_BLOCKED : D20_UI_WHY_NOT_TURN;
}
static D20UiEvent ui_menu(D20Ui *ui, D20Battle *b, D20UiKey key)
{
    D20Unit *u = &b->units[ui->actor];
    if (key == D20_UI_KEY_UP || key == D20_UI_KEY_LEFT) {
        ui->item = (uint8_t)((ui->item + D20_UI_ITEM_COUNT - 1) % D20_UI_ITEM_COUNT);
        return D20_UI_EVENT_CURSOR;
    }
    if (key == D20_UI_KEY_DOWN || key == D20_UI_KEY_RIGHT) {
        ui->item = (uint8_t)((ui->item + 1) % D20_UI_ITEM_COUNT);
        return D20_UI_EVENT_CURSOR;
    }
    if (key != D20_UI_KEY_A) return D20_UI_EVENT_NONE;
    switch (ui->item) {
    case D20_UI_ITEM_MOVE:
        if (!u->movement) return reject(ui, D20_UI_WHY_NO_MOVEMENT);
        ui->reachCount = (uint8_t)d20_reach(b, ui->actor, ui->dist);
        if (!ui->reachCount) return reject(ui, D20_UI_WHY_UNREACHABLE);
        ui->cursorX = (uint8_t)u->x; ui->cursorY = (uint8_t)u->y;
        ui->mode = D20_UI_MOVE_PREVIEW;
        return D20_UI_EVENT_PREVIEW_MOVE;
    case D20_UI_ITEM_ATTACK: {
        D20AttackStatus s = d20_attack_status(b, ui->actor, ui->target, TACKLE);
        if (s != D20_ATTACK_OK) return reject(ui, attack_reason(s));
        ui->mode = D20_UI_ATTACK_PREVIEW;
        return D20_UI_EVENT_PREVIEW_ATTACK;
    }
    case D20_UI_ITEM_DASH:
        if (!d20_dash(b, ui->actor)) return reject(ui, D20_UI_WHY_NO_ACTION);
        ui->spentMovement = 0; ui->spentAction = 1;
        ui->item = D20_UI_ITEM_MOVE;
        return D20_UI_EVENT_DASHED;
    default:
        if (!d20_next(b)) return reject(ui, D20_UI_WHY_NOT_TURN);
        d20_ui_new_turn(ui);
        return D20_UI_EVENT_ENDED_TURN;
    }
}
static D20UiEvent ui_move(D20Ui *ui, D20Battle *b, D20UiKey key)
{
    int x = ui->cursorX, y = ui->cursorY, cost;
    if (key == D20_UI_KEY_B) {
        ui->mode = D20_UI_MENU; ui->reachCount = 0;
        return D20_UI_EVENT_CANCELLED;
    }
    if (key == D20_UI_KEY_UP) y--;
    else if (key == D20_UI_KEY_DOWN) y++;
    else if (key == D20_UI_KEY_LEFT) x--;
    else if (key == D20_UI_KEY_RIGHT) x++;
    else if (key != D20_UI_KEY_A) return D20_UI_EVENT_NONE;
    if (key != D20_UI_KEY_A) {
        if (x < 0 || y < 0 || x >= D20_W || y >= D20_H) return D20_UI_EVENT_NONE;
        ui->cursorX = (uint8_t)x; ui->cursorY = (uint8_t)y;
        return D20_UI_EVENT_CURSOR;
    }
    cost = ui->dist[y][x];
    if (cost == D20_UNREACHABLE || !d20_walk(b, ui->actor, x, y))
        return reject(ui, D20_UI_WHY_UNREACHABLE);
    ui->spentMovement = (uint8_t)cost; ui->spentAction = 0;
    ui->mode = D20_UI_MENU; ui->reachCount = 0;
    ui->item = D20_UI_ITEM_ATTACK;
    return D20_UI_EVENT_MOVED;
}
D20UiEvent d20_ui_press(D20Ui *ui, D20Battle *b, D20UiKey key)
{
    if (!ui || !b || key == D20_UI_KEY_NONE) return D20_UI_EVENT_NONE;
    ui->reason = D20_UI_WHY_NONE;
    if (ui->actor < 0 || ui->actor >= b->count || ui->target < 0 ||
        ui->target >= b->count || b->outcome != FIGHTING ||
        d20_current(b) != ui->actor || d20_actor(b) != ui->actor) {
        ui->mode = D20_UI_MENU; ui->reachCount = 0;
        return reject(ui, D20_UI_WHY_NOT_TURN);
    }
    if (ui->mode == D20_UI_MENU) return ui_menu(ui, b, key);
    if (ui->mode == D20_UI_MOVE_PREVIEW) return ui_move(ui, b, key);
    if (key == D20_UI_KEY_B) {
        ui->mode = D20_UI_MENU;
        return D20_UI_EVENT_CANCELLED;
    }
    if (key != D20_UI_KEY_A) return D20_UI_EVENT_NONE;
    ui->attack = d20_attack(b, ui->actor, ui->target, TACKLE);
    if (!ui->attack.legal)
        return reject(ui, attack_reason(d20_attack_status(b, ui->actor, ui->target, TACKLE)));
    ui->spentMovement = 0; ui->spentAction = 1;
    ui->mode = D20_UI_MENU; ui->item = D20_UI_ITEM_END;
    return D20_UI_EVENT_ATTACKED;
}

/* One use per encounter for this fixture; rest/long-rest not modeled. */
D20UiReason d20_ui_wind_status(const D20Ui *ui, const D20Battle *b)
{
    if (!ui || !b || ui->actor < 0 || ui->actor >= b->count ||
        b->outcome != FIGHTING || d20_current(b) != ui->actor ||
        d20_actor(b) != ui->actor || b->units[ui->actor].role != HUMAN)
        return D20_UI_WHY_NOT_TURN;
    const D20Unit *u = &b->units[ui->actor];
    if (ui->windUsed) return D20_UI_WHY_USED;
    if (!u->bonus) return D20_UI_WHY_NO_BONUS;
    return u->hp >= u->max_hp ? D20_UI_WHY_FULL_HP : D20_UI_WHY_NONE;
}

/* 2024 Basic Rules: drinking a basic Potion of Healing costs one Bonus
 * Action and heals 2d4 + 2 HP. This slice only has a self recipient. */
D20UiReason d20_ui_potion_status(const D20Ui *ui, const D20Battle *b)
{
    if (!ui || !b || ui->actor < 0 || ui->actor >= b->count ||
        b->outcome != FIGHTING || d20_current(b) != ui->actor ||
        d20_actor(b) != ui->actor || b->units[ui->actor].role != HUMAN)
        return D20_UI_WHY_NOT_TURN;
    const D20Unit *u = &b->units[ui->actor];
    if (!u->healing_potions) return D20_UI_WHY_NO_STOCK;
    if (!u->bonus) return D20_UI_WHY_NO_BONUS;
    return u->hp >= u->max_hp ? D20_UI_WHY_FULL_HP : D20_UI_WHY_NONE;
}

D20UiReason d20_ui_command_status(const D20Ui *ui, const D20Battle *b, bool bonus)
{
    if (!ui || !b || ui->owner < 0 || ui->owner >= b->count ||
        ui->owner != d20_current(b) || ui->owner != d20_actor(b) ||
        b->units[ui->owner].role != HUMAN || b->units[ui->owner].hp <= 0)
        return D20_UI_WHY_NOT_TURN;
    if (ui->follower < 0 || ui->follower >= b->count)
        return D20_UI_WHY_UNAVAILABLE;
    const D20Unit *owner = &b->units[ui->owner], *p = &b->units[ui->follower];
    if (!p->deployed || p->hp <= 0 || p->ready_round > b->round ||
        p->owner != ui->owner || p->role != POKEMON)
        return D20_UI_WHY_UNAVAILABLE;
    if (p->commanded) return D20_UI_WHY_USED;
    if (bonus && !owner->bonus) return D20_UI_WHY_NO_BONUS;
    if (!bonus && !owner->action) return D20_UI_WHY_NO_ACTION;
    return D20_UI_WHY_NONE;
}

static D20UiEvent follower_press(D20Ui *ui, D20Battle *b, D20UiKey key)
{
    if (ui->mode == D20_UI_MOVE_PREVIEW) return ui_move(ui, b, key);
    if (ui->mode == D20_UI_ATTACK_PREVIEW) {
        if (key == D20_UI_KEY_B) {
            ui->mode = D20_UI_MENU;
            return D20_UI_EVENT_CANCELLED;
        }
        if (key != D20_UI_KEY_A) return D20_UI_EVENT_NONE;
        D20Move move = (D20Move)ui->selectedMove;
        D20AttackStatus status = d20_attack_status(b, ui->actor, ui->target, move);
        if (status != D20_ATTACK_OK) return reject(ui, attack_reason(status));
        if (ui->deferMoveEffects &&
            (move == VINE_WHIP || move == THUNDERBOLT || move == TACKLE || move == QUICK_ATTACK)) {
            if (!d20_attack_begin(b, ui->actor, ui->target, move, &ui->pending))
                return reject(ui, D20_UI_WHY_NOT_TURN);
            ui->attack = (D20Attack){0};
        } else {
            ui->attack = d20_attack(b, ui->actor, ui->target, move);
            if (!ui->attack.legal) return reject(ui, D20_UI_WHY_NOT_TURN);
        }
        ui->spentAction = 1;
        ui->mode = D20_UI_MENU;
        ui->row = ui->followerMoveCount + 1; /* Back to Trainer after a confirmed attack. */
        ui->item = D20_UI_ITEM_END;
        return D20_UI_EVENT_ATTACKED;
    }
    const unsigned rows = ui->followerMoveCount + 2; /* Move, supported attacks, Back. */
    if (key == D20_UI_KEY_UP || key == D20_UI_KEY_DOWN) {
        ui->row = (ui->row + (key == D20_UI_KEY_UP ? rows - 1 : 1)) % rows;
        return D20_UI_EVENT_CURSOR;
    }
    if (key == D20_UI_KEY_B || (key == D20_UI_KEY_A && ui->row == rows - 1)) {
        if (!d20_select(b, ui->owner)) return reject(ui, D20_UI_WHY_NOT_TURN);
        ui->actor = ui->owner;
        ui->page = D20_PAGE_COMMANDS;
        return D20_UI_EVENT_TRAINER_SELECTED;
    }
    if (key != D20_UI_KEY_A) return D20_UI_EVENT_NONE;
    if (ui->row == 0) {
        ui->item = D20_UI_ITEM_MOVE;
        return ui_menu(ui, b, key);
    }
    if (ui->row >= rows - 1) return reject(ui, D20_UI_WHY_UNAVAILABLE);
    D20Move move = (D20Move)ui->followerMoves[ui->row - 1];
    D20AttackStatus status = d20_attack_status(b, ui->actor, ui->target, move);
    if (status != D20_ATTACK_OK) return reject(ui, attack_reason(status));
    ui->selectedMove = move;
    ui->mode = D20_UI_ATTACK_PREVIEW;
    return D20_UI_EVENT_PREVIEW_ATTACK;
}

D20UiEvent d20_ui_battle_menu_press(D20Ui *ui, D20Battle *b, D20UiKey key)
{
    if (!ui || !b || key == D20_UI_KEY_NONE) return D20_UI_EVENT_NONE;
    if (ui->actor < 0 || ui->actor >= b->count || ui->target < 0 ||
        ui->target >= b->count || b->outcome != FIGHTING ||
        d20_current(b) != ui->owner || d20_actor(b) != ui->actor)
        return reject(ui, D20_UI_WHY_NOT_TURN);
    if (ui->pending.active) return D20_UI_EVENT_NONE;
    ui->reason = D20_UI_WHY_NONE;
    ui->spentAction = ui->spentMovement = ui->healed = 0;
    if (ui->page == D20_PAGE_FOLLOWER && ui->actor == ui->follower)
        return follower_press(ui, b, key);
    if (ui->actor != ui->owner) return reject(ui, D20_UI_WHY_NOT_TURN);
    if (ui->page == D20_PAGE_COMMAND_CONFIRM) {
        const bool bonus = ui->commandUsesBonus;
        if (key == D20_UI_KEY_B) {
            ui->page = bonus ? D20_PAGE_BONUS : D20_PAGE_ACTION;
            return D20_UI_EVENT_CANCELLED;
        }
        if (key != D20_UI_KEY_A) return D20_UI_EVENT_NONE;
        D20UiReason why = d20_ui_command_status(ui, b, bonus);
        if (why != D20_UI_WHY_NONE) return reject(ui, why);
        if (!d20_command(b, ui->owner, ui->follower, bonus))
            return reject(ui, D20_UI_WHY_UNAVAILABLE);
        ui->spentAction = !bonus;
        ui->actor = ui->follower;
        ui->page = D20_PAGE_FOLLOWER;
        ui->row = 0;
        return D20_UI_EVENT_COMMAND;
    }
    if (ui->mode != D20_UI_MENU) {
        D20UiEvent e = d20_ui_press(ui, b, key);
        if (e == D20_UI_EVENT_MOVED) ui->command = D20_CMD_ACTION;
        if (e == D20_UI_EVENT_ATTACKED) {
            ui->page = D20_PAGE_COMMANDS;
            ui->command = D20_CMD_END;
        }
        return e;
    }
    if (ui->page != D20_PAGE_COMMANDS) {
        if (key == D20_UI_KEY_B) {
            ui->page = ui->page == D20_PAGE_WIND_CONFIRM ? D20_PAGE_BONUS :
                       ui->page == D20_PAGE_POTION_CONFIRM ? D20_PAGE_ITEMS : D20_PAGE_COMMANDS;
            return D20_UI_EVENT_CANCELLED;
        }
        if (ui->page == D20_PAGE_WIND_CONFIRM && key == D20_UI_KEY_A) {
            D20UiReason why = d20_ui_wind_status(ui, b);
            if (why != D20_UI_WHY_NONE) return reject(ui, why);
            D20Unit *u = &b->units[ui->actor];
            ui->healFaces[0] = d20_roll(b, 10);
            ui->healFaces[1] = 0;
            int amount = ui->healFaces[0] + 1, missing = u->max_hp - u->hp;
            ui->healed = amount < missing ? amount : missing;
            u->hp += ui->healed;
            u->bonus = 0;
            ui->windUsed = 1;
            ui->page = D20_PAGE_COMMANDS;
            return D20_UI_EVENT_BONUS;
        }
        if (ui->page == D20_PAGE_POTION_CONFIRM && key == D20_UI_KEY_A) {
            D20UiReason why = d20_ui_potion_status(ui, b);
            if (why != D20_UI_WHY_NONE) return reject(ui, why);
            D20Unit *u = &b->units[ui->actor];
            ui->healFaces[0] = d20_roll(b, 4);
            ui->healFaces[1] = d20_roll(b, 4);
            int amount = ui->healFaces[0] + 2;
            amount += ui->healFaces[1]; /* Advance RNG in an explicit, defined sequence. */
            int missing = u->max_hp - u->hp;
            ui->healed = amount < missing ? amount : missing;
            u->hp += ui->healed;
            u->healing_potions--;
            u->bonus = 0;
            ui->page = D20_PAGE_COMMANDS;
            return D20_UI_EVENT_POTION;
        }
        if (ui->page == D20_PAGE_WIND_CONFIRM || ui->page == D20_PAGE_POTION_CONFIRM)
            return D20_UI_EVENT_NONE;
        const bool follower = ui->follower >= 0 && ui->follower < b->count;
        const unsigned count = ui->page == D20_PAGE_ACTION ? (follower ? 5 : 4) :
                               ui->page == D20_PAGE_BONUS ? 4 : 2;
        if (key == D20_UI_KEY_UP || key == D20_UI_KEY_DOWN) {
            ui->row = (ui->row + count + (key == D20_UI_KEY_UP ? -1 : 1)) % count;
            return D20_UI_EVENT_CURSOR;
        }
        if (key != D20_UI_KEY_A) return D20_UI_EVENT_NONE;
        if (ui->row == count - 1) {
            ui->page = D20_PAGE_COMMANDS;
            return D20_UI_EVENT_CANCELLED;
        }
        if (ui->page == D20_PAGE_ACTION && ui->row == count - 2) {
            if (!b->units[ui->actor].action) return reject(ui, D20_UI_WHY_NO_ACTION);
            if (!d20_dodge(b, ui->actor)) return reject(ui, D20_UI_WHY_UNAVAILABLE);
            ui->spentAction = 1;
            ui->page = D20_PAGE_COMMANDS;
            ui->command = D20_CMD_END;
            return D20_UI_EVENT_DODGED;
        }
        if (follower && ui->row == 2 &&
            (ui->page == D20_PAGE_ACTION || ui->page == D20_PAGE_BONUS)) {
            const bool bonus = ui->page == D20_PAGE_BONUS;
            D20UiReason why = d20_ui_command_status(ui, b, bonus);
            if (why == D20_UI_WHY_USED && d20_select(b, ui->follower)) {
                ui->actor = ui->follower;
                ui->page = D20_PAGE_FOLLOWER;
                ui->row = 0;
                return D20_UI_EVENT_FOLLOWER_SELECTED;
            }
            if (why != D20_UI_WHY_NONE) return reject(ui, why);
            ui->commandUsesBonus = bonus;
            ui->page = D20_PAGE_COMMAND_CONFIRM;
            return D20_UI_EVENT_CURSOR;
        }
        if (ui->page == D20_PAGE_ACTION && ui->row < 2) {
            ui->item = ui->row == 0 ? D20_UI_ITEM_ATTACK : D20_UI_ITEM_DASH;
            D20UiEvent e = d20_ui_press(ui, b, key);
            if (e == D20_UI_EVENT_DASHED) ui->page = D20_PAGE_COMMANDS;
            return e;
        }
        if (ui->page == D20_PAGE_BONUS && ui->row == 0) {
            D20UiReason why = d20_ui_wind_status(ui, b);
            if (why != D20_UI_WHY_NONE) return reject(ui, why);
            ui->page = D20_PAGE_WIND_CONFIRM;
            return D20_UI_EVENT_CURSOR;
        }
        if (ui->page == D20_PAGE_ITEMS && ui->row == 0) {
            D20UiReason why = d20_ui_potion_status(ui, b);
            if (why != D20_UI_WHY_NONE) return reject(ui, why);
            ui->page = D20_PAGE_POTION_CONFIRM;
            return D20_UI_EVENT_CURSOR;
        }
        if (ui->page == D20_PAGE_INSPECT) return D20_UI_EVENT_INSPECT;
        return reject(ui, D20_UI_WHY_UNAVAILABLE);
    }
    switch (key) {
    case D20_UI_KEY_LEFT: ui->command &= ~1u; break;
    case D20_UI_KEY_RIGHT: ui->command |= 1u; break;
    case D20_UI_KEY_UP: ui->command = (ui->command + 4) % 6; break;
    case D20_UI_KEY_DOWN: ui->command = (ui->command + 2) % 6; break;
    case D20_UI_KEY_A:
        ui->row = 0;
        switch (ui->command) {
        case D20_CMD_ACTION: ui->page = D20_PAGE_ACTION; break;
        case D20_CMD_BONUS: ui->page = D20_PAGE_BONUS; break;
        case D20_CMD_ITEMS: ui->page = D20_PAGE_ITEMS; break;
        case D20_CMD_INSPECT: ui->page = D20_PAGE_INSPECT; return D20_UI_EVENT_INSPECT;
        case D20_CMD_MOVE: ui->item = D20_UI_ITEM_MOVE; return d20_ui_press(ui, b, key);
        case D20_CMD_END: ui->item = D20_UI_ITEM_END; return d20_ui_press(ui, b, key);
        }
        break;
    default: return D20_UI_EVENT_NONE;
    }
    return D20_UI_EVENT_CURSOR;
}
