#include "../src/LevelPoints.c"
#include <assert.h>
int main(void){
    active=inWorld=1;
    MsvcWStr msg={0};msg.res=15;msg.size=10;msg.u.ptr=L"/READY off";
    state.zReadyAt=45678;
    assert(onChat(NULL,&msg) && !showCooldownCue);
    assert(!cooldownChat(L"/readying"));
    assert(cooldownChat(L"/ready other") && !showCooldownCue);
    assert(cooldownChat(L"/ready on") && showCooldownCue && state.zReadyAt==45678);
    HDC dc=CreateCompatibleDC(NULL);
    HBITMAP bmp=CreateBitmap(HUD_W,HUD_H,1,32,NULL);
    assert(dc && bmp);
    HGDIOBJ old=SelectObject(dc,bmp);
    int x=HUD_CX+HUD_CORE_W+17,y=89;
    box(dc,0,0,HUD_W,HUD_H,RGB(0,0,0));
    for(int i=0;i<3;i++){
        int left=x+42*i;
        drawCooldownCue(dc,left,y,i+1);
        for(int j=0;j<3;j++)assert(GetPixel(dc,left+j*13,y+40)==(j<=i?GOLD:RGB(60,76,96)));
        assert(GetPixel(dc,left,y+43)==0);
        drawCooldownCue(dc,left,y,CUE_READY);
        assert(GetPixel(dc,left-2,y)==MINT && GetPixel(dc,left+39,y)==MINT);
        assert(GetPixel(dc,left+18,y+18)==0);
    }
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    puts("PASS chat toggle, three HUD slots and GDI pixels");
}
