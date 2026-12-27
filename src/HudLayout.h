#pragma once
#include <math.h>

typedef struct HudLayout { float x, y, scale; } HudLayout;

// Use the actual swap-chain dimensions each frame, including after a resize.
static inline HudLayout layoutHud(float width,float height,float w,float h,int player){
    // Keep small text readable and avoid stretching on ultrawide displays.
    // Bottom margin 24px leaves y=82..134 aligned beside native HP/MP while y=0..78 stays right above them.
    float preferred=fmaxf(0.85f,height/1080.f);
    float margin=player ? roundf(24.f*fmaxf(1.f,preferred)) : roundf(10.f*preferred);
    float fit=fminf((width-16.f)/w,(height-margin-4.f)/h);
    float scale=floorf(h*fminf(preferred,fit))/h;
    HudLayout out={0,0,0};
    if(scale<=0.f)return out;
    out.x=floorf((width-w*scale)*0.5f);
    out.y=player ? height-margin-roundf(h*scale) : margin;
    out.scale=scale;
    return out;
}

// Bottom-right version ribbon right above CubeModLoader's "Modloader: 7.3" footer,
// completely clear of the 3D CUBE WORLD logo, Modded text, glider, and center menu buttons.
static inline HudLayout layoutTitleBadge(float width,float height,float w,float h){
    float preferred=fmaxf(0.85f,fminf(2.0f,height/1080.f));
    float fitW=(width*0.36f)/w;
    float fitH=(height*0.09f)/h;
    float fit=fminf(fitW,fitH);
    float scale=floorf(h*fminf(preferred,fit))/h;
    HudLayout out={0,0,0};
    if(scale<=0.f)return out;
    float padX=roundf(fmaxf(14.f,width*0.012f));
    float padBottom=roundf(fmaxf(46.f,height*0.062f));
    out.x=floorf(width-w*scale-padX);
    out.y=floorf(height-h*scale-padBottom);
    out.scale=scale;
    return out;
}
