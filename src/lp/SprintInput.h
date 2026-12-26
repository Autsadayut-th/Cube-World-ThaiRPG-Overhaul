#include "SprintPose.h"
static int sprintEnabled;
static float sprintBonus,sprintDrain;
static void loadSprint(void){
    report("Sprint build",14); sprintEnabled=GetPrivateProfileIntW(L"Sprint",L"Enabled",1,file)!=0;
    unsigned b=GetPrivateProfileIntW(L"Sprint",L"BonusPercent",80,file);
    unsigned d=GetPrivateProfileIntW(L"Sprint",L"DrainPercentPerSecond",12,file);
    sprintBonus=(b<=100?b:80)*0.01f;
    sprintDrain=(d>=1 && d<=100?d:12)*0.01f;
}
static void tickSprint(State *s,BYTE *p,BYTE *game){
    if(!sprintEnabled || !sprintBonus || retouch)return;
    float *v=(float*)(p+0x34), *a=(float*)(p+0x40), *st=(float*)(p+0x9A0);
    int held=gesture.sprint;
    static int wasHeld;
    static ULONGLONG lastLog;
    ULONGLONG now=GetTickCount64();
#if defined(_WIN32) && !defined(SPRINT_FAKE_CLOCK)
    LARGE_INTEGER counter,frequency;
    if(QueryPerformanceFrequency(&frequency) && frequency.QuadPart>0 && QueryPerformanceCounter(&counter))
        now=(ULONGLONG)(1000.*(double)counter.QuadPart/(double)frequency.QuadPart);
#endif
    if(!held && !wasHeld)return;
    unsigned flags=*(unsigned*)(p+0x5c);
    int reason=0;
    if(!held)reason=1;
    else if(!owner || GetForegroundWindow()!=owner)reason=2;
    else if(opened || chatActive || inventoryCoversMap)reason=3;
    // Match Z and V: 0x268 is the map overlay, not a blocking dialog.
    else if(game[0x668] || gameWindowOpenExceptMapOverlay(game,1))reason=4;
    else if((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_TAB))&0x8000)reason=5;
    else if(!(*(float*)(p+0x180)>0))reason=6;
    else if((flags&3)!=1)reason=7;
    else if(!(v[0]*a[0]+v[1]*a[1]>0) &&
            !((GetAsyncKeyState('W')|GetAsyncKeyState('A')|GetAsyncKeyState('S')|GetAsyncKeyState('D'))&0x8000))reason=8;

    static SprintPose pose;
    static int priorPose;
    int action=0;
    if(held){
        if(GetAsyncKeyState(VK_CONTROL)&0x8000)action=5;
        else if((GetAsyncKeyState(VK_LBUTTON)|GetAsyncKeyState(VK_RBUTTON))&0x8000)action=3;
        else if((GetAsyncKeyState('Q')|GetAsyncKeyState('R')|GetAsyncKeyState('Z')|
                 GetAsyncKeyState('C')|GetAsyncKeyState('X'))&0x8000)action=6;
    }
    int mode=!reason?1:0;
    int jumpHeld=(GetAsyncKeyState(32)&0x8000)!=0;
    int wasJumping=s->sprint.jumping;
    if(jumpHeld && s->sprint.running && (!reason || reason==7) &&
       !wasJumping && !s->sprint.air && !s->sprint.jumpUntil)
        s->sprint.jumpUntil=now+1400;
    if(reason==7 && (flags&3)==0 && s->sprint.jumpUntil>=now && s->sprint.running)
        mode=3;
    else if(reason==7 && !jumpHeld){
        // A ledge can briefly set a second contact flag. Preserve pose only,
        // with no additional XY displacement or dust until grounded again.
        double change=fabs((double)*(int64_t*)(p+0x20)-s->sprint.z);
        int ledge=s->sprint.running && (s->sprint.air || (change>=1024 && change<=81920) ||
                   now<s->sprint.upUntil || now<s->sprint.downUntil);
        if((flags&3)==0 || ledge)mode=2;
    }
    if(action || now<pose.pauseUntil)mode=0;
    int priorRun=s->sprint.running;
    double stepX=(double)*(int64_t*)(p+0x10)-s->sprint.x;
    double stepY=(double)*(int64_t*)(p+0x18)-s->sprint.y;
    double stepZ=(double)*(int64_t*)(p+0x20)-s->sprint.z;
    uint64_t sampleMs=now-s->sprint.last;
    unsigned priorAirMs=s->sprint.air?(unsigned)(now-s->sprint.airStart):0;
    int activeSprint=sprintTravel(&s->sprint,now,held,mode,sprintBonus,sprintDrain,v,st,(int64_t*)(p+0x10));
    if(wasJumping && mode==1)s->sprint.jumpUntil=0;
    if(wasJumping!=s->sprint.jumping)report("Sprint jump active",s->sprint.jumping);
    if(held && priorRun && !activeSprint){
        s->sprint.resets++;
        report("Sprint stop XY hundredths",(unsigned)fmin(99999.,hypot(stepX,stepY)*100./65536.));
        report(stepZ<0?"Sprint stop descent hundredths":"Sprint stop ascent hundredths",(unsigned)fmin(99999.,fabs(stepZ)*100./65536.));
        report("Sprint contact flags",flags&3);
        report("Sprint jump held",jumpHeld);
        report("Sprint contact gap ms",priorAirMs);
        report("Sprint stop sample ms",(unsigned)sampleMs);
        report("Sprint stop (1 stamina 2 control 3 air 4 lag 5 height 6 distance 7 blocked 8 slow 9 impulse 10 deflect 11 other)",s->sprint.stopCause);
        report("Sprint stop input reason",reason);
    }
    if((!held && wasHeld) || (held && now-lastLog>=1500)){
        report("Sprint upward changes",s->sprint.ups);
        report("Sprint downward changes",s->sprint.downs);
        report("Sprint long uphill samples preserved",s->sprint.longSteps);
        report("Sprint long downhill samples preserved",s->sprint.longDown);
        report("Sprint long unclassified samples preserved",s->sprint.longOther);
        report("Sprint uphill frames preserved",s->sprint.saves);
        report("Sprint uphill stops",s->sprint.upStops);
        report("Sprint downhill stops",s->sprint.downStops);
        report("Sprint height steps",s->sprint.steps);
        report("Sprint extended contacts recovered",s->sprint.graceExtended);
        report("Sprint contact limits exceeded",s->sprint.graceBlocked);
        report("Sprint short ground gaps",s->sprint.bridges);
        report("Sprint interruptions",s->sprint.resets);
    }
    float ratio=activeSprint ? 1.f+sprintBonus : 0;
    if(activeSprint && now>s->sprint.upUntil && !s->sprint.air && s->sprint.measured>1.f && s->sprint.measured<2.1f)ratio=s->sprint.measured;
    int poseStatus=sprintPoseStep(&pose,p,now,activeSprint && mode!=3,action,ratio);
    dustContact(&s->sprint.dust,GetTickCount64(),pose.phase,
        activeSprint && poseStatus==1 && mode==1 && s->sprint.moved==now && !s->sprint.air);
    if(activeSprint && (poseStatus!=priorPose || now-lastLog>=1500)){
        report("Sprint pose (1 applied 2 layout 3 attack 4 range 5 dodge 6 skill)",poseStatus);
        report("Sprint legacy flags (1 ability 2 roll 4 stun)",(p[0x68]?1:0) | (*(float*)(p+0x128)>0?2:0) | (*(float*)(p+0x12c)>0?4:0));
        report("Sprint cadence cycles/min",(unsigned)(pose.hz*60.f+.5f));
        report("Sprint normal blocks/sec x100",(unsigned)(s->sprint.normal*100.+.5));
        report("Sprint actual blocks/sec x100",(unsigned)(s->sprint.normal*s->sprint.measured*100.+.5));
        report("Sprint measured percent (0 pending)",(unsigned)(s->sprint.measured*100.f+.5f));
        report("Sprint base x100",(unsigned)(s->sprint.base*100.f));
    }
    if(held!=wasHeld || now-lastLog>=1500){
        report("Sprint status (0 running 1 released 2 focus 3 panel 4 menu 5 modifier 6 dead 7 ground 8 input 9 stamina 10 start)",
            reason?reason:activeSprint?0:s->sprint.exhausted || !(*st>0 && *st<=1)?9:10);
        lastLog=now;
    }
    priorPose=poseStatus;
    wasHeld=held;
}
