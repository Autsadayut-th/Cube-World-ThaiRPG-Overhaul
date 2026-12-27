#include "../src/LevelPoints.c"
#include <assert.h>
int main(void){
    state.player=&state;
    wcscpy(state.key,L"hunttest");
    state.stats.kills=77;
    state.xp=555;
    active=inWorld=1;
    MsvcWStr msg={0};
    msg.res=7;msg.size=5;
    wcscpy(msg.u.buf,L"/hunt");
    assert(onChat(NULL,&msg));
    huntRecord(&huntSession,120,1,0,1);
    assert(!huntCommand(L"/hunter"));
    assert(huntCommand(L"/hunt resetX") && huntSession.kills==1);
    msg.res=15;msg.size=11;msg.u.ptr=L"/HUNT reset";
    int first=chatTail;
    assert(onChat(NULL,&msg));
    assert(wcsstr(chatQueue[(first+1)%10].text,L"120 EXP"));
    assert(!huntSession.kills && !huntSession.exp && huntSession.character[0]);
    assert(state.stats.kills==77 && state.xp==555);
    puts("PASS hunt chat, reset summary and unchanged lifetime totals");
}
