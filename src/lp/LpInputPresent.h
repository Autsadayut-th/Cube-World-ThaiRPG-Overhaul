#pragma once
#include "../MiniMapDraw.h"
#include "Borderless.h"
static BorderlessState borderless;
static void drawSprintDust(void *swap){
    if(retouch || inventoryCoversMap || chatActive || !TryAcquireSRWLockShared(&lock))return;
    FootDust copy=state.sprint.dust;
    ReleaseSRWLockShared(&lock);
    uint64_t now=GetTickCount64();
    if(!copy.count || now-copy.time[(copy.count-1)%4]>=310)return;
    static uint32_t pixels[DUST_W*DUST_H];
    memset(pixels,0,sizeof pixels);
    if(dustPixels(&copy,now,pixels)){
        int drawn=paintOverlay(swap,pixels,DUST_W,DUST_H,7,1,0,0,0,NULL);
        static int logged;
        if(!logged){report("Sprint foot dust drawn",drawn);logged=1;}
    }
}
static void drawPanelSurface(HDC d,Panel *p,int height){
    int saved=SaveDC(d);
    int prevNative=g_uiRenderNative, prevMode=g_uiRenderMode, prevHover=g_uiRenderHover, prevPressed=g_uiRenderPressed, prevPlasma=g_uiPlasmaBacked;
    g_uiRenderNative=(p->mode==PANEL_SETTINGS)?p->cfg.nativeUi:nativeUi;
    g_uiRenderMode=p->mode;
    g_uiRenderHover=p->hover;
    g_uiRenderPressed=p->pressed;
    g_uiPlasmaBacked=(g_uiRenderNative && p->mode==PANEL_STATUS && g_plasmaHostActive!=0)?1:0;
    // A fresh GDI memory DC draws opaque text unless the whole pass opts out.
    SetBkMode(d,TRANSPARENT);
    int rail=p->mode==PANEL_WORLDS?0:p->rail;
    SetViewportOrgEx(d,rail,0,NULL);
    switch(p->mode){
        case PANEL_QUESTS:renderQuests(d,p);break;
        case PANEL_FORGE:renderForge(d,p);break;
        case PANEL_SETTINGS:renderSettings(d,p);break;
        case PANEL_WORLDS:renderWorldSelect(d,p);break;
        case PANEL_STASH:renderStash(d,p);break;
        case PANEL_ADVENTURE:renderAdventure(d,p);break;
        case PANEL_JOURNAL:renderJournal(d,p);break;
        default:render(d,p);break;
    }
    SetViewportOrgEx(d,0,0,NULL);
    if(rail)drawNavigation(d,p,height);
    else if(p->mode!=PANEL_WORLDS){
        int top=height-NAV_FOOTER;
        box(d,0,top,W,NAV_FOOTER,VOID_BG);
        insetTray(d,0,top+2,W,NAV_FOOTER-2,EDGE);
        SelectObject(d,getFont(FONT_SMALL));
        label(d,12,top+4,W-24,22,panelHint(p,p->mode),CYAN,DT_LEFT|DT_END_ELLIPSIS);
    }
    g_uiRenderNative=prevNative;
    g_uiRenderMode=prevMode;
    g_uiRenderHover=prevHover;
    g_uiRenderPressed=prevPressed;
    g_uiPlasmaBacked=prevPlasma;
    if(saved)RestoreDC(d,saved);
}
static void drawTitleBadge(void *swap){
    if(broken || !nativeUi || inWorld || opened!=PANEL_NONE || !g_titleScreenVisible)return;
    static HDC td;static HBITMAP tbmp;static unsigned *tpix;static int drawnOnce;
    if(!td){
        td=CreateCompatibleDC(NULL);BITMAPINFO bi={0};
        bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),TITLE_BADGE_W,-TITLE_BADGE_H,1,32,BI_RGB};
        tbmp=td?CreateDIBSection(td,&bi,DIB_RGB_COLORS,(void**)&tpix,NULL,0):NULL;
        if(!tbmp||!td){if(td){DeleteDC(td);td=NULL;}return;}
        SelectObject(td,tbmp);drawnOnce=0;
    }
    int dirty=!drawnOnce;
    if(dirty){
        drawTitleBadgeSurface(td,TITLE_BADGE_W,TITLE_BADGE_H);
        GdiFlush();
        for(int i=0;i<TITLE_BADGE_W*TITLE_BADGE_H;i++)tpix[i]=resolveAlphaPixel(tpix[i]&0xffffff);
        drawnOnce=1;
    }
    paintOverlay(swap,tpix,TITLE_BADGE_W,TITLE_BADGE_H,8,dirty,0,0,0,NULL);
}
#include <psapi.h>
static int perfEnabled;
static ULONGLONG perfStart,perfLast;
static unsigned perfFrames;
static unsigned perfSample(ULONGLONG now){
    if(!perfFrames || now-perfLast>2000){
        perfStart=perfLast=now;perfFrames=1;return 0;
    }
    perfLast=now;
    if(now-perfStart<5000){perfFrames++;return 0;}
    unsigned fps10=(unsigned)(perfFrames*10000ULL/(now-perfStart));
    perfStart=now;perfFrames=1;
    return fps10;
}
static void perfTick(void){
    unsigned fps10=perfSample(GetTickCount64());
    if(!fps10)return;
    PROCESS_MEMORY_COUNTERS_EX pm={0};
    if(!GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&pm,sizeof pm))return;
    FILE *out=_wfopen(diagnostic,L"ab");
    if(out){
        fprintf(out,THAIRPG_LOG_PREFIX "perf fps=%u.%u workingMiB=%llu privateMiB=%llu panel=%d\n",
            fps10/10,fps10%10,(unsigned long long)(pm.WorkingSetSize>>20),
            (unsigned long long)(pm.PrivateUsage>>20),(int)opened);
        fclose(out);
    }
}

#include "FloatDraw.h"
static void present(Mod *m,void *swap,UINT sync,UINT flags){
    if(!InterlockedExchange(&seenFrame,1))report("Direct3D present",1);
    if(perfEnabled){
        if(inWorld && (!owner || !IsIconic(owner)))perfTick();
        else perfFrames=0;
    }
    if(!inWorld && opened!=PANEL_WORLDS){
        if(owner && IsIconic(owner))return;
        if(opened==PANEL_NONE)drawTitleBadge(swap);
        return;
    }
    if(owner && IsIconic(owner))return;
    int curMode=(int)opened;
    if(!inWorld)InterlockedExchange64(&wildMovie,0);
    if((curMode==PANEL_NONE || curMode==PANEL_QUESTS || curMode==PANEL_FORGE) && showWildMovie(swap))return;
    if(curMode==PANEL_NONE){drawSprintDust(swap);drawSkillFx(swap);drawFloatingText(swap);drawLevelBar(swap);drawBossBar(swap);if(!inventoryCoversMap){drawCompassBar(swap);drawMiniFrame(swap);}return;}
    if(broken)return;

    int pw=W,ph=H;
    int rail=panelRail(owner,curMode);
    AcquireSRWLockExclusive(&panelLock);
    if(opened==curMode && ui.rail!=rail){ui.rail=rail;panelRect[2]=0;}
    panelDims(curMode,&pw,&ph);
    ReleaseSRWLockExclusive(&panelLock);
    POINT pt;
    int insidePanel=0, px=0, py=0;
    int focused=(!owner || GetForegroundWindow()==owner);
    if(focused && owner && GetCursorPos(&pt) && ScreenToClient(owner,&pt)){
        insidePanel=clientToPanel(owner,pt.x,pt.y,pw,ph,&px,&py);
    }

    AcquireSRWLockExclusive(&panelLock);
    curMode=(int)opened;
    if(curMode==PANEL_NONE || (curMode!=PANEL_WORLDS && !focused)){
        if(curMode!=PANEL_NONE){ui.pressed=0;opened=PANEL_NONE;InterlockedExchange(&needCursorRestore,1);}
        ReleaseSRWLockExclusive(&panelLock);
        return;
    }
    panelDims(curMode,&pw,&ph);
    if(curMode==PANEL_QUESTS || curMode==PANEL_FORGE || curMode==PANEL_SETTINGS || curMode==PANEL_STASH || curMode==PANEL_ADVENTURE || curMode==PANEL_JOURNAL){
        AcquireSRWLockShared(&lock);
        if(curMode==PANEL_JOURNAL){
            ui.draft=state;
            if(ui.journal.page==5)ui.journal.guild=lwView(GetTickCount64());
            if(ui.journal.page==4 && ui.journal.contractsReady)ui.journal.contracts=contractBook;
            if(ui.journal.job>=(int)state.npcQuestCount)ui.journal.job=0;
            if(ui.journal.page==2){
                ui.journal.hunt=huntSession;ui.journal.hud=huntHud;
                ui.journal.seconds=huntSession.character[0]?(GetTickCount64()-huntSession.start)/1000:0;
            }
        }
        memcpy(ui.draft.quests,state.quests,sizeof state.quests);
        memcpy(ui.draft.forge,state.forge,sizeof state.forge);
        if(curMode==PANEL_FORGE && ui.legendPreview!=state.forge[ui.forgeIndex].legend.token)
            ui.legendPreview=0;
        ui.draft.stats=state.stats;
        ui.draft.zoneRing=state.zoneRing;
        ui.draft.questsDone=state.questsDone;
        ui.draft.castle=state.castle;
        ui.draft.jobProgress=state.jobProgress;
        ui.draft.wildQuest=state.wildQuest;
        ui.draft.npcOfferPending=state.npcOfferPending;ui.draft.npcOfferType=state.npcOfferType;
        ui.draft.npcQuestCount=state.npcQuestCount;ui.draft.npcQuestsDone=state.npcQuestsDone;
        if(ui.draft.npcQuestCount<=3)ui.jobPage=0;
        memcpy(ui.draft.npcQuestType,state.npcQuestType,sizeof state.npcQuestType);
        memcpy(ui.draft.npcQuestStatus,state.npcQuestStatus,sizeof state.npcQuestStatus);
        memcpy(ui.draft.npcOfferTitle,state.npcOfferTitle,sizeof state.npcOfferTitle);
        memcpy(ui.draft.npcQuestTitle,state.npcQuestTitle,sizeof state.npcQuestTitle);
        ui.draft.stones=state.stones;
        ui.draft.gold=state.gold;
        ui.draft.gems=state.gems;
        ui.draft.nearSmith=state.nearSmith;
        ui.draft.worldSeed=state.worldSeed;
        ui.draft.curBiome=state.curBiome;
        ui.draft.setBonus=state.setBonus;
        ui.draft.p4=state.p4;
        ui.draft.stashCount=state.stashCount;
        ui.draft.recipeCount=state.recipeCount;
        ui.draft.hasPetActive=state.hasPetActive;
        if(curMode==PANEL_ADVENTURE){
            BeastView v=beastLive() || beast.view.blocked?beast.view:(BeastView){0};
            if(v.session!=ui.beast.session || v.path || v.blocked)ui.beastChoice=0;
            ui.beast=v;
        }
        BYTE *pp=(BYTE*)state.player;
        ReleaseSRWLockShared(&lock);
        if(curMode==PANEL_STASH)refreshBagPage(&ui,pp);
    }else if(curMode==PANEL_WORLDS){
        ULONGLONG now=GetTickCount64();
        ui.ws.caretOn=(ui.ws.createMode && ui.ws.focusField)?(int)((now/480ULL)&1ULL):0;
        if(ui.ws.deleteConfirmIdx>=0 && now>ui.ws.deleteConfirmUntil){
            ui.ws.deleteConfirmIdx=-1;
        }
    }
    if(owner && focused){
        if(!(GetAsyncKeyState(VK_LBUTTON)&0x8000))ui.pressed=0;
        if(insidePanel){ui.mx=px;ui.my=py;ui.hover=panelHit(curMode,px,py);ui.showMouse=1;}
        else{ui.hover=0;ui.pressed=0;ui.showMouse=0;}
    }else if(!focused){
        ui.hover=0;ui.pressed=0;ui.showMouse=0;
    }
    Panel copy=ui;
    ReleaseSRWLockExclusive(&panelLock);

    static HDC d;static HBITMAP curBmp;static unsigned *pixels;static int curW,curH;
    static VisualKey lastVis;static int hasPanelVis,panelFailStreak;
    if(!d || curW!=pw || curH!=ph){
        if(d){DeleteDC(d);d=NULL;}
        if(curBmp){DeleteObject(curBmp);curBmp=NULL;}
        d=CreateCompatibleDC(NULL);BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),pw,-ph,1,32,BI_RGB};
        curBmp=d?CreateDIBSection(d,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0):NULL;
        if(!curBmp||!d){broken=1;opened=PANEL_NONE;InterlockedExchange(&needCursorRestore,1);return;}
        SelectObject(d,curBmp);
        curW=pw;curH=ph;hasPanelVis=0;panelRect[2]=0.0f;
    }

    VisualKey vis=makeVisualKey(&copy);
    int dirty=!hasPanelVis || memcmp(&lastVis,&vis,sizeof vis)!=0;
    if(dirty){
        drawPanelSurface(d,&copy,ph);
        GdiFlush();
        for(int i=0;i<pw*ph;i++)pixels[i]=resolveAlphaPixel(pixels[i]&0xffffff);
        lastVis=vis;hasPanelVis=1;
    }

    CURSORINFO ci={sizeof ci};
    int osCursorShown=(GetCursorInfo(&ci) && (ci.flags&CURSOR_SHOWING));
    int drawPixelCursor=(!osCursorShown && copy.showMouse);
    float rectOut[5]={0};
    int hudMode=(curMode==PANEL_WORLDS)?-1:0;
    if(!paintOverlay(swap,pixels,pw,ph,hudMode,dirty,drawPixelCursor,min(copy.mx,pw-20),min(copy.my,ph-28),rectOut)){
        if(++panelFailStreak>=10){
            broken=1;
            report("Direct3D error",panelFailStreak);
            if(curMode==PANEL_WORLDS)InterlockedExchange(&g_wsPendingAction,WS_ACT_BACK);
            else{ opened=PANEL_NONE; InterlockedExchange(&needCursorRestore,1); }
        }else if(curMode!=PANEL_WORLDS){
            opened=PANEL_NONE; InterlockedExchange(&needCursorRestore,1);
        }
    }else{
        if(rectOut[2]>0.0f){
            AcquireSRWLockExclusive(&panelLock);
            memcpy(panelRect,rectOut,sizeof panelRect);
            ReleaseSRWLockExclusive(&panelLock);
        }
        panelFailStreak=0;
        static int once;if(!once){once=1;report("overlay drawn",1);}
    }
}

// Bitmask for E-key and crash diagnostics (never modifies or simulates input):
// bit0=inWorld, bit1=chatActive, bit2=opened!=0, bit3=travel.phase!=0, bit4=hudBlocked, bit5=wasDead
static unsigned wsInteractStateMask(void){
    unsigned mask=0;
    if(inWorld)mask|=1u;
    if(chatActive)mask|=2u;
    if(opened)mask|=4u;
    if(travel.phase)mask|=8u;
    if(hudBlocked)mask|=16u;
    if(g_wsWasDead)mask|=32u;
    return mask;
}
static int wsTakeInteractDiagSlot(void){
    LONG cur=InterlockedCompareExchange(&wsInteractDiagBudget,0,0);
    while(cur>0){
        if(InterlockedCompareExchange(&wsInteractDiagBudget,cur-1,cur)==cur)return 1;
        cur=InterlockedCompareExchange(&wsInteractDiagBudget,0,0);
    }
    return 0;
}
static LONG WINAPI thaiCrashFilter(EXCEPTION_POINTERS *ep){
    if(ep && ep->ExceptionRecord){
        DWORD code=ep->ExceptionRecord->ExceptionCode;
        uintptr_t addr=(uintptr_t)ep->ExceptionRecord->ExceptionAddress;
        reportHex("crash exception code",(uint64_t)code);
        reportHex("crash fault addr",(uint64_t)addr);
        if(g_gameBase && addr>=(uintptr_t)g_gameBase && addr-(uintptr_t)g_gameBase<0x4000000u)
            reportHex("crash rva cubeworld",(uint64_t)(addr-(uintptr_t)g_gameBase));
        if(g_selfBase && addr>=(uintptr_t)g_selfBase && addr-(uintptr_t)g_selfBase<0x1000000u)
            reportHex("crash rva LevelPoints",(uint64_t)(addr-(uintptr_t)g_selfBase));
        report("crash state mask",wsInteractStateMask() | (g_wsHotSwapBusy?64u:0u));
    }
    return g_prevCrashFilter?g_prevCrashFilter(ep):EXCEPTION_CONTINUE_SEARCH;
}

static void keys(Mod *m,BYTE *k){
    if(!k)return;
    int rawE=(k[0x12]&0x80)?1:0;
    if(opened || travel.phase){
        LONG prev=InterlockedExchange(&wsPrevDiE,rawE);
        if(rawE && !prev && wsTakeInteractDiagSlot())
            report("world travel E blocked by mod",wsInteractStateMask());
        memset(k,0,256);
        return;
    }
    int passE=(k[0x12]&0x80)?1:0;
    if(InterlockedExchange(&wsPrevDiE,passE)!=passE && wsTakeInteractDiagSlot())
        report(passE?"world travel E di down":"world travel E di up",wsInteractStateMask());
    if(wsCheckInteract && inWorld && !chatActive && passE &&
       InterlockedExchange(&wsCheckInteract,0))report("world travel E passed to game",1);
    if(!chatActive && inWorld){
        if(mHeld3 && mBind3>0 && mBind3<256)k[mBind3]=0x80;
        if(mHeld4 && mBind4>0 && mBind4<256)k[mBind4]=0x80;
        if(mHeld5 && mBind5>0 && mBind5<256)k[mBind5]=0x80;
    }
}
typedef struct {LONG x,y,wheel;BYTE buttons[4];} Mouse;
static void mouse(Mod *m,Mouse *input){
    if(!input)return;
    if(!InterlockedExchange(&seenMouse,1))report("DirectInput mouse",1);
    if(opened || travel.phase)memset(input,0,sizeof *input);
}

static int openPanelMode(HWND h,int targetMode){
    int wasClosed=(opened==PANEL_NONE);
    AcquireSRWLockExclusive(&panelLock);
    AcquireSRWLockShared(&lock);
    State snap=state;
    ReleaseSRWLockShared(&lock);
    if(targetMode==PANEL_FORGE){
        if(!snap.nearSmith){
            ReleaseSRWLockExclusive(&panelLock);
            queueChat(L"[ThaiRPG] ต้องไปหาช่างตีเหล็ก / ร้านอาวุธ / ร้านเกราะในเมืองเพื่อตีบวกอุปกรณ์!",1.0f,0.72f,0.35f);
            return 1;
        }
        refreshForgeSnapshot(&snap,(BYTE*)snap.player);
    }
    int pw=W,ph=H;panelDims(targetMode,&pw,&ph);
    int prevStep=(ui.step==5||ui.step==10||ui.step==50||ui.step==9999)?ui.step:1;
    SettingsDraft cfgSnap=snapshotSettings();
    ui=(Panel){.initial=snap,.draft=snap,.cfg=cfgSnap,.mx=pw/2,.my=70,.showMouse=1,.mode=targetMode,.step=prevStep};
    ui.rail=panelRail(h,targetMode);
    if(targetMode==PANEL_JOURNAL)journalLoad(&ui.journal);
    if(targetMode==PANEL_FORGE){
        ui.forgeIndex=snap.forge[6].present?6:5;
        if(!snap.forge[ui.forgeIndex].present)
            for(int j=0;j<FORGE_SLOTS;j++)if(snap.forge[j].present){ui.forgeIndex=j;break;}
    }
    if(targetMode==PANEL_STASH && snap.player){
        ensureStashLoaded();
        ensureRecipesLoaded(snap.key);
        refreshSetBonuses(&snap,(BYTE*)snap.player);
        refreshBagPage(&ui,(BYTE*)snap.player);
    }
    owner=h;panelRect[2]=0.0f;
    opened=ui.initial.player!=NULL ? targetMode : PANEL_NONE;
    ReleaseSRWLockExclusive(&panelLock);
    if(wasClosed && opened && h){
        InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);
        releaseCursorOnUIThread();
    }
    return opened!=PANEL_NONE;
}

static int handleMouseBindAction(HWND h,int bind,int down){
    if(bind==MBIND_NONE)return 0;
    if(bind>0)return 1; // Scancode injection handled in keys()
    if(!down)return 1;
    if(bind==MBIND_DASH){InterlockedExchange(&dashRequest,1);return 1;}
    if(bind==MBIND_ACTIVE){InterlockedExchange(&pendingActiveSkill,1);return 1;}
    if(bind==MBIND_STATUS)return openPanelMode(h,PANEL_STATUS);
    if(bind==MBIND_QUESTS)return openPanelMode(h,PANEL_QUESTS);
    return 0;
}

static int window(Mod *m,HWND h,UINT msg,WPARAM key,LPARAM lp){
    if(msg==WM_NCDESTROY && h==borderless.target)borderless.target=NULL;
    if(h && !owner)owner=h;
    if(InterlockedExchange(&needCursorRelease,0) && h)releaseCursorOnUIThread();
    if(InterlockedExchange(&needCursorRestore,0) && h)restoreCursorOnUIThread();
    if(key=='E'){
        if((msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN) && !(lp&(1L<<30))){
            InterlockedExchange(&wsPrevWmE,1);
            if(wsTakeInteractDiagSlot())report("world travel E wm down",wsInteractStateMask());
        }else if(msg==WM_KEYUP || msg==WM_SYSKEYUP){
            InterlockedExchange(&wsPrevWmE,0);
            if(wsTakeInteractDiagSlot())report("world travel E wm up",wsInteractStateMask());
        }
    }

    if(travel.phase)return 0;
    // Dedicated modal input handling for In-Game World Selection (PANEL_WORLDS)
    if(opened==PANEL_WORLDS){
        if(msg==WM_KILLFOCUS || (msg==WM_ACTIVATEAPP && !key)){
            AcquireSRWLockExclusive(&panelLock);ui.pressed=0;ReleaseSRWLockExclusive(&panelLock);
            InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);
            return 0; // Keep PANEL_WORLDS open across Alt-Tab!
        }
        if(msg==WM_SETCURSOR){
            if(LOWORD(lp)==HTCLIENT){
                HCURSOR (*setFn)(HCURSOR)=g_origSetCursor?g_origSetCursor:SetCursor;
                setFn(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));
                return 1;
            }
            return 0;
        }
        if(msg==WM_CHAR){
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS)handleWorldSelectChar(&ui.ws,(wchar_t)key);
            ReleaseSRWLockExclusive(&panelLock);
            return 1;
        }
        if(msg==WM_MOUSEMOVE){
            int px=0,py=0;
            int inside=clientToPanel(h,(short)LOWORD(lp),(short)HIWORD(lp),WW,WH,&px,&py);
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS){
                if(!(GetAsyncKeyState(VK_LBUTTON)&0x8000))ui.pressed=0;
                if(inside){ui.mx=px;ui.my=py;ui.hover=hitWorldSelect(px,py,&ui.ws);ui.showMouse=1;}
                else{ui.hover=0;ui.pressed=0;ui.showMouse=0;}
            }
            ReleaseSRWLockExclusive(&panelLock);
            return 1;
        }
        if(msg==WM_LBUTTONUP){
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS)ui.pressed=0;
            ReleaseSRWLockExclusive(&panelLock);
            return 1;
        }
        if(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONDBLCLK || msg==WM_RBUTTONDOWN){
            int px=0,py=0;
            int inside=clientToPanel(h,(short)LOWORD(lp),(short)HIWORD(lp),WW,WH,&px,&py);
            int act=WS_ACT_NONE;
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS){
                if(!inside){
                    ui.pressed=0;
                    ui.ws.focusField=0;
                    ui.ws.deleteConfirmIdx=-1;
                    ui.ws.lastClickIdx=-1;
                }else if(msg!=WM_RBUTTONDOWN){
                    ui.mx=px;ui.my=py;
                    int hit=hitWorldSelect(px,py,&ui.ws);
                    ui.hover=hit;
                    ui.pressed=hit;
                    ULONGLONG now=GetTickCount64();
                    if(hit>=CMD_WS_ROW_BASE && hit<CMD_WS_ROW_BASE+WS_PER_PAGE){
                        int absIdx=ui.ws.page*WS_PER_PAGE+(hit-CMD_WS_ROW_BASE);
                        int dbl=(msg==WM_LBUTTONDBLCLK) || (absIdx==ui.ws.lastClickIdx && (now-ui.ws.lastClickMs)<=GetDoubleClickTime());
                        ui.ws.lastClickIdx=absIdx; ui.ws.lastClickMs=now;
                        applyWorldSelectCmd(&ui.ws,hit,now);
                        if(dbl)act=applyWorldSelectCmd(&ui.ws,CMD_WS_ENTER,now);
                    }else{
                        ui.ws.lastClickIdx=-1;
                        if(hit)act=applyWorldSelectCmd(&ui.ws,hit,now);
                    }
                }
            }
            ReleaseSRWLockExclusive(&panelLock);
            if(act!=WS_ACT_NONE)InterlockedExchange(&g_wsPendingAction,act);
            return 1;
        }
        if(msg==WM_LBUTTONUP || msg==WM_RBUTTONUP){
        if(msg==WM_LBUTTONUP){
            AcquireSRWLockExclusive(&panelLock);
            ui.pressed=0;
            ReleaseSRWLockExclusive(&panelLock);
        }
        return 1;
    }
        if(msg==WM_MOUSEWHEEL){
            POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
            int px=0,py=0;
            if(h && ScreenToClient(h,&pt) && clientToPanel(h,pt.x,pt.y,WW,WH,&px,&py)){
                int delta=(short)HIWORD(key);
                AcquireSRWLockExclusive(&panelLock);
                if(opened==PANEL_WORLDS){
                    ui.mx=px;ui.my=py;
                    int hh=hitWorldSelect(px,py,&ui.ws);
                    ui.hover=hh;
                    ULONGLONG now=GetTickCount64();
                    if(px<368){
                        applyWorldSelectCmd(&ui.ws,delta>0?CMD_WS_PAGE_PREV:CMD_WS_PAGE_NEXT,now);
                    }else if(ui.ws.createMode){
                        if(hh==CMD_WS_CREATE_BIOME_PREV||hh==CMD_WS_CREATE_BIOME_NEXT)
                            applyWorldSelectCmd(&ui.ws,delta>0?CMD_WS_CREATE_BIOME_NEXT:CMD_WS_CREATE_BIOME_PREV,now);
                        else if(hh==CMD_WS_CREATE_TERR_PREV||hh==CMD_WS_CREATE_TERR_NEXT)
                            applyWorldSelectCmd(&ui.ws,delta>0?CMD_WS_CREATE_TERR_NEXT:CMD_WS_CREATE_TERR_PREV,now);
                        else if(hh==CMD_WS_CREATE_MOBS_DEC||hh==CMD_WS_CREATE_MOBS_INC)
                            applyWorldSelectCmd(&ui.ws,delta>0?CMD_WS_CREATE_MOBS_INC:CMD_WS_CREATE_MOBS_DEC,now);
                    }
                }
                ReleaseSRWLockExclusive(&panelLock);
            }
            return 1;
        }
        if(msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN){
            if(lp&(1L<<30))return 1;
            int act=WS_ACT_NONE;
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS)act=handleWorldSelectKey(&ui.ws,key);
            ReleaseSRWLockExclusive(&panelLock);
            if(act!=WS_ACT_NONE)InterlockedExchange(&g_wsPendingAction,act);
            return 1; // Consume all keys while World Selection is active
        }
        if(msg==WM_KEYUP || msg==WM_SYSKEYUP)return 1;
        return 0;
    }

    if(!inWorld)return 0;
    {
        LONG reqOpen=InterlockedExchange(&pendingOpenPanel,0);
        if((reqOpen==PANEL_STASH || reqOpen==PANEL_ADVENTURE || reqOpen==PANEL_JOURNAL) && !retouch && active && seenFrame && seenMouse && !broken){
            openPanelMode(h,(int)reqOpen);
        }
    }
    if(opened==PANEL_JOURNAL && (msg==WM_CHAR || msg==WM_KEYDOWN || msg==WM_KEYUP)){
        AcquireSRWLockExclusive(&panelLock);
        int editing=ui.journal.editing;
        if(editing && msg==WM_CHAR)journalChar(&ui,(wchar_t)key);
        if(editing && msg==WM_KEYDOWN && key==VK_ESCAPE)ui.journal.editing=0;
        ReleaseSRWLockExclusive(&panelLock);
        if(editing)return 1;
    }
    if(InterlockedCompareExchange64(&wildMovie,0,0)){
        if(msg==WM_KEYDOWN && key==VK_F6){InterlockedExchange64(&wildMovie,0);return 1;}
        if((opened==PANEL_QUESTS || opened==PANEL_FORGE) && (msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN))return 1;
    }
    int questKey=retouch?'J':'L';

    // Always release held custom mouse keys on button-up or focus loss (prevents stuck Shift/Space!)
    if(msg==WM_MBUTTONUP && mBind3){InterlockedExchange(&mHeld3,0);if(!opened && !chatActive)return 1;}
    if(msg==WM_XBUTTONUP){
        WORD xb=HIWORD(key);
        if(xb==XBUTTON1 && mBind4){InterlockedExchange(&mHeld4,0);if(!opened && !chatActive)return 1;}
        if(xb==XBUTTON2 && mBind5){InterlockedExchange(&mHeld5,0);if(!opened && !chatActive)return 1;}
    }
    if(msg==WM_KILLFOCUS || (msg==WM_ACTIVATEAPP && !key)){
        InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);
    }

    // Shift is sampled on the gameplay tick, never as a menu shortcut.
    // Mouse 3 / 4 / 5 custom binds while in-game
    if(!opened && !chatActive){
        if(msg==WM_MBUTTONDOWN && mBind3){InterlockedExchange(&mHeld3,1);return handleMouseBindAction(h,mBind3,1);}
        if(msg==WM_XBUTTONDOWN){
            WORD xb=HIWORD(key);
            if(xb==XBUTTON1 && mBind4){InterlockedExchange(&mHeld4,1);return handleMouseBindAction(h,mBind4,1);}
            if(xb==XBUTTON2 && mBind5){InterlockedExchange(&mHeld5,1);return handleMouseBindAction(h,mBind5,1);}
        }
    }

    if(!opened && !chatActive && (msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN) && !retouch && inWorld && g_isGameExe){
        int ctrl=(GetKeyState(VK_CONTROL)&0x8000)!=0;
        if(msg==WM_KEYDOWN && key=='B' && ctrl && (GetKeyState(VK_SHIFT)&0x8000)){
            if(!(lp&(1L<<30))){
                int ok=borderlessToggle(&borderless,h);
                report("borderless",ok ? !!borderless.target : -1);
                if(!ok)queueChat(L"[หน้าจอ] สลับโหมดไม่ได้ กรุณาใช้โหมดหน้าต่าง",1.f,.8f,.4f);
            }
            return 1;
        }
        if(key==VK_F10){
            if(!(lp&(1L<<30))){if(ctrl)miniCycleAlpha(); else miniToggleVisible();}
            return 1;
        }
        if(msg==WM_KEYDOWN && key==VK_F11){
            if(!(lp&(1L<<30))){
                if(ctrl)miniClearWaypoint();
                else if(GetKeyState(VK_SHIFT)&0x8000)miniCycleQuickNav();
                else miniSetWaypointHere();
            }
            return 1;
        }
        if(msg==WM_KEYDOWN && !ctrl && !(GetKeyState(VK_MENU)&0x8000)){
            if(key==VK_OEM_6 || key==VK_ADD){if(!(lp&(1L<<30)))miniCycleZoom(1);return 1;}
            if(key==VK_SUBTRACT){if(!(lp&(1L<<30)))miniCycleZoom(-1);return 1;}
            if(key==VK_OEM_4){if(!(lp&(1L<<30)))miniToggleShape();return 1;}
            if(key==VK_OEM_5){if(!(lp&(1L<<30)))miniToggleRotate();return 1;}
        }
    }
    if(!opened && !chatActive && msg==WM_KEYDOWN){
        if(key==modernKey(1) && !retouch && !(GetKeyState(VK_CONTROL)&0x8000) && !(GetKeyState(VK_MENU)&0x8000)){
            if(!(lp&(1L<<30)))InterlockedExchange(&pendingNova,1);
            return 1;
        }
        if(key==modernKey(0) && !retouch && !(GetKeyState(VK_CONTROL)&0x8000) && !(GetKeyState(VK_MENU)&0x8000)){
            if(!(lp&(1L<<30)))InterlockedExchange(&pendingSkillZ,1);
            return 1;
        }
        if(key==VK_F7){if(!(lp&(1L<<30)))cycleSpeed();return 1;}
        if(key==VK_F8){if(!(lp&(1L<<30))){showHud=1;WritePrivateProfileStringW(L"Settings",L"ShowHud",L"1",file);}return 1;}
        if(key==VK_F9){if(!(lp&(1L<<30)))toggleSetting(&showTracker,L"ShowTracker");return 1;}
        if(key==modernKey(2) && !(GetKeyState(VK_CONTROL)&0x8000)){
            if(!(lp&(1L<<30)))InterlockedExchange(&pendingActiveSkill,1);
            return 1;
        }
        if((key=='Y'||key=='N') && !(lp&(1L<<30))){
            AcquireSRWLockExclusive(&lock);
            if(state.npcOfferPending){
                if(key=='Y')nqAccept(&state);
                else nqDecline(&state);
                ReleaseSRWLockExclusive(&lock);
                return 1;
            }
            ReleaseSRWLockExclusive(&lock);
        }
    }
    if((key=='P'||key==(WPARAM)questKey||key=='U'||key=='O') && (chatActive || msg==WM_SYSKEYDOWN || (GetKeyState(VK_CONTROL)&0x8000)))return 0;
    if(!active||!seenFrame||!seenMouse||broken)return fallbackWindow(m,h,msg,key,lp);

    if(!opened){
        if((msg!=WM_KEYDOWN&&msg!=WM_SYSKEYDOWN)||(lp&(1L<<30)))return 0;
        if(key=='P')return openPanelMode(h,PANEL_STATUS);
        if(key==(WPARAM)questKey)return openPanelMode(h,PANEL_QUESTS);
        if(key=='U'){
            AcquireSRWLockShared(&lock);
            int adventure=!retouch && !state.nearSmith;
            ReleaseSRWLockShared(&lock);
            return openPanelMode(h,adventure?PANEL_ADVENTURE:PANEL_FORGE);
        }
        if(key=='O')return openPanelMode(h,PANEL_SETTINGS);
        return 0;
    }

    int curMode=(int)opened;
    int pw=W,ph=H;
    AcquireSRWLockShared(&panelLock);
    panelDims(curMode,&pw,&ph);
    ReleaseSRWLockShared(&panelLock);

    if(msg==WM_KILLFOCUS || (msg==WM_ACTIVATEAPP && !key)){
        AcquireSRWLockExclusive(&panelLock);ui.pressed=0;opened=PANEL_NONE;ReleaseSRWLockExclusive(&panelLock);
        if(h)restoreCursorOnUIThread();
        return 0;
    }
    if(msg==WM_SETCURSOR){
        if(LOWORD(lp)==HTCLIENT){
            HCURSOR (*setFn)(HCURSOR)=g_origSetCursor?g_origSetCursor:SetCursor;
            setFn(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));
            return 1;
        }
        return 0;
    }
    if(msg==WM_MOUSEMOVE){
        int px=0,py=0;
        int inside=clientToPanel(h,(short)LOWORD(lp),(short)HIWORD(lp),pw,ph,&px,&py);
        AcquireSRWLockExclusive(&panelLock);
        if(opened){
            if(!(GetAsyncKeyState(VK_LBUTTON)&0x8000))ui.pressed=0;
            if(inside){ui.mx=px;ui.my=py;ui.hover=panelHit((int)opened,px,py);ui.showMouse=1;}
            else{ui.hover=0;ui.pressed=0;ui.showMouse=0;}
        }
        ReleaseSRWLockExclusive(&panelLock);
        return 1;
    }
    if(msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN){
        int px=0,py=0;
        int inside=clientToPanel(h,(short)LOWORD(lp),(short)HIWORD(lp),pw,ph,&px,&py);
        int closedNow=0, switchTo=0;
        AcquireSRWLockExclusive(&panelLock);
        if(opened){
            if(!inside){
                ui.pressed=0;
                if(opened==PANEL_STATUS && panelDirty(&ui))commitPanel(&ui);
                opened=PANEL_NONE;closedNow=1;
            }else{
                ui.mx=px;ui.my=py;ui.hover=panelHit((int)opened,px,py);
                if(msg==WM_LBUTTONDOWN)ui.pressed=ui.hover;
                if(msg==WM_LBUTTONDOWN && (ui.hover==CMD_TAB_STATUS || ui.hover==CMD_TAB_QUESTS || ui.hover==CMD_TAB_FORGE || ui.hover==CMD_TAB_STASH || ui.hover==CMD_TAB_ADVENTURE || ui.hover==CMD_TAB_SETTINGS || ui.hover==CMD_TAB_JOURNAL)){
                    if(ui.hover==CMD_TAB_JOURNAL && !retouch)switchTo=PANEL_JOURNAL;
                    if(ui.hover==CMD_TAB_STATUS)switchTo=PANEL_STATUS;
                    else if(ui.hover==CMD_TAB_QUESTS)switchTo=PANEL_QUESTS;
                    else if(ui.hover==CMD_TAB_FORGE && ui.draft.nearSmith)switchTo=PANEL_FORGE;
                    else if(ui.hover==CMD_TAB_STASH && !retouch)switchTo=PANEL_STASH;
                    else if(ui.hover==CMD_TAB_ADVENTURE && !retouch)switchTo=PANEL_ADVENTURE;
                    else if(ui.hover==CMD_TAB_SETTINGS)switchTo=PANEL_SETTINGS;
                    if(switchTo==opened)switchTo=0;
                    if(switchTo && opened==PANEL_STATUS && panelDirty(&ui))commitPanel(&ui);
                }else{
                    int modStep=(GetKeyState(VK_CONTROL)&0x8000)?10:(GetKeyState(VK_SHIFT)&0x8000)?5:0;
                    int effStep=modStep?modStep:(ui.step>0?ui.step:1);
                    if(msg==WM_LBUTTONDOWN && ui.hover){
                        int isBulk=(opened==PANEL_STATUS && ((ui.hover>=1&&ui.hover<=STAT_COUNT)||(ui.hover>=20&&ui.hover<20+SKILL_COUNT)));
                        if(isBulk)chooseStep(&ui,ui.hover,effStep);
                        else command(ui.hover);

                    }else if(msg==WM_RBUTTONDOWN && opened==PANEL_STATUS){
                        if((ui.hover>=1&&ui.hover<=STAT_COUNT)||(ui.hover>=20&&ui.hover<20+SKILL_COUNT)){
                            chooseStep(&ui,ui.hover+10,effStep);
                        }
                    }
                    if(!opened)closedNow=1;
                }
            }
        }
        ReleaseSRWLockExclusive(&panelLock);
        if(switchTo)openPanelMode(h,switchTo);
        else if(closedNow && h)restoreCursorOnUIThread();
        return 1;
    }
    if(msg==WM_MOUSEWHEEL){
        if(curMode==PANEL_STATUS || curMode==PANEL_SETTINGS || curMode==PANEL_STASH || curMode==PANEL_QUESTS){
            POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
            int px=0,py=0;
            if(h && ScreenToClient(h,&pt) && clientToPanel(h,pt.x,pt.y,pw,ph,&px,&py)){
                AcquireSRWLockExclusive(&panelLock);
                int delta=(short)HIWORD(key);
                if(opened==PANEL_STASH || opened==PANEL_QUESTS){
                    scrollPanelList((int)opened,px,py,delta);
                }else if(opened==PANEL_STATUS){
                    ui.mx=px;ui.my=py;ui.hover=panelHit(PANEL_STATUS,px,py);
                    if((ui.hover>=1&&ui.hover<=STAT_COUNT)||(ui.hover>=20&&ui.hover<20+SKILL_COUNT)){
                        int effStep=(ui.step>0)?ui.step:1;
                        chooseStep(&ui,delta>0?ui.hover:(ui.hover+10),effStep);
                    }
                }else if(opened==PANEL_SETTINGS){
                    ui.mx=px;ui.my=py;ui.hover=panelHit(PANEL_SETTINGS,px,py);
                    int hh=ui.hover;
                    if(hh==CMD_CFG_ELITE_DEC||hh==CMD_CFG_ELITE_INC)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_ELITE_INC:CMD_CFG_ELITE_DEC);
                    else if(hh==CMD_CFG_CHAMP_DEC||hh==CMD_CFG_CHAMP_INC)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_CHAMP_INC:CMD_CFG_CHAMP_DEC);
                    else if(hh==CMD_CFG_MYTHIC_DEC||hh==CMD_CFG_MYTHIC_INC)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_MYTHIC_INC:CMD_CFG_MYTHIC_DEC);
                    else if(hh==CMD_CFG_ENRAGE_DEC||hh==CMD_CFG_ENRAGE_INC)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_ENRAGE_INC:CMD_CFG_ENRAGE_DEC);
                    else if(hh==CMD_CFG_M3_PREV||hh==CMD_CFG_M3_NEXT)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_M3_NEXT:CMD_CFG_M3_PREV);
                    else if(hh==CMD_CFG_M4_PREV||hh==CMD_CFG_M4_NEXT)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_M4_NEXT:CMD_CFG_M4_PREV);
                    else if(hh==CMD_CFG_M5_PREV||hh==CMD_CFG_M5_NEXT)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_M5_NEXT:CMD_CFG_M5_PREV);
                }
                ReleaseSRWLockExclusive(&panelLock);
            }
        }
        return 1;
    }
    if(msg==WM_LBUTTONUP || msg==WM_RBUTTONUP){
        if(msg==WM_LBUTTONUP){
            AcquireSRWLockExclusive(&panelLock);
            ui.pressed=0;
            ReleaseSRWLockExclusive(&panelLock);
        }
        return 1;
    }
    if(msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN){
        if(lp&(1L<<30))return 1;
        int cmd=0, switchTo=0;
        if(curMode==PANEL_QUESTS){
            if(key==VK_ESCAPE||key==(WPARAM)questKey)cmd=CMD_QCLOSE;
            else if(key=='P')switchTo=PANEL_STATUS;
            else if(key=='U')switchTo=PANEL_FORGE;
            else if(key=='O')switchTo=PANEL_SETTINGS;
        }else if(curMode==PANEL_FORGE){
            if(key==VK_ESCAPE||key=='U')cmd=CMD_FCLOSE;
            else if(key=='P')switchTo=PANEL_STATUS;
            else if(key==(WPARAM)questKey)switchTo=PANEL_QUESTS;
            else if(key=='O')switchTo=PANEL_SETTINGS;
        }else if(curMode==PANEL_STASH || curMode==PANEL_ADVENTURE || curMode==PANEL_JOURNAL){
            if(key==VK_ESCAPE || (curMode==PANEL_ADVENTURE && key=='U'))cmd=CMD_CANCEL;
            else if(key=='P')switchTo=PANEL_STATUS;
            else if(key==(WPARAM)questKey)switchTo=PANEL_QUESTS;
            else if(key=='U')switchTo=PANEL_FORGE;
            else if(key=='O')switchTo=PANEL_SETTINGS;
        }else if(curMode==PANEL_SETTINGS){
            if(key==VK_ESCAPE||key=='O')cmd=CMD_CANCEL;
            else if(key==VK_RETURN)cmd=CMD_CFG_SAVE;
            else if(key=='P')switchTo=PANEL_STATUS;
            else if(key==(WPARAM)questKey)switchTo=PANEL_QUESTS;
            else if(key=='U')switchTo=PANEL_FORGE;
        }else{
            if(key>='1'&&key<='7')cmd=(int)key-'0'+((GetKeyState(VK_SHIFT)&0x8000)?10:0);
            else if(key==VK_ESCAPE)cmd=CMD_CANCEL;
            else if(key=='P'||key==VK_RETURN)cmd=CMD_CONFIRM;
            else if(key==(WPARAM)questKey)switchTo=PANEL_QUESTS;
            else if(key=='U')switchTo=PANEL_FORGE;
            else if(key=='O')switchTo=PANEL_SETTINGS;
        }
        if(switchTo){
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_STATUS && panelDirty(&ui))commitPanel(&ui);
            ReleaseSRWLockExclusive(&panelLock);
            openPanelMode(h,switchTo);
            return 1;
        }
        if(cmd){
            int closedNow=0;
            AcquireSRWLockExclusive(&panelLock);
            command(cmd);
            if(!opened)closedNow=1;
            ReleaseSRWLockExclusive(&panelLock);
            if(closedNow && h)restoreCursorOnUIThread();
            return 1;
        }
    }
    return 0;
}
