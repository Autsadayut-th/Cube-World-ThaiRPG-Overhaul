#pragma once

// Compare progress within the active tier and toward a higher rarity set.
static unsigned setMaterialFocus(const SetBonusSummary *s){
    unsigned best=0;
    for(unsigned i=1;i<=5;i++)if(s->matPieces[i]>s->matPieces[best])best=i;
    return best;
}

static unsigned setNextRarityCount(unsigned count){
    return count<4?4:count<6?6:count<8?8:0;
}

static unsigned setNextTemper(unsigned rank){
    return rank<5?5:rank<8?8:rank<10?10:0;
}

static void setPlanChat(void){
    if(retouch){
        queueChat(L"[เซ็ต] ใช้ได้ในโหมด ThaiRPG ปกติ",1.f,.8f,.4f);
        return;
    }
    AcquireSRWLockShared(&lock);
    SetBonusSummary s=state.setBonus;
    ReleaseSRWLockShared(&lock);
    wchar_t line[180];
    unsigned tier=s.rarTier?s.rarTier:1,have=s.rarPieces[tier],goal=setNextRarityCount(have);
    if(goal)swprintf(line,180,L"[ระดับ] %lsขึ้นไป %u ชิ้น • อีก %u ชิ้นถึงโบนัส %u ชิ้น",rarityNames[tier],have,goal-have,goal);
    else swprintf(line,180,L"[ระดับ] %lsขึ้นไป %u ชิ้น • ครบโบนัส 8 ชิ้นแล้ว",rarityNames[tier],have);
    queueChat(line,.55f,.95f,.85f);
    if(tier<6 && s.rarPieces[tier+1]){
        unsigned higher=tier+1;
        while(higher<6 && s.rarPieces[higher+1]==s.rarPieces[higher])higher++;
        swprintf(line,180,L"[ระดับถัดไป] %lsขึ้นไป %u/4 • ขาด %u ชิ้น • นับเฉพาะเซ็ตระดับสูงสุดที่ครบ",
                 rarityNames[higher],s.rarPieces[higher],4-s.rarPieces[higher]);
        queueChat(line,1.f,.86f,.42f);
    }
    unsigned mat=setMaterialFocus(&s);
    have=s.matPieces[mat];
    goal=have<2?2:4;
    if(!mat)wcscpy(line,L"[วัสดุ] สวมวัสดุกลุ่มเดียวกัน 2 ชิ้นเพื่อเปิดโบนัสแรก");
    else if(have>=4)swprintf(line,180,L"[วัสดุ] %ls %u ชิ้น • ครบโบนัส 4 ชิ้นแล้ว",p3MaterialGroupName(mat),have);
    else swprintf(line,180,L"[วัสดุ] %ls %u ชิ้น • อีก %u ชิ้นถึงโบนัส %u ชิ้น",p3MaterialGroupName(mat),have,goal-have,goal);
    queueChat(line,.55f,.92f,1.f);
    goal=setNextTemper(s.temperRank);
    if(goal)swprintf(line,180,L"[ตีบวก] ขั้นที่นับ +%u • อีก %u ขั้นถึง +%u • ไม่นับอาวุธร้าว",s.temperRank,goal-s.temperRank,goal);
    else wcscpy(line,L"[ตีบวก] ได้โบนัสสูงสุด +10 แล้ว");
    queueChat(line,1.f,.86f,.42f);
}
