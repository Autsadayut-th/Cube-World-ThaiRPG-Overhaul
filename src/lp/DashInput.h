#pragma once
#include "Dash.h"
static DashConfig dashConfig;
static DashRun dashRun;
static int dashEnabled;
static volatile LONG dashRequest;
static void loadDash(void){
    dashEnabled=!retouch && GetPrivateProfileIntW(L"Dash",L"Enabled",1,file)!=0;
    unsigned d=GetPrivateProfileIntW(L"Dash",L"DistanceBlocks",3,file);
    unsigned st=GetPrivateProfileIntW(L"Dash",L"CostPercent",25,file);
    unsigned cd=GetPrivateProfileIntW(L"Dash",L"CooldownMs",900,file);
    dashConfig=(DashConfig){d>=1 && d<=5?(float)d:3.f,st<=100?st*.01f:.25f,
                            200,cd>=400 && cd<=10000?cd:900};
    if(dashEnabled)report("Dash build",3);
}
static void tickDash(State *s,BYTE *p,BYTE *game,int changed){
    int requested=InterlockedExchange(&dashRequest,0);
    // Shift release and mouse binds queue a single request.
    if(changed){dashRun=(DashRun){0};return;}
    if(!dashEnabled || retouch || (!requested && !dashRun.active))return;
    int ok=owner && GetForegroundWindow()==owner && !opened && !chatActive &&
           !inventoryCoversMap && !game[0x668] && !gameWindowOpenExceptMapOverlay(game,1) &&
           *(float*)(p+0x180)>0 && (*(unsigned*)(p+0x5c)&3)==1 &&
           !((GetAsyncKeyState(VK_SPACE)|GetAsyncKeyState(VK_CONTROL))&0x8000);
    if(!ok){
        if(dashRun.active || requested)report("Dash blocked or left ground",1);
        dashRun.active=0;return;
    }
    uint64_t now=GetTickCount64();
    int64_t *pos=(int64_t*)(p+0x10);
    float *st=(float*)(p+0x9A0);
    if(requested && !dashRun.active){
        float x,y;
        int moving=(GetAsyncKeyState('W')|GetAsyncKeyState('A')|
                    GetAsyncKeyState('S')|GetAsyncKeyState('D'))&0x8000;
        skillForwardDir(p,moving,&x,&y);
        if(!dashLaunch(&dashRun,dashConfig,now,x,y,st,pos)){
            report("Dash refused (1 cooldown 2 stamina)",now<dashRun.motion.ready?1:2);
            return;
        }
        report("Dash started class",s->cls);
    }
    if(!dashRun.active)return;
    int64_t x=pos[0],y=pos[1];
    int result=dashAdvance(&dashRun,dashConfig,now,pos);
    // Keep dash travel out of Sprint 13's measured native stride.
    if(result>0 && s->sprint.tracking){
        s->sprint.x+=pos[0]-x;s->sprint.y+=pos[1]-y;
        s->sprint.rawX+=pos[0]-x;s->sprint.rawY+=pos[1]-y;
    }
    if(!dashRun.active){
        unsigned reason=result<0 ? -result : dashRun.sent>=dashConfig.distance-.00001 ? 0 : 6;
        report("Dash end (0 complete 1 stall 2 XY jump 3 height 4 reverse 5 region 6 timeout)",reason);
        report("Dash requested displacement x100",(unsigned)(dashRun.sent*100+.5));
    }
}
