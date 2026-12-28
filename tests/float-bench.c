// Optional synthetic WARP benchmark. Link with float-warp.cpp and -DFLOAT_BENCH.
#include "../src/LevelPoints.c"
#include <assert.h>
void benchFrame(void *swap,unsigned frame){
    static BYTE p[0x1600],target[0x1600];
    if(!frame){
        floatsReset();
        floatCamera.pitch=90;floatCamera.valid=1;
        *(int64_t*)(target+0x18)=-10*65536LL;
        for(int i=0;i<7;i++)floatNumber(target,RGB(255,180,60),L"+%u EXP",100+i);
    }
    SpiritSummary sp={.fire=1,.ice=1,.wind=1,.unholy=1,.total=4};
    float damage;
    unsigned mask=spiritTriggerProcs(p,target,&sp,100,50,&damage);
    assert(mask==15 && damage>0);
    if(frame%10==0)floatSpirit(target,mask);
    drawFloatingText(swap);
}
