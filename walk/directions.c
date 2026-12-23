#include <mgba/core/core.h>
#include <mgba/gba/core.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
static color_t lcd[240*160];
static const char *names[]={"rig_bandit","rig_goblin","rig_orc","rig_skeleton","rig_cultist","rig_hobgoblin","rig_frost_orc","rig_revenant"};
int main(int argc,char **argv){
    assert(argc==4 && sizeof(color_t)==4);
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
    void *state=malloc(c->stateSize(c));
    assert(state && c->saveState(c,state));
    FILE *log=fopen("evidence/positions.csv","w");
    assert(log);
    fprintf(log,"skin,frame,x,y\n");
    for(int i=0;i<8;i++){
        if(i) assert(c->loadState(c,state));
        c->busWrite8(c,skin,i);
        char path[64];
        snprintf(path,sizeof path,"%s.rgb",names[i]);
        FILE *out=fopen(path,"wb");
        assert(out);
        unsigned keys[]={32,64,16,128,16};
        unsigned first=c->busRead32(c,pos),moved=0;
        for(int f=-12;f<270;f++){
            c->setKeys(c,f>=0 && f%54<(f<54?48:f>=216?16:32) ? keys[f/54]:0);
            c->runFrame(c);
            if(f<0 || f%3)continue;
            unsigned xy=c->busRead32(c,pos);
            moved|=xy!=first;
            fprintf(log,"%s,%d,%u,%u\n",names[i],f,(xy>>16)-7,(xy&65535)-7);
            assert(fwrite(lcd,sizeof lcd,1,out)==1);
        }
        fclose(out);
        fflush(log);
        fprintf(stderr,"walk %s moved=%u skin=%d\n",names[i],moved,c->busRead8(c,skin));
    }
    fclose(log);
    free(state);
    c->deinit(c);
}
