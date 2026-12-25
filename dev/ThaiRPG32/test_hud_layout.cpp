#include "../../src/HudLayout.h"
#include <assert.h>
#include <stdio.h>
int main(){
    int sizes[][2]={{640,480},{800,600},{1024,768},{1280,720},{1366,768},{1280,800},{1280,1024},{1600,900},{1920,1080},{1920,1200},{2560,1440},{2560,1080},{3440,1440},{3840,2160},{5120,1440},{7680,4320}};
    for(auto &size:sizes){
        float w=size[0],h=size[1];
        auto p=layoutHud(w,h,464,80,true);
        auto b=layoutHud(w,h,468,114,false);
        assert(p.scale>0 && b.scale>0 && p.x>=7 && b.x>=7 && b.y>=0);
        assert(fabsf(p.x+232*p.scale-w/2)<1.01f);
        assert(fabsf(b.x+234*b.scale-w/2)<1.01f);
        assert(p.y>b.y+114*b.scale && h-p.y-80*p.scale>=79.99f);
        if(h==1080)assert(p.scale==1 && p.y==920);
        if(h==2160)assert(p.scale==2 && p.y==1840);
        printf("%dx%d HUD %.0fx%.0f at %.0f,%.0f\n",size[0],size[1],464*p.scale,80*p.scale,p.x,p.y);
    }
}
