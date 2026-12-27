#include <assert.h>
#include <stdio.h>
#include "../src/lp/Sprint.h"
#include "../src/lp/ModernControls.h"
typedef unsigned char BYTE;
typedef uint64_t ULONGLONG;
typedef struct {Sprint sprint;} State;
enum{VK_LBUTTON=1,VK_RBUTTON=2,VK_MBUTTON=4,VK_XBUTTON1=5,VK_XBUTTON2=6,VK_SHIFT=16,VK_LMENU=164,VK_CONTROL=17,VK_TAB=9};
static int owner=1,opened,chatActive,inventoryCoversMap,retouch,menu,alt=1;
static int jump; static uint64_t fakeTime;
#define GetTickCount64() fakeTime
#define GetAsyncKeyState(k) (((k)==VK_LMENU?alt:(k)==32?jump:(k)=='W')?0x8000:0)
#define GetForegroundWindow() 1
#define GetPrivateProfileIntW(a,b,c,d) (c)
#define report(a,b) ((void)0)
static int gameWindowOpenExceptMapOverlay(BYTE *g,int skip){return menu||!skip;}
#include "../src/lp/SprintInput.h"
int main(){
 State s={0}; _Alignas(8) BYTE p[0x1600]={0},g[4096]={0};
 *(float*)(p+0x180)=100; *(float*)(p+0x9a0)=1; p[0x5c]=1;
 loadSprint();shiftEvent(&gesture,0,1,1);shiftEvent(&gesture,180,1,1);
 for(fakeTime=1000;fakeTime<2000;fakeTime+=16){*(int64_t*)(p+0x10)+=4194; *(float*)(p+0x34)=4; tickSprint(&s,p,g);}
 assert(s.sprint.running && *(float*)(p+0x34)==4 && *(int64_t*)(p+0x10)>300000 && *(float*)(p+0x9a0)<1);
 // Verify native IsRunning bit (0x128 & 0x40) and native sprint_time (0x13C) are synced
 assert((*(uint16_t*)(p+CW_OFF_TOGGLES) & CW_FLAG_IS_RUNNING)!=0 && *(float*)(p+CW_OFF_SPRINT_TIME)>0.2f);
 *(void**)(p+0xc38)=p;
 int64_t *pos=(int64_t*)(p+0x10);
 for(int sign=-1;sign<=1;sign+=2){
   for(int k=0;k<16;k++){
     fakeTime+=17;
     p[0x5c]=sign==1?3:0;
     pos[0]+=13107;pos[2]+=sign*(k==0?9830:3700);
     int64_t original=pos[0];
     tickSprint(&s,p,g);
     assert(s.sprint.running && s.sprint.air && pos[0]==original);
   }
   p[0x5c]=1;fakeTime+=17;pos[0]+=4194;tickSprint(&s,p,g);
   assert(s.sprint.running && !s.sprint.air);
 }
 assert(s.sprint.graceExtended==2);
 // Verify native Roll-to-Sprint Momentum Handoff (p+0x12C roll_time > 0 yields, then resumes on first frame)
 *(float*)(p+CW_OFF_ROLL_TIME)=0.35f; fakeTime+=17; pos[0]+=4194; tickSprint(&s,p,g);
 assert(!s.sprint.running && (*(uint16_t*)(p+CW_OFF_TOGGLES) & CW_FLAG_IS_RUNNING)==0);
 *(float*)(p+CW_OFF_ROLL_TIME)=0.0f; fakeTime+=17; pos[0]+=4194; tickSprint(&s,p,g);
 assert(s.sprint.running && (*(uint16_t*)(p+CW_OFF_TOGGLES) & CW_FLAG_IS_RUNNING)!=0);
 // Verify native Swiftness hybrid speed compensation (1.30x native velocity -> ~1.80x total, not 2.34x)
 {
   *(float*)(p+0x34)=5.2f; // 1.30x of base 4.0
   int64_t beforeX=pos[0];
   fakeTime+=17; pos[0]+=5452; // 1.30x native step
   tickSprint(&s,p,g);
   int64_t gained=pos[0]-beforeX;
   // Target 1.80x of 4194 = ~7549 (not 1.80x of 5452 = 9814!)
   assert(s.sprint.running && gained>7200 && gained<7900);
   *(float*)(p+0x34)=4.0f;
 }
 // Verify native stun_time (p+0x130) blocks sprint cleanly
 *(float*)(p+CW_OFF_STUN_TIME)=0.5f; fakeTime+=17; pos[0]+=4194; tickSprint(&s,p,g);
 assert(!s.sprint.running);
 *(float*)(p+CW_OFF_STUN_TIME)=0.0f;
 for(int k=0;k<12;k++){fakeTime+=17;pos[0]+=4194;tickSprint(&s,p,g);}
 assert(s.sprint.running);
 jump=1;p[0x5c]=0;fakeTime+=17;pos[0]+=4194;tickSprint(&s,p,g);assert(s.sprint.running && s.sprint.jumping);
 jump=0;p[0x5c]=1;
 for(int k=0;k<27;k++){fakeTime+=17;pos[0]+=4194;tickSprint(&s,p,g);}
 assert(s.sprint.running);
 p[0x5c]=0;for(int k=0;k<22;k++){fakeTime+=17;pos[0]+=4194;pos[2]-=2500;tickSprint(&s,p,g);}
 assert(!s.sprint.running && s.sprint.graceBlocked==1);
 puts("PASS 255ms ascent/descent, unboosted ledges, jump and timeout");
 menu=1; tickSprint(&s,p,g);assert(!s.sprint.running);
 menu=0;alt=0;shiftEvent(&gesture,fakeTime,0,1);tickSprint(&s,p,g);assert(!s.sprint.running);
 assert((*(uint16_t*)(p+CW_OFF_TOGGLES) & CW_FLAG_IS_RUNNING)==0 && *(float*)(p+CW_OFF_SPRINT_TIME)==0.f);
 puts("PASS Shift+W with map overlay, blocking menu, release + native sprint sync");
}
