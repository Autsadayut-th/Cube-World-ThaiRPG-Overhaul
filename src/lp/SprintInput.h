#include "SprintPose.h"
// Verified CWSDK cube::Creature::EntityData offsets (Appearance ends at 0x78+0xB0=0x128)
enum {
    CW_OFF_TOGGLES     = 0x128, // uint16_t binary_toggles (bit 6 = IsRunning, bit 10 = IsSneaking)
    CW_OFF_ROLL_TIME   = 0x12C, // float roll_time (>0 while dodge-rolling)
    CW_OFF_STUN_TIME   = 0x130, // float stun_time (>0 while stunned)
    CW_OFF_SLOW_TIME   = 0x138, // float slowed_time (>0 while slowed)
    CW_OFF_SPRINT_TIME = 0x13C, // float sprint_time (native sprint timer in seconds)
    CW_FLAG_IS_RUNNING = 0x0040u,
    CW_FLAG_IS_SNEAK   = 0x0400u
};
static int sprintEnabled,sprintNativeSwift,sprintNativeSync;
static float sprintBonus,sprintDrain;
static void loadSprint(void){
    report("Sprint build",15); sprintEnabled=GetPrivateProfileIntW(L"Sprint",L"Enabled",1,file)!=0;
    unsigned b=GetPrivateProfileIntW(L"Sprint",L"BonusPercent",80,file);
    unsigned d=GetPrivateProfileIntW(L"Sprint",L"DrainPercentPerSecond",12,file);
    sprintNativeSwift=GetPrivateProfileIntW(L"Sprint",L"NativeSwiftness",1,file)!=0;
    sprintNativeSync=GetPrivateProfileIntW(L"Sprint",L"NativeStateSync",1,file)!=0;
    sprintBonus=(b<=100?b:80)*0.01f;
    sprintDrain=(d>=1 && d<=100?d:12)*0.01f;
}
static void tickSprint(State *s,BYTE *p,BYTE *game){
    if(!sprintEnabled || !sprintBonus || retouch)return;
    float *v=(float*)(p+0x34), *a=(float*)(p+0x40), *st=(float*)(p+0x9A0);
    uint16_t *toggles=(uint16_t*)(p+CW_OFF_TOGGLES);
    float rollTime=*(float*)(p+CW_OFF_ROLL_TIME);
    float stunTime=*(float*)(p+CW_OFF_STUN_TIME);
    float slowTime=*(float*)(p+CW_OFF_SLOW_TIME);
    float *nativeSprintTime=(float*)(p+CW_OFF_SPRINT_TIME);
    int held=gesture.sprint;
    static int wasHeld, weSetRunning;
    static ULONGLONG lastLog, lastSwiftPulse, lastSyncTick;
    static BYTE *lastSyncPlayer;
    ULONGLONG now=GetTickCount64();
#if defined(_WIN32) && !defined(SPRINT_FAKE_CLOCK)
    LARGE_INTEGER counter,frequency;
    if(QueryPerformanceFrequency(&frequency) && frequency.QuadPart>0 && QueryPerformanceCounter(&counter))
        now=(ULONGLONG)(1000.*(double)counter.QuadPart/(double)frequency.QuadPart);
#endif
    if(lastSyncPlayer && lastSyncPlayer!=p){weSetRunning=0;lastSyncPlayer=p;}
    if(!held && !wasHeld){
        if(weSetRunning){*toggles&=(uint16_t)~CW_FLAG_IS_RUNNING;*nativeSprintTime=0.f;weSetRunning=0;}
        return;
    }
    unsigned flags=*(unsigned*)(p+0x5c);
    int inRoll=(rollTime>0.01f);
    int reason=0;
    if(!held)reason=1;
    else if(!owner || GetForegroundWindow()!=owner)reason=2;
    else if(opened || chatActive || inventoryCoversMap)reason=3;
    // Match Z and V: 0x268 is the map overlay, not a blocking dialog.
    else if(game[0x668] || gameWindowOpenExceptMapOverlay(game,1))reason=4;
    else if(((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_TAB))&0x8000) || (*toggles&CW_FLAG_IS_SNEAK))reason=5;
    else if(!(*(float*)(p+0x180)>0) || stunTime>0.01f)reason=6;
    else if((flags&3)!=1)reason=7;
    else if(!(v[0]*a[0]+v[1]*a[1]>0) &&
            !((GetAsyncKeyState('W')|GetAsyncKeyState('A')|GetAsyncKeyState('S')|GetAsyncKeyState('D'))&0x8000))reason=8;

    static SprintPose pose;
    static int priorPose;
    int action=0;
    if(held){
        if(inRoll || (GetAsyncKeyState(VK_CONTROL)&0x8000))action=5;
        else if((GetAsyncKeyState(VK_LBUTTON)|GetAsyncKeyState(VK_RBUTTON))&0x8000)action=3;
        else if((GetAsyncKeyState('Q')|GetAsyncKeyState('R')|GetAsyncKeyState('Z')|
                 GetAsyncKeyState('C')|GetAsyncKeyState('X'))&0x8000)action=6;
    }
    // Preserve sprint baseline across a native Dodge Roll for instant Roll-to-Sprint momentum handoff.
    if(inRoll){
        if(s->sprint.running && s->sprint.base>0.5f && s->sprint.normal>0.5){
            s->sprint.rollBase=s->sprint.base;
            s->sprint.rollNormal=s->sprint.normal;
        }
        if(s->sprint.rollBase>0.5f && held)s->sprint.rollCarryUntil=now+900;
    }else if(held && !reason && !action && s->sprint.rollCarryUntil>=now){
        // Roll just finished while holding Shift + WASD: clear dodge pose pause for seamless handoff.
        if(pose.pauseReason==5)pose.pauseUntil=0;
    }
    if(!held)s->sprint.rollCarryUntil=0;

    int mode=!reason?1:0;
    int jumpHeld=(GetAsyncKeyState(32)&0x8000)!=0;
    int wasJumping=s->sprint.jumping;
    if(mode==1 && !jumpHeld)s->sprint.jumpUntil=0;
    if(jumpHeld && s->sprint.running && (!reason || reason==7) &&
       !wasJumping && (!s->sprint.air || now-s->sprint.airStart<=180) &&
       (!s->sprint.jumpUntil || now>s->sprint.jumpUntil))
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

    // Hybrid Native-First speed controller:
    // Respect native slowed_time, and when native AuraSwiftness boosts physics velocity (~1.45x),
    // trim the XY step proportionally so total speed stays accurate via native collision/slopes.
    static float walkBase;
    static BYTE *walkBasePlayer;
    if(walkBasePlayer!=p){walkBase=0.f;walkBasePlayer=p;}
    if(s->sprint.running && s->sprint.base>0.5f &&
       (!lastSwiftPulse || now<lastSwiftPulse || now-lastSwiftPulse>350)){
        walkBase=s->sprint.base;
    }
    float effBonus=sprintBonus;
    if(slowTime>0.01f)effBonus*=0.5f;
    float natRatio=1.0f;
    float refBase=(walkBase>0.5f && walkBase<s->sprint.base*1.15f)?walkBase:s->sprint.base;
    if(sprintNativeSwift && s->sprint.running && refBase>0.5f){
        float curSpd=hypotf(v[0],v[1]);
        natRatio=curSpd/refBase;
        if(natRatio>1.04f && natRatio<2.00f){
            float target=1.0f+effBonus;
            effBonus=fmaxf(0.f,target/natRatio-1.0f);
        }
    }
    int activeSprint=sprintTravel(&s->sprint,now,held,mode,effBonus,sprintDrain,v,st,(int64_t*)(p+0x10));

    // Sync native Cube World sprint state (StateFlags::IsRunning + sprint_time + AuraSwiftness pulse).
    if(activeSprint){
        if(sprintNativeSync){
            float dtSec=(lastSyncTick && now>lastSyncTick && now-lastSyncTick<250)?((float)(now-lastSyncTick)*0.001f):0.016f;
            *toggles|=(uint16_t)CW_FLAG_IS_RUNNING;
            *nativeSprintTime=fminf(999.f,(*nativeSprintTime>0.f?*nativeSprintTime:0.f)+dtSec);
            weSetRunning=1; lastSyncPlayer=p; lastSyncTick=now;
        }
#ifdef THAIRPG_NATIVE_BUFF_AVAILABLE
        if(sprintNativeSwift && (now<lastSwiftPulse || now-lastSwiftPulse>=100)){
            pulseNativeBuff(p,BUFF_SWIFTNESS,260.f);
            lastSwiftPulse=now;
        }
#endif
    }else if(weSetRunning){
        *toggles&=(uint16_t)~CW_FLAG_IS_RUNNING;
        *nativeSprintTime=0.f;
        weSetRunning=0; lastSyncTick=0;
    }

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
        report("Sprint native flags (1 ability 2 roll 4 stun 8 slow 16 isRun)",
            (p[0x68]?1:0) | (rollTime>0.01f?2:0) | (stunTime>0.01f?4:0) | (slowTime>0.01f?8:0) | ((*toggles&CW_FLAG_IS_RUNNING)?16:0));
        report("Sprint native ratio x100",(unsigned)(natRatio*100.f+.5f));
        report("Sprint effective bonus x100",(unsigned)(effBonus*100.f+.5f));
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
