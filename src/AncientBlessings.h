#pragma once
// Session-only. No native list nodes are retained across ticks or freed by the mod.
enum { AN_POWER=0x21, AN_MANA=0x22, AN_SPIRIT=0x13, AN_HEAT=0x1A,
       AN_COLD=0x1B, AN_PLAGUE=0x1C, AN_FROZEN=0x1D, AN_PRICE=50 };
typedef struct {
    int request,kind,hazard,charges,freeUse;
    ULONGLONG until,nextPulse,nextHazard;
    char world[64];
} AncientState;
static AncientState ancient;
static int *playerWallet(BYTE *p){return (int*)(p+0xAAC);}
static const struct {int id;const wchar_t *arg,*name;} blessings[]={
    {AN_POWER,L"power",L"พลังโบราณ"},{AN_MANA,L"mana",L"ดูดซับมานา"},
    {AN_SPIRIT,L"spirit",L"โลกวิญญาณ"},{AN_HEAT,L"heat",L"ต้านร้อน"},
    {AN_COLD,L"cold",L"ต้านหนาว"},{AN_PLAGUE,L"plague",L"ต้านพิษ"}
};
static int ancientHazard(int biome,unsigned difficulty){
    if(difficulty<DIFF_HARD || difficulty>=DIFF_COUNT)return 0;
    switch(biome){
        case BIOME_DESERT:case BIOME_FIRELANDS:return AN_HEAT;
        case BIOME_SNOWFOREST:case BIOME_SNOWLANDS:return AN_COLD;
        case BIOME_WETLANDS:return AN_PLAGUE;
        default:return 0;
    }
}
static int ancientHasBuff(BYTE *p,int id){
    const MsvcList *l=(const MsvcList*)(p+0x980);
    if((uintptr_t)l->head<0x10000ULL || l->size>65)return 0;
    BuffListNode *b=l->head->next;
    for(size_t i=0;i<l->size && b && b!=l->head;i++,b=b->next)
        if(b->type==id && b->timeRemaining>0)return 1;
    return 0;
}
static int ancientPulse(BYTE *p,int id,float ms){
    pulseNativeBuff(p,id,ms);
    return ancientHasBuff(p,id);
}
static void ancientReset(void){
    memset(&ancient,0,sizeof ancient);
    memcpy(ancient.world,g_activeWorldId,sizeof ancient.world);
}
static void ancientBoss(int boss){
    if(!boss || retouch || ancient.charges>=3)return;
    ancient.charges++;
    queueChat(L"[พรโบราณ] ได้รับพร 1 ครั้ง • พิมพ์ /shrine เพื่อเลือก",1.f,.8f,.35f);
}
static int ancientChat(const wchar_t *cmd){
    int shrine=!_wcsnicmp(cmd,L"/shrine",7);
    if((!shrine && _wcsnicmp(cmd,L"/elixir",7)) || (cmd[7] && cmd[7]!=L' '))return 0;
    if(retouch){queueChat(L"พรโบราณใช้ได้ในโหมด ThaiRPG เท่านั้น",1,.8f,.4f);return 1;}
    const wchar_t *arg=cmd+7;while(*arg==L' ')arg++;
    AcquireSRWLockExclusive(&lock);
    int pick=0;
    for(int i=0;i<6;i++)if(!_wcsicmp(arg,blessings[i].arg))pick=i+1;
    if(pick){
        ancient.request=pick;
        ancient.freeUse=shrine;
    }else{
        wchar_t msg[180];
        ULONGLONG now=GetTickCount64();
        swprintf(msg,180,L"[พร] %ls • เหลือ %u วิ • พรบอส %d/3 • น้ำยา 50 ทองที่ช่าง",
            ancient.kind?blessings[ancient.kind-1].name:L"ไม่มี",
            ancient.until>now?(unsigned)((ancient.until-now+999)/1000):0,ancient.charges);
        queueChat(msg,.46f,.8f,1.f);
        queueChat(L"/elixir หรือ /shrine ตามด้วย power, mana, spirit, heat, cold, plague",1,.8f,.4f);
    }
    ReleaseSRWLockExclusive(&lock);
    return 1;
}
typedef int (*AncientPulseFn)(BYTE*,int,float);
static void ancientTick(State *s,BYTE *p,ULONGLONG now,unsigned diff,int paused,AncientPulseFn pulse){
    AncientState *a=&ancient;
    if(!p || retouch || g_wgMpClientBypass || s->player!=p || !(*(float*)(p+0x180)>0) || strcmp(a->world,g_activeWorldId)){
        ancientReset();return;
    }
    if(a->kind && now>=a->until)a->kind=0;
    int pick=a->request;a->request=0;
    if(pick>0 && pick<=6){
        int *wallet=playerWallet(p);
        if(a->kind)queueChat(L"รอให้พรเดิมหมดก่อน",1,.8f,.4f);
        else if(a->freeUse?!a->charges:(!s->nearSmith || *wallet<AN_PRICE))
            queueChat(a->freeUse?L"ต้องปราบบอสเพื่อรับพร":L"ต้องอยู่ใกล้ช่างและมี 50 ทอง",1,.8f,.4f);
        else if(!pulse(p,blessings[pick-1].id,1000.f))
            queueChat(L"เปิดพรไม่สำเร็จ ยังไม่หักค่าใช้จ่าย",1,.8f,.4f);
        else{
            if(a->freeUse)a->charges--;
            else{*wallet-=AN_PRICE;s->gold=*wallet;}
            a->kind=pick;a->until=now+90000;a->nextPulse=now+500;
            wchar_t msg[100];swprintf(msg,100,L"[พรโบราณ] %ls 90 วินาที",blessings[pick-1].name);
            queueChat(msg,.46f,.8f,1);
        }
    }
    if(a->kind && now>=a->nextPulse){
        pulse(p,blessings[a->kind-1].id,(float)min(1000ULL,a->until-now));
        a->nextPulse=now+500;
    }
    int hazard=ancientHazard(s->curBiome,diff);
    if(hazard!=a->hazard){
        a->hazard=hazard;a->nextHazard=now+10000;
        if(hazard)queueChat(hazard==AN_HEAT?L"[อากาศ] ร้อนจัด • /elixir heat":
            hazard==AN_COLD?L"[อากาศ] หนาวจัด • /elixir cold":L"[อากาศ] พิษหนองบึง • /elixir plague",1,.75f,.3f);
    }
    if(!hazard)return;
    if(paused || s->nearSmith || ancientHasBuff(p,hazard)){
        a->nextHazard=now+10000;return;
    }
    if(now<a->nextHazard)return;
    a->nextHazard=now+10000;
    float *hp=(float*)(p+0x180);
    if(*hp>1.f && s->maxHP>0.f)*hp=fmaxf(1.f,*hp-s->maxHP*(float)diff*.02f);
    if(hazard==AN_COLD)pulse(p,AN_FROZEN,200.f*diff);
}
