#include "../src/LevelPoints.c"
#include <assert.h>
static _Alignas(16) BYTE p[0x2000],g[0x2300],node[256],display[256],speech[0x300],line[0x1b0],head[32],phrase[64];
static int visible[]={1};
int main(){
 wchar_t tmp[MAX_PATH];
 assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"npc",0,file));
 wcscpy(state.key,L"test");state.player=p;state.level=5;loadNpcQuests(&state);
 *(BYTE**)(g+0x430)=node;*(BYTE**)(node+0x68)=display;
 *(int**)(display+0xe0)=visible;*(int**)(display+0xe8)=visible+1;
 *(BYTE**)(g+0x418)=speech;*(BYTE**)(speech+0x1e8)=line;*(BYTE**)(speech+0x1f0)=line+sizeof line;
 *(BYTE**)line=head;*(BYTE**)head=phrase;*(BYTE**)phrase=head;
 wchar_t *text=L"สวัสดีนักเดินทาง";*(wchar_t**)(phrase+16)=text;
 *(size_t*)(phrase+32)=wcslen(text);*(size_t*)(phrase+40)=31;
 nqPollSpeech(&state,g,p);assert(state.npcOfferType==NQ_CASTLE);
 nqDecline(&state);wildVillager(&state,p);assert(state.npcOfferType==NQ_WILD);
 state.castle=7;
 nqDecline(&state);assert(!state.npcOfferPending && !wildMovie);
 for(unsigned t=NQ_WATCH;t<=NQ_WARDEN;t++){
    wildVillager(&state,p);assert(state.npcOfferType==t);nqDecline(&state);loadNpcQuests(&state);
 }
 visible[0]=0;nqPollSpeech(&state,g,p);visible[0]=1;nqPollSpeech(&state,g,p);
 assert(nqAccept(&state) && wildMovie && state.npcQuestCount==1);
 wildNearby[1]=(WildSight){1,20,0,1};wildNearby[2]=(WildSight){1,26,0,0};trackWildNpc(&state);
 assert(!state.wildQuest);
 for(int i=0;i<6;i++){
    wildNearby[i]=(WildSight){1,24,0,0};
    trackWildNpc(&state);trackWildNpc(&state);assert(wildCount(state.wildQuest)==i+1);
    loadNpcQuests(&state);assert(wildCount(state.wildQuest)==i+1 && nqFindSlot(&state,NQ_WILD)==0);
 }
 assert(!*(int*)(p+0xaac));nqPollSpeech(&state,g,p);
 assert(state.wildQuest==127 && state.npcQuestsDone==1 && !state.npcQuestCount);
 int gold=*(int*)(p+0xaac);assert(gold==60);
 loadNpcQuests(&state);wildVillager(&state,p);assert(state.npcOfferType==NQ_WATCH && *(int*)(p+0xaac)==gold);
 for(unsigned t=NQ_WATCH;t<=NQ_WARDEN;t++){
    assert(state.npcOfferType==t && nqAccept(&state));
    assert(!nqComplete(&state,p,t));
    state.isNight=0;villageKill(&state,HOSTILE,0);state.isNight=1;villageKill(&state,PASSIVE,1);
    assert(!state.jobProgress);
    for(unsigned i=0;i<jobGoal(t);i++){
       if(t==NQ_SMITH)jobEvent(&state,t);
       else villageKill(&state,HOSTILE,t==NQ_WARDEN);
       loadNpcQuests(&state);assert(state.jobProgress==i+1);
    }
    jobEvent(&state,t);assert(state.jobProgress==jobGoal(t));
    wildVillager(&state,p);loadNpcQuests(&state);
    assert(!activeJob(&state) && state.npcQuestsDone==t-NQ_WATCH+2);
    wildVillager(&state,p);
 }
 assert(state.jobDone==7 && !state.npcOfferPending);
 strcpy(g_activeWorldId,"separate");loadNpcQuests(&state);assert(!state.jobDone && !state.jobProgress);
 strcpy(g_activeWorldId,"world_default");loadNpcQuests(&state);assert(state.jobDone==7);
 puts("PASS jobs: night, smith, boss, persistence, world isolation, no duplicate rewards");
 wcscpy(state.key,L"other");loadNpcQuests(&state);assert(!state.wildQuest);
 nqOffer(&state,NQ_HUNT);wildVillager(&state,p);assert(state.npcOfferType==NQ_HUNT);
 wcscpy(state.key,L"castle");loadNpcQuests(&state);wildVillager(&state,p);
 assert(state.npcOfferType==NQ_CASTLE && nqAccept(&state) && castleScene==1);
 assert(!nqComplete(&state,p,NQ_CASTLE));
 state.isNight=0;villageKill(&state,HOSTILE,1);assert(state.castle==1);
 state.isNight=1;villageKill(&state,PASSIVE,1);assert(state.castle==1);
 for(int i=0;i<3;i++){
     villageKill(&state,HOSTILE,0);loadNpcQuests(&state);
     assert(state.castle==2+i && nqFindSlot(&state,NQ_CASTLE)>=0);
 }
 villageKill(&state,HOSTILE,1);state.nearSmith=0;castleAdvance(&state,1,0);assert(state.castle==4);
 state.nearSmith=133;castleAdvance(&state,1,0);assert(state.castle==5 && castleScene==2);
 villageKill(&state,HOSTILE,0);assert(state.castle==5);
 villageKill(&state,HOSTILE,1);assert(state.castle==6);
 gold=*(int*)(p+0xaac);wildVillager(&state,p);
 assert(state.castle==7 && castleScene==3 && *(int*)(p+0xaac)>=gold+500);
 loadNpcQuests(&state);assert(state.castle==7 && !nqComplete(&state,p,NQ_CASTLE));
 puts("PASS castle chapters, time, forge, boss, save and turn-in");
 DeleteFileW(file);puts("PASS NPC speech, decline, return, movie, 6 tracks, reload, turn-in once, existing offer");
}
