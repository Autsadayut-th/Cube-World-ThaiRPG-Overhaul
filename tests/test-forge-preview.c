#include "../src/lp/ForgePreview.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void){
    for(unsigned rank=0;rank<10;rank++)for(unsigned rarity=0;rarity<=6;rarity++){
        for(unsigned stones=0;stones<=10;stones++){
            double expected=forgeNextGold(rank,rarity,stones),total=0;
            for(unsigned roll=0;roll<100;roll++){
                unsigned step=rank,cracked=0;
                int result=temperRoll(&step,&cracked,roll,stones>0);
                total+=forgeFee(temperPrice(rank,rarity,0),result==UP);
                if(result==UP)continue;
                if(result==CRACK)total+=temperPrice(step,rarity,1);
                if(result==DOWN)total+=forgeNextGold(step,rarity,0);
                total+=forgeNextGold(rank,rarity,stones-(result==GUARDED));
            }
            assert(fabs(total/100-expected)<1e-7);
            if(stones)assert(expected<=forgeNextGold(rank,rarity,stones-1));
        }
    }
    assert(forgeNextGold(10,0,0)==0);
    assert(forgeNextGold(9,0,UINT32_MAX)==2600+650*70./30);
    puts("PASS forge preview 770 scenarios, 77000 roll outcomes");
}
