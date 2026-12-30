#pragma once
// ============================================================
// Phase 1: Region Unlock + Town Blacksmith NPC Proximity Scanner
// ============================================================
typedef struct { BYTE *first,*last,*end; } MsvcVec;
typedef struct CreatureListNode {
    struct CreatureListNode *next,*prev;
    BYTE *val;
} CreatureListNode;
typedef struct {
    CreatureListNode *head;
    size_t size;
} CreatureList;

#include "../ItemRarity.h"
#include "Pillar3.h"

static void reportI(const char *label,int val);
static unsigned syncItemRegion(BYTE *item,int rx,int ry){
    if(!item || item[0]==0)return 0;
    int *ix=(int*)(item+0x0C), *iy=(int*)(item+0x10);
    if(*ix==rx && *iy==ry)return 0;
    *ix=rx;*iy=ry;
    return 1;
}

static unsigned syncRegionUnlock(State *s,BYTE *p){
    if(retouch || !p)return 0;
    int rx=0,ry=0;
    int64_t px=0,py=0;
    const int64_t DOTS_PER_REGION=4096LL*65536LL;
    __try { rx=*(int*)(p+0x150); ry=*(int*)(p+0x154); px=*(int64_t*)(p+0x10); py=*(int64_t*)(p+0x18); }
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    // Inventory follows Creature.current_region, independent of the RPG grid.
    const int bagX=rx,bagY=ry;
    if(px!=0 || py!=0){
        // Derive region directly from authoritative dot coordinates so a stale player+0x150/0x154
        // on freshly created/loaded characters can never save home=(0,0) or trigger bogus Ring 50!
        rx=wsFloorDivI64(px,DOTS_PER_REGION);
        ry=wsFloorDivI64(py,DOTS_PER_REGION);
    }
    if(g_activeCellId>0u){
        int ox=0, oy=0;
        wsCellOriginRegion(g_activeCellId,&ox,&oy);
        if(!s->hasHome || s->homeX!=ox || s->homeY!=oy){
            s->hasHome=1; s->homeX=ox; s->homeY=oy;
            saveHomeRegion(s);
        }
    }else if(!s->hasHome && (rx!=0 || ry!=0)){
        if(wsPosInWorldCell(0u,(int64_t)rx*DOTS_PER_REGION,(int64_t)ry*DOTS_PER_REGION)){
            s->hasHome=1;s->homeX=rx;s->homeY=ry;
            saveHomeRegion(s);
        }
    }
    if(s->hasHome){
        InterlockedExchange(&g_wgHomeX,(LONG)s->homeX);
        InterlockedExchange(&g_wgHomeY,(LONG)s->homeY);
        InterlockedExchange(&g_wgHomeValid,1);
    }
    if(g_activeCellId>0u && !wsPosInWorldCell(g_activeCellId,(int64_t)rx*DOTS_PER_REGION,(int64_t)ry*DOTS_PER_REGION)){
        // Transient pre-teleport frame before player enters target cell: keep Ring 0 and avoid false alerts
        s->zoneRing=0u;
        return 0;
    }
    unsigned prevRing=s->zoneRing;
    s->zoneRing=s->hasHome?calcZoneRing(rx,ry,s->homeX,s->homeY):0u;
    ULONGLONG now=GetTickCount64();
    int regionChanged=(!s->hasRegion || rx!=s->regX || ry!=s->regY);
    int bagChanged=regionUnlock && (!s->inventorySynced || s->inventoryX!=bagX || s->inventoryY!=bagY);
    if(!regionChanged && !bagChanged && now<s->lastRegionSync)return 0;
    int wasInRegion=s->hasRegion;
    s->hasRegion=1;s->regX=rx;s->regY=ry;s->lastRegionSync=now+250;

    unsigned synced=0;
    if(!regionUnlock)s->inventorySynced=0;
    if(regionUnlock){
        if(bagChanged){
            reportI("inventory native X",bagX);reportI("inventory native Y",bagY);
            s->inventoryX=bagX;s->inventoryY=bagY;s->inventorySynced=1;
        }
        __try {
            for(int slot=1;slot<=9;slot++)synced+=syncItemRegion(p+0x278+slot*0xA0,bagX,bagY);
            synced+=syncItemRegion(p+0x1D8,bagX,bagY);
            MsvcVec *tabs=(MsvcVec*)(p+0x9F0);
            if(tabs->first && tabs->last > tabs->first){
                size_t tabBytes=(size_t)(tabs->last - tabs->first);
                size_t tabCount=tabBytes/sizeof(MsvcVec);
                if(tabBytes%sizeof(MsvcVec)==0 && tabCount>=1 && tabCount<=16){
                    for(size_t t=0;t<tabCount && t<2;t++){
                        MsvcVec *tv=(MsvcVec*)(tabs->first + t*sizeof(MsvcVec));
                        if(!tv->first || tv->last<=tv->first)continue;
                        size_t sb=(size_t)(tv->last - tv->first);
                        if(sb%0xA4!=0)continue;
                        size_t sc=sb/0xA4;
                        if(sc>4096)sc=4096;
                        for(size_t k=0;k<sc;k++){
                            BYTE *stack=tv->first + k*0xA4;
                            if(*(int*)stack>0)synced+=syncItemRegion(stack+4,bagX,bagY);
                        }
                    }
                }
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }

    static volatile LONG loggedOnce;
    if(synced && !InterlockedExchange(&loggedOnce,1))report("region unlock synced items",synced);
    if(regionChanged && wasInRegion){
        unsigned r=s->zoneRing;
        wchar_t msg[200];
        if(mCfg.enableZones){
            swprintf(msg,200,L"[โซน %u] เข้าสู่ \"%ls\" (แนะนำ Lv.%u–%u • EXP x%.1f • ทอง +%u%%)",
                     r,zoneTitle(r),zoneRecMin(r),zoneRecMax(r),zoneExpPct(r)/100.0,zoneGoldPct(r)>100?zoneGoldPct(r)-100:0);
            queueChat(msg,0.55f,0.95f,0.75f);
            if(s->level<zoneRecMin(r)){
                swprintf(msg,200,L"[คำเตือน!] เขตนี้แนะนำเลเวล %u ขึ้นไป (คุณเลเวล %u) มอนสเตอร์จะโหดมาก ระวังตัวด้วย!",zoneRecMin(r),s->level);
                queueChat(msg,1.0f,0.40f,0.40f);
            }
        }else if(regionUnlock){
            queueChat(L"[ThaiRPG] เข้าสู่ภูมิภาคใหม่ — อาวุธ ชุดเกราะ และพาหนะทั้งหมดพร้อมใช้งานเต็มพลัง!",0.55f,0.95f,0.75f);
        }
        (void)prevRing;
    }
    return synced;
}

static int calcCompassDir(int64_t dx,int64_t dy){
    // Cube World: +X = East, -X = West, +Y = North, -Y = South
    int64_t ax=dx<0?-dx:dx, ay=dy<0?-dy:dy;
    if(ax==0 && ay==0)return 0;
    if(ax*100 > ay*241)return dx>0?2:6; // E : W
    if(ay*100 > ax*241)return dy>0?0:4; // N : S
    if(dx>0)return dy>0?1:3;            // NE : SE
    return dy>0?7:5;                    // NW : SW
}
static const wchar_t *compassLabelTh(int dir){
    static const wchar_t *n[8]={
        L"เหนือ (N)",L"ตะวันออกเฉียงเหนือ (NE)",L"ตะวันออก (E)",L"ตะวันออกเฉียงใต้ (SE)",
        L"ใต้ (S)",L"ตะวันตกเฉียงใต้ (SW)",L"ตะวันตก (W)",L"ตะวันตกเฉียงเหนือ (NW)"
    };
    return n[dir&7];
}
static const wchar_t *compassShort(int dir){
    static const wchar_t *s[8]={L"N",L"NE",L"E",L"SE",L"S",L"SW",L"W",L"NW"};
    return s[dir&7];
}
static int isqrt64(uint64_t v){
    if(v==0)return 0;
    uint64_t r=v, x=(v+1)>>1;
    while(x<r){r=x;x=(x+v/x)>>1;}
    return (int)r;
}

typedef struct {int seen,dist,dir,tamed;} WildSight;
static WildSight wildNearby[WILD_COUNT];
static volatile LONG inventoryCoversMap;
#include "WildPets.h"
#include "VillageLife.h"
#include "BeastEvolution.h"
#include "LegendaryForge.h"
static void wildScan(BYTE *p,BYTE *c,int64_t dx,int64_t dy,unsigned *ordinary,unsigned *special){
    if(!wildEnabled || g_wgMpClientBypass || retouch)return;
    int kind=c[0x60];
    if(kind!=PET && kind!=PASSIVE && kind!=HOSTILE)return;
    if(!( *(float*)(c+0x180)>0.f))return;
    if(kind==PET && inventoryCoversMap){
        wildMarkInventoryOpen();
        return;
    }
    int dist=isqrt64((dx*dx+dy*dy)>>32);
    int id=wildPetIdentity(p,c,wildId(c),dist);
    if(id<0){
        for(int j=0;j<WILD_COUNT;j++)
            if(kind!=PET && *(int*)(c+0x64)==wildBreeds[j].race)*ordinary|=1u<<j;
        return;
    }
    // Apply to tagged creatures from earlier saves too. Never rename a named pet.
    if(kind!=PET)wildModels(c+0x78,id);
    char *name=(char*)c+0x958;
    if(kind!=PET && !name[0])memcpy(name,wildToken[id],strlen(wildToken[id])+1);
    if(kind!=PET)*special|=1u<<id;
    WildSight *s=wildNearby+id;
    if(!s->seen || dist<s->dist)*s=(WildSight){1,dist,calcCompassDir(dx,dy),kind==PET};
    static LONG logged[2][WILD_COUNT];
    if(!InterlockedExchange(&logged[kind==PET][id],1))
        report(kind==PET?"wild tagged pet id":"wild living breed id",id);
}
static void wildShow(int id,WildSight sight){
    const WildBreed *b=wildBreeds+id;
    wchar_t msg[190];
    swprintf(msg,190,L"[%ls] %ls • %ls %d บล็อก • %ls",
        sight.tamed?L"สัตว์เลี้ยง":wildTameable(id)?L"จับได้":L"ศัตรู",b->name,
        compassShort(sight.dir),sight.dist,b->trait);
    queueChat(msg,wildTameable(id)?.48f:1.f,wildTameable(id)?1.f:.69f,.82f);
}
static void wildFinish(unsigned ordinary,unsigned special){
    static unsigned confirmed;
    static uint64_t last[WILD_COUNT];
    uint64_t now=GetTickCount64();
    for(int i=0;i<WILD_COUNT;i++){
        if((ordinary & special & ~confirmed) & (1u<<i)){
            report("wild coexist living id",i);
            confirmed|=1u<<i;
        }
        WildSight s=wildNearby[i];
        if(s.seen && !s.tamed && s.dist<=45 && (!last[i] || now-last[i]>120000)){
            wildShow(i,s);last[i]=now;
        }
    }
}
static void scanNearbyMonsters(BYTE *world,BYTE *p,unsigned ring,RadarState *outRadar){
    BYTE *moonPet=NULL;
    unsigned ordinary=0,special=0;
    wildScanSeq++;
    memset(wildNearby,0,sizeof wildNearby);
    if(outRadar)memset(outRadar,0,sizeof *outRadar);
    if(!world || !p)return;
    __try {
        int64_t px=*(int64_t*)(p+0x10), py=*(int64_t*)(p+0x18);
        CreatureList *cl=(CreatureList*)(world+0x40);
        if(!cl->head || cl->size==0 || cl->size>8192)return;
        CreatureListNode *cur=cl->head->next;
        const int64_t maxScan=85LL*65536LL;
        const int64_t bossRange=70LL*65536LL;
        int bestBossDist=999999, bestMythDist=999999;
        for(size_t i=0;i<cl->size && i<1024 && cur && cur!=cl->head;i++,cur=cur->next){
            BYTE *c=cur->val;
            if(!c || c==p)continue;
            if(wsCheckNpc && (c[0x60]==NPC || c[0x60]==NPC_INTERACT) && *(float*)(c+0x180)>0 &&
               InterlockedExchange(&wsCheckNpc,0))report("world travel living NPC",1);
            int64_t sdx=*(int64_t*)(c+0x10)-px, sdy=*(int64_t*)(c+0x18)-py;
            int64_t dx=sdx<0?-sdx:sdx, dy=sdy<0?-sdy:sdy;
            if(dx>maxScan || dy>maxScan)continue;
            if(dx*dx+dy*dy<=maxScan*maxScan)wildScan(p,c,sdx,sdy,&ordinary,&special);
            if(beastEnabled && c[0x60]==PET && c==wildActive.entity &&
               dx*dx+dy*dy<=maxScan*maxScan)moonPet=c;
            if(c[0x60]!=HOSTILE)continue;
            float *hpPtr=(float*)(c+0x180);
            if(!(*hpPtr>0.0f))continue;

            if(!lw.camp){lw.camp=1;lw.cx=lwBlock(c,0x10);lw.cy=lwBlock(c,0x18);}
            if(wsCheckMob && InterlockedExchange(&wsCheckMob,0))
                report("world travel nearby living hostile",1);
            MobInfo mi=classifyMonster(c,ring);
            int distBlk=isqrt64((uint64_t)(dx>>16)*(uint64_t)(dx>>16)+(uint64_t)(dy>>16)*(uint64_t)(dy>>16));
            if(mi.isBoss){
                float maxHP=lookupMobMaxHP(mi.id,1);
                if(mCfg.enableBossEnrage && dx<=55LL*65536LL && dy<=55LL*65536LL){
                    if(maxHP>0.0f && maxHP<1e9f && *hpPtr>0.0f && *hpPtr<1e9f && *hpPtr >= maxHP*0.95f && isBossEnraged(mi.id)){
                        clearBossEnraged(mi.id);
                        titanScaleRestore(c,mi.id);
                    }else if(maxHP>0.0f && maxHP<1e9f && *hpPtr>0.0f && *hpPtr<1e9f && *hpPtr < maxHP*(mCfg.bossEnrageHpPct*0.01f)){
                        titanScaleApply(c,mi.id,TITAN_STAGE_ENRAGE);
                        if(markBossEnraged(mi.id)){
                            floatLabel(c,RGB(255,113,76),L"บอสคลั่ง!");
                            addNativeBuff(c,BUFF_WAR_FRENZY,30000.0f);
                            queueSound(SFX_BOSS_ROAR);
                            wchar_t msg[190];
                            swprintf(msg,190,L"[คำเตือน!] บอสเข้าสู่โหมดคลั่ง! (โจมตี +%u%%, ความเร็ว +%u%%, คริ +%u%%)",
                                     mCfg.bossEnrageAtkPct,mCfg.bossEnrageHastePct,mCfg.bossEnrageCritPct);
                            queueChat(msg,1.0f,0.32f,0.32f);
                            report("boss enraged",(unsigned)(mi.id&0xFFFFFFFFu));
                        }else{
                            addNativeBuff(c,BUFF_WAR_FRENZY,15000.0f);
                        }
                    }
                }
                if(outRadar && dx<=bossRange && dy<=bossRange && distBlk<bestBossDist){
                    bestBossDist=distBlk;
                    outRadar->hasBoss=1;
                    outRadar->bossId=mi.id;
                    outRadar->bossHP=*hpPtr;
                    outRadar->bossMaxHP=(maxHP>=*hpPtr && maxHP>0.0f)?maxHP:*hpPtr;
                    outRadar->bossFlags=*(const unsigned*)(c+0x80);
                    outRadar->bossEnraged=isBossEnraged(mi.id);
                    outRadar->bossDist=distBlk;
                    outRadar->bossDir=calcCompassDir(sdx,sdy);
                    memset(outRadar->bossName,0,sizeof outRadar->bossName);
                    for(int k=0;k<16;k++){
                        char ch=(char)c[0x958+k];
                        if(ch<32 || ch>126)break;
                        outRadar->bossName[k]=ch;
                    }
                }
            }else if(mCfg.enableAffixes && mi.tier==MOB_MYTHIC){
                if(dx<=55LL*65536LL && dy<=55LL*65536LL){
                    addNativeBuff(c,BUFF_FLAME_RUSH,15000.0f);
                    titanScaleApply(c,mi.id,TITAN_STAGE_MYTHIC);
                    if(markMythicAnnounced(mi.id)){
                        wchar_t msg[190];
                        swprintf(msg,190,L"[ศัตรูระดับตำนาน!] พบมอนสเตอร์ Mythic ห่าง %d บล็อก ทิศ %ls! (EXP x%.1f • +%u ทอง)",
                                 distBlk,compassShort(calcCompassDir(sdx,sdy)),mCfg.mythicExpPct/100.0,mCfg.mythicGoldBonus);
                        queueChat(msg,1.0f,0.72f,0.28f);
                    }
                }
                if(outRadar && distBlk<bestMythDist){
                    bestMythDist=distBlk;
                    float mMax=lookupMobMaxHP(mi.id,0);
                    outRadar->hasMythic=1;
                    outRadar->mythicId=mi.id;
                    outRadar->mythicHP=*hpPtr;
                    outRadar->mythicMaxHP=(mMax>=*hpPtr && mMax>0.0f)?mMax:*hpPtr;
                    outRadar->mythicDist=distBlk;
                    outRadar->mythicDir=calcCompassDir(sdx,sdy);
                }
            }else if(mCfg.enableAffixes && mi.tier==MOB_CHAMPION && dx<=55LL*65536LL && dy<=55LL*65536LL){
                addNativeBuff(c,affixAuraBuff(mi.affix),15000.0f);
                if(mi.affix==AFFIX_REGEN && mCfg.affixRegenPerSecPct){
                    float maxHP=lookupMobMaxHP(mi.id,0);
                    if(maxHP>0.0f && *hpPtr<maxHP){
                        float heal=maxHP*(mCfg.affixRegenPerSecPct*0.01f*0.25f);
                        *hpPtr=min(maxHP,*hpPtr+heal);
                    }
                }
            }
        }
        wildScanPetsBag(p);
        if(beastEnabled)beastObserve(p,moonPet);
        wildFinish(ordinary,special);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static unsigned findNearbyBlacksmith(BYTE *world,BYTE *p,BYTE *game){
    if(!world || !p)return 0;
    unsigned found=0;
    __try {
        // 1. Check active shopkeeper classType in cube::Game (+0x1EA0)
        if(game){
            unsigned shopCls=(unsigned)(*(int*)(game+0x1EA0));
            if(isSmithNpcClass(shopCls))return shopCls;
        }
        // 2. Scan World::creatures (std::list<Creature*> at world + 0x40) for nearby Town Blacksmith/Vendor NPCs
        int64_t px=*(int64_t*)(p+0x10), py=*(int64_t*)(p+0x18), pz=*(int64_t*)(p+0x20);
        CreatureList *cl=(CreatureList*)(world+0x40);
        if(!cl->head || cl->size==0 || cl->size>8192)return 0;
        CreatureListNode *cur=cl->head->next;
        const int64_t maxXY=14LL*65536LL, maxZ=10LL*65536LL;
        for(size_t i=0;i<cl->size && i<1024 && cur && cur!=cl->head;i++,cur=cur->next){
            BYTE *c=cur->val;
            if(!c || c==p)continue;
            BYTE kind=c[0x60];
            if(kind!=NPC && kind!=NPC_INTERACT)continue;
            unsigned ct=c[0x14c];
            if(!isSmithNpcClass(ct))continue;
            int64_t dx=*(int64_t*)(c+0x10)-px; if(dx<0)dx=-dx;
            int64_t dy=*(int64_t*)(c+0x18)-py; if(dy<0)dy=-dy;
            int64_t dz=*(int64_t*)(c+0x20)-pz; if(dz<0)dz=-dz;
            if(dx<=maxXY && dy<=maxXY && dz<=maxZ){found=ct;break;}
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return found;
}

static void scanNearbyQuestNpcs(State *s, BYTE *world, BYTE *p){
    if(!s) return;
    lw.nearTown=0;
    int townDistance=129;
    int dress=vlEnabled && vlSpritesReady(world);
    s->npcFindKind = 0;
    s->npcFindClass = 0;
    s->npcFindDist = 0;
    s->npcFindDir = 0;
    if(!world || !p) return;
    __try {
        int64_t px=*(int64_t*)(p+0x10), py=*(int64_t*)(p+0x18), pz=*(int64_t*)(p+0x20);
        CreatureList *cl=(CreatureList*)(world+0x40);
        if(!cl->head || cl->size==0 || cl->size>8192) return;
        CreatureListNode *cur=cl->head->next;
        const int64_t maxXY=280LL*65536LL, maxZ=80LL*65536LL;
        int bestDist=999999, bestKind=0, bestDir=0;
        unsigned bestClass=0;
        for(size_t i=0;i<cl->size && i<1024 && cur && cur!=cl->head;i++,cur=cur->next){
            BYTE *c=cur->val;
            if(!c || c==p) continue;
            unsigned kind=c[0x60];
            unsigned ct=c[0x14c];
            unsigned findKind=npcFindKindFrom(kind, ct);
            if(!findKind) continue;
            float hp=*(float*)(c+0x180);
            if(!(hp>0.0f)) continue;
            int64_t sdx=*(int64_t*)(c+0x10)-px, sdy=*(int64_t*)(c+0x18)-py, sdz=*(int64_t*)(c+0x20)-pz;
            int64_t dx=sdx<0?-sdx:sdx, dy=sdy<0?-sdy:sdy, dz=sdz<0?-sdz:sdz;
            if(dx>maxXY || dy>maxXY || dz>maxZ) continue;
            int distBlk=isqrt64((uint64_t)(dx>>16)*(uint64_t)(dx>>16)+(uint64_t)(dy>>16)*(uint64_t)(dy>>16));
            if(dress && findKind==2 && distBlk<=128)vlDress(c,p);
            if(findKind==2 && distBlk<townDistance){
                townDistance=distBlk;lw.nearTown=1;lw.tx=lwBlock(c,0x10);lw.ty=lwBlock(c,0x18);
            }
            if(distBlk<bestDist || (distBlk==bestDist && findKind==1 && bestKind!=1)){
                bestDist=distBlk;
                bestKind=(int)findKind;
                bestClass=ct;
                bestDir=calcCompassDir(sdx,sdy);
            }
        }
        if(bestKind){
            s->npcFindKind=(unsigned)bestKind;
            s->npcFindClass=bestClass;
            s->npcFindDist=bestDist;
            s->npcFindDir=bestDir;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){
        s->npcFindKind=0;
    }
}

static void formatNpcFindHud(wchar_t *out, size_t cap, const State *s){
    if(!out || cap<2) return;
    out[0]=0;
    if(!s || !s->npcFindKind) return;
    const wchar_t *who = (s->npcFindKind==2) ? townNpcTitle(s->npcFindClass) : L"ชาวบ้าน";
    if(s->npcFindDist<=8) swprintf(out, cap, L"%lsอยู่ใกล้ — เข้าไปคุยเพื่อรับเควส", who);
    else swprintf(out, cap, L"%ls ห่าง %d บล็อก ทิศ %ls", who, s->npcFindDist, compassShort(s->npcFindDir));
}

// ============================================================
// Pillar 1 Skill Engine + Active Class Skill Trigger (Game Tick Thread)
// ============================================================
#include "../SkillEngine.h"
static void triggerActiveSkill(State *s,BYTE *p){
    if(!s->player || !p)return;
    float hpNow=0.0f;
    __try { hpNow=*(float*)(p+0x180); } __except(EXCEPTION_EXECUTE_HANDLER){return;}
    if(!(hpNow>0.0f)){
        showSkillToast(s,L"ใช้สกิลปลุกพลังไม่ได้ตอนนี้",3,1.0f,0.45f,0.45f);
        return;
    }
    const wchar_t *ultName=activeSpecSkillName(s->cls,s->spec);
    ULONGLONG now=GetTickCount64();
    if(s->level<ACTIVE_UNLOCK_LEVEL){
        wchar_t msg[140];
        swprintf(msg,140,L"[%lc] สกิลปลุกพลัง (%ls) จะปลดล็อกเมื่อถึงเลเวล %u!",modernKey(2),ultName,ACTIVE_UNLOCK_LEVEL);
        showSkillToast(s,msg,2,1.0f,0.75f,0.45f);
        return;
    }
    if(now<s->activeReadyAt){
        unsigned rem=(unsigned)((s->activeReadyAt-now+999)/1000);
        wchar_t msg[120];
        swprintf(msg,120,L"[%lc] %ls กำลังคูลดาวน์อีก %u วินาที",modernKey(2),ultName,rem);
        showSkillToast(s,msg,2,0.75f,0.85f,1.0f);
        return;
    }
    unsigned durMs=activeSkillDurationMs(s->skills[4]);
    unsigned cdMs=activeSkillCooldownMs(s->skills[4]);
    if(clampSkillRune(s->skillRune)==SKILL_RUNE_OVERCHARGE){
        cdMs=(cdMs*85u+50u)/100u;
        if(cdMs<20000u)cdMs=20000u;
    }
    s->activeStartAt=now;
    s->activeUntil=now+durMs;
    s->activeReadyAt=now+cdMs;
    int buffId=BUFF_WAR_FRENZY;
    int auraId=BUFF_BULWARK;
    unsigned sfx=SFX_WAR_ACTIVE;
    unsigned sp=s->spec?1u:0u;
    __try {
        float *hpPtr=(float*)(p+0x180);
        float *mpPtr=(float*)(p+0x188);
        float *stPtr=(float*)(p+0x9A0);
        float *v=(float*)(p+0x34);
        float *a=(float*)(p+0x40);
        int moving=(a[0]*a[0]+a[1]*a[1]>0.01f);
        if(s->cls==CLS_WARRIOR){
            if(sp){
                buffId=BUFF_BULWARK; auraId=BUFF_REGENERATION; sfx=SFX_SHIELD_SLAM;
                if(s->maxHP>0 && *hpPtr>0)*hpPtr=min(s->maxHP,*hpPtr+s->maxHP*0.35f);
            }else{
                buffId=BUFF_WAR_FRENZY; auraId=BUFF_FLAME_RUSH; sfx=SFX_WAR_ACTIVE;
                if(s->maxHP>0 && *hpPtr>0)*hpPtr=min(s->maxHP,*hpPtr+s->maxHP*0.25f);
                if(moving){v[0]+=a[0]*20.0f;v[1]+=a[1]*20.0f;}
            }
        }else if(s->cls==CLS_RANGER){
            if(sp){
                buffId=BUFF_SWIFTNESS; auraId=BUFF_DODGE; sfx=SFX_RANGER_ACTIVE;
                *stPtr=1.0f;
                if(moving){v[0]+=a[0]*28.0f;v[1]+=a[1]*28.0f;}
            }else{
                buffId=BUFF_INSTANT_SHOOT; auraId=BUFF_SWIFTNESS; sfx=SFX_SALVO;
                *stPtr=1.0f;
                if(moving){v[0]+=a[0]*22.0f;v[1]+=a[1]*22.0f;}
            }
        }else if(s->cls==CLS_MAGE){
            if(sp){
                buffId=BUFF_MANA_SHIELD; auraId=BUFF_REGENERATION; sfx=SFX_WATER_SPLASH;
                *mpPtr=1.0f;
                if(s->maxHP>0 && *hpPtr>0)*hpPtr=min(s->maxHP,*hpPtr+s->maxHP*0.30f);
            }else{
                buffId=BUFF_ANCIENT_POWER; auraId=BUFF_INSTANT_FIRE; sfx=SFX_MAGE_ACTIVE;
                *mpPtr=1.0f;
            }
        }else if(s->cls==CLS_ROGUE){
            if(sp){
                buffId=BUFF_NINJUTSU; auraId=BUFF_SHADOW_CLONE; sfx=SFX_ROGUE_ACTIVE;
                *stPtr=1.0f;
                if(moving){v[0]+=a[0]*28.0f;v[1]+=a[1]*28.0f;}
            }else{
                buffId=BUFF_NINJUTSU; auraId=BUFF_CAMOUFLAGE; sfx=SFX_ROGUE_ACTIVE;
                *stPtr=1.0f;
                if(moving){v[0]+=a[0]*28.0f;v[1]+=a[1]*28.0f;}
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    addNativeBuff(p,buffId,(float)durMs);
    addNativeBuff(p,auraId,(float)durMs);
    if(awakenVisualsEnabled)pulseNativeBuff(p,BUFF_ANCIENT_POWER,(float)durMs);
    queueSound(sfx);
    wchar_t msg[160];
    swprintf(msg,160,L"[%lc] เปิดใช้สกิลปลุกพลัง: %ls! (%u วินาที • CD %u วิ)",modernKey(2),ultName,durMs/1000u,cdMs/1000u);
    showSkillToast(s,msg,1,1.0f,0.85f,0.32f);
    report("active skill triggered",s->cls);
}

static int g_vanillaUltWasDown;
static ULONGLONG g_vanillaUltCheckAt;
static int g_vanillaUltAbility;
static int g_xWasDown;

static void resetVanillaUltWatch(void){
    g_vanillaUltWasDown=0;
    g_vanillaUltCheckAt=0;
    g_vanillaUltAbility=0;
}

static void monitorVanillaUltimate(State *s,BYTE *game,BYTE *p){
    if(!s||!game||!p){resetVanillaUltWatch();return;}
    int down=0;
    __try{down=game[0x1A73]?1:0;}__except(EXCEPTION_EXECUTE_HANDLER){down=0;}
    unsigned spec=0,cls=s->cls;
    __try{spec=p[0x14d]?1u:0u;cls=p[0x14c]?p[0x14c]:s->cls;}__except(EXCEPTION_EXECUTE_HANDLER){}
    int ability=vanillaUltAbility(cls,spec);
    const wchar_t *name=vanillaUltName(cls,spec);
    ULONGLONG now=GetTickCount64();
    if(down && !g_vanillaUltWasDown){
        float cd=skillCooldownMs(p,ability);
        g_vanillaUltAbility=ability;
        wchar_t msg[96];
        if(cd>50.0f){
            unsigned rem=(unsigned)((cd+999.0f)/1000.0f);
            swprintf(msg,96,L"[R] %ls คูลดาวน์อีก %u วินาที",name,rem);
            showSkillToast(s,msg,2,0.75f,0.85f,1.0f);
            g_vanillaUltCheckAt=0;
            report("vanilla ultimate cooldown",rem);
        }else{
            swprintf(msg,96,L"[R] กดสกิลอัลติ: %ls",name);
            showSkillToast(s,msg,1,1.0f,0.88f,0.35f);
            g_vanillaUltCheckAt=now+90;
            report("vanilla ultimate pressed", (unsigned)ability);
        }
    }
    if(g_vanillaUltCheckAt && now>=g_vanillaUltCheckAt){
        float cd=skillCooldownMs(p,ability);
        BYTE action=0;
        float stun=0.0f,hp=0.0f;
        __try{action=p[0x68];stun=*(float*)(p+0x130);hp=*(float*)(p+0x180);}__except(EXCEPTION_EXECUTE_HANDLER){}
        wchar_t msg[96];
        if(cd>50.0f || action==(BYTE)g_vanillaUltAbility){
            swprintf(msg,96,L"[R] ใช้สกิลอัลติแล้ว: %ls",name);
            showSkillToast(s,msg,1,0.45f,0.95f,0.55f);
            report("vanilla ultimate used",(unsigned)g_vanillaUltAbility);
        }else if(!(hp>0.0f)){
            showSkillToast(s,L"[R] ใช้สกิลอัลติไม่ได้ตอนนี้",3,1.0f,0.45f,0.45f);
        }else if(stun>0.0f){
            showSkillToast(s,L"[R] ติดสถานะอยู่ ใช้สกิลอัลติไม่ได้",3,1.0f,0.55f,0.35f);
        }else if(action==0x32){
            showSkillToast(s,L"[R] กำลังทำท่าอื่น ใช้สกิลอัลติไม่ได้",3,1.0f,0.55f,0.35f);
        }else{
            swprintf(msg,96,L"[R] ใช้ %ls ไม่สำเร็จ",name);
            showSkillToast(s,msg,3,1.0f,0.55f,0.35f);
            report("vanilla ultimate failed",(unsigned)g_vanillaUltAbility);
        }
        g_vanillaUltCheckAt=0;
    }
    g_vanillaUltWasDown=down;
}

static void pollActiveSkillHotkey(void){
    if(!g_isGameExe || opened || chatActive){g_xWasDown=0;return;}
    if(owner && GetForegroundWindow()!=owner)return;
    int xDown=((GetAsyncKeyState(modernKey(2))&0x8000)!=0) && ((GetAsyncKeyState(VK_CONTROL)&0x8000)==0);
    if(xDown && !g_xWasDown)InterlockedExchange(&pendingActiveSkill,1);
    g_xWasDown=xDown;
}

static volatile LONG g_wsPendingMidGameOpen,g_wsNeedNoiseApply;
static ULONGLONG g_wsSafeLandUntil,g_wsLastPosSaveMs;
static float g_wsSafeLandHp;
static int g_wsWasDead,g_wsForceMpTest,g_wsHasLivePos;
static char g_wsDeathWorldId[64],g_wsLiveWorldId[64];
static wchar_t g_wsLiveCharKey[80];
static int64_t g_wsLiveX,g_wsLiveY,g_wsLiveZ;

// ============================================================
// Fair Chat Commands (OnChat vt[1] — Read-Only Stats, Quests, Help)
// ============================================================
static const wchar_t *nqActiveTitle(const State *s);
#include "HuntSession.h"
#include "SetPlanner.h"
#include "AdventurePlan.h"
#include "ChatGuide.h"
static volatile LONG showCooldownCue=1;
static int cooldownChat(const wchar_t *cmd){
    if(_wcsnicmp(cmd,L"/ready",6) || (cmd[6] && cmd[6]!=L' '))return 0;
    const wchar_t *arg=cmd+6;
    while(*arg==L' ')arg++;
    if(!_wcsicmp(arg,L"on"))InterlockedExchange(&showCooldownCue,1);
    else if(!_wcsicmp(arg,L"off"))InterlockedExchange(&showCooldownCue,0);
    else if(*arg){
        queueChat(L"[คูลดาวน์] ใช้ /ready on หรือ /ready off",1.f,.8f,.4f);
        return 1;
    }
    queueChat(showCooldownCue?L"[คูลดาวน์] เปิดสัญญาณ 3 วินาทีสุดท้าย • /ready off เพื่อปิด":
                              L"[คูลดาวน์] ปิดสัญญาณแล้ว • /ready on เพื่อเปิด",.55f,.95f,.85f);
    return 1;
}
static HuntSession huntSession;
static int huntCommand(const wchar_t *cmd){
    if(_wcsnicmp(cmd,L"/hunt",5) || (cmd[5] && cmd[5]!=L' '))return 0;
    const wchar_t *arg=cmd+5;
    while(*arg==L' ')arg++;
    if(retouch || (*arg && _wcsicmp(arg,L"reset"))){
        queueChat(L"[รอบล่า] ใช้ /hunt หรือ /hunt reset ในโหมด ThaiRPG",1.f,.8f,.4f);
        return 1;
    }
    AcquireSRWLockExclusive(&lock);
    uint64_t now=GetTickCount64();
    huntSync(&huntSession,state.player?state.key:NULL,g_activeWorldId,now);
    HuntSession h=huntSession;
    if(*arg && h.character[0]){
        huntSession=(HuntSession){0};
        huntSync(&huntSession,state.key,g_activeWorldId,now);
    }
    ReleaseSRWLockExclusive(&lock);
    if(!h.character[0]){
        queueChat(L"[รอบล่า] รอให้ตัวละครโหลดเสร็จก่อน",1.f,.8f,.4f);
        return 1;
    }
    uint64_t ms=now-h.start;
    wchar_t line[180];
    swprintf(line,180,L"[%ls %llu:%02llu] กำจัด %u • Elite ขึ้นไป %u • บอส %u • สัตว์เลี้ยงกำจัด %u • ตาย %u",
             *arg?L"จบรอบ":L"รอบล่า",ms/60000,ms/1000%60,h.kills,h.elite,h.boss,h.pet,h.deaths);
    queueChat(line,.55f,.92f,1.f);
    swprintf(line,180,L"[ล่า] %llu EXP • เฉลี่ย %.1f EXP/นาที • %ls",h.exp,huntRate(&h,ms),
             *arg?L"เริ่มรอบใหม่แล้ว":L"/hunt reset เริ่มรอบใหม่");
    queueChat(line,1.f,.88f,.42f);
    return 1;
}
static int miniHandleChat(const wchar_t *cmd);
static int nqTrackCommand(const wchar_t *cmd);
static int warpChat(const wchar_t *cmd);
static void warpTick(BYTE *game,BYTE *world,BYTE *p);
static int onChat(Mod *m,MsvcWStr *msg){
    if(!active || !inWorld || !msg || !msg->size || msg->size>64)return 0;
    const wchar_t *s=(msg->res>=8)?msg->u.ptr:msg->u.buf;
    if(!s || s[0]!=L'/')return 0;
    wchar_t cmd[68];
    size_t len=msg->size;
    while(len && (s[len-1]==L' '||s[len-1]==L'\r'||s[len-1]==L'\n'))len--;
    if(!len)return 0;
    wmemcpy(cmd,s,len);cmd[len]=0;

    if(warpChat(cmd) || lwChat(cmd) || ancientChat(cmd) || miniHandleChat(cmd))return 1;
    if(!_wcsicmp(cmd,L"/diff") || !_wcsnicmp(cmd,L"/diff ",6) || !_wcsicmp(cmd,L"/difficulty") || !_wcsnicmp(cmd,L"/difficulty ",12)){
        if(retouch){queueChat(L"[ความยาก] ใช้ได้เฉพาะโหมด ThaiRPG ปกติ",1.f,.75f,.35f);return 1;}
        const wchar_t *arg=(cmd[2]==L'i' && cmd[3]==L'f' && cmd[4]==L'f' && cmd[5]==L'i')?(cmd+11):(cmd+5);
        while(*arg==L' ')arg++;
        if(!*arg){
            unsigned d=mCfg.difficulty%DIFF_COUNT;
            wchar_t line[180];
            swprintf(line,180,L"[ความยาก] ปัจจุบัน: %ls (HP x%.2f • โจมตี x%.2f • เกราะ x%.2f • EXP x%.2f • ทอง x%.2f)",
                     difficultyLabel(d),difficultyHpPct(d)/100.0,difficultyAtkPct(d)/100.0,
                     difficultyArmPct(d)/100.0,difficultyExpPct(d)/100.0,difficultyGoldPct(d)/100.0);
            queueChat(line,1.f,.82f,.42f);
            queueChat(L"[ความยาก] เปลี่ยนทันที: /diff normal (0) | hard (1) | nightmare (2) | hell (3) หรือเมนู [O]",.75f,.88f,.95f);
            return 1;
        }
        int next=-1;
        if(!_wcsicmp(arg,L"0")||!_wcsicmp(arg,L"normal")||!_wcsicmp(arg,L"ปกติ"))next=DIFF_NORMAL;
        else if(!_wcsicmp(arg,L"1")||!_wcsicmp(arg,L"hard")||!_wcsicmp(arg,L"ยาก"))next=DIFF_HARD;
        else if(!_wcsicmp(arg,L"2")||!_wcsicmp(arg,L"nightmare")||!_wcsicmp(arg,L"โหด")||!_wcsicmp(arg,L"โหดมาก"))next=DIFF_NIGHTMARE;
        else if(!_wcsicmp(arg,L"3")||!_wcsicmp(arg,L"hell")||!_wcsicmp(arg,L"นรก"))next=DIFF_HELL;
        if(next<0){
            queueChat(L"[ความยาก] ใช้: /diff normal | hard | nightmare | hell (หรือ 0–3)",1.f,.72f,.35f);
            return 1;
        }
        AcquireSRWLockExclusive(&lock);
        mCfg.difficulty=(unsigned)next;
        if(file[0]){
            wchar_t v[8];swprintf(v,8,L"%u",(unsigned)next);
            WritePrivateProfileStringW(L"Monsters",L"Difficulty",v,file);
        }
        ReleaseSRWLockExclusive(&lock);
        wchar_t msg[180];
        swprintf(msg,180,L"[ความยาก] เปลี่ยนเป็น %ls แล้ว! (HP x%.2f • โจมตี x%.2f • EXP x%.2f • มีผลทันทีกับมอนทุกตัว)",
                 difficultyLabel((unsigned)next),difficultyHpPct((unsigned)next)/100.0,
                 difficultyAtkPct((unsigned)next)/100.0,difficultyExpPct((unsigned)next)/100.0);
        queueChat(msg,(next>=DIFF_NIGHTMARE)?1.f:0.45f,(next>=DIFF_NIGHTMARE)?0.52f:0.95f,(next>=DIFF_NIGHTMARE)?0.42f:0.75f);
        return 1;
    }
    if(nqTrackCommand(cmd))return 1;
    if(huntCommand(cmd))return 1;
    if(advPlanCommand(cmd))return 1;
    if(cooldownChat(cmd))return 1;
    if(!_wcsicmp(cmd,L"/journal")){
        if(!retouch)InterlockedExchange(&pendingOpenPanel,PANEL_JOURNAL);
        else queueChat(L"บันทึกใช้ได้ในโหมด ThaiRPG ปกติ",1.f,.8f,.4f);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/sets")){setPlanChat();return 1;}
    if(!_wcsicmp(cmd,L"/mooncat")){
        AcquireSRWLockExclusive(&lock);
        int ok=wildEnabled && !retouch && !g_wgMpClientBypass && wildRequestMoonCat();
        ReleaseSRWLockExclusive(&lock);
        if(!ok)queueChat(L"[สัตว์เลี้ยง] เรียกแมวที่ต้องการคืนโมเดล รอสักครู่แล้วพิมพ์ /mooncat",1.f,.8f,.4f);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/wild")){
        WildSight sights[WILD_COUNT];
        AcquireSRWLockShared(&lock);
        memcpy(sights,wildNearby,sizeof sights);
        ReleaseSRWLockShared(&lock);
        int count=0;
        for(int i=0;i<WILD_COUNT;i++)if(sights[i].seen){wildShow(i,sights[i]);count++;}
        if(!count)queueChat(L"[สัตว์ป่า] ยังไม่พบสายพันธุ์พิเศษในระยะ 85 บล็อก ลองสำรวจพื้นที่ใหม่",.6f,.9f,1.f);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/stats")){
        AcquireSRWLockShared(&lock);
        State snap=state;
        ReleaseSRWLockShared(&lock);
        wchar_t line1[200],line2[200];
        swprintf(line1,200,L"[ThaiRPG] เลเวล %u • %ls • เผ่า %ls (%ls) • อัญมณี %u/25 • ทอง %d",
                 snap.level,classLabel(snap.cls),raceLabel(snap.race),raceDesc(snap.race),snap.gems,snap.gold);
        swprintf(line2,200,L"[สถิติการล่า] มอน %u • Elite %u • บอส %u • คอมโบสูงสุด %u • เควส %u • ตีบวก %u",
                 snap.stats.kills,snap.stats.elites,snap.stats.bosses,snap.stats.maxCombo,snap.questsDone,snap.stats.upgrades);
        queueChat(line1,1.0f,0.90f,0.40f);
        queueChat(line2,0.65f,0.95f,0.80f);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/quests")){
        AcquireSRWLockShared(&lock);
        State snap=state;
        ReleaseSRWLockShared(&lock);
        wchar_t line[200];
        swprintf(line,200,L"[เควส] มอน %u/%u • Elite %u/%u • บอส %u/%u • คอมโบ %u/%u (สำเร็จแล้ว %u)",
                 snap.quests[0].progress,snap.quests[0].target,
                 snap.quests[1].progress,snap.quests[1].target,
                 snap.quests[2].progress,snap.quests[2].target,
                 snap.quests[3].progress,snap.quests[3].target,snap.questsDone);
        queueChat(line,0.55f,0.92f,1.0f);
        if(snap.npcOfferPending){
            wchar_t offer[180];
            swprintf(offer,180,L"[เควส NPC] มีข้อเสนอ: %ls  • กด [Y] รับ หรือ [N] ไว้ทีหลัง",snap.npcOfferTitle);
            queueChat(offer,1.0f,0.88f,0.32f);
        }
        if(snap.npcQuestCount){
            wchar_t npc[180];
            swprintf(npc,180,L"[เควส NPC] กำลังทำ: %ls  • ค้าง %u งาน • สำเร็จแล้ว %u",
                     nqActiveTitle(&snap),snap.npcQuestCount,snap.npcQuestsDone);
            queueChat(npc,0.45f,0.92f,1.0f);
        }else{
            queueChat(L"[เควส NPC] ยังไม่มีงานที่รับไว้ คุยกับชาวบ้านแล้วกด [Y]",0.75f,0.82f,0.90f);
        }
        if(snap.npcFindKind){
            wchar_t find[160];
            formatNpcFindHud(find,160,&snap);
            wchar_t line[180];
            swprintf(line,180,L"[หาคน] %ls",find);
            queueChat(line,0.55f,0.92f,1.0f);
        }else{
            queueChat(L"[หาคน] ยังไม่พบชาวบ้านหรือเมืองในระยะที่โหลดอยู่ ลองเดินต่อ",0.75f,0.82f,0.90f);
        }
        return 1;
    }
    if(!_wcsicmp(cmd,L"/zone")){
        AcquireSRWLockShared(&lock);
        State snap=state;
        ReleaseSRWLockShared(&lock);
        unsigned r=snap.zoneRing;
        wchar_t line1[200],line2[200];
        swprintf(line1,200,L"[โซน %u] %ls (แนะนำ Lv.%u–%u) • ห่างเขตเกิด %u เขต%ls",
                 r,zoneTitle(r),zoneRecMin(r),zoneRecMax(r),r,mCfg.enableZones?L"":L" [ปิดระบบโซน]");
        swprintf(line2,200,L"[พลังมอนในโซน] HP +%u%% • โจมตี +%u%% • เกราะ +%u%% • EXP x%.1f • ทอง x%.2f",
                 zoneHpPct(r),zoneAtkPct(r),zoneArmPct(r),zoneExpPct(r)/100.0,zoneGoldPct(r)/100.0);
        wchar_t line3[200];
        swprintf(line3,200,L"[ฝูงมอน] โซนนี้เพิ่มจุดเกิดศัตรู +%u จุด ตามระยะจากบ้าน",extraMobTarget(r));
        queueChat(line1,1.0f,0.88f,0.38f);
        queueChat(line2,0.65f,0.92f,1.0f);
        queueChat(line3,0.55f,0.92f,0.75f);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/spirit") || !_wcsnicmp(cmd,L"/spirit ",8)){
        if(retouch){
            queueChat(L"[วิญญาณธาตุ] ใช้ได้เฉพาะโหมด ThaiRPG ปกติ",1.0f,0.75f,0.35f);
            return 1;
        }
        const wchar_t *arg=(cmd[7]==L' ')?(cmd+8):L"";
        while(*arg==L' ')arg++;
        if(!*arg || !_wcsicmp(arg,L"status")){
            AcquireSRWLockShared(&lock); State snap=state; ReleaseSRWLockShared(&lock);
            wchar_t m1[200],m2[200];
            swprintf(m1,200,L"[วิญญาณอาวุธ] รวม %u ก้อน (อัคคี %u • เหมันต์ %u • วายุ %u • ทมิฬ %u) | ขวา %u/32 • ซ้าย %u/32",
                     snap.spiritTotal,snap.spiritFire,snap.spiritIce,snap.spiritWind,snap.spiritUnholy,
                     snap.forge[6].spiritCount,snap.forge[5].spiritCount);
            swprintf(m2,200,L"[วิธีฝัง] /spirit fire|ice|wind|unholy [left] หรือ /spirit clear [left] (หรือฝังในหน้าช่าง [U])");
            queueChat(m1,0.45f,0.92f,1.0f);
            queueChat(m2,0.78f,0.88f,0.98f);
            return 1;
        }
        int slot=6; // default Right Weapon (FORGE_SLOTS index 6)
        if(wcsstr(arg,L"left") || wcsstr(arg,L"ซ้าย"))slot=5;
        int op=0;
        if(!_wcsnicmp(arg,L"fire",4)||!_wcsnicmp(arg,L"อัคคี",5)||!_wcsnicmp(arg,L"ไฟ",2))op=1;
        else if(!_wcsnicmp(arg,L"ice",3)||!_wcsnicmp(arg,L"เหมันต์",7)||!_wcsnicmp(arg,L"น้ำแข็ง",7))op=2;
        else if(!_wcsnicmp(arg,L"wind",4)||!_wcsnicmp(arg,L"วายุ",4)||!_wcsnicmp(arg,L"ลม",2))op=3;
        else if(!_wcsnicmp(arg,L"unholy",6)||!_wcsnicmp(arg,L"ทมิฬ",4)||!_wcsnicmp(arg,L"มืด",3))op=4;
        else if(!_wcsnicmp(arg,L"clear",5)||!_wcsnicmp(arg,L"ล้าง",4))op=9;
        if(!op){
            queueChat(L"[วิญญาณอาวุธ] ใช้: /spirit fire|ice|wind|unholy|clear [right|left]",1.0f,0.82f,0.42f);
            return 1;
        }
        InterlockedExchange(&pendingSpiritCmd,(LONG)((slot<<8)|op));
        return 1;
    }
    if(!_wcsicmp(cmd,L"/awaken") || !_wcsnicmp(cmd,L"/awaken ",8)){
        const wchar_t *arg=(cmd[7]==L' ')?(cmd+8):L"";
        while(*arg==L' ')arg++;
        if(!_wcsicmp(arg,L"on") || !_wcsicmp(arg,L"1") || !_wcsicmp(arg,L"เปิด"))awakenVisualsEnabled=1;
        else if(!_wcsicmp(arg,L"off") || !_wcsicmp(arg,L"0") || !_wcsicmp(arg,L"ปิด"))awakenVisualsEnabled=0;
        else if(*arg)awakenVisualsEnabled=!awakenVisualsEnabled;
        if(file[0])WritePrivateProfileStringW(L"Awakening",L"ScaleVisuals",awakenVisualsEnabled?L"1":L"0",file);
        wchar_t msg[160];
        swprintf(msg,160,L"[ปลุกพลัง v4.3] เอฟเฟกต์ขยายร่างปลุกพลัง [C] & บอสยักษ์ Titan: %ls (พิมพ์ /awaken on|off)",
                 awakenVisualsEnabled?L"เปิดใช้งาน":L"ปิดอยู่");
        queueChat(msg,0.52f,0.92f,1.0f);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/world") || !_wcsicmp(cmd,L"/worlds")){
        if(retouch){
            queueChat(L"[ThaiRPG] โหมด Retouch ใช้ระบบเลือกโลกของ Retouch แทน",1.0f,0.75f,0.35f);
        }else{
            InterlockedExchange(&g_wsPendingMidGameOpen,1);
        }
        return 1;
    }
    if(!_wcsicmp(cmd,L"/stash") || !_wcsicmp(cmd,L"/recipes")){
        if(retouch)queueChat(L"[ThaiRPG] คลังกลางและสูตรถาวรใช้ได้เฉพาะโหมด ThaiRPG ปกติ",1.0f,0.75f,0.35f);
        else InterlockedExchange(&pendingOpenPanel,PANEL_STASH);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/travel") || !_wcsicmp(cmd,L"/pet") || !_wcsicmp(cmd,L"/lantern")){
        if(retouch)queueChat(L"[ThaiRPG] ระบบผจญภัย สัตว์เลี้ยง และตะเกียงใช้ได้เฉพาะโหมด ThaiRPG ปกติ",1.0f,0.75f,0.35f);
        else InterlockedExchange(&pendingOpenPanel,PANEL_ADVENTURE);
        return 1;
    }
    if(!_wcsnicmp(cmd,L"/help ",6)){guideSearch(cmd+6);return 1;}
    if(!_wcsicmp(cmd,L"/help")){
        queueChat(L"[คู่มือ] /help 1 แผนที่และโลก • /help 2 ต่อสู้และเควสต์ • /help 3 อุปกรณ์ • /help 4 สัตว์ • /help 5 พรและย่อง • /journal บันทึก",1.f,.86f,.42f);
        queueChat(L"ค้นด้วย /help หมุด หรือ /help wp • Ctrl+Shift+B สลับหน้าต่างไร้ขอบ",.55f,.95f,.85f);
        queueChat(L"[ThaiRPG ปุ่มลัด] [P] สเตตัส • [L] เควส • [U] โรงตีเหล็ก • [O] ตั้งค่า & สร้างโลก • [Shift] แตะพุ่ง ค้างวิ่ง",0.65f,0.92f,1.0f);
        queueChat(L"[ThaiRPG คำสั่ง] [F7] คูณ EXP • [F10] ซ่อน/แสดงมินิแมพ • [F11] ปักหมุด • แชท: /map /wp /wild /world /stats /hunt /quests /track /sets /adv /ready /zone /help",0.75f,0.88f,0.95f);
        queueChat(L"[ThaiRPG หาคน] HUD จะบอกชาวบ้านหรือเมืองที่ใกล้ที่สุดในระยะที่โหลดอยู่ โดยไม่สปอน NPC เพิ่ม",0.55f,0.92f,1.0f);
        queueChat(L"[ThaiRPG ไอเทม] ระดับสีแดง / สีรุ้ง ดรอปจาก Mythic และบอส • ตีบวกต่อได้ที่โรงตีเหล็ก",1.0f,0.45f,0.55f);
        return 1;
    }
    return 0;
}

// ============================================================
// Mouse 3 / 4 / 5 Custom Key Bindings ([Controls] in LevelPoints.ini)
// ============================================================
enum {
    MBIND_NONE   = 0,
    MBIND_DASH = -4,
    MBIND_ACTIVE = -1, // Trigger Active Class Skill
    MBIND_STATUS = -2, // Open Status Panel (P)
    MBIND_QUESTS = -3  // Open Quest Board (L)
};
static int mBind3, mBind4=2, mBind5=MBIND_DASH; // DirectInput scancode (>0) or special (<0)
static wchar_t mBindName3[16]=L"NONE", mBindName4[16]=L"1", mBindName5[16]=L"DASH";
static volatile LONG mHeld3, mHeld4, mHeld5;

typedef struct { const wchar_t *code; const wchar_t *label; } BindChoice;
static const BindChoice kBindChoices[] = {
    {L"NONE",   L"NONE (ไม่ตั้งค่า)"},
    {L"ACTIVE", L"ปลุกพลัง"},
    {L"DASH", L"Dash (พุ่งหลบ)"},
    {L"1", L"1 (ไอเทมด่วน)"},
    {L"STATUS", L"STATUS (สเตตัส [P])"},
    {L"QUESTS", L"QUESTS (เควส [L])"},
    {L"G", L"G (เดินช้า)"},
    {L"CTRL",   L"CTRL (กลิ้งหลบ)"},
    {L"SPACE",  L"SPACE (กระโดด)"},
    {L"TAB",    L"TAB (ปุ่ม Tab)"},
    {L"V", L"V (คราฟต์)"},
    {L"Q",      L"Q (สกิลอาชีพ)"},
    {L"E",      L"E (ปุ่ม E)"},
    {L"R",      L"R (ปุ่ม R)"},
    {L"F",      L"F (ปุ่ม F)"}
};
enum { BIND_CHOICE_COUNT = (int)(sizeof(kBindChoices)/sizeof(kBindChoices[0])) };

static int bindIndexFromCode(const wchar_t *code){
    if(!code||!code[0])return 0;
    for(int i=0;i<BIND_CHOICE_COUNT;i++)
        if(!_wcsicmp(code,kBindChoices[i].code))return i;
    return 0;
}

static int parseBindName(const wchar_t *name){
    if(!name || !name[0] || !_wcsicmp(name,L"NONE"))return MBIND_NONE;
    if(!_wcsicmp(name,L"DASH"))return MBIND_DASH;
    if(!_wcsicmp(name,L"ACTIVE"))return MBIND_ACTIVE;
    if(!_wcsicmp(name,L"STATUS")||!_wcsicmp(name,L"P"))return MBIND_STATUS;
    if(!_wcsicmp(name,L"QUESTS")||!_wcsicmp(name,L"L"))return MBIND_QUESTS;
    if(!_wcsicmp(name,L"SHIFT"))return 0x2A; // DIK_LSHIFT
    if(!_wcsicmp(name,L"CTRL"))return 0x1D;  // DIK_LCONTROL
    if(!_wcsicmp(name,L"SPACE"))return 0x39; // DIK_SPACE
    if(!_wcsicmp(name,L"TAB"))return 0x0F;   // DIK_TAB
    if(!_wcsicmp(name,L"ALT"))return 0x38;   // DIK_LMENU
    // Single letter A..Z -> DirectInput scancode via MapVirtualKeyW
    if(name[1]==0){
        wchar_t ch=name[0];
        if(ch>=L'a'&&ch<=L'z')ch-=(L'a'-L'A');
        if((ch>=L'A'&&ch<=L'Z')||(ch>=L'0'&&ch<=L'9')){
            UINT sc=MapVirtualKeyW((UINT)ch,MAPVK_VK_TO_VSC);
            if(sc>0 && sc<256)return (int)sc;
        }
    }
    return MBIND_NONE;
}

// Retouch log polling (kept for compatibility if someone runs Retouch)
static uint64_t retouchLogPos;
static int retouchLogReady;
static ULONGLONG retouchLogNextPoll;
static void syncRetouchLogEOF(void){
    if(!retouchLog[0])return;
    WIN32_FILE_ATTRIBUTE_DATA info;
    if(GetFileAttributesExW(retouchLog,GetFileExInfoStandard,&info)){
        retouchLogPos=((uint64_t)info.nFileSizeHigh<<32)|info.nFileSizeLow;
        retouchLogReady=1;
    }
}
static int parseRetouchLogLine(const char *line,unsigned *outAmount,int *outElite,int *outBoss){
    const char *k=strstr(line,"Kill credited:");
    if(k){
        const char *hpStr=strstr(k,"max health ");
        const char *elStr=strstr(k,"enemy level ");
        const char *xpStr=strstr(k,", +");
        unsigned maxHP=hpStr?(unsigned)strtoul(hpStr+11,NULL,10):0;
        unsigned elvl=elStr?(unsigned)strtoul(elStr+12,NULL,10):1;
        unsigned rxp=(xpStr && strstr(xpStr," XP"))?(unsigned)strtoul(xpStr+3,NULL,10):0;
        int isBoss=(maxHP>=1500 || rxp>=150);
        unsigned base=max(rxp*2u, 20u+min(elvl,200u)*8u);
        if(isBoss)base=max(base, 400u+min(elvl,200u)*20u);
        *outAmount=base*luckFactor(roll(100))*multiplier;
        *outElite=isBoss?1:(roll(10)==0);
        *outBoss=isBoss;
        return 1;
    }
    const char *q=strstr(line,"Quest complete");
    if(q){
        const char *xpStr=strstr(q,", +");
        unsigned qxp=(xpStr && strstr(xpStr," XP"))?(unsigned)strtoul(xpStr+3,NULL,10):0;
        if(qxp){*outAmount=max(qxp,200u)*multiplier;*outElite=1;*outBoss=0;return 1;}
    }
    return 0;
}
static void pollRetouchKills(State *s,BYTE *p){
    if(!retouch || !retouchLog[0] || !s->player)return;
    ULONGLONG now=GetTickCount64();
    if(now<retouchLogNextPoll)return;
    retouchLogNextPoll=now+250;
    if(!retouchLogReady){syncRetouchLogEOF();return;}
    WIN32_FILE_ATTRIBUTE_DATA info;
    if(!GetFileAttributesExW(retouchLog,GetFileExInfoStandard,&info))return;
    uint64_t sz=((uint64_t)info.nFileSizeHigh<<32)|info.nFileSizeLow;
    if(sz<retouchLogPos)retouchLogPos=0;
    if(sz==retouchLogPos)return;
    FILE *f=_wfsopen(retouchLog,L"rb",_SH_DENYNO);
    if(!f)return;
    if(_fseeki64(f,(long long)retouchLogPos,SEEK_SET)==0){
        char line[512];
        while(fgets(line,sizeof line,f)){
            size_t len=strlen(line);
            if(!len || line[len-1]!='\n')break;
            retouchLogPos=(uint64_t)_ftelli64(f);
            unsigned amt=0;int el=0,bs=0;
            if(parseRetouchLogLine(line,&amt,&el,&bs)){
                awardKill(s,amt,el);
                advanceQuestKill(s,p,el,bs);
            }
        }
    }
    fclose(f);
}
