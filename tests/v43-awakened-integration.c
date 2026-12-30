#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../src/SpiritInfusion.h"
#include "../src/AwakeningVisuals.h"

int main(void){
    // =========================================================================
    // 1. Phase 1: Spirit Cubes & Elemental Weapon Infusion (cube::Item +0x1D/+0x9D)
    // =========================================================================
    _Alignas(16) BYTE player[0x1600];
    memset(player, 0, sizeof player);
    *(float*)(player + 0x180) = 120.f; // alive HP
    int gold = 10000;

    BYTE *wepL = player + 0x278 + ITEM_SLOT_WEP_LEFT * 0xA0;
    BYTE *wepR = player + 0x278 + ITEM_SLOT_WEP_RIGHT * 0xA0;
    // Empty weapon must be rejected
    assert(spiritInfuseItem(wepR, SPIRIT_ELEM_FIRE, &gold, NULL) == 0);

    // Equip weapons (category=3 weapon, rarity=4 gold)
    wepL[0] = 3; wepL[20] = 4;
    wepR[0] = 3; wepR[20] = 4;

    unsigned cnt = 0;
    assert(spiritInfuseItem(wepR, SPIRIT_ELEM_FIRE,   &gold, &cnt) == 1 && cnt == 1);
    assert(gold == 10000 - 120);
    assert(spiritInfuseItem(wepR, SPIRIT_ELEM_ICE,    &gold, &cnt) == 1 && cnt == 2);
    assert(gold == 10000 - 120 - 165);
    assert(spiritInfuseItem(wepR, SPIRIT_ELEM_WIND,   &gold, &cnt) == 1 && cnt == 3);
    assert(spiritInfuseItem(wepR, SPIRIT_ELEM_UNHOLY, &gold, &cnt) == 1 && cnt == 4);
    assert(wepR[ITEM_OFF_NUM_SPIRITS] == 4);

    // Verify exact native Cube World material IDs at +0x1D
    const NativeSpiritCube *cubes = (const NativeSpiritCube*)(wepR + ITEM_OFF_SPIRITS);
    assert(cubes[0].material == SPIRIT_MAT_FIRE);
    assert(cubes[1].material == SPIRIT_MAT_ICE);
    assert(cubes[2].material == SPIRIT_MAT_WIND);
    assert(cubes[3].material == SPIRIT_MAT_UNHOLY);
    assert(cubes[0].z == 0 && cubes[2].z == 1);

    // Dual-wield summary
    assert(spiritInfuseItem(wepL, SPIRIT_ELEM_FIRE, &gold, &cnt) == 1 && cnt == 1);
    SpiritSummary sum = {0};
    spiritInspectHands(player, &sum);
    assert(sum.total == 5 && sum.fire == 2 && sum.ice == 1 && sum.wind == 1 && sum.unholy == 1);

    // Passive stat hundredths verification
    assert(spiritStatHundredths(&sum, 0) == 80u);           // 1 Ice -> +0.8% HP
    assert(spiritStatHundredths(&sum, 1) == 240u + 90u);    // 2 Fire (+2.4%) + 1 Unholy (+0.9%)
    assert(spiritStatHundredths(&sum, 3) == 100u);          // 1 Ice -> +1.0% Armor
    assert(spiritStatHundredths(&sum, 5) == 50u);           // 1 Wind -> +0.5% Crit
    assert(spiritStatHundredths(&sum, 6) == 80u);           // 1 Wind -> +0.8% Haste
    assert(spiritStatHundredths(&sum, 7) == 120u);          // 1 Unholy -> +1.2% Regen

    // Combat procs: Fire bonus dmg + Ice slow on target + Unholy heal on player
    _Alignas(16) BYTE mob[0x200];
    memset(mob, 0, sizeof mob);
    float fireBonus = 0.f;
    unsigned procMask = spiritTriggerProcs(player, mob, &sum, 200.f, 100.f, &fireBonus);
    assert((procMask & 15u) == 15u);
    assert(fabsf(fireBonus - 5.0f) < 0.01f);                // 2 Fire * 2.5% * 100 = 5.0
    assert(*(float*)(mob + 0x138) >= 1.19f);                // Ice slow applied to slowed_time
    assert(*(float*)(player + 0x180) > 121.5f);             // Unholy healed player

    // Fill to 32/32 cap and check -1 overflow + -2 low gold
    int lowGold = 10;
    assert(spiritInfuseItem(wepR, SPIRIT_ELEM_FIRE, &lowGold, NULL) == -2 && lowGold == 10);
    int rich = 1000000;
    while(wepR[ITEM_OFF_NUM_SPIRITS] < SPIRIT_MAX_CUBES){
        assert(spiritInfuseItem(wepR, SPIRIT_ELEM_FIRE, &rich, &cnt) == 1);
    }
    assert(wepR[ITEM_OFF_NUM_SPIRITS] == 32);
    assert(spiritInfuseItem(wepR, SPIRIT_ELEM_FIRE, &rich, NULL) == -1);
    assert(spiritClearItem(wepR) == 32 && wepR[ITEM_OFF_NUM_SPIRITS] == 0);

    // =========================================================================
    // 2. Phase 2: Native Appearance Awakening & Titan Bosses (+0x84 / +0xB4)
    // =========================================================================
    *(float*)(player + APP_OFF_GFX_SCALE)  = 1.00f;
    *(float*)(player + 0x88)               = 1.00f; // hitbox_scale MUST stay untouched
    *(float*)(player + 0x8C)               = 1.00f; // physics_scale MUST stay untouched
    *(float*)(player + APP_OFF_WEAP_SCALE) = 0.80f;

    AwakenVisualState av = {0};
    awakenVisualsEnabled = 1;
    for(uint64_t t = 100; t <= 700; t += 20){
        awakenVisualsStep(&av, player, t, 1);
    }
    assert(av.applied == 1);
    assert(fabsf(*(float*)(player + APP_OFF_GFX_SCALE)  - 1.18f) < 0.005f);
    assert(fabsf(*(float*)(player + APP_OFF_WEAP_SCALE) - 0.80f * 1.28f) < 0.005f);
    assert(*(float*)(player + 0x88) == 1.00f && *(float*)(player + 0x8C) == 1.00f);

    // Expiry smoothly restores exact original scale
    for(uint64_t t = 720; t <= 1200; t += 20){
        awakenVisualsStep(&av, player, t, 0);
    }
    assert(av.applied == 0);
    assert(fabsf(*(float*)(player + APP_OFF_GFX_SCALE)  - 1.00f) < 0.0001f);
    assert(fabsf(*(float*)(player + APP_OFF_WEAP_SCALE) - 0.80f) < 0.0001f);

    // Death immediately restores original scale
    awakenVisualsStep(&av, player, 1300, 1);
    awakenVisualsStep(&av, player, 1500, 1);
    assert(*(float*)(player + APP_OFF_GFX_SCALE) > 1.05f);
    *(float*)(player + 0x180) = 0.f; // dead
    awakenVisualsStep(&av, player, 1520, 1);
    assert(av.applied == 0 && fabsf(*(float*)(player + APP_OFF_GFX_SCALE) - 1.00f) < 0.0001f);

    // Titan Bosses & Mythic Monsters: idempotent scaling + clean restore
    _Alignas(16) BYTE boss[0x200];
    memset(boss, 0, sizeof boss);
    *(float*)(boss + APP_OFF_GFX_SCALE)  = 1.50f;
    *(float*)(boss + APP_OFF_WEAP_SCALE) = 1.20f;
    uint64_t bossId = 0x1122334455667788ULL;

    for(int k = 0; k < 20; k++) titanScaleApply(boss, bossId, TITAN_STAGE_MYTHIC);
    assert(fabsf(*(float*)(boss + APP_OFF_GFX_SCALE)  - 1.50f * 1.16f) < 0.001f);
    assert(fabsf(*(float*)(boss + APP_OFF_WEAP_SCALE) - 1.20f * 1.18f) < 0.001f);

    for(int k = 0; k < 20; k++) titanScaleApply(boss, bossId, TITAN_STAGE_ENRAGE);
    assert(fabsf(*(float*)(boss + APP_OFF_GFX_SCALE)  - 1.50f * 1.24f) < 0.001f);
    assert(fabsf(*(float*)(boss + APP_OFF_WEAP_SCALE) - 1.20f * 1.26f) < 0.001f);

    titanScaleRestore(boss, bossId);
    assert(fabsf(*(float*)(boss + APP_OFF_GFX_SCALE)  - 1.50f) < 0.0001f);
    assert(fabsf(*(float*)(boss + APP_OFF_WEAP_SCALE) - 1.20f) < 0.0001f);

    // Regression: two live bosses colliding on the same hash bucket must NOT evict or compound-scale
    _Alignas(16) BYTE bossA[0x200], bossB[0x200];
    memset(bossA, 0, sizeof bossA);
    memset(bossB, 0, sizeof bossB);
    *(float*)(bossA + APP_OFF_GFX_SCALE)  = 1.00f;
    *(float*)(bossA + APP_OFF_WEAP_SCALE) = 1.00f;
    *(float*)(bossB + APP_OFF_GFX_SCALE)  = 1.00f;
    *(float*)(bossB + APP_OFF_WEAP_SCALE) = 1.00f;
    uint64_t idA = 0x0000000000000101ULL;
    uint64_t idB = 0x0000004000000141ULL; // ((id ^ (id >> 32)) & 63) matches idA!
    for(int k = 0; k < 20; k++){
        titanScaleApply(bossA, idA, TITAN_STAGE_ENRAGE);
        titanScaleApply(bossB, idB, TITAN_STAGE_ENRAGE);
    }
    assert(fabsf(*(float*)(bossA + APP_OFF_GFX_SCALE)  - 1.24f) < 0.001f);
    assert(fabsf(*(float*)(bossB + APP_OFF_GFX_SCALE)  - 1.24f) < 0.001f);
    titanScaleRestore(bossA, idA);
    titanScaleRestore(bossB, idB);
    assert(fabsf(*(float*)(bossA + APP_OFF_GFX_SCALE)  - 1.00f) < 0.0001f);
    assert(fabsf(*(float*)(bossB + APP_OFF_GFX_SCALE)  - 1.00f) < 0.0001f);

    puts("PASS v4.3 Phase 1+2: Spirit Cubes (32/32, 4 elements, stats, procs) & Awakening/Titan scaling + restore");
    return 0;
}
