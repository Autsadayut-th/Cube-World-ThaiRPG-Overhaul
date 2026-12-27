#include "../src/LevelPoints.c"
#include <assert.h>

int main(void){
    assert(petKillGain(0,0,0)==12 && petKillGain(3,1,1)==87);
    for(unsigned lv=1;lv<=100;lv++){
        Pillar4State p={0};
        p.petLevel=lv;
        p.petXp=lv==100?0:petXpNeeded(lv)/2;
        p.petSpec=PET_SPEC_GALE;
        Pillar4State orig=p;
        for(unsigned spec=0;spec<PET_SPEC_COUNT;spec++){
            wchar_t pet[96],bond[96],suffix[16];
            petPreview(&p,spec,pet,bond);
            swprintf(suffix,16,L"+%u%%",(spec==PET_SPEC_GUARDIAN?4:3)+lv/20);
            assert(*pet && wcsstr(bond,suffix));
            assert(p.petSpec==orig.petSpec && p.petLevel==lv && p.petXp==orig.petXp);
        }
        if(lv==100){
            assert(!petBondStepXp(&p) && !petKillsLeft(&p,0,0,0));
            continue;
        }
        unsigned target=(lv/20+1)*20;
        Pillar4State check=p;
        awardPetXp(&check,petBondStepXp(&p)-1);
        assert(check.petLevel==target-1);
        assert(awardPetXp(&check,1)==1 && check.petLevel==target);
        for(unsigned ring=0;ring<=5;ring++)for(int flags=0;flags<4;flags++){
            unsigned gain=petKillGain(ring,flags&1,flags&2);
            unsigned count=petKillsLeft(&p,ring,flags&1,flags&2);
            check=p;
            assert(count && !awardPetXp(&check,(count-1)*gain));
            assert(awardPetXp(&check,gain)>0);
        }
    }
    puts("PASS 300 spec previews, 99 bond thresholds, 2376 kill estimates");
}
