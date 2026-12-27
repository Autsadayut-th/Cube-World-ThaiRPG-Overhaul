#pragma once
#include <windows.h>

typedef struct {
    HWND target;
    WINDOWPLACEMENT placement;
    LONG frame;
} BorderlessState;

static int borderlessFrame(HWND h,LONG style){
    SetLastError(0);
    return SetWindowLongW(h,GWL_STYLE,style)!=0 || GetLastError()==0;
}

// Called on the window thread. Keep unrelated style changes made by the game.
static int borderlessRestore(BorderlessState *b){
    HWND h=b->target;
    if(!IsWindow(h))return 0;
    LONG style=GetWindowLongW(h,GWL_STYLE);
    if(!borderlessFrame(h,(style & ~WS_POPUP)|b->frame))return 0;
    if(!SetWindowPlacement(h,&b->placement) ||
       !SetWindowPos(h,NULL,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|
                     SWP_NOACTIVATE|SWP_FRAMECHANGED))return 0;
    b->target=NULL;
    return 1;
}

static int borderlessToggle(BorderlessState *b,HWND h){
    if(!IsWindow(h) || IsIconic(h))return 0;
    if(b->target)return b->target==h && borderlessRestore(b);
    LONG style=GetWindowLongW(h,GWL_STYLE);
    if((style & (WS_CHILD|WS_POPUP)) || !(style & WS_CAPTION))return 0;
    MONITORINFO mi={sizeof mi};
    b->placement.length=sizeof b->placement;
    if(!GetMonitorInfoW(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi) ||
       !GetWindowPlacement(h,&b->placement))return 0;
    RECT r=mi.rcMonitor;
    if(!(style & WS_VISIBLE))b->placement.showCmd=SW_HIDE;
    b->frame=style & WS_OVERLAPPEDWINDOW;
    b->target=h;
    if(IsZoomed(h))ShowWindow(h,SW_RESTORE);
    style=GetWindowLongW(h,GWL_STYLE);
    if(!borderlessFrame(h,(style & ~WS_OVERLAPPEDWINDOW)|WS_POPUP) ||
       !SetWindowPos(h,NULL,r.left,r.top,r.right-r.left,r.bottom-r.top,
                     SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED)){
        borderlessRestore(b);
        return 0;
    }
    return 1;
}
