#include "../src/LevelPoints.c"
#include <assert.h>
static int calls;
static int delay(BYTE *c,int ability){
    assert(c[0x60]==HOSTILE && ability==7);
    calls++;return 800;
}
static int delayCallsBonus;
static int delayReentrant(BYTE *c,int ability){
    float h=1.0f;
    active=1;inWorld=1;
    bonus(c,&h,6);
    delayCallsBonus++;
    return 800;
}
int main(void){
    static _Alignas(16) BYTE player[0x2000],boss[0x2000],world[0x600],before[0x2000];
    FloatCamera cam={.valid=1,.pitch=90,.distance=8};
    *(uint64_t*)(player+8)=42;*(float*)(player+0x180)=50;
    *(int64_t*)(player+24)=-10*65536;
    BYTE *weapon=player+0x278+ITEM_SLOT_WEP_RIGHT*0xa0;
    MotionFrame f={0};
    motionHands(&f,&cam,player,1000,0);assert(!f.count);
    weapon[0]=3;weapon[ITEM_OFF_NUM_SPIRITS]=1;
    weapon[ITEM_OFF_SPIRITS+3]=SPIRIT_MAT_FIRE;
    // Idle/sheathed weapon must not float a glow line above the character.
    motionHands(&f,&cam,player,1010,0);
    assert(f.count==0);
    // Active weapon draw/attack projects Right Weapon on the right side (x > 0).
    player[0x68]=1;
    memcpy(before,player,sizeof before);
    motionHands(&f,&cam,player,1020,0);
    assert(f.count==1&&f.q[0].fxMask==FX_GLOW&&f.q[0].tint==0xff6324&&f.q[0].x>0.f);
    assert(!memcmp(player,before,sizeof before));
    player[0x68]=0;
    for(int id=0;id<=18;id++){
        motionReset();f.count=0;
        *(int*)(weapon+4)=id;player[0x68]=1;
        motionHands(&f,&cam,player,1100,1);
        assert(f.count==(id==0||id==5||id==15?2:1));
        if(f.count==2)assert(f.q[1].fxMask==FX_SLASH);
        f.count=0;motionHands(&f,&cam,player,1335,1);assert(f.count==1);
    }
    *(int*)(weapon+4)=5;*(unsigned*)(player+0x70)=1;
    f.count=0;motionHands(&f,&cam,player,1600,0);assert(f.count==2);
    motionFlags=1;f.count=0;motionHands(&f,&cam,player,1610,0);assert(f.count==1);
    motionFlags=15;
    NovaNode head={0},arrows[16]={0};
    NovaList *list=(NovaList*)(world+0x60);
    *list=(NovaList){&head,16};head.next=arrows;
    for(int i=0;i<16;i++){
        arrows[i].next=i<15?arrows+i+1:&head;
        arrows[i].shot=(NovaShot){.owner=42,.type=PROJ_ARROW,.pos={0,-10*65536,0},.velocity={30,0,0},.ttl=800};
    }
    f.count=0;motionArrows(&f,&cam,list,42);
    assert(f.count==12&&f.q[0].fxMask==FX_ARROW&&f.q[0].axisX<0);
    combatFxDetail=1;f.count=0;motionArrows(&f,&cam,list,42);assert(f.count==4);
    combatFxDetail=2;list->count=4;f.count=0;
    arrows[0].shot.owner=8;arrows[1].shot.type=PROJ_BOOMERANG;
    arrows[2].shot.velocity[0]=NAN;arrows[3].shot.age=800;
    motionArrows(&f,&cam,list,42);assert(!f.count);
    CreatureListNode sentinel={0},node={&sentinel,&sentinel,boss};
    sentinel.next=&node;
    CreatureList cl={&sentinel,1};
    *(uint64_t*)(boss+8)=13;*(int64_t*)(boss+24)=-12*65536;
    *(float*)(boss+0x180)=100;boss[0x68]=7;*(float*)(boss+0x6c)=400;
    motionBoss(&f,&cam,&cl,13,delay);assert(!calls&&!f.count);
    boss[0x60]=HOSTILE;
    motionBoss(&f,&cam,&cl,14,delay);assert(!calls&&!f.count);
    motionBoss(&f,&cam,&cl,13,delay);
    assert(f.count==1&&f.q[0].fxMask==FX_WARNING&&f.q[0].fxAge==.5f);
    f.count=0;*(float*)(boss+0x6c)=800;
    motionBoss(&f,&cam,&cl,13,delay);assert(!f.count&&calls==1);
    *(float*)(boss+0x6c)=0;motionBoss(&f,&cam,&cl,13,delay);assert(f.count==1&&calls==2);
    f.count=0;boss[0x68]=0;motionBoss(&f,&cam,&cl,13,delay);assert(!f.count);
    floatCamera=cam;floatingText=0;
    player[0x68]=1;
    motionTick(world,player,NULL,2000,0);assert(motionFrame.count==1);
    motionTick(world,player,NULL,2001,1);assert(!motionFrame.count);
    combatFxDetail=0;motionTick(world,player,NULL,2002,0);assert(!motionFrame.count);
    // Regression: GetCastingDelay -> GetHaste -> bonus() must never self-deadlock
    combatFxDetail=2;motionReset();f.count=0;
    boss[0x68]=7;*(float*)(boss+0x6c)=400;
    mCfg.enableBossEnrage=1;
    markBossEnraged(13);
    motionBoss(&f,&cam,&cl,13,delayReentrant);
    assert(delayCallsBonus==1 && f.count==1);
    // Defense-in-depth: even if tick lock TID is held by current thread, bonus() must not deadlock
    AcquireSRWLockExclusive(&lock);
    InterlockedExchange(&g_tickLockTid,(LONG)GetCurrentThreadId());
    float hTest=1.0f;
    bonus(boss,&hTest,6);
    InterlockedExchange(&g_tickLockTid,0);
    ReleaseSRWLockExclusive(&lock);
    assert(hTest==1.0f);
    // Native buff linked list integrity check
    BuffListNode bHead={0},b1={0};
    bHead.next=&b1;bHead.prev=&b1;b1.next=&bHead;b1.prev=&bHead;
    MsvcList goodList={&bHead,1};
    assert(nativeBuffListValid(&goodList)==1);
    MsvcList badSize={&bHead,0};
    assert(nativeBuffListValid(&badSize)==0);
    b1.prev=NULL;
    assert(nativeBuffListValid(&goodList)==0);
    b1.prev=&bHead;
    MsvcList badHuge={&bHead,99};
    assert(nativeBuffListValid(&badHuge)==0);
    // clampMonsterStatInPlace NaN / +/-Inf check
    float vNan=NAN,vPosInf=INFINITY,vNegInf=-INFINITY;
    clampMonsterStatInPlace(&vNan,0);assert(vNan==1.0f);
    clampMonsterStatInPlace(&vPosInf,0);assert(vPosInf==1.0f);
    clampMonsterStatInPlace(&vNegInf,6);assert(vNegInf==0.0f);
    puts("PASS weapon tint, slash gating, trail cap and ownership, boss cast timing, disabled states, lock/buff/clamp regressions");
}
