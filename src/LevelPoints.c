#define _CRT_RAND_S
#include <stdlib.h>
// Cube World 1.0.0-1 — ThaiRPG Overhaul (North-Up Minimap, Bottom-Center HUD, Package B RPG, Opt-In WorldGen, Hot-Swap)
// Features: RegionUnlock + 8 Real Races + 8 Real Synced Class Specializations (+0x14D) +
//           Real HP Regen + Bulk/Auto Point Allocation + Class Active Skill (Native 3D Aura) +
//           Town Blacksmith NPC Forge (U) + Quest & Boss Board (L) + Pet Scaling +
//           Hunting Stats & Fair Chat Commands (/stats, /quests, /zone, /help) + Mouse 3/4/5 Binds
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <share.h>
#include <wchar.h>
#include <string.h>
#include "PixelIcons.h"

#include "lp/ModernControls.h"
#include "lp/Sprint.h"
#include "lp/LpCore.h"
#include "CombatText.h"
#include "SpiritInfusion.h"
#include "AwakeningVisuals.h"
#include "lp/LpRpg.h"
#include "AncientBlessings.h"
#include "LivingWorld.h"
#include "lp/LpCombat.h"
#include "NativeSneak.h"
#include "HitEffects.h"
#include "CombatMotion.h"
#include "lp/LpRuntime.h"
#include "lp/LpUiCore.h"
#include "lp/LpUiPanels.h"
#include "lp/LpHudActions.h"
#include "lp/LpWorldTravel.h"
#include "lp/Warp.h"
#include "lp/NativePlasmaHost.h"
#include "lp/LpInputPresent.h"

static int stub(void *m,...){return 0;}
static void init(Mod *m){
    g_gameBase=(BYTE*)GetModuleHandleW(NULL);
    retouch=GetModuleHandleW(L"CubeWorldRetouch.fip")!=NULL;
    if(!retouch && !GetModuleHandleW(L"CubeModLoader.fip"))return;
    g_isGameExe=1;
    DWORD n=GetModuleFileNameW(NULL,file,MAX_PATH);
    wchar_t *slash=n&&n<MAX_PATH?wcsrchr(file,L'\\'):NULL;
    if(!slash||slash-file>MAX_PATH-48)return;
    wcscpy(slash,L"\\Mods\\CubeWorldRetouch\\progress.ini");wcscpy(progress,file);
    wcscpy(slash,L"\\Mods\\CubeWorldRetouch\\log.txt");wcscpy(retouchLog,file);
    wcscpy(slash,L"\\Mods\\LevelPoints.log");wcscpy(diagnostic,file);
    WIN32_FILE_ATTRIBUTE_DATA logInfo;
    if(GetFileAttributesExW(diagnostic,GetFileExInfoStandard,&logInfo) && logInfo.nFileSizeLow>65536){
        FILE *f=_wfopen(diagnostic,L"wb");if(f)fclose(f);
    }
    wcscpy(slash,L"\\Mods\\ThaiMod\\font.ttf");loadThaiFont(file);
    wcscpy(slash,L"\\Mods\\ThaiRPG.performance");
    perfEnabled=GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES;
    report("Retouch",retouch);
    wcscpy(slash,L"\\Mods\\LevelPoints.ini");
    skillOrder=GetPrivateProfileIntW(L"Controls",L"SkillOrder",0,file)%6;
    unsigned hold=GetPrivateProfileIntW(L"Controls",L"ShiftHoldMs",140,file);
    shiftHoldMs=hold>=100 && hold<=400?hold:140;
    report("Modern Controls Shift ms",shiftHoldMs);
    awakenVisualsEnabled=GetPrivateProfileIntW(L"Awakening",L"ScaleVisuals",1,file)!=0;
    waveSpawns=GetPrivateProfileIntW(L"LivingWorld",L"WaveSpawns",1,file)!=0;
    loadSprint();
    loadDash();
    unsigned speed=GetPrivateProfileIntW(L"Settings",L"KillMultiplier",2,file);
    multiplier=(speed==1||speed==3||speed==5)?speed:2;
    firstTier=GetPrivateProfileIntW(L"Settings",L"FirstTier",1,file)?1:0;
    fixedMiniMap=GetPrivateProfileIntW(L"Settings",L"FixedMiniMap",1,file)?1:0;
    miniMapFrame=GetPrivateProfileIntW(L"Settings",L"MiniMapFrame",1,file)?1:0;
    miniLoadConfig();
    regionUnlock=GetPrivateProfileIntW(L"Settings",L"RegionUnlock",1,file)?1:0;
    showHud=1;
    WritePrivateProfileStringW(L"Settings",L"ShowHud",L"1",file);
    showTracker=GetPrivateProfileIntW(L"Settings",L"ShowTracker",1,file)?1:0;
    combatFxDetail=GetPrivateProfileIntW(L"Effects",L"Detail",2,file);
    if(combatFxDetail>2)combatFxDetail=2;
    motionFlags=(GetPrivateProfileIntW(L"Effects",L"WeaponGlow",1,file)?1u:0u) |
        (GetPrivateProfileIntW(L"Effects",L"SwordSlash",1,file)?2u:0u) |
        (GetPrivateProfileIntW(L"Effects",L"ArrowTrail",1,file)?4u:0u) |
        (GetPrivateProfileIntW(L"Effects",L"BossWarning",1,file)?8u:0u);
    floatingText=!!GetPrivateProfileIntW(L"Settings",L"FloatingText",1,file);
    int cameraFov=GetPrivateProfileIntW(L"Settings",L"FloatingFov",60,file);
    if(cameraFov>=30 && cameraFov<=120)floatFov=cameraFov;
    nativeUi=GetPrivateProfileIntW(L"Settings",L"NativeUi",1,file)?1:0;
    // Load Mouse 3 / 4 / 5 binds ([Controls] section)
    GetPrivateProfileStringW(L"Controls",L"Mouse3",L"NONE",mBindName3,16,file);   mBind3=parseBindName(mBindName3);
    GetPrivateProfileStringW(L"Controls",L"Mouse4",L"1",mBindName4,16,file); mBind4=parseBindName(mBindName4);
    GetPrivateProfileStringW(L"Controls",L"Mouse5",L"DASH",mBindName5,16,file);   mBind5=parseBindName(mBindName5);
    loadMonsterConfig(file);
    loadWorldGenConfig(file);
    wsInitGameDir(file);
    setSpawnBoostWorld(g_activeWorldId);
    {
        WorldRegistry bootReg;
        if(wsLoadRegistry(&bootReg,&wgCfg)){
            strncpy(g_activeWorldId,bootReg.activeId,sizeof(g_activeWorldId)-1);
            g_activeWorldId[sizeof(g_activeWorldId)-1]=0;
            int bi=wsFindById(&bootReg,g_activeWorldId);
            g_activeCellId=(bi>=0)?bootReg.worlds[bi].cellId:0u;
            setSpawnBoostWorld(g_activeWorldId);
            InterlockedExchange(&g_wgInMenu,1);
            if(g_activeCellId>0u){
                int ox=0, oy=0;
                wsCellOriginRegion(g_activeCellId,&ox,&oy);
                wgSetActiveCellBounds(g_activeCellId,ox,oy,WS_CELL_RADIUS_REGIONS);
                InterlockedExchange(&g_wgHomeX,(LONG)ox);
                InterlockedExchange(&g_wgHomeY,(LONG)oy);
                InterlockedExchange(&g_wgHomeValid,1);
            }else{
                wgSetActiveCellBounds(0u,0,0,0);
            }
        }
    }
    wsLoadPendingEnter(file,wsNowUnixSec(),&g_bootPending);
    if(wgCfg.enableWorldGen && wgCfg.autoRandomSeed){
        WorldRegistry seedReg;
        int allowAuto = 1;
        if(wsLoadRegistry(&seedReg,&wgCfg)){
            int ai = wsFindById(&seedReg, seedReg.activeId);
            if(ai >= 0 && seedReg.worlds[ai].cellId > 0u) allowAuto = 0; // Only randomize Open World!
        }
        if(allowAuto){
            wgCfg.worldSeed=generateRandomWorldSeed();
            saveWorldGenConfig(file,&wgCfg);
            if(wsLoadRegistry(&seedReg,&wgCfg)) wsSyncActiveWorldGen(&seedReg,&wgCfg);
            report("auto randomized world seed",wgCfg.worldSeed);
        }
    }
    wildEnabled=!retouch && GetPrivateProfileIntW(L"WildBreeds",L"Enabled",1,file)!=0;
    report("wild breeds build",wildEnabled);
    vlEnabled=vlStartup(file);
    report("village life files ready",vlEnabled);
    beastEnabled=wildEnabled && GetPrivateProfileIntW(L"BeastEvolution",L"Enabled",0,file)==1;
    legendEnabled=!retouch && GetPrivateProfileIntW(L"LegendaryForge",L"Enabled",0,file)==1;
    if(wildEnabled)report("wild native slots 2469-2504",36);
    installWorldGenHooks();
    installRarityHooks();
    installNpcQuestHooks();
    if(!retouch)installZoneGenHook();
    report("RegionUnlock",regionUnlock);
    if(retouch)syncRetouchLogEOF();
    installCursorHooks();
    {
        HMODULE hSelf=NULL;
        if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)&init,&hSelf))
            g_selfBase=(BYTE*)hSelf;
        g_prevCrashFilter=SetUnhandledExceptionFilter(thaiCrashFilter);
    }
    active=1;
}
__declspec(dllexport) int ModMajorVersion(void){return 7;}
__declspec(dllexport) int ModMinorVersion(void){return GetModuleHandleW(L"CubeWorldRetouch.fip")?1:3;}
__declspec(dllexport) void ModPreInitialize(void){}
__declspec(dllexport) void *MakeMod(void){
    for(int i=0;i<64;i++)vt[i]=(void*)stub;
    mod.vt=vt;memset(mod.priority,2,sizeof mod.priority);
    vt[0]=init;vt[1]=onChat;vt[4]=tick;vt[5]=onZoneGenerated;vt[7]=window;vt[8]=keys;vt[9]=mouse;vt[10]=present;
    vt[11]=armor;vt[12]=crit;vt[13]=attack;vt[14]=spell;vt[15]=haste;vt[16]=hp;vt[17]=resist;
    vt[18]=regen;vt[19]=manaGen;
    vt[22]=playerDeath;vt[23]=onDeath;
    vt[25]=onBuyPrice;vt[26]=onSellPrice;vt[28]=onGoldBag;
    return &mod;
}
