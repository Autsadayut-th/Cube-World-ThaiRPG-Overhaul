#define paintOverlay captureHud
#include "../src/LevelPoints.c"
#include <assert.h>
static int frames,visible,changed;
unsigned char captureHud(void *swap,const void *data,int w,int h,int hud,int dirty,int cursor,int x,int y,float *rect){
    assert(hud==2 && w==HUD_W && h==HUD_H);
    const unsigned *pixels=data;
    int dock=0,center=0;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        if(!(pixels[j*w+i]>>24))continue;
        if(i>=HUD_CX+HUD_CORE_W+10 && j>=82)dock++;
        if(i>=HUD_CX && i<HUD_CX+HUD_CORE_W && j<52)center++;
    }
    assert(center>0);
    visible=dock>0;changed=dirty;frames++;
    return 1;
}
int main(void){
    static BYTE p[0x1600];state.player=p;state.level=20;state.cls=CLS_MAGE;
    active=inWorld=seenMouse=seenFrame=1;
    for(int order=0;order<6;order++){
        skillOrder=order;chatActive=0;drawLevelBar(NULL);assert(visible);
        chatActive=1;drawLevelBar(NULL);assert(!visible && changed);
        for(int i=0;i<3;i++)assert(!window(NULL,NULL,WM_KEYDOWN,modernKey(i),0));
        assert(!pendingActiveSkill && !pendingNova && !pendingSkillZ);
        drawLevelBar(NULL);assert(!visible);
        chatActive=0;drawLevelBar(NULL);assert(visible && changed);
    }
    state.zReadyAt=GetTickCount64()+10000;ULONGLONG expiry=state.zReadyAt;
    chatActive=1;drawLevelBar(NULL);assert(!visible);
    chatActive=0;drawLevelBar(NULL);assert(visible && state.zReadyAt==expiry && frames==26);
    puts("PASS chat hides only skill dock, restores cached HUD and preserves input & cooldowns for all 6 bindings");
}
