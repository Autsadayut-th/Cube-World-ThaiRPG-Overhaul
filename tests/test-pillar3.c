#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct { BYTE *first,*last,*end; } MsvcVec;
static wchar_t file[MAX_PATH] = L"test_p3.ini";

static int itemIsPlus(int rarity, unsigned modifier){
    if(rarity < 0) return 0;
    return (modifier % ((unsigned)(rarity + 1) * 10u)) == 0;
}

static int inventoryGiveItem(BYTE *player, const BYTE *item){
    MsvcVec *tabs = (MsvcVec*)(player + 0x9F0);
    MsvcVec *tv = (MsvcVec*)tabs->first;
    size_t sc = (size_t)(tv->last - tv->first) / 0xA4;
    for(size_t k = 0; k < sc; k++){
        BYTE *stack = tv->first + k * 0xA4;
        if(*(int*)stack > 0) continue;
        *(int*)stack = 1;
        memcpy(stack + 4, item, 0xA0);
        return 1;
    }
    return 0;
}

#define P34_TYPES_DEFINED
typedef struct {
    unsigned rarTier, rarCount, matGroup, matCount, temperTier;
    unsigned bonusH[7];
    unsigned rarPieces[7],matPieces[6],temperRank;
} SetBonusSummary;

typedef struct {
    int present;
    unsigned rank, cracked;
} DummyForge;

typedef struct {
    DummyForge forge[9];
    SetBonusSummary setBonus;
} State;

#ifndef _MSC_VER
#define __try if(1)
#define __except(x) else
#endif
#include "../src/lp/Pillar3.h"

static void setupPlayerTabs(BYTE *player, MsvcVec *tabVecs, BYTE *tab0Buf, int n0, BYTE *tab2Buf, int n2){
    memset(player, 0, 0x1000);
    memset(tab0Buf, 0, (size_t)n0 * 0xA4);
    memset(tab2Buf, 0, (size_t)n2 * 0xA4);
    tabVecs[0].first = tab0Buf; tabVecs[0].last = tab0Buf + (size_t)n0 * 0xA4; tabVecs[0].end = tabVecs[0].last;
    tabVecs[1].first = NULL;    tabVecs[1].last = NULL;                        tabVecs[1].end = NULL;
    tabVecs[2].first = tab2Buf; tabVecs[2].last = tab2Buf + (size_t)n2 * 0xA4; tabVecs[2].end = tabVecs[2].last;
    MsvcVec *tabs = (MsvcVec*)(player + 0x9F0);
    tabs->first = (BYTE*)tabVecs;
    tabs->last  = (BYTE*)(tabVecs + 3);
    tabs->end   = tabs->last;
    *(int*)(player + 0x150) = 12;
    *(int*)(player + 0x154) = -7;
}

int main(void){
    // 1. Set Bonus tests (Rarity + Material + Temper + Cracked guard)
    BYTE equip[10 * 0xA0];
    memset(equip, 0, sizeof equip);
    for(int s = 1; s <= 6; s++){
        BYTE *it = equip + s * 0xA0;
        it[0] = (BYTE)(s <= 2 ? 3 : 4);
        it[0x14] = 4; // Mythic / Gold
        it[0x1C] = 1; // Iron (Metal group 1)
    }
    SetBonusSummary sb = calcSetBonusesFromRaw(equip, 8, 10, 0, 1); // right +10 cracked, left +8 valid
    assert(sb.rarTier == 4 && sb.rarCount == 6);
    assert(sb.matGroup == 1 && sb.matCount == 4);
    assert(sb.temperTier == 2); // +8, NOT +10 because +10 is cracked
    assert(sb.bonusH[0] > 0 && sb.bonusH[1] > 0 && sb.bonusH[3] > 0 && sb.bonusH[5] > 0);

    // 2. Shared Stash save/load/checksum + deposit/withdraw + region sync
    BYTE player[0x1000];
    MsvcVec tabVecs[3];
    BYTE tab0[4 * 0xA4], tab2[4 * 0xA4];
    setupPlayerTabs(player, tabVecs, tab0, 4, tab2, 4);

    // Put 1 Red weapon in slot 1 of EquipmentTab
    *(int*)(tab0 + 0xA4) = 1;
    tab0[0xA4 + 4 + 0] = 3;      // Weapon
    *(int*)(tab0 + 0xA4 + 4 + 4) = 42;
    *(unsigned*)(tab0 + 0xA4 + 4 + 8) = 60; // + item for rarity 5
    *(int*)(tab0 + 0xA4 + 4 + 0x0C) = 99;
    *(int*)(tab0 + 0xA4 + 4 + 0x10) = -55;
    tab0[0xA4 + 4 + 0x14] = 5;   // Red
    tab0[0xA4 + 4 + 0x1C] = 11;  // Gold

    BagEquipEntry found[8];
    int cnt = scanBagEquipItems(player, found, 8);
    assert(cnt == 1 && found[0].slotIdx == 1 && found[0].rarity == 5 && found[0].isPlus == 1);

    wchar_t tmpDir[MAX_PATH], stashPath[MAX_PATH], recPath[MAX_PATH];
    GetTempPathW(MAX_PATH, tmpDir);
    swprintf(stashPath, MAX_PATH, L"%lsThaiRPG_test_stash_%lu.bin", tmpDir, GetCurrentProcessId());
    swprintf(recPath, MAX_PATH, L"%lsThaiRPG_test_rec_%lu.bin", tmpDir, GetCurrentProcessId());

    SharedStashFile sf;
    memset(&sf, 0, sizeof sf);
    assert(stashDepositFromBag(player, 1, &sf, stashPath) == 1);
    assert(*(int*)(tab0 + 0xA4) == 0); // cleared from bag
    assert(stashUsedCount(&sf) == 1);
    assert(*(int*)(sf.slots[0].item + 0x0C) == 0 && *(int*)(sf.slots[0].item + 0x10) == 0); // region neutralized

    // Reload from disk and verify checksum integrity
    SharedStashFile sf2;
    assert(stashLoadFromPath(stashPath, &sf2) == 1);
    assert(stashUsedCount(&sf2) == 1 && sf2.slots[0].item[0x14] == 5);

    // Withdraw to player in region (12, -7) -> region must auto-sync
    assert(stashWithdrawToBag(player, 0, &sf2, stashPath) == 1);
    assert(stashUsedCount(&sf2) == 0);
    assert(*(int*)tab0 == 1 && tab0[4 + 0x14] == 5);
    assert(*(int*)(tab0 + 4 + 0x0C) == 12 && *(int*)(tab0 + 4 + 0x10) == -7);

    // 3. Permanent Crafting Recipes auto-learn, dedup, reload, and cross-world restore
    *(int*)tab2 = 1;
    tab2[4 + 0] = 2;              // Formula category
    *(int*)(tab2 + 4 + 4) = 77;
    *(unsigned*)(tab2 + 4 + 8) = 1234;
    *(int*)(tab2 + 4 + 0x0C) = 3; // old region
    *(int*)(tab2 + 4 + 0x10) = 4;
    tab2[4 + 0x14] = 4;
    *(int*)(tab2 + 4 + 0x18) = 3; // weapon formula
    tab2[4 + 0x1C] = 4;

    RecipeVaultFile rv;
    memset(&rv, 0, sizeof rv);
    assert(recipeScanAndLearn(player, &rv, recPath) == 1);
    assert(rv.count == 1);
    assert(*(int*)(tab2 + 4 + 0x0C) == 12 && *(int*)(tab2 + 4 + 0x10) == -7); // region synced
    assert(recipeScanAndLearn(player, &rv, recPath) == 0); // dedup

    // Simulate new world where formula is missing from bag -> restore must bring it back
    *(int*)tab2 = 0;
    memset(tab2 + 4, 0, 0xA0);
    RecipeVaultFile rv2;
    assert(recipeLoadFromPath(recPath, &rv2) == 1 && rv2.count == 1);
    assert(recipeRestoreMissing(player, &rv2) == 1);
    assert(*(int*)tab2 == 1 && tab2[4 + 0] == 2 && *(int*)(tab2 + 4 + 4) == 77);
    assert(*(int*)(tab2 + 4 + 0x0C) == 12 && *(int*)(tab2 + 4 + 0x10) == -7);
    assert(recipeRestoreMissing(player, &rv2) == 0); // no duplicate restore

    DeleteFileW(stashPath);
    wchar_t bakPath[MAX_PATH + 8]; swprintf(bakPath, MAX_PATH + 8, L"%ls.bak", stashPath);
    DeleteFileW(bakPath);
    DeleteFileW(recPath);

    printf("PASS Pillar 3: Set Bonuses, Shared Stash (checksum/atomic/region), Permanent Recipes\n");
    return 0;
}
