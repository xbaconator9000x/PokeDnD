#include "d20_field.h"
#include <assert.h>
#include <stdio.h>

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
int main(void)
{
    test_world_projection();test_boundaries_and_fail_closed();
    test_encounter();test_trapped();test_existing_actor_encounter();
    printf("PASS: overworld map adapter (%d assertions, 5 scenarios)\n",checks);
    test_human_fixture_win();test_human_fixture_lose();test_human_fixture_rejects();
    test_existing_human_encounter();
    printf("PASS: Pokemon-free Fighter vs Goblin field round trip\n");
    return 0;
}
