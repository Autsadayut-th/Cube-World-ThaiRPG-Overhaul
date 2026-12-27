#pragma once
#include <stdint.h>
#include "ForgeBalance.h"
#include "Temper.h"

// Expected gold to reach rank+1, starting with an intact weapon.
// Use protection whenever available, then continue without stones.
static double forgeNextGold(unsigned rank,unsigned rarity,unsigned stones){
    if(rank>=10 || rarity>6)return 0;
    double plain=0,protectedCost=0;
    for(unsigned i=0;i<=rank;i++){
        TemperRate r=temperRates[i];
        unsigned price=temperPrice(i,rarity,0);
        // A failed roll retries this step. A downgrade first has to earn
        // the current rank back, and a crack first requires a repair.
        protectedCost=price+(100.-r.win)*forgeFee(price,0)/r.win;
        plain=protectedCost+(r.down*plain+r.crack*temperPrice(i,rarity,1))/r.win;
    }
    // Ignoring holds, each harmful roll consumes one stone before success.
    // Only the branch exhausting all stones incurs unprotected recovery costs.
    TemperRate r=temperRates[rank];
    double q=(double)(r.down+r.crack)/(r.win+r.down+r.crack);
    double extra=plain-protectedCost;
    for(;stones;stones>>=1,q*=q)if(stones&1u)extra*=q;
    return protectedCost+extra;
}
