#include "../src/LevelPoints.c"
#include <assert.h>

int main(void){
    wchar_t tmp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"nqt",0,file));
    wcscpy(state.key,L"tracker");
    state.level=5;
    loadNpcQuests(&state);
    assert(!nqTrackCommand(L"/tracker"));
    assert(nqTrackCommand(L"/track") && !state.npcQuestCount);
    unsigned types[]={NQ_MAP,NQ_WATCH,NQ_PORTAL,NQ_GNOME,NQ_WILD,NQ_CASTLE};
    for(unsigned i=0;i<NQ_MAX;i++){
        state.npcQuestType[i]=types[i];
        state.npcQuestStatus[i]=1;
        wcscpy(state.npcQuestTitle[i],nqTitleFor(types[i]));
    }
    state.npcQuestCount=NQ_MAX;
    state.jobProgress=2;state.castle=3;state.npcQuestsDone=8;
    state.npcOfferPending=1;state.npcOfferType=NQ_BOSS;
    assert(nqTrackCommand(L"/track 10") && state.npcQuestType[0]==NQ_MAP);
    assert(!nqPromote(&state,6));
    assert(nqTrackCommand(L"/TRACK 6"));
    assert(state.npcQuestType[0]==NQ_CASTLE && !wcscmp(nqActiveTitle(&state),nqTitleFor(NQ_CASTLE)));
    assert(nqRewardGold(&state,NQ_CASTLE)==520);
    loadNpcQuests(&state);
    assert(state.npcQuestCount==6 && state.npcQuestType[0]==NQ_CASTLE);
    for(unsigned i=1;i<6;i++)assert(state.npcQuestType[i]==types[i-1] && state.npcQuestStatus[i]==1);
    assert(state.jobProgress==2 && state.castle==3 && state.npcQuestsDone==8);
    assert(state.npcOfferPending && state.npcOfferType==NQ_BOSS);
    strcpy(g_activeWorldId,"another");
    assert(!nqPromote(&state,2) && state.npcQuestType[0]==NQ_CASTLE);
    loadNpcQuests(&state);
    assert(!state.npcQuestCount);
    assert(DeleteFileW(file));
    puts("PASS quest tracking, six slots, reload, pending offer and world isolation");
}
