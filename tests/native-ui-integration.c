#include "../src/LevelPoints.c"
#include "../src/HudLayout.h"
#include <assert.h>

static void saveBmp(const char *path,int w,int h,const unsigned *bits){
    BITMAPINFO bi={0};
    bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
    BITMAPFILEHEADER fh={0};
    fh.bfType=0x4d42;
    fh.bfOffBits=sizeof fh+sizeof(BITMAPINFOHEADER);
    fh.bfSize=fh.bfOffBits+(DWORD)(w*h*4);
    FILE *out=fopen(path,"wb");assert(out);
    fwrite(&fh,sizeof fh,1,out);
    fwrite(&bi,sizeof(BITMAPINFOHEADER),1,out);
    fwrite(bits,4,(size_t)w*h,out);
    fclose(out);
}

static unsigned hashRect(const unsigned *bits,int stride,int x,int y,int w,int h){
    unsigned hv=2166136261u;
    for(int j=0;j<h;j++)
        for(int i=0;i<w;i++)
            hv=(hv ^ (bits[(y+j)*stride+(x+i)]&0xffffffu))*16777619u;
    return hv;
}

int main(int argc,char **argv){
    const wchar_t *fontPath=L"C:/Program Files (x86)/Steam/steamapps/common/Cube World/Mods/ThaiMod/font.ttf";
    if(GetFileAttributesW(fontPath)!=INVALID_FILE_ATTRIBUTES)loadThaiFont(fontPath);

    // 1. Verify Title Badge layout across all 6 roadmap resolutions (bottom-right above Modloader footer)
    static const int screens[][2]={{800,600},{1024,768},{1366,768},{1920,1080},{2560,1440},{3840,2160}};
    for(int s=0;s<6;s++){
        float sw=(float)screens[s][0], sh=(float)screens[s][1];
        HudLayout lb=layoutTitleBadge(sw,sh,(float)TITLE_BADGE_W,(float)TITLE_BADGE_H);
        assert(lb.scale>0.f);
        // Clear of center menu column (<= 58% width) and inside right margin
        assert(lb.x>=sw*0.60f && lb.x+TITLE_BADGE_W*lb.scale<=sw-12.f);
        // Clear of top CUBE WORLD logo (>= 75% height) and above Modloader: 7.3 footer (<= height-44)
        assert(lb.y>=sh*0.75f && lb.y+TITLE_BADGE_H*lb.scale<=sh-44.f);
    }

    // 2. Verify 5 distinct button states (normal, hover, pressed, selected, disabled)
    HDC dc=CreateCompatibleDC(NULL);assert(dc);
    SetBkMode(dc,OPAQUE);SetBkColor(dc,RGB(251,3,249));
    BITMAPINFO bi={0};
    bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),160,-40,1,32,BI_RGB};
    unsigned *bits=NULL;
    HBITMAP bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
    assert(bmp && bits);
    HGDIOBJ old=SelectObject(dc,bmp);
    nativeUi=1; g_uiRenderNative=1;
    SelectObject(dc,getFont(FONT_SMALL));
    unsigned stateHashes[5]={0};
    for(int st=0;st<5;st++){
        SetBkMode(dc,TRANSPARENT);
        box(dc,0,0,160,40,VOID_BG);
        drawNativeBtn(dc,10,5,140,30,L"ยืนยันตั้งค่า",st==1,st==2,st==3,0,st==4);
        GdiFlush();
        stateHashes[st]=hashRect(bits,160,10,5,140,30);
    }
    for(int a=0;a<5;a++)
        for(int b=a+1;b<5;b++)
            assert(stateHashes[a]!=stateHashes[b]);
    SelectObject(dc,old);DeleteObject(bmp);

    // 3. Verify Title Badge renders with zero opaque background leakage
    bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),TITLE_BADGE_W,-TITLE_BADGE_H,1,32,BI_RGB};
    bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
    assert(bmp && bits);old=SelectObject(dc,bmp);
    SetBkMode(dc,OPAQUE);SetBkColor(dc,RGB(251,3,249));
    drawTitleBadgeSurface(dc,TITLE_BADGE_W,TITLE_BADGE_H);GdiFlush();
    assert(GetBkMode(dc)==OPAQUE);
    for(int i=0;i<TITLE_BADGE_W*TITLE_BADGE_H;i++){
        assert((bits[i]&0xffffffu)!=0xfb03f9u);
        bits[i]=resolveAlphaPixel(bits[i]&0xffffffu);
    }
    if(argc>1){
        char p[260];snprintf(p,sizeof p,"%s/title_badge.bmp",argv[1]);
        saveBmp(p,TITLE_BADGE_W,TITLE_BADGE_H,bits);
    }
    SelectObject(dc,old);DeleteObject(bmp);

    // 4. Verify Settings NativeUi toggle, hitbox, live preview, and INI persistence
    wchar_t tmpDir[MAX_PATH], iniPath[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,tmpDir) && GetTempFileNameW(tmpDir,L"nui",0,iniPath));
    wcscpy(file,iniPath);
    nativeUi=1;
    ui.cfg=snapshotSettings();
    assert(ui.cfg.nativeUi==1);
    assert(hitSettings(500,588)==CMD_CFG_NATIVE_UI);
    assert(hitSettings(500,536)==CMD_CFG_OPEN_WORLDS);
    applySettingsCmd(&ui.cfg,CMD_CFG_NATIVE_UI);
    assert(ui.cfg.nativeUi==0);
    assert(commitSettings(&ui.cfg));
    assert(nativeUi==0);
    assert(GetPrivateProfileIntW(L"Settings",L"NativeUi",1,file)==0);
    applySettingsCmd(&ui.cfg,CMD_CFG_RESET);
    assert(ui.cfg.nativeUi==1);
    assert(commitSettings(&ui.cfg));
    assert(nativeUi==1);
    assert(GetPrivateProfileIntW(L"Settings",L"NativeUi",0,file)==1);
    DeleteFileW(iniPath);

    // 5. Verify Character (P) & Settings (O) render cleanly in both Native 4.2.2 & Legacy 4.2.1 modes
    ui.draft.level=42;ui.draft.cls=CLS_ROGUE;ui.draft.spec=1;ui.draft.race=RACE_ELF;
    ui.draft.gems=14;ui.draft.gold=18400;ui.draft.nearSmith=1;
    ui.draft.points[0]=20;ui.draft.points[1]=35;ui.draft.points[3]=15;ui.draft.points[5]=12;
    ui.draft.skills[0]=18;ui.draft.skills[1]=12;ui.draft.skills[2]=15;ui.draft.skills[3]=10;ui.draft.skills[4]=20;
    ui.step=10;ui.rail=NAV_WIDTH;
    int modes[2]={PANEL_STATUS,PANEL_SETTINGS};
    const char *names[2]={"P","O"};
    for(int m=0;m<2;m++){
        ui.mode=modes[m];
        int pw,ph;panelDims(ui.mode,&pw,&ph);
        bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),pw,-ph,1,32,BI_RGB};
        bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
        assert(bmp && bits);old=SelectObject(dc,bmp);
        unsigned hNative=0, hLegacy=0;
        for(int nat=1;nat>=0;nat--){
            nativeUi=nat; ui.cfg.nativeUi=nat;
            ui.hover=(m==0)?CMD_CONFIRM:CMD_CFG_NATIVE_UI;
            ui.pressed=(m==0)?CMD_STEP_10:0;
            SetBkMode(dc,OPAQUE);SetBkColor(dc,RGB(251,3,249));
            drawPanelSurface(dc,&ui,ph);GdiFlush();
            assert(GetBkMode(dc)==OPAQUE);
            for(int i=0;i<pw*ph;i++){
                assert((bits[i]&0xffffffu)!=0xfb03f9u);
                bits[i]=resolveAlphaPixel(bits[i]&0xffffffu);
            }
            unsigned hv=hashRect(bits,pw,0,0,pw,ph);
            if(nat)hNative=hv; else hLegacy=hv;
            if(argc>1){
                char p[260];snprintf(p,sizeof p,"%s/%s_%s.bmp",argv[1],nat?"native":"legacy",names[m]);
                saveBmp(p,pw,ph,bits);
            }
        }
        assert(hNative!=hLegacy);
        SelectObject(dc,old);DeleteObject(bmp);
    }

    // 6. Regression: alphaBtn pressed state propagates to all panels (e.g., PANEL_QUESTS & PANEL_WORLDS)
    {
        ui.mode=PANEL_QUESTS; ui.rail=NAV_WIDTH;
        int pw,ph; panelDims(ui.mode,&pw,&ph);
        bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),pw,-ph,1,32,BI_RGB};
        bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
        assert(bmp && bits); old=SelectObject(dc,bmp);
        nativeUi=1;
        ui.hover=CMD_QCLOSE; ui.pressed=0;
        drawPanelSurface(dc,&ui,ph); GdiFlush();
        unsigned hHover=hashRect(bits,pw,NAV_WIDTH+188,654,168,32);
        ui.hover=CMD_QCLOSE; ui.pressed=CMD_QCLOSE;
        drawPanelSurface(dc,&ui,ph); GdiFlush();
        unsigned hPressed=hashRect(bits,pw,NAV_WIDTH+188,654,168,32);
        ui.hover=CMD_QCLOSE; ui.pressed=CMD_QREROLL; // dragged from another button -> must NOT show pressed
        drawPanelSurface(dc,&ui,ph); GdiFlush();
        unsigned hDragged=hashRect(bits,pw,NAV_WIDTH+188,654,168,32);
        assert(hHover!=hPressed && hDragged==hHover);
        SelectObject(dc,old); DeleteObject(bmp);
    }

    // 7. Regression: titleScreenVisible uses only verified game GUI nodes & system widget
    {
        typedef struct { BYTE raw[0x100]; int flag; } FakeDisplay;
        typedef struct { BYTE raw[0x80]; } FakeNode;
        typedef struct { BYTE raw[0x190]; } FakeWidget;
        static BYTE fakeGame[0x800];
        FakeDisplay dStart={0},dBtns={0},dChar={0},dWorld={0},dSys={0};
        FakeNode nStart={0},nBtns={0},nChar={0},nWorld={0},nSys={0};
        FakeWidget wSys={0};
        FakeDisplay *ds[]={&dStart,&dBtns,&dChar,&dWorld,&dSys};
        FakeNode *ns[]={&nStart,&nBtns,&nChar,&nWorld,&nSys};
        for(int i=0;i<5;i++){
            *(int**)(ds[i]->raw+0xE0)=&ds[i]->flag;
            *(int**)(ds[i]->raw+0xE8)=&ds[i]->flag+1;
            *(BYTE**)(ns[i]->raw+0x68)=ds[i]->raw;
        }
        *(BYTE**)(wSys.raw+0x178)=nSys.raw;
        memset(fakeGame,0,sizeof fakeGame);
        *(BYTE**)(fakeGame+0x118+0x00)=nStart.raw;
        *(BYTE**)(fakeGame+0x118+0x08)=nBtns.raw;
        *(BYTE**)(fakeGame+0x118+0x18)=nChar.raw;
        *(BYTE**)(fakeGame+0x118+0x80)=nWorld.raw;
        *(BYTE**)(fakeGame+0x118+0x240)=wSys.raw;
        // Put non-pointer sentinel values at 0x548/0x550 to ensure they are NEVER dereferenced
        *(uint64_t*)(fakeGame+0x118+0x548)=0x3f800000ULL;
        *(uint64_t*)(fakeGame+0x118+0x550)=0x3f800000ULL;
        dStart.flag=1; dBtns.flag=1;
        assert(titleScreenVisible(fakeGame)==1);
        dChar.flag=1;  assert(titleScreenVisible(fakeGame)==0); dChar.flag=0;
        dWorld.flag=1; assert(titleScreenVisible(fakeGame)==0); dWorld.flag=0;
        dSys.flag=1;   assert(titleScreenVisible(fakeGame)==0); dSys.flag=0;
        dBtns.flag=0;  assert(titleScreenVisible(fakeGame)==0);
    }

    // 7b. Regression: syncNativeMiniMap hides info_node_0..2 & location_node during play and restores on [M] map
    {
        typedef struct { BYTE raw[0x100]; int flag; } FakeDisplay;
        typedef struct { BYTE raw[0x80]; } FakeNode;
        typedef struct { BYTE raw[0x190]; } FakeWidget;
        static BYTE fakeGame[0x2000];
        FakeDisplay d[5]={0};
        FakeNode n[5]={0};
        FakeWidget wMap={0};
        for(int i=0;i<5;i++){
            d[i].flag=1;
            *(int**)(d[i].raw+0xE0)=&d[i].flag;
            *(int**)(d[i].raw+0xE8)=&d[i].flag+1;
            *(BYTE**)(n[i].raw+0x68)=d[i].raw;
        }
        *(BYTE**)(wMap.raw+0x178)=n[4].raw;
        memset(fakeGame,0,sizeof fakeGame);
        *(BYTE**)(fakeGame+0x118+0x1B0)=n[0].raw;
        *(BYTE**)(fakeGame+0x118+0x1B8)=n[1].raw;
        *(BYTE**)(fakeGame+0x118+0x1C0)=n[2].raw;
        *(BYTE**)(fakeGame+0x118+0x1C8)=n[3].raw;
        *(BYTE**)(fakeGame+0x118+0x268)=wMap.raw;
        float *pos=(float*)(fakeGame+0x1E48);
        pos[0]=100.f; pos[1]=200.f; pos[2]=1.5f;
        g_isGameExe=1; hideNativeMiniMap=1; g_nativeMapHidden=0; g_hasSavedMapPos=0;
        syncNativeMiniMap(fakeGame,1);
        for(int i=0;i<5;i++)assert(d[i].flag==0);
        assert(pos[0]<=-5000.f && pos[2]==0.f);
        fakeGame[0x668]=1; // open full [M] map -> must restore all nodes & scale
        syncNativeMiniMap(fakeGame,1);
        for(int i=0;i<5;i++)assert(d[i].flag==1);
        assert(pos[0]==100.f && pos[1]==200.f && pos[2]==1.5f);
        g_isGameExe=0;
    }

    // 8. Regression: narrow stepper buttons (<40px) render cleanly without opaque leak
    {
        bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),40,-32,1,32,BI_RGB};
        bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
        assert(bmp && bits); old=SelectObject(dc,bmp);
        SetBkMode(dc,TRANSPARENT);
        SelectObject(dc,getFont(FONT_TINY));
        box(dc,0,0,40,32,VOID_BG);
        drawNativeBtn(dc,6,4,26,24,L"+",0,0,0,0,0); GdiFlush();
        unsigned hPlus=hashRect(bits,40,6,4,26,24);
        box(dc,0,0,40,32,VOID_BG);
        drawNativeBtn(dc,6,4,26,24,L"-",0,0,0,0,0); GdiFlush();
        unsigned hMinus=hashRect(bits,40,6,4,26,24);
        assert(hPlus!=hMinus);
        SelectObject(dc,old); DeleteObject(bmp);
    }

    // 8b. Regression: Minimap Native Plasma Glass vs Legacy render + view cone + POI counter + cardinal badges
    {
        static MiniSnapshot mv;
        memset(&mv,0,sizeof mv);
        for(int i=0;i<MINI_GRID*MINI_GRID;i++)mv.terrain[i]=((i/MINI_GRID+i)&8)?0x4e963cu:0x428432u;
        mv.px=mv.playerX=415894774; mv.py=mv.playerY=409602696;
        mv.minutes=7*60+3; mv.biome=0; mv.zoneRing=0; mv.step=2; mv.yaw=-35.f;
        mv.n=2; mv.dots[0]=(MiniDot){32,-24,MDOT_BOSS}; mv.dots[1]=(MiniDot){-20,18,MDOT_SMITH};
        bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),MINI_W,-MINI_H,1,32,BI_RGB};
        bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
        assert(bmp && bits); old=SelectObject(dc,bmp);
        SetBkMode(dc,TRANSPARENT);
        nativeUi=1; miniRenderBitmap(dc,bits,&mv,0,0,88); GdiFlush();
        unsigned hMiniNat=hashRect(bits,MINI_W,0,0,MINI_W,MINI_H);
        if(argc>1){
            char p[260];snprintf(p,sizeof p,"%s/minimap_native.bmp",argv[1]);
            saveBmp(p,MINI_W,MINI_H,bits);
        }
        nativeUi=0; miniRenderBitmap(dc,bits,&mv,0,0,88); GdiFlush();
        unsigned hMiniLeg=hashRect(bits,MINI_W,0,0,MINI_W,MINI_H);
        assert(hMiniNat!=hMiniLeg);
        nativeUi=1;
        SelectObject(dc,old); DeleteObject(bmp);
    }

    // 9. Regression: Navigation System (/nav boss|smith|x y|compass|off, dashed path, Top Compass Bar)
    {
        static MiniSnapshot nv;
        memset(&nv,0,sizeof nv);
        for(int i=0;i<MINI_GRID*MINI_GRID;i++)nv.terrain[i]=((i/MINI_GRID+i)&8)?0x4e963cu:0x428432u;
        nv.px=nv.playerX=10000; nv.py=nv.playerY=20000;
        nv.minutes=10*60+15; nv.biome=0; nv.zoneRing=1; nv.step=2; nv.yaw=-25.f;
        nv.n=3;
        nv.dots[0]=(MiniDot){45,-35,MDOT_SMITH};
        nv.dots[1]=(MiniDot){-30,-40,MDOT_BOSS};
        nv.dots[2]=(MiniDot){20,55,MDOT_WILD_TAME};
        nv.hasHome=1; nv.homeX=9960; nv.homeY=20020;
        mini=nv; miniVisible=1; retouch=0;
        assert(miniHandleChat(L"/nav smith")==1 && miniWpValid==1 && miniNavKind==NAV_SMITH && miniWpX==10045 && miniWpY==20035);
        assert(miniHandleChat(L"/nav boss")==1 && miniNavKind==NAV_BOSS && miniWpX==9970 && miniWpY==20040);
        assert(miniHandleChat(L"/nav 10120 20080")==1 && miniNavKind==NAV_FIXED && miniWpX==10120 && miniWpY==20080);
        assert(miniHandleChat(L"/nav compass")==1 && miniCompassBar==0);
        assert(miniHandleChat(L"/nav compass")==1 && miniCompassBar==1);
        nv.hasWp=1; nv.wpX=10045; nv.wpY=20035; wcscpy(nv.wpLabel,L"ช่างตีเหล็ก");
        // Verify compass bar renders with zero opaque leak and distinct active-nav vs idle
        bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),COMPASS_W,-COMPASS_H,1,32,BI_RGB};
        bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
        assert(bmp && bits); old=SelectObject(dc,bmp);
        SetBkMode(dc,TRANSPARENT); nativeUi=1;
        compassRenderBitmap(dc,bits,&nv); GdiFlush();
        unsigned hCmpNav=hashRect(bits,COMPASS_W,0,0,COMPASS_W,COMPASS_H);
        nv.eventKind=LW_PORTAL;nv.eventX=9960;nv.eventY=20060;
        compassRenderBitmap(dc,bits,&nv);GdiFlush();
        assert(hCmpNav!=hashRect(bits,COMPASS_W,0,0,COMPASS_W,COMPASS_H));
        if(argc>1){
            char p[260];snprintf(p,sizeof p,"%s/compass_nav.bmp",argv[1]);
            saveBmp(p,COMPASS_W,COMPASS_H,bits);
        }
        nv.eventKind=0;nv.hasWp=0;
        compassRenderBitmap(dc,bits,&nv); GdiFlush();
        unsigned hCmpIdle=hashRect(bits,COMPASS_W,0,0,COMPASS_W,COMPASS_H);
        assert(hCmpNav!=hCmpIdle);
        SelectObject(dc,old); DeleteObject(bmp);

        // Verify minimap renders dashed guidance line cleanly
        nv.hasWp=1; nv.wpX=10045; nv.wpY=20035; wcscpy(nv.wpLabel,L"ช่างตีเหล็ก");
        bi.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),MINI_W,-MINI_H,1,32,BI_RGB};
        bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&bits,NULL,0);
        assert(bmp && bits); old=SelectObject(dc,bmp);
        SetBkMode(dc,TRANSPARENT);
        miniRenderBitmap(dc,bits,&nv,0,0,88); GdiFlush();
        unsigned beforeEvent=hashRect(bits,MINI_W,0,0,MINI_W,MINI_H);
        nv.eventKind=LW_RAID;
        miniRenderBitmap(dc,bits,&nv,0,0,88);GdiFlush();
        assert(beforeEvent!=hashRect(bits,MINI_W,0,0,MINI_W,MINI_H));
        assert(nv.hasWp && nv.wpX==10045 && nv.wpY==20035);
        if(argc>1){
            char p[260];snprintf(p,sizeof p,"%s/minimap_nav.bmp",argv[1]);
            saveBmp(p,MINI_W,MINI_H,bits);
        }
        assert(miniHandleChat(L"/nav off")==1 && miniWpValid==0 && miniNavKind==NAV_NONE);
        // Verify compass bearing rotates with camera yaw (0=North -> target East is +90deg right; -90=East -> target East is 0deg ahead)
        {
            float rad0=0.f, fx0=-sinf(rad0), fy0=-cosf(rad0), rx0=-fy0, ry0=fx0;
            float relEastFacingN=compassRelAngle(100.f,0.f,fx0,fy0,rx0,ry0);
            assert(fabsf(relEastFacingN - 1.5707963f) < 0.01f);
            float radE=-90.f*0.01745329252f, fxE=-sinf(radE), fyE=-cosf(radE), rxE=-fyE, ryE=fxE;
            float relEastFacingE=compassRelAngle(100.f,0.f,fxE,fyE,rxE,ryE);
            assert(fabsf(relEastFacingE) < 0.01f);
        }
        // Verify 4-tier Difficulty scaling (Normal < Hard < Nightmare < Hell) on Ring 0 hostile mob
        {
            static BYTE mob[0x200];
            memset(mob,0,sizeof mob);
            mob[0x60]=HOSTILE;
            initMonsterConfigDefaults(&mCfg);
            mCfg.enableAffixes=0;
            float prevHp=0.f, prevAtk=0.f;
            for(unsigned d=0;d<DIFF_COUNT;d++){
                mCfg.difficulty=d;
                float hp=100.f, atk=50.f;
                applyMonsterStatBonus(mob,&hp,0,0);
                applyMonsterStatBonus(mob,&atk,1,0);
                assert(hp>prevHp && atk>prevAtk);
                prevHp=hp; prevAtk=atk;
            }
            mCfg.difficulty=DIFF_NORMAL;
            assert(hitSettings(260,268)==CMD_CFG_DIFFICULTY);
        }
        SelectObject(dc,old); DeleteObject(bmp);
    }

    DeleteDC(dc);
    puts("PASS Native UI 4.2.2: 6 resolutions, 5 button states, title badge, options/controls guard, toggle/INI and P/O/L render");
    return 0;
}
