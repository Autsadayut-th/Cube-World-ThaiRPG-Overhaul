#include <stdint.h>
#include <assert.h>
#include "../src/lp/Temper.h"
#include <stdio.h>
#include "../src/lp/ForgeBalance.h"
int main(void){
    for(unsigned i=0;i<10;i++)for(int guard=0;guard<=1;guard++){
        unsigned counts[6]={0};TemperRate t=temperRates[i];
        for(unsigned roll=0;roll<100;roll++){
            unsigned rank=i,broken=0;
            int result=temperRoll(&rank,&broken,roll,guard);
            counts[result]++;
            assert(rank<=10 && (!guard || (!broken && rank>=i)));
            if(broken)assert(i>=6 && temperRoll(&rank,&broken,0,0)==REPAIRED && !broken && rank==i);
        }
        assert(counts[UP]==t.win && counts[DOWN]==(guard?0:t.down));
        assert(counts[CRACK]==(guard?0:t.crack) && counts[GUARDED]==(guard?t.down+t.crack:0));
    }
    for(int slot=0;slot<9;slot++)for(int step=0;step<=13;step++){
        int hand=slot==5||slot==6;
        unsigned expected=hand?0:(step==13?0:100);
        unsigned chance=forgeChance(slot,step),wins=0;
        for(unsigned r=0;r<100;r++){
            signed char rarity=step/2;
            unsigned mod=step%2?700u*(rarity+1):UINT32_MAX;
            if(itemIsPlus(rarity,mod)!=(step%2))mod=1;
            unsigned original=mod;
            if(forgeSuccess(chance,r)){
                wins++;
                forgeAdvance(&rarity,&mod);
                assert(2*rarity+itemIsPlus(rarity,mod)==step+1);
                if(hand)assert(rarity==step/2);
            }else assert(mod==original && rarity==step/2);
        }
        assert(wins==expected);
    }
    assert(forgeFee(150,0)==38 && forgeFee(36000,0)==9000 && forgeFee(150,1)==150);
    puts("PASS forge 14600 cases, +10, repair, protection, odds, costs and non-hand progression");
}
