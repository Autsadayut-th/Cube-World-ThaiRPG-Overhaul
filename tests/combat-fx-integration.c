#include "../src/LevelPoints.c"
#include <assert.h>
int main(void){
    static _Alignas(16) BYTE target[0x2000];
    *(int64_t*)(target+24)=-655360;
    FloatCamera cam={.valid=1,.pitch=90,.distance=8};
    FloatQuad a={0},b={0};
    for(unsigned mask=1;mask<=15;mask++){
        floatSpirit(target,mask);
        FloatEvent *e=&floatEvents[floatSerial%FT_SLOTS];
        assert(e->fxMask==mask);
        assert(floatProject(&cam,e,e->born,&a)&&a.fxMask==mask);
        assert(floatProject(&cam,e,e->born+539,&b)&&b.fxMask==mask);
        assert(b.y<a.y && fabsf(a.impactY-b.impactY)<.0001f);
        assert(floatProject(&cam,e,e->born+540,&b)&&!b.fxMask);
    }
    floatCrit(target,L"%u",55);
    FloatEvent *e=&floatEvents[floatSerial%FT_SLOTS];
    assert(e->fxMask==16 && floatProject(&cam,e,e->born+359,&a)&&a.fxMask==16);
    assert(floatProject(&cam,e,e->born+360,&b)&&!b.fxMask);
    combatFxDetail=1;
    assert(floatProject(&cam,e,e->born,&b)&&b.fxStrength<a.fxStrength);
    combatFxDetail=0;
    assert(floatProject(&cam,e,e->born,&b)&&!b.fxMask&&b.alpha==1);
    combatFxDetail=2;
    floatNumber(target,RGB(255,178,55),L"%u",99);
    assert(!floatEvents[floatSerial%FT_SLOTS].fxMask);
    unsigned last=floatSerial;floatingText=0;
    floatSpirit(target,15);floatCrit(target,L"%u",10);
    assert(floatSerial==last);
    puts("PASS 15 element combinations, anchored effects, critical expiry, reduced and off");
}
