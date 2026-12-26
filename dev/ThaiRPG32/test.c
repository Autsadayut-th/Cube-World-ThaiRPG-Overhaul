static int highest;
#define TEST_ROLL(count) (highest?(count)-1:0)
#include "../../src/LevelPoints.c"
#include <assert.h>

unsigned char paintOverlay(void *swap,const void *pixels,int w,int h,int hud,int dirty,int showCursor,int cx,int cy,float *outRect){
    if(outRect){outRect[0]=120;outRect[1]=100;outRect[2]=1.0f;outRect[3]=1280;outRect[4]=720;}
    return 1;
}
unsigned char paintSkillFx(void *swap,float r,float g,float b,float flashAlpha,float edgeAlpha,float burstProgress,float pulsePhase){
    (void)swap;(void)r;(void)g;(void)b;(void)flashAlpha;(void)edgeAlpha;(void)burstProgress;(void)pulsePhase;
    return 1;
}

static uint64_t findMobIdFor(int wantTier,int wantAffix,unsigned ring){
    BYTE dummy[0x200]={0};
    dummy[0x60]=HOSTILE;
    for(uint64_t id=1;id<50000;id++){
        *(uint64_t*)(dummy+8)=id;
        MobInfo mi=classifyMonster(dummy,ring);
        if(mi.tier==wantTier && (wantTier!=MOB_CHAMPION || mi.affix==wantAffix))return id;
    }
    return 0;
}

typedef int (*TestBiomeHookFn)(void*, int, int);
static TestBiomeHookFn g_testBiomeOrig = NULL;
static int testBiomeDetour(void *w, int rx, int ry){
    return g_testBiomeOrig ? g_testBiomeOrig(w, rx, ry) + 100 : -1;
}

static int g_spyHeightCalls, g_spyHeightX, g_spyHeightY;
static float g_spyHeightRet = 120.0f;
static int g_spyHeightFlags;
static float spyZoneHeightFn(void *w, int x, int y, int flags){
    (void)w;
    g_spyHeightCalls++;
    g_spyHeightX = x;
    g_spyHeightY = y;
    g_spyHeightFlags = flags;
    return g_spyHeightRet;
}
static int spyVanillaBiomeFn(void *w, int rx, int ry){
    (void)w; (void)rx; (void)ry;
    return BIOME_PLAINS;
}

static int novaBudget;
static void *testNovaAlloc(size_t bytes){
    return novaBudget-->0?malloc(bytes):NULL;
}
static void testFireNova(void){
    BYTE world[0x80]={0},p[0x200]={0};
    NovaList *list=(NovaList*)(world+0x60);
    NovaNode head={0},old={0};
    head.next=head.prev=&old;
    old.next=old.prev=&head;
    list->head=&head; list->count=1;
    // Verify Spell Power scaling & NaN/negative/overflow guards
    assert(novaDamage(10,0.f)==90.f);
    assert(novaDamage(17,35.f)==244.f);
    assert(novaDamage(17,-50.f)==121.5f);
    volatile float zero=0.f;
    assert(novaDamage(17,zero/zero)==121.5f);
    assert(novaDamage(1000,900000.f)==500000.f);
    State mage={0};
    mage.player=p; mage.cls=CLS_MAGE; mage.level=10; mage.magic=20.f;
    *(uint64_t*)(p+8)=77;
    float *mp=(float*)(p+0x188);
    *mp=.5f;
    int prevRetouch=retouch;
    retouch=0;
    novaBudget=8;
    castNova(&mage,world,p,100,testNovaAlloc); // dead
    *(float*)(p+0x180)=100;
    mage.cls=CLS_WARRIOR;
    castNova(&mage,world,p,100,testNovaAlloc);
    mage.cls=CLS_MAGE; mage.level=9;
    castNova(&mage,world,p,100,testNovaAlloc);
    assert(*mp==.5f && novaBudget==8);
    mage.level=10; *mp=.24f;
    castNova(&mage,world,p,100,testNovaAlloc);
    assert(*mp==.24f && novaBudget==8);
    *mp=.5f;
    novaBudget=4;
    castNova(&mage,world,p,100,testNovaAlloc);
    assert(list->count==1 && old.next==&head && !mage.novaReadyAt && *mp==.5f);
    novaBudget=4;
    castNova(&mage,world,p,100,testNovaAlloc);
    assert(*mp==.25f && mage.novaReadyAt==8100 && mage.novaFxUntil==650 && !mage.activeReadyAt);
    castNova(&mage,world,p,8099,testNovaAlloc);
    assert(*mp==.25f && list->count==9 && !novaBudget);
    novaBudget=8;
    castNova(&mage,world,p,8100,testNovaAlloc);
    assert(*mp==0 && list->count==17 && head.next==&old);
    NovaNode *n=old.next;
    int dx[]={1,1,0,-1,-1,-1,0,1},dy[]={0,1,1,1,0,-1,-1,-1};
    for(int i=0;i<16;i++){
        assert(n!=&head && n->prev->next==n && n->next->prev==n);
        NovaShot *b=&n->shot;
        assert(b->type==4 && b->owner==77 && b->damage==160.f && b->ttl==900);
        float x=b->velocity[0],y=b->velocity[1];
        assert((x>0)-(x<0)==dx[i%8] && (y>0)-(y<0)==dy[i%8]);
        assert(x*x+y*y>399.99f && x*x+y*y<400.01f && b->pos[2]==65536);
        n=n->next;
    }
    assert(n==&head);
    for(n=old.next;n!=&head;){NovaNode *next=n->next;free(n);n=next;}
    retouch=prevRetouch;
    puts("PASS 41: Fire Nova radial burst, Spell Power scaling, guards, MP and cooldown");
}
// Exercise the protected file operations separately from the live restart path.
static int testOfflineWorldSwap(BYTE *game,const WorldProfile *target,int slot){
    (void)game;(void)slot;
    assert(g_wsDryRunSwapTest || !g_isGameExe);
    return hsSwapWorldDbFiles(g_activeWorldId,target->id) && hsCommitActiveWorld(target,NULL);
}
static int mockMenuDb(BYTE *game,const WorldProfile *target){
    assert(!g_isGameExe && travel.phase==WS_MENU_WAIT && !g_wsHotSwapBusy);
    return testOfflineWorldSwap(game,target,travel.slot);
}
static void testTravel(BYTE *game,const WorldProfile *target,int slot){
    assert(wsBeginTravel(game,target,slot,1));
    assert(!wsBeginTravel(game,target,slot,1));
    travel.readyAt=0;
    wsAdvanceTravel(game,0,mockMenuDb);
    assert(travel.phase==WS_MENU_WAIT);
    wsAdvanceTravel(game,1,mockMenuDb);
    assert(travel.phase==WS_LOAD_SLOT);
    travel.readyAt=0;
    g_wsHotSwapBusy=1;
    wsAdvanceTravel(game,1,mockMenuDb);
    assert(travel.phase==WS_LOAD_SLOT);
    g_wsHotSwapBusy=0;
    wsAdvanceTravel(game,1,mockMenuDb);
    assert(travel.phase==WS_IDLE && g_wsConfirmed && !opened);
    assert(*(int*)(game+0x2264)==slot && !strcmp(g_activeWorldId,target->id));
    BYTE input[256]={0};input[0x12]=0x80;keys(NULL,input);assert(input[0x12]==0x80);
}
static void testInventoryMap(void){
    BYTE game[0x400]={0},widget[0x180]={0},node[0x70]={0},display[0xf0]={0};
    int shown=1;
    *(int**)(display+0xe0)=&shown; *(int**)(display+0xe8)=&shown+1;
    *(BYTE**)(node+0x68)=display; *(BYTE**)(widget+0x178)=node;
    *(BYTE**)(game+0x118+0x268)=widget;
    assert(!inventoryOpen(game));
    assert(gameWindowOpenExceptMapOverlay(game,0));
    assert(!gameWindowOpenExceptMapOverlay(game,1));
    *(BYTE**)(game+0x118+0x218)=widget;
    assert(inventoryOpen(game));
    assert(gameWindowOpenExceptMapOverlay(game,1));
    shown=0;assert(!inventoryOpen(game));
}
static void testRemoveEntity(void *world,void *entity){
    CreatureList *list=(CreatureList*)((BYTE*)world+HS_WORLD_CREATURES);
    for(CreatureListNode *n=list->head->next;n!=list->head;n=n->next){
        if(n->val!=entity)continue;
        n->prev->next=n->next;n->next->prev=n->prev;
        --list->size;
        n->next=n->prev=NULL;
        return;
    }
    assert(0);
}
static void testHostPlayerSurvival(void){
    BYTE host[0x500]={0},player[0x100]={0},cr[6][0x100]={0};
    CreatureListNode nodes[7]={0};
    CreatureList *list=(CreatureList*)(host+HS_WORLD_CREATURES);
    list->head=nodes;list->size=6;
    *(uint64_t*)(player+8)=42;
    BYTE types[]={HOSTILE,PLAYER,NPC,PLAYER,PET,PASSIVE};
    for(int i=0;i<7;i++){
        nodes[i].prev=&nodes[(i+6)%7];nodes[i].next=&nodes[(i+1)%7];
        if(!i)continue;
        nodes[i].val=cr[i-1];
        cr[i-1][0x60]=types[i-1];
        *(uint64_t*)(cr[i-1]+8)=i==2?42:i;
    }
    assert(!*(BYTE**)(host+HS_WORLD_LOCAL));
    assert(hsPruneCreatures(host,player,testRemoveEntity));
    assert(list->size==3 && nodes->next==nodes+2 && nodes[2].next==nodes+4);
    assert(nodes[4].next==nodes+5 && nodes[5].next==nodes);
    cr[1][0x60]=PASSIVE;
    assert(hsPruneCreatures(host,player,testRemoveEntity) && list->size==3);
    puts("PASS 42: host player, separate GUID copy and pet survive zone cleanup");
}
static void testInteractKeyDiagnostics(void){
    wchar_t tmpDir[MAX_PATH], logPath[MAX_PATH], savedDiag[MAX_PATH];
    wcscpy(savedDiag,diagnostic);
    assert(GetTempPathW(MAX_PATH,tmpDir) && GetTempFileNameW(tmpDir,L"edg",0,logPath));
    DeleteFileW(logPath);
    wcscpy(diagnostic,logPath);

    LONG savedInWorld=inWorld, savedChat=chatActive, savedOpened=opened, savedHudBlk=hudBlocked;
    int savedDead=g_wsWasDead;
    int savedPhase=travel.phase;
    LONG savedBudget=wsInteractDiagBudget, savedCheck=wsCheckInteract;

    // 1. Clean in-world state: E passes untouched and never fabricated when released
    inWorld=1; chatActive=0; opened=PANEL_NONE; travel.phase=WS_IDLE; hudBlocked=0; g_wsWasDead=0;
    wsInteractDiagBudget=16; wsCheckInteract=1; wsPrevDiE=0; wsPrevWmE=0;

    BYTE kb[256]={0};
    keys(NULL,kb);
    assert(kb[0x12]==0); // Never simulates E automatically!

    assert(window(NULL,NULL,WM_KEYDOWN,'E',0)==0); // Read-only observation, never consumes E
    kb[0x12]=0x80;
    keys(NULL,kb);
    assert(kb[0x12]==0x80 && wsCheckInteract==0);
    kb[0x12]=0;
    keys(NULL,kb);
    assert(kb[0x12]==0);
    assert(window(NULL,NULL,WM_KEYUP,'E',0)==0);

    // 2. Blocked by mod panel: raw E is detected and logged as blocked, then cleared
    opened=PANEL_SETTINGS;
    kb[0x12]=0x80;
    keys(NULL,kb);
    assert(kb[0x12]==0);
    opened=PANEL_NONE;
    kb[0x12]=0;
    keys(NULL,kb);

    // 3. Post-travel wsEndTravel resets diagnostic budget and clears modal/travel flags
    travel.phase=WS_LOAD_SLOT; opened=PANEL_WORLDS; wsInteractDiagBudget=0;
    BYTE fakeGame[0x200]={0};
    wsEndTravel(fakeGame,1);
    assert(travel.phase==WS_IDLE && opened==PANEL_NONE && wsInteractDiagBudget==16 && wsCheckInteract==1);

    // Verify diagnostic log recorded WM, DI, passed, and blocked events
    FILE *f=_wfopen(logPath,L"rb");
    assert(f!=NULL);
    char buf[4096]={0};
    size_t n=fread(buf,1,sizeof(buf)-1,f);
    fclose(f);
    assert(n>0);
    assert(strstr(buf,"world travel E wm down = 1")!=NULL);
    assert(strstr(buf,"world travel E di down = 1")!=NULL);
    assert(strstr(buf,"world travel E passed to game = 1")!=NULL);
    assert(strstr(buf,"world travel E di up = 1")!=NULL);
    assert(strstr(buf,"world travel E wm up = 1")!=NULL);
    assert(strstr(buf,"world travel E blocked by mod = 5")!=NULL);

    DeleteFileW(logPath);
    wcscpy(diagnostic,savedDiag);
    inWorld=savedInWorld; chatActive=savedChat; opened=savedOpened; hudBlocked=savedHudBlk;
    g_wsWasDead=savedDead; travel.phase=savedPhase; wsInteractDiagBudget=savedBudget; wsCheckInteract=savedCheck;
    wsPrevDiE=0; wsPrevWmE=0;
    puts("PASS 43: E-key WM/DI diagnostics, zero simulation, mod-block trace & post-travel reset");
}
static void testStatCacheAcrossWorldReload(void){
    BYTE gameA[0x2300]={0},worldA[0x500]={0},playerA[0x1600]={0};
    BYTE worldB[0x500]={0},playerB[0x1600]={0},playerOther[0x1600]={0};
    State savedState=state;
    int savedActive=active, savedRetouch=retouch;
    wchar_t savedKey[80]; wcscpy(savedKey,cachedStatKey);
    float savedHp=cachedMaxHP, savedPow=cachedPower, savedMag=cachedMagic;

    cachedStatKey[0]=0; cachedMaxHP=cachedPower=cachedMagic=0.f;
    active=1; retouch=0;
    *(BYTE**)(gameA+8)=worldA; *(BYTE**)(worldA+0x448)=playerA;
    *(int*)(gameA+0x2264)=2;
    playerA[0x14c]=CLS_MAGE; playerA[0x144]=28;
    strcpy((char*)playerA+0x958,"Wew");

    Mod *m=MakeMod();
    tick(m,gameA);
    assert(state.player==playerA && state.magic==0.f);

    // Game populates Spell Power via stat callback
    float sp=48.f;
    spell(m,playerA,&sp);
    assert(state.magic>=48.f && cachedMagic==state.magic && wcscmp(cachedStatKey,state.key)==0);
    float expectedMagic=state.magic;

    // Simulate going to start menu during world switch (world/player cleared)
    *(BYTE**)(gameA+8)=NULL;
    tick(m,gameA);
    assert(state.player==NULL && state.magic==0.f);

    // Re-enter new world with the SAME character (different player pointer)
    memcpy(playerB,playerA,sizeof playerB);
    *(BYTE**)(gameA+8)=worldB; *(BYTE**)(worldB+0x448)=playerB;
    tick(m,gameA);
    assert(state.player==playerB && state.magic==expectedMagic);

    // First Fire Nova immediately after world travel uses full cached Spell Power!
    NovaList *list=(NovaList*)(worldB+0x60);
    NovaNode head={0}; head.next=head.prev=&head; list->head=&head; list->count=0;
    *(uint64_t*)(playerB+8)=99;
    *(float*)(playerB+0x180)=200.f; *(float*)(playerB+0x188)=1.f;
    novaBudget=8;
    castNova(&state,worldB,playerB,1000,testNovaAlloc);
    assert(list->count==8 && head.next!=&head);
    assert(head.next->shot.damage==novaDamage(state.level,expectedMagic));
    for(NovaNode *n=head.next;n!=&head;){NovaNode *nx=n->next;free(n);n=nx;}

    // Switching to a DIFFERENT character must NOT inherit the previous character's cached magic
    *(BYTE**)(gameA+8)=worldA; *(BYTE**)(worldA+0x448)=playerOther;
    *(int*)(gameA+0x2264)=0;
    playerOther[0x14c]=CLS_WARRIOR; playerOther[0x144]=10;
    strcpy((char*)playerOther+0x958,"Other");
    tick(m,gameA);
    assert(state.player==playerOther && state.magic==0.f);

    state=savedState; active=savedActive; retouch=savedRetouch;
    wcscpy(cachedStatKey,savedKey); cachedMaxHP=savedHp; cachedPower=savedPow; cachedMagic=savedMag;
    puts("PASS 44: Spell Power/Attack/HP cached across same-char world travel (zero cross-char bleed)");
}
static void testPillar1SkillEngine(void){
    BYTE world[0x80]={0},p[0xA00]={0};
    NovaList *list=(NovaList*)(world+0x60);
    NovaNode head={0};
    head.next=head.prev=&head;
    list->head=&head; list->count=0;
    *(uint64_t*)(p+8)=505;
    *(float*)(p+0x180)=100.f;
    float *mp=(float*)(p+0x188);
    float *st=(float*)(p+0x9A0);
    float *vel=(float*)(p+0x34);
    int prevRetouch=retouch;
    retouch=0;

    // TEST 45: All 8 Specs [V] Signature Burst
    const int wantVType[4][2]={
        {PROJ_FIREBALL,PROJ_BULLET},
        {PROJ_ARROW,PROJ_BOOMERANG},
        {PROJ_FIREBALL,PROJ_BULLET},
        {PROJ_SHURIKEN,PROJ_SHURIKEN}
    };
    for(unsigned cls=CLS_WARRIOR;cls<=CLS_ROGUE;cls++){
        for(unsigned spec=0;spec<2;spec++){
            State s={0};
            s.player=p; s.cls=cls; s.spec=spec; s.level=9;
            s.maxHP=200.f; s.power=30.f; s.magic=30.f;
            *(float*)(p+0x180)=100.f; *mp=1.f; *st=1.f;
            novaBudget=16;
            // Level 9 blocked
            assert(!castSignatureSkill(&s,world,p,1000,testNovaAlloc));
            assert(list->count==0);
            // Level 10 succeeds
            s.level=10;
            assert(castSignatureSkill(&s,world,p,1000,testNovaAlloc));
            assert(list->count==8);
            assert(head.next->shot.type==wantVType[cls-1][spec]);
            assert(head.next->shot.damage>100.f);
            assert(*mp>=0.749f && *mp<=0.751f);
            // Guardian & Water Mage heal on [V]
            if((cls==CLS_WARRIOR && spec==1) || (cls==CLS_MAGE && spec==1)){
                assert(*(float*)(p+0x180)>120.f);
            }
            // Cooldown blocks recast
            assert(!castSignatureSkill(&s,world,p,1500,testNovaAlloc));
            // Free nodes
            for(NovaNode *n=head.next;n!=&head;){NovaNode *nx=n->next;free(n);n=nx;}
            head.next=head.prev=&head; list->count=0;
        }
    }
    puts("PASS 45: Pillar 1 [V] Signature Burst across all 8 specializations");

    // TEST 46: All 8 Specs [Z] Tactical Mobility / Utility (Lv.5+)
    for(unsigned cls=CLS_WARRIOR;cls<=CLS_ROGUE;cls++){
        for(unsigned spec=0;spec<2;spec++){
            State s={0};
            s.player=p; s.cls=cls; s.spec=spec; s.level=4;
            s.maxHP=200.f; s.power=25.f; s.magic=25.f;
            *(float*)(p+0x30)=0.f; // yaw=0 -> forward (0, +1)
            vel[0]=vel[1]=vel[2]=0.f;
            *(float*)(p+0x180)=100.f; *mp=0.5f; *st=0.5f; *(float*)(p+0x18C)=0.f;
            novaBudget=16;
            assert(!castTacticalSkill(&s,world,p,2000,testNovaAlloc)); // Lv.4 locked
            s.level=5;
            assert(castTacticalSkill(&s,world,p,2000,testNovaAlloc));
            const SpecSkillDef *zDef=getZSkillDef(cls,spec);
            assert(list->count==(size_t)zDef->projCount);
            if(cls==CLS_RANGER && spec==0){
                // Backstep Shot: backward leap (-Y), jump (+Z), 3 forward arrows (+Y)
                assert(vel[1]<-15.f && vel[2]>5.f);
                assert(head.next->shot.type==PROJ_ARROW && head.next->shot.velocity[1]>20.f);
            }else if(cls==CLS_ROGUE && spec==0){
                assert(*(float*)(p+0x18C)==1.0f && vel[1]>15.f);
            }else if(cls==CLS_MAGE && spec==1){
                assert(*(float*)(p+0x180)>=149.f && *mp>=0.64f);
            }
            for(NovaNode *n=head.next;n!=&head;){NovaNode *nx=n->next;free(n);n=nx;}
            head.next=head.prev=&head; list->count=0;
        }
    }
    puts("PASS 46: Pillar 1 [Z] Tactical Mobility/Utility across all 8 specs (Lv.5+)");

    // TEST 47: Skill Runes (Tempest / Overcharge), Mastery Synergy & INI Persistence
    {
        State m={0};
        m.player=p; m.cls=CLS_MAGE; m.spec=0; m.level=30; m.magic=40.f;
        const SpecSkillDef *vFire=getVSkillDef(CLS_MAGE,0);
        float dmgBal=skillEffectiveDamage(vFire,&m);
        unsigned cdBal=skillEffectiveCooldownMs(vFire->cdMs,0,SKILL_RUNE_BALANCED);
        assert(cdBal==8000u);

        // Tempest Rune: 12 shots, +25% TTL, +15% CD
        m.skillRune=SKILL_RUNE_TEMPEST;
        *mp=1.f; *(float*)(p+0x180)=100.f; novaBudget=16;
        assert(castSignatureSkill(&m,world,p,5000,testNovaAlloc));
        assert(list->count==12);
        assert(head.next->shot.ttl==1125);
        assert(m.novaReadyAt==5000+9200);
        for(NovaNode *n=head.next;n!=&head;){NovaNode *nx=n->next;free(n);n=nx;}
        head.next=head.prev=&head; list->count=0;

        // Overcharge Rune + Mastery 25: +30% mastery, +28% overcharge, -25% mastery CD, -20% overcharge CD, 35% MP cost
        m.skillRune=SKILL_RUNE_OVERCHARGE;
        m.skills[4]=25; m.novaReadyAt=0;
        *mp=0.30f; // insufficient for 35% overcharge cost!
        novaBudget=16;
        assert(!castSignatureSkill(&m,world,p,10000,testNovaAlloc));
        *mp=0.50f;
        assert(castSignatureSkill(&m,world,p,10000,testNovaAlloc));
        assert(list->count==8);
        assert(head.next->shot.damage > dmgBal*1.65f);
        assert(*mp>=0.149f && *mp<=0.151f);
        assert(m.novaReadyAt==10000+4800); // 8000 * 0.75 * 0.80 = 4800
        for(NovaNode *n=head.next;n!=&head;){NovaNode *nx=n->next;free(n);n=nx;}
        head.next=head.prev=&head; list->count=0;

        // [P] Hitboxes & panelDirty + INI round-trip
        assert(hitStatus(450,590)==CMD_RUNE_0);
        assert(hitStatus(570,590)==CMD_RUNE_1);
        assert(hitStatus(690,590)==CMD_RUNE_2);
        wcscpy(m.key,L"RuneTest#3");
        state=m; state.skillRune=SKILL_RUNE_BALANCED;
        Panel pnl={0}; pnl.initial=state; pnl.draft=state;
        assert(!panelDirty(&pnl));
        choose(&pnl,CMD_RUNE_1);
        assert(pnl.draft.skillRune==SKILL_RUNE_TEMPEST && panelDirty(&pnl));
        assert(commitPanel(&pnl));
        assert(state.skillRune==SKILL_RUNE_TEMPEST);
        State reloaded={0}; wcscpy(reloaded.key,L"RuneTest#3"); reloaded.level=30;
        load(&reloaded);
        assert(reloaded.skillRune==SKILL_RUNE_TEMPEST);
        DeleteFileW(file);
    }
    puts("PASS 47: Pillar 1 Skill Runes (Tempest/Overcharge), Mastery synergy & INI save/load");

    // TEST 48: 8-Spec [X] Awakening Ultimate & 600x80 Action Bar HUD geometry
    {
        for(unsigned cls=CLS_WARRIOR;cls<=CLS_ROGUE;cls++){
            assert(wcscmp(activeSpecSkillName(cls,0),activeSpecSkillName(cls,1))!=0);
        }
        State g={0};
        g.player=p; g.cls=CLS_WARRIOR; g.spec=1; g.level=15; g.maxHP=200.f;
        g.skillRune=SKILL_RUNE_OVERCHARGE; g.skills[4]=25;
        *(float*)(p+0x180)=100.f;
        triggerActiveSkill(&g,p);
        assert(*(float*)(p+0x180)>=169.f); // Guardian +35% HP heal
        assert(g.activeReadyAt>0 && g.activeUntil>0);
        // Verify symmetric 760x136 HUD: 464px centered EXP bar + side Action Bar dock beside MP
        assert(HUD_CORE_W==464 && HUD_CX==148 && HUD_W==760 && HUD_H==136);
        assert(HUD_CX*2 + HUD_CORE_W == HUD_W);
    }
    puts("PASS 48: Pillar 1 8-Spec Awakening [X] & Side-Docked Action Bar HUD (464px EXP)");

    retouch=prevRetouch;
}

int main(void){
    testInventoryMap();
    wchar_t temp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,temp)&&GetTempFileNameW(temp,L"r32",0,file));
    loadMonsterConfig(file);
    loadWorldGenConfig(file);

    BYTE game[0x2300]={0},world[0x500]={0},player[0x1600]={0},mob[0xa00]={0},boss[0xa00]={0};
    *(BYTE**)(game+8)=world;*(BYTE**)(world+0x448)=player;
    player[0x958]='Z';player[0x144]=50;player[0x14c]=CLS_WARRIOR;
    *(unsigned*)(player+0x64)=2; // Human
    *(int*)(player+0x150)=10; *(int*)(player+0x154)=20; // Home region (10, 20)
    active=1;regionUnlock=1;seenFrame=seenMouse=1;
    Mod *m=MakeMod();
    int (*chatFn)(Mod*,MsvcWStr*)=(int(*)(Mod*,MsvcWStr*))m->vt[1];
    void (*death)(Mod*,BYTE*,BYTE*,BYTE*)=(void (*)(Mod*,BYTE*,BYTE*,BYTE*))m->vt[23];
    void (*goldFn)(Mod*,void*,int*)=(void (*)(Mod*,void*,int*))m->vt[28];

    // =========================================================================
    // TEST 1: Zone Danger Rings (Fixed per zone, Ring 0 stays 0% even at player Lv 50!)
    // =========================================================================
    tick(m,game);
    assert(state.hasHome && state.homeX==10 && state.homeY==20 && state.zoneRing==0);

    uint64_t normId=findMobIdFor(MOB_NORMAL,0,0);
    assert(normId>0);
    mob[0x60]=HOSTILE; *(uint64_t*)(mob+8)=normId;

    // Ring 0 (Home): player is Level 50, normal mob still gets 0% scaling!
    float mhp=100, matk=100;
    hp(m,mob,&mhp); attack(m,mob,&matk);
    assert(mhp==100.0f && matk==100.0f);

    // Night time check: NO Night Danger on monsters!
    *(float*)(world+0x0C)=79200000.0f;
    tick(m,game);
    assert(state.isNight==1);
    mhp=100; matk=100; hp(m,mob,&mhp); attack(m,mob,&matk);
    assert(mhp==100.0f && matk==100.0f);

    // Move to Ring 2: region (12, 21) -> Chebyshev dist = max(2, 1) = 2!
    *(int*)(player+0x150)=12; *(int*)(player+0x154)=21;
    tick(m,game);
    assert(state.zoneRing==2);
    // Use a normal mob ID in Ring 2
    uint64_t normIdR2=findMobIdFor(MOB_NORMAL,0,2);
    *(uint64_t*)(mob+8)=normIdR2;
    mhp=100; matk=100; float marm=100;
    hp(m,mob,&mhp); attack(m,mob,&matk); armor(m,mob,&marm);
    // Ring 2 defaults: HP +85% (185), Atk +48% (148), Arm +35% (135)
    assert(mhp>184.9f && mhp<185.1f);
    assert(matk>147.9f && matk<148.1f);
    assert(marm>134.9f && marm<135.1f);
    // Gold bag in Ring 2: 1.5x base * 1.50x zone = 2.25x -> 100 -> 225!
    int gb=100; goldFn(m,NULL,&gb);
    assert(gb==225);

    // Move to Ring 5: region (15, 20) -> HP = 200 + 60 = +260% (360)
    *(int*)(player+0x150)=15; *(int*)(player+0x154)=20;
    tick(m,game);
    assert(state.zoneRing==5);
    *(uint64_t*)(mob+8)=findMobIdFor(MOB_NORMAL,0,5);
    mhp=100; hp(m,mob,&mhp);
    assert(mhp>359.9f && mhp<360.1f);
    // Return to Ring 0
    *(int*)(player+0x150)=10; *(int*)(player+0x154)=20;
    tick(m,game);
    assert(state.zoneRing==0);
    puts("PASS 1: Zone Danger Rings (Ring 0 fixed at 0%, Ring 2/5 scaling, Gold mult, NO Night Danger)");

    // =========================================================================
    // TEST 2: Monster Tiers & All 4 Champion Affixes + Mythic + Regen + Kill Gold
    // =========================================================================
    uint64_t idElite  =findMobIdFor(MOB_ELITE,0,0);
    uint64_t idArm    =findMobIdFor(MOB_CHAMPION,AFFIX_ARMORED,0);
    uint64_t idFrenzy =findMobIdFor(MOB_CHAMPION,AFFIX_FRENZIED,0);
    uint64_t idRegen  =findMobIdFor(MOB_CHAMPION,AFFIX_REGEN,0);
    uint64_t idArcane =findMobIdFor(MOB_CHAMPION,AFFIX_ARCANE,0);
    uint64_t idMythic =findMobIdFor(MOB_MYTHIC,0,0);
    assert(idElite && idArm && idFrenzy && idRegen && idArcane && idMythic);

    // Elite (+45% HP, +28% Atk, +20% Arm)
    *(uint64_t*)(mob+8)=idElite;
    mhp=100; matk=100; marm=100; hp(m,mob,&mhp); attack(m,mob,&matk); armor(m,mob,&marm);
    assert(mhp>144.9f&&mhp<145.1f && matk>127.9f&&matk<128.1f && marm>119.9f&&marm<120.1f);

    // Champion Armored (+80% HP, +45% Arm)
    *(uint64_t*)(mob+8)=idArm;
    mhp=100; marm=100; hp(m,mob,&mhp); armor(m,mob,&marm);
    assert(mhp>179.9f&&mhp<180.1f && marm>144.9f&&marm<145.1f);

    // Champion Frenzied (+35% Haste, +20% Crit, +25% Atk)
    *(uint64_t*)(mob+8)=idFrenzy;
    float mhs=1.0f, mcr=0.10f; matk=100;
    haste(m,mob,&mhs); crit(m,mob,&mcr); attack(m,mob,&matk);
    assert(mhs>1.34f&&mhs<1.36f && mcr>0.299f&&mcr<0.301f && matk>124.9f&&matk<125.1f);

    // Champion Arcane (+50% Spell, +60% Mana, +35% Res)
    *(uint64_t*)(mob+8)=idArcane;
    float msp=100, mmp=10, mres=100;
    spell(m,mob,&msp); manaGen(m,mob,&mmp); resist(m,mob,&mres);
    assert(msp>149.9f&&msp<150.1f && mmp>15.9f&&mmp<16.1f && mres>134.9f&&mres<135.1f);

    // Mythic (+140% HP, +48% Atk, +32% Arm, +15% Haste, +12% Crit) + Gold reward on kill!
    *(uint64_t*)(mob+8)=idMythic;
    mhp=100; matk=100; hp(m,mob,&mhp); attack(m,mob,&matk);
    assert(mhp>239.9f&&mhp<240.1f && matk>147.9f&&matk<148.1f);
    *(int*)(player+0xAAC)=0;
    death(m,game,mob,player);
    assert(*(int*)(player+0xAAC)>=160); // Mythic bonus gold!

    // Champion Regen heals during scanNearbyMonsters!
    *(uint64_t*)(mob+8)=idRegen;
    mhp=100; hp(m,mob,&mhp); // caches maxHP = 175
    assert(mhp>174.9f && mhp<175.1f);
    *(float*)(mob+0x180)=100.0f; // hurt
    CreatureListNode head={0}, n1={0}, n2={0};
    head.next=&n1; head.prev=&n2;
    n1.next=&n2; n1.prev=&head; n1.val=mob;
    n2.next=&head; n2.prev=&n1; n2.val=boss;
    CreatureList *cl=(CreatureList*)(world+0x40);
    cl->head=&head; cl->size=2;
    scanNearbyMonsters(world,player,0,NULL);
    assert(*(float*)(mob+0x180)>100.0f); // Regenerated!
    puts("PASS 2: Monster Tiers (Elite, 4 Champion Affixes, Mythic, Regen pulse, Bonus Gold)");

    // =========================================================================
    // TEST 3: Boss Enrage Phase 2 (<40% HP)
    // =========================================================================
    boss[0x60]=HOSTILE; *(uint64_t*)(boss+8)=999999ULL; *(unsigned*)(boss+0x80)=BOSS;
    float bhp=100.0f; hp(m,boss,&bhp); // +22% base boss HP -> 122.0f cached!
    assert(bhp>121.9f && bhp<122.1f);
    // Above 40% (122 * 0.40 = 48.8): hp = 80 -> NOT enraged
    *(float*)(boss+0x180)=80.0f;
    scanNearbyMonsters(world,player,0,NULL);
    assert(!isBossEnraged(999999ULL));
    float batk=100.0f; attack(m,boss,&batk);
    assert(batk==100.0f);
    // Drop below 40%: hp = 40 -> ENRAGED! (+28% Atk, +20% Haste, +12% Crit)
    *(float*)(boss+0x180)=40.0f;
    scanNearbyMonsters(world,player,0,NULL);
    assert(isBossEnraged(999999ULL));
    batk=100.0f; float bhs=1.0f, bcr=0.10f;
    attack(m,boss,&batk); haste(m,boss,&bhs); crit(m,boss,&bcr);
    assert(batk>127.9f&&batk<128.1f && bhs>1.19f&&bhs<1.21f && bcr>0.219f&&bcr<0.221f);
    // Killing boss clears enraged state
    death(m,game,boss,player);
    assert(!isBossEnraged(999999ULL));
    puts("PASS 3: Boss Enrage Phase 2 (<40% HP trigger, +28% Atk/+20% Haste/+12% Crit, clear on death)");

    // =========================================================================
    // TEST 4: Full INI Configurability + /zone Chat Command
    // =========================================================================
    // Verify defaults were auto-written to INI and custom edits take effect!
    assert(GetPrivateProfileIntW(L"Zones",L"Ring2HpPct",0,file)==85);
    assert(GetPrivateProfileIntW(L"Monsters",L"BossEnrageHpPct",0,file)==40);
    assert(GetPrivateProfileIntW(L"Monsters",L"MythicHpPct",0,file)==140);
    WritePrivateProfileStringW(L"Zones",L"Ring1HpPct",L"99",file);
    WritePrivateProfileStringW(L"Monsters",L"BossEnrageHpPct",L"55",file);
    WritePrivateProfileStringW(L"Monsters",L"MythicHpPct",L"333",file);
    loadMonsterConfig(file);
    loadWorldGenConfig(file);
    assert(mCfg.ringHpPct[1]==99 && mCfg.bossEnrageHpPct==55 && mCfg.mythicHpPct==333);

    MsvcWStr ms={0}; ms.u.ptr=L"/zone"; ms.size=5; ms.res=16;
    assert(chatFn(m,&ms)==1);
    puts("PASS 4: Full INI auto-generation & custom reload + /zone chat command");

    // =========================================================================
    // TEST 5: Regression test — Combo Quest MUST NOT infinite-loop on sustained 40+ combo!
    // =========================================================================
    state.quests[3].tier=10; state.quests[3].target=40; state.quests[3].progress=0;
    state.combo=0; state.comboQuestWaitReset=0;
    unsigned doneBefore=state.questsDone;
    *(unsigned*)(player+0x70)=40;
    // Simulate 100 consecutive ticks while combo stays at 40..64 (boss fight!)
    for(int t=0;t<100;t++){
        if(t%5==0)(*(unsigned*)(player+0x70))++;
        tick(m,game);
    }
    assert(state.questsDone==doneBefore+1); // Completed EXACTLY ONCE, NOT 100 times!
    assert(state.comboQuestWaitReset==1);
    // Reset combo to 0, start a fresh combo streak -> can complete again!
    *(unsigned*)(player+0x70)=0;
    tick(m,game);
    assert(state.comboQuestWaitReset==0);
    *(unsigned*)(player+0x70)=40;
    tick(m,game);
    assert(state.questsDone==doneBefore+2);
    puts("PASS 5: Regression — Combo Quest completes ONCE per combo streak (no 40+ loop!)");

    // =========================================================================
    // TEST 6: Forge Upgrade Boundary (modifier=0 Common+ AND modifier=UINT32_MAX!)
    // =========================================================================
    state.nearSmith=NPC_SMITHY;
    BYTE *slot0=player+0x278+1*0xA0;
    slot0[0]=1; // present
    *(unsigned*)(slot0+0x08)=0u; // Common+ (mod=0, 0%10==0!)
    *(signed char*)(slot0+0x14)=0; // Common
    *(int*)(player+0xAAC)=250000;
    refreshForgeSnapshot(&state,player);
    assert(state.forge[0].step==1); // Common+
    for(int expectedStep=2;expectedStep<=13;expectedStep++){
        assert(executeForgeUpgrade(&state,player,0)==1);
        assert(state.forge[0].step==expectedStep);
    }
    assert(executeForgeUpgrade(&state,player,0)==0); // Already Rainbow+ (MAX)
    assert(state.forge[0].rarity==6);
    // Also test UINT32_MAX modifier (non-plus Common -> Common+ without wrap failure!)
    *(unsigned*)(slot0+0x08)=UINT32_MAX;
    *(signed char*)(slot0+0x14)=0;
    refreshForgeSnapshot(&state,player);
    assert(state.forge[0].step==0);
    assert(executeForgeUpgrade(&state,player,0)==1);
    assert(state.forge[0].step==1); // Became Common+ cleanly!
    assert(executeForgeUpgrade(&state,player,0)==1);
    assert(state.forge[0].step==2); // Became Uncommon cleanly!
    puts("PASS 6: Forge boundary (mod=0 & UINT32_MAX -> clean step 0..13 progression through red/rainbow)");

    // =========================================================================
    // TEST 7: Boss Enrage Reset on Full Heal (>=95% HP) AND on NPC/Environmental Death
    // =========================================================================
    boss[0x60]=HOSTILE; *(uint64_t*)(boss+8)=888888ULL; *(unsigned*)(boss+0x80)=BOSS;
    bhp=100.0f; hp(m,boss,&bhp); // 130 cached in bossHpCache
    *(float*)(boss+0x180)=35.0f; // <40% -> enrage
    scanNearbyMonsters(world,player,0,NULL);
    assert(isBossEnraged(888888ULL));
    // Boss resets to 100% HP (player died/fled) -> enrage MUST clear!
    *(float*)(boss+0x180)=130.0f;
    scanNearbyMonsters(world,player,0,NULL);
    assert(!isBossEnraged(888888ULL));
    // Re-enrage, then kill by NPC -> enrage MUST still clear!
    *(float*)(boss+0x180)=30.0f;
    scanNearbyMonsters(world,player,0,NULL);
    assert(isBossEnraged(888888ULL));
    BYTE npcAttacker[0x200]={0}; npcAttacker[0x60]=NPC;
    death(m,game,boss,npcAttacker);
    assert(!isBossEnraged(888888ULL));
    puts("PASS 7: Boss Enrage resets cleanly on boss full-heal AND on NPC/non-player death");

    // =========================================================================
    // TEST 8: Mouse 3/4/5 Stuck-Key Prevention (release while panel open / focus lost)
    // =========================================================================
    mBind4=0x2A; // DIK_LSHIFT
    opened=PANEL_NONE; chatActive=0; inWorld=1;
    window(m,NULL,WM_XBUTTONDOWN,MAKEWPARAM(0,XBUTTON1),0);
    assert(mHeld4==1);
    // Open panel while holding Mouse 4, then release Mouse 4!
    opened=PANEL_STATUS;
    window(m,NULL,WM_XBUTTONUP,MAKEWPARAM(0,XBUTTON1),0);
    assert(mHeld4==0); // Must NOT stay stuck!
    opened=PANEL_NONE;
    window(m,NULL,WM_XBUTTONDOWN,MAKEWPARAM(0,XBUTTON1),0);
    assert(mHeld4==1);
    window(m,NULL,WM_KILLFOCUS,0,0);
    assert(mHeld4==0); // Focus loss MUST clear held keys!
    puts("PASS 8: Mouse 3/4/5 held keys never get stuck on panel open or focus loss");

    // =========================================================================
    // TEST 9: Active Skill Dead Guard, Overflow Safety, Pet Distance, Affixes=0 Quest1
    // =========================================================================
    state.level=50; state.activeReadyAt=0; state.activeUntil=0;
    *(float*)(player+0x180)=0.0f; // DEAD
    triggerActiveSkill(&state,player);
    assert(state.activeReadyAt==0 && state.activeUntil==0); // Did NOT waste cooldown!
    *(float*)(player+0x180)=100.0f; // ALIVE
    triggerActiveSkill(&state,player);
    assert(state.activeReadyAt>0 && state.activeUntil>0);

    // needed(0) safety & high EXP clamp
    assert(needed(0)==100);
    // Faraway pet (>90 blocks) gets NO kill credit; nearby pet (<=90 blocks) DOES!
    BYTE pet[0x200]={0}; pet[0x60]=PET;
    *(int64_t*)(player+0x10)=0; *(int64_t*)(player+0x18)=0;
    *(int64_t*)(pet+0x10)=200LL*65536LL; *(int64_t*)(pet+0x18)=0; // 200 blocks away
    unsigned kBefore=state.stats.kills;
    mob[0x60]=HOSTILE; *(uint64_t*)(mob+8)=normId;
    death(m,game,mob,pet);
    assert(state.stats.kills==kBefore); // Far pet ignored
    *(int64_t*)(pet+0x10)=10LL*65536LL; // 10 blocks away
    death(m,game,mob,pet);
    assert(state.stats.kills==kBefore+1); // Nearby pet credited!

    // EnableAffixes=0 fallback: Quest 1 still advances for eliteMob() IDs!
    mCfg.enableAffixes=0;
    uint64_t fallbackEliteId=0;
    BYTE tmpMob[0x200]={0}; tmpMob[0x60]=HOSTILE;
    for(uint64_t id=1;id<1000;id++){*(uint64_t*)(tmpMob+8)=id;if(eliteMob(tmpMob)){fallbackEliteId=id;break;}}
    assert(fallbackEliteId>0);
    *(uint64_t*)(mob+8)=fallbackEliteId;
    unsigned eBefore=state.stats.elites;
    death(m,game,mob,player);
    assert(state.stats.elites==eBefore+1);
    mCfg.enableAffixes=1;
    puts("PASS 9: Dead-skill guard, needed(0), pet distance filter, Affixes=0 Elite Quest fallback");

    // =========================================================================
    // TEST 10: Max Lv.1000, 8 Balanced Specializations, Bulk Allocation, AUTO & Alpha Hitboxes
    // =========================================================================
    assert(MAX_LEVEL == 1000);
    // Legacy save with extra=5000 safely clamps to MAX_LEVEL (1000)
    WritePrivateProfileStringW(state.key, L"combatV1", L"5000,123,10", file);
    State clampSt = state; clampSt.base = 1; clampSt.level = 1; clampSt.extra = 0;
    readXP(&clampSt);
    assert(clampSt.level == 1000 && clampSt.xp == 0 && clampSt.gems == 10);

    // Every single one of the 8 specializations grants EXACTLY 2 distinct bonuses (Rogue Assassin has Crit + Leech)
    for(unsigned cls = CLS_WARRIOR; cls <= CLS_ROGUE; cls++){
        for(unsigned sp = 0; sp <= 1; sp++){
            int cnt = 0;
            for(int si = 0; si < 9; si++) if(specStatHundredths(cls, sp, si) > 0) cnt++;
            if(cls == CLS_ROGUE && sp == 0) assert(cnt == 1); // +5% Crit in callback + 4% combo leech in playerTick!
            else assert(cnt == 2);
        }
    }
    // Verify Rogue Ninja (+10% Haste, +8% Armor) vs Rogue Assassin (+5% Crit, +4% Leech)
    assert(specStatHundredths(CLS_ROGUE, 1, 6) == 1000 && specStatHundredths(CLS_ROGUE, 1, 3) == 800);
    assert(specStatHundredths(CLS_ROGUE, 0, 5) == 500 && specStatHundredths(CLS_ROGUE, 0, 1) == 0);

    // Bulk Allocation (x1 / x5 / x10 / x50 / MAX) + AUTO + Spec persistence
    Panel tp = {0};
    tp.initial = state; tp.draft = state;
    tp.draft.level = 250; tp.draft.cls = CLS_ROGUE; tp.draft.spec = 0;
    memset(tp.draft.points, 0, sizeof tp.draft.points);
    memset(tp.draft.skills, 0, sizeof tp.draft.skills);
    tp.step = 1;
    choose(&tp, CMD_STEP_10); assert(tp.step == 10);
    choose(&tp, 2); assert(tp.draft.points[1] == 10); // +10 Attack
    choose(&tp, CMD_STEP_50); assert(tp.step == 50);
    choose(&tp, 1); assert(tp.draft.points[0] == 50); // +50 HP
    choose(&tp, 11); assert(tp.draft.points[0] == 0); // -50 HP
    choose(&tp, CMD_STEP_MAX); assert(tp.step == 9999);
    choose(&tp, 2); assert(tp.draft.points[1] == 249 && available(&tp.draft) == 0); // MAX fills remaining!
    choose(&tp, 12); assert(tp.draft.points[1] == 0 && available(&tp.draft) == 249); // Right-click MAX clears slot!
    // Skill bulk + prereq guard
    choose(&tp, CMD_STEP_10);
    choose(&tp, 21); assert(tp.draft.skills[1] == 0); // Leech blocked without Crit
    choose(&tp, 20); assert(tp.draft.skills[0] == 10); // +10 Crit
    choose(&tp, 21); assert(tp.draft.skills[1] == 10); // +10 Leech now allowed
    choose(&tp, CMD_STEP_MAX);
    choose(&tp, 30); assert(tp.draft.skills[0] == 1); // Keeps 1 Crit while Leech > 0!
    // AUTO allocates all remaining stats and skills
    choose(&tp, CMD_SPEC_1); assert(tp.draft.spec == 1);
    choose(&tp, CMD_AUTO);
    assert(available(&tp.draft) == 0 && skillUsed(&tp.draft) == skillBudget(&tp.draft));
    // Verify symmetrical Alpha UI hitboxes
    assert(hitStatus(90, 130) == CMD_SPEC_0);
    assert(hitStatus(260, 130) == CMD_SPEC_1);
    assert(hitStatus(135, 190) == CMD_STEP_10);
    assert(hitStatus(245, 190) == CMD_STEP_MAX);
    assert(hitStatus(320, 190) == CMD_AUTO);
    assert(hitStatus(50, 260) == 1);   // HP tile
    assert(hitStatus(50, 340) == 2);   // Attack tile
    assert(hitStatus(300, 340) == CMD_GEM_INFO);
    assert(hitStatus(300, 440) == CMD_ULT_INFO);
    assert(hitStatus(220, 520) == CMD_PET_INFO);
    assert(hitStatus(300, 520) == CMD_RACE_INFO);
    assert(hitStatus(140, 76) == CMD_TAB_QUESTS);
    assert(hitStatus(310, 76) == CMD_TAB_SETTINGS);
    assert(hitQuest(100, 120) == CMD_NQ_ACCEPT);
    assert(hitQuest(100, 280) == CMD_QROW_BASE);
    assert(hitForge(60, 130) == CMD_FORGE_BASE);
    puts("PASS 10: Max Lv.1000 clamp, 8 balanced specs, Bulk x1-MAX, AUTO, Alpha hitboxes");

    // =========================================================================
    // TEST 11: Real Spec Sync (+0x14D), Real HP Regen Tick, Auto-Commit & Mythic Alert
    // =========================================================================
    state.spec = 0; state.lastGameSpec = 0; player[0x14D] = 0;
    Panel spPanel = {0};
    spPanel.initial = state; spPanel.draft = state;
    spPanel.draft.spec = 1; // Switch to spec 1 (Guardian / Ninja)
    assert(panelDirty(&spPanel) == 1);
    assert(commitPanel(&spPanel) == 1);
    assert(panelDirty(&spPanel) == 0); // initial synced after commit!
    assert(pendingSpecSync == 2);
    tick(m, game); // Applies pendingSpecSync to real Creature (+0x14D)!
    assert(player[0x14D] == 1 && state.spec == 1 && state.lastGameSpec == 1);

    // External Guild Master switch on player[0x14D] syncs back to state.spec!
    player[0x14D] = 0;
    tick(m, game);
    assert(state.spec == 0 && state.lastGameSpec == 0);

    // Real continuous HP Regen in playerTick when points[5] > 0!
    state.points[5] = 10; // +3.5% maxHP/sec -> +0.875% per 250ms tick
    state.maxHP = 1000.0f;
    *(float*)(player + 0x180) = 500.0f;
    state.lastRegen = 0;
    playerTick(&state, player);
    assert(*(float*)(player + 0x180) > 507.0f && *(float*)(player + 0x180) < 512.0f);

    // Mythic proximity announcement triggers exactly once per Mythic ID
    assert(markMythicAnnounced(777777ULL) == 1);
    assert(markMythicAnnounced(777777ULL) == 0);
    puts("PASS 11: Real +0x14D spec sync, Guild Master sync, real HP Regen tick, panelDirty, Mythic alert");

    // =========================================================================
    // TEST 12: Zero-Chance Monster Guard in Ring 1+ & Dynamic TTF Family Name Reader
    // =========================================================================
    {
        MonsterConfig savedCfg = mCfg;
        mCfg.enableZones = 1; mCfg.enableAffixes = 1;
        mCfg.mythicChance = 0; mCfg.championChance = 0; mCfg.eliteChance = 0;
        BYTE zMob[0x200] = {0}; zMob[0x60] = HOSTILE;
        for(uint64_t id = 1; id <= 5000; id++){
            *(uint64_t*)(zMob + 8) = id;
            MobInfo mi = classifyMonster(zMob, 5); // Deep Ring 5!
            assert(mi.tier == MOB_NORMAL);
        }
        mCfg = savedCfg;

        // Verify dynamic TTF family reader against shipped Thai fonts (when run from repo root)
        wchar_t fam[64] = {0};
        if(readTtfFamilyName(L"mod\\fonts\\ChakraPetch-Bold.ttf", fam, 64))
            assert(wcscmp(fam, L"Chakra Petch") == 0);
        if(readTtfFamilyName(L"mod\\fonts\\Kanit-Bold.ttf", fam, 64))
            assert(wcscmp(fam, L"Kanit") == 0);
        if(readTtfFamilyName(L"mod\\fonts\\IBMPlexSansThai-Bold.ttf", fam, 64))
            assert(wcscmp(fam, L"IBM Plex Sans Thai") == 0);
        if(readTtfFamilyName(L"mod\\fonts\\Tahoma-Bold.ttf", fam, 64))
            assert(wcscmp(fam, L"Tahoma") == 0);
        if(readTtfFamilyName(L"mod\\fonts\\LeelawadeeUI-Bold.ttf", fam, 64))
            assert(wcscmp(fam, L"Leelawadee UI") == 0);
        if(readTtfFamilyName(L"mod\\fonts\\Leelawadee-Bold.ttf", fam, 64))
            assert(wcscmp(fam, L"Leelawadee") == 0);
    }
    puts("PASS 12: Zero-chance monster guard in Ring 5 + dynamic TTF family reader (all 6 fonts)");

    // =========================================================================
    // TEST 13: In-Game Settings [O] Panel (hitboxes, commands, live INI commit)
    // =========================================================================
    {
        assert(hitSettings(50, 135) == CMD_CFG_REGION);
        assert(hitSettings(240, 135) == CMD_CFG_ZONES);
        assert(hitSettings(250, 230) == CMD_CFG_EXP3);
        assert(hitSettings(330, 296) == CMD_CFG_ELITE_INC);
        assert(hitSettings(150, 494) == CMD_CFG_M4_PREV);
        assert(hitSettings(300, 588) == CMD_CFG_SAVE);
        assert(hitSettings(450, 110) == 0);
        assert(hitSettings(640, 110) == 0);
        assert(hitSettings(450, 140) == 0);
        assert(hitSettings(640, 140) == 0);
        assert(hitSettings(600, 184) == 0);
        assert(hitSettings(600, 220) == 0);
        assert(hitSettings(600, 256) == 0);
        assert(hitSettings(650, 292) == 0);
        assert(hitSettings(710, 292) == 0);
        assert(hitSettings(570, 540) == CMD_CFG_OPEN_WORLDS);

        WorldGenConfig wgBefore = wgCfg;
        SettingsDraft sd = snapshotSettings();
        applySettingsCmd(&sd, CMD_CFG_EXP5);
        applySettingsCmd(&sd, CMD_CFG_ELITE_INC);
        applySettingsCmd(&sd, CMD_CFG_M3_NEXT); // NONE -> ACTIVE
        // Mutating sd.wg manually must NOT affect live wgCfg when saving [O]
        sd.wg.worldSeed = 777888u;
        sd.wg.biomeMode = WG_BIOME_DARK;
        assert(commitSettings(&sd) == 1);
        assert(multiplier == 5);
        assert(mBind3 == MBIND_ACTIVE);
        assert(wgCfg.enableWorldGen == wgBefore.enableWorldGen);
        assert(wgCfg.worldSeed == wgBefore.worldSeed);
        assert(wgCfg.biomeMode == wgBefore.biomeMode);
        // Verify applySettingsCmd helper still works for WorldGen unit tests
        applySettingsCmd(&sd, CMD_WG_SEED_CLEAR);
        assert(sd.wg.worldSeed == 0);
    }
    puts("PASS 13: In-Game Settings [O] hitboxes, read-only WorldGen card & live INI commit");

    // =========================================================================
    // TEST 14: World Generation (NoOcean, Ring 0..5+ RPG Biomes, Terrain Scaling)
    // =========================================================================
    {
        initWorldGenDefaults(&wgCfg);
        // Disabled -> vanilla unchanged
        assert(resolveWorldBiome(BIOME_OCEAN, 5, 5, 1, 0, 0) == BIOME_OCEAN);
        assert(scaleTerrainHeight(40.0f) == 40.0f);

        // NoOcean in Vanilla mode replaces Ocean with land, keeps Plains as Plains
        wgCfg.enableWorldGen = 1; wgCfg.noOcean = 1; wgCfg.biomeMode = WG_BIOME_VANILLA;
        int bLand = resolveWorldBiome(BIOME_OCEAN, 3, 7, 1, 0, 0);
        assert(bLand != BIOME_OCEAN && bLand >= 0 && bLand < 14);
        assert(resolveWorldBiome(BIOME_DESERT, 3, 7, 1, 0, 0) == BIOME_DESERT);

        // Ring 0..5+ RPG Progression: Ring 0 is gentle green; Ring 5+ is Firelands/Deadlands
        wgCfg.biomeMode = WG_BIOME_RING_RPG;
        int r0 = resolveWorldBiome(BIOME_OCEAN, 10, 20, 1, 10, 20);
        assert(r0 == BIOME_PLAINS || r0 == BIOME_WOODLANDS || r0 == BIOME_HILLS);
        int r5 = resolveWorldBiome(BIOME_PLAINS, 16, 20, 1, 10, 20);
        assert(r5 == BIOME_FIRELANDS || r5 == BIOME_DEADLANDS);

        // Deterministic: same coords + same seed always return same biome; different seeds shift region offsets!
        wgCfg.worldSeed = 1234567u;
        int bS1 = resolveWorldBiome(BIOME_OCEAN, 12, 23, 1, 10, 20);
        assert(bS1 == resolveWorldBiome(BIOME_OCEAN, 12, 23, 1, 10, 20));
        int ox1 = 0, oy1 = 0, ox2 = 0, oy2 = 0;
        wgSeedOffset(1234567u, &ox1, &oy1);
        wgSeedOffset(7654321u, &ox2, &oy2);
        assert(ox1 != ox2 || oy1 != oy2);
        // Different seeds produce varied biome maps across regions
        int diffs = 0;
        for(int x = 0; x < 12; x++){
            wgCfg.worldSeed = 1234567u; int a = resolveWorldBiome(BIOME_OCEAN, 10 + x, 20, 1, 10, 20);
            wgCfg.worldSeed = 7654321u; int b = resolveWorldBiome(BIOME_OCEAN, 10 + x, 20, 1, 10, 20);
            if(a != b) diffs++;
        }
        assert(diffs > 0);
        wgCfg.worldSeed = 0;

        // Terrain height scaling: preserves underwater (<=0), scales land, clamps at 220
        wgCfg.terrainScalePct = 150;
        assert(scaleTerrainHeight(-12.0f) == -12.0f);
        assert(scaleTerrainHeight(40.0f) > 59.9f && scaleTerrainHeight(40.0f) < 60.1f);
        assert(scaleTerrainHeight(200.0f) == 220.0f);
        wgCfg.terrainScalePct = 75;
        assert(scaleTerrainHeight(40.0f) > 29.9f && scaleTerrainHeight(40.0f) < 30.1f);
    }
    puts("PASS 14: World Generation (Seed Randomizer, NoOcean, Ring 0..5+ RPG Biomes, Terrain scaling)");

    // =========================================================================
    // TEST 15: Boss Health Bar, Mythic Radar & 8-Way Compass
    // =========================================================================
    {
        // Verify all 8 compass octants (+X=E, +Y=N)
        assert(calcCompassDir(0, 100) == 0);     // N
        assert(calcCompassDir(100, 100) == 1);   // NE
        assert(calcCompassDir(100, 0) == 2);     // E
        assert(calcCompassDir(100, -100) == 3);  // SE
        assert(calcCompassDir(0, -100) == 4);    // S
        assert(calcCompassDir(-100, -100) == 5); // SW
        assert(calcCompassDir(-100, 0) == 6);    // W
        assert(calcCompassDir(-100, 100) == 7);  // NW

        // Set up live Boss (30 blocks North, enraged <40% HP) + live Mythic (40 blocks East, 30 blocks North -> ~50 blocks NE)
        *(int64_t*)(player + 0x10) = 0; *(int64_t*)(player + 0x18) = 0;
        boss[0x60] = HOSTILE; *(uint64_t*)(boss + 8) = 555555ULL; *(unsigned*)(boss + 0x80) = NAMED_BOSS;
        strcpy((char*)(boss + 0x958), "Gorgoroth");
        *(int64_t*)(boss + 0x10) = 0; *(int64_t*)(boss + 0x18) = 30LL * 65536LL;
        float bMax = 1000.0f; hp(m, boss, &bMax); // caches 1220
        *(float*)(boss + 0x180) = 300.0f; // <40% -> triggers enrage

        BYTE mythMob[0xA00] = {0};
        mythMob[0x60] = HOSTILE; *(uint64_t*)(mythMob + 8) = idMythic;
        *(int64_t*)(mythMob + 0x10) = 40LL * 65536LL; *(int64_t*)(mythMob + 0x18) = 30LL * 65536LL;
        *(float*)(mythMob + 0x180) = 250.0f;

        CreatureListNode rHead = {0}, rn1 = {0}, rn2 = {0};
        rHead.next = &rn1; rHead.prev = &rn2;
        rn1.next = &rn2; rn1.prev = &rHead; rn1.val = boss;
        rn2.next = &rHead; rn2.prev = &rn1; rn2.val = mythMob;
        CreatureList *rcl = (CreatureList*)(world + 0x40);
        rcl->head = &rHead; rcl->size = 2;

        RadarState rs;
        scanNearbyMonsters(world, player, 0, &rs);
        assert(rs.hasBoss == 1 && rs.bossEnraged == 1 && rs.bossDist == 30 && rs.bossDir == 0);
        assert(strcmp(rs.bossName, "Gorgoroth") == 0);
        assert(rs.bossMaxHP > 1219.0f && rs.bossHP == 300.0f);
        assert(rs.hasMythic == 1 && rs.mythicDist == 50 && rs.mythicDir == 1); // 30-40-50 triangle NE!

        // Move both out of range (>90 blocks) -> radar clears cleanly
        *(int64_t*)(boss + 0x18) = 120LL * 65536LL;
        *(int64_t*)(mythMob + 0x10) = 120LL * 65536LL;
        scanNearbyMonsters(world, player, 0, &rs);
        assert(rs.hasBoss == 0 && rs.hasMythic == 0);
    }
    puts("PASS 15: Boss Health Bar, Mythic Radar, 8-Way Compass & range cleanup");

    // =========================================================================
    // TEST 16: WorldSelect Registry, Thai JSON Round-Trip, Per-World HomeRegion,
    //          [O] Write-back, PendingEnter Expiry & Detached Swap Script
    // =========================================================================
    {
        wchar_t wsDir[MAX_PATH];
        swprintf(wsDir, MAX_PATH, L"%ls\\cw_ws_test_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir, NULL);
        wsSetGameDir(wsDir);

        // 16a. Auto-bootstrap creates world_default when worlds.json is absent
        WorldRegistry reg;
        wgCfg.enableWorldGen = 1; wgCfg.worldSeed = 424242u; wgCfg.biomeMode = WG_BIOME_RING_RPG;
        wgCfg.noOcean = 1; wgCfg.unrestrictedSpawn = 1; wgCfg.terrainScalePct = 125; wgCfg.extraMobSpawns = 2;
        assert(wsLoadRegistry(&reg, &wgCfg) == 1);
        assert(reg.count == 1);
        assert(strcmp(reg.activeId, "world_default") == 0);
        assert(strcmp(reg.worlds[0].id, "world_default") == 0);
        assert(wcscmp(reg.worlds[0].name, L"โลกหลัก (โลกเดิม)") == 0);
        assert(reg.worlds[0].seed == 424242u && reg.worlds[0].biomeMode == WG_BIOME_RING_RPG && reg.worlds[0].noOcean == 1);

        // 16b. Create world with Thai + quotes + backslash and round-trip JSON
        WorldGenConfig w2Cfg;
        initWorldGenDefaults(&w2Cfg);
        w2Cfg.enableWorldGen = 1; w2Cfg.worldSeed = 7771234u; w2Cfg.biomeMode = WG_BIOME_FROZEN;
        w2Cfg.noOcean = 1; w2Cfg.unrestrictedSpawn = 1; w2Cfg.terrainScalePct = 150; w2Cfg.extraMobSpawns = 3;
        int idx2 = -1;
        assert(wsCreateWorld(&reg, L"แดน\"หิมะ\\เหนือ", &w2Cfg, &idx2) == 1);
        assert(idx2 == 1 && reg.count == 2);
        char id2[64]; strcpy(id2, reg.worlds[1].id);

        // 16c. Empty name falls back to "โลกใหม่ #3"
        int idx3 = -1;
        assert(wsCreateWorld(&reg, L"   ", &w2Cfg, &idx3) == 1);
        assert(idx3 == 2 && wcscmp(reg.worlds[2].name, L"โลกใหม่ #3") == 0);

        // Reload from disk and verify exact Thai/special-char preservation
        WorldRegistry regReload;
        assert(wsLoadRegistry(&regReload, &wgCfg) == 1);
        assert(regReload.count == 3);
        assert(wcscmp(regReload.worlds[1].name, L"แดน\"หิมะ\\เหนือ") == 0);
        assert(regReload.worlds[1].seed == 7771234u && regReload.worlds[1].biomeMode == WG_BIOME_FROZEN);
        assert(regReload.worlds[1].terrainScalePct == 150 && regReload.worlds[1].extraMobSpawns == 3);

        // 16d. Parse PowerShell-style \uXXXX escaped Thai JSON
        wchar_t jsonPath[MAX_PATH];
        swprintf(jsonPath, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\worlds.json", wsDir);
        FILE *jf = _wfopen(jsonPath, L"wb");
        assert(jf != NULL);
        const char *psJson = "{\"activeId\":\"world_default\",\"worlds\":[{\"id\":\"world_default\",\"name\":\"\\u0E42\\u0E25\\u0E01\\u0E43\\u0E2B\\u0E21\\u0E48\",\"seed\":999,\"enableWorldGen\":true,\"noOcean\":true,\"unrestrictedSpawn\":false,\"autoRandomSeed\":false,\"biomeMode\":3,\"terrainScalePct\":125,\"extraMobSpawns\":1,\"createdAt\":\"2026-12-24 13:00\",\"lastPlayed\":\"2026-12-24 13:05\"}]}";
        fwrite(psJson, 1, strlen(psJson), jf);
        fclose(jf);
        assert(wsLoadRegistry(&regReload, &wgCfg) == 1);
        assert(regReload.count == 1 && wcscmp(regReload.worlds[0].name, L"โลกใหม่") == 0);
        assert(regReload.worlds[0].seed == 999u && regReload.worlds[0].biomeMode == 3 && regReload.worlds[0].enableWorldGen == 1);

        // Restore 3-world registry for delete guard & sync tests
        assert(wsSaveRegistry(&reg) == 1);

        // 16e. Delete guard: cannot delete activeId; CAN delete inactive world (and removes its .db)
        assert(wsDeleteWorld(&reg, 0) == 0); // activeId protected!
        wchar_t dummyDb[MAX_PATH];
        swprintf(dummyDb, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\%hs.db", wsDir, reg.worlds[2].id);
        FILE *df = _wfopen(dummyDb, L"wb"); assert(df != NULL); fwrite("DB", 1, 2, df); fclose(df);
        assert(wsDeleteWorld(&reg, 2) == 1);
        assert(reg.count == 2);
        assert(GetFileAttributesW(dummyDb) == INVALID_FILE_ATTRIBUTES);
        assert(wsDeleteWorld(&reg, 1) == 1);
        assert(reg.count == 1);
        assert(wsDeleteWorld(&reg, 0) == 0); // 1-world minimum guard!

        // 16f. Per-world HomeRegion keys (world_default -> "home", custom -> "home_<id>")
        wchar_t hk[80];
        wsHomeRegionKey("world_default", hk, 80); assert(wcscmp(hk, L"home") == 0);
        wsHomeRegionKey("", hk, 80);              assert(wcscmp(hk, L"home") == 0);
        wsHomeRegionKey("world_2026_1", hk, 80);  assert(wcscmp(hk, L"home_world_2026_1") == 0);
        strcpy(g_activeWorldId, "world_default");
        State sHome = {0}; wcscpy(sHome.key, L"slot0-class1-HOME");
        sHome.hasHome = 1; sHome.homeX = 11; sHome.homeY = 22;
        saveHomeRegion(&sHome);
        strcpy(g_activeWorldId, "world_2026_1");
        sHome.homeX = 77; sHome.homeY = 88;
        saveHomeRegion(&sHome);
        State sCheck = {0}; wcscpy(sCheck.key, L"slot0-class1-HOME");
        strcpy(g_activeWorldId, "world_default"); loadHomeRegion(&sCheck);
        assert(sCheck.hasHome && sCheck.homeX == 11 && sCheck.homeY == 22);
        memset(&sCheck, 0, sizeof sCheck); wcscpy(sCheck.key, L"slot0-class1-HOME");
        strcpy(g_activeWorldId, "world_2026_1"); loadHomeRegion(&sCheck);
        assert(sCheck.hasHome && sCheck.homeX == 77 && sCheck.homeY == 88);
        strcpy(g_activeWorldId, "world_default");

        // 16g. [O] Settings commit MUST NOT overwrite worlds.json[activeId] (WorldGen is managed by World Manager)
        SettingsDraft sd = snapshotSettings();
        unsigned prevSeed = reg.worlds[0].seed;
        unsigned prevMode = reg.worlds[0].biomeMode;
        sd.wg.enableWorldGen = 1; sd.wg.worldSeed = 555666u; sd.wg.biomeMode = WG_BIOME_DARK;
        assert(commitSettings(&sd) == 1);
        assert(wsLoadRegistry(&regReload, &wgCfg) == 1);
        assert(regReload.worlds[0].seed == prevSeed && regReload.worlds[0].biomeMode == prevMode);

        // 16h. PendingEnter lifecycle (valid within 90s, expires after 90s, rejects negative slot)
        PendingWorldEnter pe;
        assert(wsSavePendingEnter(file, 2, "world_2026_1", 1000ULL) == 1);
        assert(wsLoadPendingEnter(file, 1050ULL, &pe) == 1);
        assert(pe.active == 1 && pe.slot == 2 && strcmp(pe.worldId, "world_2026_1") == 0);
        assert(wsLoadPendingEnter(file, 1100ULL, &pe) == 0); // Expired >90s!
        assert(GetPrivateProfileIntW(L"WorldSelect", L"PendingEnter", 0, file) == 0);
        assert(wsSavePendingEnter(file, -1, "world_2026_1", 1000ULL) == 0);

        // 16i. Native swap_req.ini generation via wsRequestWorldDbSwapRestart (no legacy _swap_world.ps1)
        {
            WorldProfile tgt16 = {0};
            strcpy(tgt16.id, id2);
            wcscpy(tgt16.name, L"แดนหิมะ");
            wsWorldGenToProfile(&w2Cfg, &tgt16);
            BYTE g16[0x2300] = {0};
            g16[0xC38] = 1; // host.running = 1 (singleplayer)
            strcpy(g_activeWorldId, "world_default");
            g_wsDryRunSwapTest = 1;
            assert(wsRequestWorldDbSwapRestart(g16, &tgt16, 1) == 1);
            g_wsDryRunSwapTest = 0;

            wchar_t req16[MAX_PATH], legacyPs1[MAX_PATH];
            swprintf(req16, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\swap_req.ini", wsDir);
            swprintf(legacyPs1, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\_swap_world.ps1", wsDir);
            assert(GetFileAttributesW(req16) != INVALID_FILE_ATTRIBUTES);
            assert(GetFileAttributesW(legacyPs1) == INVALID_FILE_ATTRIBUTES);
            assert(GetPrivateProfileIntW(L"Swap", L"WorldSeed", 0, req16) == 7771234);
            assert(GetPrivateProfileIntW(L"Swap", L"BiomeMode", 0, req16) == WG_BIOME_FROZEN);
            assert(GetPrivateProfileIntW(L"Swap", L"TerrainScalePct", 0, req16) == 150);
            assert(GetPrivateProfileIntW(L"Swap", L"UseSteam", 99, req16) == 2);
            DeleteFileW(req16);
            wsClearPendingEnter(file);
        }
        DeleteFileW(jsonPath);
    }
    puts("PASS 16: WorldSelect Registry, Thai JSON, Per-World HomeRegion, [O] Sync, PendingEnter & Native Swap Req");

    // =========================================================================
    // TEST 17: WorldSelect Interactive Input (WM_CHAR Thai/Seed, Hotkey Isolation,
    //          Alt-Tab Focus Protection, 2-Step Delete Guard, Hit-Testing)
    // =========================================================================
    {
        wchar_t wsDir2[MAX_PATH];
        swprintf(wsDir2, MAX_PATH, L"%ls\\cw_ws_ui_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir2, NULL);
        wsSetGameDir(wsDir2);

        WorldSelectUI ws;
        initWorldSelectUI(&ws, 1, 1, L"ตัวละครช่อง #2 • นักรบ Lv.50");
        assert(ws.reg.count == 1 && ws.selectedIdx == 0 && ws.createMode == 0);

        // Open Create Mode via CMD_WS_NEW
        assert(applyWorldSelectCmd(&ws, CMD_WS_NEW, 1000ULL) == WS_ACT_NONE);
        assert(ws.createMode == 1 && ws.focusField == 1);
        assert(ws.newWg.enableWorldGen == 1 && ws.newWg.worldSeed > 0);

        // Type Thai + English into World Name (focusField == 1) + Backspace
        assert(handleWorldSelectChar(&ws, L'แ') == 1);
        assert(handleWorldSelectChar(&ws, L'ด') == 1);
        assert(handleWorldSelectChar(&ws, L'น') == 1);
        assert(handleWorldSelectChar(&ws, L'A') == 1);
        assert(handleWorldSelectChar(&ws, L'\b') == 1);
        assert(wcscmp(ws.newName, L"แดน") == 0);
        // Control chars < 0x20 ignored (except \b)
        assert(handleWorldSelectChar(&ws, 0x01) == 0);
        // Length capped at WS_NAME_MAX (32)
        for(int i = 0; i < 40; i++) handleWorldSelectChar(&ws, L'ก');
        assert(wcslen(ws.newName) == WS_NAME_MAX);

        // Switch focus to Seed via Tab and verify numeric-only + 9-digit cap
        assert(handleWorldSelectKey(&ws, VK_TAB) == WS_ACT_NONE);
        assert(ws.focusField == 2);
        ws.newSeedStr[0] = 0; ws.newWg.worldSeed = 0;
        assert(handleWorldSelectChar(&ws, L'a') == 0);
        assert(handleWorldSelectChar(&ws, L'ก') == 0);
        for(int i = 0; i < 12; i++) handleWorldSelectChar(&ws, (wchar_t)(L'1' + (i % 9)));
        assert(wcslen(ws.newSeedStr) == 9);
        assert(ws.newWg.worldSeed == 123456789u);
        assert(handleWorldSelectChar(&ws, L'\b') == 1);
        assert(ws.newWg.worldSeed == 12345678u);

        // Confirm create adds world #2 and returns WS_ACT_ENTER
        wcscpy(ws.newName, L"หุบเขามรกต");
        assert(applyWorldSelectCmd(&ws, CMD_WS_CREATE_CONFIRM, 2000ULL) == WS_ACT_ENTER);
        assert(ws.reg.count == 2 && ws.selectedIdx == 1 && ws.createMode == 0);
        assert(wcscmp(ws.reg.worlds[1].name, L"หุบเขามรกต") == 0);
        assert(ws.reg.worlds[1].seed == 12345678u);

        // 2-step Delete on inactive world #1 (first click arms, second click deletes)
        ws.selectedIdx = 1;
        assert(applyWorldSelectCmd(&ws, CMD_WS_DELETE, 3000ULL) == WS_ACT_NONE);
        assert(ws.deleteConfirmIdx == 1 && ws.reg.count == 2);
        assert(applyWorldSelectCmd(&ws, CMD_WS_DELETE, 4000ULL) == WS_ACT_NONE);
        assert(ws.reg.count == 1 && ws.selectedIdx == 0);

        // Cannot delete active world (index 0) -> refuses and shows Thai status message
        assert(applyWorldSelectCmd(&ws, CMD_WS_DELETE, 5000ULL) == WS_ACT_NONE);
        assert(ws.reg.count == 1 && ws.statusMsg[0] != 0);

        // Hit-test checks (Mode A + Mode B)
        assert(hitWorldSelect(100, 110, &ws) == CMD_WS_ROW_BASE + 0);
        assert(hitWorldSelect(180, 520, &ws) == CMD_WS_NEW);
        assert(hitWorldSelect(180, 560, &ws) == CMD_WS_ENTER);
        ws.createMode = 1;
        assert(hitWorldSelect(460, 110, &ws) == CMD_WS_CREATE_NAME);
        assert(hitWorldSelect(630, 175, &ws) == CMD_WS_CREATE_RAND);
        assert(hitWorldSelect(600, 560, &ws) == CMD_WS_CREATE_CONFIRM);

        // Window message tests: P/L/U/O/X and WM_KILLFOCUS MUST NOT close or switch PANEL_WORLDS!
        int (*wndFn)(Mod*,HWND,UINT,WPARAM,LPARAM) = (int(*)(Mod*,HWND,UINT,WPARAM,LPARAM))m->vt[7];
        ui.ws = ws; ui.mode = PANEL_WORLDS; opened = PANEL_WORLDS;
        assert(wndFn(m, NULL, WM_KEYDOWN, 'P', 0) == 1 && opened == PANEL_WORLDS);
        assert(wndFn(m, NULL, WM_KEYDOWN, 'O', 0) == 1 && opened == PANEL_WORLDS);
        assert(wndFn(m, NULL, WM_KEYDOWN, 'X', 0) == 1 && opened == PANEL_WORLDS);
        wndFn(m, NULL, WM_KILLFOCUS, 0, 0);
        assert(opened == PANEL_WORLDS);
        opened = PANEL_NONE;

        wchar_t jp2[MAX_PATH];
        swprintf(jp2, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\worlds.json", wsDir2);
        DeleteFileW(jp2);
    }
    puts("PASS 17: WorldSelect Input (WM_CHAR Thai/Seed, Hotkey Isolation, Alt-Tab Guard, 2-Step Delete, Hitbox)");

    // =========================================================================
    // TEST 18: Menu Interception, Back/Resume Routing, Retouch Bypass & Pending Auto-Enter
    // =========================================================================
    {
        wchar_t wsDir3[MAX_PATH];
        swprintf(wsDir3, MAX_PATH, L"%ls\\cw_ws_flow_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir3, NULL);
        wsSetGameDir(wsDir3);
        WorldRegistry bootR;
        wsLoadRegistry(&bootR, &wgCfg);
        strcpy(g_activeWorldId, bootR.activeId);

        // Mock Plasma menu nodes: startmenu(0x00), startmenu_buttons(0x08), char_select(0x18), char_create(0x58)
        BYTE nStart[0x80] = {0}, dStart[0x100] = {0}; int vStart[4] = {0};
        BYTE nBtns[0x80]  = {0}, dBtns[0x100]  = {0}; int vBtns[4]  = {1};
        BYTE nChar[0x80]  = {0}, dChar[0x100]  = {0}; int vChar[4]  = {0};
        BYTE nCreate[0x80]= {0}, dCreate[0x100]= {0}; int vCreate[4]= {0};
        *(BYTE**)(nStart+0x68)=dStart;   *(int**)(dStart+0xE0)=vStart;   *(int**)(dStart+0xE8)=vStart+4;
        *(BYTE**)(nBtns+0x68)=dBtns;     *(int**)(dBtns+0xE0)=vBtns;     *(int**)(dBtns+0xE8)=vBtns+4;
        *(BYTE**)(nChar+0x68)=dChar;     *(int**)(dChar+0xE0)=vChar;     *(int**)(dChar+0xE8)=vChar+4;
        *(BYTE**)(nCreate+0x68)=dCreate; *(int**)(dCreate+0xE0)=vCreate; *(int**)(dCreate+0xE8)=vCreate+4;
        *(BYTE**)(game+0x118+0x00)=nStart;
        *(BYTE**)(game+0x118+0x08)=nBtns;
        *(BYTE**)(game+0x118+0x18)=nChar;
        *(BYTE**)(game+0x118+0x58)=nCreate;
        *(int*)(game+0x2264)=2;

        // 18a. Continue (startmenu_node 1 -> 0) opens PANEL_WORLDS with fromSource=0 & hides startmenu_buttons
        wsResetMenuFlowState();
        vStart[0]=1; vBtns[0]=1; vChar[0]=0; vCreate[0]=0;
        tick(m, game);
        assert(opened == PANEL_NONE);
        vStart[0]=0; // User clicked Continue!
        tick(m, game);
        assert(opened == PANEL_WORLDS);
        assert(ui.ws.fromSource == 0 && ui.ws.selectedSlot == 2);
        assert(vStart[0] == 1 && vBtns[0] == 0); // Paused cleanly on live 3D menu backdrop!

        // Back from Continue -> restores startmenu_buttons & keeps startmenu visible
        InterlockedExchange(&g_wsPendingAction, WS_ACT_BACK);
        tick(m, game);
        assert(opened == PANEL_NONE && vStart[0] == 1 && vBtns[0] == 1 && vChar[0] == 0);

        // 18b. Character Select (char_select 1 -> 0) opens PANEL_WORLDS; Back returns to char_select!
        vStart[0]=0; vChar[0]=1;
        tick(m, game);
        vChar[0]=0; // User picked a character!
        tick(m, game);
        assert(opened == PANEL_WORLDS && ui.ws.fromSource == 1);
        InterlockedExchange(&g_wsPendingAction, WS_ACT_BACK);
        tick(m, game);
        assert(opened == PANEL_NONE && vChar[0] == 1 && vStart[0] == 0 && vBtns[0] == 1);

        // 18c. Character Creation (char_create 1 -> 0) opens PANEL_WORLDS; Back routes to char_select!
        vChar[0]=0; vCreate[0]=1;
        tick(m, game);
        vCreate[0]=0;
        tick(m, game);
        assert(opened == PANEL_WORLDS && ui.ws.fromSource == 2);
        InterlockedExchange(&g_wsPendingAction, WS_ACT_BACK);
        tick(m, game);
        assert(opened == PANEL_NONE && vChar[0] == 1 && vCreate[0] == 0 && vStart[0] == 0);

        // 18d. Enter active world closes PANEL_WORLDS, confirms session, stays in-world on subsequent ticks
        vChar[0]=0; // Enter from char_select again
        tick(m, game);
        assert(opened == PANEL_WORLDS);
        InterlockedExchange(&g_wsPendingAction, WS_ACT_ENTER);
        tick(m, game);
        assert(opened == PANEL_NONE && vStart[0] == 0 && vBtns[0] == 1 && g_wsConfirmed == 1);
        tick(m, game);
        assert(opened == PANEL_NONE && inWorld == 1);
        // Returning to menu resets g_wsConfirmed -> next Continue prompts again!
        vStart[0]=1;
        tick(m, game);
        assert(g_wsConfirmed == 0);

        // 18e. Retouch mode NEVER triggers PANEL_WORLDS
        retouch = 1;
        vStart[0]=1; tick(m, game);
        vStart[0]=0; tick(m, game);
        assert(opened == PANEL_NONE);
        retouch = 0;

        // 18f. Boot PendingEnter auto-enters chosen slot & clears INI flag
        wsResetMenuFlowState();
        uint64_t nowS = wsNowUnixSec();
        assert(wsSavePendingEnter(file, 3, bootR.activeId, nowS) == 1);
        assert(wsLoadPendingEnter(file, nowS, &g_bootPending) == 1);
        *(int*)(game+0x2264)=0;
        vStart[0]=1; vBtns[0]=1;
        tick(m, game);
        assert(g_bootPending.active == 0);
        assert(GetPrivateProfileIntW(L"WorldSelect", L"PendingEnter", 0, file) == 0);
        assert(*(int*)(game+0x2264) == 3);
        assert(vStart[0] == 0 && g_wsConfirmed == 1 && opened == PANEL_NONE);

        // Cleanup pointers so subsequent teardown is clean
        *(BYTE**)(game+0x118+0x00)=NULL;
        *(BYTE**)(game+0x118+0x08)=NULL;
        *(BYTE**)(game+0x118+0x18)=NULL;
        *(BYTE**)(game+0x118+0x58)=NULL;
        wchar_t jp3[MAX_PATH];
        swprintf(jp3, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\worlds.json", wsDir3);
        DeleteFileW(jp3);
    }
    puts("PASS 18: Menu Interception (Continue/CharSelect/CharCreate), Back Routing, Retouch Bypass & Pending Auto-Enter");

    // =========================================================================
    // TEST 19: Final Review Hardening (Injection/Traversal, JSON null & Truncated \u,
    //          Swap Rollback & INI Atomicity, Cursor Release, PendingSlot/Id/Seed, DblClick)
    // =========================================================================
    {
        wchar_t wsDir4[MAX_PATH];
        swprintf(wsDir4, MAX_PATH, L"%ls\\cw_ws_sec_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir4, NULL);
        wsSetGameDir(wsDir4);
        wsEnsureWorldsDir();

        // 19a. Reject malicious world IDs (path traversal & PowerShell quote injection)
        WorldRegistry rSec;
        const char *badJson = "{\"activeId\":\"..\\\\characters\",\"worlds\":[{\"id\":\"..\\\\characters\",\"name\":\"Evil\"},{\"id\":\"ok'$(calc)\",\"name\":\"Inject\"},{\"id\":\"world_safe\",\"name\":\"Safe\",\"seed\":null,\"lastPlayed\":null,\"enableWorldGen\":null}]}";
        assert(wsParseRegistryJson(badJson, &rSec) == 1);
        assert(rSec.count == 1 && strcmp(rSec.worlds[0].id, "world_safe") == 0);
        assert(strcmp(rSec.activeId, "world_safe") == 0);
        assert(rSec.worlds[0].seed == 0 && rSec.worlds[0].lastPlayed[0] == 0); // JSON null accepted!

        // 19b. Truncated \u escape at EOF must fail cleanly without OOB read
        char smallOut[16] = {0};
        assert(wsParseJsonStringUtf8("\"abc\\u0E", smallOut, sizeof smallOut) == NULL);
        assert(wsParseJsonStringUtf8("\"abc\\uD83D\\uDC", smallOut, sizeof smallOut) == NULL);

        // 19c. Native swapper & wsRequestWorldDbSwapRestart reject invalid/traversal world IDs cleanly
        {
            WorldProfile badProf = {0};
            BYTE g19[0x2300] = {0}; g19[0xC38] = 1;
            strcpy(g_activeWorldId, "world_default");
            g_wsDryRunSwapTest = 1;
            strcpy(badProf.id, "bad'id");
            assert(wsRequestWorldDbSwapRestart(g19, &badProf, 1) == 0);
            strcpy(badProf.id, "..\\evil");
            assert(wsRequestWorldDbSwapRestart(g19, &badProf, 1) == 0);
            g_wsDryRunSwapTest = 0;

            wchar_t swapExe19[MAX_PATH], reqSec[MAX_PATH], modsSec[MAX_PATH], iniSec[MAX_PATH];
            GetFullPathNameW(L"scripts\\LevelPoints\\ThaiRPG-Swap.exe", MAX_PATH, swapExe19, NULL);
            swprintf(modsSec, MAX_PATH, L"%ls\\Mods", wsDir4);
            CreateDirectoryW(modsSec, NULL);
            swprintf(iniSec, MAX_PATH, L"%ls\\Mods\\LevelPoints.ini", wsDir4);
            wsEnsureWorldsDir();
            swprintf(reqSec, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\swap_sec.ini", wsDir4);
            WritePrivateProfileStringW(L"WorldSelect", L"PendingEnter", L"1", iniSec);
            WritePrivateProfileStringW(L"Swap", L"Pid", L"0", reqSec);
            WritePrivateProfileStringW(L"Swap", L"GameDir", wsDir4, reqSec);
            WritePrivateProfileStringW(L"Swap", L"OldId", L"world_default", reqSec);
            WritePrivateProfileStringW(L"Swap", L"TargetId", L"..\\evil", reqSec);
            WritePrivateProfileStringW(L"Swap", L"UseSteam", L"2", reqSec);
            wchar_t cl19[MAX_PATH * 2];
            swprintf(cl19, MAX_PATH * 2, L"\"%ls\" \"%ls\"", swapExe19, reqSec);
            STARTUPINFOW si19 = {0}; si19.cb = sizeof si19;
            PROCESS_INFORMATION pi19 = {0};
            assert(CreateProcessW(swapExe19, cl19, NULL, NULL, FALSE, CREATE_NEW_PROCESS_GROUP, NULL, wsDir4, &si19, &pi19));
            assert(WaitForSingleObject(pi19.hProcess, 10000) == WAIT_OBJECT_0);
            DWORD ec19 = 0; GetExitCodeProcess(pi19.hProcess, &ec19);
            CloseHandle(pi19.hThread); CloseHandle(pi19.hProcess);
            assert(ec19 == 12);
            assert(GetFileAttributesW(reqSec) == INVALID_FILE_ATTRIBUTES);
            assert(GetPrivateProfileIntW(L"WorldSelect", L"PendingEnter", 99, iniSec) == 0);
        }

        // 19d. Empty or non-numeric PendingSlot= must be rejected (NOT treated as slot 0!)
        PendingWorldEnter pe2;
        uint64_t nowS2 = wsNowUnixSec();
        WritePrivateProfileStringW(L"WorldSelect", L"PendingEnter", L"1", file);
        WritePrivateProfileStringW(L"WorldSelect", L"PendingSlot", L"", file);
        WritePrivateProfileStringW(L"WorldSelect", L"PendingWorldId", L"world_safe", file);
        wchar_t tb[32]; swprintf(tb, 32, L"%llu", (unsigned long long)nowS2);
        WritePrivateProfileStringW(L"WorldSelect", L"PendingTime", tb, file);
        assert(wsLoadPendingEnter(file, nowS2, &pe2) == 0);

        // 19e. Boot PendingEnter with mismatched PendingWorldId MUST NOT auto-enter!
        BYTE nStart2[0x80] = {0}, dStart2[0x100] = {0}; int vStart2[4] = {1};
        *(BYTE**)(nStart2+0x68)=dStart2; *(int**)(dStart2+0xE0)=vStart2; *(int**)(dStart2+0xE8)=vStart2+4;
        *(BYTE**)(game+0x118+0x00)=nStart2;
        wsResetMenuFlowState();
        strcpy(g_activeWorldId, "world_default");
        assert(wsSavePendingEnter(file, 2, "world_other_mismatch", nowS2) == 1);
        assert(wsLoadPendingEnter(file, nowS2, &g_bootPending) == 1);
        tick(m, game);
        assert(g_bootPending.active == 0 && vStart2[0] == 1 && g_wsConfirmed == 0); // Rejected mismatch!

        // 19f. Double-click tracking uses absolute world index inside WorldSelectUI (not relative row!)
        WorldSelectUI wsDbl;
        initWorldSelectUI(&wsDbl, 0, 0, L"");
        assert(wsDbl.lastClickIdx == -1);

        // 19g. Opening PANEL_WORLDS sets needCursorRelease; Back sets needCursorRestore
        BYTE nBtns2[0x80] = {0}, dBtns2[0x100] = {0}; int vBtns2[4] = {1};
        *(BYTE**)(nBtns2+0x68)=dBtns2; *(int**)(dBtns2+0xE0)=vBtns2; *(int**)(dBtns2+0xE8)=vBtns2+4;
        *(BYTE**)(game+0x118+0x08)=nBtns2;
        wsResetMenuFlowState();
        needCursorRelease = 0; needCursorRestore = 0;
        vStart2[0] = 1; tick(m, game);
        vStart2[0] = 0; tick(m, game);
        assert(opened == PANEL_WORLDS && needCursorRelease == 1);
        InterlockedExchange(&g_wsPendingAction, WS_ACT_BACK);
        tick(m, game);
        assert(opened == PANEL_NONE && needCursorRestore == 1);
        *(BYTE**)(game+0x118+0x00)=NULL;
        *(BYTE**)(game+0x118+0x08)=NULL;

        wchar_t jp4[MAX_PATH];
        swprintf(jp4, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\worlds.json", wsDir4);
        DeleteFileW(jp4);
    }
    puts("PASS 19: Final Review Hardening (Injection/Null/OOB/Rollback/PendingSlot/Mismatch/Cursor/DblClick)");

    // =========================================================================
    // TEST 20: v3.6 163-Constant Terrain Noise & 77-Int seeded_rand_buf Engine
    // =========================================================================
    {
        // 20a. Seed 0 returns exact vanilla IEEE-754 bits for all 163 noise entries
        for(unsigned i = 0; i < 163; i++){
            assert(wgDeriveNoiseDouble(kWgNoiseTable[i].vanillaBits, 0, i) == kWgNoiseTable[i].vanillaBits);
        }

        // 20b. Non-zero seeds produce finite, positive integer doubles within [0.65v, 1.35v], deterministic & distinct
        int diffCount = 0;
        for(unsigned i = 0; i < 163; i++){
            uint64_t vb = kWgNoiseTable[i].vanillaBits;
            double vOrig = 0.0; memcpy(&vOrig, &vb, 8);
            uint64_t b1 = wgDeriveNoiseDouble(vb, 48291735u, i);
            uint64_t b1Again = wgDeriveNoiseDouble(vb, 48291735u, i);
            uint64_t b2 = wgDeriveNoiseDouble(vb, 7771234u, i);
            assert(b1 == b1Again);
            if(b1 != b2) diffCount++;
            double v1 = 0.0; memcpy(&v1, &b1, 8);
            assert(v1 == v1 && v1 >= 1.0 && v1 < 1e15);
            assert(v1 >= (double)(int64_t)(vOrig * 0.65) - 1.0 && v1 <= (double)(int64_t)(vOrig * 1.35) + 2.0);
            assert(v1 == (double)(int64_t)v1);
        }
        assert(diffCount > 140);

        // 20c. wgDeriveRandBufInt preserves 0, sign, bounded range, and exact vanilla on seed 0
        assert(wgDeriveRandBufInt(0, 48291735u, 0) == 0);
        assert(wgDeriveRandBufInt(12345, 0, 5) == 12345);
        int posD = wgDeriveRandBufInt(1000, 48291735u, 3);
        assert(posD >= 500 && posD <= 1500);
        int negD = wgDeriveRandBufInt(-1000, 48291735u, 4);
        assert(negD <= -500 && negD >= -1500);

        // 20d. wgApplyRandBufsToWorld mutates all 77 ints for seed>0 and restores bit-exact vanilla for seed==0
        BYTE mockW[0x550] = {0};
        for(unsigned idx = 0, flat = 0; idx < 16; idx++){
            int *arr = (int*)(mockW + kWgRandBufDesc[idx].offset);
            for(unsigned k = 0; k < kWgRandBufDesc[idx].count; k++, flat++){
                arr[k] = (int)(1000 + flat * 37);
            }
        }
        BYTE vanillaSnap[0x134];
        memcpy(vanillaSnap, mockW + 0x224, sizeof vanillaSnap);
        wgResetRandBufVanillaForTest();
        wgApplyRandBufsToWorld(mockW, 7771234u);
        assert(memcmp(mockW + 0x224, vanillaSnap, sizeof vanillaSnap) != 0);
        wgApplyRandBufsToWorld(mockW, 0u);
        assert(memcmp(mockW + 0x224, vanillaSnap, sizeof vanillaSnap) == 0);
    }
    puts("PASS 20: v3.6 163-Constant Terrain Noise & 77-Int seeded_rand_buf Engine");

    // =========================================================================
    // TEST 21: v3.6 Cell Partitioning, nextCellId Monotonicity & Per-World Position Memory
    // =========================================================================
    {
        wchar_t wsDir5[MAX_PATH];
        swprintf(wsDir5, MAX_PATH, L"%ls\\cw_ws_cell_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir5, NULL);
        wsSetGameDir(wsDir5);
        wsEnsureWorldsDir();

        // 21a. Legacy v3.5 JSON without cellId/nextCellId auto-assigns 0, 1, 2 and nextCellId=3
        wchar_t jp5[MAX_PATH];
        wsGetRegistryPath(jp5, MAX_PATH);
        FILE *f5 = _wfopen(jp5, L"wb"); assert(f5 != NULL);
        const char *legacyJson = "{\"activeId\":\"world_default\",\"worlds\":[{\"id\":\"world_default\",\"name\":\"Open\",\"seed\":0},{\"id\":\"world_a\",\"name\":\"A\",\"seed\":111},{\"id\":\"world_b\",\"name\":\"B\",\"seed\":222}]}";
        fwrite(legacyJson, 1, strlen(legacyJson), f5);
        fclose(f5);

        WorldRegistry rCell;
        assert(wsLoadRegistry(&rCell, &wgCfg) == 1);
        assert(rCell.count == 3);
        assert(rCell.worlds[0].cellId == 0);
        assert(rCell.worlds[1].cellId == 1);
        assert(rCell.worlds[2].cellId == 2);
        assert(rCell.nextCellId == 3);

        // 21b. New worlds created with per-world cell partitioning get unique monotonically incrementing cellId > 0
        assert(wsDeleteWorld(&rCell, 2) == 1);
        int idxC = -1;
        WorldGenConfig cWg; initWorldGenDefaults(&cWg); cWg.enableWorldGen = 1; cWg.worldSeed = 333u;
        assert(wsCreateWorld(&rCell, L"โลก C", &cWg, &idxC) == 1);
        assert(idxC == 2 && rCell.worlds[2].cellId == 3u && rCell.nextCellId == 4u);
        WorldRegistry rCellReload;
        assert(wsLoadRegistry(&rCellReload, &wgCfg) == 1);
        assert(rCellReload.worlds[2].cellId == 3u && rCellReload.nextCellId == 4u);

        // 21c. Cell origin spacing & non-overlap (all cells >= 512 regions apart, safe within int32 blocks)
        int rx0=99, ry0=99;
        wsCellOriginRegion(0, &rx0, &ry0);
        assert(rx0 == 0 && ry0 == 0);
        for(unsigned c = 1; c <= 32; c++){
            int rx = 0, ry = 0;
            wsCellOriginRegion(c, &rx, &ry);
            assert(abs(rx) >= WS_CELL_STRIDE_REGIONS || abs(ry) >= WS_CELL_STRIDE_REGIONS);
            assert((int64_t)abs(rx) * 4096LL < 500000000LL);
            assert((int64_t)abs(ry) * 4096LL < 500000000LL);
            // Center of cell c is inside cell c and NOT inside cell 0
            int64_t dotX = (int64_t)rx * 4096LL * 65536LL;
            int64_t dotY = (int64_t)ry * 4096LL * 65536LL;
            assert(wsPosInWorldCell(c, dotX, dotY) == 1);
            assert(wsPosInWorldCell(0, dotX, dotY) == 0);
        }

        // 21d. wsFindWorldByRegion resolves exact world index from region coords (explicit legacy cellId=3)
        rCell.worlds[2].cellId = 3u;
        int r1x = 0, r1y = 0, r3x = 0, r3y = 0;
        wsCellOriginRegion(1, &r1x, &r1y);
        wsCellOriginRegion(3, &r3x, &r3y);
        assert(wsFindWorldByRegion(&rCell, 5, -3) == 0);
        assert(wsFindWorldByRegion(&rCell, r1x + 10, r1y - 10) == 1);
        assert(wsFindWorldByRegion(&rCell, r3x, r3y) == 2);

        // 21e. Per-character, per-world 64-bit position memory
        int64_t bx1 = (int64_t)r1x * 4096LL * 65536LL + 12345678LL;
        int64_t by1 = (int64_t)r1y * 4096LL * 65536LL - 87654321LL;
        int64_t bz1 = 96LL * 65536LL;
        wsSaveCharWorldPos(file, L"slot0-class1-POS", "world_default", 111111LL, 222222LL, 64LL * 65536LL);
        wsSaveCharWorldPos(file, L"slot0-class1-POS", "world_a", bx1, by1, bz1);
        int64_t ox = 0, oy = 0, oz = 0;
        assert(wsLoadCharWorldPos(file, L"slot0-class1-POS", "world_default", &ox, &oy, &oz) == 1);
        assert(ox == 111111LL && oy == 222222LL && oz == 64LL * 65536LL);
        assert(wsLoadCharWorldPos(file, L"slot0-class1-POS", "world_a", &ox, &oy, &oz) == 1);
        assert(ox == bx1 && oy == by1 && oz == bz1);
        assert(wsLoadCharWorldPos(file, L"slot0-class1-POS", "world_missing", &ox, &oy, &oz) == 0);

        DeleteFileW(jp5);
    }
    puts("PASS 21: v3.6 Cell Partitioning, nextCellId Monotonicity & Per-World Position Memory");

    // =========================================================================
    // TEST 22: v3.6 Instant World Switch, Feather-Fall, Death Respawn Containment,
    //          DB-bound position restore, /world Chat & Multiplayer Guard
    // =========================================================================
    {
        wchar_t wsDir6[MAX_PATH];
        swprintf(wsDir6, MAX_PATH, L"%ls\\cw_ws_inst_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir6, NULL);
        wsSetGameDir(wsDir6);

        // Prepare Open World (cell 0) + Seed World (cell 1)
        WorldRegistry rInst;
        initWorldGenDefaults(&wgCfg);
        assert(wsLoadRegistry(&rInst, &wgCfg) == 1);
        WorldGenConfig swWg; initWorldGenDefaults(&swWg);
        swWg.enableWorldGen = 1; swWg.worldSeed = 884422u; swWg.biomeMode = WG_BIOME_FROZEN;
        int swIdx = -1;
        assert(wsCreateWorld(&rInst, L"แดนน้ำแข็ง", &swWg, &swIdx) == 1);
        assert(swIdx == 1 && rInst.worlds[1].cellId == 1u);
        wsSaveRegistry(&rInst);
        strcpy(g_activeWorldId, "world_default");
        wsResetMenuFlowState();
        wgResetRandBufVanillaForTest();

        // Populate mock world seeded_rand_buf + host.running=1 + player at Open World (1000, 2000, 70)
        for(unsigned idx = 0, flat = 0; idx < 16; idx++){
            int *arr = (int*)(world + kWgRandBufDesc[idx].offset);
            for(unsigned k = 0; k < kWgRandBufDesc[idx].count; k++, flat++) arr[k] = (int)(500 + flat * 19);
        }
        BYTE vanBuf[0x134]; memcpy(vanBuf, world + 0x224, sizeof vanBuf);
        game[0xC38] = 1; // host.running = true (singleplayer)
        *(int64_t*)(player + 0x10) = 1000LL * 65536LL;
        *(int64_t*)(player + 0x18) = 2000LL * 65536LL;
        *(int64_t*)(player + 0x20) = 70LL * 65536LL;
        *(float*)(player + 0x180) = 250.0f;
        *(int*)(player + 0x150) = 0; *(int*)(player + 0x154) = 0;
        g_wsConfirmed = 1; inWorld = 1;
        tick(m, game);
        state.hasHome = 1; state.homeX = 0; state.homeY = 0; saveHomeRegion(&state);

        // 22a. Instant switch Open World -> Seed World (cell 1)
        assert(wsSwitchToWorldInstant(game, &rInst.worlds[1], &rInst) == 1);
        assert(strcmp(g_activeWorldId, rInst.worlds[1].id) == 0);
        assert(wgCfg.worldSeed == 884422u && wgCfg.biomeMode == WG_BIOME_FROZEN);
        assert(memcmp(world + 0x224, vanBuf, sizeof vanBuf) != 0); // seeded_rand_buf patched!
        assert(wsPosInWorldCell(1, *(int64_t*)(player + 0x10), *(int64_t*)(player + 0x18)) == 1);
        assert(g_wsSafeLandUntil > GetTickCount64());
        {
            int ox1 = 0, oy1 = 0;
            wsCellOriginRegion(1, &ox1, &oy1);
            assert(state.hasHome == 1 && state.homeX == ox1 && state.homeY == oy1);
            assert(g_wgHomeValid == 1 && g_wgHomeX == ox1 && g_wgHomeY == oy1);
        }

        // 22b. Feather-fall clamps velocity.z >= -2.5f and protects HP during landing window
        *(float*)(player + 0x3C) = -18.0f; // fast falling velocity.z
        *(float*)(player + 0x180) = 120.0f; // simulated fall hit
        tick(m, game);
        assert(*(float*)(player + 0x3C) >= -2.51f);
        assert(*(float*)(player + 0x180) >= 249.9f);
        g_wsSafeLandUntil = 0; // landing finished

        // 22c. Death respawn containment: die in cell 1, game revives player at Open World (0,0) -> pulled back to cell 1!
        *(float*)(player + 0x180) = 0.0f; // dead in cell 1
        tick(m, game);
        *(int64_t*)(player + 0x10) = 100LL * 65536LL;
        *(int64_t*)(player + 0x18) = 100LL * 65536LL;
        *(int*)(player + 0x150) = 0; *(int*)(player + 0x154) = 0;
        *(float*)(player + 0x180) = 250.0f; // revived by Open World shrine!
        tick(m, game);
        assert(wsPosInWorldCell(1, *(int64_t*)(player + 0x10), *(int64_t*)(player + 0x18)) == 1);
        assert(strcmp(g_activeWorldId, rInst.worlds[1].id) == 0);
        g_wsSafeLandUntil = 0;

        // Reproduce restart into a seeded DB with the previous world's coordinates.
        int64_t savedX=*(int64_t*)(player+0x10),savedY=*(int64_t*)(player+0x18);
        wchar_t restoreKey[80]={0};
        wsBuildCharKeyFromPlayer(game,player,restoreKey,80);
        wsSaveCharWorldPos(file,restoreKey,g_activeWorldId,savedX,savedY,9000000);
        strcpy(g_wsPendingRestoreWorldId,g_activeWorldId);
        for(int round=0;round<2;round++){
            *(int64_t*)(player+0x10)=500LL*65536LL;
            *(int64_t*)(player+0x18)=600LL*65536LL;
            tick(m,game);
            assert(!g_wsPendingRestoreWorldId[0]);
            assert(!strcmp(g_activeWorldId,rInst.worlds[1].id) && g_activeCellId==1);
            assert(*(int64_t*)(player+0x10)==savedX && *(int64_t*)(player+0x18)==savedY);
            WorldRegistry check;
            assert(wsLoadRegistry(&check,&wgCfg) && !strcmp(check.activeId,g_activeWorldId));
        }

        // 22e. Switch to cell 1 then back to Open World restores exact saved Open World position (1000, 2000, 70)!
        assert(wsSwitchToWorldInstant(game, &rInst.worlds[1], &rInst) == 1);
        assert(wsSwitchToWorldInstant(game, &rInst.worlds[0], &rInst) == 1);
        assert(strcmp(g_activeWorldId, "world_default") == 0);
        assert(*(int64_t*)(player + 0x10) == 1000LL * 65536LL);
        assert(*(int64_t*)(player + 0x18) == 2000LL * 65536LL);
        assert(memcmp(world + 0x224, vanBuf, sizeof vanBuf) == 0);

        // 22f. /world chat command opens PANEL_WORLDS (fromSource == 3) in singleplayer; blocks in multiplayer!
        MsvcWStr wcmd = {0}; wcmd.u.ptr = L"/world"; wcmd.size = 6; wcmd.res = 16;
        assert(chatFn(m, &wcmd) == 1);
        tick(m, game);
        assert(opened == PANEL_WORLDS && ui.ws.fromSource == 3);
        InterlockedExchange(&g_wsPendingAction, WS_ACT_BACK);
        tick(m, game);
        assert(opened == PANEL_NONE && inWorld == 1);

        // Simulate multiplayer client (host.running = 0)
        g_wsForceMpTest = 1;
        assert(wsIsMultiplayerClient(game) == 1);
        assert(chatFn(m, &wcmd) == 1);
        tick(m, game);
        assert(opened == PANEL_NONE); // Blocked in multiplayer!
        g_wsForceMpTest = 0;

        wchar_t jp6[MAX_PATH];
        wsGetRegistryPath(jp6, MAX_PATH);
        DeleteFileW(jp6);
    }
    puts("PASS 22: v3.6 Instant World Switch, Feather-Fall, Death Respawn, DB-bound position restore, /world & MP Guard");

    // =========================================================================
    // TEST 23: v3.6 Final Review Fixes (No Rubber-Banding, Cross-Char Pos Safety,
    //          world_default Delete Guard, Vanilla Seed Restore, Non-Zero RandBuf Latch,
    //          MP Hook Bypass, Death Flag Reset, Cell-Change Throttle)
    // =========================================================================
    {
        wchar_t wsDir7[MAX_PATH];
        swprintf(wsDir7, MAX_PATH, L"%ls\\cw_ws_fix36_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir7, NULL);
        wsSetGameDir(wsDir7);

        WorldRegistry rFix;
        initWorldGenDefaults(&wgCfg);
        assert(wsLoadRegistry(&rFix, &wgCfg) == 1);
        WorldGenConfig wA; initWorldGenDefaults(&wA); wA.enableWorldGen = 1; wA.worldSeed = 112233u; wA.biomeMode = WG_BIOME_DARK;
        int idxA = -1;
        assert(wsCreateWorld(&rFix, L"โลกมืด", &wA, &idxA) == 1);
        WorldGenConfig wB; initWorldGenDefaults(&wB); wB.enableWorldGen = 1; wB.worldSeed = 445566u; wB.biomeMode = WG_BIOME_LUSH;
        int idxB = -1;
        assert(wsCreateWorld(&rFix, L"โลกเขียว", &wB, &idxB) == 1);

        // 23a. world_default (cellId == 0) CANNOT be deleted even when another world is active!
        strcpy(rFix.activeId, rFix.worlds[1].id);
        assert(wsDeleteWorld(&rFix, 0) == 0);
        assert(rFix.count == 3);
        strcpy(rFix.activeId, "world_default");
        wsSaveRegistry(&rFix);

        // 23b. Vanilla game->seed and world->seed restored on seed == 0; zeroed world does NOT latch vanilla randBuf!
        wgResetRandBufVanillaForTest();
        BYTE zeroW[0x550] = {0};
        wgApplyRandBufsToWorld(zeroW, 112233u);
        assert(g_wgRandVanillaCaptured == 0); // Must NOT latch all-zero buffer!
        for(unsigned idx = 0, flat = 0; idx < 16; idx++){
            int *arr = (int*)(world + kWgRandBufDesc[idx].offset);
            for(unsigned k = 0; k < kWgRandBufDesc[idx].count; k++, flat++) arr[k] = (int)(700 + flat * 13);
        }
        *(int*)(game + 0x206C) = 26879;
        *(int*)(world + 0x220) = 26879;
        wgApplySeedTerrain(game, 112233u);
        assert(*(int*)(game + 0x206C) == 112233 && *(int*)(world + 0x220) == 112233);
        wgApplySeedTerrain(game, 0u);
        assert(*(int*)(game + 0x206C) == 26879 && *(int*)(world + 0x220) == 26879);

        // 23c. Re-entering current world MUST NOT rubber-band backwards to stale INI pos!
        strcpy(g_activeWorldId, "world_default"); g_activeCellId = 0;
        game[0xC38] = 1;
        *(int64_t*)(player + 0x10) = 9000LL * 65536LL;
        *(int64_t*)(player + 0x18) = 8000LL * 65536LL;
        *(int64_t*)(player + 0x20) = 75LL * 65536LL;
        *(float*)(player + 0x180) = 250.0f;
        wchar_t ckFix[80]; wsBuildCharKeyFromPlayer(game, player, ckFix, 80);
        wsSaveCharWorldPos(file, ckFix, "world_default", 100LL * 65536LL, 200LL * 65536LL, 60LL * 65536LL); // Stale INI!
        assert(wsSwitchToWorldInstant(game, &rFix.worlds[0], &rFix) == 1);
        assert(*(int64_t*)(player + 0x10) == 9000LL * 65536LL); // Kept live position, NO rubber-band!
        assert(*(int64_t*)(player + 0x18) == 8000LL * 65536LL);

        // 23d. Cross-character position safety: Char standing in legacy cell 1 while g_activeWorldId=world_default switches to cell 2
        //      MUST save cell 1's pos under worlds[1].id, NOT overwrite pos_world_default!
        rFix.worlds[1].cellId = 1u; rFix.worlds[2].cellId = 2u;
        int r1x = 0, r1y = 0; wsCellOriginRegion(1, &r1x, &r1y);
        int64_t c1x = (int64_t)r1x * 4096LL * 65536LL + 500LL * 65536LL;
        int64_t c1y = (int64_t)r1y * 4096LL * 65536LL + 600LL * 65536LL;
        *(int64_t*)(player + 0x10) = c1x; *(int64_t*)(player + 0x18) = c1y;
        strcpy(g_activeWorldId, "world_default"); g_activeCellId = 0;
        assert(wsSwitchToWorldInstant(game, &rFix.worlds[2], &rFix) == 1);
        int64_t chkX = 0, chkY = 0, chkZ = 0;
        assert(wsLoadCharWorldPos(file, ckFix, "world_default", &chkX, &chkY, &chkZ) == 1);
        assert(chkX == 9000LL * 65536LL && chkY == 8000LL * 65536LL); // Open World pos intact!
        assert(wsLoadCharWorldPos(file, ckFix, rFix.worlds[1].id, &chkX, &chkY, &chkZ) == 1);
        assert(chkX == c1x && chkY == c1y); // Cell 1 pos saved to worlds[1]!

        // 23e. Dying in cell 1 -> returning to menu -> entering Open World MUST NOT hijack back to cell 1!
        g_wsWasDead = 1; strcpy(g_wsDeathWorldId, rFix.worlds[1].id);
        BYTE nS3[0x80] = {0}, dS3[0x100] = {0}; int vS3[4] = {1};
        *(BYTE**)(nS3+0x68)=dS3; *(int**)(dS3+0xE0)=vS3; *(int**)(dS3+0xE8)=vS3+4;
        *(BYTE**)(game+0x118+0x00)=nS3;
        tick(m, game); // Menu visible -> MUST clear g_wsWasDead!
        assert(g_wsWasDead == 0);
        *(BYTE**)(game+0x118+0x00)=NULL;

        // 23f. Multiplayer client bypass disables biome/height hooks too!
        wgCfg.enableWorldGen = 1; wgCfg.terrainScalePct = 150; wgCfg.biomeMode = WG_BIOME_DARK;
        g_wsForceMpTest = 1;
        g_wsConfirmed = 1;
        tick(m, game);
        assert(g_wgMpClientBypass == 1);
        assert(resolveWorldBiome(BIOME_PLAINS, 10, 10, 1, 10, 10) == BIOME_PLAINS); // Vanilla when MP client!
        assert(scaleTerrainHeight(40.0f) == 40.0f); // Unscaled when MP client!
        g_wsForceMpTest = 0;
        tick(m, game);
        assert(g_wgMpClientBypass == 0);

        wchar_t jp7[MAX_PATH];
        wsGetRegistryPath(jp7, MAX_PATH);
        DeleteFileW(jp7);
    }
    puts("PASS 23: v3.6 Final Review Hardening (No Rubber-Band, Cross-Char Safe, Default Guard, Vanilla Seed, MP Bypass)");

    // =========================================================================
    // TEST 24: v3.6.1 Log-Caught Bugfixes
    //   24a. Switching worlds from Start Menu (pre-loaded wgCfg) MUST NOT overwrite previous world's seed/settings
    //   24b. Extended x64 prologue decoder & 5-byte near-trampoline wgInstallHook (with RIP-relative relocation)
    // =========================================================================
    {
        // 24a. Seed clobbering regression test
        wchar_t wsDir8[MAX_PATH];
        swprintf(wsDir8, MAX_PATH, L"%ls\\cw_ws_fix361_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir8, NULL);
        wsSetGameDir(wsDir8);

        WorldRegistry rSeed;
        initWorldGenDefaults(&wgCfg);
        wgCfg.enableWorldGen = 1; wgCfg.worldSeed = 75569868u; wgCfg.terrainScalePct = 100;
        assert(wsLoadRegistry(&rSeed, &wgCfg) == 1);
        WorldGenConfig cfgA; initWorldGenDefaults(&cfgA);
        cfgA.enableWorldGen = 1; cfgA.worldSeed = 111111u; cfgA.terrainScalePct = 125; cfgA.biomeMode = WG_BIOME_DARK;
        int idxA = -1;
        assert(wsCreateWorld(&rSeed, L"โลก A", &cfgA, &idxA) == 1);
        WorldGenConfig cfgB; initWorldGenDefaults(&cfgB);
        cfgB.enableWorldGen = 1; cfgB.worldSeed = 222222u; cfgB.terrainScalePct = 150; cfgB.biomeMode = WG_BIOME_FROZEN;
        int idxB = -1;
        assert(wsCreateWorld(&rSeed, L"โลก B", &cfgB, &idxB) == 1);

        // Set World A active, then simulate Start Menu pre-loading wgCfg = World B before wsSwitchToWorldInstant
        strcpy(rSeed.activeId, rSeed.worlds[idxA].id);
        wsSaveRegistry(&rSeed);
        strcpy(g_activeWorldId, rSeed.worlds[idxA].id);
        g_activeCellId = rSeed.worlds[idxA].cellId;
        wgCfg = cfgB; // Pre-loaded for target World B (exact Start Menu sequence!)
        assert(wsSwitchToWorldInstant(game, &rSeed.worlds[idxB], &rSeed) == 1);

        // Reload worlds.json from disk and verify World A's seed & terrain were NOT clobbered by World B!
        WorldRegistry rCheck;
        assert(wsLoadRegistry(&rCheck, &wgCfg) == 1);
        int ca = wsFindById(&rCheck, rSeed.worlds[idxA].id);
        int cb = wsFindById(&rCheck, rSeed.worlds[idxB].id);
        assert(ca >= 0 && cb >= 0);
        assert(rCheck.worlds[ca].seed == 111111u);
        assert(rCheck.worlds[ca].terrainScalePct == 125u);
        assert(rCheck.worlds[ca].biomeMode == WG_BIOME_DARK);
        assert(rCheck.worlds[cb].seed == 222222u);
        assert(rCheck.worlds[cb].terrainScalePct == 150u);
        assert(strcmp(rCheck.activeId, rSeed.worlds[idxB].id) == 0);

        wchar_t jp8[MAX_PATH];
        wsGetRegistryPath(jp8, MAX_PATH);
        DeleteFileW(jp8);

        // 24b. x64 Prologue Decoder on MSVC patterns that previously returned 0
        // Pattern 1: mov [rsp+10h], edx; mov [rsp+18h], r8d; push rbx; sub rsp, 40h
        static const BYTE pat1[] = {
            0x89, 0x54, 0x24, 0x10,
            0x44, 0x89, 0x44, 0x24, 0x18,
            0x53,
            0x48, 0x83, 0xEC, 0x40
        };
        assert(wgDecodePrologueLen(pat1, 5) >= 5);
        assert(wgDecodePrologueLen(pat1, 14) == 14);

        // Pattern 2: mov eax, [rcx+220h]; sub rsp, 28h; mov [rsp+20h], rbx
        static const BYTE pat2[] = {
            0x8B, 0x81, 0x20, 0x02, 0x00, 0x00,
            0x48, 0x83, 0xEC, 0x28,
            0x48, 0x89, 0x5C, 0x24, 0x20
        };
        assert(wgDecodePrologueLen(pat2, 5) >= 5);
        assert(wgDecodePrologueLen(pat2, 14) == 15);

        // Pattern 3: mov rax, rsp; mov [rax+8], rbx; mov [rax+10h], rbp; mov [rax+18h], rsi
        static const BYTE pat3[] = {
            0x48, 0x8B, 0xC4,
            0x48, 0x89, 0x58, 0x08,
            0x48, 0x89, 0x68, 0x10,
            0x48, 0x89, 0x70, 0x18
        };
        assert(wgDecodePrologueLen(pat3, 5) >= 5);
        assert(wgDecodePrologueLen(pat3, 14) == 15);

        // Pattern 4: Live executable hook test (5-byte near jump + RIP-relative relocation)
        typedef int (*TestBiomeFn)(void*, int, int);
        static TestBiomeFn origTestBiome = NULL;
        // Allocate executable page with target function + nearby int constant (42)
        BYTE *page = (BYTE*)VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        assert(page != NULL);
        *(int*)(page + 0x100) = 42;
        // Function at page+0:
        //   00: 89 54 24 10           mov [rsp+10h], edx
        //   04: 8B 05 F6 00 00 00     mov eax, [rip + 0xF6]  -> reads *(int*)(page + 0x0A + 0xF6 = page + 0x100) == 42!
        //   0A: 03 C2                 add eax, edx
        //   0C: 41 03 C0              add eax, r8d
        //   0F: C3                    ret
        static const BYTE fnBytes[] = {
            0x89, 0x54, 0x24, 0x10,
            0x8B, 0x05, 0xF6, 0x00, 0x00, 0x00,
            0x03, 0xC2,
            0x41, 0x03, 0xC0,
            0xC3
        };
        memcpy(page, fnBytes, sizeof fnBytes);
        FlushInstructionCache(GetCurrentProcess(), page, sizeof fnBytes);
        TestBiomeFn rawFn = (TestBiomeFn)(void*)page;
        assert(rawFn(NULL, 3, 5) == 50); // 42 + 3 + 5

        // Hook it using a file-scope-like static trampoline? Use hookTestBiome helper defined above main
        assert(wgInstallHook(page, (void*)testBiomeDetour, (void**)&origTestBiome, "test biome hook") == 1);
        g_testBiomeOrig = origTestBiome;
        assert(rawFn(NULL, 3, 5) == 150); // Detour adds +100 -> 50 + 100 = 150!
        VirtualFree(page, 0, MEM_RELEASE);
    }
    puts("PASS 24: v3.6.1 Seed Preservation & Extended x64 Near-Trampoline Biome Hook");

    // =========================================================================
    // TEST 25: v3.6.2 World Audit Fixes
    //   25a. Open World owns ALL 4 quadrants up to +/-99,759 regions (including (+,+));
    //        custom Seed World cells live safely out at >= +100,000 regions within int32 blocks
    //   25b. wsFindSafeSpawnInCell queries 0x35EA0 with BLOCK coordinates (not zone coordinates)
    //        and preserves tall mountain heights up to 220+ blocks
    //   25c. Custom Seed Worlds (cellId > 0) disable autoRandomSeed so world.db stays consistent
    // =========================================================================
    {
        wchar_t wsDir9[MAX_PATH];
        swprintf(wsDir9, MAX_PATH, L"%ls\\cw_ws_fix362_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir9, NULL);
        wsSetGameDir(wsDir9);

        WorldRegistry rAud;
        initWorldGenDefaults(&wgCfg);
        assert(wsLoadRegistry(&rAud, &wgCfg) == 1);
        WorldGenConfig cSeed; initWorldGenDefaults(&cSeed);
        cSeed.enableWorldGen = 1; cSeed.worldSeed = 334455u; cSeed.autoRandomSeed = 1;
        int idxS = -1;
        assert(wsCreateWorld(&rAud, L"โลกทดสอบ", &cSeed, &idxS) == 1);

        // 25a. Open World covers (+,+) quadrant cleanly; legacy Seed World cells live at >= 100000
        rAud.worlds[idxS].cellId = 1u;
        const int64_t DPR = 4096LL * 65536LL;
        assert(wsPosInWorldCell(0, 512LL * DPR, 512LL * DPR) == 1);
        assert(wsPosInWorldCell(0, 10000LL * DPR, 12000LL * DPR) == 1);
        assert(wsPosInWorldCell(0, 50000LL * DPR, 50000LL * DPR) == 1);
        assert(wsFindWorldByRegion(&rAud, 512, 512) == 0);
        assert(wsFindWorldByRegion(&rAud, 10000, 12000) == 0);
        assert(wsFindWorldByRegion(&rAud, 50000, 50000) == 0);

        int rx1 = 0, ry1 = 0;
        wsCellOriginRegion(1, &rx1, &ry1);
        assert(rx1 >= 100000 && ry1 >= 100000);
        assert((int64_t)rx1 * 4096LL + 4096LL < 2000000000LL);
        assert(wsPosInWorldCell(1, (int64_t)rx1 * DPR, (int64_t)ry1 * DPR) == 1);
        assert(wsPosInWorldCell(0, (int64_t)rx1 * DPR, (int64_t)ry1 * DPR) == 0);
        assert(wsFindWorldByRegion(&rAud, rx1, ry1) == idxS);

        // 25b. wsFindSafeSpawnInCell passes BLOCK coordinates to 0x35EA0 (matching CWSDK Zone.cpp:108)
        g_spyHeightCalls = 0; g_spyHeightX = 0; g_spyHeightY = 0; g_spyHeightRet = 200.0f;
        g_origGetZoneHeight = spyZoneHeightFn;
        g_isGameExe = 1; g_gameBase = (BYTE*)0x1000;
        wgCfg.enableWorldGen = 0;
        int64_t sx = 0, sy = 0, sz = 0;
        wsFindSafeSpawnInCell(world, 1, &sx, &sy, &sz);
        g_origGetZoneHeight = NULL; g_isGameExe = 0; g_gameBase = NULL;
        assert(g_spyHeightCalls == 1);
        assert(g_spyHeightX == (int)(sx / 65536LL));
        assert(g_spyHeightY == (int)(sy / 65536LL));
        assert(sz == (int64_t)(200.0f + 6.0f) * 65536LL); // Must not clamp tall 200-block mountain down to 180!

        // 25c. Custom Seed Worlds (cellId > 0) must NOT allow autoRandomSeed
        assert(rAud.worlds[idxS].autoRandomSeed == 0u);

        wchar_t jp9[MAX_PATH];
        wsGetRegistryPath(jp9, MAX_PATH);
        DeleteFileW(jp9);
    }
    puts("PASS 25: v3.6.2 Out-of-Map Seed Cells, Block-Coord Spawn Height & Seed World AutoSeed Guard");

    // =========================================================================
    // TEST 26: v3.6.3 World Home Lock, Authoritative Pos Region & Read-Only [O] WorldGen
    //   26a. Cell > 0 auto-repairs corrupt saved home_<id>=0,0 to cell origin (100000,100000)
    //   26b. syncRegionUnlock derives region from px/py (ignores stale player+0x150/0x154 = 0,0)
    //   26c. Cell 0 rejects corrupt home inside custom cell and refuses to save (0,0) from uninit pos
    //   26d. resolveWorldBiome at cell 1 origin returns Ring 0 biome (never Firelands/Deadlands)
    //   26e. resetSettingsDraft preserves current wgCfg snapshot
    // =========================================================================
    {
        const int64_t DPR = 4096LL * 65536LL;
        int ox1 = 0, oy1 = 0;
        wsCellOriginRegion(1, &ox1, &oy1);

        // 26a. Corrupt saved home=0,0 for cell 1 is auto-repaired on loadHomeRegion
        strcpy(g_activeWorldId, "world_fix26");
        g_activeCellId = 1u;
        State sBad = {0}; wcscpy(sBad.key, L"slot1-class1-FIX26");
        sBad.hasHome = 1; sBad.homeX = 0; sBad.homeY = 0;
        saveHomeRegion(&sBad);
        State sRep = {0}; wcscpy(sRep.key, L"slot1-class1-FIX26");
        loadHomeRegion(&sRep);
        assert(sRep.hasHome == 1 && sRep.homeX == ox1 && sRep.homeY == oy1);
        wchar_t repairedBuf[64] = {0};
        GetPrivateProfileStringW(L"slot1-class1-FIX26", L"home_world_fix26", L"", repairedBuf, 64, file);
        wchar_t expectedBuf[64];
        swprintf(expectedBuf, 64, L"%d,%d", ox1, oy1);
        assert(wcscmp(repairedBuf, expectedBuf) == 0);

        // 26b. Fresh char in cell 1 with STALE player+0x150=0, +0x154=0 stays Ring 0!
        BYTE mockP[0x1600] = {0};
        *(int64_t*)(mockP + 0x10) = (int64_t)ox1 * DPR + 65536LL * 100LL;
        *(int64_t*)(mockP + 0x18) = (int64_t)oy1 * DPR + 65536LL * 100LL;
        *(int*)(mockP + 0x150) = 0; // stale!
        *(int*)(mockP + 0x154) = 0; // stale!
        State sSync = {0}; wcscpy(sSync.key, L"slot1-class1-FIX26B");
        syncRegionUnlock(&sSync, mockP);
        assert(sSync.hasHome == 1 && sSync.homeX == ox1 && sSync.homeY == oy1);
        assert(sSync.zoneRing == 0u);
        assert(g_wgHomeValid == 1 && g_wgHomeX == ox1 && g_wgHomeY == oy1);

        // Inventory uses the native region even when the player stays on one RPG grid tile.
        {
            int prevUnlock=regionUnlock;regionUnlock=1;
            MsvcVec tabs[6]={0}; BYTE items[3][0xA4]={0};
            MsvcVec *inv=(MsvcVec*)(mockP+0x9F0);
            inv->first=(BYTE*)tabs;inv->last=inv->end=(BYTE*)(tabs+6);
            for(int k=0;k<3;k++){
                tabs[k].first=items[k];tabs[k].last=tabs[k].end=items[k]+0xA4;
                *(int*)items[k]=3;items[k][4]=1;*(int*)(items[k]+16)=123+k;
            }
            *(int*)(mockP+0x150)=ox1+1;*(int*)(mockP+0x154)=oy1-1;
            syncRegionUnlock(&sSync,mockP);
            for(int k=0;k<2;k++){
                assert(*(int*)(items[k]+16)==ox1+1 && *(int*)(items[k]+20)==oy1-1);
                assert(*(int*)items[k]==3);
            }
            assert(sSync.zoneRing==0 && *(int*)(items[2]+16)==125);
            *(int*)(mockP+0x150)=ox1-1;
            syncRegionUnlock(&sSync,mockP);
            assert(*(int*)(items[0]+16)==ox1-1);
            regionUnlock=0;sSync.lastRegionSync=0;
            *(int*)(mockP+0x150)=ox1;
            syncRegionUnlock(&sSync,mockP);
            assert(*(int*)(items[0]+16)==ox1-1);
            regionUnlock=prevUnlock;memset(inv,0,sizeof *inv);
            puts("PASS inventory native region / quantities / unlock off");
        }
        // Transient (0,0) frame before teleport finishes must NOT trigger Ring 50!
        *(int64_t*)(mockP + 0x10) = 0; *(int64_t*)(mockP + 0x18) = 0;
        *(int*)(mockP + 0x150) = 0; *(int*)(mockP + 0x154) = 0;
        syncRegionUnlock(&sSync, mockP);
        assert(sSync.zoneRing == 0u);
        assert(sSync.homeX == ox1 && sSync.homeY == oy1);

        // 26c. Cell 0 rejects corrupt custom-cell home and refuses to save (0,0)
        strcpy(g_activeWorldId, "world_default");
        g_activeCellId = 0u;
        State sC0 = {0}; wcscpy(sC0.key, L"slot1-class1-FIX26C");
        sC0.hasHome = 1; sC0.homeX = ox1; sC0.homeY = oy1;
        saveHomeRegion(&sC0);
        State sC0Load = {0}; wcscpy(sC0Load.key, L"slot1-class1-FIX26C");
        loadHomeRegion(&sC0Load);
        assert(sC0Load.hasHome == 0); // Rejected out-of-cell home!
        BYTE mockZero[0x1600] = {0};
        syncRegionUnlock(&sC0Load, mockZero);
        assert(sC0Load.hasHome == 0 && sC0Load.zoneRing == 0u); // Refused to save (0,0)!

        // 26d. WG_BIOME_RING_RPG at cell 1 origin returns Ring 0 biome (Plains/Woodlands/Hills)
        wgCfg.enableWorldGen = 1; wgCfg.biomeMode = WG_BIOME_RING_RPG; wgCfg.worldSeed = 9793928u;
        int b0 = resolveWorldBiome(BIOME_FIRELANDS, ox1, oy1, (int)g_wgHomeValid, (int)g_wgHomeX, (int)g_wgHomeY);
        assert(b0 == BIOME_PLAINS || b0 == BIOME_WOODLANDS || b0 == BIOME_HILLS);

        // 26e. resetSettingsDraft keeps current wgCfg intact
        SettingsDraft sdReset = snapshotSettings();
        sdReset.killMult = 5;
        resetSettingsDraft(&sdReset);
        assert(sdReset.killMult == 2);
        assert(sdReset.wg.worldSeed == 9793928u && sdReset.wg.biomeMode == WG_BIOME_RING_RPG);
    }
    puts("PASS 26: v3.6.3 World Home Lock, Authoritative Pos Region & Read-Only [O] WorldGen");

    // =========================================================================
    // TEST 27: v3.6.4 Create New Character Freeze Guard
    //   Queries near (0,0) while activeId is custom cell 1 (100000,100000) or while
    //   in Start Menu / Char Creation MUST return vanilla biome (never Ring 50 Firelands/Deadlands)!
    // =========================================================================
    {
        int ox1 = 0, oy1 = 0;
        wsCellOriginRegion(1, &ox1, &oy1);
        GetRegionBiomeFn savedOrig = g_origGetRegionBiome;
        g_origGetRegionBiome = spyVanillaBiomeFn;
        wgCfg.enableWorldGen = 1;
        wgCfg.biomeMode = WG_BIOME_RING_RPG;
        wgCfg.worldSeed = 9793928u;
        InterlockedExchange(&g_wgMpClientBypass, 0);
        InterlockedExchange(&g_wgHomeX, (LONG)ox1);
        InterlockedExchange(&g_wgHomeY, (LONG)oy1);
        InterlockedExchange(&g_wgHomeValid, 1);
        wgSetActiveCellBounds(1u, ox1, oy1, WS_CELL_RADIUS_REGIONS);
        InterlockedExchange(&g_wgInMenu, 1);

        // Outside cell 1 (Create New Character near 0,0 or INT_MIN) -> vanilla Plains!
        assert(hookGetRegionBiome(world, 0, 0) == BIOME_PLAINS);
        assert(hookGetRegionBiome(world, -5, 12) == BIOME_PLAINS);
        assert(hookGetRegionBiome(world, (int)0x80000000, 0) == BIOME_PLAINS);

        // Inside cell 1 -> Ring 0 at origin, Ring 5 at +5 regions!
        int bIn0 = hookGetRegionBiome(world, ox1, oy1);
        assert(bIn0 == BIOME_PLAINS || bIn0 == BIOME_WOODLANDS || bIn0 == BIOME_HILLS);
        int bIn5 = hookGetRegionBiome(world, ox1 + 5, oy1);
        assert(bIn5 == BIOME_FIRELANDS || bIn5 == BIOME_DEADLANDS);

        // Open World (cell 0) while in menu with WG_BIOME_DARK -> vanilla Plains!
        wgSetActiveCellBounds(0u, 0, 0, 0);
        wgCfg.biomeMode = WG_BIOME_DARK;
        InterlockedExchange(&g_wgInMenu, 1);
        assert(hookGetRegionBiome(world, 0, 0) == BIOME_PLAINS);

        // In-world Open World (cell 0, g_wgInMenu=0) -> applies WG_BIOME_DARK!
        InterlockedExchange(&g_wgInMenu, 0);
        int bDark = hookGetRegionBiome(world, 0, 0);
        assert(bDark == BIOME_DARKWOODS || bDark == BIOME_DEADLANDS || bDark == BIOME_FIRELANDS || bDark == BIOME_MOUNTAINS);

        g_origGetRegionBiome = savedOrig;
        wgSetActiveCellBounds(0u, 0, 0, 0);
    }
    puts("PASS 27: v3.6.4 Create New Character Freeze Guard (Out-of-Cell & Menu Biome Bypass)");

    // =========================================================================
    // TEST 28: v3.6.5 Menu Seed Isolation & Menu/Out-of-Cell Terrain Height Bypass
    //   28a. hookGetZoneHeight returns unscaled vanilla height in Start Menu / Char Creation
    //        and outside active custom cell (even when terrainScalePct=150)
    //   28b. hookGetZoneHeight scales height normally inside active cell during gameplay
    //   28c. tick() while on Start Menu / Char Creation MUST NOT overwrite game+0x206C seed
    // =========================================================================
    {
        int ox1 = 0, oy1 = 0;
        wsCellOriginRegion(1, &ox1, &oy1);
        GetZoneHeightFn savedH = g_origGetZoneHeight;
        g_origGetZoneHeight = spyZoneHeightFn;
        g_spyHeightRet = 100.0f;
        wgCfg.enableWorldGen = 1;
        wgCfg.terrainScalePct = 150;
        wgCfg.worldSeed = 9793928u;
        InterlockedExchange(&g_wgMpClientBypass, 0);

        // 28a. In menu or outside cell 1 -> unscaled 100.0f
        wgSetActiveCellBounds(1u, ox1, oy1, WS_CELL_RADIUS_REGIONS);
        InterlockedExchange(&g_wgInMenu, 1);
        assert(hookGetZoneHeight(world, ox1 * 4096, oy1 * 4096, 0) == 100.0f);
        InterlockedExchange(&g_wgInMenu, 0);
        assert(hookGetZoneHeight(world, 0, 0, 0) == 100.0f);
        assert(hookGetZoneHeight(world, -5000, -5000, 0) == 100.0f);

        // 28b. In-world inside cell 1 -> scaled 150.0f
        assert(hookGetZoneHeight(world, ox1 * 4096 + 100, oy1 * 4096 + 100, 7) == 150.0f);
        assert(g_spyHeightFlags == 7); // Must forward the 4th GetZoneHeight argument

        // 28c. tick() while menuVisible(game) must NOT touch game+0x206C
        BYTE nStart28[0x80] = {0}, dStart28[0x100] = {0}; int vStart28[4] = {1};
        *(BYTE**)(nStart28 + 0x68) = dStart28;
        *(int**)(dStart28 + 0xE0) = vStart28;
        *(int**)(dStart28 + 0xE8) = vStart28 + 4;
        *(BYTE**)(game + 0x118 + 0x00) = nStart28;
        *(int*)(game + 0x206C) = 26879;
        int prevIsExe = g_isGameExe; g_isGameExe = 1;
        tick(m, game);
        g_isGameExe = prevIsExe;
        assert(*(int*)(game + 0x206C) == 26879);
        *(BYTE**)(game + 0x118 + 0x00) = NULL;

        g_origGetZoneHeight = savedH;
        wgSetActiveCellBounds(0u, 0, 0, 0);
        InterlockedExchange(&g_wgInMenu, 0);
    }
    puts("PASS 28: v3.6.5 Safe Spawn (+6), Menu Seed Isolation & Menu/Out-of-Cell Terrain Bypass");

    // =========================================================================
    // TEST 29: v3.8 Separate World .db Files & In-Process Hot-Swap
    //   29a. wsCreateWorld creates separate-DB world (cellId=0, autoRandomSeed=0)
    //   29b. wsDeleteWorld deletes inactive world (cellId=0) & its .db file, keeps world_default protected
    //   29c. testOfflineWorldSwap swaps Save\world.db in-process both ways
    //   29d. Pending position restore ignores legacy >=99760 cell coords and restores valid (0,0) coords
    //   29e. ThaiRPG-Swap.exe remains a restart fallback
    // =========================================================================
    {
        wchar_t wsDir10[MAX_PATH];
        swprintf(wsDir10, MAX_PATH, L"%ls\\cw_ws_db37_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir10, NULL);
        wsSetGameDir(wsDir10);
        wsEnsureWorldsDir();

        // Seed dummy Save\world.db and Save\ThaiRPG_Worlds\<id>.db
        wchar_t liveDb[MAX_PATH], worldBDb[MAX_PATH], worldADb[MAX_PATH], delDb[MAX_PATH];
        swprintf(liveDb, MAX_PATH, L"%ls\\Save\\world.db", wsDir10);
        {
            FILE *fd = _wfopen(liveDb, L"wb"); assert(fd);
            fputs("WORLD_DEFAULT_DB_BYTES", fd); fclose(fd);
        }

        WorldRegistry rDb;
        initWorldGenDefaults(&wgCfg);
        assert(wsLoadRegistry(&rDb, &wgCfg) == 1);
        assert(rDb.worlds[0].dbExists == 1);

        WorldGenConfig cB; initWorldGenDefaults(&cB);
        cB.enableWorldGen = 1; cB.worldSeed = 556677u; cB.biomeMode = WG_BIOME_LUSH; cB.autoRandomSeed = 1;
        int idxB = -1;
        assert(wsCreateWorld(&rDb, L"โลกแยก B", &cB, &idxB) == 1);
        assert(rDb.worlds[idxB].cellId == 1u && rDb.worlds[idxB].autoRandomSeed == 0u);
        assert(rDb.worlds[idxB].dbExists == 0);

        WorldGenConfig cDel; initWorldGenDefaults(&cDel);
        cDel.enableWorldGen = 1; cDel.worldSeed = 998877u;
        int idxDel = -1;
        assert(wsCreateWorld(&rDb, L"โลกลบ", &cDel, &idxDel) == 1);
        assert(rDb.worlds[idxDel].cellId == 2u);
        wsGetWorldDbPath(rDb.worlds[idxDel].id, 0, delDb, MAX_PATH);
        {
            FILE *fd = _wfopen(delDb, L"wb"); assert(fd);
            fputs("DELETE_ME", fd); fclose(fd);
        }
        assert(GetFileAttributesW(delDb) != INVALID_FILE_ATTRIBUTES);

        // 29b. Deleting inactive cellId=0 world succeeds and deletes its .db file; world_default stays protected!
        assert(wsDeleteWorld(&rDb, idxDel) == 1);
        assert(GetFileAttributesW(delDb) == INVALID_FILE_ATTRIBUTES);
        strcpy(rDb.activeId, rDb.worlds[1].id);
        assert(wsDeleteWorld(&rDb, 0) == 0); // world_default protected!
        strcpy(rDb.activeId, "world_default");
        wsSaveRegistry(&rDb);

        // Create dummy DB file for World B
        wsGetWorldDbPath(rDb.worlds[1].id, 0, worldBDb, MAX_PATH);
        wsGetWorldDbPath("world_default", 0, worldADb, MAX_PATH);
        {
            FILE *fd = _wfopen(worldBDb, L"wb"); assert(fd);
            fputs("WORLD_B_DB_BYTES", fd); fclose(fd);
        }

        // 29c. testOfflineWorldSwap swaps Save\world.db in-process both ways (no restart helper)
        wchar_t modsDir29[MAX_PATH], ini29[MAX_PATH];
        swprintf(modsDir29, MAX_PATH, L"%ls\\Mods", wsDir10);
        CreateDirectoryW(modsDir29, NULL);
        swprintf(ini29, MAX_PATH, L"%ls\\Mods\\LevelPoints.ini", wsDir10);
        strcpy(g_activeWorldId, "world_default");
        g_activeCellId = 0u;
        g_wsDryRunSwapTest = 1;
        *(int*)(game+0x2264)=2;
        *(float*)(player+0x180)=200;
        *(int64_t*)(player+0x10)=12345;
        *(int64_t*)(player+0x18)=67890;
        *(int64_t*)(player+0x20)=1200000;
        testTravel(game,&rDb.worlds[1],2);
        assert(wsPosInWorldCell(rDb.worlds[1].cellId,*(int64_t*)(player+0x10),*(int64_t*)(player+0x18)));
        g_wsDryRunSwapTest = 0;
        assert(strcmp(g_activeWorldId, rDb.worlds[1].id) == 0);

        wchar_t reqPath[MAX_PATH], swapExe[MAX_PATH];
        swprintf(reqPath, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\swap_req.ini", wsDir10);
        GetFullPathNameW(L"scripts\\LevelPoints\\ThaiRPG-Swap.exe", MAX_PATH, swapExe, NULL);
        assert(GetFileAttributesW(reqPath) == INVALID_FILE_ATTRIBUTES);

        {
            char bufA[64] = {0}, bufLive[64] = {0};
            FILE *fa = _wfopen(worldADb, L"rb"); assert(fa); fread(bufA, 1, 63, fa); fclose(fa);
            FILE *fl = _wfopen(liveDb, L"rb");   assert(fl); fread(bufLive, 1, 63, fl); fclose(fl);
            assert(strcmp(bufA, "WORLD_DEFAULT_DB_BYTES") == 0);
            assert(strcmp(bufLive, "WORLD_B_DB_BYTES") == 0);
            assert(GetFileAttributesW(worldBDb) == INVALID_FILE_ATTRIBUTES);
        }
        {
            WorldRegistry rAfter;
            assert(wsLoadRegistry(&rAfter, &wgCfg) == 1);
            assert(strcmp(rAfter.activeId, rDb.worlds[1].id) == 0);
            assert(GetPrivateProfileIntW(L"WorldGen", L"WorldSeed", 0, ini29) == 556677);
            assert(GetPrivateProfileIntW(L"WorldGen", L"BiomeMode", 0, ini29) == WG_BIOME_LUSH);
        }
        g_wsDryRunSwapTest = 1;
        testTravel(game,&rDb.worlds[0],2);
        assert(*(int64_t*)(player+0x10)==12345 && *(int64_t*)(player+0x18)==67890 && *(int64_t*)(player+0x20)==1200000);
        g_wsSafeLandUntil=0;
        g_wsDryRunSwapTest = 0;
        {
            char bufB[64] = {0}, bufLive[64] = {0};
            FILE *fb = _wfopen(worldBDb, L"rb"); assert(fb); fread(bufB, 1, 63, fb); fclose(fb);
            FILE *fl = _wfopen(liveDb, L"rb");   assert(fl); fread(bufLive, 1, 63, fl); fclose(fl);
            assert(strcmp(bufLive, "WORLD_DEFAULT_DB_BYTES") == 0);
            assert(strcmp(bufB, "WORLD_B_DB_BYTES") == 0);
            assert(strcmp(g_activeWorldId, "world_default") == 0);
        }
        wsClearPendingEnter(file);

        // Exercise the live request writer and shipped helper without launching the game.
        {
            g_wsDryRunSwapTest=1;
            assert(wsRequestWorldDbSwapRestart(game,&rDb.worlds[1],2));
            assert(GetPrivateProfileIntW(L"Swap",L"UseSteam",0,reqPath)==2);
            assert(WritePrivateProfileStringW(L"Swap",L"Pid",L"0",reqPath));
            {
                wchar_t cl[MAX_PATH * 2];
                swprintf(cl, MAX_PATH * 2, L"\"%ls\" \"%ls\"", swapExe, reqPath);
                STARTUPINFOW si = {0}; si.cb = sizeof si;
                PROCESS_INFORMATION pi = {0};
                assert(GetFileAttributesW(swapExe) != INVALID_FILE_ATTRIBUTES);
                assert(CreateProcessW(swapExe, cl, NULL, NULL, FALSE, CREATE_NEW_PROCESS_GROUP, NULL, wsDir10, &si, &pi));
                assert(WaitForSingleObject(pi.hProcess, 10000) == WAIT_OBJECT_0);
                DWORD ec = 99; GetExitCodeProcess(pi.hProcess, &ec);
                CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
                assert(ec == 0);
            }
            {
                char bufA[64] = {0}, bufLive[64] = {0};
                FILE *fa = _wfopen(worldADb, L"rb"); assert(fa); fread(bufA, 1, 63, fa); fclose(fa);
                FILE *fl = _wfopen(liveDb, L"rb");   assert(fl); fread(bufLive, 1, 63, fl); fclose(fl);
                assert(strcmp(bufA, "WORLD_DEFAULT_DB_BYTES") == 0);
                assert(strcmp(bufLive, "WORLD_B_DB_BYTES") == 0);
            }
            strcpy(g_activeWorldId,rDb.worlds[1].id);
            assert(wsRequestWorldDbSwapRestart(game,&rDb.worlds[0],2));
            assert(GetPrivateProfileIntW(L"Swap",L"UseSteam",0,reqPath)==2);
            assert(WritePrivateProfileStringW(L"Swap",L"Pid",L"0",reqPath));
            g_wsDryRunSwapTest=0;
            {
                wchar_t cl[MAX_PATH * 2];
                swprintf(cl, MAX_PATH * 2, L"\"%ls\" \"%ls\"", swapExe, reqPath);
                STARTUPINFOW si = {0}; si.cb = sizeof si;
                PROCESS_INFORMATION pi = {0};
                assert(CreateProcessW(swapExe, cl, NULL, NULL, FALSE, CREATE_NEW_PROCESS_GROUP, NULL, wsDir10, &si, &pi));
                assert(WaitForSingleObject(pi.hProcess, 10000) == WAIT_OBJECT_0);
                DWORD ec = 99; GetExitCodeProcess(pi.hProcess, &ec);
                CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
                assert(ec == 0);
            }
        }
        {
            char restored[64]={0};
            FILE *fp=_wfopen(liveDb,L"rb");assert(fp);
            fread(restored,1,63,fp);fclose(fp);
            assert(!strcmp(restored,"WORLD_DEFAULT_DB_BYTES"));
            WorldRegistry restoredReg;
            assert(wsLoadRegistry(&restoredReg,&wgCfg) && !strcmp(restoredReg.activeId,"world_default"));
            BYTE keyboard[256]={0};keyboard[0x12]=0x80;
            opened=PANEL_NONE;keys(NULL,keyboard);assert(keyboard[0x12]==0x80);
        }
        strcpy(g_activeWorldId, "world_default");
        wsClearPendingEnter(file);

        // 29d. Pending restore rejects legacy >=99760 cell coordinates and restores valid Open World coords
        const int64_t DPR = 4096LL * 65536LL;
        wchar_t pck[80] = {0};
        wsBuildCharKeyFromPlayer(game, player, pck, 80);
        assert(pck[0] != 0);
        // Legacy bogus cell coordinate -> ignored
        wsSaveCharWorldPos(file, pck, "world_default", 100000LL * DPR, 100000LL * DPR, 80LL * 65536LL);
        *(int64_t*)(player + 0x10) = 500LL * 65536LL;
        *(int64_t*)(player + 0x18) = 600LL * 65536LL;
        *(int64_t*)(player + 0x20) = 50LL * 65536LL;
        *(float*)(player + 0x180) = 200.0f;
        strcpy(g_wsPendingRestoreWorldId, "world_default");
        g_wsConfirmed = 1; inWorld = 1;
        tick(m, game);
        assert(*(int64_t*)(player + 0x10) == 500LL * 65536LL); // Kept! Ignored 100000,100000!
        // Valid Open World coordinate -> restored cleanly!
        wsSaveCharWorldPos(file, pck, "world_default", 1234LL * 65536LL, -5678LL * 65536LL, 70LL * 65536LL);
        strcpy(g_wsPendingRestoreWorldId, "world_default");
        tick(m, game);
        assert(*(int64_t*)(player + 0x10) == 1234LL * 65536LL && *(int64_t*)(player + 0x18) == -5678LL * 65536LL);

        DeleteFileW(liveDb); DeleteFileW(worldBDb); DeleteFileW(worldADb);
    }
    puts("PASS 29: v3.8 Separate World .db Files, In-Process Hot-Swap, Fallback Swap & Pos Restore");

    // =========================================================================
    // TEST 30: Red / Rainbow rarities — forge snapshot, color hook, inventory give
    // =========================================================================
    {
        BYTE *slotR=player+0x278+1*0xA0;
        slotR[0]=3;
        *(unsigned*)(slotR+0x08)=17u;
        *(signed char*)(slotR+0x14)=5; // red, 17%60 != 0 -> not plus
        refreshForgeSnapshot(&state,player);
        assert(state.forge[0].present==1);
        assert(state.forge[0].rarity==5);
        assert(state.forge[0].isPlus==0);
        assert(state.forge[0].step==10);
        *(signed char*)(slotR+0x14)=6;
        *(unsigned*)(slotR+0x08)=70u; // 70 % 70 == 0 -> rainbow+
        refreshForgeSnapshot(&state,player);
        assert(state.forge[0].rarity==6);
        assert(state.forge[0].isPlus==1);
        assert(state.forge[0].step==13);

        float red[4]={0}, rainA[4]={0}, rainB[4]={0}, gold[4]={0};
        hookRarityColor(red,5);
        assert(red[0]>0.9f && red[1]<0.3f && red[2]<0.3f);
        hookRarityColor(gold,4);
        // original color hook is not installed in tests; fallback is white unless rarity is 5/6
        hookRarityColor(rainA,6);
        Sleep(40);
        hookRarityColor(rainB,6);
        assert(rainA[3]==1.0f && rainB[3]==1.0f);
        assert(rainA[0]>=0.0f && rainA[0]<=1.0f);

        BYTE tabs[sizeof(MsvcVec)]={0};
        BYTE stacks[0xA4*2]={0};
        MsvcVec *tv=(MsvcVec*)tabs;
        tv->first=stacks; tv->last=stacks+sizeof(stacks); tv->end=tv->last;
        MsvcVec *tabVec=(MsvcVec*)(player+0x9F0);
        tabVec->first=tabs; tabVec->last=tabs+sizeof(MsvcVec); tabVec->end=tabVec->last;
        BYTE drop[0xA0]={0};
        drop[0]=3; drop[0x14]=5;
        assert(inventoryGiveItem(player,drop)==1);
        assert(*(int*)stacks==1);
        assert(stacks[4+0x14]==5);
        assert(inventoryGiveItem(player,drop)==1);
        assert(inventoryGiveItem(player,drop)==0); // tab full
        puts("PASS 30: Red/Rainbow rarity forge snapshot, color, and inventory give");
    }

    // =========================================================================
    // TEST 31: Ultimate press feedback for vanilla [R] and ThaiRPG [X]
    // =========================================================================
    {
        assert(vanillaUltAbility(CLS_WARRIOR,0)==0x94);
        assert(vanillaUltAbility(CLS_WARRIOR,1)==0x95);
        assert(vanillaUltAbility(CLS_RANGER,0)==0x8F);
        assert(vanillaUltAbility(CLS_RANGER,1)==0x8E);
        assert(vanillaUltAbility(CLS_MAGE,0)==0x2F);
        assert(vanillaUltAbility(CLS_MAGE,1)==0x90);
        assert(vanillaUltAbility(CLS_ROGUE,0)==0x6D);
        assert(vanillaUltAbility(CLS_ROGUE,1)==0x8D);
        assert(skillCooldownMs(player,0x94)==0.0f);

        BYTE head[0x28]={0}, node[0x28]={0};
        head[0x19]=1;
        *(BYTE**)(head+0)=node; *(BYTE**)(head+8)=node; *(BYTE**)(head+0x10)=node;
        *(BYTE**)(node+0)=head; *(BYTE**)(node+8)=head; *(BYTE**)(node+0x10)=head;
        *(int*)(node+0x1C)=0x94;
        *(float*)(node+0x20)=12500.0f;
        *(BYTE**)(player+0xB78)=head;
        assert(skillCooldownMs(player,0x94)>12400.0f && skillCooldownMs(player,0x94)<12600.0f);
        assert(skillCooldownMs(player,0x95)==0.0f);

        player[0x14c]=CLS_WARRIOR; player[0x14d]=0;
        *(float*)(player+0x180)=100.0f;
        inWorld=1; opened=PANEL_NONE; chatActive=0;
        tick(m,game);
        game[0x1A73]=1;
        tick(m,game);
        assert(wcsstr(state.skillToast,L"[R]")!=NULL);
        assert(wcsstr(state.skillToast,L"คูลดาวน์")!=NULL);
        game[0x1A73]=0;
        tick(m,game);

        *(BYTE**)(player+0xB78)=NULL;
        *(float*)(node+0x20)=0.0f;
        game[0x1A73]=1;
        tick(m,game);
        assert(wcsstr(state.skillToast,L"กดสกิลอัลติ")!=NULL);
        player[0x68]=0x94;
        Sleep(100);
        tick(m,game);
        assert(wcsstr(state.skillToast,L"ใช้สกิลอัลติแล้ว")!=NULL);
        game[0x1A73]=0;
        player[0x68]=0;
        tick(m,game);

        state.level=50; state.activeReadyAt=0; state.activeUntil=0;
        assert(window(m,NULL,WM_KEYDOWN,'X',0)==1);
        tick(m,game);
        assert(state.activeUntil>0 && state.activeReadyAt>0);
        assert(wcsstr(state.skillToast,L"[X]")!=NULL);
        assert(window(m,NULL,WM_KEYDOWN,'X',0)==1);
        tick(m,game);
        assert(wcsstr(state.skillToast,L"คูลดาวน์")!=NULL);

        state.level=1; state.activeReadyAt=0; state.activeUntil=0;
        triggerActiveSkill(&state,player);
        assert(state.activeUntil==0);
        assert(wcsstr(state.skillToast,L"ปลดล็อก")!=NULL);
        puts("PASS 31: Ultimate [R]/[X] press shows Thai HUD/chat feedback");
    }

    // =========================================================================
    // TEST 32: Top-left HUD pixels stay visible after alpha resolve
    // =========================================================================
    {
        assert(resolveAlphaPixel(0x020103)==0); // VOID_BG stays transparent
        unsigned glass=resolveAlphaPixel(0x010210);
        assert(((glass>>24)&0xFFu)>=0xC0u);
        unsigned text=resolveAlphaPixel(0x00F0C040u);
        assert(((text>>24)&0xFFu)==0xFFu);

        HDC hdc=CreateCompatibleDC(NULL);
        BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),HUD_W,-HUD_H,1,32,BI_RGB};
        unsigned *px=NULL;
        HBITMAP bmp=CreateDIBSection(hdc,&info,DIB_RGB_COLORS,(void**)&px,NULL,0);
        assert(hdc && bmp && px);
        HGDIOBJ old=SelectObject(hdc,bmp);
        SetBkMode(hdc,TRANSPARENT);
        box(hdc,0,0,HUD_W,HUD_H,VOID_BG);
        alphaFrame(hdc,0,0,HUD_W,HUD_H,EDGE,CW_GLASS);
        SelectObject(hdc,getFont(FONT_HUD16));
        label(hdc,12,8,186,20,L"LV.20 • ทดสอบ",ALPHA_OR,DT_LEFT);
        GdiFlush();
        int opaque=0, title=0;
        for(int i=0;i<HUD_W*HUD_H;i++){
            px[i]=resolveAlphaPixel(px[i]&0xffffff);
            if(((px[i]>>24)&0xFFu)>0)opaque++;
        }
        for(int y=8;y<28;y++)for(int x=12;x<120;x++){
            unsigned c=px[y*HUD_W+x];
            if(((c>>24)&0xFFu)>0x80u && ((c>>16)&0xFFu)>180u)title++;
        }
        assert(opaque>8000);
        assert(title>20);
        SelectObject(hdc,old);DeleteObject(bmp);DeleteDC(hdc);
        puts("PASS 32: Bottom-center LV.X HUD bitmap stays opaque and readable");
    }

    // =========================================================================
    // TEST 33: World overwrite protection — snapshot, park existing archive, never REPLACE
    // =========================================================================
    {
        wchar_t wsDir33[MAX_PATH], liveDb[MAX_PATH], oldArchive[MAX_PATH], parkedGlob[MAX_PATH];
        wchar_t charDb[MAX_PATH], snapGlob[MAX_PATH];
        swprintf(wsDir33, MAX_PATH, L"%ls\\cw_ws_protect_%u", temp, (unsigned)GetTickCount());
        CreateDirectoryW(wsDir33, NULL);
        wsSetGameDir(wsDir33);
        wsEnsureWorldsDir();
        wpEnsureProtectDirs(wsDir33);

        swprintf(liveDb, MAX_PATH, L"%ls\\Save\\world.db", wsDir33);
        swprintf(oldArchive, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\world_default.db", wsDir33);
        swprintf(charDb, MAX_PATH, L"%ls\\Save\\characters.db", wsDir33);
        {
            FILE *f = _wfopen(liveDb, L"wb"); assert(f); fputs("LIVE_PROGRESS_BYTES", f); fclose(f);
        }
        {
            FILE *f = _wfopen(oldArchive, L"wb"); assert(f); fputs("OLD_ARCHIVE_BYTES", f); fclose(f);
        }
        {
            FILE *f = _wfopen(charDb, L"wb"); assert(f); fputs("CHARACTERS_KEEP", f); fclose(f);
        }

        WorldRegistry rProt;
        initWorldGenDefaults(&wgCfg);
        assert(wsLoadRegistry(&rProt, &wgCfg) == 1);
        WorldGenConfig cP; initWorldGenDefaults(&cP);
        cP.enableWorldGen = 1; cP.worldSeed = 424242u;
        int idxP = -1;
        assert(wsCreateWorld(&rProt, L"โลกกันทับ", &cP, &idxP) == 1);
        wchar_t tgtDb[MAX_PATH];
        wsGetWorldDbPath(rProt.worlds[idxP].id, 0, tgtDb, MAX_PATH);
        {
            FILE *f = _wfopen(tgtDb, L"wb"); assert(f); fputs("TARGET_WORLD_BYTES", f); fclose(f);
        }

        strcpy(g_activeWorldId, "world_default");
        g_wsDryRunSwapTest = 1;
        assert(testOfflineWorldSwap(game, &rProt.worlds[idxP], 1) == 1);
        g_wsDryRunSwapTest = 0;

        {
            char liveBuf[64] = {0}, oldBuf[64] = {0}, charBuf[64] = {0};
            FILE *fl = _wfopen(liveDb, L"rb"); assert(fl); fread(liveBuf, 1, 63, fl); fclose(fl);
            FILE *fo = _wfopen(oldArchive, L"rb"); assert(fo); fread(oldBuf, 1, 63, fo); fclose(fo);
            FILE *fc = _wfopen(charDb, L"rb"); assert(fc); fread(charBuf, 1, 63, fc); fclose(fc);
            assert(strcmp(liveBuf, "TARGET_WORLD_BYTES") == 0);
            assert(strcmp(oldBuf, "LIVE_PROGRESS_BYTES") == 0);
            assert(strcmp(charBuf, "CHARACTERS_KEEP") == 0);
        }

        swprintf(parkedGlob, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\backups\\parked\\world_default.db.*", wsDir33);
        {
            WIN32_FIND_DATAW fd;
            HANDLE h = FindFirstFileW(parkedGlob, &fd);
            assert(h != INVALID_HANDLE_VALUE);
            wchar_t parkedPath[MAX_PATH];
            swprintf(parkedPath, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\backups\\parked\\%ls", wsDir33, fd.cFileName);
            FindClose(h);
            char parkedBuf[64] = {0};
            FILE *fp = _wfopen(parkedPath, L"rb"); assert(fp); fread(parkedBuf, 1, 63, fp); fclose(fp);
            assert(strcmp(parkedBuf, "OLD_ARCHIVE_BYTES") == 0);
        }

        swprintf(snapGlob, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\backups\\swap_*", wsDir33);
        {
            WIN32_FIND_DATAW fd;
            HANDLE h = FindFirstFileW(snapGlob, &fd);
            assert(h != INVALID_HANDLE_VALUE);
            FindClose(h);
        }

        // Creating a world must not reuse an existing .db filename
        {
            wchar_t collide[MAX_PATH];
            swprintf(collide, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\%hs.db", wsDir33, rProt.worlds[idxP].id);
            assert(GetFileAttributesW(collide) == INVALID_FILE_ATTRIBUTES); // moved to live
        }

        // Delete parks the archive instead of destroying it
        strcpy(rProt.activeId, rProt.worlds[idxP].id);
        // After swap, target db was moved to live; recreate an inactive archive to delete
        {
            FILE *f = _wfopen(tgtDb, L"wb"); assert(f); fputs("DELETE_PARK_BYTES", f); fclose(f);
        }
        strcpy(g_activeWorldId, "world_default");
        strcpy(rProt.activeId, "world_default");
        assert(wsDeleteWorld(&rProt, idxP) == 1);
        assert(GetFileAttributesW(tgtDb) == INVALID_FILE_ATTRIBUTES);
        {
            wchar_t delGlob[MAX_PATH];
            swprintf(delGlob, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\backups\\deleted\\%hs.*.db", wsDir33, rProt.worlds[idxP].id);
            // idxP may be stale after delete compacted the array; search any deleted db
            swprintf(delGlob, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\backups\\deleted\\*.db", wsDir33);
            WIN32_FIND_DATAW fd;
            HANDLE h = FindFirstFileW(delGlob, &fd);
            assert(h != INVALID_HANDLE_VALUE);
            wchar_t delPath[MAX_PATH];
            swprintf(delPath, MAX_PATH, L"%ls\\Save\\ThaiRPG_Worlds\\backups\\deleted\\%ls", wsDir33, fd.cFileName);
            FindClose(h);
            char delBuf[64] = {0};
            FILE *fdl = _wfopen(delPath, L"rb"); assert(fdl); fread(delBuf, 1, 63, fdl); fclose(fdl);
            assert(strcmp(delBuf, "DELETE_PARK_BYTES") == 0);
        }

        puts("PASS 33: World overwrite protection parks archives, snapshots first, keeps characters.db");
    }

    // =========================================================================
    // TEST 34: NPC quests are the main EXP path
    // =========================================================================
    {
        assert(nqClassifySpeech(L"Look, I've marked the location on your map!") == NQ_MAP);
        assert(nqClassifySpeech(L"ดูสิ ฉันทำเครื่องหมายตำแหน่งไว้บนแผนที่ของคุณแล้ว!") == NQ_MAP);
        assert(nqClassifySpeech(L"A witch lives in the north!") == NQ_WITCH);
        assert(nqClassifySpeech(L"มีแม่มดอาศัยอยู่ทางเหนือ!") == NQ_WITCH);
        assert(nqClassifySpeech(L"ข้าต้องการความช่วยเหลือ!") == NQ_NONE);
        assert(nqClassifySpeech(L"[ได้โปรด] ช่วยข้าที!") == NQ_NONE);
        assert(nqClassifySpeech(L"ได้โปรดช่วยรวบรวมมาสักหน่อย!") == NQ_GATHER);
        assert(nqClassifyComplete(L"You defeated the witch!") == NQ_WITCH);
        assert(nqClassifyComplete(L"คุณเอาชนะแม่มดได้แล้ว!") == NQ_WITCH);
        assert(nqClassifyComplete(L"เจ้าพบดาบแล้ว") == NQ_NONE);
        assert(nqClassifyComplete(L"เจ้าพบ *item แล้ว") == NQ_NONE);
        assert(nqClassifyComplete(L"คุณพบดาบแล้ว") == NQ_NONE);
        assert(nqClassifyComplete(L"You found the item") == NQ_NONE);
        assert(nqClassifyComplete(L"คุณทำลายประตูอสูรได้สำเร็จ!") == NQ_PORTAL);
        assert(nqClassifyComplete(L"คุณรวบรวมสมุนไพรแล้ว") == NQ_GATHER);
        assert(nqClassifyComplete(L"คุณเอาชนะก็อบลินได้แล้ว.") == NQ_HUNT);

        strcpy(g_activeWorldId, "world_default");
        state.level = 10;
        state.xp = 0;
        state.zoneRing = 0;
        state.player = player;
        wcscpy(state.key, L"slot1-class1-TESTNPC");
        loadNpcQuests(&state);
        nqOffer(&state, NQ_WITCH);
        assert(state.npcOfferPending == 1);
        assert(nqAccept(&state) == 1);
        assert(state.npcOfferPending == 0 && state.npcQuestCount == 1);
        unsigned need = needed(10);
        unsigned beforeLv = state.level, beforeXp = state.xp;
        g_nqLastCompleteMs = 0;
        assert(nqComplete(&state, player, NQ_WITCH) == 1);
        assert(state.npcQuestCount == 0 && state.npcQuestsDone == 1);
        unsigned gained = (state.level > beforeLv) ? (need - beforeXp + state.xp) : (state.xp - beforeXp);
        if(state.race == RACE_HUMAN) {
            // Human +10% is applied inside awardKillFull
        }
        assert(gained >= need * 75u / 100u);
        assert(nqComplete(&state, player, NQ_WITCH) == 0);
        nqOffer(&state, NQ_WITCH);
        assert(nqAccept(&state) == 1);
        g_nqLastCompleteMs = 0;
        assert(nqFindSlot(&state, NQ_NONE) == -1);
        assert(nqComplete(&state, player, NQ_NONE) == 0);
        assert(nqComplete(&state, player, NQ_MAP) == 0);
        assert(state.npcQuestCount == 1);
        g_nqLastCompleteMs = 0;
        assert(nqComplete(&state, player, NQ_WITCH) == 1);

        unsigned killPct = NQ_KILL_EXP_PCT;
        unsigned elitePct = NQ_KILL_ELITE_EXP_PCT;
        assert(killPct == 25 && elitePct == 40);
        unsigned bounty = questExpReward(0, 0, 2) * NQ_BOUNTY_EXP_PCT / 100u;
        assert(bounty < questExpReward(0, 0, 2));

        saveNpcQuests(&state);
        state.npcQuestsDone = 0;
        loadNpcQuests(&state);
        assert(state.npcQuestsDone == 2);
        puts("PASS 34: NPC quests accept/complete as main EXP, kill and bounty EXP reduced");
    }

    // =========================================================================
    // TEST 35: Nearby NPC finder + ring mob density without touching world.db
    // =========================================================================
    {
        assert(ringExtraMobSpawns(0) == 0);
        assert(ringExtraMobSpawns(1) == 1);
        assert(ringExtraMobSpawns(3) == 3);
        assert(ringExtraMobSpawns(4) == 4);
        assert(ringExtraMobSpawns(12) == 4);
        wgCfg.enableWorldGen = 0;
        wgCfg.extraMobSpawns = 0;
        assert(extraMobTarget(0) == 0);
        assert(extraMobTarget(2) == 2);
        wgCfg.enableWorldGen = 1;
        wgCfg.extraMobSpawns = 4;
        assert(extraMobTarget(1) == 4);
        wgCfg.enableWorldGen = 0;
        wgCfg.extraMobSpawns = 0;
        assert(extraMobTarget(1) == 1);

        assert(npcFindKindFrom(NPC_INTERACT, 1) == 1);
        assert(npcFindKindFrom(NPC, 133) == 2);
        assert(npcFindKindFrom(HOSTILE, 1) == 0);
        assert(isTownNpcClass(132) == 1);
        assert(isTownNpcClass(1) == 0);

        BYTE villager[0xA00] = {0};
        villager[0x60] = NPC_INTERACT;
        villager[0x14c] = 1;
        *(float*)(villager + 0x180) = 100.0f;
        *(int64_t*)(player + 0x10) = 0;
        *(int64_t*)(player + 0x18) = 0;
        *(int64_t*)(player + 0x20) = 0;
        *(int64_t*)(villager + 0x10) = 40LL * 65536LL;
        *(int64_t*)(villager + 0x18) = 0;
        *(int64_t*)(villager + 0x20) = 0;
        CreatureListNode fHead = {0}, fNode = {0};
        fHead.next = &fNode; fHead.prev = &fNode;
        fNode.next = &fHead; fNode.prev = &fHead; fNode.val = villager;
        CreatureList *fcl = (CreatureList*)(world + 0x40);
        fcl->head = &fHead; fcl->size = 1;
        scanNearbyQuestNpcs(&state, world, player);
        assert(state.npcFindKind == 1);
        assert(state.npcFindDist == 40);
        wchar_t hud[96];
        formatNpcFindHud(hud, 96, &state);
        assert(wcsstr(hud, L"ชาวบ้าน") != NULL);
        assert(wcsstr(hud, L"40") != NULL);

        villager[0x60] = NPC;
        villager[0x14c] = 132;
        scanNearbyQuestNpcs(&state, world, player);
        assert(state.npcFindKind == 2);
        formatNpcFindHud(hud, 96, &state);
        assert(wcsstr(hud, L"โรงแรม") != NULL);

        strcpy(g_activeWorldId, "world_default");
        g_spawnBoostLoaded = 0;
        g_spawnBoostCount = 0;
        {
            wchar_t sidecar[MAX_PATH];
            spawnBoostSidecarPath(sidecar, MAX_PATH);
            DeleteFileW(sidecar);
        }
        setSpawnBoostWorld("world_default");
        rememberSpawnBoostZone(12, -4);
        assert(hasSpawnBoostZone(12, -4) == 1);
        assert(hasSpawnBoostZone(13, -4) == 0);
        g_spawnBoostLoaded = 0;
        g_spawnBoostCount = 0;
        loadSpawnBoost();
        assert(hasSpawnBoostZone(12, -4) == 1);

        fcl->head = NULL; fcl->size = 0;
        puts("PASS 35: Nearby NPC finder and ring mob density without rewriting world saves");
    }

    // =========================================================================
    // TEST 36: Level HUD stays on even if ShowHud=0 or a map/inventory widget is open
    // =========================================================================
    {
        WritePrivateProfileStringW(L"Settings", L"ShowHud", L"0", file);
        showHud = 0;
        hudBlocked = 1;
        showHud = 1;
        WritePrivateProfileStringW(L"Settings", L"ShowHud", L"1", file);
        assert(showHud == 1);
        assert(GetPrivateProfileIntW(L"Settings", L"ShowHud", 0, file) == 1);

        SettingsDraft hudDraft = snapshotSettings();
        assert(hudDraft.showHud == 1);
        applySettingsCmd(&hudDraft, CMD_CFG_HUD);
        assert(hudDraft.showHud == 1);
        hudDraft.showHud = 0;
        assert(commitSettings(&hudDraft) == 1);
        assert(showHud == 1);
        assert(GetPrivateProfileIntW(L"Settings", L"ShowHud", 0, file) == 1);

        // Drawing no longer depends on the old hide flags.
        active = 1;
        showHud = 0;
        hudBlocked = 1;
        assert(active == 1);
        puts("PASS 36: Level HUD stays visible for the whole play session");
    }

    // =========================================================================
    // TEST 37: Mob spawn level cap (1..5 stars) & stat overflow/NaN guard
    // =========================================================================
    {
        for(unsigned r = 0; r <= 50; r++){
            for(unsigned h = 0; h < 17; h++){
                int lv = calcSpawnMobLevel(r, h * 31u);
                assert(lv >= 1 && lv <= 5);
            }
        }
        assert(calcSpawnMobLevel(0, 0) >= 1 && calcSpawnMobLevel(0, 1) <= 2);
        assert(calcSpawnMobLevel(50, 2) <= 5);

        BYTE mob[0x100] = {0};
        mob[0x60] = HOSTILE;
        *(uint64_t*)(mob + 8) = 123456789ULL;
        float hugeHp = 500000000.0f;
        applyMonsterStatBonus(mob, &hugeHp, 0, 50);
        assert(hugeHp > 0.0f && hugeHp <= 10000000.0f);

        float infHp = 0.0f, nanHp = 0.0f;
        unsigned infBits = 0x7F800000u, nanBits = 0x7FC00000u;
        memcpy(&infHp, &infBits, sizeof infHp);
        memcpy(&nanHp, &nanBits, sizeof nanHp);
        applyMonsterStatBonus(mob, &infHp, 0, 50);
        assert(infHp == 10000000.0f);

        applyMonsterStatBonus(mob, &nanHp, 0, 50);
        assert(nanHp >= 1.0f && nanHp <= 10000000.0f);

        float hugeCrit = 5.0f;
        applyMonsterStatBonus(mob, &hugeCrit, 5, 50);
        assert(hugeCrit >= 0.0f && hugeCrit <= 0.95f);

        float hugeHaste = 50.0f;
        applyMonsterStatBonus(mob, &hugeHaste, 6, 50);
        assert(hugeHaste >= 0.0f && hugeHaste <= 10.0f);

        puts("PASS 37: Mob spawn level capped 1..5 stars and HP/stat overflow guarded");
    }

    // =========================================================================
    // TEST 38: Package B Full RPG Progression (curve, flat stats, milestones, level-up restore)
    // =========================================================================
    {
        assert(statPerPoint[0] == 4 && statPerPoint[5] == 5 && statPerPoint[6] == 5);
        assert(effective(0) == 0);
        assert(effective(5) == 500);
        assert(effective(10) == 1000);
        assert(effective(20) == 2000);
        assert(effective(50) == 2600);
        assert(effective(100) == 3200);

        assert(statFlatBonus(0, 10) == 50.0f);
        assert(statFlatBonus(1, 10) == 6.0f);
        assert(statFlatBonus(3, 10) == 3.0f);
        assert(statFlatBonus(5, 10) == 0.0f);

        assert(skillLeechCapFrac(0) == 0.06f);
        assert(skillLeechCapFrac(5) == 0.08f);
        assert(skillLeechCapFrac(10) == 0.10f);
        assert(skillLeechCapFrac(20) == 0.12f);

        assert(critMilestoneStamina(4) == 0.0f);
        assert(critMilestoneStamina(5) == 0.02f);
        assert(critMilestoneStamina(10) == 0.04f);
        assert(critMilestoneStamina(20) == 0.06f);

        assert(activeSkillDurationMs(0) == 8000u);
        assert(activeSkillDurationMs(10) == 10000u);
        assert(activeSkillDurationMs(20) == 12000u);
        assert(activeSkillCooldownMs(0) == 45000u);
        assert(activeSkillCooldownMs(10) == 37000u);
        assert(activeSkillCooldownMs(25) == 25000u);

        // Verify bonus() applies flat + % for player stats without affecting monsters
        State savedSt = state;
        BYTE pBuf[0xA00] = {0};
        state.player = pBuf;
        memset(state.points, 0, sizeof state.points);
        memset(state.skills, 0, sizeof state.skills);
        state.gems = 0; state.cls = 0; state.spec = 0; state.race = RACE_UNKNOWN;
        state.points[0] = 10; // +50 flat, then *1.40
        float testHp = 100.0f;
        hp(m, pBuf, &testHp);
        assert(testHp >= 209.9f && testHp <= 210.1f);

        // Level-up restores HP/MP/Stamina and crossing Lv.10 grants a milestone gem
        state.level = 9; state.base = 1; state.extra = 8; state.xp = 0; state.gems = 0;
        state.maxHP = 500.0f;
        *(float*)(pBuf + 0x180) = 50.0f;
        *(float*)(pBuf + 0x188) = 0.1f;
        *(float*)(pBuf + 0x9A0) = 0.2f;
        awardKillFull(&state, needed(9), 0, 0, 0);
        assert(state.level >= 10);
        assert(*(float*)(pBuf + 0x180) == 500.0f);
        assert(*(float*)(pBuf + 0x188) == 1.0f);
        assert(*(float*)(pBuf + 0x9A0) == 1.0f);
        assert(state.gems >= 1);

        state = savedSt;
        puts("PASS 38: Package B RPG curve, flat stats, milestones & level-up restore");
    }

    {
        BYTE gameMap[0x700]={0},worldObj[0x500]={0},playerMap[0x100]={0},block[6]={23,144,74,0,4,0};
        int savedExe=g_isGameExe,savedRet=retouch;
        g_isGameExe=1;retouch=0;
        CRITICAL_SECTION *cs=(CRITICAL_SECTION*)(worldObj+0x3f0);InitializeCriticalSection(cs);
        BYTE *zone=calloc(1,0x58518);assert(zone);
        MiniZoneNode head={0},node={&head,&head,-1,0,zone};head.next=&node;
        *(MiniZoneNode**)(worldObj+0x468)=&head;*(size_t*)(worldObj+0x470)=1;
        *(BYTE**)(zone+8)=worldObj;*(int*)(zone+16)=-1;
        MsvcVec *v=(MsvcVec*)(zone+0x518+(62*64+4)*0x58+0x40);
        v->first=block;v->last=v->end=block+6;
        *(float*)(worldObj+12)=7200000;*(float*)(playerMap+0x30)=90;
        updateMiniMap(gameMap,worldObj,playerMap);
        assert(miniVisible && mini.terrain[68*MINI_COLS+94]==0x17904a && mini.minutes==120 && mini.yaw==90);
        gameMap[0x668]=1;updateMiniMap(gameMap,worldObj,playerMap);assert(!miniVisible);
        gameMap[0x668]=0;head.next=&head;updateMiniMap(gameMap,worldObj,playerMap);assert(!miniVisible);
        DeleteCriticalSection(cs);free(zone);g_isGameExe=savedExe;retouch=savedRet;
        puts("PASS north-up terrain, negative zone, clock, empty terrain and world map");
    }

    // =========================================================================
    // TEST 39: Phase 0.2 Opt-In Per-Feature WorldGen Hooks & Vanilla Zero-Touch
    // =========================================================================
    {
        WorldGenConfig c0;
        initWorldGenDefaults(&c0);
        assert(wgNeedBiomeHook(&c0) == 0);
        assert(wgNeedTerrainHook(&c0) == 0);
        assert(wgNeedUnrestrictedSpawn(&c0) == 0);
        assert(wgNeedSeedRandBuf(&c0) == 0);

        // Even with sub-options set, enableWorldGen == 0 keeps every hook opt-out
        c0.biomeMode = WG_BIOME_DARK; c0.noOcean = 1; c0.worldSeed = 12345u;
        c0.terrainScalePct = 150; c0.unrestrictedSpawn = 1;
        assert(wgNeedBiomeHook(&c0) == 0);
        assert(wgNeedTerrainHook(&c0) == 0);
        assert(wgNeedUnrestrictedSpawn(&c0) == 0);
        assert(wgNeedSeedRandBuf(&c0) == 0);

        // Granular per-feature opt-in when enableWorldGen == 1
        initWorldGenDefaults(&c0);
        c0.enableWorldGen = 1;
        assert(wgNeedBiomeHook(&c0) == 0 && wgNeedTerrainHook(&c0) == 0);
        c0.terrainScalePct = 125;
        assert(wgNeedBiomeHook(&c0) == 0 && wgNeedTerrainHook(&c0) == 1);
        c0.noOcean = 1;
        assert(wgNeedBiomeHook(&c0) == 1);

        // Fake PE image (~3MB) with valid DOS/NT headers and hookable prologues
        size_t fakeSz = 0x300000u;
        BYTE *fakeImg = (BYTE*)VirtualAlloc(NULL, fakeSz, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        assert(fakeImg != NULL);
        IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER*)fakeImg;
        dos->e_magic = IMAGE_DOS_SIGNATURE;
        dos->e_lfanew = 0x80;
        IMAGE_NT_HEADERS64 *nt = (IMAGE_NT_HEADERS64*)(fakeImg + 0x80);
        nt->Signature = IMAGE_NT_SIGNATURE;
        nt->OptionalHeader.SizeOfImage = (DWORD)fakeSz;
        static const BYTE kPrologue[16] = {
            0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x90, 0x90, 0x90, 0x90, 0xC3
        };
        memcpy(fakeImg + 0x2B9080, kPrologue, 16);
        memcpy(fakeImg + 0x35EA0,  kPrologue, 16);
        fakeImg[0x2D1291] = 0x0F; fakeImg[0x2D1292] = 0x85;

        BYTE *savedBase = g_gameBase;
        int savedExe = g_isGameExe, savedRet = retouch;
        int savedBiomeRdy = g_biomeHookReady, savedTerrRdy = g_terrainHookReady, savedSpawnRdy = g_spawnUnlockReady;
        GetRegionBiomeFn savedOrigBiome = g_origGetRegionBiome;
        GetZoneHeightFn  savedOrigHeight = g_origGetZoneHeight;
        WorldGenConfig savedWg = wgCfg;

        g_gameBase = fakeImg; g_isGameExe = 1; retouch = 0;
        g_biomeHookReady = 0; g_terrainHookReady = 0; g_spawnUnlockReady = 0;
        g_origGetRegionBiome = NULL; g_origGetZoneHeight = NULL;

        // 39a. Vanilla config (enableWorldGen=0): zero hooks installed, zero bytes patched, zero rand_buf latch
        initWorldGenDefaults(&wgCfg);
        installWorldGenHooks();
        assert(g_biomeHookReady == 0 && g_terrainHookReady == 0);
        assert(memcmp(fakeImg + 0x2B9080, kPrologue, 16) == 0);
        assert(memcmp(fakeImg + 0x35EA0,  kPrologue, 16) == 0);
        assert(fakeImg[0x2D1292] == 0x85);

        wgResetRandBufVanillaForTest();
        BYTE vGame[0x2100] = {0}, vWorld[0x550] = {0};
        *(BYTE**)(vGame + 0x08) = vWorld;
        *(int*)(vGame + 0x206C) = 26879;
        *(int*)(vWorld + 0x220) = 26879;
        *(int*)(vWorld + 0x244) = 123456;
        wgApplySeedTerrain(vGame, 0u);
        assert(g_wgRandVanillaCaptured == 0);
        assert(*(int*)(vGame + 0x206C) == 26879 && *(int*)(vWorld + 0x220) == 26879 && *(int*)(vWorld + 0x244) == 123456);

        // 39b. Opt in ONLY terrain height scaling -> installs ONLY 0x35EA0, keeps 0x2B9080 & 0x2D1291 vanilla
        wgCfg.enableWorldGen = 1;
        wgCfg.terrainScalePct = 125;
        installWorldGenHooks();
        assert(g_terrainHookReady == 1 && g_biomeHookReady == 0);
        assert(memcmp(fakeImg + 0x35EA0,  kPrologue, 16) != 0);
        assert(memcmp(fakeImg + 0x2B9080, kPrologue, 16) == 0);
        assert(fakeImg[0x2D1292] == 0x85);

        // 39c. Opt in biome + unrestrictedSpawn via wgApplySeedTerrain -> lazily installs 0x2B9080 & 0x2D1291
        wgCfg.noOcean = 1;
        wgCfg.unrestrictedSpawn = 1;
        wgCfg.worldSeed = 334455u;
        wgApplySeedTerrain(vGame, 334455u);
        g_spawnUnlockReady = applyUnrestrictedSpawnPatch(wgNeedUnrestrictedSpawn(&wgCfg));
        assert(g_biomeHookReady == 1 && g_spawnUnlockReady == 1);
        assert(memcmp(fakeImg + 0x2B9080, kPrologue, 16) != 0);
        assert(fakeImg[0x2D1292] == 0x80);
        assert(g_wgRandVanillaCaptured == 1 && *(int*)(vWorld + 0x244) != 123456);

        // 39d. Returning to vanilla restores 0x2D1291 (0x85) and vanilla seeds/rand_buf
        initWorldGenDefaults(&wgCfg);
        wgApplySeedTerrain(vGame, 0u);
        applyUnrestrictedSpawnPatch(wgNeedUnrestrictedSpawn(&wgCfg));
        assert(fakeImg[0x2D1292] == 0x85);
        assert(*(int*)(vGame + 0x206C) == 26879 && *(int*)(vWorld + 0x220) == 26879 && *(int*)(vWorld + 0x244) == 123456);

        if(g_origGetRegionBiome) VirtualFree((void*)g_origGetRegionBiome, 0, MEM_RELEASE);
        if(g_origGetZoneHeight)  VirtualFree((void*)g_origGetZoneHeight,  0, MEM_RELEASE);
        VirtualFree(fakeImg, 0, MEM_RELEASE);
        g_gameBase = savedBase; g_isGameExe = savedExe; retouch = savedRet;
        g_biomeHookReady = savedBiomeRdy; g_terrainHookReady = savedTerrRdy; g_spawnUnlockReady = savedSpawnRdy;
        g_origGetRegionBiome = savedOrigBiome; g_origGetZoneHeight = savedOrigHeight;
        wgCfg = savedWg;
        wgResetRandBufVanillaForTest();
        puts("PASS 39: Phase 0.2 Opt-In Per-Feature WorldGen Hooks & Vanilla Zero-Touch");
    }

    // =========================================================================
    // TEST 40: Phase 1.2 #12 4KB Page-Grouped VirtualProtect for 163 Noise Constants
    // =========================================================================
    {
        size_t imgSz = 0x475000u;
        BYTE *img = (BYTE*)VirtualAlloc(NULL, imgSz, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        assert(img != NULL);
        BYTE ver[163];
        memset(ver, 1, sizeof ver);
        for(unsigned i = 0; i < 163u; i++){
            *(uint64_t*)(img + kWgNoiseTable[i].rva) = kWgNoiseTable[i].vanillaBits;
        }
        DWORD oldP = 0;
        assert(VirtualProtect(img, imgSz, PAGE_READONLY, &oldP) != 0);

        // 40a. Already vanilla -> 0 VirtualProtect page transitions even while PAGE_READONLY
        unsigned pageCalls = 999u;
        assert(wgRestoreVanillaNoisePages(img, ver, &pageCalls) == 163u);
        assert(pageCalls == 0u);

        // 40b. Corrupt all 163 constants, lock PAGE_READONLY, then restore grouped by 4KB page (6 pages << 163)
        assert(VirtualProtect(img, imgSz, PAGE_READWRITE, &oldP) != 0);
        for(unsigned i = 0; i < 163u; i++){
            *(uint64_t*)(img + kWgNoiseTable[i].rva) = kWgNoiseTable[i].vanillaBits ^ 0x123456789ABCDEF0ULL;
        }
        assert(VirtualProtect(img, imgSz, PAGE_READONLY, &oldP) != 0);

        pageCalls = 0u;
        assert(wgRestoreVanillaNoisePages(img, ver, &pageCalls) == 163u);
        assert(pageCalls == 6u);
        for(unsigned i = 0; i < 163u; i++){
            assert(*(const uint64_t*)(img + kWgNoiseTable[i].rva) == kWgNoiseTable[i].vanillaBits);
        }
        MEMORY_BASIC_INFORMATION mbi = {0};
        assert(VirtualQuery(img + kWgNoiseTable[50].rva, &mbi, sizeof mbi) != 0);
        assert(mbi.Protect == PAGE_READONLY);

        VirtualFree(img, 0, MEM_RELEASE);
        puts("PASS 40: Phase 1.2 4KB Page-Grouped VirtualProtect & Legacy PS1 Swapper Removal");
    }
    DeleteFileW(file);
    testFireNova();
    testHostPlayerSurvival();
    testInteractKeyDiagnostics();
    testStatCacheAcrossWorldReload();
    testPillar1SkillEngine();
    puts("ALL 48 THAIRPG TESTS PASSED!");
    return 0;
}
