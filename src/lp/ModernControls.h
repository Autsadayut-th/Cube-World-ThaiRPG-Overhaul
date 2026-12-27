#pragma once
#include <stdint.h>
#include <wchar.h>
static const wchar_t *const skillOrders[]={L"ZXC",L"ZCX",L"XZC",L"XCZ",L"CZX",L"CXZ"};
static volatile unsigned skillOrder;
static unsigned shiftHoldMs=140;
static wchar_t modernKey(int slot){return skillOrders[skillOrder%6][slot];}
static const wchar_t *modernTag(int slot){
    wchar_t key=modernKey(slot);
    return key=='X'?L"[X]":key=='Z'?L"[Z]":L"[C]";
}
typedef struct {uint64_t start;int down,cancelled,sprint;} ShiftGesture;
static ShiftGesture gesture;
// Return a dash only on a short release. A cancelled hold must be released first.
static int shiftEvent(ShiftGesture *g,uint64_t now,int down,int allowed){
    if(down){
        if(!g->down){g->start=now;g->cancelled=0;}
        g->down=1;
        if(!allowed)g->cancelled=1;
        g->sprint=!g->cancelled && now-g->start>=shiftHoldMs;
        return 0;
    }
    int tap=allowed && g->down && !g->cancelled && !g->sprint && now-g->start<shiftHoldMs;
    *g=(ShiftGesture){0};
    return tap;
}
