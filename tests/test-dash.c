#include <assert.h>
#include <stdio.h>
#include "../src/lp/Sprint.h"
#include "../src/lp/ModernControls.h"
typedef unsigned char BYTE;
typedef int LONG;
typedef struct {Sprint sprint; unsigned cls,spec;} State;
enum{VK_SPACE=32,VK_MBUTTON=4,VK_CONTROL=17,VK_LWIN=91,VK_RWIN=92};
static int owner=1,opened,chatActive,inventoryCoversMap,retouch,menu,gkey,walk;
static uint64_t fakeTime;
#define GetTickCount64() fakeTime
#define GetAsyncKeyState(k) (((k)=='G'?gkey:(k)=='W'?walk:0)?0x8000:0)
#define GetForegroundWindow() 1
#define GetPrivateProfileIntW(a,b,c,d) (c)
#define report(a,b) ((void)0)
static int gameWindowOpenExceptMapOverlay(BYTE *g,int skip){return menu||!skip;}
static int InterlockedExchange(volatile int *p,int n){int old=*p;*p=n;return old;}
static void skillForwardDir(const BYTE *p,int preferAccel,float *outX,float *outY){
    float dx=0.f,dy=1.f;
    if(preferAccel){
        const float *a=(const float*)(p+0x40);
        float len2=a[0]*a[0]+a[1]*a[1];
        if(len2>0.01f && len2<10000.f){
            float inv=1.f/sqrtf(len2);
            *outX=a[0]*inv; *outY=a[1]*inv;
            return;
        }
    }
    float yaw=*(const float*)(p+0x30);
    if(yaw>=-36000.f && yaw<=36000.f){
        float rad=yaw*0.01745329252f;
        dx=-sinf(rad);
        dy=cosf(rad);
    }
    *outX=dx; *outY=dy;
}


#include "../src/lp/DashInput.h"
int main(){
 loadDash();
 for(int cause=1;cause<=6;cause++){
    DashRun run={0};
    int64_t pos[3]={5000000,5000000,0};
    if(cause==5)pos[0]=(1LL<<28)-1;
    float stamina=1;
    assert(dashLaunch(&run,dashConfig,0,1,0,&stamina,pos));
    if(cause==2)pos[0]+=131073;
    if(cause==3)pos[2]+=81921;
    if(cause==4)pos[0]-=2049;
    int result=0;
    for(int i=1;i<=5 && run.active;i++)
        result=dashAdvance(&run,dashConfig,i*(cause==1?91:80),pos);
    assert(!run.active);
    if(cause==6)assert(result==1 && fabs(run.sent-1.6)<.001);
    else assert(result==-cause);
 }
 for(int cls=1;cls<=4;cls++)for(int spec=0;spec<=1;spec++)
 for(int fps=30;fps<=120;fps*=2)for(int moving=0;moving<2;moving++){
    State s={0}; s.cls=cls;s.spec=spec;
    _Alignas(8) BYTE p[0x1600]={0},g[4096]={0};
    int64_t *pos=(int64_t*)(p+0x10);pos[0]=pos[1]=5000000;
    float *st=(float*)(p+0x9a0);*st=1;
    *(float*)(p+0x180)=100; p[0x5c]=1;
    float *v=(float*)(p+0x34);v[0]=12;*(float*)(p+0x40)=1;
    fakeTime=0;gkey=0;walk=moving;tickDash(&s,p,g,1);
    int64_t normal=0;int steps=0;
    for(int i=1;i<=fps*2;i++){
        fakeTime=i*1000/fps;
        if(moving){
            int64_t x=pos[0];pos[0]+=llround(12.*65536/fps);
            int on=sprintTravel(&s.sprint,fakeTime,1,1,.8f,.12f,v,st,pos);
            if(i>=fps/2)assert(on);
            normal+=pos[0]-x;
        }
        if(i==fps/2-1)shiftEvent(&gesture,fakeTime,1,1);
        if(i==fps/2)dashRequest=shiftEvent(&gesture,fakeTime,0,1);
        int64_t x=pos[0],y=pos[1];tickDash(&s,p,g,0);
        if(x!=pos[0] || y!=pos[1])steps++;
        assert(hypot((double)pos[0]-x,(double)pos[1]-y)<=20973);
    }
    assert(steps>0 && !dashRun.active && pos[2]==0);
    assert(fabs((pos[0]-5000000-normal)/65536.-(moving?3:0))<.001);
    assert(fabs((pos[1]-5000000)/65536.-(moving?0:3))<.001);
    assert(fabs(*st-(moving?.548:.75))<.01);
    gkey=0;tickDash(&s,p,g,0);
    menu=1;dashRequest=1;tickDash(&s,p,g,0);menu=0;assert(!dashRun.active);
    chatActive=1;dashRequest=1;tickDash(&s,p,g,0);chatActive=0;assert(!dashRun.active);
    p[0x5c]=0;dashRequest=1;tickDash(&s,p,g,0);assert(!dashRun.active);
    p[0x5c]=1;*st=.1f;dashRequest=1;tickDash(&s,p,g,0);assert(!dashRun.active);
    *st=1;dashRequest=1;tickDash(&s,p,g,0);assert(dashRun.active);
    pos[0]-=12000;pos[1]-=12000;fakeTime+=16;tickDash(&s,p,g,0);assert(!dashRun.active);
    dashRequest=1;tickDash(&s,p,g,0);assert(!dashRun.active && *st==.75f);
 }
 puts("PASS 48 class/spec x FPS x idle/sprint cases; menu, chat, airborne, stamina, collision correction, cooldown");
}
