#include "../src/lp/CooldownCue.h"
#include <assert.h>
#include <stdio.h>
int main(void){
    uint64_t end=(1ULL<<33)+5000;
    assert(!cooldownCue(1,100,0));
    for(int ms=-3001;ms<=1200;ms++){
        uint64_t now=end+ms;
        assert(!cooldownCue(0,now,end) && !cooldownCue(2,now,end));
        unsigned bars=ms< -3000 || ms>=0?0:ms< -2000?1:ms< -1000?2:3;
        assert(cooldownCue(3,now,end)==bars);
        assert(cooldownCue(1,now,end)==(ms>=0 && ms<1200?CUE_READY:0));
    }
    puts("PASS cooldown cue millisecond boundaries, active and locked states");
}
