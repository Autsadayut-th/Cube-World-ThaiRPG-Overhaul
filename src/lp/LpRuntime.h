#pragma once
static int nodeVisible(BYTE *node){
    if(!node)return 0;
    BYTE *display=*(BYTE**)(node+0x68);
    if(!display)return 0;
    unsigned frame=*(unsigned*)(display+0xac);
    int *data=*(int**)(display+0xe0), *end=*(int**)(display+0xe8);
    return (data && frame<65536 && (uintptr_t)end>(uintptr_t)(data+frame) && data[frame])?1:0;
}
#include "../NpcQuest.h"
#include "Contracts.h"
static int menuVisible(BYTE *game){
    static const unsigned nodes[]={0,0x18,0x58,0x80,0xe8};
    if(!game)return 1;
    __try {
        for(unsigned i=0;i<sizeof(nodes)/sizeof(nodes[0]);++i){
            if(nodeVisible(*(BYTE**)(game+0x118+nodes[i])))return 1;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return 1;}
    return 0;
}
static int inventoryOpen(BYTE *game){
    // Inventory, character, crafting, recipe and vendor panels. The native
    // map overlay at 0x268 can stay visible throughout ordinary play.
    if(!game)return 0;
    __try {
        for(unsigned off=0x218;off<=0x238;off+=8){
            BYTE *widget=*(BYTE**)(game+0x118+off);
            if(widget && nodeVisible(*(BYTE**)(widget+0x178)))return 1;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    return 0;
}
static int gameWindowOpenExceptMapOverlay(BYTE *game,int skipOverlay){
    static const unsigned widgets[]={0x218,0x220,0x228,0x238,0x240,0x248,0x250,0x258,0x268,0x270,0x278};
    static unsigned lastLoggedWidget[2];
    if(!game)return 0;
    __try {
        for(unsigned i=0;i<sizeof(widgets)/sizeof(widgets[0]);++i){
            if(skipOverlay && widgets[i]==0x268)continue;
            BYTE *w=*(BYTE**)(game+0x118+widgets[i]);
            if(w && nodeVisible(*(BYTE**)(w+0x178))){
                unsigned slot=skipOverlay?1u:0u;
                if(lastLoggedWidget[slot]!=widgets[i]){
                    lastLoggedWidget[slot]=widgets[i];
                    report("hud blocked by widget",widgets[i]);
                }
                return 1;
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    return 0;
}

static int titleScreenVisible(BYTE *game){
    if(!game)return 0;
    __try {
        BYTE *startNode  =*(BYTE**)(game+0x118+0x00);
        BYTE *startBtns  =*(BYTE**)(game+0x118+0x08);
        BYTE *charNode   =*(BYTE**)(game+0x118+0x18);
        BYTE *createNode =*(BYTE**)(game+0x118+0x58);
        BYTE *worldNode  =*(BYTE**)(game+0x118+0x80);
        BYTE *wCreateNode=*(BYTE**)(game+0x118+0xE8);
        if(!nodeVisible(startNode) || !nodeVisible(startBtns))return 0;
        if(nodeVisible(charNode) || nodeVisible(createNode) ||
           nodeVisible(worldNode) || nodeVisible(wCreateNode))return 0;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    return !gameWindowOpenExceptMapOverlay(game,1);
}

static void cycleSpeed(void){
    AcquireSRWLockExclusive(&lock);
    unsigned next=multiplier==1?2:multiplier==2?3:multiplier==3?5:1;
    wchar_t value[]={L'0'+next,0};
    if(WritePrivateProfileStringW(L"Settings",L"KillMultiplier",value,file)){
        multiplier=next;report("EXP multiplier",next);
    }else report("speed save failed",GetLastError());
    ReleaseSRWLockExclusive(&lock);
}
static void toggleSetting(int *flag,const wchar_t *key){
    AcquireSRWLockExclusive(&lock);
    *flag=!*flag;
    WritePrivateProfileStringW(L"Settings",key,*flag?L"1":L"0",file);
    ReleaseSRWLockExclusive(&lock);
}

static void playerTick(State *s,BYTE *p){
    unsigned combo=*(unsigned*)(p+0x70),hits=combo>s->combo?combo-s->combo:0;
    s->combo=combo;
    __try { s->gold=*(int*)(p+0xAAC); } __except(EXCEPTION_EXECUTE_HANDLER){}
    if(combo>s->stats.maxCombo){
        s->stats.maxCombo=combo;
        if(hits)saveStats(s);
    }
    if(combo==0)s->comboQuestWaitReset=0;
    if(!s->comboQuestWaitReset && hits>0 && combo>s->quests[3].progress){
        s->quests[3].progress=min(combo,s->quests[3].target);
        if(s->quests[3].progress>=s->quests[3].target){
            s->comboQuestWaitReset=1;
            completeQuest(s,3,p);
        }else saveQuests(s);
    }
    float *hp=(float*)(p+0x180);
    if(!(*hp>0))return;
    ULONGLONG now=GetTickCount64();
    int activeNow=(now<s->activeUntil);
    // Leech skill + Rogue Mastery + Assassin Spec (+4%) + Undead race + Rogue Active Skill 2x leech
    unsigned leechEff=effective(s->skills[1])
        +(s->cls==CLS_ROGUE?effective(s->skills[4])/2:0)
        +(s->cls==CLS_ROGUE && s->spec==0?200u:0u)
        +(s->race==RACE_UNDEAD?250u:0u);
    if(activeNow && s->cls==CLS_ROGUE)leechEff=leechEff*2+300;
    if(leechEff && hits && hits<=20 && s->maxHP>*hp){
        float heal=0.0002f*leechEff*max(s->power,s->magic)*hits;
        float capFrac=skillLeechCapFrac(s->skills[1]);
        if(heal>0)*hp+=min(heal,min(s->maxHP-*hp,capFrac*s->maxHP));
    }
    // Critical Milestone: combo hits restore stamina starting at rank 5/10/20
    if(hits && hits<=20){
        float stamGain=critMilestoneStamina(s->skills[0]);
        if(stamGain>0.0f){
            float *stam=(float*)(p+0x9A0);
            if(*stam>=0.0f && *stam<1.0f)*stam=min(1.0f,*stam+stamGain);
        }
    }
    // Real continuous HP Regeneration (points[5] + Water Mage + Orc + Warrior Mastery) — ticks every 250ms!
    unsigned hpRegenBp=min(1200u,s->points[5]*35u)
        +(s->cls==CLS_MAGE && s->spec==1?120u:0u)
        +(s->race==RACE_ORC?50u:0u)
        +(s->cls==CLS_WARRIOR?(effective(s->skills[4])*15u)/100u:0u);
    if(hpRegenBp && s->maxHP>*hp && now-s->lastRegen>=250){
        float heal=s->maxHP*(hpRegenBp*0.0001f)*0.25f;
        if(heal>0.0f)*hp=min(s->maxHP,*hp+heal);
        s->lastRegen=now;
    }
    // Stamina recovery boost: Agility + Ranger Mastery + Ranger Active Skill
    unsigned stamEff=effective(s->skills[2])
        +(s->cls==CLS_RANGER?effective(s->skills[4]):0)
        +(activeNow&&s->cls==CLS_RANGER?400:0);
    if(stamEff && now-s->lastStamina>=200){
        float *stam=(float*)(p+0x9A0);
        if(*stam>0.01f && *stam<1.0f){
            *stam=min(1.0f,*stam+0.000035f*stamEff);
        }
        s->lastStamina=now;
    }
    // Ground sprint pulse: Agility + Ranger Active Skill
    unsigned sprintEff=effective(s->skills[2])+(activeNow&&s->cls==CLS_RANGER?300:0);
    if(!s->sprint.running && sprintEff && now-s->lastDash>=1500 && (*(unsigned*)(p+0x5c)&3)==1){
        float *v=(float*)(p+0x34), *a=(float*)(p+0x40);
        if(v[0]*a[0]+v[1]*a[1]>0 && v[0]*v[0]+v[1]*v[1]>0.01f){
            float boost=1.0f+0.0004f*sprintEff;
            v[0]*=boost;v[1]*=boost;s->lastDash=now;
        }
    }
}

static void reportI(const char *label,int val){
    if(!*diagnostic)return;
    FILE *fp=_wfopen(diagnostic,L"ab");
    if(fp){fprintf(fp,THAIRPG_LOG_PREFIX "%s = %d\n",label,val);fclose(fp);}
}

static int g_xpHudInit;
static float g_xpTargetX,g_xpTargetY,g_goldTargetX,g_goldTargetY;
static ULONGLONG g_xpHudNextCheck;

static float xpAbsF(float x){return x<0.0f?-x:x;}

static int guiNodeWorldXY(BYTE *node,float *outX,float *outY){
    float mat[16]={0};
    if(!node || !g_isGameExe || !g_gameBase)return 0;
    __try {
        if(!*(void**)(node+0x60))return 0;
        typedef void (*LoadMatFn)(void*,float*);
        ((LoadMatFn)(g_gameBase+0x100EE0))(node,mat);
        if(!(mat[12]==mat[12]) || !(mat[13]==mat[13]))return 0;
        *outX=mat[12];
        *outY=mat[13];
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}

static int guiNodeGetLocalXY(BYTE *node,float *outX,float *outY){
    if(!node || !g_isGameExe || !g_gameBase)return 0;
    __try {
        BYTE *tr=*(BYTE**)(node+0x60);
        if(!tr)return 0;
        int frame=*(int*)(tr+0xAC);
        float *vec=*(float**)(tr+0xE0);
        if(!vec || frame<0 || frame>4096)return 0;
        float x=vec[frame*2], y=vec[frame*2+1];
        if(!(x==x) || !(y==y))return 0;
        *outX=x; *outY=y;
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}

static int guiNodeSetLocalXY(BYTE *node,float x,float y){
    if(!node || !g_isGameExe || !g_gameBase)return 0;
    __try {
        BYTE *tr=*(BYTE**)(node+0x60);
        if(!tr)return 0;
        int frame=*(int*)(tr+0xAC);
        float *vec=*(float**)(tr+0xE0);
        if(!vec || frame<0 || frame>4096)return 0;
        vec[frame*2]=x;
        vec[frame*2+1]=y;
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}

static void guiNodeSetParent(BYTE *node,BYTE *newParent){
    if(!node || !newParent || !g_isGameExe || !g_gameBase)return;
    __try {
        if(*(BYTE**)(node+0x40)==newParent)return;
        typedef void (*SetParentFn)(void*,void*);
        ((SetParentFn)(g_gameBase+0x3347F0))(node,newParent);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void repositionXpAndGoldHud(BYTE *game){
    if(retouch || !g_isGameExe || !g_gameBase || !game)return;
    ULONGLONG now=GetTickCount64();
    if(now<g_xpHudNextCheck)return;
    g_xpHudNextCheck=now+500ULL;

    BYTE *hpNode=NULL,*mpNode=NULL,*xpNode=NULL,*goldNode=NULL,*hpParent=NULL;
    __try {
        BYTE *gui=game+0x118;
        hpNode  =*(BYTE**)(gui+0x150);
        mpNode  =*(BYTE**)(gui+0x160);
        xpNode  =*(BYTE**)(gui+0x170);
        goldNode=*(BYTE**)(gui+0x200);
        hpParent=hpNode?*(BYTE**)(hpNode+0x40):NULL;
    }__except(EXCEPTION_EXECUTE_HANDLER){return;}
    if(!hpNode || !mpNode || !xpNode || !hpParent)return;

    float hpLX=0,hpLY=0,mpLX=0,mpLY=0,xpLX=0,xpLY=0,goldLX=0,goldLY=0;
    float hpWX=0,hpWY=0,mpWX=0,mpWY=0,xpWX=0,xpWY=0,goldWX=0,goldWY=0;
    if(!guiNodeGetLocalXY(hpNode,&hpLX,&hpLY) || !guiNodeGetLocalXY(mpNode,&mpLX,&mpLY) || !guiNodeGetLocalXY(xpNode,&xpLX,&xpLY))return;
    guiNodeWorldXY(hpNode,&hpWX,&hpWY);
    guiNodeWorldXY(mpNode,&mpWX,&mpWY);
    guiNodeWorldXY(xpNode,&xpWX,&xpWY);
    int hasGold=(goldNode && guiNodeGetLocalXY(goldNode,&goldLX,&goldLY));
    if(hasGold)guiNodeWorldXY(goldNode,&goldWX,&goldWY);

    if(!g_xpHudInit){
        BYTE *xpP=NULL,*gP=NULL;
        __try { xpP=*(BYTE**)(xpNode+0x40); gP=goldNode?*(BYTE**)(goldNode+0x40):NULL; }
        __except(EXCEPTION_EXECUTE_HANDLER){}
        reportI("hud hp localX",(int)hpLX); reportI("hud hp localY",(int)hpLY);
        reportI("hud mp localX",(int)mpLX); reportI("hud mp localY",(int)mpLY);
        reportI("hud xp localX",(int)xpLX); reportI("hud xp localY",(int)xpLY);
        reportI("hud xp worldX",(int)xpWX); reportI("hud xp worldY",(int)xpWY);
        reportI("hud xp sameParent",xpP==hpParent?1:0);
        if(hasGold){
            reportI("hud gold localX",(int)goldLX); reportI("hud gold localY",(int)goldLY);
            reportI("hud gold worldX",(int)goldWX); reportI("hud gold worldY",(int)goldWY);
            reportI("hud gold sameParent",gP==hpParent?1:0);
        }
        g_xpHudInit=1;
    }else if(xpAbsF(xpLX-g_xpTargetX)<=2.0f && xpAbsF(xpLY-g_xpTargetY)<=2.0f){
        if(!hasGold || (xpAbsF(goldLX-g_goldTargetX)<=2.0f && xpAbsF(goldLY-g_goldTargetY)<=2.0f))return;
    }

    int offX=file[0]?(int)GetPrivateProfileIntW(L"Settings",L"XpBarOffsetX",0,file):0;
    int offY=file[0]?(int)GetPrivateProfileIntW(L"Settings",L"XpBarOffsetY",0,file):0;

    // Reparent XP bar & gold display into the exact same container as HP/MP (gui+0x1A8)
    // so both share identical origin, resolution scaling, and gameplay visibility.
    guiNodeSetParent(xpNode,hpParent);
    if(hasGold)guiNodeSetParent(goldNode,hpParent);

    // Move XP bar right above the HP/MP pair in hpParent's local coordinate space.
    // Cube World world Y is negative downward (-72 top, -851 bottom -> UP is +Y!).
    float midX=(hpLX+mpLX)*0.5f;
    float barY=(hpLY+mpLY)*0.5f;
    // Local Y increases downward, independently of the world matrix.
    float targetXpX=midX+24.0f+(float)offX;
    float targetXpY=barY-52.0f+(float)offY;

    guiNodeSetLocalXY(xpNode,targetXpX,targetXpY);
    g_xpTargetX=targetXpX; g_xpTargetY=targetXpY;
    if(hasGold){
        // Place gold coin cleanly to the left of the XP bar
        float targetGoldX=targetXpX-215.0f;
        float targetGoldY=targetXpY;
        guiNodeSetLocalXY(goldNode,targetGoldX,targetGoldY);
        g_goldTargetX=targetGoldX; g_goldTargetY=targetGoldY;
    }
    static int movedOnce;
    if(!movedOnce){
        movedOnce=1;
        reportI("hud xp setLocalX",(int)targetXpX);
        reportI("hud xp setLocalY",(int)targetXpY);
    }
}

static void *volatile characterWidget;
#include "../MiniMap.h"
__declspec(dllexport) int LevelPointsCharacterText(const void *widget,const wchar_t *text,
    size_t len,wchar_t *out,size_t capacity){

    if(active && inWorld && !retouch && !g_wgMpClientBypass){
        int n=wildLabel(text,len,out,capacity);if(n)return n;
    }
    if(!active || !inWorld || !widget || widget!=characterWidget ||
       !text || !len || len>=80 || !out || capacity<96)return 0;
    while(len && text[len-1]==L' ')--len;
    if(!len)return 0;
    wchar_t line[80];wmemcpy(line,text,len);line[len]=0;
    static const wchar_t *labels[]={
        L"พลังชีวิต",L"พลังโจมตี",L"พลังเวท",L"เกราะ",L"ต้านทาน",
        L"คริติคอล",L"ความเร็ว",L"ฟื้นฟู",L"ฟื้นฟูมานา"
    };
    static const wchar_t *english[]={
        L"HIT POINTS",L"ATTACK POWER",L"SPELL POWER",L"ARMOR",L"RESISTANCE",
        L"CRITICAL",L"HASTE",L"REGENERATION",L"MANA GENERATION"
    };
    static const wchar_t *prefix[]={L"เลเวล ",L"LEVEL ",L"LVL ",L"LV "};
    int row=-1;
    for(int i=0;i<4;i++){
        size_t n=wcslen(prefix[i]);
        if(len>n && !_wcsnicmp(line,prefix[i],n) && wcsspn(line+n,L"0123456789")==len-n){row=9;break;}
    }
    for(int i=0;i<9 && row<0;i++)
        if(!wcscmp(line,labels[i])||!_wcsicmp(line,english[i]))row=i;
    if(row<0 || !TryAcquireSRWLockShared(&lock))return 0;
    State snap=state;
    ReleaseSRWLockShared(&lock);
    if(!snap.player||!snap.level)return 0;
    static volatile LONG seen[10];
    if(!InterlockedExchange(&seen[row],1))report("character screen row",row);
    if(row==9){
        if(snap.level>=MAX_LEVEL)return swprintf(out,capacity,L"เลเวล %u   MAX",snap.level);
        return swprintf(out,capacity,L"เลเวล %u   EXP %u/%u",snap.level,snap.xp,needed(snap.level));
    }
    int activeNow=(GetTickCount64()<snap.activeUntil);
    unsigned clsH=classStatHundredths(snap.cls,snap.skills[4],row);
    unsigned spcH=specStatHundredths(snap.cls,snap.spec,row);
    unsigned racH=raceStatHundredths(snap.race,snap.isNight,row);
    unsigned actH=activeSkillStatHundredths(snap.cls,activeNow,row);
    unsigned hundredths=0;
    if(row==5){
        hundredths=2*effective(snap.skills[0])+clsH+spcH+racH+actH;
    }else if(row==6){
        double mult=(1.0+0.0004*effective(snap.skills[2]))*(1.0+clsH/10000.0)*(1.0+spcH/10000.0)*(1.0+racH/10000.0)*(1.0+actH/10000.0);
        hundredths=(unsigned)((mult-1.0)*10000.0+0.5);
    }else{
        int statIdx=(row<5)?row:(row==7?5:6);
        double mult=1.0+(statPerPoint[statIdx]*snap.points[statIdx])/100.0;
        if(row==1||row==2)mult*=(1.0+0.01*snap.gems);
        mult*=(1.0+clsH/10000.0)*(1.0+spcH/10000.0)*(1.0+racH/10000.0)*(1.0+actH/10000.0);
        hundredths=(unsigned)((mult-1.0)*10000.0+0.5);
    }
    if(!hundredths)return 0;
    if(hundredths%100)return swprintf(out,capacity,L"%ls (+%u.%02u%%)",labels[row],hundredths/100,hundredths%100);
    return swprintf(out,capacity,L"%ls (+%u%%)",labels[row],hundredths/100);
}


#include "SprintInput.h"
#include "DashInput.h"
static volatile LONG needCursorRelease,needCursorRestore,hudBlocked;
static void migrateFromRetouchIfNeeded(State *s){
    if(retouch || !s->key[0])return;
    wchar_t test[32]={0};
    GetPrivateProfileStringW(s->key,L"combatV1",L"",test,32,file);
    if(test[0])return;
    GetPrivateProfileStringW(s->key,L"points",L"",test,32,file);
    if(test[0])return;
    const wchar_t *clsPart=wcsstr(s->key,L"-class");
    if(!clsPart)return;
    wchar_t oldKey[80];
    swprintf(oldKey,80,L"Retouch%ls",clsPart);
    unsigned extra=0,xp=0,gems=0;
    unsigned a[7]={0},k[5]={0};
    wchar_t buf[192]={0},pbuf[192]={0},vbuf[64]={0};
    GetPrivateProfileStringW(oldKey,L"combatV1",L"",buf,192,file);
    GetPrivateProfileStringW(oldKey,L"points",L"",pbuf,192,file);
    GetPrivateProfileStringW(oldKey,L"v24",L"",vbuf,64,file);
    if(!buf[0] && !pbuf[0])return;
    swscanf(buf,L"%u,%u,%u",&extra,&xp,&gems);
    swscanf(pbuf,L"%u,%u,%u,%u,%u,%u,%u,%u,%u",a,a+1,a+2,a+3,a+4,k,k+1,k+2,k+3);
    swscanf(vbuf,L"%u,%u,%u",a+5,a+6,k+4);
    unsigned sumP=0,sumK=0;
    for(int i=0;i<7;i++)sumP+=a[i];
    for(int i=0;i<5;i++)sumK+=k[i];
    unsigned minExtra=max(sumP,sumK);
    if(s->base+extra <= minExtra)extra=(minExtra>=s->base)?(minExtra-s->base+1):0;
    wchar_t cbuf[64];
    swprintf(cbuf,64,L"%u,%u,%u",extra,xp,gems);
    WritePrivateProfileStringW(s->key,L"combatV1",cbuf,file);
    if(pbuf[0])WritePrivateProfileStringW(s->key,L"points",pbuf,file);
    if(vbuf[0])WritePrivateProfileStringW(s->key,L"v24",vbuf,file);
}

static void processWorldSelectTick(BYTE *game);

static int p4ResolveTravelItems(void){
    if(g_travelProbeDone) return g_travelItemIds[TRAVEL_SPIKES].resolved;
    if(!g_origFormatItemName || !g_formatItemNameSelf) return 0;
    // Glider (24,1), Boat (24,2), Reins (24,3) are already verified; scan broadly for ClimbingSpikes
    BYTE probe[0xA0];
    int found = 0;
    for(int i = 0; i < TRAVEL_COUNT; i++) if(g_travelItemIds[i].resolved) found++;
    __try {
        for(BYTE cat = 10; cat <= 31 && !g_travelItemIds[TRAVEL_SPIKES].resolved; cat++){
            if(cat == 11 || cat == 21 || cat == 23) continue; // skip ingredients/pets/artifacts
            for(int id = 0; id <= 31 && !g_travelItemIds[TRAVEL_SPIKES].resolved; id++){
                memset(probe, 0, sizeof probe);
                probe[0] = cat;
                *(int*)(probe + 4) = id;
                RarityWStr ws;
                memset(&ws, 0, sizeof ws);
                g_origFormatItemName(g_formatItemNameSelf, &ws, probe);
                const wchar_t *txt = rarityWStrData(&ws);
                if(!txt || ws.size == 0 || ws.size > 96) continue;
                if(cat == 24 && id >= 4 && id <= 20){
                    report("p4 cat24 probe id", (unsigned)id);
                }
                if(wcsstr(txt, L"เหล็กปีนเขา") || wcsstr(txt, L"ปีนเขา") ||
                   wcsstr(txt, L"Climbing") || wcsstr(txt, L"Spikes")){
                    g_travelItemIds[TRAVEL_SPIKES].resolved = 1;
                    g_travelItemIds[TRAVEL_SPIKES].cat = cat;
                    g_travelItemIds[TRAVEL_SPIKES].id = id;
                    found++;
                    report("p4 travel resolved spikes (cat*100+id)", (unsigned)((int)cat * 100 + id));
                }
            }
        }
        g_travelProbeDone = 1;
        report("p4 travel probe finished found", (unsigned)found);
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        report("p4 travel probe exception", 1);
        return 0;
    }
    return g_travelItemIds[TRAVEL_SPIKES].resolved;
}

// Insert real Special travel item directly into player->inventory_tabs[1] (SpecialsTab)
// Returns: 1=added new, 2=already in SpecialsTab (synced), -1=no alloc/invalid, -2=not resolved, -3=exception
static int p4GiveTravelItemDirect(BYTE *player, unsigned idx, BYTE *outCat, int *outId){
    if(!player || idx >= TRAVEL_COUNT || !g_isGameExe || !g_gameBase) return -1;
    if(!g_travelItemIds[idx].resolved) p4ResolveTravelItems();
    if(!g_travelItemIds[idx].resolved) return -2;
    BYTE cat = g_travelItemIds[idx].cat;
    int id = g_travelItemIds[idx].id;
    if(outCat) *outCat = cat;
    if(outId) *outId = id;
    P4AllocFn gameNew = (P4AllocFn)(g_gameBase + 0x392BAC);
    int rc = p4GiveSpecialItemToTab(player, cat, id, gameNew);
    return rc == -2 ? -3 : rc;
}

static void syncNativePlasmaHost(BYTE *game,int inWorldNow);

static void waveTick(BYTE *game,BYTE *p);
static volatile LONG g_tickLockTid;
static void tick(Mod *m,BYTE *game){
    int doMotionTick=0,motionBlocked=1;
    RadarState motionRadar={0};
    ULONGLONG motionNow=0;
    BYTE *chat=active && game ? *(BYTE**)(game+0x118+0x280) : NULL;
    LONG isChat=(chat && chat[0x1D8])?1:0;
    InterlockedExchange(&chatActive,isChat);
    if(isChat){InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);}
    if(!active)return;
    processWorldSelectTick(game);
    int inMenu=menuVisible(game);
    BYTE *world=!inMenu?*(BYTE**)(game+8):NULL;
    BYTE *p=world?*(BYTE**)(world+0x448):NULL;
    unsigned level=p&&p[0x958]?(retouch?retouchLevelOnly(p):*(unsigned*)(p+0x144)):0;
    InterlockedExchange(&g_titleScreenVisible,(!p && inMenu && titleScreenVisible(game))?1:0);
    InterlockedExchange(&inventoryCoversMap,inventoryOpen(game));
    syncNativeMiniMap(game,(!inMenu && p && level && level<=MAX_LEVEL)?1:0);
    syncNativePlasmaHost(game,(!inMenu && p && level && level<=MAX_LEVEL)?1:0);
    updateMiniMap(game,world,level && level<=MAX_LEVEL?p:NULL);
    unsigned night=0;
    if(world){
        __try {
            float wt=*(float*)(world+0x0C);
            if(wt>=0.0f && wt<86400000.0f)night=(wt<21600000.0f || wt>=64800000.0f);
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    State next={0};
    if(p && level && level<=MAX_LEVEL && p[0x958]){
        next.player=p;next.cls=p[0x14c];
        next.spec=p[0x14d]?1u:0u;next.lastGameSpec=next.spec;
        next.race=decodePlayableRace(*(unsigned*)(p+0x64));
        next.isNight=night;next.base=next.level=level;
        int n=retouch?swprintf(next.key,80,L"Retouch-class%u-",p[0x14c]):swprintf(next.key,80,L"slot%d-class%u-",*(int*)(game+0x2264),p[0x14c]);
        for(int i=0;i<16&&p[0x958+i];i++)n+=swprintf(next.key+n,80-n,L"%02X",p[0x958+i]);
    }
    AcquireSRWLockExclusive(&lock);
    InterlockedExchange(&g_tickLockTid,(LONG)GetCurrentThreadId());
    if(!next.player){
        if(opened!=PANEL_WORLDS && InterlockedExchange(&opened,PANEL_NONE))InterlockedExchange(&needCursorRestore,1);
        resetVanillaUltWatch();
        g_xWasDown=0;
    }
    int charChanged=(next.player!=state.player || next.cls!=state.cls || wcscmp(next.key,state.key));
    if(charChanged || !next.player){
        floatsReset();motionReset();
        hitReset();lwReset();ancientReset();sneakReset(next.player);
        InterlockedExchange(&pendingSpiritCmd,0);
        InterlockedExchange(&pendingP4Cmd,0);
    }
    if(next.player && (floatingText || (combatFxDetail&&motionFlags)) && !retouch && !g_wgMpClientBypass)floatsCamera(game);
    huntSync(&huntSession,next.player && !retouch?next.key:NULL,g_activeWorldId,GetTickCount64());
    int shiftDown=(GetAsyncKeyState(VK_LSHIFT)&0x8000)!=0;
    int canShift=shiftDown || gesture.down;
    canShift=canShift && !retouch && next.player && !charChanged && owner && GetForegroundWindow()==owner &&
        !opened && !chatActive && !inventoryCoversMap && !game[0x668] && !gameWindowOpenExceptMapOverlay(game,1) &&
        !((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_MENU)|GetAsyncKeyState(VK_TAB)|
           GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN))&0x8000);
    if(shiftEvent(&gesture,GetTickCount64(),shiftDown,canShift))InterlockedExchange(&dashRequest,1);
    static int vHeld,zHeld;
    static ULONGLONG lastNovaInput,lastSkillZInput;
    int noMod=!((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_MENU))&0x8000);
    int vDown=g_isGameExe && (GetAsyncKeyState(modernKey(1))&0x8000);
    int zDown=g_isGameExe && (GetAsyncKeyState(modernKey(0))&0x8000);
    int novaRequested=InterlockedExchange(&pendingNova,0) || (vDown && !vHeld && noMod);
    int skillZRequested=InterlockedExchange(&pendingSkillZ,0) || (zDown && !zHeld && noMod);
    vHeld=vDown;
    zHeld=zDown;
    if(inventoryCoversMap){
        wildMarkInventoryOpen();
        beastReset();
    }
    if(charChanged){
        memset(legendHands,0,sizeof legendHands);
        InterlockedExchange64(&legendPending,0);
        InterlockedExchange64(&wildMovie,0);
        wildResetPets();
        beastReset();
    }
    if(charChanged || next.base!=state.base){
        if(next.player){
            migrateFromRetouchIfNeeded(&next);
            readXP(&next);load(&next);loadHomeRegion(&next);loadNpcQuests(&next);
            if(next.hasSavedSpec){
                // Sync saved specialization directly to real Creature::entity_data.specialization (+0x14D)!
                __try { p[0x14d]=(BYTE)(next.spec?1:0); } __except(EXCEPTION_EXECUTE_HANDLER){}
                next.lastGameSpec=next.spec;
            }
            if(next.key[0] && wcscmp(next.key,cachedStatKey)==0){
                next.maxHP=cachedMaxHP;
                next.power=cachedPower;
                next.magic=cachedMagic;
            }
            next.combo=*(unsigned*)(p+0x70);
            if(charChanged && retouch)syncRetouchLogEOF();
            report("character level",next.level);
        }
        state=next;report("level",next.level);
        if(!state.player)contractCharacter[0]=0;
        if(state.player && !retouch){
            if(!inventoryCoversMap)syncRegionUnlock(&state,p);
            ensureStashLoaded();
            ensureRecipesLoaded(state.key);
            refreshSetBonuses(&state,p);
            state.stashCount=stashUsedCount(&g_stash);
            state.recipeCount=g_recipes.count;
            state.hasPetActive=playerHasActivePet(p);
            SpiritSummary sp={0}; spiritInspectHands(p,&sp);
            state.spiritTotal=sp.total; state.spiritFire=sp.fire; state.spiritIce=sp.ice; state.spiritWind=sp.wind; state.spiritUnholy=sp.unholy;
            applyAdventureSkillsToCreature(p,state.level,&state.p4);
            applyLanternToCreature(p,&state.p4);
        }
        awakenVisualsRestore(&g_awakenVis,next.player);
        memset(&g_awakenVis,0,sizeof g_awakenVis);
        if(state.player && world){
            __try { state.worldSeed=*(int*)(world+0x220); } __except(EXCEPTION_EXECUTE_HANDLER){}
            state.curBiome=queryCurrentBiome(world,state.regX,state.regY);
        }
    }else if(next.player){
        state.isNight=night;
        state.race=next.race;
        if(world){
            __try { state.worldSeed=*(int*)(world+0x220); } __except(EXCEPTION_EXECUTE_HANDLER){}
        }
        // Apply pending specialization switch from [P] directly into real Creature (+0x14D), or detect Guild Master switch!
        LONG spReq=InterlockedExchange(&pendingSpecSync,0);
        if(spReq>0){
            unsigned targetSp=(spReq==2)?1u:0u;
            __try {
                if((p[0x14d]?1u:0u)!=targetSp){
                    p[0x14d]=(BYTE)targetSp;
                    wchar_t msg[180];
                    swprintf(msg,180,L"[ThaiRPG] เปลี่ยนสายอาชีพจริงเป็น: %ls (%ls) แล้ว!",
                             specTitle(state.cls,targetSp),specSubDesc(state.cls,targetSp));
                    queueChat(msg,0.48f,0.95f,1.0f);
                    report("specialization switched",targetSp);
                }
            }__except(EXCEPTION_EXECUTE_HANDLER){}
            state.spec=targetSp;
            state.lastGameSpec=targetSp;
        }else{
            unsigned curGameSp=p[0x14d]?1u:0u;
            if(curGameSp!=state.lastGameSpec){
                state.lastGameSpec=curGameSp;
                state.spec=curGameSp;
                WritePrivateProfileStringW(state.key,L"spec",curGameSp?L"1":L"0",file);
            }
        }
        warpTick(game,world,p);
        lwSync(&state,p,GetTickCount64());
        int sneakBlocked=opened || chatActive || inventoryCoversMap || game[0x668] ||
            !owner || GetForegroundWindow()!=owner || gameWindowOpenExceptMapOverlay(game,1);
        doMotionTick=1;
        motionRadar=state.radar;
        motionBlocked=sneakBlocked;
        motionNow=GetTickCount64();
        hitObserve(&state,world,p,motionNow);
        sneakTick(&state,world,p,motionNow,(GetAsyncKeyState('G')&0x8000)!=0,sneakBlocked);
        playerTick(&state,p);
        static SprintPose dashPose;
        uint64_t dashTime=GetTickCount64();
        if(dashPose.applied)sprintPoseStep(&dashPose,p,dashTime,0,0,0);
        tickSprint(&state,p,game);
        tickDash(&state,p,game,charChanged);
        if(dashRun.active && !retouch){
            int attack=(GetAsyncKeyState(VK_LBUTTON)|GetAsyncKeyState(VK_RBUTTON)|
                        GetAsyncKeyState('Q')|GetAsyncKeyState('R')|GetAsyncKeyState(VK_XBUTTON2))&0x8000;
            uint64_t elapsed=GetTickCount64()-dashRun.motion.start;
            int applied=sprintPoseStep(&dashPose,p,dashTime,2,attack?3:0,
                                       (float)elapsed/dashConfig.durationMs);
            if(!dashRun.sent)report("Dash pose (1 applied)",applied);
        }
        if(retouch)pollRetouchKills(&state,p);
        else if(!inventoryCoversMap)syncRegionUnlock(&state,p);

        // Scan for nearby Town Blacksmith NPC (250ms) and Boss Bar / Mythic Radar / Enrage (250ms)
        ULONGLONG now=GetTickCount64();
        if(now>=state.lastSmithScan){
            state.lastSmithScan=now+250;
            state.nearSmith=findNearbyBlacksmith(world,p,game);
            state.curBiome=queryCurrentBiome(world,state.regX,state.regY);
        }
        if(now>=state.lastNpcFindScan){
            state.lastNpcFindScan=now+250;
            setSpawnBoostWorld(g_activeWorldId);
            scanNearbyQuestNpcs(&state,world,p);
        }
        if(now>=state.lastMobScan){
            state.lastMobScan=now+250;
            lw.camp=0;
            scanNearbyMonsters(world,p,state.zoneRing,&state.radar);
            if(!opened && !chatActive && !game[0x668])lwAuto(now);
            trackWildNpc(&state);
            if(g_isGameExe && wsTravelProbe && now>=wsTravelProbe){
                wsTravelProbe=0;
                report("world travel host running",game[0xC38]);
                report("world travel host creatures",(unsigned)*(size_t*)(game+0x6F0+0x48));
                report("world travel client creatures",(unsigned)*(size_t*)(world+0x48));
            }
        }
        nqPollSpeech(&state,game,p);
        nqPollSounds(&state,p);
        if(!retouch){readHand(&state,p,5);readHand(&state,p,6);}
        if(!retouch){
            ULONGLONG nowAw=GetTickCount64();
            if(strcmp(ancient.world,g_activeWorldId)){
                state.activeUntil=0;
                awakenVisualsRestore(&g_awakenVis,p);
            }
            ancientTick(&state,p,nowAw,mCfg.difficulty,opened || chatActive || inventoryCoversMap || game[0x668],ancientPulse);
            if(!wingProbed && awakenVisualsEnabled && nowAw<state.activeUntil && !g_wgMpClientBypass && g_gameBase && g_isGameExe){
                wingProbed=1;
                awakeningWing=wingFromFactory((WingFactory)(g_gameBase+0x53E80));
                report("awakening native wing model",awakeningWing);
            }
            awakenVisualsStep(&g_awakenVis,p,nowAw,nowAw<state.activeUntil && !g_wgMpClientBypass);
            LONG spReq=InterlockedExchange(&pendingSpiritCmd,0);
            if(spReq>0){
                int slot=(int)((spReq>>8)&0xFF);
                int op=(int)(spReq&0xFF);
                if(slot==5 || slot==6){
                    BYTE *it=p+0x278+(slot+1)*0xA0;
                    if(op==9){
                        unsigned removed=spiritClearItem(it);
                        wchar_t sm[160];
                        swprintf(sm,160,L"[วิญญาณอาวุธ] ล้างก้อนวิญญาณ %u ก้อนออกจาก%lsแล้ว",removed,forgeSlotNames[slot]);
                        queueChat(sm,0.75f,0.90f,1.0f);
                        if(removed)queueSound(SFX_PICKUP);
                    }else if(op>=1 && op<=4){
                        int elem=op-1;
                        unsigned beforeN=(unsigned)it[ITEM_OFF_NUM_SPIRITS];
                        unsigned cost=spiritInfuseCost(beforeN);
                        unsigned afterN=0;
                        int rc=spiritInfuseItem(it,elem,playerWallet(p),&afterN);
                        wchar_t sm[180];
                        if(rc==1){
                            state.gold=*playerWallet(p);
                            swprintf(sm,180,L"[วิญญาณอาวุธ] ฝัง %ls ลง%ls สำเร็จ! (%u/32 ก้อน • ใช้ %u ทอง)",
                                     spiritElemName(elem),forgeSlotNames[slot],afterN,cost);
                            queueChat(sm,0.45f,0.95f,1.0f);
                            queueSound(SFX_UPGRADE);
                            report("spirit infused",(unsigned)((elem<<8)|afterN));
                        }else if(rc==-1){
                            queueChat(L"[วิญญาณอาวุธ] อาวุธชิ้นนี้ฝังครบสูงสุด 32/32 ก้อนแล้ว",1.0f,0.82f,0.40f);
                        }else if(rc==-2){
                            swprintf(sm,180,L"[วิญญาณอาวุธ] ทองไม่พอ (ต้องการ %u ทองสำหรับก้อนที่ %u)",cost,beforeN+1u);
                            queueChat(sm,1.0f,0.48f,0.42f);
                        }else{
                            swprintf(sm,180,L"[วิญญาณอาวุธ] ไม่พบอาวุธในช่อง%ls กรุณาสวมใส่ก่อนฝัง",forgeSlotNames[slot]);
                            queueChat(sm,1.0f,0.65f,0.40f);
                        }
                    }
                    readHand(&state,p,5); readHand(&state,p,6);
                    SpiritSummary sp={0}; spiritInspectHands(p,&sp);
                    state.spiritTotal=sp.total; state.spiritFire=sp.fire; state.spiritIce=sp.ice; state.spiritWind=sp.wind; state.spiritUnholy=sp.unholy;
                }
            }
        }
        if(opened==PANEL_FORGE){
            castleAdvance(&state,1,0);
            refreshForgeSnapshot(&state,p);
            if(!state.nearSmith){
                if(InterlockedCompareExchange(&opened,PANEL_NONE,PANEL_FORGE)==PANEL_FORGE){
                    InterlockedExchange(&needCursorRestore,1);
                }
            }
        }
        LONG fSlot=InterlockedExchange(&pendingForgeSlot,-1);
        if(!retouch && opened==PANEL_FORGE && fSlot>=0 && fSlot<2*FORGE_SLOTS)
        {
            unsigned before=state.stats.upgrades;
            executeForgeUpgrade(&state,p,fSlot%FORGE_SLOTS,fSlot>=FORGE_SLOTS);
            if(state.stats.upgrades!=before)jobEvent(&state,NQ_SMITH);
        }
        if(legendEnabled)legendTick(&state,p,charChanged || fSlot>=0 || inventoryCoversMap);
        if(!retouch){
            applyAdventureSkillsToCreature(p,state.level,&state.p4);
            applyLanternToCreature(p,&state.p4);
            static ULONGLONG lastP34Scan;
            ULONGLONG nowP34=GetTickCount64();
            if(!inventoryCoversMap && nowP34>=lastP34Scan){
                lastP34Scan=nowP34+500;
                ensureStashLoaded();
                ensureRecipesLoaded(state.key);
                wchar_t rPath[MAX_PATH]; buildRecipePath(rPath,MAX_PATH,file,state.key);
                unsigned newRec=recipeScanAndLearn(p,&g_recipes,rPath);
                if(newRec){
                    wchar_t rmsg[140];
                    swprintf(rmsg,140,L"[สูตรถาวร] บันทึกสูตรคราฟต์ใหม่ %u สูตร (รวม %u สูตร ใช้ได้ทุกโลก)",newRec,(unsigned)g_recipes.count);
                    queueChat(rmsg,0.45f,0.95f,0.85f);
                }
                refreshSetBonuses(&state,p);
                {
                    SpiritSummary sp={0}; spiritInspectHands(p,&sp);
                    state.spiritTotal=sp.total; state.spiritFire=sp.fire; state.spiritIce=sp.ice; state.spiritWind=sp.wind; state.spiritUnholy=sp.unholy;
                }
                state.stashCount=stashUsedCount(&g_stash);
                state.recipeCount=g_recipes.count;
                state.hasPetActive=playerHasActivePet(p);
                if(!g_travelProbeDone && g_formatItemNameSelf) p4ResolveTravelItems();
            }
            LONG p3=InterlockedExchange(&pendingP3Cmd,0);
            if(p3){
                ensureStashLoaded();
                ensureRecipesLoaded(state.key);
                wchar_t sPath[MAX_PATH]; buildStashPath(sPath,MAX_PATH,file);
                wchar_t rPath[MAX_PATH]; buildRecipePath(rPath,MAX_PATH,file,state.key);
                if(p3>=1 && p3<=STASH_SLOTS){
                    int rc=stashWithdrawToBag(p,(int)(p3-1),&g_stash,sPath);
                    report("p3 stash withdraw slot",(unsigned)(p3-1));
                    reportI("p3 stash withdraw rc",rc);
                    if(rc==1){
                        state.stashCount=stashUsedCount(&g_stash);
                        queueSound(SFX_PICKUP);
                        queueChat(L"[คลังกลาง] ถอนไอเทมเข้ากระเป๋าอุปกรณ์เรียบร้อยแล้ว",0.45f,0.95f,0.75f);
                    }else if(rc==-1){
                        queueChat(L"[คลังกลาง] กระเป๋าอุปกรณ์เต็ม ไม่สามารถถอนได้",1.0f,0.55f,0.35f);
                    }
                }else if(p3>=1000 && p3<1000+BAG_SCAN_LIMIT){
                    int rc=stashDepositFromBag(p,(int)(p3-1000),&g_stash,sPath);
                    report("p3 stash deposit bagSlot",(unsigned)(p3-1000));
                    reportI("p3 stash deposit rc",rc);
                    if(rc==1){
                        state.stashCount=stashUsedCount(&g_stash);
                        queueSound(SFX_UPGRADE);
                        queueChat(L"[คลังกลาง] ฝากไอเทมเข้าคลังกลางข้ามโลกเรียบร้อยแล้ว",0.45f,0.95f,0.85f);
                    }else if(rc==-1){
                        queueChat(L"[คลังกลาง] คลังกลางเต็ม (24/24 ช่อง)",1.0f,0.55f,0.35f);
                    }
                }else if(p3==2001){
                    unsigned got=recipeScanAndLearn(p,&g_recipes,rPath);
                    state.recipeCount=g_recipes.count;
                    report("p3 recipe scan learned",got);
                    report("p3 recipe vault total",g_recipes.count);
                    wchar_t m2[140];
                    swprintf(m2,140,got?L"[สูตรถาวร] สแกนและบันทึกเพิ่ม %u สูตร (รวม %u)":L"[สูตรถาวร] สูตรทั้งหมดในกระเป๋าถูกบันทึกครบแล้ว (%u สูตร)",got?got:(unsigned)g_recipes.count,(unsigned)g_recipes.count);
                    queueChat(m2,0.55f,0.92f,1.0f);
                }else if(p3==2002){
                    unsigned rest=recipeRestoreMissing(p,&g_recipes);
                    report("p3 recipe restore count",rest);
                    wchar_t m2[140];
                    swprintf(m2,140,rest?L"[สูตรถาวร] เรียกคืนสูตรคราฟต์ลงกระเป๋า %u สูตร":L"[สูตรถาวร] ไม่มีสูตรที่ขาดหาย หรือกระเป๋าเต็ม",rest);
                    queueChat(m2,rest?0.45f:1.0f,rest?0.95f:0.70f,rest?0.75f:0.35f);
                    if(rest)queueSound(SFX_PICKUP);
                }
            }
            LONG p4=InterlockedExchange(&pendingP4Cmd,0);
            if(p4){
                int *goldPtr=(int*)(p+0xAAC);
                int curGold=0;
                __try { curGold=*goldPtr; } __except(EXCEPTION_EXECUTE_HANDLER){ curGold=0; }
                if(p4>=1 && p4<=ADV_COUNT){
                    unsigned idx=(unsigned)(p4-1);
                    unsigned cost=advUpgradeCost(state.p4.advRank[idx]);
                    if(idx==ADV_DIVE && state.level<advUnlockLevels[ADV_DIVE]){
                        queueChat(L"[ดำน้ำ] ปลดล็อกที่เลเวล 5",1.f,.8f,.4f);
                    }else if(state.p4.advRank[idx]>=ADV_MAX_RANK){
                        queueChat(L"[ผจญภัย] ทักษะนี้ถึงระดับสูงสุดแล้ว (10/10)",1.0f,0.85f,0.40f);
                    }else if(curGold<(int)cost){
                        wchar_t m2[140]; swprintf(m2,140,L"[ผจญภัย] ทองไม่พอสำหรับอัป %ls (ต้องการ %u ทอง)",advSkillNames[idx],cost);
                        queueChat(m2,1.0f,0.55f,0.35f);
                    }else{
                        __try { *goldPtr=curGold-(int)cost; } __except(EXCEPTION_EXECUTE_HANDLER){}
                        state.p4.advRank[idx]++;
                        state.gold=curGold-(int)cost;
                        savePillar4Ini(&state.p4,state.key,file);
                        applyAdventureSkillsToCreature(p,state.level,&state.p4);
                        report("p4 adv upgrade (idx*100+rank)",idx*100u+state.p4.advRank[idx]);
                        queueSound(SFX_SKILL_UP);
                        wchar_t m2[140]; swprintf(m2,140,L"[ผจญภัย] อัป %ls เป็นระดับ %u/10 สำเร็จ!",advSkillNames[idx],state.p4.advRank[idx]);
                        queueChat(m2,0.45f,0.95f,0.75f);
                    }
                }else if(p4>=11 && p4<=10+TRAVEL_COUNT){
                    unsigned idx=(unsigned)(p4-11);
                    int alreadyOwned=(state.p4.travelOwnedMask & (1u<<idx))!=0;
                    report("p4 travel cmd (idx*10+owned)",idx*10u+(unsigned)alreadyOwned);
                    report("p4 travel specials_tab count",p4CountSpecialsTab(p));
                    if(!alreadyOwned && !state.nearSmith){
                        report("p4 travel blocked nearSmith",0);
                        queueChat(L"[ร้านเดินทาง] กรุณาเข้าใกล้ NPC ร้านค้าในเมือง (≤ 14 บล็อก) เพื่อซื้ออุปกรณ์เดินทาง",1.0f,0.72f,0.35f);
                    }else if(!alreadyOwned && curGold<(int)travelShopPrice(idx,state.zoneRing)){
                        report("p4 travel blocked gold",travelShopPrice(idx,state.zoneRing));
                        wchar_t m2[140]; swprintf(m2,140,L"[ร้านเดินทาง] ทองไม่พอ (ราคา %u ทอง)",travelShopPrice(idx,state.zoneRing));
                        queueChat(m2,1.0f,0.55f,0.35f);
                    }else{
                        BYTE giveCat=0; int giveId=0;
                        int giveRc=p4GiveTravelItemDirect(p,idx,&giveCat,&giveId);
                        report("p4 travel give item (cat*100+id)",(unsigned)((int)giveCat*100+giveId));
                        reportI("p4 travel give rc (1=new 2=exists -1=inv -2=noresolve -3=exc)",giveRc);
                        report("p4 travel specials_tab after",p4CountSpecialsTab(p));
                        if(giveRc==1 || giveRc==2){
                            if(!alreadyOwned){
                                int gTmp=curGold;
                                int rc=buyTravelPass(&state.p4,&gTmp,idx,state.zoneRing);
                                if(rc==1){
                                    __try { *goldPtr=gTmp; } __except(EXCEPTION_EXECUTE_HANDLER){}
                                    state.gold=gTmp;
                                    savePillar4Ini(&state.p4,state.key,file);
                                    applyAdventureSkillsToCreature(p,state.level,&state.p4);
                                }
                            }
                            queueSound(SFX_PICKUP);
                            wchar_t m2[180];
                            if(giveRc==2){
                                swprintf(m2,180,L"[ร้านเดินทาง] มี %ls อยู่ในช่องของพิเศษแล้ว (ซิงก์โซนปัจจุบันเรียบร้อย)",travelItemNames[idx]);
                            }else{
                                swprintf(m2,180,alreadyOwned
                                    ?L"[ร้านเดินทาง] ส่ง %ls เข้าช่องของพิเศษแล้ว (ฟรี)! เปิดกระเป๋า [I] ตรวจดูได้เลย"
                                    :L"[ร้านเดินทาง] ซื้อ %ls สำเร็จ! เพิ่มเข้าช่องของพิเศษแล้ว เปิดกระเป๋า [I] ใช้ได้ทันที",
                                    travelItemNames[idx]);
                            }
                            queueChat(m2,0.45f,0.95f,0.85f);
                        }else if(giveRc==-2){
                            queueChat(L"[ร้านเดินทาง] กรุณาเปิดกระเป๋า [I] สัก 1 ครั้งก่อน เพื่อให้เกมโหลดรหัสไอเทม (ยังไม่หักทอง)",1.0f,0.75f,0.35f);
                        }else{
                            queueChat(L"[ร้านเดินทาง] เพิ่มไอเทมไม่สำเร็จ กรุณาส่ง Mods\\LevelPoints.log (ยังไม่หักทอง)",1.0f,0.45f,0.35f);
                        }
                    }
                }else if(p4>=21 && p4<21+PET_SPEC_COUNT){
                    state.p4.petSpec=(unsigned)(p4-21);
                    savePillar4Ini(&state.p4,state.key,file);
                    report("p4 pet spec",state.p4.petSpec);
                    queueSound(SFX_SKILL_UP);
                    wchar_t m2[180],pet[96],bond[96];
                    petPreview(&state.p4,state.p4.petSpec,pet,bond);
                    swprintf(m2,180,L"[%ls] %ls • สายใยเมื่อเรียกออกมา: %ls",petSpecNames[state.p4.petSpec],pet,bond);
                    queueChat(m2,0.55f,0.95f,0.85f);
                }else if(p4==31){
                    int gTmp=curGold;
                    int rc=upgradeLantern(&state.p4,&gTmp);
                    reportI("p4 lantern upgrade rc",rc);
                    if(rc==1){
                        __try { *goldPtr=gTmp; } __except(EXCEPTION_EXECUTE_HANDLER){}
                        state.gold=gTmp;
                        savePillar4Ini(&state.p4,state.key,file);
                        applyLanternToCreature(p,&state.p4);
                        report("p4 lantern tier",state.p4.lanternTier);
                        queueSound(SFX_UPGRADE);
                        wchar_t m2[160]; swprintf(m2,160,L"[ตะเกียง] อัปเกรดเป็น %ls (รัศมีแสง %d) สำเร็จ!",lanternTierNames[state.p4.lanternTier],lanternRadiusTable[state.p4.lanternTier]);
                        queueChat(m2,1.0f,0.88f,0.42f);
                    }else if(rc==-1){
                        wchar_t m2[140]; swprintf(m2,140,L"[ตะเกียง] ทองไม่พอ (ต้องการ %u ทอง)",lanternUpgradeCost(state.p4.lanternTier));
                        queueChat(m2,1.0f,0.55f,0.35f);
                    }
                }else if(p4==32){
                    state.p4.lanternOn=state.p4.lanternOn?0u:1u;
                    savePillar4Ini(&state.p4,state.key,file);
                    if(state.p4.lanternOn)applyLanternToCreature(p,&state.p4);
                    report("p4 lantern toggle",state.p4.lanternOn);
                    queueChat(state.p4.lanternOn?L"[ตะเกียง] เปิดแสงสว่างตะเกียงแล้ว":L"[ตะเกียง] ปิดแสงสว่างตะเกียงแล้ว",1.0f,0.88f,0.45f);
                }
            }
        }
    }
    if(next.player){
        repositionXpAndGoldHud(game);
        if(novaRequested && !charChanged && !retouch && g_isGameExe && g_gameBase &&
           !opened && !chatActive && (!owner || GetForegroundWindow()==owner)){
            ULONGLONG inputTime=GetTickCount64();
            if(inputTime-lastNovaInput>=150){
                lastNovaInput=inputTime;
                if(game[0x668] || gameWindowOpenExceptMapOverlay(game,1))
                    report("signature blocked by menu",1);
                else {
                    report("signature key",state.level);
                    castSignatureSkill(&state,world,p,inputTime,(NovaAlloc)(g_gameBase+0x392BAC));
                }
            }
        }
        if(skillZRequested && !charChanged && !retouch && g_isGameExe && g_gameBase &&
           !opened && !chatActive && (!owner || GetForegroundWindow()==owner)){
            ULONGLONG inputTime=GetTickCount64();
            if(inputTime-lastSkillZInput>=150){
                lastSkillZInput=inputTime;
                if(game[0x668] || gameWindowOpenExceptMapOverlay(game,1))
                    report("skill Z blocked by menu",1);
                else {
                    report("skill Z key",state.level);
                    castTacticalSkill(&state,world,p,inputTime,(NovaAlloc)(g_gameBase+0x392BAC));
                }
            }
        }
        pollActiveSkillHotkey();
        if(InterlockedExchange(&pendingActiveSkill,0) && !opened && !chatActive && !game[0x668] && !gameWindowOpenExceptMapOverlay(game,1))triggerActiveSkill(&state,p);
        monitorVanillaUltimate(&state,game,p);
    }
    InterlockedExchangePointer(&characterWidget,next.player?*(void**)(game+0x118+0x220):NULL);
    // Keep sampling widget visibility for diagnostics, but never hide the level HUD in-world.
    InterlockedExchange(&hudBlocked,next.player?gameWindowOpenExceptMapOverlay(game,0):1);
    showHud=1;
    InterlockedExchange(&inWorld,next.player!=NULL);
    InterlockedExchange(&g_tickLockTid,0);
    ReleaseSRWLockExclusive(&lock);

    // Run after releasing lock: Creature::GetCastingDelay (0x4EAD0) calls Creature::GetHaste (0x66460),
    // which invokes Mod::vt[15] -> bonus() -> AcquireSRWLockShared(&lock).
    if(doMotionTick && !charChanged)motionTick(world,p,&motionRadar,motionNow,motionBlocked);
    waveTick(game,next.player);
    if(next.player)flushGameEvents(game);
}

static int isLocalPlayer(const BYTE *entity,const BYTE *local){
    if(entity==local)return 1;
    if(entity[0x60]!=PLAYER)return 0;
    uint64_t id=*(const uint64_t*)(entity+8);
    if(id!=*(const uint64_t*)(local+8))return 0;
    if(id && id!=UINT64_MAX)return 1;
    return local[0x958] && entity[0x14c]==local[0x14c] &&
        !strncmp((const char*)entity+0x958,(const char*)local+0x958,16);
}
static void skipped(const char *why,unsigned kind){
    static volatile LONG count;
    if(InterlockedIncrement(&count)<=100)report(why,kind);
}
static void onDeath(Mod *m,BYTE *game,BYTE *target,BYTE *attacker){
    if(!active||retouch||!inWorld)return;
    if(!game||!target||!attacker){skipped("death missing game, target or attacker",0);return;}
    BYTE *world=*(BYTE**)(game+8);
    BYTE *local=world?*(BYTE**)(world+0x448):NULL;
    if(!local){skipped("death before local player",0);return;}
    if(target==attacker||isLocalPlayer(target,local)){skipped("self death",0);return;}
    // Always clear boss enrage & Titan scale cache when any hostile boss dies (even from NPC / environmental damage)
    if(target[0x60]==HOSTILE && (*(const unsigned*)(target+0x80)&(NAMED_BOSS|BOSS|MINI_BOSS))){
        uint64_t tid=*(const uint64_t*)(target+8);
        clearBossEnraged(tid);
        titanScaleRestore(target,tid);
    }
    if(target[0x60]==PET){skipped("pet target",target[0x60]);return;}
    int byPlayer=isLocalPlayer(attacker,local);
    int byPet=0;
    if(!byPlayer && attacker[0x60]==PET){
        __try {
            int64_t dx=*(const int64_t*)(attacker+0x10)-*(const int64_t*)(local+0x10); if(dx<0)dx=-dx;
            int64_t dy=*(const int64_t*)(attacker+0x18)-*(const int64_t*)(local+0x18); if(dy<0)dy=-dy;
            if(dx<=90LL*65536LL && dy<=90LL*65536LL)byPet=1;
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    if(!byPlayer && !byPet){skipped("other attacker type",attacker[0x60]);return;}
    unsigned amount=killReward(target);
    if(!amount){skipped("excluded target type",target[0x60]);return;}
    AcquireSRWLockExclusive(&lock);
    int goldBefore=*playerWallet(local);
    if(beastEnabled)beastKill(local,target,attacker,byPlayer);
    if(state.player!=local)skipped("player not initialized",0);
    else if(state.level>=MAX_LEVEL){
        skipped("level cap",state.level);
        unsigned r=state.zoneRing;
        MobInfo mi=classifyMonster(target,r);
        huntSync(&huntSession,state.key,g_activeWorldId,GetTickCount64());
        huntRecord(&huntSession,0,mCfg.enableAffixes?(mi.tier>=MOB_ELITE):eliteMob(target),mi.isBoss,byPet);
        contractKill(&state,local,mCfg.enableAffixes?(mi.tier>=MOB_ELITE):eliteMob(target),mi.isBoss,byPet,mi.tier);
        villageKill(&state,target[0x60],mi.isBoss);
        lwKill(target,mCfg.enableAffixes?(mi.tier>=MOB_ELITE):eliteMob(target),mi.isBoss,GetTickCount64());
        ancientBoss(mi.isBoss);
        bossStone(&state,mi.isBoss);
        tryAwardRarityDrop(local, mi.tier==MOB_MYTHIC, mi.isBoss, r);
    }
    else {
        unsigned r=state.zoneRing;
        MobInfo mi=classifyMonster(target,r);
        uint64_t exp64=(uint64_t)amount*multiplier*zoneExpPct(r)/100u;
        exp64=exp64*difficultyExpPct(mCfg.difficulty)/100u;
        unsigned gemExtra=zoneGemBonus(r);
        int isEliteOrHigher=mCfg.enableAffixes?(mi.tier>=MOB_ELITE):eliteMob(target);
        if(mi.tier==MOB_ELITE){
            exp64=exp64*mCfg.eliteExpPct/100u;
        }else if(mi.tier==MOB_CHAMPION){
            exp64=exp64*mCfg.champExpPct/100u;
            gemExtra+=12;
        }else if(mi.tier==MOB_MYTHIC){
            exp64=exp64*mCfg.mythicExpPct/100u;
            gemExtra+=30;
        }
        exp64=exp64*(isEliteOrHigher||mi.isBoss?NQ_KILL_ELITE_EXP_PCT:NQ_KILL_EXP_PCT)/100u;
        unsigned expAmt=(unsigned)min(10000000ULL,exp64);
        unsigned finalExp=awardKillFull(&state,expAmt,isEliteOrHigher,0,gemExtra);
        if(state.spiritTotal>0){
            SpiritSummary sp={state.spiritTotal,state.spiritFire,state.spiritIce,state.spiritWind,state.spiritUnholy};
            floatSpirit(local,spiritTriggerProcs(local,NULL,&sp,state.maxHP,0.f,NULL));
        }
        huntSync(&huntSession,state.key,g_activeWorldId,GetTickCount64());
        huntRecord(&huntSession,finalExp,isEliteOrHigher,mi.isBoss,byPet);
        contractKill(&state,local,isEliteOrHigher,mi.isBoss,byPet,mi.tier);
        if(mi.tier==MOB_CHAMPION){
            unsigned gBonus=(unsigned)min(1000000ULL,(uint64_t)mCfg.champGoldBonus*zoneGoldPct(r)/100u*difficultyGoldPct(mCfg.difficulty)/100u);
            addPlayerGold(local,gBonus);
            wchar_t msg[180];
            swprintf(msg,180,L"[ล่าแชมเปี้ยน!] กำจัดมอนฉายา [%ls] สำเร็จ! (+%u EXP, +%u ทอง)",affixName(mi.affix),finalExp?finalExp:expAmt,gBonus);
            queueChat(msg,0.55f,0.92f,1.0f);
        }else if(mi.tier==MOB_MYTHIC){
            unsigned gBonus=(unsigned)min(1000000ULL,(uint64_t)mCfg.mythicGoldBonus*zoneGoldPct(r)/100u*difficultyGoldPct(mCfg.difficulty)/100u);
            addPlayerGold(local,gBonus);
            wchar_t msg[180];
            swprintf(msg,180,L"[ระดับตำนาน!] กำจัดมอน Mythic สำเร็จ! (+%u EXP, +%u ทอง)",finalExp?finalExp:expAmt,gBonus);
            queueChat(msg,1.0f,0.72f,0.28f);
        }
        advanceQuestKill(&state,local,isEliteOrHigher,mi.isBoss);
        villageKill(&state,target[0x60],mi.isBoss);
        lwKill(target,mCfg.enableAffixes?(mi.tier>=MOB_ELITE):eliteMob(target),mi.isBoss,GetTickCount64());
        ancientBoss(mi.isBoss);
        bossStone(&state,mi.isBoss);
        tryAwardRarityDrop(local, mi.tier==MOB_MYTHIC, mi.isBoss, r);
        if(state.hasPetActive || byPet){
            unsigned pGain=petKillGain(r,isEliteOrHigher,mi.isBoss);
            unsigned pUps=awardPetXp(&state.p4,pGain);
            savePillar4Ini(&state.p4,state.key,file);
            if(pUps){
                report("p4 pet level up",state.p4.petLevel);
                queueSound(SFX_LEVEL_UP);
                wchar_t pm[160];
                swprintf(pm,160,L"[สัตว์เลี้ยง] สัตว์เลี้ยงเลเวลอัปเป็น Lv.%u! (สาย%ls)",state.p4.petLevel,petSpecNames[state.p4.petSpec%PET_SPEC_COUNT]);
                queueChat(pm,0.45f,0.98f,0.72f);
            }
        }
    }
    if(state.player==local && goldBefore>=0 && *playerWallet(local)>goldBefore)
        floatNumber(local,RGB(255,194,83),L"+%u ทอง",*playerWallet(local)-goldBefore);
    ReleaseSRWLockExclusive(&lock);
}
static void playerDeath(Mod *m,BYTE *game,BYTE *player,int cause){
    if(retouch||!inWorld||!player)return;
    AcquireSRWLockExclusive(&lock);
    ULONGLONG now=GetTickCount64();
    if(state.player && isLocalPlayer(player,state.player) && now-state.deathTime>2000){
        hitReset();lw.alive=0;lwStop(GetTickCount64());floatsReset();motionReset();ancientReset();sneakReset(state.player);
        state.activeUntil=0;
        awakenVisualsRestore(&g_awakenVis,state.player);
        state.deathTime=now;
        huntSync(&huntSession,state.key,g_activeWorldId,now);
        huntSession.deaths++;
        miniRecordDeath(player);
        unsigned lossPct=(mCfg.difficulty==DIFF_HELL)?15u:(mCfg.difficulty==DIFF_NIGHTMARE)?10u:5u;
        unsigned loss=(unsigned)((uint64_t)state.xp*lossPct/100u);
        if(loss && saveProgress(&state,state.level,state.xp-loss,state.gems)){
            state.xp-=loss;state.lost=loss;state.award=0;state.until=now+3000;
            state.levelUntil=0;state.rare=state.elite=0;report("death EXP lost",loss);
        }
    }
    ReleaseSRWLockExclusive(&lock);
}

// Economy Balance (CWSDK 7.3 vt[26] OnGetItemSellingPrice, vt[28] OnItemGetGoldBagValue) + Goblin +15% bonus
static void onSellPrice(Mod *m,void *item,int *price){
    if(!active||retouch||!price||*price<=0)return;
    AcquireSRWLockShared(&lock);
    unsigned luck=effective(state.skills[3]);
    int isGoblin=(state.race==RACE_GOBLIN);
    ReleaseSRWLockShared(&lock);
    double mult=1.5 + 0.00015*luck + (isGoblin?0.15:0.0);
    long long v=(long long)(*price * mult);
    if(v>1000000000LL)v=1000000000LL;
    *price=(int)v;
}
static void onGoldBag(Mod *m,void *item,int *gold){
    if(!active||retouch||!gold||*gold<=0)return;
    AcquireSRWLockShared(&lock);
    unsigned luck=effective(state.skills[3]);
    int isGoblin=(state.race==RACE_GOBLIN);
    unsigned zGold=zoneGoldPct(state.zoneRing);
    ReleaseSRWLockShared(&lock);
    double mult=(1.5 + 0.0002*luck + (isGoblin?0.15:0.0)) * (zGold/100.0);
    long long v=(long long)(*gold * mult);
    if(v>1000000000LL)v=1000000000LL;
    *gold=(int)v;
}

// i: 0=HP, 1=Attack, 2=Spell, 3=Armor, 4=Resist, 5=Crit, 6=Haste, 7=Regen, 8=ManaGen
static void bonus(void *who,float *value,int i){
    if(!active||!value||!who)return;
    if(InterlockedCompareExchange(&g_tickLockTid,0,0)==(LONG)GetCurrentThreadId()){
        static volatile LONG loggedReentrant;
        if(!InterlockedExchange(&loggedReentrant,1))report("stat callback reentrant under lock",i);
        return;
    }
    int needStore=0;
    float stored=0.0f;
    AcquireSRWLockShared(&lock);
    if(state.player==who){
        *value*=lwStat(i,GetTickCount64());
        static LONG seen[9];
        if(!InterlockedExchange(&seen[i],1))report("stat callback (0-4 base, 5 crit, 6 haste, 7 regen, 8 mana)",i);
        if(i<5 && state.points[i]){
            *value+=statFlatBonus(i,state.points[i]);
            *value*=1.0f+(statPerPoint[i]*0.01f)*state.points[i];
        }
        else if(i==7 && state.points[5])*value*=1.0f+(statPerPoint[5]*0.01f)*state.points[5];
        else if(i==8 && state.points[6])*value*=1.0f+(statPerPoint[6]*0.01f)*state.points[6];
        if(!retouch && (i==1||i==2)){
            unsigned ranks=0,hands=0;
            for(int j=5;j<=6;j++)if(state.forge[j].present){
                hands++;if(!state.forge[j].cracked)ranks+=state.forge[j].rank;
            }
            if(hands)*value*=1.f+.015f*ranks/hands;
        }
        if(i==1||i==2)*value*=1.0f+0.01f*state.gems;
        int activeNow=(GetTickCount64()<state.activeUntil);
        unsigned clsH=classStatHundredths(state.cls,state.skills[4],i);
        unsigned spcH=specStatHundredths(state.cls,state.spec,i);
        unsigned racH=raceStatHundredths(state.race,state.isNight,i);
        unsigned actH=activeSkillStatHundredths(state.cls,activeNow,i);
        unsigned setH=retouch?0u:setBonusStatHundredths(&state.setBonus,i);
        unsigned jewelH=legendBonus(&state,who,i);
        unsigned bndH=retouch?0u:petBondOwnerHundredths(&state.p4,state.hasPetActive,i);
        if(beastEnabled)bndH+=beastBonus(who,i);
        SpiritSummary spSnap={state.spiritTotal,state.spiritFire,state.spiritIce,state.spiritWind,state.spiritUnholy};
        unsigned sprH=retouch?0u:spiritStatHundredths(&spSnap,i);
        if(i==5){
            float add=0.0002f*effective(state.skills[0])+0.0001f*(clsH+spcH+racH+actH+setH+bndH+sprH+jewelH);
            if(add>0 && *value<1.0f)*value=min(1.0f,*value+add);
            if(!retouch && sneak.player==who && sneakReady(GetTickCount64()))*value=1.f;
            else InterlockedExchange(&guaranteedCritAt,*value>=1.f?(LONG)GetTickCount():0);
        }else if(i==6){
            *value*=(1.0f+0.0004f*effective(state.skills[2]))*(1.0f+0.0001f*clsH)*(1.0f+0.0001f*spcH)*(1.0f+0.0001f*racH)*(1.0f+0.0001f*actH)*(1.0f+0.0001f*(setH+bndH+sprH));
        }else{
            if(clsH)*value*=1.0f+0.0001f*clsH;
            if(spcH)*value*=1.0f+0.0001f*spcH;
            if(racH)*value*=1.0f+0.0001f*racH;
            if(actH)*value*=1.0f+0.0001f*actH;
            if(setH+bndH+sprH)*value*=1.0f+0.0001f*(setH+bndH+sprH);
        }
        if(i!=5 && jewelH)*value*=1.f+.0001f*jewelH;
        if((i==0 && state.maxHP!=*value)||(i==1 && state.power!=*value)||(i==2 && state.magic!=*value)){
            needStore=1;stored=*value;
        }
    }else if(inWorld && state.player && ((const BYTE*)who)[0x60]==PET){
        float p4Pet=retouch?0.0f:petEntityStatBonus(&state.p4,i);
        if(i<=4 || i==7){
            float petBonus=min(2.0f,0.015f*(state.level>1?state.level-1:0))+0.01f*state.gems+p4Pet;
            *value*=1.0f+petBonus;
        }else if(i==5 && p4Pet>0.0f && *value<1.0f){
            *value=min(1.0f,*value+p4Pet);
        }else if(i==6 && p4Pet>0.0f){
            *value*=1.0f+p4Pet;
        }
    }else if(inWorld && ((const BYTE*)who)[0x60]==HOSTILE){
        applyMonsterStatBonus((const BYTE*)who,value,i,state.zoneRing);
        if((i==1 || i==2) && lwAvailable() && lw.trial.kind && GetTickCount64()<lw.trial.end && lwInZone(who))
            *value*=1.f+.05f*lw.trial.wave;
    }
    if(inWorld && !retouch && !g_wgMpClientBypass && state.player!=who)wildStat((const BYTE*)who,value,i);
    ReleaseSRWLockShared(&lock);
    if(needStore){
        AcquireSRWLockExclusive(&lock);
        if(state.player==who){
            if(state.key[0] && wcscmp(cachedStatKey,state.key)!=0){
                wcsncpy(cachedStatKey,state.key,79); cachedStatKey[79]=0;
                cachedMaxHP=cachedPower=cachedMagic=0.0f;
            }
            if(i==0){ state.maxHP=stored; if(state.key[0])cachedMaxHP=stored; }
            else if(i==1){ state.power=stored; if(state.key[0])cachedPower=stored; }
            else if(i==2){ state.magic=stored; if(state.key[0])cachedMagic=stored; }
        }
        ReleaseSRWLockExclusive(&lock);
    }
}
#define STAT(name,index) static void name(Mod *m,void *p,float *v){bonus(p,v,index);}
STAT(hp,0) STAT(attack,1) STAT(spell,2) STAT(armor,3) STAT(resist,4) STAT(crit,5) STAT(haste,6) STAT(regen,7) STAT(manaGen,8)
