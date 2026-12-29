#include "../src/LevelPoints.c"
#include <assert.h>
static BYTE p[0x1600],mob[0x1600];
static ULONGLONG clock43;
static void defeat(int elite,int boss){
    lwReadyNatural(clock43,0);
    ++*(uint64_t*)(mob+8);
    lwKill(mob,elite,boss,++clock43);
}
int main(void){
    waveSpawns=0; // Natural enemies only. Native wave readiness is tested in v43-effects.
    wchar_t tmp[MAX_PATH];assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"g43",0,file));
    active=inWorld=1;state.player=p;wcscpy(state.key,L"hero");
    assert(WritePrivateProfileStringW(state.key,L"xp",L"456",file));
    p[0x14c]=3;*(float*)(p+0x180)=100;
    mob[0x60]=HOSTILE;*(unsigned*)(mob+0x64)=77;
    clock43=GetTickCount64();lwSync(&state,p,clock43);assert(lwAvailable());
    assert(lwChat(L"/arena") && lw.trial.kind==1);
    *(int64_t*)(mob+0x10)=257*65536LL;defeat(0,0);assert(!lw.trial.count);
    *(int64_t*)(mob+0x10)=0;
    defeat(0,0);lwKill(mob,0,0,clock43);assert(lw.trial.count==1);
    defeat(0,0);defeat(0,0);assert(lw.trial.wave==2);
    defeat(0,0);assert(!lw.trial.count);
    defeat(1,0);defeat(1,0);assert(lw.trial.wave==3);
    defeat(1,0);assert(!lw.book.honor);
    defeat(0,1);assert(!lw.trial.kind && lw.book.honor==30 && lw.book.stones==2);
    lwChat(L"/guild monk");state.activeUntil=clock43+100;
    assert(lwStat(1,clock43)>1 && lwStat(1,clock43+100)==1 && !lw.book.stones);
    lwChat(L"/guild off");lwChat(L"/guild monk");assert(lw.book.stance==1);
    lwChat(L"/guild necro");assert(lw.book.stance==1);
    lwChat(L"/guild boss");defeat(1,1);defeat(1,1);
    assert(lw.book.completed==1 && lw.book.stones==1);
    lw.camp=1;lwAuto(lw.next);assert(lw.trial.kind==LW_PORTAL);
    for(int i=0;i<4;i++)defeat(0,0);
    assert(lw.trial.wave==2);defeat(1,0);assert(lw.book.honor==55);
    lwChat(L"/guild necro");assert(lwStat(2,clock43)>1 && p[0x14c]==3);
    lw.nearTown=1;lw.tx=-1;lw.ty=42;
    for(int n=0;n<3;n++){
        lwChat(L"/guild raid");assert(lw.trial.kind==LW_RAID);
        for(int i=0;i<6;i++)defeat(0,0);
        int price=100;onBuyPrice(NULL,NULL,&price);assert(price==(n==0?95:90));
    }
    assert(lw.book.honor==100 && lwView(clock43).species==1);
    lw.tx=256;assert(!lwLocal());
    strcpy(g_activeWorldId,"other");lwSync(&state,p,clock43);assert(!lw.book.honor);
    strcpy(g_activeWorldId,"world_default");lwSync(&state,p,clock43);
    assert(lw.ready && lw.book.honor==100 && lw.book.stance==2);
    opened=ui.mode=PANEL_JOURNAL;command(panelHit(opened,722,40));assert(ui.journal.page==5);
    command(panelHit(opened,500,110));assert(lw.trial.kind==LW_ARENA);
    lwReadyNatural(clock43,1);lwSync(&state,p,clock43+310000);
    assert(lw.trial.kind==LW_ARENA && !lw.trial.end);
    lwReadyNatural(clock43+310001,0);assert(lw.trial.end==clock43+610001);
    lwSync(&state,p,lw.trial.end);assert(!lw.trial.kind);
    lwChat(L"/arena");*(float*)(p+0x180)=0;lwSync(&state,p,clock43);assert(!lwAvailable() && !lw.trial.kind);
    *(float*)(p+0x180)=100;wcscpy(state.key,L"second");lwSync(&state,p,clock43);assert(!lw.book.honor);
    assert(WritePrivateProfileStringW(L"hero",lw.world,L"broken",file));
    wcscpy(state.key,L"hero");lwSync(&state,p,clock43);assert(!lw.ready);
    assert(GetPrivateProfileIntW(state.key,L"xp",0,file)==456);
    assert(DeleteFileW(file));puts("PASS guild, trials, events, prestige, price, journal, persistence and legacy XP");
}
