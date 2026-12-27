#include "../src/LevelPoints.c"
#include <assert.h>
int main(void){
    wchar_t tmp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"ctr",0,file));
    static BYTE player[0x1600];
    int *gold=(int*)(player+0xAAC);
    wcscpy(state.key,L"hero");state.player=player;
    contractKill(&state,player,0,0,0,0);
    assert(contractBook.done[0]==1 && contractBook.done[1]==1);
    for(int i=2;i<24;i++)assert(!contractBook.done[i]);
    state.zoneRing=3;state.combo=12;state.hasPetActive=1;
    state.setBonus.matGroup=1;state.setBonus.temperTier=1;
    for(int i=0;i<70;i++){
        state.isNight=i%2;
        contractKill(&state,player,1,1,1,i%2?MOB_CHAMPION:MOB_MYTHIC);
    }
    unsigned total=0;
    for(unsigned i=0;i<CONTRACT_COUNT;i++){
        assert(contractBook.done[i]==contracts[i].count);
        total+=contracts[i].gold;
    }
    assert(*gold==total);
    contractCharacter[0]=0;
    contractKill(&state,player,1,1,1,MOB_MYTHIC);
    assert(*gold==total);
    wcscpy(state.key,L"second");assert(contractSync(&state) && !contractBook.done[0]);
    wcscpy(state.key,L"hero");strcpy(g_activeWorldId,"secondworld");
    assert(contractSync(&state) && !contractBook.done[0]);
    strcpy(g_activeWorldId,"world_default");assert(contractSync(&state) && contractBook.done[0]==10);
    opened=ui.mode=PANEL_JOURNAL;
    command(panelHit(opened,700,40));assert(ui.journal.page==4);
    command(panelHit(opened,288,460));command(panelHit(opened,55,370));
    assert(ui.journal.chapter==3 && ui.journal.contract==5);
    state.zoneRing=state.combo=state.hasPetActive=0;
    memset(&state.setBonus,0,sizeof state.setBonus);
    for(int offset=0;offset<2;offset++){
        wcscpy(state.key,offset?L"almostFull":L"full");
        state.isNight=0;*gold=CT_GOLD_LIMIT-offset;
        for(int k=0;k<15;k++)contractKill(&state,player,0,0,0,0);
        assert(*gold==CT_GOLD_LIMIT-offset);
        contractCharacter[0]=0;assert(contractSync(&state));
        assert(contractBook.done[0]==(10|CT_PENDING) && contractBook.done[1]==(15|CT_PENDING));
        *gold=CT_GOLD_LIMIT-35;
        contractKill(&state,player,0,0,0,0);
        assert(*gold==CT_GOLD_LIMIT && contractBook.done[0]==10 && (contractBook.done[1]&CT_PENDING));
        *gold=0;contractCharacter[0]=0;
        contractKill(&state,player,0,0,0,0);
        contractCharacter[0]=0;contractKill(&state,player,0,0,0,0);
        assert(*gold==55 && contractBook.done[1]==15);
    }
    wcscpy(state.key,L"sameKill");
    state.level=MAX_LEVEL;
    *gold=CT_GOLD_LIMIT;
    assert(contractSync(&state));
    contractBook.done[0]=9;contractBook.done[1]=14;
    contractKill(&state,player,0,0,0,0);
    assert(contractBook.done[0]==(10|CT_PENDING) && contractBook.done[1]==(15|CT_PENDING));
    *gold=0;contractCharacter[0]=0;
    contractKill(&state,player,0,0,0,0);
    assert(*gold==90);
    contractCharacter[0]=0;
    contractKill(&state,player,0,0,0,0);
    assert(*gold==90);
    assert(DeleteFileW(file));
    printf("PASS 24 contracts, %u gold once, reload, world and character isolation, board controls\n",total);
}
