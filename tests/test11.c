#include "../src/lp/Sprint.h"
#include "../src/lp/Dash.h"
#include <assert.h>
#include <stdio.h>
int main(){
 for(int fps=30;fps<=120;fps*=2){
    Sprint s={0};float st=1,v[]={12,0,0};int64_t p[]={3000000,4000000,0};
    for(int k=1;k<=fps*5;k++){
        int step=k>=fps && k%(fps/2)==0;
        p[0]+=step?42598:llround(12.*65536/fps);
        if(step)p[2]+=65536;
        int64_t x=p[0];
        int active=sprintTravel(&s,1000*k/fps,1,1,.8f,.12f,v,&st,p);
        if(k>=fps)assert(active);
        if(step)assert(p[0]==x);
    }
    assert(s.longSteps==9 && s.upStops==0);
    p[0]+=3*65536;
    assert(!sprintTravel(&s,5016,1,1,.8f,.12f,v,&st,p));
    printf("PASS %d fps 9 ledge snaps, no double boost, teleport rejected\n",fps);
 }
 FootDust d={0};uint32_t px[DUST_W*DUST_H]={0};
 dustContact(&d,100,1,0);assert(!d.count);
 dustContact(&d,120,1,1);dustContact(&d,160,2,1);assert(d.count==1);
 dustContact(&d,270,4,1);assert(d.count==2);
 assert(dustPixels(&d,310,px));int l=0,r=0;
 for(int i=0;i<DUST_W*DUST_H;i++)if(px[i]){if(i%DUST_W<80)l++;else r++;}
 assert(l&&r);dustContact(&d,340,4,0);assert(!dustPixels(&d,590,px));
 puts("PASS alternating dust, fade and stop");
 DashConfig c={3,.25f,200,900};DashState s={0};float st=.5f;
 assert(!dashBegin(&s,c,0,0,0,3,4,&st));
 assert(!dashBegin(&s,c,0,1,1,3,4,&st));
 assert(dashBegin(&s,c,10,1,0,3,4,&st) && st==.25f && s.dx==.6f && s.dy==.8f);
 assert(dashProgress(&s,c,210)==3 && !dashBegin(&s,c,300,1,0,1,0,&st));
 assert(dashBegin(&s,c,910,1,0,1,0,&st) && st==0);
 assert(!dashBegin(&s,c,2000,1,0,1,0,&st));
 puts("PASS class independent dash prototype");
}
