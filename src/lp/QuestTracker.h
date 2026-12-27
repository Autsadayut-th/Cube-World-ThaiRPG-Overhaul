#pragma once

// Slot zero already drives the HUD. Keep the relative order of all other jobs.
static int nqPromote(State *s,unsigned slot){
    if(slot>=s->npcQuestCount || s->npcQuestCount>NQ_MAX ||
       s->npcQuestStatus[slot]!=1 || !s->key[0] ||
       strcmp(s->npcWorldId,g_activeWorldId))return 0;
    if(!slot)return 1;
    State next=*s;
    memmove(next.npcQuestType+1,s->npcQuestType,slot*sizeof(unsigned));
    memmove(next.npcQuestStatus+1,s->npcQuestStatus,slot*sizeof(unsigned));
    memmove(next.npcQuestTitle+1,s->npcQuestTitle,slot*sizeof(s->npcQuestTitle[0]));
    next.npcQuestType[0]=s->npcQuestType[slot];
    next.npcQuestStatus[0]=s->npcQuestStatus[slot];
    memcpy(next.npcQuestTitle[0],s->npcQuestTitle[slot],sizeof(s->npcQuestTitle[0]));
    if(!saveNpcQuests(&next))return 0;
    memcpy(s->npcQuestType,next.npcQuestType,sizeof s->npcQuestType);
    memcpy(s->npcQuestStatus,next.npcQuestStatus,sizeof s->npcQuestStatus);
    memcpy(s->npcQuestTitle,next.npcQuestTitle,sizeof s->npcQuestTitle);
    return 1;
}

static int nqTrackCommand(const wchar_t *cmd){
    if(_wcsnicmp(cmd,L"/track",6) || (cmd[6] && cmd[6]!=L' '))return 0;
    const wchar_t *arg=cmd+6;
    while(*arg==L' ')arg++;
    if(retouch || (*arg && (*arg<L'1' || *arg>L'6' || arg[1]))){
        queueChat(L"[เควสต์] ใช้ /track ดูรายการ หรือ /track 1–6 เลือกงานในโหมด ThaiRPG",1.f,.8f,.4f);
        return 1;
    }
    wchar_t lines[NQ_MAX][160];
    unsigned count=0;
    AcquireSRWLockExclusive(&lock);
    if(!state.npcQuestCount){
        wcscpy(lines[count++],L"[เควสต์] ยังไม่มีงาน คุยกับชาวบ้านแล้วกด Y เพื่อรับงาน");
    }else if(*arg){
        if(nqPromote(&state,(unsigned)(*arg-L'1')))
            swprintf(lines[count++],160,L"[เควสต์] ติดตาม %ls แล้ว • ดูรายละเอียดที่ [L]",nqActiveTitle(&state));
        else wcscpy(lines[count++],L"[เควสต์] เลือกงานไม่ได้ ตรวจหมายเลขด้วย /track หรือรอให้โหลดโลกเสร็จ");
    }else{
        for(unsigned i=0;i<state.npcQuestCount && i<NQ_MAX;i++){
            unsigned type=state.npcQuestType[i];
            swprintf(lines[count++],160,L"%ls%u. %ls • ประมาณ %u EXP + %u ทอง",
                     i?L"":L"[ติดตาม] ",i+1,state.npcQuestTitle[i],
                     nqRewardExp(&state,type),nqRewardGold(&state,type));
        }
    }
    ReleaseSRWLockExclusive(&lock);
    if(!*arg && count>1)queueChat(L"[เควสต์] พิมพ์ /track ตามด้วยเลขงาน เช่น /track 2 เพื่อย้ายขึ้นอันดับแรก",1.f,.85f,.4f);
    for(unsigned i=0;i<count;i++)queueChat(lines[i],.55f,.92f,1.f);
    return 1;
}
