#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <wchar.h>

// ============================================================
// Pillar 3: Endgame Gear & Shared Stash
// - Set Bonuses (Rarity tiers, Material synergy, Temper mastery)
// - Shared Stash (24 cross-world/cross-character binary slots)
// - Permanent Crafting Recipes (auto-learn & cross-world restore)
// ============================================================

enum {
    STASH_SLOTS       = 24,
    STASH_PER_PAGE    = 12,
    STASH_MAGIC       = 0x54535254u, // 'TRST'
    STASH_VERSION     = 1u,
    RECIPE_MAX        = 64,
    RECIPE_MAGIC      = 0x50435254u, // 'TRCP'
    RECIPE_VERSION    = 1u,
    BAG_SCAN_LIMIT    = 256
};

#ifndef P34_TYPES_DEFINED
typedef struct {
    unsigned rarTier;     // 0=none, 1=Rare+, 2=Epic+, 3=Leg+, 4=Mythic+, 5=Red+, 6=Rainbow
    unsigned rarCount;    // 0, 4, 6, or 8 active threshold
    unsigned matGroup;    // 0=none, 1=Metal, 2=Cloth, 3=Wood/Leather, 4=Gem/Gold, 5=Dark/Element
    unsigned matCount;    // 0, 2, or 4 active threshold
    unsigned temperTier;  // 0=none, 1=(+5), 2=(+8), 3=(+10)
    unsigned bonusH[7];   // hundredths of percent: 0=HP,1=Atk,2=Spell,3=Arm,4=Res,5=Crit,6=Haste
    unsigned rarPieces[7],matPieces[6],temperRank;
} SetBonusSummary;
#endif

typedef struct {
    uint8_t used;
    uint8_t pad[3];
    uint8_t item[0xA0];
} StashSlot;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t count;
    uint32_t checksum;
    StashSlot slots[STASH_SLOTS];
} SharedStashFile;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t count;
    uint32_t checksum;
    uint8_t items[RECIPE_MAX][0xA0];
} RecipeVaultFile;

typedef struct {
    int slotIdx;       // index inside EquipmentTab vector
    uint8_t category;
    int rarity;
    uint8_t material;
    int isPlus;
} BagEquipEntry;

static uint32_t p3Fnv1a(const void *data, size_t len){
    const uint8_t *b = (const uint8_t*)data;
    uint32_t h = 2166136261u;
    for(size_t i = 0; i < len; i++){
        h ^= b[i];
        h *= 16777619u;
    }
    return h;
}

static unsigned p3MaterialGroup(uint8_t mat){
    switch(mat){
        case 1: case 4: case 5: case 10: case 29: case 33: case 34: case 36:
            return 1u; // Metal / Plate / Iron / Steel / Obsidian / Bronze / Mail
        case 6: case 26: case 27: case 28: case 31: case 32: case 35: case 37: case 39:
            return 2u; // Cloth / Silk / Linen / Cotton / Web
        case 2: case 7: case 18: case 19: case 20: case 21: case 22: case 38:
            return 3u; // Wood / Bone / Scale / Beast
        case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 24: case 25:
            return 4u; // Gold / Silver / Platinum / Gems / Light
        case 23: case 30: case 41: case 42: case 43: case 44:
        case 128: case 129: case 130: case 131:
            return 5u; // Ice / Shadow / Dark / Demon / Fire / Druid / Spirits
        default:
            return 0u;
    }
}

static const wchar_t *p3MaterialGroupName(unsigned grp){
    switch(grp){
        case 1: return L"ชุดเกราะโลหะ";
        case 2: return L"ชุดผ้าเวทมนตร์";
        case 3: return L"ชุดหนังและพฤกษา";
        case 4: return L"ชุดอัญมณีทองคำ";
        case 5: return L"ชุดธาตุและอสูร";
        default: return L"ไม่มี";
    }
}

static const wchar_t *p3ItemCategoryName(uint8_t cat){
    switch(cat){
        case 1: return L"ยา/อาหาร";
        case 2: return L"สูตรคราฟต์";
        case 3: return L"อาวุธ";
        case 4: return L"เกราะอก";
        case 5: return L"ถุงมือ";
        case 6: return L"รองเท้า";
        case 7: return L"เกราะไหล่";
        case 8: return L"สร้อยคอ";
        case 9: return L"แหวน";
        case 19: return L"สัตว์เลี้ยง";
        case 23: return L"ของพิเศษ";
        default: return L"ไอเทม";
    }
}

// Compute active Set Bonuses from equipped slots 1..9 (p+0x278+slot*0xA0) + weapon temper ranks
static SetBonusSummary calcSetBonusesFromRaw(const BYTE *equipBase, unsigned wepRankL, unsigned wepRankR, int crackL, int crackR){
    SetBonusSummary out;
    memset(&out, 0, sizeof out);
    if(!equipBase) return out;

    unsigned *rarGe=out.rarPieces; // equipped items with rarity >= r
    unsigned *matCnt=out.matPieces;

    for(int slot = 1; slot <= 9; slot++){
        const BYTE *it = equipBase + slot * 0xA0;
        if(it[0] == 0) continue;
        int rar = (int)(signed char)it[0x14];
        if(rar < 0) rar = 0;
        if(rar > 6) rar = 6;
        for(int r = 1; r <= rar; r++) rarGe[r]++;
        unsigned mg = p3MaterialGroup(it[0x1C]);
        if(mg >= 1u && mg <= 5u) matCnt[mg]++;
    }

    // 1. Best Rarity Set threshold (4 / 6 / 8 pieces)
    unsigned bestScore = 0;
    for(unsigned r = 1; r <= 6; r++){
        unsigned thr = rarGe[r] >= 8u ? 8u : rarGe[r] >= 6u ? 6u : rarGe[r] >= 4u ? 4u : 0u;
        if(!thr) continue;
        unsigned score = r * 10u + thr;
        if(score > bestScore){
            bestScore = score;
            out.rarTier = r;
            out.rarCount = thr;
        }
    }
    if(out.rarTier && out.rarCount){
        // Scale: base per tier = rarTier * 200 (2%..12%), multiplied by piece step (1x / 1.5x / 2.25x)
        unsigned mult = (out.rarCount == 8u) ? 225u : (out.rarCount == 6u) ? 150u : 100u;
        unsigned pctH = (out.rarTier * 200u * mult) / 100u;
        out.bonusH[0] += pctH;        // HP
        out.bonusH[1] += pctH;        // Attack
        out.bonusH[2] += pctH;        // Spell
        out.bonusH[3] += pctH / 2u;   // Armor
        out.bonusH[4] += pctH / 2u;   // Resist
        if(out.rarCount >= 6u) out.bonusH[5] += out.rarTier * 100u; // Crit +1%..+6%
        if(out.rarCount >= 8u) out.bonusH[6] += out.rarTier * 150u; // Haste +1.5%..+9%
    }

    // 2. Best Material Set threshold (2 / 4 pieces)
    unsigned bestMat = 0, bestMatCnt = 0;
    for(unsigned g = 1; g <= 5; g++){
        if(matCnt[g] >= 2u && matCnt[g] > bestMatCnt){
            bestMatCnt = matCnt[g];
            bestMat = g;
        }
    }
    if(bestMat){
        unsigned thr = bestMatCnt >= 4u ? 4u : 2u;
        out.matGroup = bestMat;
        out.matCount = thr;
        unsigned f = (thr == 4u) ? 2u : 1u;
        switch(bestMat){
            case 1: out.bonusH[3] += 600u * f; out.bonusH[0] += 400u * f; break; // Metal: Armor +6/12%, HP +4/8%
            case 2: out.bonusH[2] += 600u * f; out.bonusH[6] += 400u * f; break; // Cloth: Spell +6/12%, Haste +4/8%
            case 3: out.bonusH[1] += 500u * f; out.bonusH[6] += 500u * f; break; // Wood/Leather: Atk +5/10%, Haste +5/10%
            case 4: out.bonusH[5] += 250u * f; out.bonusH[4] += 600u * f; break; // Gem/Gold: Crit +2.5/5%, Resist +6/12%
            case 5: out.bonusH[1] += 500u * f; out.bonusH[2] += 500u * f; out.bonusH[5] += 200u * f; break; // Dark/Element
        }
    }

    // 3. Temper Mastery Set (based on highest non-cracked hand weapon rank)
    unsigned maxRank = 0;
    if(!crackL && wepRankL > maxRank) maxRank = wepRankL;
    if(!crackR && wepRankR > maxRank) maxRank = wepRankR;
    out.temperRank=maxRank;
    if(maxRank >= 10u){
        out.temperTier = 3u;
        out.bonusH[1] += 1000u; out.bonusH[2] += 1000u; out.bonusH[5] += 400u;
    }else if(maxRank >= 8u){
        out.temperTier = 2u;
        out.bonusH[1] += 600u; out.bonusH[2] += 600u; out.bonusH[5] += 250u;
    }else if(maxRank >= 5u){
        out.temperTier = 1u;
        out.bonusH[1] += 300u; out.bonusH[2] += 300u; out.bonusH[5] += 100u;
    }
    return out;
}

static void refreshSetBonuses(State *s, BYTE *p){
    if(!s) return;
    if(!p){ memset(&s->setBonus, 0, sizeof s->setBonus); return; }
    __try {
        s->setBonus = calcSetBonusesFromRaw(
            p + 0x278,
            s->forge[5].present ? s->forge[5].rank : 0u,
            s->forge[6].present ? s->forge[6].rank : 0u,
            s->forge[5].cracked,
            s->forge[6].cracked
        );
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        memset(&s->setBonus, 0, sizeof s->setBonus);
    }
}

static unsigned setBonusStatHundredths(const SetBonusSummary *sb, int statIdx){
    if(!sb || statIdx < 0 || statIdx >= 7) return 0u;
    return sb->bonusH[statIdx];
}

// ============================================================
// Shared Stash Binary Persistence (Cross-World & Cross-Char)
// ============================================================
static SharedStashFile g_stash;
static int g_stashLoaded = 0;

static void buildStashPath(wchar_t *out, size_t cap, const wchar_t *iniPath){
    wcsncpy(out, iniPath, cap - 1);
    out[cap - 1] = 0;
    wchar_t *sl = wcsrchr(out, L'\\');
    if(sl && (size_t)(sl - out) + 32 < cap) wcscpy(sl, L"\\ThaiRPG_SharedStash.bin");
    else wcsncpy(out, L"ThaiRPG_SharedStash.bin", cap - 1);
}

static unsigned stashUsedCount(const SharedStashFile *sf){
    if(!sf) return 0;
    unsigned n = 0;
    for(int i = 0; i < STASH_SLOTS; i++) if(sf->slots[i].used && sf->slots[i].item[0]) n++;
    return n;
}

static int stashLoadFromPath(const wchar_t *path, SharedStashFile *out){
    memset(out, 0, sizeof *out);
    out->magic = STASH_MAGIC;
    out->version = STASH_VERSION;
    FILE *f = _wfopen(path, L"rb");
    if(!f) return 0;
    SharedStashFile tmp;
    size_t rd = fread(&tmp, 1, sizeof tmp, f);
    fclose(f);
    if(rd != sizeof tmp || tmp.magic != STASH_MAGIC || tmp.version != STASH_VERSION) return 0;
    uint32_t expect = p3Fnv1a(tmp.slots, sizeof tmp.slots);
    if(tmp.checksum != expect) return 0;
    *out = tmp;
    out->count = stashUsedCount(out);
    return 1;
}

static int stashSaveToPath(const wchar_t *path, SharedStashFile *sf){
    if(!path || !sf) return 0;
    sf->magic = STASH_MAGIC;
    sf->version = STASH_VERSION;
    sf->count = stashUsedCount(sf);
    sf->checksum = p3Fnv1a(sf->slots, sizeof sf->slots);

    wchar_t bak[MAX_PATH + 8], tmp[MAX_PATH + 8];
    swprintf(bak, MAX_PATH + 8, L"%ls.bak", path);
    swprintf(tmp, MAX_PATH + 8, L"%ls.tmp", path);

    FILE *f = _wfopen(tmp, L"wb");
    if(!f) return 0;
    size_t wr = fwrite(sf, 1, sizeof *sf, f);
    int fl = fflush(f);
    fclose(f);
    if(wr != sizeof *sf || fl != 0){ DeleteFileW(tmp); return 0; }
    CopyFileW(path, bak, FALSE);
    if(!MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)){
        DeleteFileW(tmp);
        return 0;
    }
    return 1;
}

static void ensureStashLoaded(void){
    if(g_stashLoaded) return;
    wchar_t path[MAX_PATH];
    buildStashPath(path, MAX_PATH, file);
    if(!stashLoadFromPath(path, &g_stash)){
        wchar_t bak[MAX_PATH + 8];
        swprintf(bak, MAX_PATH + 8, L"%ls.bak", path);
        stashLoadFromPath(bak, &g_stash);
    }
    g_stashLoaded = 1;
}

// Scan non-empty items in EquipmentTab (tab 0) for Deposit UI
static int scanBagEquipItems(BYTE *player, BagEquipEntry *out, int maxOut){
    if(!player || !out || maxOut <= 0) return 0;
    int found = 0;
    __try {
        MsvcVec *tabs = (MsvcVec*)(player + 0x9F0);
        if(!tabs->first || tabs->last <= tabs->first) return 0;
        size_t tabBytes = (size_t)(tabs->last - tabs->first);
        if(tabBytes % sizeof(MsvcVec) != 0) return 0;
        MsvcVec *tv = (MsvcVec*)tabs->first; // EquipmentTab
        if(!tv->first || tv->last <= tv->first) return 0;
        size_t sb = (size_t)(tv->last - tv->first);
        if(sb % 0xA4 != 0) return 0;
        size_t sc = sb / 0xA4;
        if(sc > BAG_SCAN_LIMIT) sc = BAG_SCAN_LIMIT;
        for(size_t k = 0; k < sc && found < maxOut; k++){
            BYTE *stack = tv->first + k * 0xA4;
            if(*(int*)stack <= 0) continue;
            BYTE *it = stack + 4;
            if(it[0] == 0) continue;
            int rar = (int)(signed char)it[0x14];
            if(rar < 0) rar = 0;
            if(rar > 6) rar = 6;
            out[found].slotIdx = (int)k;
            out[found].category = it[0];
            out[found].rarity = rar;
            out[found].material = it[0x1C];
            out[found].isPlus = itemIsPlus(rar, *(unsigned*)(it + 8));
            found++;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { return found; }
    return found;
}

// Deposit a specific EquipmentTab slot into first free Shared Stash slot
static int stashDepositFromBag(BYTE *player, int bagSlotIdx, SharedStashFile *sf, const wchar_t *stashPath){
    if(!player || bagSlotIdx < 0 || !sf) return 0;
    int freeIdx = -1;
    for(int i = 0; i < STASH_SLOTS; i++) if(!sf->slots[i].used){ freeIdx = i; break; }
    if(freeIdx < 0) return -1; // stash full

    BYTE raw[0xA0];
    int okRead = 0;
    __try {
        MsvcVec *tabs = (MsvcVec*)(player + 0x9F0);
        if(!tabs->first || tabs->last <= tabs->first) return 0;
        MsvcVec *tv = (MsvcVec*)tabs->first;
        if(!tv->first || tv->last <= tv->first) return 0;
        size_t sc = (size_t)(tv->last - tv->first) / 0xA4;
        if((size_t)bagSlotIdx >= sc) return 0;
        BYTE *stack = tv->first + (size_t)bagSlotIdx * 0xA4;
        if(*(int*)stack <= 0 || stack[4] == 0) return 0;
        memcpy(raw, stack + 4, 0xA0);
        okRead = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) { return 0; }
    if(!okRead) return 0;

    // Neutralize region coordinates when storing cross-world
    *(int*)(raw + 0x0C) = 0;
    *(int*)(raw + 0x10) = 0;
    sf->slots[freeIdx].used = 1;
    memcpy(sf->slots[freeIdx].item, raw, 0xA0);
    if(stashPath && !stashSaveToPath(stashPath, sf)){
        sf->slots[freeIdx].used = 0;
        memset(sf->slots[freeIdx].item, 0, 0xA0);
        return -2; // save failed
    }

    // Clear source bag slot only AFTER stash is safely persisted
    __try {
        MsvcVec *tabs = (MsvcVec*)(player + 0x9F0);
        MsvcVec *tv = (MsvcVec*)tabs->first;
        BYTE *stack = tv->first + (size_t)bagSlotIdx * 0xA4;
        *(int*)stack = 0;
        memset(stack + 4, 0, 0xA0);
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    return 1;
}

// Withdraw a Shared Stash slot into player's EquipmentTab (auto-syncing region!)
static int stashWithdrawToBag(BYTE *player, int stashIdx, SharedStashFile *sf, const wchar_t *stashPath){
    if(!player || !sf || stashIdx < 0 || stashIdx >= STASH_SLOTS) return 0;
    if(!sf->slots[stashIdx].used || sf->slots[stashIdx].item[0] == 0) return 0;

    BYTE raw[0xA0];
    memcpy(raw, sf->slots[stashIdx].item, 0xA0);
    __try {
        *(int*)(raw + 0x0C) = *(int*)(player + 0x150);
        *(int*)(raw + 0x10) = *(int*)(player + 0x154);
    } __except(EXCEPTION_EXECUTE_HANDLER) {}

    if(!inventoryGiveItem(player, raw)) return -1; // bag full

    StashSlot backup = sf->slots[stashIdx];
    sf->slots[stashIdx].used = 0;
    memset(sf->slots[stashIdx].item, 0, 0xA0);
    if(stashPath && !stashSaveToPath(stashPath, sf)){
        sf->slots[stashIdx] = backup;
        return -2;
    }
    return 1;
}

// ============================================================
// Permanent Crafting Recipes Vault (Per-Character Cross-World)
// ============================================================
static RecipeVaultFile g_recipes;
static wchar_t g_recipesKey[80];

static void buildRecipePath(wchar_t *out, size_t cap, const wchar_t *iniPath, const wchar_t *charKey){
    wcsncpy(out, iniPath, cap - 1);
    out[cap - 1] = 0;
    wchar_t *sl = wcsrchr(out, L'\\');
    if(sl && (size_t)(sl - out) + 48 < cap){
        swprintf(sl, cap - (size_t)(sl - out), L"\\ThaiRPG_Recipes_%.24ls.bin", charKey && charKey[0] ? charKey : L"default");
    }else{
        swprintf(out, cap, L"ThaiRPG_Recipes_%.24ls.bin", charKey && charKey[0] ? charKey : L"default");
    }
}

static int recipeIsFormulaItem(const BYTE *it){
    if(!it || it[0] == 0) return 0;
    // Category 2 = Formula (Crafting Recipe). Never match Category 23 (Artifacts) which also use +0x18.
    return it[0] == 2;
}

static int recipeSame(const BYTE *a, const BYTE *b){
    if(!a || !b) return 0;
    return a[0] == b[0] &&
           *(const int*)(a + 4) == *(const int*)(b + 4) &&
           *(const unsigned*)(a + 8) == *(const unsigned*)(b + 8) &&
           a[0x14] == b[0x14] &&
           *(const int*)(a + 0x18) == *(const int*)(b + 0x18) &&
           a[0x1C] == b[0x1C];
}

static int recipeLoadFromPath(const wchar_t *path, RecipeVaultFile *out){
    memset(out, 0, sizeof *out);
    out->magic = RECIPE_MAGIC;
    out->version = RECIPE_VERSION;
    FILE *f = _wfopen(path, L"rb");
    if(!f) return 0;
    RecipeVaultFile tmp;
    size_t rd = fread(&tmp, 1, sizeof tmp, f);
    fclose(f);
    if(rd != sizeof tmp || tmp.magic != RECIPE_MAGIC || tmp.version != RECIPE_VERSION) return 0;
    if(tmp.count > RECIPE_MAX) return 0;
    if(tmp.checksum != p3Fnv1a(tmp.items, sizeof tmp.items)) return 0;
    *out = tmp;
    return 1;
}

static int recipeSaveToPath(const wchar_t *path, RecipeVaultFile *rv){
    if(!path || !rv) return 0;
    rv->magic = RECIPE_MAGIC;
    rv->version = RECIPE_VERSION;
    if(rv->count > RECIPE_MAX) rv->count = RECIPE_MAX;
    rv->checksum = p3Fnv1a(rv->items, sizeof rv->items);
    FILE *f = _wfopen(path, L"wb");
    if(!f) return 0;
    size_t wr = fwrite(rv, 1, sizeof *rv, f);
    fclose(f);
    return wr == sizeof *rv;
}

static void ensureRecipesLoaded(const wchar_t *charKey){
    if(!charKey || !charKey[0]) return;
    if(!wcscmp(g_recipesKey, charKey)) return;
    wcsncpy(g_recipesKey, charKey, 79);
    g_recipesKey[79] = 0;
    wchar_t path[MAX_PATH];
    buildRecipePath(path, MAX_PATH, file, charKey);
    recipeLoadFromPath(path, &g_recipes);
}

static int recipeVaultAdd(RecipeVaultFile *rv, const BYTE *item){
    if(!rv || !recipeIsFormulaItem(item) || rv->count >= RECIPE_MAX) return 0;
    for(uint32_t i = 0; i < rv->count; i++){
        if(recipeSame(rv->items[i], item)) return 0;
    }
    memcpy(rv->items[rv->count], item, 0xA0);
    *(int*)(rv->items[rv->count] + 0x0C) = 0;
    *(int*)(rv->items[rv->count] + 0x10) = 0;
    rv->count++;
    return 1;
}

// Auto-learn any formula items found in player's inventory tabs and sync their region
static unsigned recipeScanAndLearn(BYTE *player, RecipeVaultFile *rv, const wchar_t *savePath){
    if(!player || !rv) return 0;
    unsigned learned = 0;
    int rx = 0, ry = 0;
    __try {
        rx = *(int*)(player + 0x150);
        ry = *(int*)(player + 0x154);
        MsvcVec *tabs = (MsvcVec*)(player + 0x9F0);
        if(!tabs->first || tabs->last <= tabs->first) return 0;
        size_t tabBytes = (size_t)(tabs->last - tabs->first);
        if(tabBytes % sizeof(MsvcVec) != 0) return 0;
        size_t tabCount = tabBytes / sizeof(MsvcVec);
        if(tabCount > 16) tabCount = 16;
        for(size_t t = 0; t < tabCount; t++){
            MsvcVec *tv = (MsvcVec*)(tabs->first + t * sizeof(MsvcVec));
            if(!tv->first || tv->last <= tv->first) continue;
            size_t sb = (size_t)(tv->last - tv->first);
            if(sb % 0xA4 != 0) continue;
            size_t sc = sb / 0xA4;
            if(sc > BAG_SCAN_LIMIT) sc = BAG_SCAN_LIMIT;
            for(size_t k = 0; k < sc; k++){
                BYTE *stack = tv->first + k * 0xA4;
                if(*(int*)stack <= 0) continue;
                BYTE *it = stack + 4;
                if(!recipeIsFormulaItem(it)) continue;
                // Sync formula region so it stays usable everywhere
                *(int*)(it + 0x0C) = rx;
                *(int*)(it + 0x10) = ry;
                if(recipeVaultAdd(rv, it)) learned++;
            }
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    if(learned && savePath) recipeSaveToPath(savePath, rv);
    return learned;
}

// Restore missing permanent recipes back into player's EquipmentTab or ItemsTab
static unsigned recipeRestoreMissing(BYTE *player, const RecipeVaultFile *rv){
    if(!player || !rv || rv->count == 0) return 0;
    unsigned restored = 0;
    int rx = 0, ry = 0;
    __try {
        rx = *(int*)(player + 0x150);
        ry = *(int*)(player + 0x154);
        MsvcVec *tabs = (MsvcVec*)(player + 0x9F0);
        if(!tabs->first || tabs->last <= tabs->first) return 0;
        size_t tabCount = (size_t)(tabs->last - tabs->first) / sizeof(MsvcVec);
        if(tabCount < 1 || tabCount > 16) return 0;

        for(uint32_t i = 0; i < rv->count; i++){
            int already = 0;
            for(size_t t = 0; t < tabCount && !already; t++){
                MsvcVec *tv = (MsvcVec*)(tabs->first + t * sizeof(MsvcVec));
                if(!tv->first || tv->last <= tv->first) continue;
                size_t sb = (size_t)(tv->last - tv->first);
                if(sb % 0xA4 != 0) continue;
                size_t sc = sb / 0xA4;
                if(sc > BAG_SCAN_LIMIT) sc = BAG_SCAN_LIMIT;
                for(size_t k = 0; k < sc; k++){
                    BYTE *stack = tv->first + k * 0xA4;
                    if(*(int*)stack > 0 && recipeSame(stack + 4, rv->items[i])){ already = 1; break; }
                }
            }
            if(already) continue;
            BYTE raw[0xA0];
            memcpy(raw, rv->items[i], 0xA0);
            *(int*)(raw + 0x0C) = rx;
            *(int*)(raw + 0x10) = ry;
            // Try ItemsTab (tab 2) first, fallback to EquipmentTab (tab 0)
            int placed = 0;
            size_t prefTabs[2] = { tabCount > 2 ? 2u : 0u, 0u };
            for(int p = 0; p < 2 && !placed; p++){
                MsvcVec *tv = (MsvcVec*)(tabs->first + prefTabs[p] * sizeof(MsvcVec));
                if(!tv->first || tv->last <= tv->first) continue;
                size_t sb = (size_t)(tv->last - tv->first);
                if(sb % 0xA4 != 0) continue;
                size_t sc = sb / 0xA4;
                if(sc > BAG_SCAN_LIMIT) sc = BAG_SCAN_LIMIT;
                for(size_t k = 0; k < sc; k++){
                    BYTE *stack = tv->first + k * 0xA4;
                    if(*(int*)stack <= 0){
                        *(int*)stack = 1;
                        memcpy(stack + 4, raw, 0xA0);
                        placed = 1;
                        restored++;
                        break;
                    }
                }
            }
            if(!placed) break;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
    return restored;
}
