// clang tests/borderless-integration.c -luser32 -o borderless.exe
#include "../src/lp/Borderless.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    BorderlessState b={0};
    HWND h=CreateWindowW(L"STATIC",L"Frame test",WS_OVERLAPPEDWINDOW,
                         80,80,640,480,NULL,NULL,NULL,NULL);
    assert(h && !borderlessToggle(&b,NULL));
    RECT before,after;
    LONG style=GetWindowLongW(h,GWL_STYLE);
    MONITORINFO mi={sizeof mi};
    assert(GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi));
    assert(GetWindowRect(h,&before));
    for(int i=0;i<10;i++){
        assert(borderlessToggle(&b,h) && b.target==h);
        assert(GetWindowRect(h,&after) && EqualRect(&after,&mi.rcMonitor));
        assert(!(GetWindowLongW(h,GWL_STYLE)&WS_CAPTION));
        assert(borderlessToggle(&b,h) && !b.target);
        assert(GetWindowRect(h,&after) && EqualRect(&before,&after));
        assert(GetWindowLongW(h,GWL_STYLE)==style);
    }
    DestroyWindow(h);
    puts("PASS borderless 10 round trips");
}
