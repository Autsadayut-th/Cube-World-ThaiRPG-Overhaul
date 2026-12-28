#pragma once

typedef struct {
    unsigned cost,affordable;
    int before,after;
} AdventurePlan;

static AdventurePlan advPlan(const Pillar4State *p,unsigned skill,unsigned target,unsigned level,unsigned gold){
    AdventurePlan plan={0};
    if(skill>=ADV_COUNT || target>ADV_MAX_RANK || target<p->advRank[skill])return plan;
    unsigned rank=p->advRank[skill];
    plan.affordable=rank;
    plan.before=advSkillEffectiveValue(skill,level,rank,p->travelOwnedMask);
    plan.after=advSkillEffectiveValue(skill,level,target,p->travelOwnedMask);
    for(;rank<target;rank++){
        plan.cost+=advUpgradeCost(rank);
        if(plan.cost<=gold)plan.affordable=rank+1;
    }
    return plan;
}

static int advPlanCommand(const wchar_t *cmd){
    if(_wcsnicmp(cmd,L"/adv",4) || (cmd[4] && cmd[4]!=L' '))return 0;
    if(retouch){
        queueChat(L"[ผจญภัย] ใช้ได้ในโหมด ThaiRPG ปกติ",1.f,.8f,.4f);
        return 1;
    }
    AcquireSRWLockShared(&lock);
    Pillar4State p=state.p4;
    unsigned level=state.level,gold=state.gold>0?(unsigned)state.gold:0;
    ReleaseSRWLockShared(&lock);
    wchar_t line[180];
    const wchar_t *arg=cmd+4;
    while(*arg==L' ')arg++;
    if(!*arg){
        unsigned total=0;
        for(unsigned i=0;i<ADV_COUNT;i++){
            AdventurePlan plan=advPlan(&p,i,ADV_MAX_RANK,level,gold);
            total+=plan.cost;
            swprintf(line,180,L"%u. %ls %u/10 • ค่า +%d → +%d • ถึงขั้นเต็ม %u ทอง",
                     i+1,advSkillNames[i],p.advRank[i],plan.before,plan.after,plan.cost);
            queueChat(line,.55f,.92f,1.f);
        }
        swprintf(line,180,L"[ผจญภัย] มี %u ทอง • อัปเต็มทุกสายใช้ %u ทอง • ลอง /adv 3 5 เพื่อดูค่าขี่สัตว์ถึงขั้น 5",gold,total);
        queueChat(line,1.f,.86f,.42f);
        return 1;
    }
    if(*arg>=L'1' && *arg<=L'6' && arg[1]==L' '){
        unsigned i=*arg-L'1';
        arg++;
        while(*arg==L' ')arg++;
        unsigned target=!wcscmp(arg,L"10")?10:(*arg>=L'1' && *arg<=L'9' && !arg[1]?*arg-L'0':0);
        if(target){
            if(target<=p.advRank[i]){
                swprintf(line,180,L"[ผจญภัย] %ls อยู่ขั้น %u แล้ว • ถึงเป้าหมายแล้ว",advSkillNames[i],p.advRank[i]);
            }else{
                AdventurePlan plan=advPlan(&p,i,target,level,gold);
                swprintf(line,180,L"[%ls] ขั้น %u → %u • ค่า +%d → +%d • ใช้ %u ทอง",
                         advSkillNames[i],p.advRank[i],target,plan.before,plan.after,plan.cost);
                queueChat(line,.55f,.92f,1.f);
                if(plan.cost>gold)swprintf(line,180,L"ขาด %u ทอง • ตอนนี้ไปได้ถึงขั้น %u",plan.cost-gold,plan.affordable);
                else swprintf(line,180,L"ถ้าอัปจะเหลือ %u ทอง • เปิด /travel เพื่ออัปทีละขั้น",gold-plan.cost);
            }
            queueChat(line,1.f,.86f,.42f);
            return 1;
        }
    }
    queueChat(L"[ผจญภัย] /adv ดูรายการ • /adv <ทักษะ 1–6> <ขั้น 1–10>",1.f,.8f,.4f);
    return 1;
}
