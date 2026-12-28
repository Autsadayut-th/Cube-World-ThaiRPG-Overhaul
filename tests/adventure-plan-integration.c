#include "../src/LevelPoints.c"
#include <assert.h>

int main(void){
    Pillar4State p={0};
    unsigned cases=0;
    for(unsigned skill=0;skill<ADV_COUNT;skill++){
        for(unsigned rank=0;rank<=10;rank++){
            p.advRank[skill]=rank;
            unsigned sum=0;
            for(unsigned target=rank;target<=10;target++){
                if(target>rank)sum+=advUpgradeCost(target-1);
                for(unsigned mask=0;mask<16;mask++){
                    p.travelOwnedMask=mask;
                    AdventurePlan plan=advPlan(&p,skill,target,30,sum);
                    assert(plan.cost==sum && plan.affordable==target);
                    assert(plan.before==advSkillEffectiveValue(skill,30,rank,mask));
                    assert(plan.after-plan.before==6*(int)(target-rank));
                    if(sum)assert(advPlan(&p,skill,target,1,sum-1).affordable==target-1);
                    cases++;
                }
            }
        }
    }
    active=inWorld=1;
    state.gold=180;state.level=1;
    state.p4.travelOwnedMask=1u<<TRAVEL_REINS;
    MsvcWStr msg={0};msg.res=15;msg.u.ptr=L"/ADV 3 5";msg.size=8;
    assert(onChat(NULL,&msg));
    assert(wcsstr(chatQueue[0].text,L"+20 → +50"));
    assert(wcsstr(chatQueue[1].text,L"ขั้น 1"));
    assert(!advPlanCommand(L"/adventure"));
    assert(advPlanCommand(L"/adv 3 11") && wcsstr(chatQueue[2].text,L"1–10"));
    assert(advPlanCommand(L"/adv 3 1") && wcsstr(chatQueue[4].text,L"เหลือ 0"));
    chatHead=chatTail=0;
    assert(advPlanCommand(L"/adv") && chatTail==ADV_COUNT+1);
    assert(state.gold==180 && !state.p4.advRank[ADV_RIDE] && !pendingP4Cmd);
    printf("PASS %u plans, exact budget, one gold short, chat and no purchases\n",cases);
}
