#pragma once
#include <math.h>

struct HudLayout { float x, y, scale; };

// Use the actual swap-chain dimensions each frame, including after a resize.
static inline HudLayout layoutHud(float width,float height,float w,float h,bool player){
    // Keep small text readable and avoid stretching on ultrawide displays.
    // Bottom margin 24px leaves y=82..134 aligned beside native HP/MP while y=0..78 stays right above them.
    float preferred=fmaxf(0.85f,height/1080.f);
    float margin=player ? roundf(24.f*fmaxf(1.f,preferred)) : roundf(10.f*preferred);
    float fit=fminf((width-16.f)/w,(height-margin-4.f)/h);
    float scale=floorf(h*fminf(preferred,fit))/h;
    if(scale<=0.f)return {0,0,0};
    float x=floorf((width-w*scale)*0.5f);
    float y=player ? height-margin-roundf(h*scale) : margin;
    return {x,y,scale};
}
