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
} WaveApi;
typedef struct {
    unsigned serial;
    int wave,seed,n;
    uint64_t ids[4];
} WaveRoster;
static WaveRoster waveRoster;
enum { WAVE_OK, WAVE_NO_ZONE, WAVE_UNSAFE, WAVE_ALLOC, WAVE_ADD, WAVE_ID, WAVE_NOT_SOLO };
static int waveFailure;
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
    waveFailure=WAVE_NO_ZONE;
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
// Use the same loaded Field columns as the minimap. Build XY in integer
// block coordinates: converting large world coordinates via float loses blocks.
static int waveFloor(BYTE *zone,int x,int y,int *height){
    BYTE water=0;
    BYTE *field=zone+0x518+(x*64+y)*0x58;
    if(!miniSurface(field,height,&water) || water || *height<2 || *height>32767)return 0;
    return 1;
}
static int waveGround(BYTE *host,Trial43 t,int count,int64_t playerZ,LongVec3 *pos){
    static const int dirs[][2]={{2,1},{-2,1},{-1,-2},{1,-2},{2,0},{-2,0},{0,2},{0,-2},
                                {2,-1},{-2,-1},{1,2},{-1,2},{2,2},{-2,-2},{2,-2},{-2,2}};
    int found=0;
    for(int ring=0;ring<3;ring++)for(int k=0;k<16;k++){
        int i=(k+5*t.attempts)%16,step=6+ring*3;
        int64_t bx=(int64_t)t.x+dirs[i][0]*step,by=(int64_t)t.y+dirs[i][1]*step;
        if(bx<INT_MIN || bx>INT_MAX || by<INT_MIN || by>INT_MAX)continue;
        BYTE *zone=waveZone(host,(int)bx,(int)by);
        if(!zone)continue;
        waveFailure=WAVE_UNSAFE;
        int x=bx&63,y=by&63,h,hx,hy;
        if(!waveFloor(zone,x,y,&h) || !waveFloor(zone,x^1,y,&hx) || !waveFloor(zone,x,y^1,&hy) ||
           abs(h-hx)>2 || abs(h-hy)>2)continue;
        int64_t z=(h+1)*65536LL;
        if(fabs((double)z-playerZ)>14.*65536)continue;
        pos[found++]=(LongVec3){bx*65536+32768,by*65536+32768,z};
        if(found==count){waveFailure=WAVE_OK;return 1;}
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
    if(!waveGround(host,t,count,z,pos))return 0;
    if(!waveId)waveId=0x4300000000000000ULL | (GetTickCount64()<<12);
    for(int i=0;i<count;i++){
        int64_t id=(int64_t)++waveId;
        if(waveHasId(host,id)){waveFailure=WAVE_ID;break;}
        BYTE *mem=api->alloc(0x15F8); // CWSDK73 Creature::Create
        if(!mem){waveFailure=WAVE_ALLOC;break;}
        BYTE *c=api->ctor(mem,&id);
        if(!c){waveFailure=WAVE_ALLOC;break;}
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
        if(!waveHasId(host,id)){waveFailure=WAVE_ADD;break;}
        r->ids[r->n++]=id;
    }
    if(r->n!=count){waveClear(host,r,api);return 0;}
    return 1;
}
// Commit the timer only after the host accepted the complete roster.
// A cancellation or world transition during allocation must never revive a trial.
static int waveFinish(Trial43 t,int result,ULONGLONG now){
    if(!lwAvailable() || lw.trial.serial!=t.serial || lw.trial.wave!=t.wave || lw.trial.end)return 0;
    if(result>0){
        lw.trial.x=t.x;lw.trial.y=t.y;
        lw.trial.end=now+300000;lw.trial.retryAt=0;
        return 1;
    }
    if(result<0 || ++lw.trial.attempts>=4){
        lwStop(now);
        lwSay(result<0?L"ยกเลิกกิจกรรม • ต้องอยู่ในโลกส่วนตัว":
                       L"ยกเลิกกิจกรรม • ย้ายไปพื้นราบนอกเมืองแล้วลองใหม่");
    }else{
        lw.trial.retryAt=now+1500;
        if(lw.trial.attempts==1)lwSay(L"กำลังหาจุดเกิดใหม่ • ยังไม่จับเวลา");
    }
    return 0;
}
static int waveWaiting(Trial43 t,ULONGLONG now,int blocked){
    return t.kind && (blocked || now<t.retryAt || t.end!=0);
}
static void waveRetryCenter(Trial43 *t,int px,int py){
    if(t->kind==LW_PORTAL && t->attempts){t->x=px;t->y=py;}
}
static void waveTick(BYTE *game,BYTE *p){
    if(!g_isGameExe || !g_gameBase || !game || retouch || g_wsHotSwapBusy)return;
    AcquireSRWLockShared(&lock);
    Trial43 t=lw.trial;
    ULONGLONG now=GetTickCount64();
    if(!p || !lwAvailable() || (t.end && now>=t.end))t=(Trial43){0};
    int px=lw.px,py=lw.py;
    ReleaseSRWLockShared(&lock);
    if(!t.kind && !waveRoster.serial)return;
    int blocked=t.kind && !t.end && (opened || chatActive || game[0x668] || gameWindowOpenExceptMapOverlay(game,1));
    if(t.kind && (!waveSpawns || t.kind==LW_RAID)){
        if(!t.end){
            AcquireSRWLockExclusive(&lock);
            if(lw.trial.serial==t.serial)lwReadyNatural(now,blocked);
            ReleaseSRWLockExclusive(&lock);
        }
        if(!waveRoster.serial)return;
        t=(Trial43){0};
    }
    if(wsIsMultiplayerClient(game)){
        // The old host is gone. Do not use its IDs against another session.
        waveRoster=(WaveRoster){0};
        waveEliteSet(0,0);waveEliteSet(1,0);
        return;
    }
    BYTE *host=hsHostWorld(game);
    WaveApi api={(void*(*)(size_t))(g_gameBase+0x392BAC),(BYTE*(*)(BYTE*,int64_t*))(g_gameBase+0x4CE80),
        (WingFactory)(g_gameBase+0x53E80),(float(*)(BYTE*))(g_gameBase+0x5FAC0),
        (void*(*)(BYTE*,BYTE*))(g_gameBase+0x29D0D0),(HsRemoveFn)(g_gameBase+HS_RVA_REMOVE_CREATURE)};
    if(t.serial==waveRoster.serial && t.wave==waveRoster.wave)return;
    if(waveWaiting(t,now,blocked))return;
    // Match hsLockWorld order, never wait on the host worker or hold State lock.
    CRITICAL_SECTION *mesh=(CRITICAL_SECTION*)(host+HS_WORLD_MESH_CS);
    CRITICAL_SECTION *zones=(CRITICAL_SECTION*)(host+HS_WORLD_ZONES_CS);
    CRITICAL_SECTION *cs=(CRITICAL_SECTION*)(host+HS_WORLD_CS2);
    if(!TryEnterCriticalSection(mesh))return;
    if(!TryEnterCriticalSection(zones)){LeaveCriticalSection(mesh);return;}
    if(!TryEnterCriticalSection(cs)){LeaveCriticalSection(zones);LeaveCriticalSection(mesh);return;}
    if(waveRoster.serial)waveClear(host,&waveRoster,&api);
    int result=-1;
    waveFailure=WAVE_NOT_SOLO;
    if(t.kind && waveSolo(host,*(uint64_t*)(p+8))){
        int seed=*(int*)(host+0x220);
        waveRoster.seed=seed;
        // Retry near the player if the original camp was unsuitable.
        waveRetryCenter(&t,px,py);
        result=waveSpawn(host,&waveRoster,t,*(int64_t*)(p+0x20),&api);
        if(result){waveRoster.serial=t.serial;waveRoster.wave=t.wave;}
    }
    LeaveCriticalSection(cs);LeaveCriticalSection(zones);LeaveCriticalSection(mesh);
    if(!t.kind)return;
    AcquireSRWLockExclusive(&lock);
    int accepted=waveFinish(t,result,GetTickCount64());
    ReleaseSRWLockExclusive(&lock);
    report("living event type",t.kind);
    report("living event wave",t.wave);
    report("living wave attempt",t.attempts+1);
    if(result<=0)report("living wave failure (1 zone 2 terrain 3 alloc 4 add 5 id 6 solo)",waveFailure);
    report("living wave spawned",waveRoster.n);
    if(result>0 && !accepted)report("living wave stale",1); // cleared next tick
}
