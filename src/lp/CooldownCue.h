#pragma once
#include <stdint.h>

// Tile states come from drawLevelBar: locked, ready, active, cooling down.
enum { CUE_NONE=0, CUE_READY=4 };
static unsigned cooldownCue(unsigned tile,uint64_t now,uint64_t readyAt){
    if(!readyAt)return CUE_NONE;
    if(tile==1 && now>=readyAt && now-readyAt<1200)return CUE_READY;
    if(tile!=3 || now>=readyAt || readyAt-now>3000)return CUE_NONE;
    return 3u-(unsigned)((readyAt-now-1)/1000);
}
