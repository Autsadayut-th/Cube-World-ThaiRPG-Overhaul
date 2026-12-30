#pragma once
// Only the local equipped pet can create or use a persistent binding.
// Keep the game item and the player's chosen pet name untouched.
typedef struct {
    const BYTE *player,*entity;
    uint64_t uid,seen,scanSeq;
    int breed,dist;
} WildEncounter;
static WildEncounter wildEncounters[32];
static unsigned wildCursor;
static uint64_t wildScanSeq;
static struct {
    wchar_t character[80],key[64];
    int breed;
} wildPetCache;

// Ignore transient entity/item combinations during a swap.
typedef struct {
    const BYTE *player,*entity;
    uint64_t uid,hash,last;
    int race,stable,repair;
} WildActiveState;
static WildActiveState wildActive;

static uint64_t wildBagHashes[128];
static unsigned wildBagCount;
static int wildBagReady,wildHadInvOpen;

static void wildMarkInventoryOpen(void){
    wildActive.stable=wildActive.repair=0;
    wildActive.entity=NULL;
    wildHadInvOpen=1;
}
static void wildResetPets(void){
    memset(&wildActive,0,sizeof wildActive);
    memset(wildEncounters,0,sizeof wildEncounters);
    memset(wildBagHashes,0,sizeof wildBagHashes);
    wildBagCount=0;
    wildBagReady=0;
    wildHadInvOpen=0;
}
static uint64_t wildHashBytes(uint64_t h,const BYTE *p,size_t n){
    for(size_t i=0;i<n;i++)h=(h^p[i])*1099511628211ULL;
    return h;
}
static uint64_t wildPetLegacyHash(const BYTE *item){
    return wildHashBytes(14695981039346656037ULL,item,0xa0);
}
// Hash only serialized cube::Item fields so uninitialized padding or unused
// spirit slots never change a pet's identity across save/load or bag swaps.
static uint64_t wildPetItemHash(const BYTE *item){
    uint64_t h=14695981039346656037ULL;
    h=wildHashBytes(h,item+0x00,1);  // category
    h=wildHashBytes(h,item+0x04,16); // id, modifier, region.x, region.y
    h=wildHashBytes(h,item+0x14,1);  // rarity
    h=wildHashBytes(h,item+0x18,4);  // formula_category
    h=wildHashBytes(h,item+0x1c,1);  // material
    unsigned ns=(unsigned)item[0x9d];
    if(ns>32u)ns=32u;
    BYTE nsb=(BYTE)ns;
    h=wildHashBytes(h,&nsb,1);
    if(ns)h=wildHashBytes(h,item+0x1d,ns*4u);
    return h;
}
static int wildBagContains(uint64_t hash){
    for(unsigned i=0;i<wildBagCount;i++)
        if(wildBagHashes[i]==hash)return 1;
    return 0;
}
static int wildSavePetBinding(int race,uint64_t hash,int breed){
    if(!state.key[0] || !file[0] || breed<0 || breed>=WILD_COUNT || wildBreeds[breed].race!=race)return 0;
    wchar_t key[64],value[8];
    swprintf(key,64,L"WildPet_%d_%016llx",race,(unsigned long long)hash);
    swprintf(value,8,L"%d",breed+1);
    if(!WritePrivateProfileStringW(state.key,key,value,file))return 0;
    if(!wcscmp(wildPetCache.character,state.key) && !wcscmp(wildPetCache.key,key))
        wildPetCache.breed=breed;
    return 1;
}
static int wildRequestMoonCat(void){
    if(!wildActive.stable || wildActive.race!=30 || wildActive.player!=state.player ||
       GetTickCount64()-wildActive.last>1500)return 0;
    wildActive.repair=1;
    return 1;
}
static int wildPetIdentity(BYTE *p,BYTE *c,int id,int dist){
    const uint64_t uid=*(uint64_t*)(c+8);
    if(!uid)return c[0x60]==PET?-1:id;
    if(c[0x60]!=PET){
        if(id<0 || !wildTameable(id))return id;
        WildEncounter *slot=NULL;
        for(unsigned n=0;n<32;n++)
            if(wildEncounters[n].entity==c){slot=&wildEncounters[n];break;}
        if(!slot)slot=&wildEncounters[wildCursor++%32];
        *slot=(WildEncounter){p,c,uid,GetTickCount64(),wildScanSeq,id,dist};
        return id;
    }
    if(uid!=*(uint64_t*)(p+OFF_PET_ID))return -1;
    int race=*(int*)(c+0x64);
    const BYTE *item=p+OFF_EQUIP_PET;
    if(item[0]!=20 || inventoryCoversMap)return -1;
    uint64_t hash=wildPetItemHash(item);
    uint64_t legacyHash=wildPetLegacyHash(item);
    uint64_t now=GetTickCount64();
    if(race!=19 && race!=25 && race!=30){
        wildActive.stable=wildActive.repair=0;
        wildActive.entity=NULL;
        return -1;
    }
    if(wildActive.entity!=c || wildActive.uid!=uid || wildActive.player!=p ||
       wildActive.hash!=hash || wildActive.race!=race || now-wildActive.last>1500){
        wildActive=(WildActiveState){p,c,uid,hash,now,race,0,0};
        report("pet switch race",race);
        report("pet equipped category",item[0]);
        reportHex("pet identity hash",hash);
        return -1;
    }
    wildActive.last=now;
    int justStabilized=!wildActive.stable;
    if(justStabilized)report("pet reins in specials",p4HasSpecialItem(p,24,3));
    wildActive.stable=1;
    int repair=wildActive.repair && race==30;
    wildActive.repair=0;
    if(repair)id=2;
    if(id<0){
        for(int i=0;i<WILD_COUNT;i++){
            if(wildBreeds[i].race!=race)continue;
            int head=wildParts[i].head,body=wildParts[i].body;
            if(!memcmp(c+0x958,wildToken[i],strlen(wildToken[i])+1) ||
               (head && body && *(short*)(c+0x90)==head && *(short*)(c+0x98)==body)){
                id=i;break;
            }
        }
        for(unsigned n=0;n<32;n++){
            WildEncounter *e=wildEncounters+n;
            if(e->player==p && e->entity==c && e->uid==uid && wildBreeds[e->breed].race==race &&
               now-e->seen<15000){id=e->breed;break;}
        }
    }
    if(state.key[0] && file[0] && item[0]){
        // Match the equipped pet item's canonical fields rather than every pet of this race.
        wchar_t key[64];
        swprintf(key,64,L"WildPet_%d_%016llx",race,(unsigned long long)hash);
        if(wcscmp(wildPetCache.character,state.key)||wcscmp(wildPetCache.key,key)){
            wcscpy(wildPetCache.character,state.key);
            wcscpy(wildPetCache.key,key);
            int loaded=(int)GetPrivateProfileIntW(state.key,key,0,file)-1;
            if(loaded<0 && legacyHash!=hash){
                wchar_t oldKey[64];
                swprintf(oldKey,64,L"WildPet_%d_%016llx",race,(unsigned long long)legacyHash);
                int oldLoaded=(int)GetPrivateProfileIntW(state.key,oldKey,0,file)-1;
                if(oldLoaded>=0 && oldLoaded<WILD_COUNT && wildBreeds[oldLoaded].race==race){
                    loaded=oldLoaded;
                    wchar_t value[8];swprintf(value,8,L"%d",loaded+1);
                    WritePrivateProfileStringW(state.key,key,value,file);
                }
            }
            wildPetCache.breed=loaded;
        }
        int saved=wildPetCache.breed;
        if(id<0 && saved>=0 && saved<WILD_COUNT && wildBreeds[saved].race==race){
            id=saved;
            if(justStabilized)report("wild pet restored from ini",id);
        }
        if(id>=0 && wildPetCache.breed!=id){
            wchar_t value[8];swprintf(value,8,L"%d",id+1);
            if(WritePrivateProfileStringW(state.key,key,value,file)){
                wildPetCache.breed=id;
                report("wild pet saved to ini",id);
            }
        }
    }
    if(repair){
        int saved=state.key[0] && file[0] && item[0] && wildPetCache.breed==2;
        queueChat(saved?L"[สัตว์เลี้ยง] คืนโมเดลแมวเงาจันทร์และบันทึกแล้ว":L"[สัตว์เลี้ยง] คืนโมเดลชั่วคราว บันทึกไม่ได้",.5f,1.f,.8f);
        report("moon cat restored saved",saved);
    }
    if(id>=0){
        if(inventoryCoversMap || c[0x60]!=PET || *(uint64_t*)(p+OFF_PET_ID)!=uid ||
           *(uint64_t*)(c+8)!=uid || *(int*)(c+0x64)!=wildBreeds[id].race)return -1;
        if(wildId(c)!=id)wildStyle(c+0x78,id);
        else wildModels(c+0x78,id);
    }
    return id;
}

// Read-only PetsTab watcher: if the player tames a wild breed while another pet
// is already equipped, Cube World places the new pet item in inventory_tabs[4].
// Bind its canonical hash immediately while the vanished wild breed is known.
static void wildScanPetsBag(const BYTE *p){
    if(!p || !wildEnabled || retouch || g_wgMpClientBypass)return;
    if(inventoryCoversMap){wildHadInvOpen=1;return;}
    uint64_t curHashes[128];
    int curRaces[128];
    unsigned curCount=0;
    __try {
        const BYTE *eq=p+OFF_EQUIP_PET;
        if(eq[0]==20 && curCount<128){
            curHashes[curCount]=wildPetItemHash(eq);
            curRaces[curCount]=*(const int*)(eq+4);
            curCount++;
        }
        const MsvcVec *tabs=(const MsvcVec*)(p+0x9F0);
        if(tabs->first && tabs->last>tabs->first){
            size_t tabBytes=(size_t)(tabs->last-tabs->first);
            if(tabBytes%sizeof(MsvcVec)==0){
                size_t tabCount=tabBytes/sizeof(MsvcVec);
                if(tabCount>=5 && tabCount<=16){
                    const MsvcVec *pets=(const MsvcVec*)(tabs->first+4*sizeof(MsvcVec));
                    if(pets->first && pets->last>pets->first){
                        size_t sb=(size_t)(pets->last-pets->first);
                        if(sb%0xA4==0){
                            size_t sc=sb/0xA4;
                            if(sc>256)sc=256;
                            for(size_t k=0;k<sc && curCount<128;k++){
                                const BYTE *st=pets->first+k*0xA4;
                                if(*(const int*)st<=0 || st[4]!=20)continue;
                                curHashes[curCount]=wildPetItemHash(st+4);
                                curRaces[curCount]=*(const int*)(st+8);
                                curCount++;
                            }
                        }
                    }
                }
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return;}
    if(!wildBagReady || wildHadInvOpen){
        memcpy(wildBagHashes,curHashes,curCount*sizeof(uint64_t));
        wildBagCount=curCount;
        wildBagReady=1;
        wildHadInvOpen=0;
        return;
    }
    uint64_t now=GetTickCount64();
    for(unsigned i=0;i<curCount;i++){
        int race=curRaces[i];
        if(race!=19 && race!=25 && race!=30)continue;
        if(wildBagContains(curHashes[i]))continue;
        int bestIdx=-1,bestDist=999999;
        for(unsigned n=0;n<32;n++){
            WildEncounter *e=wildEncounters+n;
            if(e->player!=p || !e->seen || e->scanSeq==wildScanSeq)continue;
            if(wildBreeds[e->breed].race!=race || now-e->seen>3000 || e->dist>20)continue;
            if(e->dist<bestDist){bestDist=e->dist;bestIdx=(int)n;}
        }
        if(bestIdx>=0){
            int breed=wildEncounters[bestIdx].breed;
            if(wildSavePetBinding(race,curHashes[i],breed)){
                report("wild pet tamed bag id",breed);
                wildEncounters[bestIdx].seen=0;
            }
        }
    }
    memcpy(wildBagHashes,curHashes,curCount*sizeof(uint64_t));
    wildBagCount=curCount;
}
