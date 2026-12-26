#pragma once
#include <stdint.h>
#include <math.h>
#define DUST_W 160
#define DUST_H 80
typedef struct {
    uint64_t time[4];
    unsigned count;
    int side;
} FootDust;
static void dustContact(FootDust *d,uint64_t now,float phase,int moving){
    if(!moving){d->side=0;return;}
    int side=phase<3.14159265f?1:-1;
    if(d->side==side || (d->count && now-d->time[(d->count-1)%4]<95))return;
    d->side=side;
    d->time[d->count++%4]=now;
}
// Transparent, short-lived voxel flecks. Relative to the default third-person camera.
static int dustPixels(const FootDust *d,uint64_t now,uint32_t *out){
    int drawn=0;
    for(unsigned n=0;n<4 && n<d->count;n++){
        unsigned idx=d->count-1-n;
        uint64_t age=now-d->time[idx%4];
        if(age>=310)continue;
        float t=age/310.f;
        int side=(idx&1)?1:-1;
        for(unsigned i=0;i<7;i++){
            unsigned k=idx*73+i*31;
            float u=t-(k%5)*.018f;
            if(u<0)continue;
            int x=80+side*(int)(10+(k%9)+u*(18+(k%37)));
            int y=39+(int)(u*17-(25+k%38)*u*(1-u))-(int)(k%7);
            int size=2+(int)((1-u)*(3+k%5));
            unsigned alpha=(unsigned)(172*(1-u)*(1-u));
            uint32_t color=(alpha<<24)|((i%3==0)?0xF4DEB4u:(i%3==1)?0xB49976u:0xD6C29Eu);
            for(int row=0;row<size;row++)for(int col=0;col<size;col++){
                int a=x+col,b=y+row;
                if((unsigned)a<DUST_W && (unsigned)b<DUST_H)
                    out[b*DUST_W+a]=color;
            }
            drawn=1;
        }
    }
    return drawn;
}
