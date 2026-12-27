#include "../src/LevelPoints.c"
#include <assert.h>

static int ask(wchar_t *text){
    chatHead=chatTail=0;
    MsvcWStr msg={0};
    msg.size=wcslen(text);
    if(msg.size<8){msg.res=7;wcscpy(msg.u.buf,text);}
    else{msg.res=64;msg.u.ptr=text;}
    return onChat(NULL,&msg);
}

int main(void){
    active=inWorld=1;
    assert(!ask(L"/helper"));
    assert(ask(L"/help") && chatTail==6);
    for(int i=1;i<=4;i++){
        wchar_t cmd[32];
        swprintf(cmd,32,L"/help %d",i);
        assert(ask(cmd) && chatTail==6);
    }
    for(size_t i=0;i<sizeof guideTopics/sizeof *guideTopics;i++){
        wchar_t cmd[64];
        swprintf(cmd,64,L"/help /%ls",guideTopics[i].name);
        assert(ask(cmd) && chatTail==(guideTopics[i].example?2:1));
        assert(wcsstr(chatQueue[0].text,guideTopics[i].summary));
    }
    assert(ask(L"/HELP   หมุด  ") && wcsstr(chatQueue[0].text,L"/wp"));
    assert(chatTail==2 && wcsstr(chatQueue[1].text,L"/wp save 1"));
    assert(ask(L"/help /WP") && wcsstr(chatQueue[1].text,L"/wp show"));
    assert(ask(L"/help worlds") && wcsstr(chatQueue[0].text,L"/world "));
    assert(ask(L"/help สัตว์") && wcsstr(chatQueue[0].text,L"/pet") && wcsstr(chatQueue[0].text,L"/wild"));
    assert(ask(L"/help ไม่พบแน่นอน") && wcsstr(chatQueue[0].text,L"ไม่พบ"));
    assert(!pendingOpenPanel && !g_wsPendingMidGameOpen && !pendingP4Cmd);
    puts("PASS 20 topics, 4 pages, Thai search, aliases, short and long chat strings");
}
