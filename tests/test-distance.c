#include "../src/lp/Sprint.h"
#include <assert.h>
#include <stdio.h>
int main(){
 for(int fps=30;fps<=120;fps*=2)for(int dir=-1;dir<=1;dir++){
    Sprint s={0};float st=1;int64_t pos[]={12345678,4567890,200},mark=0;
    float v[]={dir==0?7.2f:dir*12.f,dir==0?9.6f:0,0};
    int dx=lround(v[0]*65536./fps),dy=lround(v[1]*65536./fps);
    for(int i=1;i<=5*fps;i++){
        pos[0]+=dx;pos[1]+=dy;
        sprintTravel(&s,i*1000/fps,1,1,.80f,.12f,v,&st,pos);
        if(i==fps)mark=pos[0];
    }
    double actual=(pos[0]-mark)/(4.*fps*dx);
    printf("%d fps dir %d distance %.4fx log %.4fx\n",fps,dir,actual,s.measured);
    assert(fabs(actual-1.80)<.002 && fabs(s.measured-1.80)<.015 && pos[2]==200);
    assert(st>.40 && st<.43);
    int64_t prev=pos[0];
    assert(sprintTravel(&s,5016,1,1,.80f,.12f,v,&st,pos) && pos[0]==prev);
    assert(!sprintTravel(&s,5165,1,1,.80f,.12f,v,&st,pos) && pos[0]==prev);
    pos[0]+=65536;
    assert(!sprintTravel(&s,5180,1,1,.80f,.12f,v,&st,pos) && pos[0]==prev+65536);
    for(int i=1;i<400;i++){
        pos[0]+=dx;pos[1]+=dy;
        sprintTravel(&s,5180+i*1000/fps,1,1,.80f,.2f,v,&st,pos);
    }
    assert(s.exhausted);
    sprintTravel(&s,22000,0,0,.80f,.2f,v,&st,pos);assert(!s.exhausted);
 }
 // Regression: snappy 120ms cold-start, 60-degree cornering, and downhill momentum stay active
 {
    Sprint s={0}; float st=1, v[]={12.f,0.f,0.f}; int64_t pos[]={2000000,2000000,400000};
    for(int t=16;t<=160;t+=16){
        pos[0]+=lround(12.*65536./60.);
        sprintTravel(&s,t,1,1,.80f,.12f,v,&st,pos);
    }
    assert(s.running); // Must activate within 160ms (tuned 120ms calibration)
    // Carve a 60-degree turn (cos 60 = 0.50 > 0.35 threshold) without dropping sprint
    float vTurn[]={6.f,10.392f,0.f};
    pos[0]+=lround(12.*65536./60.);
    assert(sprintTravel(&s,176,1,1,.80f,.12f,vTurn,&st,pos) && s.running);
    // Downhill momentum bump (1.55x base speed) + step down stays active
    float vDown[]={9.3f,16.108f,0.f};
    pos[0]+=lround(6.*65536./60.); pos[1]+=lround(10.392*65536./60.); pos[2]-=32768;
    assert(sprintTravel(&s,192,1,1,.80f,.12f,vDown,&st,pos) && s.running && s.downStops==0);
 }
}
