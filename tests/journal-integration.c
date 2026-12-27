#include "../src/LevelPoints.c"
#include <assert.h>
int main(void){
    wchar_t tmp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"jrn",0,file));
    active=inWorld=miniVisible=1;
    wcscpy(miniWpScope,L"test");mini.playerX=-777;mini.playerY=999;
    MsvcWStr msg={0};msg.res=12;msg.u.ptr=L"/journal";msg.size=8;
    assert(onChat(NULL,&msg) && pendingOpenPanel==PANEL_JOURNAL);
    opened=ui.mode=PANEL_JOURNAL;
    Journal *j=&ui.journal;
    journalLoad(j);
    command(J_ROW+8);command(J_SAVE);
    assert(j->used[8] && j->x[8]==-777);
    command(J_NAME);
    for(const wchar_t *c=L"บ้านริมทะเล";*c;c++)journalChar(&ui,*c);
    journalChar(&ui,13);
    assert(!wcscmp(j->names[8],L"บ้านริมทะเล"));
    mini.playerX=44;command(J_SAVE);assert(j->x[8]==-777);command(J_SAVE);
    command(J_SHOW);assert(miniWpValid && miniWpX==44);
    wcscpy(miniWpScope,L"other");command(J_DELETE);command(J_DELETE);assert(j->used[8]);
    wcscpy(miniWpScope,L"test");command(J_DELETE);assert(j->used[8]);command(J_DELETE);assert(!j->used[8]);
    command(J_CLEAR);assert(!miniWpValid);
    wcscpy(state.key,L"test");loadNpcQuests(&state);
    state.npcQuestCount=2;state.npcQuestType[0]=NQ_MAP;state.npcQuestType[1]=NQ_BOSS;
    state.npcQuestStatus[0]=state.npcQuestStatus[1]=1;state.player=&state;ui.draft=state;
    command(J_TAB+1);command(J_ROW+1);command(J_TRACK);assert(state.npcQuestType[0]==NQ_BOSS);
    huntSync(&huntSession,state.key,g_activeWorldId,GetTickCount64());huntRecord(&huntSession,500,1,0,0);
    command(J_TAB+2);command(J_HUD);assert(huntHud);command(J_RESET);assert(huntSession.exp==500);
    command(J_RESET);assert(!huntSession.exp);
    assert(DeleteFileW(file));
    puts("PASS journal actions, Thai names, confirmations, world guard, tracking, HUD and reset");
}
