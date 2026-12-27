#pragma once

static unsigned petKillGain(unsigned ring,int elite,int boss){
    return 12u+(elite?15u:0u)+(boss?45u:0u)+ring*5u;
}

static unsigned petKillsLeft(const Pillar4State *p,unsigned ring,int elite,int boss){
    if(p->petLevel>=PET_MAX_LEVEL)return 0;
    unsigned need=petXpNeeded(p->petLevel);
    if(p->petXp>=need)return 0;
    return 1u+(need-p->petXp-1u)/petKillGain(ring,elite,boss);
}

static unsigned petBondStepXp(const Pillar4State *p){
    if(p->petLevel>=PET_MAX_LEVEL)return 0;
    unsigned level=p->petLevel?p->petLevel:1u;
    unsigned target=(level/20u+1u)*20u,total=0;
    for(unsigned i=level;i<target;i++)total+=petXpNeeded(i);
    return total>p->petXp?total-p->petXp:0;
}

// Preview only the pet RPG contribution, excluding player level and gem bonuses.
static void petPreview(const Pillar4State *p,unsigned spec,wchar_t pet[96],wchar_t owner[96]){
    static const unsigned a[]={0,1,6},b[]={3,5,4};
    static const wchar_t *bond[]={L"HP และเกราะ",L"โจมตีและเวท",L"ความเร็วและต้านทาน"};
    static const wchar_t *fmt[]={
        L"HP +%.1f%% • เกราะ +%.1f%%",
        L"โจมตี +%.1f%% • คริ +%.1f%%",
        L"ความเร็ว +%.1f%% • ต้านทาน +%.1f%%"
    };
    Pillar4State view=*p;
    spec%=PET_SPEC_COUNT;
    view.petSpec=spec;
    swprintf(pet,96,fmt[spec],100.*petEntityStatBonus(&view,a[spec]),100.*petEntityStatBonus(&view,b[spec]));
    swprintf(owner,96,L"%ls +%u%%",bond[spec],petBondOwnerHundredths(&view,1,a[spec])/100u);
}
