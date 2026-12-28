#pragma once
// ============================================================
// ThaiRPG v4.3.0.0 — Phase 1: Native Spirit Cubes & Elemental Weapon Infusion
// Verified CWSDK cube::Item layout (sizeof == 0xA0):
//   +0x00 char category, +0x14 char rarity, +0x1C char material
//   +0x1D cube::Spirit spirits[32] (4 bytes each: signed char x,y,z; unsigned char material)
//   +0x9D unsigned char num_spirits (0..32)
// Native Elemental Spirit Material IDs (dev/CWSDK73/cube/Item.h):
//   FireSpirit=128, UnholySpirit=129, IceSpirit=130, WindSpirit=131
// ============================================================

enum {
    SPIRIT_ELEM_FIRE   = 0,
    SPIRIT_ELEM_ICE    = 1,
    SPIRIT_ELEM_WIND   = 2,
    SPIRIT_ELEM_UNHOLY = 3,
    SPIRIT_ELEM_COUNT  = 4,

    SPIRIT_MAT_FIRE    = 128,
    SPIRIT_MAT_UNHOLY  = 129,
    SPIRIT_MAT_ICE     = 130,
    SPIRIT_MAT_WIND    = 131,

    SPIRIT_MAX_CUBES     = 32,
    ITEM_OFF_SPIRITS     = 0x1D,
    ITEM_OFF_NUM_SPIRITS = 0x9D,
    ITEM_SLOT_WEP_LEFT   = 6,  // p + 0x278 + 6*0xA0 (FORGE_SLOTS index 5)
    ITEM_SLOT_WEP_RIGHT  = 7   // p + 0x278 + 7*0xA0 (FORGE_SLOTS index 6)
};

typedef struct {
    signed char x, y, z;
    unsigned char material;
} NativeSpiritCube;

typedef struct {
    unsigned total, fire, ice, wind, unholy;
} SpiritSummary;

static unsigned char spiritElemToMat(int elem){
    static const unsigned char mats[SPIRIT_ELEM_COUNT]={
        SPIRIT_MAT_FIRE, SPIRIT_MAT_ICE, SPIRIT_MAT_WIND, SPIRIT_MAT_UNHOLY
    };
    return mats[(unsigned)elem % SPIRIT_ELEM_COUNT];
}

static const wchar_t *spiritElemName(int elem){
    static const wchar_t *names[SPIRIT_ELEM_COUNT]={
        L"อัคคี (Fire)", L"เหมันต์ (Ice)", L"วายุ (Wind)", L"ทมิฬ (Unholy)"
    };
    return names[(unsigned)elem % SPIRIT_ELEM_COUNT];
}

static const wchar_t *spiritElemShort(int elem){
    static const wchar_t *names[SPIRIT_ELEM_COUNT]={L"อัคคี", L"เหมันต์", L"วายุ", L"ทมิฬ"};
    return names[(unsigned)elem % SPIRIT_ELEM_COUNT];
}

static unsigned spiritInfuseCost(unsigned currentCount){
    if(currentCount >= SPIRIT_MAX_CUBES) return 0u;
    return 120u + currentCount * 45u;
}

static void spiritInspectItem(const BYTE *it, SpiritSummary *out){
    if(!out) return;
    memset(out, 0, sizeof *out);
    if(!it || !it[0]) return;
    unsigned n = (unsigned)it[ITEM_OFF_NUM_SPIRITS];
    if(n > SPIRIT_MAX_CUBES) n = SPIRIT_MAX_CUBES;
    const NativeSpiritCube *cubes = (const NativeSpiritCube*)(it + ITEM_OFF_SPIRITS);
    out->total = n;
    for(unsigned i = 0; i < n; i++){
        switch(cubes[i].material){
            case SPIRIT_MAT_FIRE:   out->fire++;   break;
            case SPIRIT_MAT_ICE:    out->ice++;    break;
            case SPIRIT_MAT_WIND:   out->wind++;   break;
            case SPIRIT_MAT_UNHOLY: out->unholy++; break;
            default: break;
        }
    }
}

static void spiritInspectHands(const BYTE *player, SpiritSummary *out){
    if(!out) return;
    memset(out, 0, sizeof *out);
    if(!player) return;
    SpiritSummary l = {0}, r = {0};
    spiritInspectItem(player + 0x278 + ITEM_SLOT_WEP_LEFT * 0xA0, &l);
    spiritInspectItem(player + 0x278 + ITEM_SLOT_WEP_RIGHT * 0xA0, &r);
    out->total  = l.total  + r.total;
    out->fire   = l.fire   + r.fire;
    out->ice    = l.ice    + r.ice;
    out->wind   = l.wind   + r.wind;
    out->unholy = l.unholy + r.unholy;
}

// Infuse 1 native 3D Spirit Cube along the weapon mesh spine.
// Returns: 1=success, 0=invalid item, -1=full (32/32), -2=insufficient gold.
static int spiritInfuseItem(BYTE *it, int elem, int *goldPtr, unsigned *outCount){
    if(!it || !it[0]) return 0;
    unsigned n = (unsigned)it[ITEM_OFF_NUM_SPIRITS];
    if(n >= SPIRIT_MAX_CUBES) return -1;
    unsigned cost = spiritInfuseCost(n);
    if(goldPtr){
        if(*goldPtr < (int)cost) return -2;
        *goldPtr -= (int)cost;
    }
    NativeSpiritCube *cubes = (NativeSpiritCube*)(it + ITEM_OFF_SPIRITS);
    static const signed char spiralX[4] = { 0,  1,  0, -1 };
    static const signed char spiralY[4] = { 1,  0, -1,  0 };
    cubes[n].x = spiralX[n & 3u];
    cubes[n].y = spiralY[n & 3u];
    cubes[n].z = (signed char)(n / 2u); // clean 16-voxel spine along weapon length
    cubes[n].material = spiritElemToMat(elem);
    it[ITEM_OFF_NUM_SPIRITS] = (BYTE)(n + 1u);
    if(outCount) *outCount = n + 1u;
    return 1;
}

static unsigned spiritClearItem(BYTE *it){
    if(!it || !it[0]) return 0u;
    unsigned prev = (unsigned)it[ITEM_OFF_NUM_SPIRITS];
    if(prev > SPIRIT_MAX_CUBES) prev = SPIRIT_MAX_CUBES;
    memset(it + ITEM_OFF_SPIRITS, 0, SPIRIT_MAX_CUBES * sizeof(NativeSpiritCube));
    it[ITEM_OFF_NUM_SPIRITS] = 0;
    return prev;
}

// Passive RPG stat synergy from infused Spirit Cubes (hundredths of a percent: 100 == +1.0%).
// Dual-wielding sums up to 64 cubes, capped cleanly so stats remain balanced.
// statIdx: 0=HP, 1=Attack, 2=Spell, 3=Armor, 4=Resist, 5=Crit, 6=Haste, 7=Regen
static unsigned spiritStatHundredths(const SpiritSummary *sp, int statIdx){
    if(!sp || !sp->total) return 0u;
    switch(statIdx){
        case 0: return min(4000u, sp->ice * 80u);                        // +0.8% HP / Ice (cap +40%)
        case 1:
        case 2: return min(6000u, sp->fire * 120u + sp->unholy * 90u);   // +1.2% Fire, +0.9% Unholy (cap +60%)
        case 3:
        case 4: return min(4800u, sp->ice * 100u);                       // +1.0% Arm/Res / Ice (cap +48%)
        case 5: return min(1800u, sp->wind * 50u);                       // +0.5% Crit / Wind (cap +18%)
        case 6: return min(3600u, sp->wind * 80u);                       // +0.8% Haste / Wind (cap +36%)
        case 7: return min(5000u, sp->unholy * 120u);                    // +1.2% Regen / Unholy (cap +50%)
        default: return 0u;
    }
}

// Elemental Combat Procs triggered on skill hits / kills.
// Returns bitmask: 1=Fire burst, 2=Ice freeze/slow, 4=Wind swiftness, 8=Unholy leech/poison.
static unsigned spiritTriggerProcs(BYTE *player, BYTE *target, const SpiritSummary *sp,
                                   float maxHP, float baseDmg, float *outFireBonusDmg){
    if(outFireBonusDmg) *outFireBonusDmg = 0.f;
    if(!sp || !sp->total) return 0u;
    unsigned mask = 0u;
    if(sp->fire > 0 && baseDmg > 0.f){
        float pct = min(0.35f, 0.025f * (float)sp->fire);
        if(outFireBonusDmg) *outFireBonusDmg = baseDmg * pct;
        mask |= 1u;
    }
    if(sp->ice > 0 && target){
        float slowSec = min(4.5f, 1.0f + 0.20f * (float)sp->ice);
        float *tSlow = (float*)(target + 0x138);
        if(*tSlow < slowSec) *tSlow = slowSec;
#ifdef THAIRPG_NATIVE_BUFF_AVAILABLE
        pulseNativeBuff(target, 0x1D /* AuraFrozen */, min(3500.f, 900.f + 120.f * (float)sp->ice));
#endif
        mask |= 2u;
    }
    if(sp->wind > 0 && player){
#ifdef THAIRPG_NATIVE_BUFF_AVAILABLE
        pulseNativeBuff(player, 0x0C /* AuraSwiftness */, min(4000.f, 1400.f + 140.f * (float)sp->wind));
#endif
        mask |= 4u;
    }
    if(sp->unholy > 0){
        if(player && maxHP > 0.f){
            float *hp = (float*)(player + 0x180);
            if(*hp > 0.f && *hp < maxHP){
                float heal = maxHP * min(0.08f, 0.008f * (float)sp->unholy);
                *hp = min(maxHP, *hp + heal);
            }
        }
        if(target){
#ifdef THAIRPG_NATIVE_BUFF_AVAILABLE
            pulseNativeBuff(target, 0x04 /* AuraPoisoned */, min(5000.f, 2000.f + 150.f * (float)sp->unholy));
#endif
        }
        mask |= 8u;
    }
    return mask;
}
