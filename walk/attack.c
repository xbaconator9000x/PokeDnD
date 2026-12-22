#include <mgba/core/core.h>
#include <mgba/gba/core.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
static color_t lcd[240*160];
static const char *names[]={"bandit","goblin","orc","skeleton","cultist","hobgoblin","frost_orc","revenant"};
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
        if(c->busRead32(c,pos)==((17u<<16)|19u))ready++;
        else ready=0;
        if(ready>1100)break;
    }
    assert(ready>180);
    unsigned witness=strtoul(argv[4],NULL,16);
    assert(witness);
    for(int f=0;f<260;f++){
        c->setKeys(c,f<3?32:f>=24 && f<27?1:0);
        c->runFrame(c);
    }
    void *state=malloc(c->stateSize(c));
    assert(state && c->saveState(c,state));
    FILE *log=fopen("evidence/attacks.csv","w");
    assert(log);
    fprintf(log,"skin,frame,hand,hit,returned,impact\n");
    for(int i=0;i<16;i++){
        if(i) assert(c->loadState(c,state));
        c->busWrite8(c,skin,i);
        char path[64];
        snprintf(path,sizeof path,"%s%s.rgb",names[i&7],i>=8?"-impact":"");
        FILE *out=fopen(path,"wb");
        assert(out);
        for(int f=-12;f<156;f++){
            unsigned key=f>=6&&f<9 ? 64 : (f>=21&&f<24)||(f>=39&&f<42)||(f>=63&&f<66) ? 1:0;
            c->setKeys(c,key);
            c->runFrame(c);
            if(f<0 || f%3)continue;
            unsigned w=c->busRead32(c,witness);
            fprintf(log,"%s,%d,%u,%u,%u,%u\n",path,f,(w>>1)&1,w&1,(w>>7)&1,(w>>2)&1);
            assert(fwrite(lcd,sizeof lcd,1,out)==1);
        }
        fclose(out);
        fflush(log);
    }
    fclose(log);
    free(state);
    c->deinit(c);
}
