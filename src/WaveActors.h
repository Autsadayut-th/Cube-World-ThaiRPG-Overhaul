#pragma once
// Game-thread only. Host owns Creature objects after AddCreature. No permanent
// SpawnPoint or save records, no cached native pointers across ticks.
typedef struct {
    void *(*alloc)(size_t);
    BYTE *(*ctor)(BYTE*,int64_t*);
    WingFactory appearance;
    float (*maxHp)(BYTE*);
    void *(*add)(BYTE*,BYTE*);
    HsRemoveFn remove;
    LongVec3 *(*position)(void*,LongVec3*,int,int);
} WaveApi;
typedef struct {
    unsigned serial;
    int wave,seed,n;
    uint64_t ids[4];
} WaveRoster;
static WaveRoster waveRoster;
static int waveSpawns=1;
static uint64_t waveId;
static int waveOwned(const WaveRoster *r,uint64_t id){
    for(int i=0;i<r->n;i++)if(id && r->ids[i]==id)return 1;
    return 0;
}
static int waveSolo(BYTE *host,uint64_t localId){
    CreatureList *list=(CreatureList*)(host+HS_WORLD_CREATURES);
    if(localId==UINT64_MAX || !list->head || !list->size || list->size>8192)return 0;
    CreatureListNode *node=list->head->next;
    int found=0;
    for(size_t i=0;i<list->size;i++,node=node->next){
        if(!node || node==list->head || !node->val)return 0;
        BYTE *c=node->val;
        if(c[0x60]==PLAYER){
            if(*(uint64_t*)(c+8)!=localId)return 0;
            found++;
        }
    }
    return node==list->head && found==1;
}
static void waveClear(BYTE *host,WaveRoster *r,const WaveApi *api){
    CreatureList *list=(CreatureList*)(host+HS_WORLD_CREATURES);
    if(r->n && r->seed==*(int*)(host+0x220) && list->head && list->size<=8192){
        CreatureListNode *node=list->head->next;
        size_t left=list->size;
        while(node && node!=list->head && left--){
            BYTE *c=node->val;node=node->next;
            if(c && c[0x60]==HOSTILE && waveOwned(r,*(uint64_t*)(c+8)))api->remove(host,c);
        }
    }
    *r=(WaveRoster){0};
    waveEliteSet(0,0);waveEliteSet(1,0);
}
static BYTE *waveZone(BYTE *host,int x,int y){
    MiniZoneNode *head=*(MiniZoneNode**)(host+HS_WORLD_ZONE_HEAD);
    size_t n=*(size_t*)(host+0x470);
    if(!head || !n || n>65536)return NULL;
    for(MiniZoneNode *z=head->next;z && z!=head && n--;z=z->next){
        if(z->x!=(x>>6) || z->y!=(y>>6))continue;
        BYTE *zone=z->zone;
        if(zone && *(BYTE**)(zone+8)==host && *(int*)(zone+16)==z->x && *(int*)(zone+20)==z->y &&
           !zoneHasFriendlyNpc(zone))return zone;
        break;
    }
    return NULL;
}
static int waveGround(BYTE *host,Trial43 t,int index,int64_t playerZ,const WaveApi *api,LongVec3 *out){
    static const int offsets[8][2]={{12,6},{-12,6},{-8,-12},{8,-12},{18,0},{-18,0},{0,18},{0,-18}};
    for(int i=index;i<8;i+=4){
        int x=t.x+offsets[i][0],y=t.y+offsets[i][1];
        BYTE *z=waveZone(host,x,y);
        if(!z)continue;
        LongVec3 v={0},side={0};
        api->position(z,&v,x&63,y&63);
        api->position(z,&side,(x&63)^1,y&63);
        if(v.z<=2LL*65536 || fabs((double)v.z-playerZ)>14.*65536 ||
           fabs((double)v.z-side.z)>2.*65536 ||
           fabs(v.x/65536.-x)>2 || fabs(v.y/65536.-y)>2)continue;
        *out=v;return 1;
    }
    return 0;
}
static int waveHasId(BYTE *host,uint64_t id){
    CreatureList *list=(CreatureList*)(host+HS_WORLD_CREATURES);
    size_t left=list->size;
    for(CreatureListNode *it=list->head->next;it && it!=list->head && left--;it=it->next)
        if(it->val && *(uint64_t*)(it->val+8)==id)return 1;
    return 0;
}
static int waveSpawn(BYTE *host,WaveRoster *r,Trial43 t,int64_t z,const WaveApi *api){
    LongVec3 pos[4];
    int count=lwGoal(t)-t.count;
    if((t.kind!=LW_ARENA && t.kind!=LW_PORTAL) || count<1 || count>4)return 0;
    for(int i=0;i<count;i++)if(!waveGround(host,t,i,z,api,&pos[i]))return 0;
    if(!waveId)waveId=0x4300000000000000ULL | (GetTickCount64()<<12);
    for(int i=0;i<count;i++){
        int64_t id=(int64_t)++waveId;
        if(waveHasId(host,id))break;
        BYTE *mem=api->alloc(0x15F8); // CWSDK73 Creature::Create
        if(!mem)break;
        BYTE *c=api->ctor(mem,&id);
        if(!c)break;
        memcpy(c+0x10,&pos[i],sizeof(LongVec3));
        c[0x60]=HOSTILE;
        *(int*)(c+0x64)=t.wave==3?46:t.kind==LW_PORTAL?14+i%2:4+i%2;
        *(unsigned*)(c+0x144)=t.wave==1?2:t.wave==2?4:5;
        api->appearance((int*)(c+0x64),c+0x78,NULL,0);
        if(t.wave==3)*(unsigned*)(c+0x80)|=BOSS;
        if(t.wave==2)waveEliteSet(i,id);
        float hp=api->maxHp(c);
        *(float*)(c+0x180)=isfinite(hp) && hp>0?hp:100.f;
        api->add(host,c);
        if(!waveHasId(host,id))break;
        r->ids[r->n++]=id;
    }
    if(r->n!=count){waveClear(host,r,api);return 0;}
    return 1;
}
static void waveTick(BYTE *game,BYTE *p){
    if(!waveSpawns || !g_isGameExe || !g_gameBase || !game || retouch || g_wsHotSwapBusy)return;
    AcquireSRWLockShared(&lock);
    Trial43 t=lw.trial;
    if(!p || !lwAvailable() || t.kind==LW_RAID || GetTickCount64()>=t.end)t=(Trial43){0};
    ReleaseSRWLockShared(&lock);
    if(!t.kind && !waveRoster.serial)return;
    if(wsIsMultiplayerClient(game)){
        // The old host is gone. Do not use its IDs against another session.
        waveRoster=(WaveRoster){0};
        waveEliteSet(0,0);waveEliteSet(1,0);
        return;
    }
    BYTE *host=hsHostWorld(game);
    WaveApi api={(void*(*)(size_t))(g_gameBase+0x392BAC),(BYTE*(*)(BYTE*,int64_t*))(g_gameBase+0x4CE80),
        (WingFactory)(g_gameBase+0x53E80),(float(*)(BYTE*))(g_gameBase+0x5FAC0),
        (void*(*)(BYTE*,BYTE*))(g_gameBase+0x29D0D0),(HsRemoveFn)(g_gameBase+HS_RVA_REMOVE_CREATURE),
        (LongVec3*(*)(void*,LongVec3*,int,int))(g_gameBase+0x31C0E0)};
    if(t.serial==waveRoster.serial && t.wave==waveRoster.wave)return;
    if(t.kind && (opened || chatActive || game[0x668]))return;
    // Match hsLockWorld order, never wait on the host worker or hold State lock.
    CRITICAL_SECTION *mesh=(CRITICAL_SECTION*)(host+HS_WORLD_MESH_CS);
    CRITICAL_SECTION *zones=(CRITICAL_SECTION*)(host+HS_WORLD_ZONES_CS);
    CRITICAL_SECTION *cs=(CRITICAL_SECTION*)(host+HS_WORLD_CS2);
    if(!TryEnterCriticalSection(mesh))return;
    if(!TryEnterCriticalSection(zones)){LeaveCriticalSection(mesh);return;}
    if(!TryEnterCriticalSection(cs)){LeaveCriticalSection(zones);LeaveCriticalSection(mesh);return;}
    if(waveRoster.serial)waveClear(host,&waveRoster,&api);
    int result=-1;
    if(t.kind && waveSolo(host,*(uint64_t*)(p+8))){
        int seed=*(int*)(host+0x220);
        waveRoster.seed=seed;
        result=waveSpawn(host,&waveRoster,t,*(int64_t*)(p+0x20),&api);
        waveRoster.serial=t.serial;waveRoster.wave=t.wave;
    }
    if(t.kind && result<0){
        // Do not retry every tick in a shared or unsynchronised world.
        waveRoster.serial=t.serial;waveRoster.wave=t.wave;
    }
    LeaveCriticalSection(cs);LeaveCriticalSection(zones);LeaveCriticalSection(mesh);
    if(t.kind && result<0)lwSay(L"ไม่พบโลกส่วนตัวที่พร้อม • ใช้ศัตรูในพื้นที่แทน");
    if(result>=0){
        report("living event type",t.kind);
        report("living event wave",t.wave);
        report("living wave spawned",waveRoster.n);
        if(!result)lwSay(L"สร้างเวฟไม่ได้ • ล่าศัตรูในเขตเดิม หรือเริ่มใหม่บนพื้นราบนอกเมือง");
    }
}
