#include <math.h>
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include "../src/lp/SprintPose.h"
int main(){
 _Alignas(8) unsigned char p[0x1600]={0};
 unsigned char *anim=p+0xc38;
 SprintPose q={0};
 assert(sprintPoseStep(&q,p,0,1,0,1.5f)==2);
 *(void**)anim=p;
 float *body=(float*)(anim+0x68), *left=(float*)(anim+0x38), *right=(float*)(anim+0x44);
 *body=2; p[0x68]=7; *(float*)(p+0x128)=1; *(float*)(p+0x12c)=1;
 int flips=0;float prev=0;
 for(int t=16;t<=4016;t+=16){
    assert(sprintPoseStep(&q,p,t,1,0,1.5f)==1);
    assert(*body>=-8.001f && *body<2 && fabsf(*left)<=52.001f && *left== -*right);
    assert(*(float*)(anim+0xcc) * *left<=0);
    if(prev * *left<0)flips++;
    prev=*left;
 }
 assert(flips>=22 && flips<=24);
 *left=45;p[0x68]=1;
 assert(sprintPoseStep(&q,p,4032,1,3,1.5f)==3 && *left==45 && *body==2 && *right==0);
 p[0x68]=0;*(float*)(p+0x128)=15;
 assert(sprintPoseStep(&q,p,4048,1,5,1.5f)==5);
 *(float*)(p+0x128)=0;
 assert(sprintPoseStep(&q,p,4064,1,0,1.5f)==5); assert(sprintPoseStep(&q,p,4600,1,0,1.5f)==1);
 assert(sprintPoseStep(&q,p,4620,0,0,1.5f)==0 && *body==2 && *left==45);
 assert(*(float*)(anim+0xcc)==0);
 for(int rate=30;rate<=120;rate*=2){
    for(int j=0;j<3;j++){
        float ratio=1.f+.25f*j; int crossings=0; float previous=0;
        q=(SprintPose){0};
        *left=0;
        for(int k=1;k<=rate*10;k++){
            assert(sprintPoseStep(&q,p,k*1000/rate,1,0,ratio)==1);
            float foot=*(float*)(anim+0xcc);
            if(previous*foot<0)crossings++;
            previous=foot;
            if(k>rate)assert(fabsf(*body+8)<.001f);
        }
        assert(fabsf(crossings-38.f*ratio)<=2);
        printf("%d fps %.2fx: %d half cycles in 10s\n",rate,ratio,crossings);
        sprintPoseStep(&q,p,10010,0,0,0);
    }
 }
 puts("PASS pose layout guard, lean, alternate swing, attack/roll, restore");
}
