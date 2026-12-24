#include "d20_field.h"
#include "../integration/emerald/pokednd_roll_anim.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int checks;
#define CHECK(x) do { checks++; assert(x); } while (0)
typedef struct {int minx,maxx,miny,maxy,wallx,wally,calls;} FakeMap;
static bool blocked(int x,int y,void *context)
{
    FakeMap *f=(FakeMap *)context;
    f->calls++;
    return x<f->minx||x>f->maxx||y<f->miny||y>f->maxy||(x==f->wallx&&y==f->wally);
}
static FakeMap open_map(void)
{
    FakeMap f={0,100,0,100,-999,-999,0};
    return f;
}
static void test_world_projection(void)
{
    D20Battle b; D20FieldProjection p;
    FakeMap f=open_map(); int wx,wy,x,y;
    f.wallx=42;f.wally=25;
    d20_init(&b,1);
    CHECK(d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(f.calls==D20_W*D20_H);
    CHECK(p.originX==35&&p.originY==21);
    CHECK(b.map[4][7]=='#');
    CHECK(d20_field_to_world(&p,5,4,&wx,&wy));
    CHECK(wx==40&&wy==25);
    CHECK(d20_field_to_local(&p,wx,wy,&x,&y));
    CHECK(x==5&&y==4);
    CHECK(!d20_field_to_local(&p,99,99,&x,&y));
    CHECK(!d20_field_to_world(&p,-1,4,&wx,&wy));
    CHECK(!d20_field_project(&b,&p,40,25,NULL,&f));
}
static void test_boundaries_and_fail_closed(void)
{
    D20Battle b; D20FieldProjection p; FakeMap f=open_map();
    d20_init(&b,2); f.maxx=7;f.maxy=7;
    CHECK(d20_field_project(&b,&p,2,2,blocked,&f));
    CHECK(b.map[0][0]=='#');
    f=open_map();f.wallx=40;f.wally=25;
    CHECK(!d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(b.map[4][5]=='#');
}
static void test_encounter(void)
{
    D20Battle b; D20FieldProjection p; D20FieldEncounter e;FakeMap f=open_map();
    d20_init(&b,2026);
    CHECK(d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(d20_field_spawn_demo(&b,&p,&e));
    CHECK(e.human==0&&e.pokemon==1&&e.enemy==2);
    CHECK(!b.units[e.pokemon].deployed && b.units[e.pokemon].owner==e.human);
    CHECK(b.units[e.enemy].team==1);
    CHECK(d20_los(&b,b.units[e.human].x,b.units[e.human].y,
                     b.units[e.enemy].x,b.units[e.enemy].y));
    CHECK(d20_start(&b));
    CHECK(!d20_field_spawn_demo(&b,&p,&e));
    CHECK(!d20_field_project(&b,&p,40,25,blocked,&f));
}
static void test_trapped(void)
{
    D20Battle b;D20FieldProjection p;D20FieldEncounter e;FakeMap f=open_map();
    d20_init(&b,9);
    f.minx=f.maxx=40;f.miny=f.maxy=25;
    CHECK(d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(!d20_field_spawn_demo(&b,&p,&e));
    CHECK(b.count==0);
}
static void test_existing_actor_encounter(void)
{
    D20Battle b; D20FieldProjection p; D20FieldEncounter e;
    FakeMap f=open_map();
    f.wallx=41; f.wally=25;
    d20_init(&b,12);
    CHECK(d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(!d20_field_spawn_existing(&b,&p,&e,42,25));
    CHECK(b.count==0);
    CHECK(!d20_field_spawn_existing(&b,&p,&e,40,25));
    CHECK(b.count==0);
    CHECK(d20_field_spawn_existing(&b,&p,&e,41,25));
    CHECK(b.count==3);
    CHECK(b.units[e.enemy].x==6&&b.units[e.enemy].y==4);
    CHECK(b.map[4][6]=='.');
    CHECK(!d20_field_spawn_existing(&b,&p,&e,41,25));
    CHECK(d20_start(&b));
}
static void no_pokemon(const D20Battle *b, const D20FieldEncounter *e)
{
    CHECK(b->count==2 && e->pokemon==-1);
    for(int i=0;i<b->count;i++) CHECK(b->units[i].role!=POKEMON);
}
static void test_human_fixture_win(void)
{
    D20Battle b; D20FieldProjection p; D20FieldEncounter e; D20FieldReport r={0};
    D20FieldReturn out; FakeMap f=open_map(); int wx,wy;
    d20_init(&b,0xF17E);
    CHECK(d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(d20_field_spawn_human_fixture(&b,&p,&e,D20_FIELD_FIXTURE_WIN));
    no_pokemon(&b,&e);
    CHECK(b.map[4][7]=='#'&&b.map[3][7]=='#'&&b.map[5][7]=='#');
    CHECK(d20_engagement_distance(&b,e.human,e.enemy)==6);
    CHECK(d20_start(&b));
    CHECK(!d20_field_finish(&b,&p,&e,&out));
    CHECK(d20_field_run(&b,60,&r));
    CHECK(r.ally_turns>=1 && r.enemy_turns>=1 && r.turns==r.ally_turns+r.enemy_turns);
    CHECK(r.ally_moved>=4 && r.enemy_moved>=1 && r.attacks>=1);
    CHECK(b.outcome==ALLIES_WIN && b.units[e.enemy].hp==0 && b.units[e.human].hp>0);
    CHECK(d20_current(&b)==-1);
    CHECK(d20_field_finish(&b,&p,&e,&out));
    CHECK(out.outcome==ALLIES_WIN && out.hero_alive && !out.foe_alive);
    CHECK(out.hero_world_x==40 && out.hero_world_y==25);
    CHECK(d20_field_to_world(&p,b.units[e.enemy].x,b.units[e.enemy].y,&wx,&wy));
    CHECK(out.foe_world_x==wx && out.foe_world_y==wy);
}
static void test_human_fixture_lose(void)
{
    D20Battle b; D20FieldProjection p; D20FieldEncounter e; D20FieldReport r={0};
    D20FieldReturn out; FakeMap f=open_map();
    d20_init(&b,0xBAD);
    CHECK(d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(d20_field_spawn_human_fixture(&b,&p,&e,D20_FIELD_FIXTURE_LOSE));
    no_pokemon(&b,&e);
    CHECK(b.units[e.human].hp==1 && b.units[e.enemy].hp==100);
    CHECK(d20_start(&b));
    CHECK(d20_field_run(&b,12,&r));
    CHECK(r.turns<=12 && r.enemy_turns>=1 && r.enemy_turns<=6);
    CHECK(r.enemy_moved>=1 && r.attacks>=1);
    CHECK(b.outcome==ENEMIES_WIN && b.units[e.human].hp==0 && b.units[e.enemy].hp==100);
    CHECK(d20_field_finish(&b,&p,&e,&out));
    CHECK(out.outcome==ENEMIES_WIN && !out.hero_alive && out.foe_alive);
    CHECK(out.hero_world_x==40 && out.hero_world_y==25);
}
static void test_human_fixture_rejects(void)
{
    D20Battle b; D20FieldProjection p; D20FieldEncounter e; FakeMap f=open_map();
    d20_init(&b,3); f.wallx=42; f.wally=25;
    CHECK(d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(!d20_field_spawn_human_fixture(&b,&p,&e,D20_FIELD_FIXTURE_WIN));
    CHECK(b.count==0);
    f=open_map(); d20_init(&b,3);
    CHECK(d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(!d20_field_spawn_human_fixture(&b,&p,&e,(D20FieldFixture)7));
    CHECK(d20_field_spawn_human_fixture(&b,&p,&e,D20_FIELD_FIXTURE_LOSE));
    CHECK(!d20_field_spawn_human_fixture(&b,&p,&e,D20_FIELD_FIXTURE_LOSE));
}
static void test_existing_human_encounter(void)
{
    D20Battle b; D20FieldProjection p; D20FieldEncounter e;
    FakeMap f=open_map(); D20FieldReport r={0}; D20FieldReturn out;
    f.wallx=41; f.wally=25;
    d20_init(&b,0xF17E);
    CHECK(d20_field_project(&b,&p,40,25,blocked,&f));
    CHECK(!d20_field_spawn_existing_human(&b,&p,&e,42,25));
    CHECK(!d20_field_spawn_existing_human(&b,&p,&e,40,25));
    CHECK(b.count==0);
    CHECK(d20_field_spawn_existing_human(&b,&p,&e,41,25));
    no_pokemon(&b,&e);
    CHECK(b.units[e.human].hp==26 && b.units[e.enemy].hp==7);
    CHECK(b.units[e.enemy].x==6 && b.units[e.enemy].y==4 && b.map[4][6]=='.');
    CHECK(d20_start(&b));
    CHECK(d20_field_run(&b,60,&r));
    CHECK(b.outcome==ALLIES_WIN && d20_field_finish(&b,&p,&e,&out));
    CHECK(out.hero_alive && !out.foe_alive);
    CHECK(!d20_field_spawn_existing_human(&b,&p,&e,41,25));
}
static bool same_state(const D20Battle *a, const D20Battle *b)
{
    return memcmp(a, b, sizeof(*a)) == 0;
}
static void ui_setup(D20Battle *b, D20FieldEncounter *e, D20Ui *ui, int seed)
{
    D20FieldProjection p; FakeMap f=open_map();
    f.wallx=41; f.wally=25;
    d20_init(b,(uint32_t)seed);
    CHECK(d20_field_project(b,&p,40,25,blocked,&f));
    CHECK(d20_field_spawn_existing_human(b,&p,e,41,25));
    CHECK(d20_start(b));
    while (d20_current(b)!=e->human) CHECK(d20_next(b));
    d20_ui_init(ui,e->human,e->enemy);
}
static void test_ui_preview_cancel_and_confirm(void)
{
    D20Battle b,before; D20FieldEncounter e; D20Ui ui; D20Unit *h; int x,y,reach;
    ui_setup(&b,&e,&ui,7);
    h=&b.units[e.human]; x=h->x; y=h->y;
    CHECK(h->movement==6 && h->action==1 && ui.mode==D20_UI_MENU && ui.item==D20_UI_ITEM_MOVE);
    /* Previewing and cancelling Move is free: the whole battle is bit-identical. */
    before=b;
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_PREVIEW_MOVE);
    CHECK(ui.mode==D20_UI_MOVE_PREVIEW && ui.reachCount>0 && ui.cursorX==x && ui.cursorY==y);
    CHECK(ui.dist[y][x]==D20_UNREACHABLE && ui.dist[y+1][x]==1 && ui.dist[y+2][x]==2);
    CHECK(ui.dist[y][x+1]==D20_UNREACHABLE); /* Goblin's neighbour: not reachable through it */
    CHECK(same_state(&b,&before));
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_DOWN)==D20_UI_EVENT_CURSOR && ui.cursorY==y+1);
    CHECK(same_state(&b,&before));
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_B)==D20_UI_EVENT_CANCELLED);
    CHECK(ui.mode==D20_UI_MENU && same_state(&b,&before));
    /* Attack preview likewise spends nothing and rolls no dice. */
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_RIGHT)==D20_UI_EVENT_CURSOR && ui.item==D20_UI_ITEM_ATTACK);
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_PREVIEW_ATTACK);
    before=b; /* menu cursor is UI state; the battle itself must not move */
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_B)==D20_UI_EVENT_CANCELLED);
    CHECK(same_state(&b,&before) && h->action==1 && b.units[e.enemy].hp==7);
    /* Confirming a move spends exactly the previewed path cost, not the Action. */
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_LEFT)==D20_UI_EVENT_CURSOR && ui.item==D20_UI_ITEM_MOVE);
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_PREVIEW_MOVE);
    reach=ui.reachCount;
    CHECK(reach>0);
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_DOWN)==D20_UI_EVENT_CURSOR);
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_DOWN)==D20_UI_EVENT_CURSOR);
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_LEFT)==D20_UI_EVENT_CURSOR);
    CHECK(ui.dist[ui.cursorY][ui.cursorX]==3);
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_MOVED);
    CHECK(h->x==x-1 && h->y==y+2 && h->movement==3 && h->action==1);
    CHECK(ui.spentMovement==3 && ui.spentAction==0 && ui.mode==D20_UI_MENU);
    /* Walk back adjacent, then confirm an attack: Action spent, movement kept. */
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_B)==D20_UI_EVENT_NONE);
    CHECK(ui.item==D20_UI_ITEM_ATTACK);
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_REJECTED && ui.reason==D20_UI_WHY_OUT_OF_RANGE);
    CHECK(h->action==1 && h->movement==3);
}
static void test_ui_rejections_spend_nothing(void)
{
    D20Battle b,before; D20FieldEncounter e; D20Ui ui; D20Unit *h;
    ui_setup(&b,&e,&ui,9);
    h=&b.units[e.human];
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_PREVIEW_MOVE);
    before=b;
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_REJECTED); /* own tile */
    CHECK(ui.mode==D20_UI_MOVE_PREVIEW && ui.reason==D20_UI_WHY_UNREACHABLE && same_state(&b,&before));
    /* The Goblin's own tile can never be entered. */
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_RIGHT)==D20_UI_EVENT_CURSOR);
    CHECK(ui.cursorX==b.units[e.enemy].x && ui.cursorY==b.units[e.enemy].y);
    CHECK(ui.dist[ui.cursorY][ui.cursorX]==D20_UNREACHABLE);
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_REJECTED && same_state(&b,&before));
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_B)==D20_UI_EVENT_CANCELLED);
    /* Dash spends the Action for movement; a second Dash is refused for free. */
    ui.item=D20_UI_ITEM_DASH;
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_DASHED);
    CHECK(h->action==0 && h->movement==12);
    before=b; ui.item=D20_UI_ITEM_DASH;
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_REJECTED && same_state(&b,&before));
    ui.item=D20_UI_ITEM_ATTACK;
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_REJECTED && ui.reason==D20_UI_WHY_NO_ACTION);
    CHECK(same_state(&b,&before));
    /* End Turn hands the initiative on; the menu refuses input off-turn. */
    ui.item=D20_UI_ITEM_END;
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_ENDED_TURN);
    CHECK(d20_current(&b)!=e.human && ui.item==D20_UI_ITEM_MOVE);
    before=b;
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_REJECTED && ui.reason==D20_UI_WHY_NOT_TURN);
    CHECK(same_state(&b,&before));
}
static void test_ui_victory_through_menu(void)
{
    D20Battle b; D20FieldEncounter e; D20Ui ui; int turns=0;
    ui_setup(&b,&e,&ui,0xF17E);
    while (b.outcome==FIGHTING && turns++<40) {
        if (d20_current(&b)!=e.human) { CHECK(d20_next(&b)); continue; }
        d20_ui_new_turn(&ui);
        ui.item=D20_UI_ITEM_ATTACK;
        if (d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_PREVIEW_ATTACK) {
            D20UiEvent ev=d20_ui_press(&ui,&b,D20_UI_KEY_A);
            CHECK(ev==D20_UI_EVENT_ATTACKED && ui.attack.legal && b.units[e.human].action==0);
        }
        if (b.outcome==FIGHTING) {
            ui.item=D20_UI_ITEM_END;
            CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_ENDED_TURN);
        }
    }
    CHECK(b.outcome==ALLIES_WIN && b.units[e.enemy].hp==0);
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_REJECTED);
}
static void test_forecast(void)
{
    D20Battle b, before;
    D20FieldEncounter e;
    D20Ui ui;
    D20Forecast f;
    ui_setup(&b, &e, &ui, 7);
    D20Unit *actor = &b.units[e.human], *foe = &b.units[e.enemy];
    actor->proficiency = 2;
    actor->stats[STR] = 16;
    actor->stats[WIS] = 14;
    actor->stats[DEX] = 8;
    actor->stats[CHA] = 18;
    foe->stats[CON] = 12;
    foe->ac = 10;
    before = b;
#define PREVIEW(m) d20_forecast(&b, e.human, e.enemy, m, &f)
    CHECK(PREVIEW(TACKLE) == D20_ATTACK_OK && f.successes == 320);
    CHECK(f.modifier == 5 && f.damage_mod == 3 && f.dice == 1 && f.sides == 6);
    CHECK(PREVIEW(QUICK_ATTACK) == D20_ATTACK_OK && f.damage_mod == -1 && f.modifier == 1);
    CHECK(PREVIEW(THUNDERBOLT) == D20_ATTACK_OK && f.dice == 2 && f.sides == 8 && !f.damage_mod);
    CHECK(same_state(&b, &before));
    foe->dodging = 1;
    CHECK(PREVIEW(SLEEP_POWDER) == D20_ATTACK_OK && f.save && !f.disadvantage);
    CHECK(f.threshold == 12 && f.modifier == 1 && f.successes == 200 && !f.dice);
    for (int ac = 0; ac <= 32; ac++) {
        foe->ac = ac;
        before = b;
        CHECK(PREVIEW(VINE_WHIP) == D20_ATTACK_OK && f.disadvantage);
        unsigned count = 0;
        for (int a = 1; a <= 20; a++)
            for (int other = 1; other <= 20; other++) {
                int low = a < other ? a : other;
                count += low == 20 || (low > 1 && low + 5 >= ac);
            }
        CHECK(f.successes == count && same_state(&b, &before));
    }
    actor->action = 0;
    CHECK(PREVIEW(TACKLE) == D20_ATTACK_NO_ACTION && !f.successes && !f.dice);
    CHECK(PREVIEW(D20_MOVE_COUNT) == D20_ATTACK_INVALID);
#undef PREVIEW
    puts("PASS: attack forecasts, saves, 13200 Dodge pairs and unchanged RNG");
}

static void test_dice_animation(void)
{
    D20Battle b, before;
    D20FieldEncounter e;
    D20Ui ui;
    ui_setup(&b, &e, &ui, 7);
    b.units[e.enemy].dodging = 1;
    D20Attack a = d20_attack(&b, e.human, e.enemy, TACKLE);
    CHECK(a.legal && a.second_roll);
    before = b;
    DiceShow s = {0};
    CHECK(!DiceBegin(&s, DICE_OFF, 0, 1, &a, false));
    CHECK(DiceBegin(&s, DICE_FULL, 0, 1, &a, false));
    for (int i = 0; i < 36; i++) CHECK(DiceTick(&s, false) == DICE_SPIN);
    CHECK(DiceTick(&s, false) == DICE_LAND && s.count == 2);
    CHECK(s.face[0] == a.first_roll && s.face[1] == a.second_roll);
    CHECK(!DiceBegin(&s, DICE_FULL, 0, 1, &a, false));
    for (int i = 0; i < 150 && s.active; i++) DiceTick(&s, false);
    CHECK(!s.active && same_state(&b, &before));
    a = (D20Attack){.legal=true,.hit=true,.crit=true,.first_roll=20,.natural=20,
                    .damage_count=4,.damage_sides=8,.faces={2,7,3,8}};
    for (int mode = DICE_FULL; mode <= DICE_QUICK; mode++) {
        CHECK(DiceBegin(&s, mode, 0, 1, &a, false));
        CHECK(DiceTick(&s, mode == DICE_FULL) == DICE_LAND && s.face[0] == 20);
        CHECK(DiceTick(&s, true) == DICE_HOLD);
        CHECK(DiceTick(&s, true) == DICE_LAND && s.count == 4 && s.sides == 8);
        CHECK(!memcmp(s.face, a.faces, 4));
        CHECK(DiceTick(&s, true) == DICE_DONE && !s.active);
    }
    a.damage_count = 1;
    for (int n = 4; n <= 12; n += 2) {
        a.damage_sides = a.faces[0] = n;
        CHECK(DiceBegin(&s, DICE_QUICK, 0, 0, &a, true));
        CHECK(DiceTick(&s, false) == DICE_LAND && s.sides == n && s.face[0] == n);
        CHECK(DiceTick(&s, true) == DICE_DONE);
    }
    puts("PASS: dice timing, Dodge, critical faces, fast-forward and display modes");
}
static void test_dice_evidence(void)
{
    D20Battle b, expected;
    D20FieldEncounter e;
    D20Ui ui;
    ui_setup(&b, &e, &ui, 7);
    b.units[e.enemy].hp = 1;
    for (int seed = 1; seed < 10000; seed++) {
        b.rng = seed;
        expected = b;
        if (d20_roll(&expected, 20) != 20) continue;
        D20PendingAttack p = {0};
        CHECK(d20_attack_begin(&b, e.human, e.enemy, THUNDERBOLT, &p));
        CHECK(p.result.crit && p.result.first_roll == 20 && p.result.damage_count == 4);
        CHECK(p.result.damage_sides == 8 && p.result.threshold == b.units[e.enemy].ac);
        int raw = 0;
        for (int i = 0; i < 4; i++) {
            int face = d20_roll(&expected, 8);
            CHECK(p.result.faces[i] == face);
            raw += face;
        }
        CHECK(raw == p.result.damage && b.rng == expected.rng);
        CHECK(d20_attack_resolve(&b, &p) && p.result.damage == 1);
        CHECK(p.result.damage_count == 4 && b.rng == expected.rng);
        break;
    }
    CHECK(b.outcome == ALLIES_WIN);
    ui_setup(&b, &e, &ui, 7);
    D20Attack save = d20_attack(&b, e.human, e.enemy, SLEEP_POWDER);
    CHECK(save.legal && save.saving_throw && !save.damage_count);
    CHECK(save.hit == (save.total < save.threshold));
}
static void test_active_dodge(void)
{
    D20Battle b, before;
    D20FieldEncounter e;
    D20Ui ui;
    ui_setup(&b, &e, &ui, 7);
    D20Unit *h = &b.units[e.human];
    h->hp = h->max_hp = 50;
    before = b;
    CHECK(!d20_dodge(&b, e.enemy) && same_state(&b, &before));
#define DKEY(k) d20_ui_battle_menu_press(&ui, &b, D20_UI_KEY_##k)
    CHECK(DKEY(UP) == D20_UI_EVENT_CURSOR && DKEY(A) == D20_UI_EVENT_CURSOR);
    CHECK(DKEY(DOWN) == D20_UI_EVENT_CURSOR && DKEY(DOWN) == D20_UI_EVENT_CURSOR);
    CHECK(DKEY(B) == D20_UI_EVENT_CANCELLED && same_state(&b, &before));
    CHECK(DKEY(A) == D20_UI_EVENT_CURSOR);
    CHECK(DKEY(DOWN) == D20_UI_EVENT_CURSOR && DKEY(DOWN) == D20_UI_EVENT_CURSOR);
    CHECK(DKEY(A) == D20_UI_EVENT_DODGED && ui.spentAction == 1);
    before.units[e.human].action = 0;
    before.units[e.human].dodging = 1;
    CHECK(same_state(&b, &before) && !d20_dodge(&b, e.human));
    CHECK(DKEY(A) == D20_UI_EVENT_ENDED_TURN && h->dodging);
    before = b;
    int first = d20_roll(&before, 20), second = d20_roll(&before, 20);
    D20Attack hit = d20_attack(&b, e.enemy, e.human, TACKLE);
    CHECK(hit.legal && hit.first_roll == first && hit.second_roll == second && hit.natural == (first < second ? first : second));
    CHECK(d20_next(&b) && !h->dodging && h->action);
#undef DKEY
}
static void test_battle_menu_resources(void)
{
    D20Battle b, before;
    D20FieldEncounter e;
    D20Ui ui;
    ui_setup(&b, &e, &ui, 7);
    b.units[e.enemy].hp = b.units[e.enemy].max_hp = 50;
    D20Unit *h = &b.units[e.human];
#define PRESS(k) d20_ui_battle_menu_press(&ui, &b, D20_UI_KEY_##k)
    CHECK(PRESS(UP) == D20_UI_EVENT_CURSOR && ui.command == D20_CMD_ACTION);
    CHECK(PRESS(A) == D20_UI_EVENT_CURSOR && ui.page == D20_PAGE_ACTION);
    before = b;
    CHECK(PRESS(A) == D20_UI_EVENT_PREVIEW_ATTACK);
    CHECK(PRESS(B) == D20_UI_EVENT_CANCELLED && ui.page == D20_PAGE_ACTION);
    CHECK(same_state(&b, &before));
    CHECK(PRESS(A) == D20_UI_EVENT_PREVIEW_ATTACK);
    CHECK(PRESS(A) == D20_UI_EVENT_ATTACKED && h->action == 0 && h->bonus == 1);
    CHECK(PRESS(DOWN) == D20_UI_EVENT_CURSOR && ui.command == D20_CMD_BONUS);
    CHECK(PRESS(A) == D20_UI_EVENT_CURSOR);
    before = b;
    CHECK(PRESS(A) == D20_UI_EVENT_REJECTED && ui.reason == D20_UI_WHY_FULL_HP && same_state(&b, &before));
    h->hp -= 3;
    before = b;
    CHECK(PRESS(A) == D20_UI_EVENT_CURSOR && ui.page == D20_PAGE_WIND_CONFIRM);
    CHECK(PRESS(B) == D20_UI_EVENT_CANCELLED && ui.page == D20_PAGE_BONUS);
    CHECK(same_state(&b, &before));
    CHECK(PRESS(A) == D20_UI_EVENT_CURSOR && PRESS(A) == D20_UI_EVENT_BONUS);
    CHECK(ui.healFaces[0] == d20_roll(&before, 10) && !ui.healFaces[1]);
    CHECK(ui.healed >= 2 && ui.healed <= 3 && h->hp == before.units[e.human].hp + ui.healed);
    CHECK(h->bonus == 0 && h->action == 0 && h->reaction == 1 && h->movement == before.units[e.human].movement);
    CHECK(PRESS(UP) == D20_UI_EVENT_CURSOR && PRESS(LEFT) == D20_UI_EVENT_CURSOR && ui.command == D20_CMD_INSPECT);
    before = b;
    CHECK(PRESS(A) == D20_UI_EVENT_INSPECT && PRESS(B) == D20_UI_EVENT_CANCELLED);
    CHECK(same_state(&b, &before));
    CHECK(PRESS(RIGHT) == D20_UI_EVENT_CURSOR && PRESS(A) == D20_UI_EVENT_ENDED_TURN);
    while (d20_current(&b) != e.human) CHECK(d20_next(&b));
    CHECK(h->action == 1 && h->bonus == 1 && h->reaction == 1 && ui.windUsed);
    CHECK(d20_ui_wind_status(&ui, &b) == D20_UI_WHY_USED);
#undef PRESS
}
static void test_healing_potion(void)
{
    D20Battle b, before, rolls;
    D20FieldEncounter e;
    D20Ui ui;
    ui_setup(&b,&e,&ui,7);
    D20Unit *h = &b.units[e.human];
#define PRESS(k) d20_ui_battle_menu_press(&ui, &b, D20_UI_KEY_##k)
    CHECK(h->healing_potions == 1 && !ui.windUsed);
    CHECK(PRESS(RIGHT) == D20_UI_EVENT_CURSOR && ui.command == D20_CMD_ITEMS);
    CHECK(PRESS(A) == D20_UI_EVENT_CURSOR && ui.page == D20_PAGE_ITEMS);
    before = b;
    CHECK(PRESS(A) == D20_UI_EVENT_REJECTED && ui.reason == D20_UI_WHY_FULL_HP);
    CHECK(same_state(&b, &before));
    h->hp -= 12;
    h->bonus = 0;
    before = b;
    CHECK(PRESS(A) == D20_UI_EVENT_REJECTED && ui.reason == D20_UI_WHY_NO_BONUS);
    CHECK(same_state(&b, &before));
    h->bonus = 1;
    before = b;
    CHECK(PRESS(A) == D20_UI_EVENT_CURSOR && ui.page == D20_PAGE_POTION_CONFIRM);
    CHECK(PRESS(B) == D20_UI_EVENT_CANCELLED && ui.page == D20_PAGE_ITEMS);
    CHECK(same_state(&b, &before));
    CHECK(PRESS(A) == D20_UI_EVENT_CURSOR && same_state(&b, &before));
    rolls = before;
    int expected = d20_roll(&rolls, 4) + 2;
    expected += d20_roll(&rolls, 4);
    CHECK(PRESS(A) == D20_UI_EVENT_POTION && ui.healed == expected);
    CHECK(ui.healFaces[0] + ui.healFaces[1] + 2 == expected);
    CHECK(h->hp == before.units[e.human].hp + expected && h->healing_potions == 0);
    CHECK(h->action == 1 && h->bonus == 0 && h->reaction == 1 && h->movement == before.units[e.human].movement);
    CHECK(b.rng == rolls.rng && !ui.windUsed);
    CHECK(PRESS(A) == D20_UI_EVENT_CURSOR && ui.page == D20_PAGE_ITEMS);
    before = b;
    CHECK(PRESS(A) == D20_UI_EVENT_REJECTED && ui.reason == D20_UI_WHY_NO_STOCK);
    CHECK(same_state(&b, &before));
    CHECK(PRESS(B) == D20_UI_EVENT_CANCELLED);
    CHECK(PRESS(DOWN) == D20_UI_EVENT_CURSOR && PRESS(A) == D20_UI_EVENT_ENDED_TURN);
    while (d20_current(&b) != e.human) CHECK(d20_next(&b));
    CHECK(h->healing_potions == 0 && h->bonus == 1 && !ui.windUsed);
    CHECK(d20_ui_wind_status(&ui,&b) == D20_UI_WHY_NONE);
#undef PRESS
}
static void test_follower_battle_menu(bool use_bonus)
{
    D20Battle b, before; D20FieldProjection projection; D20FieldEncounter e;
    FakeMap f = open_map();
    D20Ui ui;
    d20_init(&b, 92);
    f.wallx = 41; f.wally = 25;
    CHECK(d20_field_project(&b, &projection, 40, 25, blocked, &f));
    CHECK(d20_field_spawn_existing(&b, &projection, &e, 41, 25));
    D20Unit *owner = &b.units[e.human], *pk = &b.units[e.pokemon];
    pk->deployed = 1;
    pk->x = owner->x;
    pk->y = owner->y + 1;
    b.units[e.enemy].stats[DEX] = 1;
    CHECK(d20_start(&b));
    while (d20_current(&b) != e.human) CHECK(d20_next(&b));
    d20_ui_init(&ui, e.human, e.enemy);
    const D20Move loadout[] = {THUNDERBOLT, QUICK_ATTACK};
    d20_ui_set_follower(&ui, e.pokemon, loadout, 2);
#define MENU(k) d20_ui_battle_menu_press(&ui, &b, D20_UI_KEY_##k)
    CHECK(MENU(UP) == D20_UI_EVENT_CURSOR);
    if (use_bonus) {
        D20Battle copy = b;
        D20Ui menu = ui;
#define PICK(k) d20_ui_battle_menu_press(&menu, &copy, D20_UI_KEY_##k)
        CHECK(PICK(A) == D20_UI_EVENT_CURSOR && menu.page == D20_PAGE_ACTION);
        CHECK(PICK(UP) == D20_UI_EVENT_CURSOR && menu.row == 4);
        CHECK(PICK(UP) == D20_UI_EVENT_CURSOR && menu.row == 3);
        copy.units[e.human].speed = 0;
        CHECK(PICK(A) == D20_UI_EVENT_REJECTED && copy.units[e.human].action);
        copy = b;
        CHECK(PICK(A) == D20_UI_EVENT_DODGED && copy.units[e.human].bonus);
        CHECK(d20_command(&copy, e.human, e.pokemon, true));
        CHECK(copy.units[e.human].dodging && !copy.units[e.pokemon].dodging);
#undef PICK
    }
    if (use_bonus) CHECK(MENU(RIGHT) == D20_UI_EVENT_CURSOR);
    CHECK(MENU(A) == D20_UI_EVENT_CURSOR);
    CHECK(MENU(DOWN) == D20_UI_EVENT_CURSOR && MENU(DOWN) == D20_UI_EVENT_CURSOR);
    uint8_t *pool = use_bonus ? &owner->bonus : &owner->action;
    *pool = 0;
    before = b;
    CHECK(MENU(A) == D20_UI_EVENT_REJECTED);
    CHECK(ui.reason == (use_bonus ? D20_UI_WHY_NO_BONUS : D20_UI_WHY_NO_ACTION));
    CHECK(same_state(&b, &before));
    *pool = 1;
    before = b;
    CHECK(MENU(A) == D20_UI_EVENT_CURSOR && ui.page == D20_PAGE_COMMAND_CONFIRM);
    CHECK(MENU(B) == D20_UI_EVENT_CANCELLED && same_state(&b, &before));
    CHECK(MENU(A) == D20_UI_EVENT_CURSOR && same_state(&b, &before));
    CHECK(MENU(A) == D20_UI_EVENT_COMMAND && d20_actor(&b) == e.pokemon);
    CHECK(*pool == 0 && (use_bonus ? owner->action : owner->bonus) == 1 && owner->reaction == 1);
    CHECK(ui.page == D20_PAGE_FOLLOWER && pk->commanded && pk->action);
    before = b;
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_MOVE);
    CHECK(MENU(RIGHT) == D20_UI_EVENT_CURSOR && MENU(B) == D20_UI_EVENT_CANCELLED);
    CHECK(same_state(&b, &before));
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_MOVE && MENU(RIGHT) == D20_UI_EVENT_CURSOR);
    CHECK(MENU(A) == D20_UI_EVENT_MOVED && pk->x == before.units[e.pokemon].x + 1);
    CHECK(pk->movement + 1 == before.units[e.pokemon].movement);
    CHECK(owner->x == before.units[e.human].x && owner->y == before.units[e.human].y);
    CHECK(MENU(DOWN) == D20_UI_EVENT_CURSOR);
    before = b;
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_ATTACK && MENU(B) == D20_UI_EVENT_CANCELLED);
    CHECK(same_state(&b, &before));
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_ATTACK && MENU(A) == D20_UI_EVENT_ATTACKED);
    CHECK(pk->action == 0 && owner->action == before.units[e.human].action);
    CHECK(MENU(B) == D20_UI_EVENT_TRAINER_SELECTED && d20_actor(&b) == e.human);
    CHECK(MENU(A) == D20_UI_EVENT_CURSOR);
    CHECK(MENU(DOWN) == D20_UI_EVENT_CURSOR && MENU(DOWN) == D20_UI_EVENT_CURSOR);
    CHECK(MENU(A) == D20_UI_EVENT_FOLLOWER_SELECTED && pk->action == 0);
    CHECK(*pool == 0 && (use_bonus ? owner->action : owner->bonus) == 1);
    CHECK(MENU(B) == D20_UI_EVENT_TRAINER_SELECTED);
    ui.command = D20_CMD_END;
    CHECK(MENU(A) == D20_UI_EVENT_ENDED_TURN);
    while (d20_current(&b) != e.human) CHECK(d20_next(&b));
    CHECK(!pk->commanded && owner->bonus && owner->action);
#undef MENU
}
/* Native mapped attacks retain their own range, action cost and RNG
 * when presentation defers damage to the contact frame. */
static void test_ranged_move(D20Move move, bool deferred)
{
    D20Battle b, before;
    D20Ui ui;
    d20_init(&b, 42);
    int owner = d20_add(&b, HUMAN, -1, 1, 1, true);
    int p = d20_add(&b, POKEMON, owner, 2, 1, false);
    int e = d20_add(&b, ENEMY, -1, 4, 1, true);
    CHECK(owner >= 0 && p >= 0 && e >= 0);
    b.units[p].deployed = true;
    CHECK(d20_start(&b));
    while (d20_current(&b) != owner) CHECK(d20_next(&b));
    d20_ui_init(&ui, owner, e);
    const D20Move moves[] = {TACKLE, move, D20_MOVE_COUNT, move};
    d20_ui_set_follower(&ui, p, moves, 4);
    ui.deferMoveEffects = deferred;
    CHECK(ui.followerMoveCount == 2 && ui.followerMoves[1] == move);
    CHECK(d20_command(&b, owner, p, true));
    ui.actor = p;
    ui.page = D20_PAGE_FOLLOWER;
    ui.row = 1;
#define MENU(k) d20_ui_battle_menu_press(&ui, &b, D20_UI_KEY_##k)
    before = b;
    CHECK(MENU(A) == D20_UI_EVENT_REJECTED && ui.reason == D20_UI_WHY_OUT_OF_RANGE);
    CHECK(same_state(&b, &before));
    CHECK(MENU(DOWN) == D20_UI_EVENT_CURSOR);
    CHECK(d20_wall(&b, 3, 1, true));
    before = b;
    CHECK(MENU(A) == D20_UI_EVENT_REJECTED && ui.reason == D20_UI_WHY_BLOCKED);
    CHECK(same_state(&b, &before));
    CHECK(d20_wall(&b, 3, 1, false));
    b.units[e].x = 3 + d20_move_reach(move);
    CHECK(MENU(A) == D20_UI_EVENT_REJECTED && ui.reason == D20_UI_WHY_OUT_OF_RANGE);
    b.units[e].x = 4;
    before = b;
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_ATTACK && ui.selectedMove == move);
    CHECK(MENU(B) == D20_UI_EVENT_CANCELLED && same_state(&b, &before));
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_ATTACK && MENU(A) == D20_UI_EVENT_ATTACKED);
    CHECK(ui.selectedMove == move && b.rng != before.rng);
    if (deferred) {
        CHECK(ui.pending.active && ui.pending.result.legal && !ui.attack.legal);
        CHECK(b.outcome == FIGHTING && b.units[e].hp == before.units[e].hp);
        const int targetHp = b.units[e].hp;
        const uint32_t committedRng = b.rng;
        CHECK(MENU(B) == D20_UI_EVENT_NONE && MENU(A) == D20_UI_EVENT_NONE);
        CHECK(b.rng == committedRng && b.units[e].hp == targetHp && !b.units[p].action);
        CHECK(d20_attack_resolve(&b, &ui.pending));
        CHECK(!ui.pending.active && b.rng == committedRng &&
              b.units[e].hp == targetHp - ui.pending.result.damage);
        CHECK(!d20_attack_resolve(&b, &ui.pending));
    } else {
        CHECK(ui.attack.legal && !ui.pending.active);
    }
    CHECK(!b.units[p].action && b.units[owner].action && !b.units[owner].bonus);
    CHECK(b.units[p].x == 2 && b.units[p].movement == before.units[p].movement);
#undef MENU
}

static void test_deferred_melee(D20Move move)
{
    D20Battle b;
    D20Ui ui;
    d20_init(&b, 42);
    int owner = d20_add(&b, HUMAN, -1, 1, 1, true);
    int p = d20_add(&b, POKEMON, owner, 2, 1, false);
    int e = d20_add(&b, ENEMY, -1, 3, 1, true);
    CHECK(owner >= 0 && p >= 0 && e >= 0);
    b.units[p].deployed = true;
    b.units[e].ac = 1;
    CHECK(d20_start(&b));
    while (d20_current(&b) != owner) CHECK(d20_next(&b));
    d20_ui_init(&ui, owner, e);
    d20_ui_set_follower(&ui, p, &move, 1);
    ui.deferMoveEffects = true;
    CHECK(d20_command(&b, owner, p, false));
    ui.actor = p;
    ui.page = D20_PAGE_FOLLOWER;
    ui.row = 1;
    int hp = b.units[e].hp;
    int movement = b.units[p].movement;
    uint32_t rng = b.rng;
#define MENU(k) d20_ui_battle_menu_press(&ui, &b, D20_UI_KEY_##k)
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_ATTACK && MENU(B) == D20_UI_EVENT_CANCELLED);
    CHECK(b.units[p].action && b.rng == rng && b.units[e].hp == hp);
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_ATTACK && MENU(A) == D20_UI_EVENT_ATTACKED);
    CHECK(!b.units[p].action && b.units[p].movement == movement &&
          b.units[p].x == 2 && b.units[p].y == 1 && b.units[owner].bonus == 1);
    CHECK(ui.pending.active && b.units[e].hp == hp && b.rng != rng);
    rng = b.rng;
    CHECK(MENU(A) == D20_UI_EVENT_NONE && b.rng == rng && b.units[e].hp == hp);
    CHECK(d20_attack_resolve(&b, &ui.pending));
    CHECK(!d20_attack_resolve(&b, &ui.pending));
    CHECK(b.units[e].hp == hp - ui.pending.result.damage);
#undef MENU
}

static void test_exact_follower_move_rows(void)
{
    D20Battle b, before;
    D20FieldProjection projection;
    D20FieldEncounter e;
    FakeMap f = open_map();
    D20Ui ui;
    d20_init(&b, 92);
    f.wallx = 41; f.wally = 25;
    CHECK(d20_field_project(&b, &projection, 40, 25, blocked, &f));
    CHECK(d20_field_spawn_existing(&b, &projection, &e, 41, 25));
    D20Unit *owner = &b.units[e.human], *pk = &b.units[e.pokemon];
    pk->deployed = 1;
    pk->x = owner->x + 1;
    pk->y = owner->y + 1;
    CHECK(d20_start(&b));
    while (d20_current(&b) != e.human) CHECK(d20_next(&b));
    d20_ui_init(&ui, e.human, e.enemy);
    const D20Move loadout[] = {TACKLE, (D20Move)55, TACKLE};
    d20_ui_set_follower(&ui, e.pokemon, loadout, 3);
    CHECK(ui.followerMoveCount == 1 && ui.followerMoves[0] == TACKLE);
#define MENU(k) d20_ui_battle_menu_press(&ui, &b, D20_UI_KEY_##k)
    CHECK(MENU(UP) == D20_UI_EVENT_CURSOR && MENU(A) == D20_UI_EVENT_CURSOR);
    CHECK(MENU(DOWN) == D20_UI_EVENT_CURSOR && MENU(DOWN) == D20_UI_EVENT_CURSOR);
    CHECK(MENU(A) == D20_UI_EVENT_CURSOR && MENU(A) == D20_UI_EVENT_COMMAND);
    CHECK(MENU(UP) == D20_UI_EVENT_CURSOR && ui.row == 2);
    CHECK(MENU(UP) == D20_UI_EVENT_CURSOR && ui.row == 1);
    before = b;
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_ATTACK && ui.selectedMove == TACKLE);
    CHECK(MENU(B) == D20_UI_EVENT_CANCELLED && same_state(&before, &b));
    CHECK(MENU(A) == D20_UI_EVENT_PREVIEW_ATTACK && MENU(A) == D20_UI_EVENT_ATTACKED);
    CHECK(!pk->action && ui.row == 2);
    CHECK(MENU(A) == D20_UI_EVENT_TRAINER_SELECTED);
    d20_ui_set_follower(&ui, e.pokemon, NULL, 0);
    CHECK(ui.followerMoveCount == 0);
    CHECK(MENU(A) == D20_UI_EVENT_CURSOR);
    CHECK(MENU(DOWN) == D20_UI_EVENT_CURSOR && MENU(DOWN) == D20_UI_EVENT_CURSOR);
    CHECK(MENU(A) == D20_UI_EVENT_FOLLOWER_SELECTED && ui.row == 0);
    CHECK(MENU(DOWN) == D20_UI_EVENT_CURSOR && ui.row == 1);
    before = b;
    CHECK(MENU(A) == D20_UI_EVENT_TRAINER_SELECTED);
    CHECK(before.rng == b.rng && before.units[e.human].action == owner->action);
#undef MENU
}

static void test_turn_order_and_resource_rollover(void)
{
    D20Battle b,before,dead; D20FieldEncounter e; D20Ui ui; int8_t order[4]; int8_t one[1];
    unsigned round;
    ui_setup(&b,&e,&ui,7);
    before=b;
    CHECK(d20_turn_preview(&b,order,4)==2 && order[0]==e.human && order[1]==e.enemy);
    CHECK(d20_turn_preview(&b,one,1)==1 && one[0]==e.human);
    CHECK(d20_turn_preview(&b,order,0)==0 && d20_turn_preview(&b,NULL,4)==0);
    CHECK(same_state(&b,&before));
    dead=b; dead.units[e.enemy].hp=0;
    CHECK(d20_turn_preview(&dead,order,4)==1 && order[0]==e.human);
    D20Unit *h=&b.units[e.human], *g=&b.units[e.enemy];
    const unsigned speed=h->speed;
    CHECK(h->movement==speed && h->action==1 && h->bonus==1);
    CHECK(d20_walk(&b,e.human,h->x-1,h->y) && d20_dash(&b,e.human));
    CHECK(h->movement==2*speed-1 && h->action==0 && h->bonus==1);
    /* Previews and cancels in the menu leave the scheduler and budgets alone. */
    before=b;
    CHECK(d20_ui_battle_menu_press(&ui,&b,D20_UI_KEY_A)!=D20_UI_EVENT_ENDED_TURN);
    CHECK(d20_ui_battle_menu_press(&ui,&b,D20_UI_KEY_B)==D20_UI_EVENT_CANCELLED);
    CHECK(d20_current(&b)==e.human && d20_turn_preview(&b,order,4)==2 && order[0]==e.human);
    CHECK(h->movement==before.units[e.human].movement && !h->action);
    round=b.round;
    ui.item=D20_UI_ITEM_END;
    CHECK(d20_ui_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_ENDED_TURN);
    /* Exactly one hand-off: Goblin now acts, with a fresh budget of its own. */
    CHECK(d20_current(&b)==e.enemy && d20_turn_preview(&b,order,4)==2);
    CHECK(order[0]==e.enemy && order[1]==e.human);
    CHECK(g->movement==g->speed && g->action==1 && g->bonus==1);
    CHECK(!h->action && h->movement==2*speed-1);
    CHECK(d20_approach(&b,e.enemy,e.human) || d20_engagement_distance(&b,e.enemy,e.human)==0);
    CHECK(d20_next(&b) && d20_current(&b)==e.human);
    CHECK(b.round==round+1 && d20_turn_preview(&b,order,4)==2);
    CHECK(order[0]==e.human && order[1]==e.enemy);
    CHECK(h->movement==speed && h->action==1 && h->bonus==1 && h->reaction==1);
    d20_ui_new_turn(&ui);
    CHECK(d20_ui_battle_menu_press(&ui,&b,D20_UI_KEY_UP)==D20_UI_EVENT_CURSOR);
    CHECK(d20_ui_battle_menu_press(&ui,&b,D20_UI_KEY_A)==D20_UI_EVENT_CURSOR &&
          ui.page==D20_PAGE_ACTION);
    before=b;
    CHECK(d20_ui_battle_menu_press(&ui,&b,D20_UI_KEY_B)==D20_UI_EVENT_CANCELLED &&
          ui.page==D20_PAGE_COMMANDS && same_state(&b,&before));
}

int main(void)
{
    test_world_projection();test_boundaries_and_fail_closed();
    test_encounter();test_trapped();test_existing_actor_encounter();
    printf("PASS: overworld map adapter (%d assertions, 5 scenarios)\n",checks);
    test_human_fixture_win();test_human_fixture_lose();test_human_fixture_rejects();
    test_existing_human_encounter();
    printf("PASS: Pokemon-free Fighter vs Goblin field round trip\n");
    test_ui_preview_cancel_and_confirm();test_ui_rejections_spend_nothing();
    test_ui_victory_through_menu();test_forecast();test_dice_animation();test_dice_evidence();test_active_dodge();test_battle_menu_resources();test_healing_potion();
    printf("PASS: tactical action menu preview, cancel and confirm\n");
    test_follower_battle_menu(false);test_follower_battle_menu(true);
    test_exact_follower_move_rows();
    test_turn_order_and_resource_rollover();
    test_ranged_move(VINE_WHIP, false);
    test_ranged_move(VINE_WHIP, true);
    test_ranged_move(THUNDERBOLT, true);
    test_deferred_melee(TACKLE);
    test_deferred_melee(QUICK_ATTACK);
    printf("PASS: follower command pay/cancel/reselect and separate movement/action budgets\n");
    return 0;
}
