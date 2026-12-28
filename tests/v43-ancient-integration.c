#include "../src/LevelPoints.c"
#include <assert.h>
static BuffListNode head,node;
static int last;
static int simulate(BYTE *p,int type,float ms){
    last=type;
    if(type!=AN_FROZEN){node.type=type;node.timeRemaining=ms;}
    return 1;
}
int main(void){
    static BYTE p[0x1600];state.player=p;state.maxHP=100;
    float *hp=(float*)(p+0x180);*hp=100;
    int *cash=(int*)(p+0xAAC);*cash=300;
    *(int*)(p+0xAA8)=123;
    MsvcList *buffs=(MsvcList*)(p+0x980);
    head.next=head.prev=&node;node.next=node.prev=&head;
    buffs->size=1;buffs->head=&head;
    for(int i=0;i<6;i++){
        ancientReset();state.nearSmith=1;
        wchar_t cmd[48];swprintf(cmd,48,L"/elixir %ls",blessings[i].arg);
        assert(ancientChat(cmd));ancientTick(&state,p,100,0,0,simulate);
        assert(ancient.kind==i+1 && last==blessings[i].id);
        ancientTick(&state,p,90100,0,0,simulate);assert(!ancient.kind);
    }
    assert(!*cash && *(int*)(p+0xAA8)==123);
    state.nearSmith=0;
    int biomes[]={BIOME_DESERT,BIOME_SNOWLANDS,BIOME_WETLANDS};
    for(int i=0;i<3;i++)for(unsigned diff=0;diff<=3;diff++){
        ancientReset();state.curBiome=biomes[i];node.timeRemaining=0;*hp=100;last=0;
        ancientTick(&state,p,10,diff,0,simulate);
        ancientTick(&state,p,10010,diff,0,simulate);
        assert(*hp==100-2*diff);
        assert((last==AN_FROZEN)==(i==1 && diff>0));
        node.type=AN_HEAT+i;node.timeRemaining=60000;
        ancientTick(&state,p,20010,diff,0,simulate);assert(*hp==100-2*diff);
        node.timeRemaining=0;*hp=2;
        ancientTick(&state,p,30010,diff,1,simulate);assert(*hp==2);
        ancientTick(&state,p,40010,diff,0,simulate);assert(*hp==(diff?1:2));
    }
    ancientReset();ancientBoss(1);assert(ancientChat(L"/shrine heat"));
    ancientTick(&state,p,1,1,0,ancientPulse);assert(ancient.charges==1 && !ancient.kind);
    ancientChat(L"/shrine heat");ancientTick(&state,p,2,1,0,simulate);
    assert(!ancient.charges && ancient.kind==4);
    strcpy(g_activeWorldId,"other");ancientTick(&state,p,3,1,0,simulate);assert(!ancient.kind);
    ancientBoss(1);*hp=0;ancientTick(&state,p,4,1,0,simulate);assert(!ancient.charges);
    puts("PASS 6 blessings, 3 hazards x 4 tiers, resistance, wallet, death and world reset");
}
