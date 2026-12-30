#pragma once
static void initWorldSelectUI(WorldSelectUI *ws,int slot,int fromSource,const wchar_t *charSummary){
    if(!ws)return;
    memset(ws,0,sizeof *ws);
    ws->deleteConfirmIdx=-1;
    ws->lastClickIdx=-1;
    ws->selectedSlot=slot;
    ws->fromSource=fromSource;
    if(charSummary && charSummary[0]){
        wcsncpy(ws->charSummary,charSummary,95);
        ws->charSummary[95]=0;
    }
    wsLoadRegistry(&ws->reg,&wgCfg);
    int actIdx=wsFindById(&ws->reg,ws->reg.activeId);
    ws->selectedIdx=(actIdx>=0)?actIdx:0;
    ws->page=ws->selectedIdx/WS_PER_PAGE;
}

static void wsEnterCreateMode(WorldSelectUI *ws){
    if(!ws)return;
    ws->createMode=1;
    ws->focusField=1;
    ws->deleteConfirmIdx=-1;
    ws->newName[0]=0;
    ws->statusMsg[0]=0;
    initWorldGenDefaults(&ws->newWg);
    ws->newWg.enableWorldGen=1;
    ws->newWg.unrestrictedSpawn=1;
    ws->newWg.biomeMode=WG_BIOME_RING_RPG;
    ws->newWg.worldSeed=generateRandomWorldSeed();
    swprintf(ws->newSeedStr,16,L"%u",ws->newWg.worldSeed);
}

static void wsSyncSeedFromStr(WorldSelectUI *ws){
    if(!ws)return;
    if(!ws->newSeedStr[0]){ ws->newWg.worldSeed=0; return; }
    unsigned long v=wcstoul(ws->newSeedStr,NULL,10);
    if(v>999999999ul)v=999999999ul;
    ws->newWg.worldSeed=(unsigned)v;
}

static int handleWorldSelectChar(WorldSelectUI *ws,wchar_t ch){
    if(!ws || !ws->createMode || ws->switching)return 0;
    if(ws->focusField==1){
        size_t len=wcslen(ws->newName);
        if(ch==L'\b'){
            if(len>0){ ws->newName[len-1]=0; return 1; }
            return 0;
        }
        if(ch<0x20 || ch==0x7F)return 0;
        if(len>=WS_NAME_MAX)return 0;
        ws->newName[len]=ch;
        ws->newName[len+1]=0;
        return 1;
    }
    if(ws->focusField==2){
        size_t len=wcslen(ws->newSeedStr);
        if(ch==L'\b'){
            if(len>0){ ws->newSeedStr[len-1]=0; wsSyncSeedFromStr(ws); return 1; }
            return 0;
        }
        if(ch<L'0' || ch>L'9')return 0;
        if(len>=9)return 0;
        ws->newSeedStr[len]=ch;
        ws->newSeedStr[len+1]=0;
        wsSyncSeedFromStr(ws);
        return 1;
    }
    return 0;
}

static int applyWorldSelectCmd(WorldSelectUI *ws,int cmd,ULONGLONG nowMs){
    if(!ws || !cmd || ws->switching)return WS_ACT_NONE;
    if(cmd!=CMD_WS_DELETE){ ws->deleteConfirmIdx=-1; }

    int totalPages=(ws->reg.count+WS_PER_PAGE-1)/WS_PER_PAGE;
    if(totalPages<1)totalPages=1;

    if(cmd>=CMD_WS_ROW_BASE && cmd<CMD_WS_ROW_BASE+WS_PER_PAGE){
        int idx=ws->page*WS_PER_PAGE+(cmd-CMD_WS_ROW_BASE);
        if(idx>=0 && idx<ws->reg.count){
            ws->selectedIdx=idx;
            ws->createMode=0;
            ws->focusField=0;
            ws->statusMsg[0]=0;
        }
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_PAGE_PREV){
        if(ws->page>0){ ws->page--; ws->selectedIdx=ws->page*WS_PER_PAGE; ws->lastClickIdx=-1; }
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_PAGE_NEXT){
        if(ws->page+1<totalPages){ ws->page++; ws->selectedIdx=ws->page*WS_PER_PAGE; ws->lastClickIdx=-1; }
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_BACK)return WS_ACT_BACK;
    if(cmd==CMD_WS_NEW){
        if(ws->reg.count>=WS_MAX_WORLDS){
            wcscpy(ws->statusMsg,L"สร้างโลกครบสูงสุด 32 โลกแล้ว กรุณาลบโลกที่ไม่ใช้ก่อน");
            return WS_ACT_NONE;
        }
        if(ws->createMode){ ws->createMode=0; ws->focusField=0; }
        else wsEnterCreateMode(ws);
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_DELETE){
        if(ws->reg.count<=1){
            wcscpy(ws->statusMsg,L"ต้องมีอย่างน้อย 1 โลกอยู่ในรายการ");
            return WS_ACT_NONE;
        }
        int idx=ws->selectedIdx;
        if(idx<0 || idx>=ws->reg.count)return WS_ACT_NONE;
        if(strcmp(ws->reg.worlds[idx].id,"world_default")==0){
            wcscpy(ws->statusMsg,L"ไม่สามารถลบโลกหลัก (Open World) ได้");
            return WS_ACT_NONE;
        }
        if(strcmp(ws->reg.worlds[idx].id,ws->reg.activeId)==0){
            wcscpy(ws->statusMsg,L"ไม่สามารถลบโลกที่กำลังโหลดอยู่ได้ กรุณาสลับไปโลกอื่นก่อนแล้วค่อยลบ");
            return WS_ACT_NONE;
        }
        if(ws->deleteConfirmIdx==idx && nowMs<=ws->deleteConfirmUntil){
            wchar_t delName[64]; wcscpy(delName,ws->reg.worlds[idx].name);
            ws->deleteConfirmIdx=-1;
            if(wsDeleteWorld(&ws->reg,idx)){
                if(ws->selectedIdx>=ws->reg.count)ws->selectedIdx=ws->reg.count-1;
                if(ws->selectedIdx<0)ws->selectedIdx=0;
                ws->page=ws->selectedIdx/WS_PER_PAGE;
                swprintf(ws->statusMsg,96,L"ลบโลก \"%ls\" เรียบร้อยแล้ว",delName);
            }else{
                wcscpy(ws->statusMsg,L"ลบโลกไม่สำเร็จ กรุณาลองใหม่อีกครั้ง");
            }
        }else{
            ws->deleteConfirmIdx=idx;
            ws->deleteConfirmUntil=nowMs+5000ULL;
            swprintf(ws->statusMsg,96,L"คลิกปุ่ม \"ยืนยันลบ?\" อีกครั้งภายใน 5 วิ เพื่อลบโลก \"%ls\"",ws->reg.worlds[idx].name);
        }
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_ENTER){
        if(ws->reg.count>0 && ws->selectedIdx>=0 && ws->selectedIdx<ws->reg.count){
            return WS_ACT_ENTER;
        }
        return WS_ACT_NONE;
    }

    // Create World controls (Mode B)
    if(!ws->createMode)return WS_ACT_NONE;
    if(cmd==CMD_WS_CREATE_NAME){ ws->focusField=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_SEED){ ws->focusField=2; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_RAND){
        ws->newWg.worldSeed=generateRandomWorldSeed();
        ws->newWg.enableWorldGen=1;
        swprintf(ws->newSeedStr,16,L"%u",ws->newWg.worldSeed);
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_CREATE_CLEARSEED){
        ws->newWg.worldSeed=0;
        wcscpy(ws->newSeedStr,L"0");
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_CREATE_ENABLE){ ws->newWg.enableWorldGen=ws->newWg.enableWorldGen?0u:1u; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_NOOCEAN){ ws->newWg.noOcean=ws->newWg.noOcean?0u:1u; if(ws->newWg.noOcean)ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_SPAWN){ ws->newWg.unrestrictedSpawn=ws->newWg.unrestrictedSpawn?0u:1u; if(ws->newWg.unrestrictedSpawn)ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_AUTORND){ ws->newWg.autoRandomSeed=ws->newWg.autoRandomSeed?0u:1u; if(ws->newWg.autoRandomSeed)ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_BIOME_PREV){ ws->newWg.biomeMode=(ws->newWg.biomeMode+WG_BIOME_COUNT-1)%WG_BIOME_COUNT; ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_BIOME_NEXT){ ws->newWg.biomeMode=(ws->newWg.biomeMode+1)%WG_BIOME_COUNT; ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_TERR_PREV){
        unsigned p=sanitizeTerrainScale(ws->newWg.terrainScalePct);
        ws->newWg.terrainScalePct=(p==75)?150:(p==100)?75:(p==125)?100:125;
        ws->newWg.enableWorldGen=1; return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_CREATE_TERR_NEXT){
        unsigned p=sanitizeTerrainScale(ws->newWg.terrainScalePct);
        ws->newWg.terrainScalePct=(p==75)?100:(p==100)?125:(p==125)?150:75;
        ws->newWg.enableWorldGen=1; return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_CREATE_MOBS_DEC){ if(ws->newWg.extraMobSpawns>0)ws->newWg.extraMobSpawns--; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_MOBS_INC){ if(ws->newWg.extraMobSpawns<4){ws->newWg.extraMobSpawns++;ws->newWg.enableWorldGen=1;} return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_CANCEL){ ws->createMode=0; ws->focusField=0; ws->statusMsg[0]=0; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_CONFIRM){
        wsSyncSeedFromStr(ws);
        int newIdx=-1;
        if(wsCreateWorld(&ws->reg,ws->newName,&ws->newWg,&newIdx) && newIdx>=0){
            ws->selectedIdx=newIdx;
            ws->page=newIdx/WS_PER_PAGE;
            ws->createMode=0;
            ws->focusField=0;
            ws->statusMsg[0]=0;
            return WS_ACT_ENTER;
        }
        wcscpy(ws->statusMsg,L"สร้างโลกใหม่ไม่สำเร็จ กรุณาตรวจสอบสิทธิ์เขียนโฟลเดอร์ Save");
        return WS_ACT_NONE;
    }
    return WS_ACT_NONE;
}

static int handleWorldSelectKey(WorldSelectUI *ws,WPARAM vk){
    if(!ws || ws->switching)return WS_ACT_NONE;
    if(ws->createMode){
        if(vk==VK_ESCAPE){
            ws->createMode=0; ws->focusField=0; ws->statusMsg[0]=0;
            return WS_ACT_NONE;
        }
        if(vk==VK_TAB){
            ws->focusField=(ws->focusField==1)?2:1;
            return WS_ACT_NONE;
        }
        if(vk==VK_RETURN){
            return applyWorldSelectCmd(ws,CMD_WS_CREATE_CONFIRM,GetTickCount64());
        }
        return WS_ACT_NONE;
    }
    if(vk==VK_ESCAPE)return WS_ACT_BACK;
    if(vk==VK_RETURN)return applyWorldSelectCmd(ws,CMD_WS_ENTER,GetTickCount64());
    if(vk==VK_UP && ws->reg.count>0){
        if(ws->selectedIdx>0)ws->selectedIdx--;
        ws->page=ws->selectedIdx/WS_PER_PAGE;
        ws->deleteConfirmIdx=-1;
        return WS_ACT_NONE;
    }
    if(vk==VK_DOWN && ws->reg.count>0){
        if(ws->selectedIdx+1<ws->reg.count)ws->selectedIdx++;
        ws->page=ws->selectedIdx/WS_PER_PAGE;
        ws->deleteConfirmIdx=-1;
        return WS_ACT_NONE;
    }
    return WS_ACT_NONE;
}

enum {WS_IDLE,WS_MENU_WAIT,WS_LOAD_SLOT};
static struct {
    volatile LONG phase;
    int slot;
    wchar_t character[80];
    WorldProfile target;
    ULONGLONG readyAt,deadline;
} travel;
static int wpTravelBusy(void){return travel.phase!=0;}

static int g_wsPrevInMenu, g_wsLastMenuSrc, g_wsConfirmed, g_wsDryRunSwapTest;
static PendingWorldEnter g_bootPending;
static char g_wsPendingRestoreWorldId[64];

static void wsResetMenuFlowState(void){
    travel.phase=WS_IDLE;
    g_wsPrevInMenu=0; g_wsLastMenuSrc=0; g_wsConfirmed=0;
    g_wsSafeLandUntil=0; g_wsSafeLandHp=0.0f; g_wsWasDead=0; g_wsDeathWorldId[0]=0;
    g_wsLastPosSaveMs=0; g_wsHasLivePos=0;
    g_wsPendingRestoreWorldId[0]=0;
    InterlockedExchange(&g_wgMpClientBypass,0);
    memset(&g_bootPending,0,sizeof g_bootPending);
    InterlockedExchange(&g_wsPendingAction,WS_ACT_NONE);
    InterlockedExchange(&g_wsPendingMidGameOpen,0);
    InterlockedExchange(&g_wsNeedNoiseApply,0);
}

static int wsIsMultiplayerClient(BYTE *game){
    if(g_wsForceMpTest)return 1;
    if(!g_isGameExe || !game)return 0;
    int clientOnly=0;
    __try { clientOnly=(*(BYTE*)(game+0xC38)==0)?1:0; } __except(EXCEPTION_EXECUTE_HANDLER){ clientOnly=0; }
    return clientOnly;
}

static void wsFindSafeSpawnInCell(BYTE *world,unsigned cellId,int64_t *outX,int64_t *outY,int64_t *outZ){
    int ox=0, oy=0;
    wsCellOriginRegion(cellId,&ox,&oy);
    int bestRx=ox, bestRy=oy;
    int foundDry=0;
    for(int r=0; r<=6 && !foundDry; r++){
        for(int dy=-r; dy<=r && !foundDry; dy++){
            for(int dx=-r; dx<=r && !foundDry; dx++){
                if(r>0 && abs(dx)!=r && abs(dy)!=r)continue;
                int rx=ox+dx, ry=oy+dy;
                int b=queryCurrentBiome(world,rx,ry);
                if(b<0 || b!=BIOME_OCEAN){
                    bestRx=rx; bestRy=ry; foundDry=1;
                }
            }
        }
    }
    int zx=bestRx*64+32, zy=bestRy*64+32;
    int64_t bx=(int64_t)zx*64LL+32LL;
    int64_t by=(int64_t)zy*64LL+32LL;
    float h=queryZoneHeight(world,(int)bx,(int)by);
    if(outX)*outX=bx*65536LL+32768LL;
    if(outY)*outY=by*65536LL+32768LL;
    if(outZ)*outZ=(int64_t)(h+6.0f)*65536LL;
}

static void wsMovePosition(BYTE *game,BYTE *player,int64_t dx,int64_t dy,int64_t dz){
    if(!game || !player)return;
    __try {
        *(int64_t*)(player+0x10)=dx;
        *(int64_t*)(player+0x18)=dy;
        *(int64_t*)(player+0x20)=dz;
        *(float*)(player+0x34)=0.0f;
        *(float*)(player+0x38)=0.0f;
        *(float*)(player+0x3C)=0.0f;
        // Sync camera & map positions so map opens centered on the destination world
        *(int64_t*)(game+0x1DC0)=dx; *(int64_t*)(game+0x1DC8)=dy; *(int64_t*)(game+0x1DD0)=dz;
        *(int64_t*)(game+0x1DD8)=dx; *(int64_t*)(game+0x1DE0)=dy; *(int64_t*)(game+0x1DE8)=dz;
        *(int64_t*)(game+0x1E20)=dx; *(int64_t*)(game+0x1E28)=dy; *(int64_t*)(game+0x1E30)=dz;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void wsApplyTeleport(BYTE *game,BYTE *player,int64_t dx,int64_t dy,int64_t dz,int armFeatherFall){
    if(!game || !player)return;
    wsMovePosition(game,player,dx,dy,dz);
    __try {
        const int64_t DOTS_PER_REGION=4096LL*65536LL;
        *(int*)(player+0x150)=wsFloorDivI64(dx,DOTS_PER_REGION);
        *(int*)(player+0x154)=wsFloorDivI64(dy,DOTS_PER_REGION);
        if(armFeatherFall){
            float hpNow=*(float*)(player+0x180);
            g_wsSafeLandHp=(hpNow>1.0f)?hpNow:1.0f;
            g_wsSafeLandUntil=GetTickCount64()+4500ULL;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void wsBuildCharKeyFromPlayer(BYTE *game,BYTE *p,wchar_t *outKey,size_t cap){
    if(!outKey || !cap)return;
    outKey[0]=0;
    if(!game || !p)return;
    __try {
        if(!p[0x958])return;
        int n=swprintf(outKey,cap,L"slot%d-class%u-",*(int*)(game+0x2264),(unsigned)p[0x14c]);
        for(int i=0;i<16 && p[0x958+i] && (size_t)n+3<cap;i++){
            n+=swprintf(outKey+n,cap-n,L"%02X",(unsigned)p[0x958+i]);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){ outKey[0]=0; }
}

static void wsGoToStartMenu(BYTE *game);
static int wsEnterWorldWithSlot(BYTE *game,int slot);
#include "../WorldHotSwap.h"
#include "../WaveActors.h"

static int wsRequestWorldDbSwapRestart(BYTE *game,const WorldProfile *target,int slot){
    if(retouch || !game || !target || !wsIsValidId(target->id) || !g_wsGameDir[0])return 0;
    if(wsIsMultiplayerClient(game))return 0;
    if(strcmp(target->id,g_activeWorldId)==0)return 0;

    if(!g_wsDryRunSwapTest && (!owner || !IsWindow(owner)))return 0;
    // Persist live character position for the current world (only if valid non-cell Open World coords)
    if(!g_wsDryRunSwapTest){
        BYTE *world=NULL,*player=NULL;
        int64_t curX=0,curY=0,curZ=0;
        float curHp=0.0f;
        wchar_t charKey[80]={0};
        __try {
            world=*(BYTE**)(game+8);
            player=world?*(BYTE**)(world+0x448):NULL;
            if(player){
                curX=*(int64_t*)(player+0x10);
                curY=*(int64_t*)(player+0x18);
                curZ=*(int64_t*)(player+0x20);
                curHp=*(float*)(player+0x180);
                wsBuildCharKeyFromPlayer(game,player,charKey,80);
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){}
        if(player && curHp>0.0f && charKey[0] && wsPosInWorldCell(g_activeCellId,curX,curY)){
            wsSaveCharWorldPos(file,charKey,g_activeWorldId,curX,curY,curZ);
        }else if(g_wsHasLivePos && g_wsLiveCharKey[0] && strcmp(g_wsLiveWorldId,g_activeWorldId)==0 && wsPosInWorldCell(g_activeCellId,g_wsLiveX,g_wsLiveY)){
            wsSaveCharWorldPos(file,g_wsLiveCharKey,g_activeWorldId,g_wsLiveX,g_wsLiveY,g_wsLiveZ);
        }
    }

    if(!wsSavePendingEnter(file,slot,target->id,wsNowUnixSec()))return 0;

    char lastPlayed[24]={0};
    wsFormatNow(lastPlayed,sizeof lastPlayed);
    WorldGenConfig nextWg;
    wsProfileToWorldGen(target,&nextWg);
    nextWg.autoRandomSeed=0u;

    wsEnsureWorldsDir();
    wchar_t swapExe[MAX_PATH], reqPath[MAX_PATH];
    swprintf(swapExe,MAX_PATH,L"%ls\\Mods\\ThaiRPG-Swap.exe",g_wsGameDir);
    swprintf(reqPath,MAX_PATH,L"%ls\\Save\\ThaiRPG_Worlds\\swap_req.ini",g_wsGameDir);

    wchar_t b[32], oldIdW[80]={0}, tgtIdW[80]={0}, lpW[40]={0};
    MultiByteToWideChar(CP_UTF8,0,g_activeWorldId,-1,oldIdW,79);
    MultiByteToWideChar(CP_UTF8,0,target->id,-1,tgtIdW,79);
    MultiByteToWideChar(CP_UTF8,0,lastPlayed,-1,lpW,39);

    int wok=1;
    DeleteFileW(reqPath);
    swprintf(b,32,L"%lu",(unsigned long)GetCurrentProcessId());
    wok &= WritePrivateProfileStringW(L"Swap",L"Pid",b,reqPath)!=0;
    wok &= WritePrivateProfileStringW(L"Swap",L"GameDir",g_wsGameDir,reqPath)!=0;
    wok &= WritePrivateProfileStringW(L"Swap",L"OldId",oldIdW,reqPath)!=0;
    wok &= WritePrivateProfileStringW(L"Swap",L"TargetId",tgtIdW,reqPath)!=0;
    wok &= WritePrivateProfileStringW(L"Swap",L"LastPlayed",lpW,reqPath)!=0;
    // Launch cubeworld.exe directly (UseSteam=0) for fast ~2-3s restart without waiting on steam:// timeout
    wok &= WritePrivateProfileStringW(L"Swap",L"UseSteam",g_wsDryRunSwapTest?L"2":L"0",reqPath)!=0;
    swprintf(b,32,L"%u",nextWg.enableWorldGen?1u:0u); wok &= WritePrivateProfileStringW(L"Swap",L"EnableWorldGen",b,reqPath)!=0;
    swprintf(b,32,L"%u",nextWg.noOcean?1u:0u);        wok &= WritePrivateProfileStringW(L"Swap",L"NoOcean",b,reqPath)!=0;
    swprintf(b,32,L"%u",nextWg.unrestrictedSpawn?1u:0u); wok &= WritePrivateProfileStringW(L"Swap",L"UnrestrictedSpawn",b,reqPath)!=0;
    swprintf(b,32,L"%u",min(nextWg.biomeMode,(unsigned)(WG_BIOME_COUNT-1))); wok &= WritePrivateProfileStringW(L"Swap",L"BiomeMode",b,reqPath)!=0;
    swprintf(b,32,L"%u",sanitizeTerrainScale(nextWg.terrainScalePct)); wok &= WritePrivateProfileStringW(L"Swap",L"TerrainScalePct",b,reqPath)!=0;
    swprintf(b,32,L"%u",min(nextWg.extraMobSpawns,4u)); wok &= WritePrivateProfileStringW(L"Swap",L"ExtraMobSpawns",b,reqPath)!=0;
    swprintf(b,32,L"%u",min(nextWg.worldSeed,999999999u)); wok &= WritePrivateProfileStringW(L"Swap",L"WorldSeed",b,reqPath)!=0;
    swprintf(b,32,L"%u",nextWg.autoRandomSeed?1u:0u); wok &= WritePrivateProfileStringW(L"Swap",L"AutoRandomSeed",b,reqPath)!=0;
    if(!wok){
        DeleteFileW(reqPath);
        wsClearPendingEnter(file);
        return 0;
    }

    if(!g_wsDryRunSwapTest){
        DWORD attr=GetFileAttributesW(swapExe);
        if(attr==INVALID_FILE_ATTRIBUTES || (attr&FILE_ATTRIBUTE_DIRECTORY)){
            DeleteFileW(reqPath);
            wsClearPendingEnter(file);
            report("worldselect swap exe missing",1);
            return 0;
        }
        wchar_t cmdLine[MAX_PATH*2];
        swprintf(cmdLine,MAX_PATH*2,L"\"%ls\" \"%ls\"",swapExe,reqPath);
        STARTUPINFOW si={0}; si.cb=sizeof si;
        PROCESS_INFORMATION pi={0};
        // Native GUI-subsystem (-mwindows) helper launched cleanly with CREATE_NEW_PROCESS_GROUP
        // (never combine CREATE_NO_WINDOW | DETACHED_PROCESS!)
        if(!CreateProcessW(swapExe,cmdLine,NULL,NULL,FALSE,CREATE_NEW_PROCESS_GROUP,NULL,g_wsGameDir,&si,&pi)){
            DeleteFileW(reqPath);
            wsClearPendingEnter(file);
            report("worldselect swap launch failed",(unsigned)GetLastError());
            return 0;
        }
        // Confirm helper is alive before closing Cube World
        DWORD ec=0;
        Sleep(80);
        if(GetExitCodeProcess(pi.hProcess,&ec) && ec!=STILL_ACTIVE){
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            DeleteFileW(reqPath);
            wsClearPendingEnter(file);
            report("worldselect swap exited early",ec);
            return 0;
        }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);

        wchar_t msg[200];
        swprintf(msg,200,L"[ThaiRPG] กำลังบันทึกและสลับไปยังไฟล์โลก \"%ls\" (เกมจะเปิดใหม่ให้อัตโนมัติ)...",target->name);
        queueChat(msg,0.45f,0.95f,0.75f);
        report("worldselect db swap requested",nextWg.worldSeed);
        if(owner)PostMessageW(owner,WM_CLOSE,0,0);
    }
    return 1;
}

static int wsSwitchToWorldInstant(BYTE *game,const WorldProfile *target,WorldRegistry *reg){
    if(retouch || !game || !target || !wsIsValidId(target->id))return 0;
    if(wsIsMultiplayerClient(game))return 0;

    BYTE *world=NULL,*player=NULL;
    int64_t curX=0,curY=0,curZ=0;
    float curHp=0.0f;
    wchar_t charKey[80]={0};
    __try {
        world=*(BYTE**)(game+8);
        player=world?*(BYTE**)(world+0x448):NULL;
        if(player){
            curX=*(int64_t*)(player+0x10);
            curY=*(int64_t*)(player+0x18);
            curZ=*(int64_t*)(player+0x20);
            curHp=*(float*)(player+0x180);
            wsBuildCharKeyFromPlayer(game,player,charKey,80);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    if(!charKey[0]){
        AcquireSRWLockShared(&lock);
        wcsncpy(charKey,state.key,79); charKey[79]=0;
        ReleaseSRWLockShared(&lock);
    }

    g_wsWasDead=0; g_wsDeathWorldId[0]=0;

    int sameWorld=(strcmp(target->id,g_activeWorldId)==0);
    // Save current position ONLY to the actual world cell that (curX, curY) belongs to (prevents cross-character clobbering!)
    if(player && curHp>0.0f && charKey[0]){
        const int64_t DOTS_PER_REGION=4096LL*65536LL;
        int curRx=wsFloorDivI64(curX,DOTS_PER_REGION);
        int curRy=wsFloorDivI64(curY,DOTS_PER_REGION);
        const char *actualWorldId=NULL;
        if(reg){
            int ai=wsFindWorldByRegion(reg,curRx,curRy);
            if(ai>=0)actualWorldId=reg->worlds[ai].id;
        }else if(wsPosInWorldCell(g_activeCellId,curX,curY)){
            actualWorldId=g_activeWorldId;
        }
        if(actualWorldId && wsIsValidId(actualWorldId)){
            wsSaveCharWorldPos(file,charKey,actualWorldId,curX,curY,curZ);
        }
    }

    // Apply target world's WorldGen, 163 terrain noise constants & 77 seeded_rand_buf ints live!
    // NOTE: Do NOT call wsSyncActiveWorldGen(reg, &wgCfg) here — every real WorldGen edit
    // ([O] Settings, autoRandomSeed) already persists to worlds.json, whereas Start Menu entry
    // pre-loads wgCfg with target's settings before wsEnterWorldWithSlot!
    WorldGenConfig nextWg;
    wsProfileToWorldGen(target,&nextWg);
    wgCfg=nextWg;
    saveWorldGenConfig(file,&wgCfg);
    unsigned effSeed=wgCfg.enableWorldGen?wgCfg.worldSeed:0u;
    wgApplySeedTerrain(game,effSeed);
    g_spawnUnlockReady=applyUnrestrictedSpawnPatch(wgCfg.enableWorldGen && wgCfg.unrestrictedSpawn);

    strncpy(g_activeWorldId,target->id,sizeof(g_activeWorldId)-1);
    g_activeWorldId[sizeof(g_activeWorldId)-1]=0;
    g_activeCellId=target->cellId;

    if(reg){
        strncpy(reg->activeId,target->id,sizeof(reg->activeId)-1);
        reg->activeId[sizeof(reg->activeId)-1]=0;
        int ti=wsFindById(reg,target->id);
        if(ti>=0)wsFormatNow(reg->worlds[ti].lastPlayed,sizeof reg->worlds[ti].lastPlayed);
        wsSaveRegistry(reg);
    }

    // Lock HomeRegion immediately so biome hooks & Ring 0 are exact from frame 0!
    // Custom Seed Worlds (cellId > 0) always anchor Ring 0 to cell origin (ox, oy) across all characters.
    AcquireSRWLockExclusive(&lock);
    if(target->cellId>0u){
        int ox=0, oy=0;
        wsCellOriginRegion(target->cellId,&ox,&oy);
        state.hasHome=1; state.homeX=ox; state.homeY=oy;
        if(charKey[0]){
            State homeSave={0};
            wcsncpy(homeSave.key,charKey,79);
            homeSave.hasHome=1; homeSave.homeX=ox; homeSave.homeY=oy;
            saveHomeRegion(&homeSave);
        }
        wgSetActiveCellBounds(target->cellId,ox,oy,WS_CELL_RADIUS_REGIONS);
        InterlockedExchange(&g_wgHomeX,(LONG)ox);
        InterlockedExchange(&g_wgHomeY,(LONG)oy);
        InterlockedExchange(&g_wgHomeValid,1);
    }else{
        wgSetActiveCellBounds(0u,0,0,0);
        State homeProbe={0};
        if(charKey[0]){
            wcsncpy(homeProbe.key,charKey,79);
            loadHomeRegion(&homeProbe);
        }
        state.hasHome=homeProbe.hasHome; state.homeX=homeProbe.homeX; state.homeY=homeProbe.homeY;
        if(homeProbe.hasHome){
            InterlockedExchange(&g_wgHomeX,(LONG)homeProbe.homeX);
            InterlockedExchange(&g_wgHomeY,(LONG)homeProbe.homeY);
            InterlockedExchange(&g_wgHomeValid,1);
        }else{
            InterlockedExchange(&g_wgHomeValid,0);
        }
    }
    ReleaseSRWLockExclusive(&lock);

    // Resolve destination coordinates in target cell:
    // If already standing inside target->cellId, keep live/characters.db position (NO backwards rubber-banding!)
    if(player){
        int64_t dx=curX, dy=curY, dz=curZ;
        int needTeleport=0;
        if(wsPosInWorldCell(target->cellId,curX,curY)){
            needTeleport=0;
            if(charKey[0] && curHp>0.0f)wsSaveCharWorldPos(file,charKey,target->id,curX,curY,curZ);
        }else if(charKey[0] && wsLoadCharWorldPos(file,charKey,target->id,&dx,&dy,&dz) && wsPosInWorldCell(target->cellId,dx,dy)){
            needTeleport=1;
        }else{
            wsFindSafeSpawnInCell(world,target->cellId,&dx,&dy,&dz);
            needTeleport=1;
        }
        if(needTeleport){
            wsApplyTeleport(game,player,dx,dy,dz,1);
        }
    }

    wchar_t chatBuf[200];
    if(effSeed>0)
        swprintf(chatBuf,200,L"[ThaiRPG] เข้าสู่โลก \"%ls\" (Seed %u • %ls) แล้ว!",target->name,effSeed,wgBiomeModeLabel(wgCfg.biomeMode));
    else
        swprintf(chatBuf,200,L"[ThaiRPG] เข้าสู่โลก \"%ls\" (Open World) แล้ว!",target->name);
    queueChat(chatBuf,0.45f,0.95f,0.75f);
    queueSound(SFX_SKILL_UP);
    report("worldselect instant switch",effSeed);
    return 1;
}

static void setNodeVisible(BYTE *node,int vis){
    if(!node)return;
    __try {
        BYTE *display=*(BYTE**)(node+0x68);
        if(!display)return;
        unsigned frame=*(unsigned*)(display+0xac);
        int *data=*(int**)(display+0xe0), *end=*(int**)(display+0xe8);
        if(data && frame<65536 && (uintptr_t)end>(uintptr_t)(data+frame)){
            data[frame]=vis?1:0;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void wsGoToStartMenu(BYTE *game){
    if(!game)return;
    if(g_isGameExe && g_gameBase){
        __try {
            typedef void (*GoStartFn)(void*);
            ((GoStartFn)(g_gameBase+0x9FDF0))(game);
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    __try {
        setNodeVisible(*(BYTE**)(game+0x118+0x00),1); // startmenu_node
        setNodeVisible(*(BYTE**)(game+0x118+0x18),0); // character_selection_node
        setNodeVisible(*(BYTE**)(game+0x118+0x58),0); // character_creation_node
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static int wsEnterWorldWithSlot(BYTE *game,int slot){
    if(!game)return 0;
    int ok=1;
    __try {
        applyWorldSeedOnMenu(game);
        if(slot>=0)*(int*)(game+0x2264)=slot;
        if(g_isGameExe && g_gameBase){
            BYTE *world=*(BYTE**)(game+8);
            BYTE *player=world?*(BYTE**)(world+0x448):NULL;
            if(!world || !player)return 0;
            typedef void (*LoadCharFn)(void*,int,void*);
            ((LoadCharFn)(g_gameBase+0x9BB20))(game,slot,player);
        }
        if(travel.phase==WS_LOAD_SLOT){
            BYTE *world=hsClientWorld(game);
            if(!world)return 0;
            BYTE *player=*(BYTE**)(world+HS_WORLD_LOCAL);
            if(!player || !player[0x958])return 0;
            wchar_t key[80]={0};
            int64_t x,y,z;
            wsBuildCharKeyFromPlayer(game,player,key,80);
            if(!key[0] || (travel.character[0] && wcscmp(key,travel.character)))return 0;
            if(!wsLoadCharWorldPos(file,key,travel.target.id,&x,&y,&z) ||
               !wsPosInWorldCell(travel.target.cellId,x,y))
                wsFindSafeSpawnInCell(world,travel.target.cellId,&x,&y,&z);
            wsApplyTeleport(game,player,x,y,z,1);
        }
        if(g_isGameExe && g_gameBase){
            BYTE *world=hsClientWorld(game);
            typedef void (*WorldEnterFn)(void*);
            *(float*)(game+0x1DB4)=8.0f; // camera_distance
            *(float*)(game+0x1DB8)=8.0f; // target_camera_distance
            // Match native Continue: dismiss the menu before world initialization.
            setNodeVisible(*(BYTE**)(game+0x118),0);
            ((WorldEnterFn)(g_gameBase+0x2E0B50))(world);
        }
        setNodeVisible(*(BYTE**)(game+0x118+0x00),0); // startmenu_node
        setNodeVisible(*(BYTE**)(game+0x118+0x08),1); // startmenu_buttons_node
        setNodeVisible(*(BYTE**)(game+0x118+0x18),0); // character_selection_node
        setNodeVisible(*(BYTE**)(game+0x118+0x58),0); // character_creation_node
    }__except(EXCEPTION_EXECUTE_HANDLER){ ok=0; }
    return ok;
}

static int wsCheckSavedSlotBounds(BYTE *game,int slot){
    if(slot<0 || slot>256)return 0;
    if(!g_isGameExe)return 1;
    int ok=0;
    __try {
        void **beg=*(void***)(game+0x1778);
        void **end=*(void***)(game+0x1780);
        if(beg && end>beg && (size_t)slot<(size_t)(end-beg))ok=1;
    }__except(EXCEPTION_EXECUTE_HANDLER){ ok=0; }
    return ok;
}

static const wchar_t *wsClassNameTh(unsigned cls){
    switch(cls){
        case CLS_WARRIOR: return L"นักรบ";
        case CLS_RANGER:  return L"เรนเจอร์";
        case CLS_MAGE:    return L"นักเวท";
        case CLS_ROGUE:   return L"โจร";
        default:          return L"นักผจญภัย";
    }
}

static void wsBuildCharSummary(BYTE *game,int slot,wchar_t *out,size_t cap){
    if(!out || !cap)return;
    out[0]=0;
    unsigned cls=0, sp=0, lv=0;
    __try {
        BYTE *world=game?*(BYTE**)(game+8):NULL;
        BYTE *p=world?*(BYTE**)(world+0x448):NULL;
        if(p && p[0x958]){
            cls=p[0x14c];
            sp=p[0x14d]?1u:0u;
            lv=*(unsigned*)(p+0x144);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    if(cls>=1 && cls<=4 && lv>0 && lv<=MAX_LEVEL){
        swprintf(out,cap,L"ตัวละครช่อง #%d • %ls (%ls) Lv.%u",slot+1,wsClassNameTh(cls),specTitle(cls,sp),lv);
    }else if(slot>=0){
        swprintf(out,cap,L"ตัวละครช่อง #%d • เลือกโลกที่ต้องการเข้าเล่น",slot+1);
    }else{
        wcscpy(out,L"เลือกโลกที่ต้องการเล่นต่อ หรือสร้างโลกใหม่");
    }
}

// A menu boundary keeps the previous player and zone pointers out of the
// new session. Never quit the process or fall back to a file-only switch.
static int warpLoading(void);
static int wsBeginTravel(BYTE *game,const WorldProfile *target,int slot,int midgame){
    if(midgame && warpLoading())return 0;
    if(!game || !target || travel.phase || retouch || !wsIsValidId(target->id) ||
       !strcmp(target->id,g_activeWorldId) || slot<0 || slot>256 ||
       (midgame && wsIsMultiplayerClient(game)))return 0;
    if(g_isGameExe && !g_origZoneGen)return 0;
    WorldRegistry reg;
    if(!wsLoadRegistry(&reg,&wgCfg) || strcmp(reg.activeId,g_activeWorldId) ||
       wsFindById(&reg,target->id)<0)return 0;
    travel.character[0]=0;
    if(midgame){
        BYTE *world=hsClientWorld(game);
        BYTE *p=world?*(BYTE**)(world+HS_WORLD_LOCAL):NULL;
        if(!p || *(int*)(game+0x2264)!=slot || !(*(float*)(p+0x180)>0))return 0;
        wchar_t key[80]={0};
        wsBuildCharKeyFromPlayer(game,p,key,80);
        int64_t x=*(int64_t*)(p+0x10),y=*(int64_t*)(p+0x18),z=*(int64_t*)(p+0x20);
        if(!key[0] || !wsPosInWorldCell(g_activeCellId,x,y))return 0;
        wcscpy(travel.character,key);
        wsSaveCharWorldPos(file,key,g_activeWorldId,x,y,z);
        int64_t a,b,c;
        if(!wsLoadCharWorldPos(file,key,g_activeWorldId,&a,&b,&c) || a!=x || b!=y || c!=z)return 0;
        // Still on the game thread with a validated live player. Never write via a cached old player after travel.
        AcquireSRWLockExclusive(&lock);
        hitReset();lwReset();sneakReset(p);
        ancientReset();
        awakenVisualsRestore(&g_awakenVis,p);
        state.activeUntil=0;
        InterlockedExchange(&pendingSpiritCmd,0);
        InterlockedExchange(&pendingP4Cmd,0);
        ReleaseSRWLockExclusive(&lock);
        waveTick(game,NULL);
    }
    travel.target=*target;
    travel.slot=slot;
    travel.phase=WS_MENU_WAIT;
    travel.readyAt=GetTickCount64()+350;
    travel.deadline=travel.readyAt+10000;
    g_wsHasLivePos=0;g_wsSafeLandUntil=0;g_wsWasDead=0;
    g_wsPendingRestoreWorldId[0]=0;
    InterlockedExchange(&pendingNova,0);
    InterlockedExchange(&pendingSkillZ,0);
    InterlockedExchange(&pendingActiveSkill,0);
    InterlockedExchange(&g_wsPendingMidGameOpen,0);
    InterlockedExchange(&inWorld,0);
    InterlockedExchange(&needCursorRestore,1);
    if(!menuVisible(game))wsGoToStartMenu(game);
    else {
        setNodeVisible(*(BYTE**)(game+0x118),1);
        setNodeVisible(*(BYTE**)(game+0x118+0x18),0);
        setNodeVisible(*(BYTE**)(game+0x118+0x58),0);
    }
    setNodeVisible(*(BYTE**)(game+0x118+8),0);
    report("world travel leaving slot",slot);
    return 1;
}

static void wsEndTravel(BYTE *game,int success){
    travel.phase=WS_IDLE;
    opened=PANEL_NONE;
    g_wsConfirmed=success;
    g_wsPrevInMenu=!success;
    InterlockedExchange(&g_wsPendingAction,WS_ACT_NONE);
    InterlockedExchange(&needCursorRestore,1);
    InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);
    if(!success){
        setNodeVisible(*(BYTE**)(game+0x118),1);
        setNodeVisible(*(BYTE**)(game+0x118+8),1);
        report("world travel stopped in menu",travel.slot);
        return;
    }
    wchar_t msg[160];
    swprintf(msg,160,L"[ThaiRPG] เข้าสู่โลก %ls แล้ว",travel.target.name);
    queueChat(msg,.45f,.95f,.75f);
    InterlockedExchange(&wsCheckMob,1);
    InterlockedExchange(&wsCheckNpc,1);
    wsTravelProbe=GetTickCount64()+5000;
    InterlockedExchange(&wsCheckInteract,1);
    InterlockedExchange(&wsInteractDiagBudget,16);
    InterlockedExchange(&wsPrevDiE,0);
    InterlockedExchange(&wsPrevWmE,0);
    report("world travel entered slot",travel.slot);
    report("world travel active cell",g_activeCellId);
}

static void wsAdvanceTravel(BYTE *game,int startVis,int (*swapDb)(BYTE*,const WorldProfile*)){
    ULONGLONG now=GetTickCount64();
    if(now>travel.deadline){wsEndTravel(game,0);return;}
    if(!startVis || now<travel.readyAt || g_wsHotSwapBusy || g_hsWorldsLocked)return;
    if(travel.phase==WS_MENU_WAIT){
        if(!swapDb(game,&travel.target)){wsEndTravel(game,0);return;}
        hsSyncHomeForActiveWorld(game,&travel.target);
        setSpawnBoostWorld(g_activeWorldId);
        wgApplySeedTerrain(game,wgCfg.enableWorldGen?wgCfg.worldSeed:0u);
        travel.phase=WS_LOAD_SLOT;
        travel.readyAt=GetTickCount64()+150;
        travel.deadline=travel.readyAt+10000;
        return;
    }
    InterlockedExchange(&g_wgInMenu,0);
    InterlockedExchange(&wsCheckZone,1);
    int ok=wsEnterWorldWithSlot(game,travel.slot);
    if(!ok)InterlockedExchange(&wsCheckZone,0);
    if(!ok)InterlockedExchange(&g_wgInMenu,1);
    wsEndTravel(game,ok);
}

static void processWorldSelectTick(BYTE *game){
    if(retouch || !game)return;
    BYTE *startNode=NULL,*startBtns=NULL,*charNode=NULL,*createNode=NULL;
    __try {
        startNode =*(BYTE**)(game+0x118+0x00);
        startBtns =*(BYTE**)(game+0x118+0x08);
        charNode  =*(BYTE**)(game+0x118+0x18);
        createNode=*(BYTE**)(game+0x118+0x58);
    }__except(EXCEPTION_EXECUTE_HANDLER){ return; }

    int startVis =nodeVisible(startNode);
    int charVis  =nodeVisible(charNode);
    int createVis=nodeVisible(createNode);
    int inMenuNow=menuVisible(game);
    InterlockedExchange(&g_wgInMenu,inMenuNow?1:0);

    if(travel.phase){wsAdvanceTravel(game,startVis,hsHotSwapWorldDb);return;}

    // Apply live terrain noise update requested from [O] Settings
    if(InterlockedExchange(&g_wsNeedNoiseApply,0) && !wsIsMultiplayerClient(game)){
        wgApplySeedTerrain(game,wgCfg.enableWorldGen?wgCfg.worldSeed:0u);
    }

    // Multiplayer client guard: restore vanilla terrain noise, bypass WorldGen hooks & block local world switching
    if(!inMenuNow && wsIsMultiplayerClient(game)){
        InterlockedExchange(&g_wgMpClientBypass,1);
        if(g_appliedTerrainSeed!=0u)wgApplySeedTerrain(game,0u);
        if(opened==PANEL_WORLDS){
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS)opened=PANEL_NONE;
            ReleaseSRWLockExclusive(&panelLock);
            InterlockedExchange(&needCursorRestore,1);
        }
        if(InterlockedExchange(&g_wsPendingMidGameOpen,0)){
            queueChat(L"[ThaiRPG] ไม่สามารถสลับโลกขณะเข้าร่วมห้องเพื่อนได้",1.0f,0.65f,0.35f);
        }
        return;
    }
    InterlockedExchange(&g_wgMpClientBypass,0);

    // 1. Legacy boot PendingEnter auto-enter (if triggered externally)
    if(g_bootPending.active && startVis && opened==PANEL_NONE){
        int slot=g_bootPending.slot;
        int idMatches=(strcmp(g_bootPending.worldId,g_activeWorldId)==0);
        if(!idMatches || !wsCheckSavedSlotBounds(game,slot)){
            g_bootPending.active=0;
            wsClearPendingEnter(file);
        }else if(wsEnterWorldWithSlot(game,slot)){
            strncpy(g_wsPendingRestoreWorldId,g_bootPending.worldId,sizeof(g_wsPendingRestoreWorldId)-1);
            g_wsPendingRestoreWorldId[sizeof(g_wsPendingRestoreWorldId)-1]=0;
            g_bootPending.active=0;
            wsClearPendingEnter(file);
            g_wsConfirmed=1;
            g_wsPrevInMenu=0;
            report("worldselect auto-entered slot",(unsigned)slot);
            return;
        }
    }

    // 2. Mid-game World Switcher request (/world chat or [O] Settings button)
    if(!inMenuNow && opened==PANEL_NONE && InterlockedExchange(&g_wsPendingMidGameOpen,0)){
        int slot=0;
        __try { slot=*(int*)(game+0x2264); } __except(EXCEPTION_EXECUTE_HANDLER){ slot=0; }
        wchar_t summary[96];
        wsBuildCharSummary(game,slot,summary,96);
        AcquireSRWLockExclusive(&panelLock);
        initWorldSelectUI(&ui.ws,slot,3,summary); // fromSource == 3 (mid-game)
        ui.mode=PANEL_WORLDS;
        ui.hover=0; ui.mx=WW/2; ui.my=WH/2; ui.showMouse=1;
        panelRect[2]=0.0f;
        opened=PANEL_WORLDS;
        ReleaseSRWLockExclusive(&panelLock);
        InterlockedExchange(&needCursorRelease,1);
        report("worldselect opened midgame",3);
        return;
    }

    // 3. Process queued actions while PANEL_WORLDS is open
    if(opened==PANEL_WORLDS){
        LONG act=InterlockedExchange(&g_wsPendingAction,WS_ACT_NONE);
        if(act==WS_ACT_BACK){
            int fromSrc=0;
            AcquireSRWLockExclusive(&panelLock);
            fromSrc=ui.ws.fromSource;
            opened=PANEL_NONE;
            ReleaseSRWLockExclusive(&panelLock);
            InterlockedExchange(&needCursorRestore,1);
            if(fromSrc==3)return; // Mid-game: return straight to gameplay!
            g_wsConfirmed=0;
            setNodeVisible(startBtns,1);
            if(fromSrc!=0){
                setNodeVisible(startNode,0);
                setNodeVisible(createNode,0);
                setNodeVisible(charNode,1);
                g_wsLastMenuSrc=1;
            }else{
                setNodeVisible(charNode,0);
                setNodeVisible(createNode,0);
                setNodeVisible(startNode,1);
                g_wsLastMenuSrc=0;
            }
            g_wsPrevInMenu=1;
            return;
        }
        if(act==WS_ACT_ENTER){
            WorldProfile target={0};
            WorldRegistry regCopy={0};
            int slot=0, fromSrc=0, valid=0;
            AcquireSRWLockExclusive(&panelLock);
            if(ui.ws.reg.count>0 && ui.ws.selectedIdx>=0 && ui.ws.selectedIdx<ui.ws.reg.count){
                target=ui.ws.reg.worlds[ui.ws.selectedIdx];
                regCopy=ui.ws.reg;
                slot=ui.ws.selectedSlot;
                fromSrc=ui.ws.fromSource;
                valid=1;
                opened=PANEL_NONE;
            }
            ReleaseSRWLockExclusive(&panelLock);

            if(!valid)return;
            InterlockedExchange(&needCursorRestore,1);
            // Alpha-style separate world.db swap when switching to a different world
            if(strcmp(target.id,g_activeWorldId)!=0){
                if(wsBeginTravel(game,&target,slot,fromSrc==3)){
                    return;
                }
                queueChat(L"[ThaiRPG] ไม่สามารถสลับไฟล์โลกได้ กรุณาลองใหม่อีกครั้ง",1.0f,0.42f,0.42f);
                return;
            }
            if(fromSrc==3 && strcmp(target.id,g_activeWorldId)==0){
                return; // Mid-game: already inside this world!
            }
            if(fromSrc!=3){
                // Apply target seed/noise/unrestrictedSpawn BEFORE CW_2E0B50 / MaybeLoadCharacter!
                WorldGenConfig savedOldWg=wgCfg;
                WorldGenConfig preWg;
                wsProfileToWorldGen(&target,&preWg);
                wgCfg=preWg;
                wgApplySeedTerrain(game,wgCfg.enableWorldGen?wgCfg.worldSeed:0u);
                g_spawnUnlockReady=applyUnrestrictedSpawnPatch(wgCfg.enableWorldGen && wgCfg.unrestrictedSpawn);
                setNodeVisible(startBtns,1);
                if(!wsEnterWorldWithSlot(game,slot)){
                    wgCfg=savedOldWg;
                    wgApplySeedTerrain(game,wgCfg.enableWorldGen?wgCfg.worldSeed:0u);
                    g_spawnUnlockReady=applyUnrestrictedSpawnPatch(wgCfg.enableWorldGen && wgCfg.unrestrictedSpawn);
                    return;
                }
                g_wsConfirmed=1;
                g_wsPrevInMenu=0;
            }
            // Same-world entry or legacy cell-mode instant switch
            wsSwitchToWorldInstant(game,&target,&regCopy);
            return;
        }
        // Keep background menu paused cleanly while PANEL_WORLDS is visible from menu
        int fromSrc=0;
        AcquireSRWLockShared(&panelLock);
        fromSrc=ui.ws.fromSource;
        ReleaseSRWLockShared(&panelLock);
        if(fromSrc!=3){
            setNodeVisible(startNode,1);
            setNodeVisible(startBtns,0);
        }
        return;
    }

    // 4. Track menu state & intercept Continue / Character Select / Character Creation -> Gameplay
    if(inMenuNow){
        if(!g_wsPrevInMenu && g_wsHasLivePos && g_wsLiveCharKey[0] && wsIsValidId(g_wsLiveWorldId)){
            wsSaveCharWorldPos(file,g_wsLiveCharKey,g_wsLiveWorldId,g_wsLiveX,g_wsLiveY,g_wsLiveZ);
        }
        g_wsHasLivePos=0;
        g_wsWasDead=0; g_wsDeathWorldId[0]=0;
        InterlockedExchange(&g_wsPendingMidGameOpen,0);
        g_wsConfirmed=0;
        g_wsPrevInMenu=1;
        if(createVis)g_wsLastMenuSrc=2;
        else if(charVis)g_wsLastMenuSrc=1;
        else if(startVis)g_wsLastMenuSrc=0;
        return;
    }

    if(g_wsPrevInMenu && !g_wsConfirmed){
        int slot=0;
        __try { slot=*(int*)(game+0x2264); } __except(EXCEPTION_EXECUTE_HANDLER){ slot=0; }
        wchar_t summary[96];
        wsBuildCharSummary(game,slot,summary,96);

        wsGoToStartMenu(game);
        setNodeVisible(startNode,1);
        setNodeVisible(startBtns,0);
        setNodeVisible(charNode,0);
        setNodeVisible(createNode,0);

        AcquireSRWLockExclusive(&panelLock);
        initWorldSelectUI(&ui.ws,slot,g_wsLastMenuSrc,summary);
        ui.mode=PANEL_WORLDS;
        ui.hover=0; ui.mx=WW/2; ui.my=WH/2; ui.showMouse=1;
        panelRect[2]=0.0f;
        opened=PANEL_WORLDS;
        ReleaseSRWLockExclusive(&panelLock);
        InterlockedExchange(&needCursorRelease,1);

        g_wsPrevInMenu=1;
        report("worldselect opened",(unsigned)g_wsLastMenuSrc);
        return;
    }

    // 5. In-World Runtime Guards: Feather-Fall Safe Landing, Position Auto-Save, Database-bound Respawn
    BYTE *world=NULL,*player=NULL;
    __try {
        world=*(BYTE**)(game+8);
        player=world?*(BYTE**)(world+0x448):NULL;
    }__except(EXCEPTION_EXECUTE_HANDLER){ return; }
    if(!world || !player)return;

    ULONGLONG now=GetTickCount64();
    // 5a. Feather-fall safe landing guard
    if(g_wsSafeLandUntil && now<g_wsSafeLandUntil){
        __try {
            float *vz=(float*)(player+0x3C);
            if(*vz<-2.5f)*vz=-2.5f;
            float *hpPtr=(float*)(player+0x180);
            if(*hpPtr>0.0f && *hpPtr<g_wsSafeLandHp)*hpPtr=g_wsSafeLandHp;
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }else if(g_wsSafeLandUntil){
        g_wsSafeLandUntil=0;
    }

    // 5b. Read live position & HP
    int64_t px=0,py=0,pz=0;
    float hpNow=0.0f;
    __try {
        px=*(int64_t*)(player+0x10);
        py=*(int64_t*)(player+0x18);
        pz=*(int64_t*)(player+0x20);
        hpNow=*(float*)(player+0x180);
    }__except(EXCEPTION_EXECUTE_HANDLER){ return; }

    // The open database owns the profile. A newly loaded character can
    // still carry coordinates from a different file, even after respawn.
    if(wsIsMultiplayerClient(game))return;
    int pendingRestore=g_wsPendingRestoreWorldId[0] &&
        strcmp(g_wsPendingRestoreWorldId,g_activeWorldId)==0;
    if(hpNow>0.0f && player[0x958] &&
       (pendingRestore || !wsPosInWorldCell(g_activeCellId,px,py))){
        wchar_t key[80]={0};
        int64_t x=0,y=0,z=0;
        wsBuildCharKeyFromPlayer(game,player,key,80);
        int saved=key[0] && wsLoadCharWorldPos(file,key,g_activeWorldId,&x,&y,&z) &&
                  wsPosInWorldCell(g_activeCellId,x,y);
        if(saved || !wsPosInWorldCell(g_activeCellId,px,py)){
            if(!saved)wsFindSafeSpawnInCell(world,g_activeCellId,&x,&y,&z);
            wsApplyTeleport(game,player,x,y,z,1);
            px=x;py=y;pz=z;
        }
        if(pendingRestore){
            g_wsPendingRestoreWorldId[0]=0;
            report("worldselect restored cell",g_activeCellId);
            queueChat(saved?L"[ThaiRPG] กลับสู่ตำแหน่งเดิมของโลกที่เลือกแล้ว":L"[ThaiRPG] เข้าสู่จุดเกิดของโลกที่เลือกแล้ว",0.45f,0.95f,0.75f);
        }
    }

    // Ensure initial noise patch matches active world on first in-world tick
    unsigned wantSeed=wgCfg.enableWorldGen?wgCfg.worldSeed:0u;
    if(g_appliedTerrainSeed!=wantSeed){
        wgApplySeedTerrain(game,wantSeed);
    }

    if(hpNow<=0.0f){
        if(!g_wsWasDead){
            g_wsWasDead=1;
            strncpy(g_wsDeathWorldId,g_activeWorldId,sizeof(g_wsDeathWorldId)-1);
            g_wsDeathWorldId[sizeof(g_wsDeathWorldId)-1]=0;
        }
        return;
    }

    g_wsWasDead=0;

    // 5d. Track latest live position for flush on return-to-menu + periodic auto-save every 10s
    if(!g_wsSafeLandUntil && !warpLoading()){
        wchar_t ck[80]={0};
        wsBuildCharKeyFromPlayer(game,player,ck,80);
        if(ck[0] && wsIsValidId(g_activeWorldId) && wsPosInWorldCell(g_activeCellId,px,py)){
            wcsncpy(g_wsLiveCharKey,ck,79); g_wsLiveCharKey[79]=0;
            strncpy(g_wsLiveWorldId,g_activeWorldId,sizeof(g_wsLiveWorldId)-1); g_wsLiveWorldId[sizeof(g_wsLiveWorldId)-1]=0;
            g_wsLiveX=px; g_wsLiveY=py; g_wsLiveZ=pz; g_wsHasLivePos=1;
            if(now-g_wsLastPosSaveMs>=10000ULL){
                g_wsLastPosSaveMs=now;
                wsSaveCharWorldPos(file,ck,g_activeWorldId,px,py,pz);
            }
        }
    }
}

