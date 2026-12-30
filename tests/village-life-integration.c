#include "../src/LevelPoints.c"
#include <assert.h>
static _Alignas(16) BYTE hero[0x2000],npc[0x2000],before[0x2000],world[0x548],mgr[0x80];
static BYTE *sprites[2545];
static BYTE image[0x459400];
static void untouched(void){
    memcpy(before,npc,sizeof npc);
    assert(!vlDress(npc,hero));
    assert(!memcmp(npc,before,sizeof npc));
}
int main(int argc,char **argv){
    if(argc>=2){
        wchar_t root[MAX_PATH];
        assert(MultiByteToWideChar(CP_UTF8,0,argv[1],-1,root,MAX_PATH));
        assert(vlFilesReady(root)==(argc==2));
    }
    assert(!vlFilesReady(L"missing-village-test"));
    memcpy(image+0x458d80,"spike-chest1.cub",17);
    memcpy(image+0x459050,"fiber-hand1.cub",16);
    size_t pos=0x459060;
    for(int i=0;i<40;i++){
        strcpy((char*)image+pos,vlFiles[i].name);
        pos=(pos+strlen(vlFiles[i].name)+8)&~(size_t)7;
    }
    assert(vlLayout(image,sizeof image)&&!vlLayout(image,0));
    image[0x459060]='x';assert(!vlLayout(image,sizeof image));
    static const BYTE classes[]={132,133,134,135,129,130,128,157};
    assert(!vlSpritesReady(world));
    *(BYTE**)(world+0x70)=mgr;
    MsvcVec *v=(MsvcVec*)(mgr+16);
    v->first=(BYTE*)sprites;v->last=v->end=(BYTE*)(sprites+2545);
    for(int i=0;i<2545;i++)sprites[i]=(BYTE*)&sprites[i];
    assert(vlSpritesReady(world));
    sprites[2505]=sprites[2469];assert(!vlSpritesReady(world));sprites[2505]=(BYTE*)&sprites[2505];
    v->last-=8;assert(!vlSpritesReady(world));v->last+=8;
    CreatureListNode node={0},head={0};
    node.val=npc;head.next=head.prev=&node;node.next=node.prev=&head;
    CreatureList *list=(CreatureList*)(world+0x40);list->head=&head;list->size=1;
    *(uint64_t*)(hero+8)=1;*(uint64_t*)(hero+OFF_PET_ID)=3;
    *(uint64_t*)(npc+8)=2;*(float*)(npc+0x180)=1.f;
    npc[0x60]=NPC;npc[0x14c]=132;
    scanNearbyQuestNpcs(&state,world,hero);assert(!*(short*)(npc+0x90));
    vlEnabled=1;
    sprites[2544]=NULL;
    scanNearbyQuestNpcs(&state,world,hero);assert(!*(short*)(npc+0x90));
    sprites[2544]=(BYTE*)&sprites[2544];
    for(int r=0;r<8;r++){
        for(int k=0;k<9;k++){
            npc[0x60]=(BYTE)k;npc[0x14c]=classes[r];
            memset(npc+0x90,0,10);
            if(k!=NPC&&k!=NPC_INTERACT){untouched();continue;}
            memcpy(before,npc,sizeof npc);
            scanNearbyQuestNpcs(&state,world,hero);
            for(int i=0;i<5;i++)((short*)(before+0x90))[i]=2505+r*5+i;
            assert(!memcmp(npc,before,sizeof npc)&&state.npcFindClass==classes[r]);
            untouched();
        }
    }
    npc[0x60]=NPC;
    for(int c=0;c<256;c++)if(!memchr(classes,c,8)){npc[0x14c]=(BYTE)c;untouched();}
    npc[0x14c]=132;
    assert(!vlDress(npc,npc));
    for(int i=2469;i<=2504;i++){*(short*)(npc+0x9c)=i;untouched();}
    *(short*)(npc+0x9c)=0;
    npc[0x7a]=0x3d;npc[0x7b]=0xd6;untouched();npc[0x7a]=0;
    *(uint64_t*)(npc+8)=1;untouched();*(uint64_t*)(npc+8)=3;untouched();
    *(uint64_t*)(npc+8)=2;*(float*)(npc+0x180)=0;untouched();
    puts("PASS Village Life 8 roles, 40 slots, NPC scan, invalid assets, player/pet and Wild exclusions");
    return 0;
}
