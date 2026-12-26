#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <wchar.h>

// ============================================================
// Pillar 4: Alpha Exploration & Pet RPG
// - Passive Adventure Skills (Climbing, Swimming/Diving, Riding, Gliding, Sailing)
// - Glider / Boat / Reins / Spikes Town Shop (Ring-scaled pricing + SpecialsTab sync/reclaim)
// - Pet Leveling & 3-Spec Bond RPG (Guardian / Striker / Gale)
// - Lantern Slot (5 upgrade tiers + toggle writing Creature::lamp_diameter +0xB74)
// ============================================================

enum {
    ADV_CLIMB   = 0,
    ADV_SWIM    = 1,
    ADV_RIDE    = 2,
    ADV_GLIDE   = 3,
    ADV_SAIL    = 4,
    ADV_COUNT   = 5,
    ADV_MAX_RANK = 10,

    TRAVEL_GLIDER = 0,
    TRAVEL_BOAT   = 1,
    TRAVEL_REINS  = 2,
    TRAVEL_SPIKES = 3,
    TRAVEL_COUNT  = 4,

    PET_MAX_LEVEL     = 100,
    PET_SPEC_GUARDIAN = 0, // HP + Armor
    PET_SPEC_STRIKER  = 1, // Attack + Crit
    PET_SPEC_GALE     = 2, // Haste + Resist
    PET_SPEC_COUNT    = 3,

    LANTERN_MAX_TIER  = 5,

    OFF_CLIMB_SPEED   = 0xB5C,
    OFF_SWIM_SPEED    = 0xB60,
    OFF_DIVE_SKILL    = 0xB64,
    OFF_RIDE_SPEED    = 0xB68,
    OFF_GLIDE_SPEED   = 0xB6C,
    OFF_SAIL_SPEED    = 0xB70,
    OFF_LAMP_DIAMETER = 0xB74,
    OFF_PET_ID        = 0x9D8,
    OFF_EQUIP_PET     = 0x278 + 10 * 0xA0
};

#ifndef P34_TYPES_DEFINED
typedef struct {
    unsigned advRank[ADV_COUNT];      // 0..10 purchased ranks
    unsigned travelOwnedMask;         // bitmask of TRAVEL_GLIDER..TRAVEL_SPIKES
    unsigned petLevel;                // 1..100
    unsigned petXp;                   // current pet EXP
    unsigned petSpec;                 // 0=Guardian, 1=Striker, 2=Gale
    unsigned lanternTier;             // 0..5 (0=default, 1..5 upgraded)
    unsigned lanternOn;               // 0/1 toggle
    unsigned travelTplMask;           // bitmask of captured SpecialsTab binary templates
} Pillar4State;
#endif

// ------------------------------------------------------------
// 1. Passive Adventure Skills (Alpha-style, region-free)
// ------------------------------------------------------------
static const unsigned advUnlockLevels[ADV_COUNT] = { 3, 4, 6, 8, 10 };
static const wchar_t *advSkillNames[ADV_COUNT] = {
    L"ปีนเขา", L"ว่ายน้ำ/ดำน้ำ", L"ขี่สัตว์", L"ร่อนเวหา", L"ล่องเรือ"
};

static unsigned advUpgradeCost(unsigned rank){
    if(rank >= ADV_MAX_RANK) return 0;
    return 180u + rank * 160u + rank * rank * 35u;
}

static int advSkillEffectiveValue(unsigned skillIdx, unsigned playerLevel, unsigned rank, unsigned travelOwnedMask){
    if(skillIdx >= ADV_COUNT) return 0;
    if(rank > ADV_MAX_RANK) rank = ADV_MAX_RANK;
    unsigned unlock = advUnlockLevels[skillIdx];
    int passive = 0;
    if(playerLevel >= unlock){
        // Gentle automatic Alpha-style progression with level + purchased ranks
        unsigned lvBonus = (playerLevel - unlock) / 8u;
        if(lvBonus > 10u) lvBonus = 10u;
        passive = 10 + (int)lvBonus * 2 + (int)rank * 6;
    }else if(rank > 0u){
        passive = (int)rank * 6;
    }
    // Matching Travel Shop pass adds an immediate mastery boost
    if(skillIdx == ADV_GLIDE && (travelOwnedMask & (1u << TRAVEL_GLIDER))) passive += 20;
    if(skillIdx == ADV_SAIL  && (travelOwnedMask & (1u << TRAVEL_BOAT)))   passive += 20;
    if(skillIdx == ADV_RIDE  && (travelOwnedMask & (1u << TRAVEL_REINS)))  passive += 20;
    if(skillIdx == ADV_CLIMB && (travelOwnedMask & (1u << TRAVEL_SPIKES))) passive += 20;
    return passive;
}

static void applyAdventureSkillsToCreature(BYTE *p, unsigned playerLevel, const Pillar4State *p4){
    if(!p || !p4) return;
    static const int offsets[ADV_COUNT] = {
        OFF_CLIMB_SPEED, OFF_SWIM_SPEED, OFF_RIDE_SPEED, OFF_GLIDE_SPEED, OFF_SAIL_SPEED
    };
    __try {
        for(unsigned i = 0; i < ADV_COUNT; i++){
            int target = advSkillEffectiveValue(i, playerLevel, p4->advRank[i], p4->travelOwnedMask);
            if(target <= 0) continue;
            int *field = (int*)(p + offsets[i]);
            if(*field < target) *field = target;
            if(i == ADV_SWIM){
                int *dive = (int*)(p + OFF_DIVE_SKILL);
                if(*dive < target) *dive = target;
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
}

// ------------------------------------------------------------
// 2. Travel Shop (Glider / Boat / Reins / Climbing Spikes)
// ------------------------------------------------------------
static const wchar_t *travelItemNames[TRAVEL_COUNT] = {
    L"เครื่องร่อน (Glider)", L"เรือ (Boat)", L"บังเหียน (Reins)", L"เหล็กปีนเขา (Spikes)"
};

static unsigned travelShopPrice(unsigned idx, unsigned zoneRing){
    static const unsigned basePrice[TRAVEL_COUNT] = { 650, 550, 450, 400 };
    if(idx >= TRAVEL_COUNT) return 0;
    unsigned r = zoneRing > 10u ? 10u : zoneRing;
    return basePrice[idx] + r * 120u;
}

static int buyTravelPass(Pillar4State *p4, int *goldPtr, unsigned idx, unsigned zoneRing){
    if(!p4 || !goldPtr || idx >= TRAVEL_COUNT) return 0;
    if(p4->travelOwnedMask & (1u << idx)) return -1; // already owned
    unsigned price = travelShopPrice(idx, zoneRing);
    if(*goldPtr < (int)price) return -2; // not enough gold
    *goldPtr -= (int)price;
    p4->travelOwnedMask |= (1u << idx);
    return 1;
}

typedef struct {
    int resolved;
    BYTE cat;
    int id;
} TravelItemId;

// Verified on Cube World Steam 1.0.0-1 via live FormatItemName probe:
//   Glider = (24, 1), Boat = (24, 2), Reins = (24, 3); ClimbingSpikes resolved dynamically.
static TravelItemId g_travelItemIds[TRAVEL_COUNT] = {
    { 1, 24, 1 }, // TRAVEL_GLIDER
    { 1, 24, 2 }, // TRAVEL_BOAT
    { 1, 24, 3 }, // TRAVEL_REINS
    { 0, 24, 4 }  // TRAVEL_SPIKES (probed dynamically across cat 10..31, id 0..31)
};
static int g_travelProbeDone = 0;

typedef struct { BYTE *first, *last, *end; } P4Vec;
typedef void *(*P4AllocFn)(size_t);

static unsigned p4CountSpecialsTab(const BYTE *player){
    if(!player) return 0;
    unsigned count = 0;
    __try {
        const P4Vec *tabs = (const P4Vec*)(player + 0x9F0);
        if(!tabs->first || tabs->last <= tabs->first) return 0;
        size_t tabBytes = (size_t)(tabs->last - tabs->first);
        if(tabBytes % sizeof(P4Vec) != 0) return 0;
        size_t tabCount = tabBytes / sizeof(P4Vec);
        if(tabCount < 2 || tabCount > 16) return 0;
        const P4Vec *tv = (const P4Vec*)(tabs->first + sizeof(P4Vec)); // tab 1 = SpecialsTab
        if(!tv->first || tv->last <= tv->first) return 0;
        size_t sb = (size_t)(tv->last - tv->first);
        if(sb % 0xA4 != 0) return 0;
        size_t sc = sb / 0xA4;
        if(sc > 512) sc = 512;
        for(size_t k = 0; k < sc; k++){
            if(*(const int*)(tv->first + k * 0xA4) > 0) count++;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return count;
}

static int p4HasSpecialItem(const BYTE *player, BYTE cat, int id){
    if(!player || !cat) return 0;
    int found = 0;
    __try {
        const P4Vec *tabs = (const P4Vec*)(player + 0x9F0);
        if(!tabs->first || tabs->last <= tabs->first) return 0;
        size_t tabBytes = (size_t)(tabs->last - tabs->first);
        if(tabBytes % sizeof(P4Vec) != 0) return 0;
        size_t tabCount = tabBytes / sizeof(P4Vec);
        if(tabCount < 2 || tabCount > 16) return 0;
        const P4Vec *tv = (const P4Vec*)(tabs->first + sizeof(P4Vec));
        if(!tv->first || tv->last <= tv->first) return 0;
        size_t sb = (size_t)(tv->last - tv->first);
        if(sb % 0xA4 != 0) return 0;
        size_t sc = sb / 0xA4;
        if(sc > 512) sc = 512;
        for(size_t k = 0; k < sc; k++){
            const BYTE *st = tv->first + k * 0xA4;
            if(*(const int*)st > 0 && st[4] == cat && *(const int*)(st + 8) == id){
                found = 1; break;
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return found;
}

// Insert a Special item directly into Creature::inventory_tabs[1] (SpecialsTab).
// Allocates via game's own MSVC operator new (0x392BAC) when the vector needs to grow.
// Returns: 1=inserted new item, 2=already present (region synced), -1=invalid/no alloc, -2=exception.
static int p4GiveSpecialItemToTab(BYTE *player, BYTE cat, int id, P4AllocFn gameNew){
    if(!player || !cat) return -1;
    __try {
        P4Vec *tabs = (P4Vec*)(player + 0x9F0);
        if(!tabs->first || tabs->last <= tabs->first) return -1;
        size_t tabBytes = (size_t)(tabs->last - tabs->first);
        if(tabBytes % sizeof(P4Vec) != 0) return -1;
        size_t tabCount = tabBytes / sizeof(P4Vec);
        if(tabCount < 2 || tabCount > 16) return -1;

        int rx = *(int*)(player + 0x150);
        int ry = *(int*)(player + 0x154);

        BYTE item[0xA0];
        memset(item, 0, sizeof item);
        item[0] = cat;
        *(int*)(item + 4) = id;
        *(unsigned*)(item + 8) = (unsigned)(100u + (unsigned)id);
        *(int*)(item + 0x0C) = rx;
        *(int*)(item + 0x10) = ry;
        item[0x14] = 0; // native Special item rarity

        P4Vec *tv = (P4Vec*)(tabs->first + sizeof(P4Vec)); // tab 1 = SpecialsTab
        size_t oldCount = 0;
        if(tv->first && tv->last >= tv->first){
            size_t sb = (size_t)(tv->last - tv->first);
            if(sb % 0xA4 != 0) return -1;
            oldCount = sb / 0xA4;
            if(oldCount > 512) return -1;
        }

        // 1. Already present? Sync region and return 2 (no duplicates)
        int emptySlot = -1;
        for(size_t k = 0; k < oldCount; k++){
            BYTE *st = tv->first + k * 0xA4;
            int qty = *(int*)st;
            if(qty <= 0){
                if(emptySlot < 0) emptySlot = (int)k;
                continue;
            }
            if(st[4] == cat && *(int*)(st + 8) == id){
                *(int*)(st + 4 + 0x0C) = rx;
                *(int*)(st + 4 + 0x10) = ry;
                return 2;
            }
        }

        // 2. Reuse empty slot if available
        if(emptySlot >= 0){
            BYTE *st = tv->first + (size_t)emptySlot * 0xA4;
            *(int*)st = 1;
            memcpy(st + 4, item, 0xA0);
            return 1;
        }

        // 3. Append in-place if reserved capacity exists
        if(tv->first && tv->end && tv->last && (size_t)(tv->end - tv->last) >= 0xA4){
            BYTE *st = tv->last;
            *(int*)st = 1;
            memcpy(st + 4, item, 0xA0);
            tv->last += 0xA4;
            return 1;
        }

        // 4. Grow vector using cube.exe's own MSVC operator new (zero cross-CRT corruption!)
        if(!gameNew) return -1;
        size_t newCap = oldCount < 4 ? 8 : (oldCount * 2);
        BYTE *newBuf = (BYTE*)gameNew(newCap * 0xA4);
        if(!newBuf) return -1;
        memset(newBuf, 0, newCap * 0xA4);
        if(oldCount > 0 && tv->first) memcpy(newBuf, tv->first, oldCount * 0xA4);
        BYTE *dst = newBuf + oldCount * 0xA4;
        *(int*)dst = 1;
        memcpy(dst + 4, item, 0xA0);
        tv->first = newBuf;
        tv->last  = newBuf + (oldCount + 1) * 0xA4;
        tv->end   = newBuf + newCap * 0xA4;
        return 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return -2;
    }
}

#ifndef P4_UNIT_TEST
// Runtime item resolution & World::DropItem live in LpRuntime.h (after ItemRarity.h)
#endif

// ------------------------------------------------------------
// 3. Pet Leveling & 3-Spec Bond RPG
// ------------------------------------------------------------
static const wchar_t *petSpecNames[PET_SPEC_COUNT] = {
    L"พิทักษ์", L"จู่โจม", L"วายุ"
};

static const wchar_t *petSpecDesc(unsigned spec){
    switch(spec % PET_SPEC_COUNT){
        case PET_SPEC_STRIKER: return L"โจมตี +35% • คริ +10% (สายใย: โจมตี +3%)";
        case PET_SPEC_GALE:    return L"ความเร็ว +25% • ต้านเวท +35% (สายใย: เร็ว +3%)";
        default:               return L"HP +40% • เกราะ +35% (สายใย: เกราะ +4%)";
    }
}

static unsigned petXpNeeded(unsigned petLevel){
    unsigned lv = petLevel < 1u ? 1u : (petLevel > PET_MAX_LEVEL ? PET_MAX_LEVEL : petLevel);
    return 60u + lv * 35u + (lv * lv) / 2u;
}

static int playerHasActivePet(const BYTE *p){
    if(!p) return 0;
    int has = 0;
    __try {
        int64_t pid = *(const int64_t*)(p + OFF_PET_ID);
        BYTE petCat = p[OFF_EQUIP_PET];
        has = (pid != 0 || petCat != 0);
    } __except(EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return has;
}

// Returns number of pet level-ups gained
static unsigned awardPetXp(Pillar4State *p4, unsigned gain){
    if(!p4 || gain == 0) return 0;
    if(p4->petLevel < 1u) p4->petLevel = 1u;
    if(p4->petLevel >= PET_MAX_LEVEL){ p4->petXp = 0; return 0; }
    p4->petXp += gain;
    unsigned ups = 0;
    while(p4->petLevel < PET_MAX_LEVEL){
        unsigned need = petXpNeeded(p4->petLevel);
        if(p4->petXp < need) break;
        p4->petXp -= need;
        p4->petLevel++;
        ups++;
    }
    if(p4->petLevel >= PET_MAX_LEVEL) p4->petXp = 0;
    return ups;
}

// Stat multiplier bonus (additive fraction, e.g. 0.45 = +45%) for PET entity callbacks
static float petEntityStatBonus(const Pillar4State *p4, int statIdx){
    if(!p4) return 0.0f;
    unsigned lv = p4->petLevel > 1u ? (p4->petLevel - 1u) : 0u;
    unsigned spec = p4->petSpec % PET_SPEC_COUNT;
    float base = 0.0f;
    if(statIdx <= 4 || statIdx == 7){
        base = 0.025f * (float)lv; // up to +247.5% at Pet Lv.100
        if(base > 2.5f) base = 2.5f;
    }
    if(spec == PET_SPEC_GUARDIAN){
        if(statIdx == 0) base += 0.40f;
        if(statIdx == 3) base += 0.35f;
    }else if(spec == PET_SPEC_STRIKER){
        if(statIdx == 1) base += 0.35f;
        if(statIdx == 5) return 0.10f + 0.001f * (float)lv; // additive crit chance
    }else if(spec == PET_SPEC_GALE){
        if(statIdx == 6) base += 0.25f + 0.002f * (float)lv;
        if(statIdx == 4) base += 0.35f;
    }
    return base;
}

// Owner Bond passive (hundredths of percent) when player has a pet equipped/summoned
static unsigned petBondOwnerHundredths(const Pillar4State *p4, int hasPet, int statIdx){
    if(!p4 || !hasPet) return 0u;
    unsigned lv = p4->petLevel < 1u ? 1u : p4->petLevel;
    unsigned tier = lv / 20u; // 0..5 bonus steps
    unsigned spec = p4->petSpec % PET_SPEC_COUNT;
    if(spec == PET_SPEC_GUARDIAN && (statIdx == 3 || statIdx == 0)) return 400u + tier * 100u; // +4%..+9%
    if(spec == PET_SPEC_STRIKER  && (statIdx == 1 || statIdx == 2)) return 300u + tier * 100u; // +3%..+8%
    if(spec == PET_SPEC_GALE     && (statIdx == 6 || statIdx == 4)) return 300u + tier * 100u; // +3%..+8%
    return 0u;
}

// ------------------------------------------------------------
// 4. Lantern Slot (Creature::lamp_diameter +0xB74)
// ------------------------------------------------------------
static const wchar_t *lanternTierNames[LANTERN_MAX_TIER + 1] = {
    L"ไม่มีตะเกียง", L"ตะเกียงทองแดง", L"ตะเกียงเงิน", L"ตะเกียงทอง", L"ตะเกียงมังกร", L"ตะเกียงแสงรุ้ง"
};
static const int lanternRadiusTable[LANTERN_MAX_TIER + 1] = { 0, 5, 8, 12, 16, 22 };
static const unsigned lanternUpgradeCosts[LANTERN_MAX_TIER] = { 300, 750, 1600, 3200, 6500 };

static unsigned lanternUpgradeCost(unsigned curTier){
    return curTier < LANTERN_MAX_TIER ? lanternUpgradeCosts[curTier] : 0u;
}

static int upgradeLantern(Pillar4State *p4, int *goldPtr){
    if(!p4 || !goldPtr || p4->lanternTier >= LANTERN_MAX_TIER) return 0;
    unsigned cost = lanternUpgradeCost(p4->lanternTier);
    if(*goldPtr < (int)cost) return -1;
    *goldPtr -= (int)cost;
    p4->lanternTier++;
    p4->lanternOn = 1;
    return 1;
}

static void applyLanternToCreature(BYTE *p, const Pillar4State *p4){
    if(!p || !p4 || !p4->lanternOn || p4->lanternTier == 0) return;
    unsigned t = p4->lanternTier > LANTERN_MAX_TIER ? LANTERN_MAX_TIER : p4->lanternTier;
    int target = lanternRadiusTable[t];
    __try {
        int *lamp = (int*)(p + OFF_LAMP_DIAMETER);
        if(*lamp < target) *lamp = target;
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
}

// ------------------------------------------------------------
// Persistence in LevelPoints.ini (per-character section)
// ------------------------------------------------------------
static void loadPillar4Ini(Pillar4State *p4, const wchar_t *charKey, const wchar_t *iniPath){
    memset(p4, 0, sizeof *p4);
    p4->petLevel = 1;
    p4->lanternOn = 1;
    if(!charKey || !charKey[0] || !iniPath || !iniPath[0]) return;
    for(unsigned i = 0; i < ADV_COUNT; i++){
        wchar_t k[24]; swprintf(k, 24, L"AdvSkill%u", i);
        unsigned v = GetPrivateProfileIntW(charKey, k, 0, iniPath);
        p4->advRank[i] = v > ADV_MAX_RANK ? ADV_MAX_RANK : v;
    }
    p4->travelOwnedMask = GetPrivateProfileIntW(charKey, L"TravelMask", 0, iniPath) & 0xFu;
    unsigned plv = GetPrivateProfileIntW(charKey, L"PetLevel", 1, iniPath);
    p4->petLevel = (plv >= 1u && plv <= PET_MAX_LEVEL) ? plv : 1u;
    p4->petXp = GetPrivateProfileIntW(charKey, L"PetXp", 0, iniPath);
    p4->petSpec = GetPrivateProfileIntW(charKey, L"PetSpec", 0, iniPath) % PET_SPEC_COUNT;
    unsigned lt = GetPrivateProfileIntW(charKey, L"LanternTier", 0, iniPath);
    p4->lanternTier = lt > LANTERN_MAX_TIER ? LANTERN_MAX_TIER : lt;
    p4->lanternOn = GetPrivateProfileIntW(charKey, L"LanternOn", 1, iniPath) ? 1u : 0u;
}

static void savePillar4Ini(const Pillar4State *p4, const wchar_t *charKey, const wchar_t *iniPath){
    if(!p4 || !charKey || !charKey[0] || !iniPath || !iniPath[0]) return;
    wchar_t val[24];
    for(unsigned i = 0; i < ADV_COUNT; i++){
        wchar_t k[24]; swprintf(k, 24, L"AdvSkill%u", i);
        swprintf(val, 24, L"%u", p4->advRank[i]);
        WritePrivateProfileStringW(charKey, k, val, iniPath);
    }
    swprintf(val, 24, L"%u", p4->travelOwnedMask); WritePrivateProfileStringW(charKey, L"TravelMask", val, iniPath);
    swprintf(val, 24, L"%u", p4->petLevel);        WritePrivateProfileStringW(charKey, L"PetLevel", val, iniPath);
    swprintf(val, 24, L"%u", p4->petXp);           WritePrivateProfileStringW(charKey, L"PetXp", val, iniPath);
    swprintf(val, 24, L"%u", p4->petSpec);         WritePrivateProfileStringW(charKey, L"PetSpec", val, iniPath);
    swprintf(val, 24, L"%u", p4->lanternTier);     WritePrivateProfileStringW(charKey, L"LanternTier", val, iniPath);
    swprintf(val, 24, L"%u", p4->lanternOn);       WritePrivateProfileStringW(charKey, L"LanternOn", val, iniPath);
}
