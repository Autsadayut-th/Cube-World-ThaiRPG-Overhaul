#include <assert.h>
#include <stdio.h>
#include "../src/lp/Sprint.h"
#include "../src/lp/SprintPose.h"
int main(void){
    Sprint s={0}; float v[]={10,0},st=1;
    int64_t pos[]={5000000,5000000,0};
    for(int i=1;i<=30;i++){
        pos[0]+=10486;
        sprintTravel(&s,i*16,1,1,.8f,.12f,v,&st,pos);
    }
    assert(s.running);
    s.jumpUntil=1880;
    for(int i=1;i<=40;i++){
        int64_t x=pos[0],z=i*(40-i)*320;
        pos[0]+=10486;pos[2]=z;
        assert(sprintTravel(&s,480+i*16,1,3,.8f,.12f,v,&st,pos));
        assert(s.jumping && pos[2]==z && pos[0]-x==18875);
    }
    Sprint copy=s;
    assert(!sprintTravel(&copy,1136,0,3,.8f,.12f,v,&st,pos));
    copy=s;copy.jumpUntil=1130;
    assert(!sprintTravel(&copy,1136,1,3,.8f,.12f,v,&st,pos));
    pos[0]+=10486;
    assert(sprintTravel(&s,1136,1,1,.8f,.12f,v,&st,pos) && !s.jumping);
    // Regression: high-speed jump launch (0.65 blk = 42598) + 1.45x AuraSwiftness must NOT drop sprint mid-air
    {
        s.jumpUntil=2600;
        float vSwift[]={14.5f,0}; // 1.45x of base 10.0
        pos[0]+=42598; pos[2]+=15728;
        assert(sprintTravel(&s,1152,1,3,.24f,.12f,vSwift,&st,pos) && s.running && s.jumping);
        int64_t xBefore=pos[0];
        pos[0]+=15204; pos[2]+=10000;
        assert(sprintTravel(&s,1168,1,3,.24f,.12f,vSwift,&st,pos) && s.running && s.jumping && pos[0]>xBefore+15204);
    }
    _Alignas(8) unsigned char p[0x1600]={0}; SprintPose q={0};
    *(void**)(p+0xc38)=p;
    float *body=(float*)(p+0xc38+0x68);
    *body=3;
    assert(sprintPoseStep(&q,p,100,2,0,.5f)==1 && *body<-25);
    sprintPoseStep(&q,p,116,0,0,0);
    assert(*body==3);
    puts("PASS jump XY, native Z, release, timeout, landing, dash pose restore");
}
