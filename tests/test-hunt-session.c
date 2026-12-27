#include "../src/lp/HuntSession.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    HuntSession h={0};
    huntSync(&h,L"A","world_default",100);
    huntRecord(&h,120,1,1,1);
    huntRecord(&h,0,0,0,0);
    huntSync(&h,L"A","world_default",30100);
    assert(h.start==100 && h.kills==2 && h.elite==1 && h.boss==1 && h.pet==1);
    assert(huntRate(&h,0)==0 && huntRate(&h,30000)==240 && huntRate(&h,120000)==60);
    for(int i=0;i<300;i++)huntRecord(&h,20000000,0,0,0);
    assert(h.exp==6000000120ULL);
    huntSync(&h,L"A","world_2",40000);
    assert(!h.kills && !h.exp && h.start==40000);
    huntRecord(&h,90,0,0,0);
    huntSync(&h,L"B","world_2",50000);
    assert(!h.kills && !h.exp && h.start==50000);
    huntSync(&h,NULL,"world_2",60000);
    assert(!h.character[0] && !h.start);
    puts("PASS hunt session rate, 64-bit EXP, world and character boundaries");
}
