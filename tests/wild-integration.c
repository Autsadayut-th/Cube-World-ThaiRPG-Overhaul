#include "../src/LevelPoints.c"
#include <assert.h>
static _Alignas(16) BYTE spawns[2][0x950],creatures[2][0x2000],zoneTest[0x500],worldTest[0x800],playerTest[0x2000];
static int added,water,steep;
static void *make(size_t bytes){assert(bytes==0x950 && added<2);return spawns[added];}
static void *construct(void *s){memset(s,0,0x950);return s;}
static LongVec3 *loc(void *zone,LongVec3 *out,int x,int y){
    *out=(LongVec3){x*65536LL,y*65536LL,water?0:steep?x*65536LL:50*65536LL};
    return out;
}
static void appearance(int *race,void *p,void *unused,char ch){
    BYTE *a=p;*(short*)(a+0x18)=1000+*race;*(float*)(a+0x28)=1;
}
static void data(int a,int b,int l,int d,int e,char *f,char *g,void *h,void *i,int *j,void *k,void *m){
    assert(l>0 && l<=5);
}
static void add(void *z,void *ptr){
    BYTE *s=ptr,*c=creatures[added];memset(c,0,0x2000);
    memcpy(c+16,s,24);c[0x60]=s[0x1c];memcpy(c+0x64,s+0x20,4);
    memcpy(c+0x78,s+0x50,0xa0);*(float*)(c+0x180)=100;*(uint64_t*)(c+8)=++added;
}
int main(void){
    state.player=playerTest;
    WildFactory factory={make,construct,loc,appearance,data,add};
    wchar_t temp[MAX_PATH];GetTempPathW(MAX_PATH,temp);
    assert(GetTempFileNameW(temp,L"wpt",0,file));
    wcscpy(state.key,L"WildTest");
    *(uint64_t*)(playerTest+OFF_PET_ID)=2;
    playerTest[OFF_EQUIP_PET]=20;
    int counts[WILD_COUNT]={0},total=0;
    for(int x=-100;x<100;x++)for(int y=-100;y<100;y++){
        int i=wildPick(wgHash2D(x,y,1234));
        if(i>=0){counts[i]++;total++;}
    }
    assert(total>7900 && total<8900);
    CreatureListNode nodes[3]={0};
    for(int j=0;j<3;j++)nodes[j].next=&nodes[(j+1)%3];
    nodes[1].val=creatures[0];nodes[2].val=creatures[1];
    *(CreatureList*)(worldTest+0x40)=(CreatureList){nodes,2};
    for(int i=0;i<WILD_COUNT;i++){
        assert(counts[i]>750);
        int headId=wildParts[i].head,bodyId=wildParts[i].body;
        added=0;
        assert(wildPair(&factory,zoneTest,123,i,3)==2);
        BYTE *a=creatures[0],*b=creatures[1];
        assert(wildId(a)==-1 && wildId(b)==i && a[0x60]==b[0x60]);
        assert(b[0x60]==(wildTameable(i)?PASSIVE:HOSTILE));
        assert(*(short*)(a+0x90)!=*(short*)(b+0x90));
        assert(*(int64_t*)(b+16)-*(int64_t*)(a+16)==5*65536);
        float x=.4f,y=.4f;wildStat(a,&x,wildBreeds[i].stat);wildStat(b,&y,wildBreeds[i].stat);
        assert(x==.4f && y>x);
        scanNearbyMonsters(worldTest,playerTest,1,NULL);
        assert(wildNearby[i].seen && !wildNearby[i].tamed);
        assert(!a[0x958] && !strcmp((char*)b+0x958,wildToken[i]));
        assert(*(short*)(b+0x90)==headId && *(short*)(b+0x98)==bodyId);
        assert(*(short*)(b+0x94)==wildParts[i].hand && *(short*)(b+0x96)==wildParts[i].foot);
        assert(*(short*)(b+0x9a)==wildParts[i].tail && *(short*)(b+0x9c)==wildParts[i].shoulder);
        wchar_t token[16],label[96];swprintf(token,16,L"%hs",wildToken[i]);
        assert(wildLabel(token,wcslen(token),label,96)>0 && !wcscmp(label,wildBreeds[i].name));
        strcpy((char*)b+0x958,"Buddy");
        scanNearbyMonsters(worldTest,playerTest,1,NULL);assert(!strcmp((char*)b+0x958,"Buddy"));
        if(wildTameable(i)){
            playerTest[OFF_EQUIP_PET+4]=(BYTE)(10+i);
            b[0x60]=PET;memset(b+0x78,0,0xa0);
            inventoryCoversMap=1;
            for(int k=0;k<100;k++)scanNearbyMonsters(worldTest,playerTest,1,NULL);
            assert(!wildNearby[i].seen && !*(short*)(b+0x90));
            inventoryCoversMap=0;
            scanNearbyMonsters(worldTest,playerTest,1,NULL);
            assert(!wildNearby[i].seen && !wildRequestMoonCat());
            scanNearbyMonsters(worldTest,playerTest,1,NULL);
            assert(wildNearby[i].tamed && wildId(b)==i);
            memset(wildEncounters,0,sizeof wildEncounters);
            memset(&wildPetCache,0,sizeof wildPetCache);
            memset(b+0x78,0,0xa0);*(uint64_t*)(b+8)=20+i;
            *(uint64_t*)(playerTest+OFF_PET_ID)=20+i;
            playerTest[OFF_EQUIP_PET+4]=99;
            scanNearbyMonsters(worldTest,playerTest,1,NULL);assert(wildId(b)==-1);
            playerTest[OFF_EQUIP_PET+4]=(BYTE)(10+i);
            scanNearbyMonsters(worldTest,playerTest,1,NULL);
            wcscpy(state.key,L"Other");
            scanNearbyMonsters(worldTest,playerTest,1,NULL);assert(wildId(b)==-1);
            wcscpy(state.key,L"WildTest");
            // Simulate save/load changing uninitialized padding & unused spirit bytes in cube::Item
            playerTest[OFF_EQUIP_PET+1]=0xAA;
            playerTest[OFF_EQUIP_PET+2]=0x55;
            playerTest[OFF_EQUIP_PET+0x15]=0xCC;
            playerTest[OFF_EQUIP_PET+0x40]=0x77;
            playerTest[OFF_EQUIP_PET+0x9E]=0xEE;
            memset(&wildPetCache,0,sizeof wildPetCache);
            memset(b+0x78,0,0xa0);
            scanNearbyMonsters(worldTest,playerTest,1,NULL);
            assert(wildId(b)==i && *(short*)(b+0x90)==headId && *(short*)(b+0x98)==bodyId);
            assert(*(short*)(b+0x94)==wildParts[i].hand && *(short*)(b+0x96)==wildParts[i].foot);
            assert(*(short*)(b+0x9a)==wildParts[i].tail);
            assert(!strcmp((char*)b+0x958,"Buddy"));
            if(i==2){
                memset(b+0x78,0,0xa0);playerTest[OFF_EQUIP_PET+4]=77;
                scanNearbyMonsters(worldTest,playerTest,1,NULL);
                scanNearbyMonsters(worldTest,playerTest,1,NULL);
                assert(wildId(b)==-1 && wildRequestMoonCat());
                scanNearbyMonsters(worldTest,playerTest,1,NULL);
                assert(wildId(b)==2 && wildPetCache.breed==2 && !strcmp((char*)b+0x958,"Buddy"));
            }else if(i!=7)assert(!wildRequestMoonCat());
            *(uint64_t*)(playerTest+OFF_PET_ID)=2;
            assert(wildNearby[i].tamed && wildId(b)==i);
        }
        b[0x60]=NPC;assert(wildId(b)==-1);
        printf("id %d: %d zones, pair + radar + trait OK\n",i,counts[i]);
    }
    // Taming a wild breed while another pet is already equipped (lands in PetsTab[4]).
    {
        wildResetPets();
        memset(&wildPetCache,0,sizeof wildPetCache);
        memset(playerTest+OFF_EQUIP_PET,0,0xa0);
        playerTest[OFF_EQUIP_PET]=20;
        *(int*)(playerTest+OFF_EQUIP_PET+4)=19;
        *(unsigned*)(playerTest+OFF_EQUIP_PET+8)=0x11111111u;
        *(uint64_t*)(playerTest+OFF_PET_ID)=500;
        MsvcVec invTabs[6]={0};
        BYTE petStacks[4*0xA4];memset(petStacks,0,sizeof petStacks);
        invTabs[4].first=petStacks;invTabs[4].last=petStacks+sizeof petStacks;invTabs[4].end=invTabs[4].last;
        MsvcVec *tabsField=(MsvcVec*)(playerTest+0x9F0);
        tabsField->first=(BYTE*)invTabs;tabsField->last=(BYTE*)(invTabs+6);tabsField->end=tabsField->last;
        // Creature 0: equipped ordinary collie; Creature 1: nearby wild Moon Cat (id 2)
        BYTE *col=creatures[0],*mc=creatures[1];
        memset(col,0,0x2000);memset(mc,0,0x2000);
        col[0x60]=PET;*(int*)(col+0x64)=19;*(float*)(col+0x180)=100;*(uint64_t*)(col+8)=500;
        mc[0x60]=PASSIVE;*(int*)(mc+0x64)=30;*(float*)(mc+0x180)=100;*(uint64_t*)(mc+8)=600;
        *(int64_t*)(mc+16)=5*65536LL;
        wildStyle(mc+0x78,2);
        scanNearbyMonsters(worldTest,playerTest,1,NULL); // prime bag + record wild Moon Cat encounter
        // Moon Cat gets tamed into PetsTab slot 0 while Collie remains equipped
        mc[0x60]=NPC;*(float*)(mc+0x180)=0;
        *(int*)(petStacks+0)=1;
        petStacks[4+0]=20;
        *(int*)(petStacks+4+4)=30;
        *(unsigned*)(petStacks+4+8)=0x22222222u;
        scanNearbyMonsters(worldTest,playerTest,1,NULL);
        // Now equip the newly tamed cat from PetsTab with a brand-new creature entity & uid
        inventoryCoversMap=1;
        scanNearbyMonsters(worldTest,playerTest,1,NULL);
        memcpy(playerTest+OFF_EQUIP_PET,petStacks+4,0xa0);
        memset(col,0,0x2000);
        col[0x60]=PET;*(int*)(col+0x64)=30;*(float*)(col+0x180)=100;*(uint64_t*)(col+8)=777;
        *(uint64_t*)(playerTest+OFF_PET_ID)=777;
        inventoryCoversMap=0;
        scanNearbyMonsters(worldTest,playerTest,1,NULL);
        scanNearbyMonsters(worldTest,playerTest,1,NULL);
        assert(wildId(col)==2 && *(short*)(col+0x90)==wildParts[2].head && *(short*)(col+0x9a)==wildParts[2].tail);
        // Ordinary cat tamed with no wild encounter must NOT be tagged
        *(int*)(petStacks+0xA4)=1;
        petStacks[0xA4+4+0]=20;
        *(int*)(petStacks+0xA4+4+4)=30;
        *(unsigned*)(petStacks+0xA4+4+8)=0x33333333u;
        scanNearbyMonsters(worldTest,playerTest,1,NULL);
        inventoryCoversMap=1;scanNearbyMonsters(worldTest,playerTest,1,NULL);
        memcpy(playerTest+OFF_EQUIP_PET,petStacks+0xA4+4,0xa0);
        memset(col,0,0x2000);
        col[0x60]=PET;*(int*)(col+0x64)=30;*(float*)(col+0x180)=100;*(uint64_t*)(col+8)=888;
        *(uint64_t*)(playerTest+OFF_PET_ID)=888;
        inventoryCoversMap=0;
        scanNearbyMonsters(worldTest,playerTest,1,NULL);
        scanNearbyMonsters(worldTest,playerTest,1,NULL);
        assert(wildId(col)==-1);
        memset(playerTest+0x9F0,0,sizeof(MsvcVec));
        puts("PASS bag-tame & ordinary pet isolation");
    }
    // Rapid swaps: never mutate a departing pet, an empty slot, or an unrelated pet.
    BYTE *pet=creatures[1];
    pet[0x60]=PET;
    state.key[0]=0;
    for(unsigned i=0;i<5000;i++){
        int breed=(int[]){0,1,2,6,7,8}[i%6];
        *(int*)(pet+0x64)=wildBreeds[breed].race;
        *(uint64_t*)(pet+8)=i+100;
        memset(pet+0x78,0,0xa0);
        strcpy((char*)pet+0x958,wildToken[breed]);
        inventoryCoversMap=1;
        assert(wildPetIdentity(playerTest,pet,-1,0)==-1);
        *(uint64_t*)(playerTest+OFF_PET_ID)=i+100;
        inventoryCoversMap=0;
        assert(wildPetIdentity(playerTest,pet,-1,0)==-1 && !*(short*)(pet+0x90));
        assert(wildPetIdentity(playerTest,pet,-1,0)==breed && wildId(pet)==breed);
        assert(*(short*)(pet+0x96)==wildParts[breed].foot);
    }
    puts("PASS 5000 pet transitions");
    assert(DeleteFileW(file));
    water=1;assert(!wildPair(&factory,zoneTest,123,0,1));
    water=0;steep=1;assert(!wildPair(&factory,zoneTest,123,0,1));
    _Alignas(8) BYTE head[64]={0},node[64]={0};
    *(BYTE**)(zoneTest+0x460)=head;*(BYTE**)(head+8)=node;*(BYTE**)(node+0x28)=spawns[1];
    int has=0;assert(countMarkedZoneSpawns(zoneTest,&has)==0 && has);
    printf("PASS %d/40000 zones, wet/steep rejection, separate pair marker\n",total);
}
