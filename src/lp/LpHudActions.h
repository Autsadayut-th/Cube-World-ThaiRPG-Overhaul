#pragma once
static void resetSettingsDraft(SettingsDraft *c){
    c->regionUnlock     = 1;
    c->enableZones      = 1;
    c->enableAffixes    = 1;
    c->enableBossEnrage = 1;
    c->showHud          = 1;
    c->showTracker      = 1;
    c->nativeUi         = 1;
    c->floatText        = 1;
    c->killMult         = 2;
    c->eliteChance      = 14;
    c->champChance      = 6;
    c->mythicChance     = 2;
    c->bossEnrageHpPct  = 40;
    c->difficulty       = DIFF_NORMAL;
    c->bind3Idx         = bindIndexFromCode(L"NONE");
    c->bind4Idx         = bindIndexFromCode(L"1");
    c->skillOrder=0;
    c->bind5Idx         = bindIndexFromCode(L"DASH");
}

static void applySettingsCmd(SettingsDraft *c,int cmd){
    if(cmd==CMD_CFG_REGION)      { c->regionUnlock=!c->regionUnlock; return; }
    if(cmd==CMD_CFG_ZONES)       { c->enableZones=!c->enableZones; return; }
    if(cmd==CMD_CFG_AFFIX)       { c->enableAffixes=!c->enableAffixes; return; }
    if(cmd==CMD_CFG_ENRAGE)      { c->enableBossEnrage=!c->enableBossEnrage; return; }
    if(cmd==CMD_CFG_HUD)         { c->skillOrder=(c->skillOrder+1)%6; return; }
    if(cmd==CMD_CFG_TRACKER)     { c->showTracker=!c->showTracker; return; }
    if(cmd==CMD_CFG_FLOAT_TEXT){c->floatText=!c->floatText;return;}
    if(cmd==CMD_CFG_NATIVE_UI)   { c->nativeUi=!c->nativeUi; return; }
    if(cmd==CMD_CFG_DIFFICULTY)  { c->difficulty=(c->difficulty+1u)%DIFF_COUNT; return; }
    if(cmd==CMD_CFG_EXP1)        { c->killMult=1; return; }
    if(cmd==CMD_CFG_EXP2)        { c->killMult=2; return; }
    if(cmd==CMD_CFG_EXP3)        { c->killMult=3; return; }
    if(cmd==CMD_CFG_EXP5)        { c->killMult=5; return; }
    if(cmd==CMD_CFG_ELITE_DEC)   { if(c->eliteChance>=2)c->eliteChance-=2; else c->eliteChance=0; return; }
    if(cmd==CMD_CFG_ELITE_INC)   { c->eliteChance=min(80u,c->eliteChance+2u); return; }
    if(cmd==CMD_CFG_CHAMP_DEC)   { if(c->champChance>=1)c->champChance-=1; return; }
    if(cmd==CMD_CFG_CHAMP_INC)   { c->champChance=min(50u,c->champChance+1u); return; }
    if(cmd==CMD_CFG_MYTHIC_DEC)  { if(c->mythicChance>=1)c->mythicChance-=1; return; }
    if(cmd==CMD_CFG_MYTHIC_INC)  { c->mythicChance=min(30u,c->mythicChance+1u); return; }
    if(cmd==CMD_CFG_ENRAGE_DEC)  { c->bossEnrageHpPct=(c->bossEnrageHpPct>15u)?(c->bossEnrageHpPct-5u):10u; return; }
    if(cmd==CMD_CFG_ENRAGE_INC)  { c->bossEnrageHpPct=min(90u,c->bossEnrageHpPct+5u); return; }
    if(cmd==CMD_CFG_M3_PREV)     { c->bind3Idx=(c->bind3Idx+BIND_CHOICE_COUNT-1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M3_NEXT)     { c->bind3Idx=(c->bind3Idx+1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M4_PREV)     { c->bind4Idx=(c->bind4Idx+BIND_CHOICE_COUNT-1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M4_NEXT)     { c->bind4Idx=(c->bind4Idx+1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M5_PREV)     { c->bind5Idx=(c->bind5Idx+BIND_CHOICE_COUNT-1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M5_NEXT)     { c->bind5Idx=(c->bind5Idx+1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_RESET)       { resetSettingsDraft(c); return; }
    if(cmd==CMD_WG_ENABLE)       { c->wg.enableWorldGen=!c->wg.enableWorldGen; return; }
    if(cmd==CMD_WG_NOOCEAN)      { c->wg.noOcean=!c->wg.noOcean; return; }
    if(cmd==CMD_WG_BIOME_PREV)   { c->wg.biomeMode=(c->wg.biomeMode+WG_BIOME_COUNT-1)%WG_BIOME_COUNT; return; }
    if(cmd==CMD_WG_BIOME_NEXT)   { c->wg.biomeMode=(c->wg.biomeMode+1)%WG_BIOME_COUNT; return; }
    if(cmd==CMD_WG_TERRAIN_PREV) {
        unsigned p=sanitizeTerrainScale(c->wg.terrainScalePct);
        c->wg.terrainScalePct=(p==75)?150:(p==100)?75:(p==125)?100:125; return;
    }
    if(cmd==CMD_WG_TERRAIN_NEXT) {
        unsigned p=sanitizeTerrainScale(c->wg.terrainScalePct);
        c->wg.terrainScalePct=(p==75)?100:(p==100)?125:(p==125)?150:75; return;
    }
    if(cmd==CMD_WG_MOBS_DEC)     { if(c->wg.extraMobSpawns>0)c->wg.extraMobSpawns--; return; }
    if(cmd==CMD_WG_MOBS_INC)     { if(c->wg.extraMobSpawns<4)c->wg.extraMobSpawns++; return; }
    if(cmd==CMD_WG_SEED_RAND)    { c->wg.worldSeed=generateRandomWorldSeed(); c->wg.enableWorldGen=1; return; }
    if(cmd==CMD_WG_SEED_CLEAR)   { c->wg.worldSeed=0; return; }
    if(cmd==CMD_WG_AUTOSEED)     { c->wg.autoRandomSeed=!c->wg.autoRandomSeed; return; }
    if(cmd==CMD_WG_SPAWN)        { c->wg.unrestrictedSpawn=!c->wg.unrestrictedSpawn; return; }
}

static int commitSettings(const SettingsDraft *c){
    if(!c || !file[0])return 0;
    wchar_t b[32];
    int ok=1;
    AcquireSRWLockExclusive(&lock);
    ok &= WritePrivateProfileStringW(L"Settings",L"RegionUnlock",c->regionUnlock?L"1":L"0",file)!=0;
    ok &= WritePrivateProfileStringW(L"Settings",L"ShowHud",L"1",file)!=0;
    ok &= WritePrivateProfileStringW(L"Settings",L"ShowTracker",c->showTracker?L"1":L"0",file)!=0;
    ok &= WritePrivateProfileStringW(L"Settings",L"FloatingText",c->floatText?L"1":L"0",file)!=0;
    ok &= WritePrivateProfileStringW(L"Settings",L"NativeUi",c->nativeUi?L"1":L"0",file)!=0;
    swprintf(b,32,L"%u",(c->killMult==1||c->killMult==3||c->killMult==5)?c->killMult:2u);
    ok &= WritePrivateProfileStringW(L"Settings",L"KillMultiplier",b,file)!=0;

    ok &= WritePrivateProfileStringW(L"Zones",L"EnableZones",c->enableZones?L"1":L"0",file)!=0;
    ok &= WritePrivateProfileStringW(L"Monsters",L"EnableAffixes",c->enableAffixes?L"1":L"0",file)!=0;
    ok &= WritePrivateProfileStringW(L"Monsters",L"EnableBossEnrage",c->enableBossEnrage?L"1":L"0",file)!=0;
    swprintf(b,32,L"%u",min(80u,c->eliteChance));
    ok &= WritePrivateProfileStringW(L"Monsters",L"EliteChance",b,file)!=0;
    swprintf(b,32,L"%u",min(50u,c->champChance));
    ok &= WritePrivateProfileStringW(L"Monsters",L"ChampionChance",b,file)!=0;
    swprintf(b,32,L"%u",min(30u,c->mythicChance));
    ok &= WritePrivateProfileStringW(L"Monsters",L"MythicChance",b,file)!=0;
    swprintf(b,32,L"%u",max(10u,min(90u,c->bossEnrageHpPct)));
    ok &= WritePrivateProfileStringW(L"Monsters",L"BossEnrageHpPct",b,file)!=0;
    swprintf(b,32,L"%u",c->difficulty%DIFF_COUNT);
    ok &= WritePrivateProfileStringW(L"Monsters",L"Difficulty",b,file)!=0;

    swprintf(b,32,L"%u",c->skillOrder%6);
    ok &= WritePrivateProfileStringW(L"Controls",L"SkillOrder",b,file)!=0;
    int i3=(c->bind3Idx>=0&&c->bind3Idx<BIND_CHOICE_COUNT)?c->bind3Idx:0;
    int i4=(c->bind4Idx>=0&&c->bind4Idx<BIND_CHOICE_COUNT)?c->bind4Idx:0;
    int i5=(c->bind5Idx>=0&&c->bind5Idx<BIND_CHOICE_COUNT)?c->bind5Idx:0;
    ok &= WritePrivateProfileStringW(L"Controls",L"Mouse3",kBindChoices[i3].code,file)!=0;
    ok &= WritePrivateProfileStringW(L"Controls",L"Mouse4",kBindChoices[i4].code,file)!=0;
    ok &= WritePrivateProfileStringW(L"Controls",L"Mouse5",kBindChoices[i5].code,file)!=0;

    if(ok){
        regionUnlock          = c->regionUnlock?1:0;
        showHud               = 1;
        showTracker           = c->showTracker?1:0;
        nativeUi              = c->nativeUi?1:0;
        if(InterlockedExchange(&floatingText,!!c->floatText)!=!!c->floatText)floatsReset();
        multiplier            = (c->killMult==1||c->killMult==3||c->killMult==5)?c->killMult:2u;
        mCfg.enableZones      = c->enableZones?1u:0u;
        mCfg.enableAffixes    = c->enableAffixes?1u:0u;
        mCfg.enableBossEnrage = c->enableBossEnrage?1u:0u;
        mCfg.eliteChance      = min(80u,c->eliteChance);
        mCfg.championChance   = min(50u,c->champChance);
        mCfg.mythicChance     = min(30u,c->mythicChance);
        mCfg.bossEnrageHpPct  = max(10u,min(90u,c->bossEnrageHpPct));
        mCfg.difficulty       = c->difficulty%DIFF_COUNT;
        wcsncpy(mBindName3,kBindChoices[i3].code,15); mBindName3[15]=0;
        wcsncpy(mBindName4,kBindChoices[i4].code,15); mBindName4[15]=0;
        wcsncpy(mBindName5,kBindChoices[i5].code,15); mBindName5[15]=0;
        skillOrder=c->skillOrder%6;
        mBind3 = parseBindName(mBindName3);
        mBind4 = parseBindName(mBindName4);
        mBind5 = parseBindName(mBindName5);
        InterlockedExchange(&mHeld3,0); InterlockedExchange(&mHeld4,0); InterlockedExchange(&mHeld5,0);
        // WorldGen is intentionally NOT overwritten from [O] — create/switch worlds via World Manager (/world)
        queueSound(SFX_SKILL_UP);
        queueChat(L"[ThaiRPG] บันทึกการตั้งค่าเรียบร้อยแล้ว (มีผลใช้งานทันที!)",0.45f,0.95f,0.75f);
        report("settings saved ingame",1);
    }
    ReleaseSRWLockExclusive(&lock);
    return ok;
}

static int panelDirty(const Panel *p){
    return memcmp(p->draft.points,p->initial.points,sizeof p->draft.points)!=0 ||
           memcmp(p->draft.skills,p->initial.skills,sizeof p->draft.skills)!=0 ||
           (p->draft.spec?1u:0u)!=(p->initial.spec?1u:0u) ||
           clampSkillRune(p->draft.skillRune)!=clampSkillRune(p->initial.skillRune);
}

static int commitPanel(Panel *p){
    int ok=0;
    AcquireSRWLockExclusive(&lock);
    if(state.player && state.player==p->initial.player && state.level>=p->initial.level &&
       !wcscmp(state.key,p->initial.key) && !memcmp(state.points,p->initial.points,sizeof state.points) && validSkills(&p->draft)){
        unsigned *a=p->draft.points, *k=p->draft.skills;
        unsigned newSpec=p->draft.spec?1u:0u;
        unsigned newRune=clampSkillRune(p->draft.skillRune);
        wchar_t buf[128],ext[64],spBuf[8],rnBuf[8];
        swprintf(buf,128,L"%u,%u,%u,%u,%u,%u,%u,%u,%u",a[0],a[1],a[2],a[3],a[4],k[0],k[1],k[2],k[3]);
        swprintf(ext,64,L"%u,%u,%u",a[5],a[6],k[4]);
        swprintf(spBuf,8,L"%u",newSpec);
        swprintf(rnBuf,8,L"%u",newRune);
        if(WritePrivateProfileStringW(state.key,L"points",buf,file) &&
           WritePrivateProfileStringW(state.key,L"v24",ext,file) &&
           WritePrivateProfileStringW(state.key,L"spec",spBuf,file) &&
           WritePrivateProfileStringW(state.key,L"skillRune",rnBuf,file)){
            memcpy(state.points,a,sizeof state.points);
            memcpy(state.skills,k,sizeof state.skills);
            state.spec=newSpec;
            state.skillRune=newRune;
            memcpy(p->initial.points,a,sizeof p->initial.points);
            memcpy(p->initial.skills,k,sizeof p->initial.skills);
            p->initial.spec=newSpec;
            p->initial.skillRune=newRune;
            InterlockedExchange(&pendingSpecSync,(LONG)(newSpec?2:1));
            queueSound(SFX_SKILL_UP);
            ok=1;
        }
    }
    ReleaseSRWLockExclusive(&lock);return ok;
}

static void autoAllocateDraft(State *s){
    unsigned w[STAT_COUNT]={0};
    specAutoWeights(s->cls,s->spec,w);
    unsigned sumW=0;
    for(int i=0;i<STAT_COUNT;i++)sumW+=w[i];
    unsigned rem=available(s);
    if(rem>0 && sumW>0){
        unsigned base=rem;
        for(int i=0;i<STAT_COUNT;i++){
            unsigned add=(unsigned)(((uint64_t)base*w[i])/sumW);
            s->points[i]+=add;
            rem-=add;
        }
        unsigned k=0;
        while(rem>0 && k<STAT_COUNT*4){
            int idx=(int)(k%STAT_COUNT);
            if(w[idx]>0){s->points[idx]++;rem--;}
            k++;
        }
    }
    unsigned srem=skillBudget(s)>skillUsed(s)?skillBudget(s)-skillUsed(s):0;
    static const int order[SKILL_COUNT]={4,0,1,2,3};
    while(srem>0){
        int progressed=0;
        for(int j=0;j<SKILL_COUNT && srem>0;j++){
            int si=order[j];
            if((si==1 && !s->skills[0])||(si==3 && !s->skills[2]))continue;
            if(s->skills[si]<SKILL_CAP){s->skills[si]++;srem--;progressed=1;}
        }
        if(!progressed)break;
    }
}

static void chooseStep(Panel *p,int cmd,int amt){
    if(amt<=0)amt=1;
    if(cmd==CMD_STEP_1){p->step=1;return;}
    if(cmd==CMD_STEP_5){p->step=5;return;}
    if(cmd==CMD_STEP_10){p->step=10;return;}
    if(cmd==CMD_STEP_50){p->step=50;return;}
    if(cmd==CMD_STEP_MAX){p->step=9999;return;}
    if(cmd==CMD_SPEC_0){p->draft.spec=0;return;}
    if(cmd==CMD_SPEC_1){p->draft.spec=1;return;}
    if(cmd==CMD_RUNE_0){p->draft.skillRune=SKILL_RUNE_BALANCED;return;}
    if(cmd==CMD_RUNE_1){p->draft.skillRune=SKILL_RUNE_TEMPEST;return;}
    if(cmd==CMD_RUNE_2){p->draft.skillRune=SKILL_RUNE_OVERCHARGE;return;}
    if(cmd==CMD_AUTO){autoAllocateDraft(&p->draft);return;}
    if(cmd==CMD_RESET){memset(p->draft.points,0,sizeof p->draft.points);memset(p->draft.skills,0,sizeof p->draft.skills);return;}
    if(cmd>=1 && cmd<=STAT_COUNT){
        unsigned freeP=available(&p->draft);
        unsigned add=(amt>=9999)?freeP:min((unsigned)amt,freeP);
        p->draft.points[cmd-1]+=add;
        return;
    }
    if(cmd>=11 && cmd<=10+STAT_COUNT){
        unsigned cur=p->draft.points[cmd-11];
        unsigned sub=(amt>=9999)?cur:min((unsigned)amt,cur);
        p->draft.points[cmd-11]-=sub;
        return;
    }
    if(cmd>=20 && cmd<20+SKILL_COUNT){
        int i=cmd-20;
        if((i==1 && !p->draft.skills[0])||(i==3 && !p->draft.skills[2]))return;
        unsigned kFree=skillBudget(&p->draft)>skillUsed(&p->draft)?skillBudget(&p->draft)-skillUsed(&p->draft):0;
        unsigned room=(p->draft.skills[i]<SKILL_CAP)?(SKILL_CAP-p->draft.skills[i]):0;
        unsigned capAdd=min(kFree,room);
        unsigned add=(amt>=9999)?capAdd:min((unsigned)amt,capAdd);
        p->draft.skills[i]+=add;
        return;
    }
    if(cmd>=30 && cmd<30+SKILL_COUNT){
        int i=cmd-30;
        unsigned minKeep=((i==0 && p->draft.skills[1]>0)||(i==2 && p->draft.skills[3]>0))?1u:0u;
        unsigned canSub=(p->draft.skills[i]>minKeep)?(p->draft.skills[i]-minKeep):0u;
        unsigned sub=(amt>=9999)?canSub:min((unsigned)amt,canSub);
        p->draft.skills[i]-=sub;
        return;
    }
}
static void choose(Panel *p,int cmd){
    chooseStep(p,cmd,p->step>0?p->step:1);
}

static INT_PTR CALLBACK panelProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    Panel *p=(Panel*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        p=(Panel*)lp;SetWindowLongPtrW(h,DWLP_USER,lp);
        RECT r;GetWindowRect(GetWindow(h,GW_OWNER),&r);
        int x=(r.left+r.right-W)/2,y=(r.top+r.bottom-H)/2;
        MONITORINFO mi={sizeof mi};GetMonitorInfoW(MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST),&mi);
        x=max(mi.rcWork.left,min(x,mi.rcWork.right-W));y=max(mi.rcWork.top,min(y,mi.rcWork.bottom-H));
        SetWindowPos(h,HWND_TOP,x,y,W,H,SWP_NOACTIVATE);
        ClipCursor(NULL);p->mx=W/2;p->my=80;p->showMouse=1;
        SetCursor(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));SetFocus(h);return FALSE;
    }
    if(!p)return FALSE;
    int cmd=0,prevHover=p->hover;
    switch(msg){
        case WM_ERASEBKGND:return TRUE;
        case WM_SETCURSOR:SetCursor(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));return TRUE;
        case WM_PAINT:{
            PAINTSTRUCT ps;HDC dest=BeginPaint(h,&ps),d=CreateCompatibleDC(dest);
            HBITMAP surface=CreateCompatibleBitmap(dest,W,H);HGDIOBJ old=SelectObject(d,surface);
            render(d,p);BitBlt(dest,0,0,W,H,d,0,0,SRCCOPY);
            SelectObject(d,old);DeleteObject(surface);DeleteDC(d);EndPaint(h,&ps);return TRUE;
        }
        case WM_MOUSEMOVE:case WM_RBUTTONDOWN:case WM_LBUTTONDOWN:{
            p->mx=(short)LOWORD(lp);p->my=(short)HIWORD(lp);p->showMouse=1;
            p->hover=hitStatus(p->mx,p->my);
            if(msg==WM_LBUTTONDOWN)cmd=p->hover;
            else if(msg==WM_RBUTTONDOWN){if((p->hover>=1&&p->hover<=STAT_COUNT)||(p->hover>=20&&p->hover<20+SKILL_COUNT))cmd=10+p->hover;}
            else {TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t);if(p->hover==prevHover)return TRUE;}
            break;
        }
        case WM_MOUSEWHEEL:{
            POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
            ScreenToClient(h,&pt);
            int hh=hitStatus(pt.x,pt.y);
            if((hh>=1&&hh<=STAT_COUNT)||(hh>=20&&hh<20+SKILL_COUNT)){
                cmd=((short)HIWORD(wp)>0)?hh:(hh+10);
            }else return TRUE;
            break;
        }
        case WM_MOUSELEAVE:p->showMouse=0;p->hover=0;if(prevHover==0)return TRUE;break;
        case WM_COMMAND:cmd=LOWORD(wp)==IDOK?CMD_CONFIRM:CMD_CANCEL;break;
        case WM_CLOSE:cmd=CMD_CANCEL;break;
        case WM_KEYDOWN:case WM_SYSKEYDOWN:
            if(lp&(1L<<30))return TRUE;
            if(wp>='1'&&wp<='7')cmd=(int)wp-'0'+((GetKeyState(VK_SHIFT)&0x8000)?10:0);
            else if(wp==VK_RETURN)cmd=CMD_CONFIRM;
            else if(wp==VK_ESCAPE||wp=='P')cmd=CMD_CANCEL;
            else return FALSE;
            break;
        default:return FALSE;
    }
    if(cmd==CMD_CANCEL){EndDialog(h,0);return TRUE;}
    if(cmd==CMD_CONFIRM){if(commitPanel(p)){EndDialog(h,1);return TRUE;}p->failed=1;}
    else choose(p,cmd);
    InvalidateRect(h,NULL,FALSE);return TRUE;
}

static int fallbackWindow(Mod *m,HWND hwnd,UINT msg,WPARAM key,LPARAM lp){
    static int showing;
    if(!active||showing||(msg!=WM_KEYDOWN&&msg!=WM_SYSKEYDOWN)||key!='P'||(lp&(1L<<30)))return 0;
    Panel panel={0};
    AcquireSRWLockShared(&lock);panel.draft=panel.initial=state;ReleaseSRWLockShared(&lock);
    if(!panel.initial.player)return 0;
    showing=1;
    struct {DLGTEMPLATE dlg;WORD menu,cls,title;} spec={0};
    spec.dlg.style=WS_POPUP|DS_CENTER;spec.dlg.cx=240;spec.dlg.cy=240;
    POINT pos;RECT clip;BOOL hadClip=GetClipCursor(&clip),hadPos=GetCursorPos(&pos);
    HCURSOR prev=GetCursor();
    INT_PTR result=DialogBoxIndirectParamW(GetModuleHandleW(NULL),&spec.dlg,hwnd,panelProc,(LPARAM)&panel);
    if(hadPos)SetCursorPos(pos.x,pos.y);
    if(hadClip&&GetForegroundWindow()==hwnd)ClipCursor(&clip);
    SetCursor(prev);report("panel",result==-1?2:(unsigned)result);
    showing=0;return 1;
}

extern unsigned char paintOverlay(void *swap,const void *pixels,int w,int h,int hud,int dirty,int showCursor,int cx,int cy,float *outRect);
extern unsigned char paintSkillFx(void *swap,float r,float g,float b,float flashAlpha,float edgeAlpha,float burstProgress,float pulsePhase);

static void drawSkillFx(void *swap){
    if(retouch || !active || !combatFxDetail || inventoryCoversMap)return;
    float intensity=combatFxDetail==1?.42f:1.f;
    ULONGLONG now=GetTickCount64();
    ULONGLONG actStart=0,actUntil=0,lvUntil=0,novaUntil=0,zUntil=0;
    float fxR=1.f,fxG=0.29f,fxB=0.035f;
    unsigned cls=0;
    AcquireSRWLockShared(&lock);
    actStart=state.activeStartAt;
    novaUntil=state.novaFxUntil;
    zUntil=state.zFxUntil;
    actUntil=state.activeUntil;
    lvUntil=state.levelUntil;
    cls=state.cls;
    if(state.skillFxR>0.f || state.skillFxG>0.f || state.skillFxB>0.f){
        fxR=state.skillFxR; fxG=state.skillFxG; fxB=state.skillFxB;
    }
    ReleaseSRWLockShared(&lock);

    ULONGLONG burstUntil=novaUntil>zUntil?novaUntil:zUntil;
    if(now<burstUntil){
        float remaining=min(1.f,(float)(burstUntil-now)/550.f);
        paintSkillFx(swap,fxR,fxG,fxB,remaining*intensity,.48f*remaining*intensity,1.f-remaining,cls+1.f-remaining);
    }else if(now<actUntil){
        float r=1.0f,g=0.80f,b=0.25f;
        if(cls==CLS_WARRIOR){r=1.0f;g=0.38f;b=0.14f;}
        else if(cls==CLS_RANGER){r=0.22f;g=0.96f;b=0.56f;}
        else if(cls==CLS_MAGE){r=0.48f;g=0.62f;b=1.0f;}
        else if(cls==CLS_ROGUE){r=0.96f;g=0.22f;b=0.58f;}
        ULONGLONG elapsed=(now>=actStart)?(now-actStart):9999ULL;
        float burst=(elapsed<550ULL)?((float)elapsed/550.0f):1.0f;
        float flash=(elapsed<550ULL)?(1.0f-burst):0.0f;
        float remFrac=(float)(actUntil-now)/1200.0f;
        if(remFrac>1.0f)remFrac=1.0f;
        float edge=0.55f*remFrac;
        float phase=(float)(now%2000ULL)/2000.0f;
        paintSkillFx(swap,r,g,b,flash*intensity,edge*intensity,burst,cls+phase);
    }else if(now<lvUntil){
        ULONGLONG rem=lvUntil-now;
        if(rem>2300ULL){
            float burst=rem>=3000?0.f:(float)(3000ULL-rem)/700.0f;
            if(burst<0.0f)burst=0.0f; if(burst>1.0f)burst=1.0f;
            paintSkillFx(swap,1.0f,0.85f,0.24f,(1.0f-burst)*0.85f*intensity,0.35f*(1.0f-burst)*intensity,burst,5.f+burst);
        }
    }
}
#include "Journal.h"
static Panel ui;
static SRWLOCK panelLock=SRWLOCK_INIT;
static volatile LONG seenMouse,seenFrame,broken;
static float panelRect[5];

static void panelDims(int mode,int *pw,int *ph){
    if(mode==PANEL_QUESTS){*pw=QW;*ph=QH;}
    else if(mode==PANEL_FORGE){*pw=FW;*ph=FH;}
    else if(mode==PANEL_SETTINGS){*pw=SW;*ph=SH;}
    else if(mode==PANEL_WORLDS){*pw=WW;*ph=WH;}
    else{*pw=W;*ph=H;}
    if(mode!=PANEL_WORLDS){
        *pw+=ui.rail;
        if(!ui.rail)*ph+=NAV_FOOTER;
    }
}
static int panelHit(int mode,int x,int y){
    if(mode!=PANEL_WORLDS && ui.rail){
        if(x<ui.rail)return navHit(x,y);
        x-=ui.rail;
        if(y>=64 && y<90 && x<368)return 0;
    }
    if(mode==PANEL_JOURNAL){
        int tab=ui.rail?0:hitTabs(x,y);
        return tab?tab:journalHit(&ui,x,y);
    }
    if(mode==PANEL_QUESTS && ui.draft.npcQuestCount>3 && x>=316 && x<356){
        if(y>=136 && y<172)return CMD_JOB_PREV;
        if(y>=216 && y<252)return CMD_JOB_NEXT;
    }
    if(mode==PANEL_QUESTS && !ui.draft.npcOfferPending && y>=98 && y<132)return 0;
    if(mode==PANEL_QUESTS)return hitQuest(x,y);
    if(mode==PANEL_FORGE){
        int hit=hitForge(x,y);
        if(ui.legendPreview){
            // Confirmation must not overlap temper or spirit buttons on a double click.
            if(y>=414 && y<456 && x>=394 && x<566)return CMD_LEGEND_BUY;
            if(y>=414 && y<456 && x>=574 && x<746)return CMD_LEGEND_BACK;
            if(x>=378)return 0;
        }else if(forgeHand(ui.forgeIndex) && ui.draft.forge[ui.forgeIndex].legend.token &&
                 x>=18 && x<350 && y>=546 && y<580)return CMD_LEGEND_PREVIEW;
        return hit;
    }
    if(mode==PANEL_SETTINGS)return hitSettings(x,y);
    if(mode==PANEL_WORLDS)return hitWorldSelect(x,y,&ui.ws);
    if(mode==PANEL_STASH)return hitStash(x,y);
    if(mode==PANEL_ADVENTURE){
        if(ui.beast.session && !ui.beast.path && ui.beast.bond==BEAST_GOAL && y>=552 && y<586){
            if(x>=405 && x<566)return beastButton(ui.beastChoice,0);
            if(x>=578 && x<741)return beastButton(ui.beastChoice,1);
        }
        return hitAdventure(x,y);
    }
    return hitStatus(x,y);
}

static void command(int cmd){
    if(opened==PANEL_ADVENTURE && cmd>=CMD_BEAST_ATTACK && cmd<=CMD_BEAST_CANCEL){
        if(!ui.beast.session || ui.beast.path || ui.beast.bond!=BEAST_GOAL)return;
        if(cmd==CMD_BEAST_ATTACK || cmd==CMD_BEAST_GUARD)
            ui.beastChoice=cmd==CMD_BEAST_ATTACK?BEAST_ATTACK:BEAST_GUARD;
        else{
            if(cmd==CMD_BEAST_CONFIRM && ui.beastChoice)
                InterlockedCompareExchange64(&beastPending,((uint64_t)ui.beast.session<<32)|ui.beastChoice,0);
            ui.beastChoice=0;
        }
        return;
    }
    if(opened==PANEL_JOURNAL && cmd>=J_TAB){journalAction(&ui,cmd);return;}
    if(cmd==CMD_JOB_PREV || cmd==CMD_JOB_NEXT){
        ui.jobPage=cmd==CMD_JOB_NEXT && ui.draft.npcQuestCount>3;
        return;
    }
    if(cmd==CMD_CANCEL || cmd==CMD_QCLOSE || cmd==CMD_FCLOSE){opened=PANEL_NONE;return;}
    if(cmd==CMD_CFG_SAVE){
        if(commitSettings(&ui.cfg)){opened=PANEL_NONE;}
        else ui.failed=1;
        return;
    }
    if(cmd==CMD_CFG_OPEN_WORLDS){
        if(!retouch){
            opened=PANEL_NONE;
            InterlockedExchange(&g_wsPendingMidGameOpen,1);
        }
        return;
    }
    if((cmd>=CMD_CFG_REGION && cmd<=CMD_CFG_RESET) ||
       cmd==CMD_CFG_NATIVE_UI || cmd==CMD_CFG_DIFFICULTY || cmd==CMD_CFG_FLOAT_TEXT){
        applySettingsCmd(&ui.cfg,cmd);
        return;
    }
    if(cmd>=CMD_FORGE_BASE && cmd<CMD_FORGE_BASE+FORGE_SLOTS){
        ui.legendPreview=0;
        ui.forgeIndex=cmd-CMD_FORGE_BASE;
        return;
    }
    if(opened==PANEL_FORGE && cmd>=CMD_LEGEND_PREVIEW && cmd<=CMD_LEGEND_BACK){
        int slot=ui.forgeIndex;
        if(!forgeHand(slot))return;
        LegendView v=ui.draft.forge[slot].legend;
        if(cmd==CMD_LEGEND_PREVIEW){ui.legendPreview=v.token;return;}
        if(cmd==CMD_LEGEND_BUY && v.token && ui.legendPreview==v.token &&
           ui.draft.nearSmith && ui.draft.gold>=(int)v.price)
            InterlockedCompareExchange64(&legendPending,((uint64_t)v.token<<32)|slot,0);
        ui.legendPreview=0;
        return;
    }
    if((cmd==CMD_TEMPER || cmd==CMD_GUARD) && opened==PANEL_FORGE){
        int slot=ui.forgeIndex;
        if(forgeReady(&ui,cmd==CMD_GUARD))
            InterlockedCompareExchange(&pendingForgeSlot,slot+(cmd==CMD_GUARD?FORGE_SLOTS:0),-1);
        return;
    }
    if(cmd>=CMD_SPIRIT_FIRE && cmd<=CMD_SPIRIT_CLEAR && opened==PANEL_FORGE){
        int slot=ui.forgeIndex;
        if(forgeHand(slot) && ui.draft.forge[slot].present){
            int op=(cmd==CMD_SPIRIT_CLEAR)?9:(cmd-CMD_SPIRIT_FIRE+1);
            InterlockedExchange(&pendingSpiritCmd,(LONG)((slot<<8)|op));
        }
        return;
    }
    if(cmd==CMD_NQ_ACCEPT){
        AcquireSRWLockExclusive(&lock);
        nqAccept(&state);
        ui.draft=state;
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    if(cmd==CMD_NQ_DECLINE){
        AcquireSRWLockExclusive(&lock);
        nqDecline(&state);
        ui.draft=state;
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    if(cmd==CMD_QREROLL){
        AcquireSRWLockExclusive(&lock);
        for(int i=0;i<QUEST_COUNT;i++)state.quests[i].progress=0;
        saveQuests(&state);
        memcpy(ui.draft.quests,state.quests,sizeof state.quests);
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    if(cmd==CMD_STASH_PAGE_0){ui.stashPage=0;return;}
    if(cmd==CMD_STASH_PAGE_1){ui.stashPage=1;return;}
    if(cmd==CMD_BAG_PREV || cmd==CMD_BAG_NEXT){
        int page=ui.bagPage+(cmd==CMD_BAG_NEXT?1:-1);
        if(page>=0 && page<bagPageCount(ui.bagTotal)){
            ui.bagPage=page;
            ui.bagCount=0; // Ignore row clicks until the next page has been drawn.
        }
        return;
    }
    if(cmd>=CMD_STASH_WITHDRAW_BASE && cmd<CMD_STASH_WITHDRAW_BASE+STASH_PER_PAGE){
        int idx=(ui.stashPage?1:0)*STASH_PER_PAGE+(cmd-CMD_STASH_WITHDRAW_BASE);
        InterlockedExchange(&pendingP3Cmd,(LONG)(idx+1));
        return;
    }
    if(cmd>=CMD_STASH_DEPOSIT_BASE && cmd<CMD_STASH_DEPOSIT_BASE+8){
        int row=cmd-CMD_STASH_DEPOSIT_BASE;
        if(row>=0 && row<ui.bagCount){
            InterlockedExchange(&pendingP3Cmd,(LONG)(1000+ui.bagItems[row].slotIdx));
        }
        return;
    }
    if(cmd==CMD_RECIPE_SCAN){InterlockedExchange(&pendingP3Cmd,2001);return;}
    if(cmd==CMD_RECIPE_RESTORE){InterlockedExchange(&pendingP3Cmd,2002);return;}
    if(cmd>=CMD_ADV_UP_BASE && cmd<CMD_ADV_UP_BASE+ADV_COUNT){
        InterlockedExchange(&pendingP4Cmd,(LONG)(1+(cmd-CMD_ADV_UP_BASE)));
        return;
    }
    if(cmd>=CMD_TRAVEL_BUY_BASE && cmd<CMD_TRAVEL_BUY_BASE+TRAVEL_COUNT){
        InterlockedExchange(&pendingP4Cmd,(LONG)(11+(cmd-CMD_TRAVEL_BUY_BASE)));
        return;
    }
    if(cmd>=CMD_PET_SPEC_BASE && cmd<CMD_PET_SPEC_BASE+PET_SPEC_COUNT){
        InterlockedExchange(&pendingP4Cmd,(LONG)(21+(cmd-CMD_PET_SPEC_BASE)));
        return;
    }
    if(cmd==CMD_LANTERN_UPGRADE){InterlockedExchange(&pendingP4Cmd,31);return;}
    if(cmd==CMD_LANTERN_TOGGLE){InterlockedExchange(&pendingP4Cmd,32);return;}
    if(cmd==CMD_CONFIRM){
        if(commitPanel(&ui)){opened=PANEL_NONE;report("saved",1);}
        else ui.failed=1;
    }else choose(&ui,cmd);
}

// Called under panelLock. Keep fine wheel steps local to the hovered list.
static void scrollPanelList(int mode,int x,int y,int delta){
    x-=ui.rail;
    int list=0;
    if(mode==PANEL_QUESTS && x>=12 && x<356 && y>=136 && y<252)list=1;
    if(mode==PANEL_STASH && x>=12 && x<356 && y>=98 && y<548)list=2;
    if(mode==PANEL_STASH && x>=394 && x<752 && y>=232 && y<478)list=3;
    if(list!=ui.wheelList){ui.wheelRemainder=0;ui.wheelList=list;}
    if(!list)return;
    ui.wheelRemainder+=delta;
    while(abs(ui.wheelRemainder)>=WHEEL_DELTA){
        int up=ui.wheelRemainder>0;
        ui.wheelRemainder+=up?-WHEEL_DELTA:WHEEL_DELTA;
        if(list==1)command(up?CMD_JOB_PREV:CMD_JOB_NEXT);
        if(list==2)command(up?CMD_STASH_PAGE_0:CMD_STASH_PAGE_1);
        if(list==3)command(up?CMD_BAG_PREV:CMD_BAG_NEXT);
    }
}
#include "../PanelScale.h"
static int clientToPanel(HWND h,int cx,int cy,int pw,int ph,int *outPx,int *outPy){
    RECT rc;
    if(!h || !GetClientRect(h,&rc) || rc.right<=rc.left || rc.bottom<=rc.top)return 0;
    float cw=(float)(rc.right-rc.left), ch=(float)(rc.bottom-rc.top);
    float rSnap[5];
    AcquireSRWLockShared(&panelLock);
    memcpy(rSnap,panelRect,sizeof rSnap);
    ReleaseSRWLockShared(&panelLock);
    float px0=rSnap[0], py0=rSnap[1], sc=rSnap[2], bbW=rSnap[3], bbH=rSnap[4];
    if(sc<=0.0f || bbW<=0.0f || bbH<=0.0f){
        bbW=cw;bbH=ch;
        sc=panelScale(bbW,bbH,pw,ph,opened==PANEL_WORLDS);
        if(sc<=0.0f)return 0;
        px0=(opened==PANEL_WORLDS)?(float)(int)((bbW-pw*sc)/2.0f)
                                  :((bbW>=pw*sc+56.0f)?28.0f:(float)(int)((bbW-pw*sc)/2.0f));
        py0=(float)(int)((bbH-ph*sc)/2.0f);
    }
    float bx=cx*(bbW/cw), by=cy*(bbH/ch);
    int px=bx<px0?-1:(int)((bx-px0)/sc), py=by<py0?-1:(int)((by-py0)/sc);
    if(outPx)*outPx=px;
    if(outPy)*outPy=py;
    return (px>=0 && px<pw && py>=0 && py<ph);
}

// Symmetric 760x136 canvas: center 464px (x=148..612) matches native HP+MP width;
// right wing (x=622..758, y=82..134) docks the [Z][X][C] Action Bar directly beside MP.
enum { HUD_CX=148, HUD_CORE_W=464, HUD_W=760, HUD_H=136 };
#include "CooldownCue.h"
static void drawCooldownCue(HDC d,int x,int y,unsigned cue){
    if(!cue)return;
    if(cue==CUE_READY){
        // Two pixels around a 38px tile fit the 42px spacing.
        box(d,x-2,y-2,42,2,MINT);
        box(d,x-2,y+38,42,2,MINT);
        box(d,x-2,y,2,38,MINT);
        box(d,x+38,y,2,38,MINT);
        return;
    }
    for(unsigned j=0;j<3;j++)
        box(d,x+13*j,y+40,12,3,j<cue?GOLD:RGB(60,76,96));
}
static void drawLevelBar(void *swap){
    static HDC d;
    static unsigned *pixels;
    static unsigned lastLevel,lastFree,lastXP,lastAward,lastSpeed,lastPrize,lastEffect,lastLost,lastGained,lastCls,lastSpec,lastQ0,lastQ2,lastTrk,lastActKey,lastVKey,lastZKey,lastRune,lastSmith,lastRing,lastToastKind;
    static wchar_t lastToast[96];
    static int failed,failStreak,hasDrawn,retryWait;
    if(!active)return;
    if(failed){
        if(++retryWait<120)return;
        failed=0;failStreak=0;retryWait=0;hasDrawn=0;
    }
    if(owner && IsIconic(owner))return;
    AcquireSRWLockShared(&lock);
    unsigned level=state.player?state.level:0, freePoints=available(&state),xp=state.xp,cls=state.cls,spec=state.spec;
    unsigned rune=clampSkillRune(state.skillRune);
    unsigned speed=multiplier,prize=state.bonusLevels,smith=state.nearSmith,ring=state.zoneRing;
    unsigned npcFindKind=state.npcFindKind,npcFindClass=state.npcFindClass;
    int npcFindDist=state.npcFindDist,npcFindDir=state.npcFindDir;
    ULONGLONG now=GetTickCount64();
    unsigned award=now<state.until?state.award:0,lost=now<state.until?state.lost:0;
    unsigned gained=now<state.levelUntil?state.gained:0;
    unsigned qDoneBanner=(now<state.questUntil && state.questBanner)?1:0;
    unsigned effect=(award&&state.elite?1:0)|(award&&state.rare?2:0)|(gained?4+((now/200)%2)*4:0)|(qDoneBanner?16:0);
    unsigned q0p=state.quests[0].progress, q0t=state.quests[0].target;
    unsigned q2p=state.quests[2].progress, q2t=state.quests[2].target;
    unsigned trk=(unsigned)showTracker;
    wchar_t npcHud[96];
    npcHud[0]=0;
    if(state.npcOfferPending)swprintf(npcHud,96,L"[Y] รับเควส: %ls",state.npcOfferTitle);
    else if(state.npcQuestCount)swprintf(npcHud,96,L"[L] %ls",nqActiveTitle(&state));
    wchar_t npcFindHud[96];
    State findSnap;
    memset(&findSnap,0,sizeof findSnap);
    findSnap.npcFindKind=npcFindKind;findSnap.npcFindClass=npcFindClass;
    findSnap.npcFindDist=npcFindDist;findSnap.npcFindDir=npcFindDir;
    formatNpcFindHud(npcFindHud,96,&findSnap);
    if(huntHud && !retouch && huntSession.character[0]){
        uint64_t secs=(now-huntSession.start)/1000;
        swprintf(npcFindHud,96,L"%llu:%02llu • %u ตัว • %.0f XP/น.",secs/60,secs%60,huntSession.kills,huntRate(&huntSession,secs*1000));
    }
    if(lwAvailable() && lw.trial.kind && !lw.trial.end)
        swprintf(npcFindHud,96,L"เตรียมเวฟ %d",lw.trial.wave);
    else if(lwAvailable() && lw.trial.kind && now<lw.trial.end)
        swprintf(npcFindHud,96,L"%ls %d/%d • %llus",lwTarget(lw.trial),lw.trial.count,lwGoal(lw.trial),(lw.trial.end-now+999)/1000);
    unsigned sneakPct=(unsigned)(sneak.charge*100.f);
    if(sneakPct)swprintf(npcFindHud,96,L"ย่อง %u%% • %ls",sneakPct,sneakPct==100?L"พร้อมซุ่มโจมตี":L"กด G ค้าง");
    unsigned npcHudKey=state.npcOfferPending*100u+state.npcQuestCount*10u+state.npcQuestsDone;
    unsigned actState=0, actSec=0; // 0=locked, 1=ready, 2=active, 3=cooldown
    if(level>=ACTIVE_UNLOCK_LEVEL){
        if(now<state.activeUntil){actState=2;actSec=(unsigned)((state.activeUntil-now+999)/1000);}
        else if(now<state.activeReadyAt){actState=3;actSec=(unsigned)((state.activeReadyAt-now+999)/1000);}
        else actState=1;
    }
    unsigned vState=0, vSec=0;
    if(!retouch && level>=ACTIVE_UNLOCK_LEVEL){
        if(now<state.novaFxUntil){vState=2;vSec=0;}
        else if(now<state.novaReadyAt){vState=3;vSec=(unsigned)((state.novaReadyAt-now+999)/1000);}
        else vState=1;
    }
    unsigned zState=0, zSec=0;
    if(!retouch && level>=SKILL_Z_UNLOCK_LEVEL){
        if(now<state.zFxUntil){zState=2;zSec=0;}
        else if(now<state.zReadyAt){zState=3;zSec=(unsigned)((state.zReadyAt-now+999)/1000);}
        else zState=1;
    }
    int cues=showCooldownCue && !retouch;
    unsigned zCue=cues?cooldownCue(zState,now,state.zReadyAt):0;
    unsigned vCue=cues?cooldownCue(vState,now,state.novaReadyAt):0;
    unsigned actCue=cues?cooldownCue(actState,now,state.activeReadyAt):0;
    unsigned toastKind=(now<state.skillToastUntil)?state.skillToastKind:0;
    wchar_t toast[96];
    if(toastKind){wcsncpy(toast,state.skillToast,95);toast[95]=0;}
    else toast[0]=0;
    ReleaseSRWLockShared(&lock);
    if(!level)return;
    if(!d){
        BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),HUD_W,-HUD_H,1,32,BI_RGB};
        d=CreateCompatibleDC(NULL);
        HBITMAP surface=d?CreateDIBSection(d,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0):NULL;
        if(!surface){failed=1;report("HUD bitmap error",1);return;}
        SelectObject(d,surface);SetBkMode(d,TRANSPARENT);
    }
    unsigned q0Key=(q0p<<16)|q0t, q2Key=(q2p<<16)|q2t;
    unsigned actKey=(actCue<<24)|(actState<<16)|actSec;
    unsigned vKey=(vCue<<24)|(vState<<16)|vSec, zKey=(zCue<<24)|(zState<<16)|zSec;
    static unsigned lastNpcHudKey;
    static wchar_t lastNpcHud[96];
    static wchar_t lastNpcFindHud[96];
    static unsigned lastOrder;
    // Chat shares the bottom-right corner. Refresh even with idle cooldowns.
    static int lastTyping;
    int typing=chatActive!=0;
    int dirty=typing!=lastTyping || lastOrder!=skillOrder || !hasDrawn || level!=lastLevel||freePoints!=lastFree||xp!=lastXP||award!=lastAward||speed!=lastSpeed||prize!=lastPrize||effect!=lastEffect||lost!=lastLost||gained!=lastGained||cls!=lastCls||spec!=lastSpec||q0Key!=lastQ0||q2Key!=lastQ2||trk!=lastTrk||actKey!=lastActKey||vKey!=lastVKey||zKey!=lastZKey||rune!=lastRune||smith!=lastSmith||ring!=lastRing||toastKind!=lastToastKind||wcscmp(toast,lastToast)||npcHudKey!=lastNpcHudKey||wcscmp(npcHud,lastNpcHud)||wcscmp(npcFindHud,lastNpcFindHud);
    if(dirty){
        lastTyping=typing;
        lastOrder=skillOrder;
        unsigned total=needed(level);
        wchar_t buf[96], corner[16];
        box(d,0,0,HUD_W,HUD_H,VOID_BG);
        // Center 464px (x=148..612) matches HP+MP; leave center 84px (x=338..422) clear for [E].
        alphaFrame(d,HUD_CX,0,190,52,effect&4?GOLD:EDGE,CW_GLASS);
        alphaFrame(d,HUD_CX+274,0,190,52,EDGE,CW_GLASS);

        // Left box: Spec emblem + LV.X + Zone/Rune
        alphaTile(d,HUD_CX+8,7,38,specIconId(cls,spec),
                  (cls==CLS_WARRIOR)?RGB(222,108,52):(cls==CLS_RANGER)?RGB(58,184,102):(cls==CLS_MAGE)?RGB(64,152,238):RGB(196,64,118),
                  (cls==CLS_WARRIOR)?RGB(116,42,18):(cls==CLS_RANGER)?RGB(22,88,46):(cls==CLS_MAGE)?RGB(24,72,140):RGB(98,22,56),
                  effect&4,0,1,0,NULL,NULL);

        HGDIOBJ old=SelectObject(d,getFont(FONT_HUD16));
        swprintf(buf,96,L"LV.%u • %ls",level,specTitle(cls,spec));
        label(d,HUD_CX+53,5,130,20,buf,ALPHA_OR,DT_LEFT|DT_END_ELLIPSIS);
        SelectObject(d,getFont(FONT_TINY));
        if(mCfg.enableZones && !retouch){
            int underLvl=(level<zoneRecMin(ring));
            COLORREF zCol=underLvl?CORAL:(ring==0?MINT:ring<=2?GOLD:RGB(255,136,92));
            if(ring==0)swprintf(buf,96,L"%ls • รูน%ls",zoneTitle(ring),skillRuneName(rune));
            else swprintf(buf,96,L"%ls%ls R%u • x%.1f",underLvl?L"! ":L"",zoneTitle(ring),ring,zoneExpPct(ring)/100.0);
            label(d,HUD_CX+53,26,130,20,buf,zCol,DT_LEFT|DT_END_ELLIPSIS);
        }else{
            swprintf(buf,96,L"รูน%ls • [%lc][%lc][%lc]",skillRuneName(rune),modernKey(0),modernKey(1),modernKey(2));
            label(d,HUD_CX+53,26,130,20,buf,CYAN,DT_LEFT|DT_END_ELLIPSIS);
        }

        // Alpha White-Bordered EXP Bar (exact 464px width aligned with HP + MP!)
        int bx=HUD_CX, by=54, bw=HUD_CORE_W, bh=24;
        box(d,bx,by,bw,bh,INK);
        box(d,bx+1,by+1,bw-2,bh-2,EDGE);
        box(d,bx+2,by+2,bw-4,bh-4,RGB(12,18,26));
        int barW=bw-4;
        int filled=level>=MAX_LEVEL?barW:(int)((uint64_t)barW*xp/total);
        if(filled>0){
            vGrad(d,bx+2,by+2,filled,bh-4,RGB(98,202,255),RGB(28,112,208));
            box(d,bx+2,by+2,filled,2,RGB(184,238,255));
        }
        SelectObject(d,getFont(FONT_TINY));
        if(level>=MAX_LEVEL)swprintf(buf,96,L"MAX LEVEL (%u)",MAX_LEVEL);
        else swprintf(buf,96,L"EXP %u / %u",xp,total);
        label(d,bx,by-1,bw,bh+1,buf,WHITE,DT_CENTER|DT_END_ELLIPSIS);

        swprintf(buf,96,L"[F7] x%u",speed);
        label(d,bx+12,by,110,bh,buf,WHITE,DT_LEFT);
        if(award&&prize)swprintf(buf,96,L"+%u EXP +%u LV",award,prize);
        else if(award)swprintf(buf,96,L"+%u EXP",award);
        else if(freePoints)swprintf(buf,96,L"[P] %u แต้ม",freePoints);
        else swprintf(buf,96,L"[P] รูน%ls",skillRuneName(rune));
        label(d,bx+bw-146,by,134,bh,buf,(award||freePoints)?MINT:CYAN,DT_RIGHT);

        // Right glass box (x=HUD_CX+274..HUD_CX+464): Quest / NPC / Toast / Blacksmith
        if(npcHud[0]){
            label(d,HUD_CX+282,5,174,20,npcHud,GOLD,DT_LEFT|DT_END_ELLIPSIS);
        }else if(trk){
            swprintf(buf,96,L"[L] มอน %u/%u • บอส %u/%u",q0p,q0t,q2p,q2t);
            label(d,HUD_CX+282,5,174,20,buf,CYAN,DT_LEFT|DT_END_ELLIPSIS);
        }else{
            const wchar_t *uName=activeSpecSkillName(cls,spec);
            if(actState==2)swprintf(buf,96,L"★ %ls ทำงาน (%u วิ)",uName,actSec);
            else if(actState==3)swprintf(buf,96,L"คูลดาวน์ %ls (%u วิ)",uName,actSec);
            else if(actState==1)swprintf(buf,96,L"[%lc] %ls พร้อมใช้งาน!",modernKey(2),uName);
            else swprintf(buf,96,L"%ls ปลดล็อกที่ Lv.%u",uName,ACTIVE_UNLOCK_LEVEL);
            label(d,HUD_CX+282,5,174,20,buf,actState==2?GOLD:actState==1?MINT:MUTE,DT_LEFT|DT_END_ELLIPSIS);
        }

        if(toastKind){
            COLORREF tcol=(toastKind==3)?CORAL:(toastKind==2)?CYAN:GOLD;
            alphaFrame(d,HUD_CX+280,25,178,22,tcol,CW_GLASS);
            SelectObject(d,getFont(FONT_TINY));
            label(d,HUD_CX+282,26,174,20,toast,tcol,DT_CENTER|DT_END_ELLIPSIS);
        }else if(effect||lost){
            alphaFrame(d,HUD_CX+280,25,178,22,lost?CORAL:GOLD,CW_GLASS);
            SelectObject(d,getFont(FONT_TINY));
            if(lost)swprintf(buf,96,L"เสีย %u EXP",lost);
            else if(effect&16)wcscpy(buf,L"เควสสำเร็จ! รับรางวัลแล้ว");
            else{
                wchar_t up[28]={0};
                if(gained)swprintf(up,28,L"LEVEL UP +%u  ",gained);
                swprintf(buf,96,L"%ls%ls%ls",up,(effect&1)?L"ELITE  ":L"",(effect&2)?L"อัญมณี +1":L"");
            }
            label(d,HUD_CX+282,26,174,20,buf,lost?CORAL:effect&8?MINT:GOLD,DT_CENTER|DT_END_ELLIPSIS);
        }else if(smith){
            alphaFrame(d,HUD_CX+280,25,178,22,GOLD,CW_GLASS);
            SelectObject(d,getFont(FONT_TINY));
            swprintf(buf,96,L"[U] ตีบวก • %ls",smithNpcTitle(smith));
            label(d,HUD_CX+282,26,174,20,buf,GOLD,DT_CENTER|DT_END_ELLIPSIS);
        }else if(npcFindHud[0]){
            alphaFrame(d,HUD_CX+280,25,178,22,CYAN,CW_GLASS);
            SelectObject(d,getFont(FONT_TINY));
            if(sneakPct)box(d,HUD_CX+282,44,(int)(174*sneakPct/100),2,sneakPct==100?GOLD:CYAN);
            label(d,HUD_CX+282,26,174,20,npcFindHud,CYAN,DT_CENTER|DT_END_ELLIPSIS);
        }

        if(!typing){
            // 3-Slot Action Bar Dock directly beside the native MP bar (x=622..758, y=82..134)
            int sx=HUD_CX+HUD_CORE_W+10, sy=82;
            alphaFrame(d,sx,sy,136,52,EDGE,CW_GLASS);
            int zIcon=(cls==CLS_WARRIOR)?(spec?IC_SHIELD:IC_SWORD):(cls==CLS_RANGER)?IC_AGILITY:(cls==CLS_MAGE)?(spec?IC_WARD:IC_ORB):IC_CRIT;
            if(zState==0)wcscpy(corner,L"5");
            else if(zState==1 || zState==2)swprintf(corner,16,L"%lc",modernKey(0));
            else swprintf(corner,16,L"%u",zSec);
            COLORREF zTop=(zState==2)?RGB(238,176,42):(zState==1)?RGB(46,158,214):RGB(54,64,78);
            COLORREF zBot=(zState==2)?RGB(132,78,14):(zState==1)?RGB(20,76,126):RGB(28,34,44);
            alphaTile(d,sx+7,sy+7,38,zIcon,zTop,zBot,zState==2,zState==0||zState==3,zState==1,0,corner,NULL);

            if(vState==0)wcscpy(corner,L"10");
            else if(vState==1 || vState==2)swprintf(corner,16,L"%lc",modernKey(1));
            else swprintf(corner,16,L"%u",vSec);
            COLORREF vTop=(vState==2)?RGB(246,188,52):(vState==1)?((cls==CLS_MAGE&&!spec)?RGB(228,88,44):(cls==CLS_RANGER)?RGB(52,182,102):(cls==CLS_ROGUE)?RGB(198,58,118):RGB(222,116,46)):RGB(54,64,78);
            COLORREF vBot=(vState==2)?RGB(138,84,16):(vState==1)?((cls==CLS_MAGE&&!spec)?RGB(120,34,14):(cls==CLS_RANGER)?RGB(20,92,48):(cls==CLS_ROGUE)?RGB(102,22,58):RGB(116,48,16)):RGB(28,34,44);
            alphaTile(d,sx+49,sy+7,38,specIconId(cls,spec),vTop,vBot,vState==2,vState==0||vState==3,vState==1,0,corner,vState==1?skillRuneBadge(rune):NULL);

            if(actState==0)wcscpy(corner,L"10");
            else if(actState==1)swprintf(corner,16,L"%lc",modernKey(2));
            else swprintf(corner,16,L"%u",actSec);
            COLORREF uTop=(actState==2)?RGB(238,176,42):(actState==1)?RGB(162,72,234):RGB(54,64,78);
            COLORREF uBot=(actState==2)?RGB(132,78,14):(actState==1)?RGB(76,24,132):RGB(28,34,44);
            alphaTile(d,sx+91,sy+7,38,IC_ULT,uTop,uBot,actState==2,actState==0||actState==3,actState==1,0,corner,NULL);
            drawCooldownCue(d,sx+7,sy+7,zCue);
            drawCooldownCue(d,sx+49,sy+7,vCue);
            drawCooldownCue(d,sx+91,sy+7,actCue);
        }

        SelectObject(d,old);GdiFlush();
        for(int i=0;i<HUD_W*HUD_H;i++)pixels[i]=resolveAlphaPixel(pixels[i]&0xffffff);
        lastLevel=level;lastFree=freePoints;lastXP=xp;lastAward=award;lastSpeed=speed;lastPrize=prize;lastEffect=effect;lastLost=lost;lastGained=gained;lastCls=cls;lastSpec=spec;lastQ0=q0Key;lastQ2=q2Key;lastTrk=trk;lastActKey=actKey;lastVKey=vKey;lastZKey=zKey;lastRune=rune;lastSmith=smith;lastRing=ring;lastToastKind=toastKind;wcsncpy(lastToast,toast,95);lastToast[95]=0;
        lastNpcHudKey=npcHudKey;wcsncpy(lastNpcHud,npcHud,95);lastNpcHud[95]=0;
        wcsncpy(lastNpcFindHud,npcFindHud,95);lastNpcFindHud[95]=0;
        hasDrawn=1;
    }
    if(!paintOverlay(swap,pixels,HUD_W,HUD_H,2,dirty,0,0,0,NULL)){
        if(++failStreak>=60){failed=1;retryWait=0;report("HUD draw error",failStreak);}
    }else{
        static int hudOnce;
        if(!hudOnce){
            hudOnce=1;
            report("HUD overlay drawn",level);
            if(pixels)report("HUD pixel sample",(pixels[20*HUD_W+HUD_CX+20]>>24)&0xFFu);
        }
        failStreak=0;
    }
}

enum { BOSS_W=468, BOSS_H=114 };
static void renderBossOverlay(HDC d,const RadarState *r,unsigned pulse){
    HGDIOBJ old=SelectObject(d,getFont(FONT_HUD16));
    SetBkMode(d,TRANSPARENT);
    box(d,0,0,BOSS_W,BOSS_H,VOID_BG);
    wchar_t buf[160], nameW[48];
    int yOff=0;

    if(r->hasBoss){
        int enraged=r->bossEnraged;
        COLORREF border=enraged?((pulse&1)?CORAL:GOLD):GOLD;
        alphaFrame(d,0,0,BOSS_W,68,border,CW_GLASS);
        vGrad(d,6,6,BOSS_W-12,28,enraged?RGB(58,18,24):RGB(26,38,62),RGB(14,18,30));
        alphaTile(d,10,12,44,IC_CROWN,
                  enraged?RGB(246,72,56):RGB(234,174,42),
                  enraged?RGB(132,20,18):RGB(128,82,16),
                  enraged&&(pulse&1),0,0,0,enraged?L"P2":NULL,NULL);

        const wchar_t *kind=(r->bossFlags&NAMED_BOSS)?L"บอสตำนาน":(r->bossFlags&MINI_BOSS)?L"มินิบอส":L"บอสประจำเขต";
        if(r->castleBoss)wcscpy(buf,L"ผู้คุมระฆัง • คำสาปปราสาทร้าง");
        else if(r->bossName[0]){
            int n=MultiByteToWideChar(CP_UTF8,0,r->bossName,-1,nameW,47);
            if(n>0)swprintf(buf,160,L"%ls • %ls",kind,nameW);
            else wcscpy(buf,kind);
        }else{
            wcscpy(buf,kind);
        }
        SelectObject(d,getFont(FONT_HUD16));
        label(d,60,9,240,22,buf,enraged?CORAL:GOLD,DT_LEFT);

        SelectObject(d,getFont(FONT_TINY));
        if(enraged){
            swprintf(buf,160,L"★ คลั่ง PHASE 2! (%d บล็อก %ls)",r->bossDist,compassShort(r->bossDir));
            label(d,294,10,162,20,buf,(pulse&1)?GOLD:CORAL,DT_RIGHT);
        }else{
            swprintf(buf,160,L"ห่าง %d บล็อก • ทิศ %ls",r->bossDist,compassShort(r->bossDir));
            label(d,294,10,162,20,buf,CYAN,DT_RIGHT);
        }

        // Boss HP Bar with Phase 2 threshold tick
        int bx=60, by=37, bw=BOSS_W-72, bh=20;
        box(d,bx,by,bw,bh,INK);
        box(d,bx+1,by+1,bw-2,bh-2,enraged?CORAL:EDGE);
        box(d,bx+2,by+2,bw-4,bh-4,RGB(24,10,14));
        float maxH=(r->bossMaxHP>1.0f)?r->bossMaxHP:1.0f;
        float curH=(r->bossHP>0.0f)?min(r->bossHP,maxH):0.0f;
        int innerW=bw-4;
        int fill=(int)((double)innerW*curH/maxH);
        if(fill>0){
            vGrad(d,bx+2,by+2,fill,bh-4,
                  enraged?RGB(255,108,38):RGB(236,52,64),
                  enraged?RGB(178,24,18):RGB(134,18,26));
            box(d,bx+2,by+2,fill,2,enraged?RGB(255,214,132):RGB(255,152,156));
        }
        if(mCfg.enableBossEnrage && mCfg.bossEnrageHpPct>5 && mCfg.bossEnrageHpPct<95){
            int tx=bx+2+(int)((uint64_t)innerW*mCfg.bossEnrageHpPct/100u);
            box(d,tx,by+2,2,bh-4,GOLD);
        }
        unsigned pct=(unsigned)((double)curH*100.0/maxH+0.5);
        if(pct==0 && curH>0.0f)pct=1;
        SelectObject(d,getFont(FONT_TINY));
        swprintf(buf,160,L"HP %u / %u  (%u%%)",(unsigned)curH,(unsigned)maxH,pct);
        label(d,bx,by-1,bw,bh+1,buf,WHITE,DT_CENTER);
        yOff=74;
    }

    if(r->hasMythic){
        int mh=r->hasBoss?38:52;
        COLORREF mBorder=(pulse&1)?GOLD:RGB(255,132,52);
        alphaFrame(d,0,yOff,BOSS_W,mh,mBorder,CW_GLASS);
        if(r->hasBoss){
            SelectObject(d,getFont(FONT_SMALL));
            swprintf(buf,160,L"★ เรดาร์ Mythic! ห่าง %d บล็อก • ทิศ %ls",r->mythicDist,compassLabelTh(r->mythicDir));
            label(d,12,yOff+4,BOSS_W-24,30,buf,RGB(255,186,74),DT_CENTER);
        }else{
            alphaTile(d,10,yOff+8,36,IC_ULT,RGB(246,124,38),RGB(142,44,14),(pulse&1),0,0,0,L"★",NULL);
            SelectObject(d,getFont(FONT_SMALL));
            label(d,54,yOff+7,BOSS_W-66,20,L"เรดาร์ศัตรูระดับตำนาน (MYTHIC) อยู่ใกล้คุณ!",GOLD,DT_LEFT);
            SelectObject(d,getFont(FONT_TINY));
            swprintf(buf,160,L"ห่าง %d บล็อก • ทิศ %ls • EXP x%.1f • +%u ทอง",
                     r->mythicDist,compassLabelTh(r->mythicDir),mCfg.mythicExpPct/100.0,mCfg.mythicGoldBonus);
            label(d,54,yOff+27,BOSS_W-66,18,buf,CYAN,DT_LEFT);
        }
    }
    SelectObject(d,old);
}

static void drawBossBar(void *swap){
    static HDC d;
    static unsigned *pixels;
    static int failed,failStreak,hasDrawn;
    static RadarState lastR;
    static unsigned lastPulse;
    if(failed||!active)return;
    if(owner && IsIconic(owner))return;
    AcquireSRWLockShared(&lock);
    RadarState r=state.radar;
    r.castleBoss=state.castle==5;
    ReleaseSRWLockShared(&lock);
    if(!r.hasBoss && !r.hasMythic){InterlockedExchange(&g_bossBarShown,0);return;}
    InterlockedExchange(&g_bossBarShown,1);

    if(!d){
        BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),BOSS_W,-BOSS_H,1,32,BI_RGB};
        d=CreateCompatibleDC(NULL);
        HBITMAP surface=d?CreateDIBSection(d,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0):NULL;
        if(!surface){failed=1;report("BossBar bitmap error",1);return;}
        SelectObject(d,surface);SetBkMode(d,TRANSPARENT);
    }
    unsigned pulse=(r.bossEnraged || r.hasMythic)?(unsigned)((GetTickCount64()/350)&1):0u;
     int dirty=!hasDrawn || pulse!=lastPulse || memcmp(&lastR,&r,sizeof r)!=0;
    if(dirty){
        renderBossOverlay(d,&r,pulse);
        GdiFlush();
        for(int i=0;i<BOSS_W*BOSS_H;i++)pixels[i]=resolveAlphaPixel(pixels[i]&0xffffff);
        lastR=r;lastPulse=pulse;hasDrawn=1;
    }
    if(!paintOverlay(swap,pixels,BOSS_W,BOSS_H,4,dirty,0,0,0,NULL)){
        if(++failStreak>=60){failed=1;report("BossBar draw error",failStreak);}
    }else failStreak=0;
}

static volatile LONG g_wsPendingAction;
