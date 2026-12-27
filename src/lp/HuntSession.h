#pragma once
#include <stdint.h>
#include <string.h>
#include <wchar.h>

typedef struct {
    wchar_t character[80];
    char world[64];
    uint64_t start,exp;
    unsigned kills,elite,boss,pet,deaths;
} HuntSession;

// All live accesses use the existing State lock. Never serialize this counter.
static void huntSync(HuntSession *h,const wchar_t *character,const char *world,uint64_t now){
    if(!character || !*character || !world || !*world){
        if(h->character[0])*h=(HuntSession){0};
        return;
    }
    if(!wcscmp(h->character,character) && !strcmp(h->world,world))return;
    *h=(HuntSession){.start=now};
    wcsncpy(h->character,character,79);
    strncpy(h->world,world,63);
}

static void huntRecord(HuntSession *h,unsigned exp,int elite,int boss,int pet){
    h->kills++;
    h->exp+=exp;
    h->elite+=!!elite;
    h->boss+=!!boss;
    h->pet+=!!pet;
}

static double huntRate(const HuntSession *h,uint64_t elapsed){
    return elapsed ? (double)h->exp*60000./elapsed : 0.;
}
