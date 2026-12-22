#include <mgba/core/core.h>
#include <mgba/gba/core.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
static color_t lcd[240*160];
static const char *names[]={"goblin_spearman","goblin_archer","kobold","bandit","orc_warrior","hobgoblin","bugbear","ogre","grey_wolf","dire_wolf","brown_bear","wild_boar","giant_rat","giant_bat","giant_spider","giant_snake","skeleton_swordsman","skeleton_archer","zombie","ghoul","white_ghost","black_shadow","wraith","mummy","vampire","lich","death_knight","banshee","animated_armour","flying_sword","chest_mimic","gelatinous_cube","giant_scorpion","giant_centipede","giant_toad","giant_crab","crocodile","shark","giant_octopus","giant_eagle","panther","sabre_tooth_tiger","elk","raven","gnoll","lizardfolk","harpy","forest_dryad","red_dragon","blue_dragon","green_dragon","black_dragon","wyvern","griffon","hippogriff","manticore","minotaur","troll","cyclops","stone_golem","fire_elemental","water_elemental","earth_elemental","air_elemental","rig_bandit","rig_goblin","rig_orc","rig_skeleton","rig_cultist","rig_hobgoblin","rig_frost_orc","rig_revenant"};
int main(int argc,char **argv){
    assert(argc==5 && sizeof(color_t)==4);
    unsigned skin=strtoul(argv[2],NULL,16), pos=strtoul(argv[3],NULL,16);
    assert(skin>=0x02000000 && skin<0x02040000 && pos>=0x02000000 && pos<0x02040000);
    struct mCore *c=GBACoreCreate();
    assert(c && c->init(c));
    mCoreInitConfig(c,NULL);
    c->setVideoBuffer(c,lcd,240);
    assert(mCoreLoadFile(c,argv[1]));
    c->reset(c);
    int ready=0;
    for(int f=0;f<7000;f++){
        c->setKeys(c,ready ? ((ready<670 && ready%60<5)?2:0) : ((f>=3100 && f%90<4)?4:0));
        c->runFrame(c);
        if(c->busRead32(c,pos)==((17u<<16)|17u))ready++;
        else ready=0;
        if(ready>1100)break;
    }
    assert(ready>180);
    unsigned witness=strtoul(argv[4],NULL,16);
    assert(witness);
    void *state=malloc(c->stateSize(c));
    assert(state && c->saveState(c,state));
    FILE *log=fopen("evidence/attacks.csv","w");
    assert(log);
    fprintf(log,"skin,frame,attack,hit,returned,impact,walk_mask,x,y\n");
    for(int i=0;i<144;i++){
        if(i) assert(c->loadState(c,state));
        c->busWrite8(c,skin,i);
        char path[64];
        snprintf(path,sizeof path,"%s%s.rgb",names[i%72],i>=72?"-impact":"");
        FILE *out=fopen(path,"wb");
        assert(out);
        for(int t=-12;t<384;t++){
            int f=t-258;
            unsigned approach=t>=6 && t<43 ? 128 : t>=58 && t<61 ? 1:0;
            unsigned key=f>=6&&f<9 ? 64 : (f>=21&&f<24)||(f>=39&&f<42)||(f>=63&&f<66) ? 1:0;
            c->setKeys(c,f<0?approach:key);
            c->runFrame(c);
            if(t<0 || t%3 || (t>=57 && f<0))continue;
            unsigned w=c->busRead32(c,witness);
            unsigned xy=c->busRead32(c,pos);
            fprintf(log,"%s,%d,%u,%u,%u,%u,%u,%u,%u\n",path,t,(w>>1)&1,w&1,(w>>7)&1,(w>>2)&1,(w>>4)&3,(xy>>16)-7,(xy&65535)-7);
            assert(fwrite(lcd,sizeof lcd,1,out)==1);
        }
        fclose(out);
        fflush(log);
    }
    fclose(log);
    free(state);
    c->deinit(c);
}
