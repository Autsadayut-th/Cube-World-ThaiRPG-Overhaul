#include "../src/lp/Sprint.h"
#include "../src/lp/SprintPose.h"
#include <stdio.h>
#include <assert.h>
int main(void){
 for(int fps=30;fps<=120;fps*=2)for(int sign=-1;sign<=1;sign+=2){
    Sprint s={0}; SprintPose q={0};
    _Alignas(8) unsigned char p[0x1600]={0};
    *(void**)(p+0xc38)=p;
    int64_t pos[]={1200000,1600000,4000000};
    float v[]={12,0,0},st=1;
    int dx=lround(12.*65536/fps);
    for(int k=1;k<=fps*5;k++){
        int t=k*1000/fps;
        int part=k%(fps/2);
        int mode=k>fps*2 && part<fps/10?2:1;
        if(!part)pos[2]+=sign*65536;
        int64_t z=pos[2];
        pos[0]+=dx;
        int64_t x=pos[0];
        int on=sprintTravel(&s,t,1,mode,.8f,.12f,v,&st,pos);
        int pose=sprintPoseStep(&q,p,t,on,0,1.8f);
        assert(z==pos[2]);
        if(t>500){
            assert(on && pose==1 && q.blend==1 && q.hz>3.4f);
            if(mode==2)assert(pos[0]==x);
            else assert(pos[0]==x+llround(dx*.8f));
        }
    }
    assert(s.bridges>0 && s.steps>0);
    printf("PASS %d fps step %+d, %u short gaps, uninterrupted phase\n",fps,sign,s.bridges);
    for(int t=5010;t<=5350;t+=10)sprintTravel(&s,t,1,2,.8f,.12f,v,&st,pos);
    assert(!s.running);
    for(int t=5360;t<=5800;t+=10){pos[0]+=7864;sprintTravel(&s,t,1,1,.8f,.12f,v,&st,pos);}
    assert(s.running);
    for(int t=5810;t<=5880;t+=10){float zero[3]={0};assert(sprintTravel(&s,t,1,1,.8f,.12f,zero,&st,pos));}
    pos[2]+=2*65536;
    assert(!sprintTravel(&s,5890,1,1,.8f,.12f,v,&st,pos));
 }
}
