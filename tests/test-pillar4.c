#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <math.h>
#ifndef _MSC_VER
#define __try if(1)
#define __except(x) else
#endif
#define P4_UNIT_TEST
typedef struct { BYTE *first, *last, *end; } MsvcVec;
#include "../src/lp/Pillar4.h"

int main(void){
    BYTE player[0xC00];
    memset(player, 0, sizeof player);
    Pillar4State p4;
    memset(&p4, 0, sizeof p4);
    p4.petLevel = 1;
    p4.lanternOn = 1;

    // 1. Passive Adventure Skills: unlock levels, ranks, travel pass +20, never lowers native value
    assert(advSkillEffectiveValue(ADV_CLIMB, 2, 0, 0) == 0);
    assert(advSkillEffectiveValue(ADV_CLIMB, 3, 0, 0) == 10);
    assert(advSkillEffectiveValue(ADV_GLIDE, 16, 5, 1u << TRAVEL_GLIDER) == 10 + 2 + 30 + 20);

    *(int*)(player + OFF_CLIMB_SPEED) = 50; // higher native artifact value must be preserved
    p4.advRank[ADV_GLIDE] = 3;
    p4.travelOwnedMask = (1u << TRAVEL_GLIDER) | (1u << TRAVEL_BOAT);
    applyAdventureSkillsToCreature(player, 12, &p4);
    assert(*(int*)(player + OFF_CLIMB_SPEED) == 50);
    assert(*(int*)(player + OFF_SWIM_SPEED) == *(int*)(player + OFF_DIVE_SKILL));
    assert(*(int*)(player + OFF_GLIDE_SPEED) >= 48);
    assert(*(int*)(player + OFF_SAIL_SPEED) >= 30);

    // 2. Travel Shop pricing, gold deduction, duplicate guard
    int gold = 1000;
    unsigned rPrice = travelShopPrice(TRAVEL_REINS, 2);
    assert(rPrice == 450 + 240);
    assert(buyTravelPass(&p4, &gold, TRAVEL_REINS, 2) == 1);
    assert(gold == 1000 - (int)rPrice);
    assert(buyTravelPass(&p4, &gold, TRAVEL_REINS, 2) == -1); // already owned
    gold = 50;
    assert(buyTravelPass(&p4, &gold, TRAVEL_SPIKES, 0) == -2); // insufficient gold

    // 3. Pet Leveling, 3 Specs, Owner Bond, Max Level Cap
    unsigned ups = awardPetXp(&p4, 5000);
    assert(ups > 5 && p4.petLevel > 6 && p4.petLevel <= PET_MAX_LEVEL);
    p4.petSpec = PET_SPEC_GUARDIAN;
    assert(petEntityStatBonus(&p4, 0) > 0.40f);
    assert(petBondOwnerHundredths(&p4, 1, 3) >= 400u);
    assert(petBondOwnerHundredths(&p4, 0, 3) == 0u);
    p4.petSpec = PET_SPEC_STRIKER;
    assert(petEntityStatBonus(&p4, 5) > 0.10f);
    p4.petSpec = PET_SPEC_GALE;
    assert(petEntityStatBonus(&p4, 6) > 0.25f);
    awardPetXp(&p4, 99999999u);
    assert(p4.petLevel == PET_MAX_LEVEL && p4.petXp == 0);

    // 4. Lantern Slot tiers, toggle, lamp_diameter (+0xB74)
    gold = 15000;
    assert(upgradeLantern(&p4, &gold) == 1 && p4.lanternTier == 1);
    applyLanternToCreature(player, &p4);
    assert(*(int*)(player + OFF_LAMP_DIAMETER) == lanternRadiusTable[1]);
    while(p4.lanternTier < LANTERN_MAX_TIER) assert(upgradeLantern(&p4, &gold) == 1);
    assert(upgradeLantern(&p4, &gold) == 0); // maxed
    applyLanternToCreature(player, &p4);
    assert(*(int*)(player + OFF_LAMP_DIAMETER) == lanternRadiusTable[LANTERN_MAX_TIER]);
    p4.lanternOn = 0;
    *(int*)(player + OFF_LAMP_DIAMETER) = 0;
    applyLanternToCreature(player, &p4);
    assert(*(int*)(player + OFF_LAMP_DIAMETER) == 0);

    // 5. INI persistence round-trip
    wchar_t tmpDir[MAX_PATH], iniPath[MAX_PATH];
    GetTempPathW(MAX_PATH, tmpDir);
    swprintf(iniPath, MAX_PATH, L"%lsThaiRPG_test_p4_%lu.ini", tmpDir, GetCurrentProcessId());
    p4.advRank[ADV_CLIMB] = 7;
    p4.petLevel = 42; p4.petXp = 123; p4.petSpec = PET_SPEC_GALE;
    p4.lanternTier = 4; p4.lanternOn = 1;
    savePillar4Ini(&p4, L"HeroKey", iniPath);
    Pillar4State loaded;
    loadPillar4Ini(&loaded, L"HeroKey", iniPath);
    assert(loaded.advRank[ADV_CLIMB] == 7);
    assert(loaded.travelOwnedMask == p4.travelOwnedMask);
    assert(loaded.petLevel == 42 && loaded.petXp == 123 && loaded.petSpec == PET_SPEC_GALE);
    assert(loaded.lanternTier == 4 && loaded.lanternOn == 1);
    DeleteFileW(iniPath);

    // 6. Direct SpecialsTab insertion (empty NULL vector -> alloc -> append -> dedup/region sync)
    P4Vec tabArr[6];
    memset(tabArr, 0, sizeof tabArr);
    P4Vec *invTabs = (P4Vec*)(player + 0x9F0);
    invTabs->first = (BYTE*)tabArr;
    invTabs->last  = (BYTE*)(tabArr + 6);
    invTabs->end   = (BYTE*)(tabArr + 6);
    *(int*)(player + 0x150) = 7;
    *(int*)(player + 0x154) = -4;
    assert(p4CountSpecialsTab(player) == 0);
    assert(p4GiveSpecialItemToTab(player, 24, 1, malloc) == 1);
    assert(p4GiveSpecialItemToTab(player, 24, 2, malloc) == 1);
    assert(p4GiveSpecialItemToTab(player, 24, 3, malloc) == 1);
    assert(p4CountSpecialsTab(player) == 3);
    assert(p4HasSpecialItem(player, 24, 1) && p4HasSpecialItem(player, 24, 2) && p4HasSpecialItem(player, 24, 3));
    *(int*)(player + 0x150) = 99; *(int*)(player + 0x154) = -12;
    assert(p4GiveSpecialItemToTab(player, 24, 1, malloc) == 2); // dedup + sync region
    assert(p4CountSpecialsTab(player) == 3);
    assert(*(int*)(tabArr[1].first + 4 + 0x0C) == 99 && *(int*)(tabArr[1].first + 4 + 0x10) == -12);
    free(tabArr[1].first);

    printf("PASS Pillar 4: Adventure Skills, Travel Shop, SpecialsTab Insert, Pet Level/Bond, Lantern, INI\n");
    return 0;
}
