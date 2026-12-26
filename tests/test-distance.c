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
    assert(st>.42 && st<.45);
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
}
