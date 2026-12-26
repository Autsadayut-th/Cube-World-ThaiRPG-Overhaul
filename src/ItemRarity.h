// ThaiRPG item rarities beyond vanilla 0..4:
//   5 = สีแดง (red)    6 = สีรุ้ง (rainbow)
// Vanilla color table clamps at 4 (gold). Name builders also reject rarity > 4.
#pragma once

enum {
    RARITY_COMMON    = 0,
    RARITY_UNCOMMON  = 1,
    RARITY_RARE      = 2,
    RARITY_EPIC      = 3,
    RARITY_LEGENDARY = 4,
    RARITY_RED       = 5,
    RARITY_RAINBOW   = 6,
    RARITY_MAX       = 6,
    RARITY_COUNT     = 7,
    FORGE_MAX_STEP   = 13  // rainbow+
};

typedef float *(*RarityColorFn)(float *out, int rarity);
typedef void *(*FormatItemNameFn)(void *self, void *outStr, BYTE *item);

static RarityColorFn g_origRarityColor = NULL;
static FormatItemNameFn g_origFormatItemName = NULL;
static void *g_formatItemNameSelf = NULL;

typedef struct {
    union { wchar_t buf[8]; wchar_t *ptr; } u;
    size_t size;
    size_t res;
} RarityWStr;

static int clampItemRarity(int rarity){
    if(rarity < 0) return 0;
    if(rarity > RARITY_MAX) return RARITY_MAX;
    return rarity;
}

static void writeRgba(float *out, float r, float g, float b, float a){
    if(!out) return;
    out[0]=r; out[1]=g; out[2]=b; out[3]=a;
}

static void rainbowRgb(float *r, float *g, float *b){
    float h = (float)(GetTickCount() % 1800u) / 1800.0f;
    float x = h * 6.0f;
    int i = (int)x;
    float f = x - (float)i;
    float q = 1.0f - f;
    switch(i % 6){
        case 0: *r=1.0f; *g=f;    *b=0.0f; break;
        case 1: *r=q;    *g=1.0f; *b=0.0f; break;
        case 2: *r=0.0f; *g=1.0f; *b=f;    break;
        case 3: *r=0.0f; *g=q;    *b=1.0f; break;
        case 4: *r=f;    *g=0.0f; *b=1.0f; break;
        default:*r=1.0f; *g=0.0f; *b=q;    break;
    }
}

static float *hookRarityColor(float *out, int rarity){
    if(rarity == RARITY_RED){
        writeRgba(out, 1.0f, 0.18f, 0.16f, 1.0f);
        return out;
    }
    if(rarity >= RARITY_RAINBOW){
        float r,g,b;
        rainbowRgb(&r,&g,&b);
        writeRgba(out, r, g, b, 1.0f);
        return out;
    }
    if(g_origRarityColor) return g_origRarityColor(out, rarity);
    writeRgba(out, 1.0f, 1.0f, 1.0f, 1.0f);
    return out;
}

static wchar_t *rarityWStrData(RarityWStr *s){
    if(!s) return NULL;
    return (s->res >= 8) ? s->u.ptr : s->u.buf;
}

static void prependRarityLabel(void *outStr, int rarity){
    RarityWStr *s = (RarityWStr*)outStr;
    const wchar_t *label = NULL;
    size_t labelLen = 0;
    if(rarity == RARITY_RED){ label = L"สีแดง "; labelLen = 6; }
    else if(rarity >= RARITY_RAINBOW){ label = L"สีรุ้ง "; labelLen = 6; }
    else return;
    if(!s || !labelLen) return;
    __try {
        wchar_t *data = rarityWStrData(s);
        if(!data) return;
        if(s->size >= labelLen && wcsncmp(data, label, labelLen)==0) return;
        size_t need = s->size + labelLen;
        if(s->res < 8){
            if(need >= 8) return;
            memmove(s->u.buf + labelLen, s->u.buf, (s->size + 1) * sizeof(wchar_t));
            wmemcpy(s->u.buf, label, labelLen);
            s->size = need;
            return;
        }
        if(!s->u.ptr || need > s->res) return;
        memmove(s->u.ptr + labelLen, s->u.ptr, (s->size + 1) * sizeof(wchar_t));
        wmemcpy(s->u.ptr, label, labelLen);
        s->size = need;
    } __except(EXCEPTION_EXECUTE_HANDLER) {}
}

static int peekItemRarity(BYTE *item){
    int rarity = 0;
    if(!item) return 0;
    __try { rarity = (int)(signed char)item[0x14]; }
    __except(EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return rarity;
}

static void *hookFormatItemName(void *self, void *outStr, BYTE *item){
    if(self && !g_formatItemNameSelf) g_formatItemNameSelf = self;
    int rarity = peekItemRarity(item);
    void *ret = g_origFormatItemName ? g_origFormatItemName(self, outStr, item) : outStr;
    if(rarity >= RARITY_RED) prependRarityLabel(ret ? ret : outStr, rarity);
    return ret;
}

static int patchNopBytes(BYTE *site, const BYTE *expect, size_t n, const char *label){
    if(!site || !expect || n == 0 || n > 16) return 0;
    if(memcmp(site, expect, n) != 0){
        report(label, 0);
        return 0;
    }
    DWORD oldProt = 0;
    if(!VirtualProtect(site, n, PAGE_EXECUTE_READWRITE, &oldProt)) return 0;
    memset(site, 0x90, n);
    VirtualProtect(site, n, oldProt, &oldProt);
    FlushInstructionCache(GetCurrentProcess(), site, n);
    report(label, (unsigned)n);
    return 1;
}

static void installRarityHooks(void){
    if(!g_isGameExe || !g_gameBase) return;
    // Color table: rcx=out float4, edx=rarity. Vanilla clamps rarity>4 down to gold.
    wgInstallHook(g_gameBase + 0x64680, (void*)hookRarityColor, (void**)&g_origRarityColor, "rarity color hook");
    // Name builders jump to a fail path when rarity > 4. NOP the jne so they reuse legendary adjectives.
    {
        static const BYTE kNameJne[6] = {0x0F,0x85,0x01,0x0F,0x00,0x00};
        static const BYTE kTipJne[6]  = {0x0F,0x85,0xFF,0x11,0x00,0x00};
        patchNopBytes(g_gameBase + 0x163099, kNameJne, 6, "rarity name clamp patch");
        patchNopBytes(g_gameBase + 0x15F35F, kTipJne, 6, "rarity tooltip clamp patch");
    }
    wgInstallHook(g_gameBase + 0x1628B0, (void*)hookFormatItemName, (void**)&g_origFormatItemName, "rarity name hook");
}

static int inventoryGiveItem(BYTE *player, const BYTE *item){
    if(!player || !item) return 0;
    __try {
        MsvcVec *tabs = (MsvcVec*)(player + 0x9F0);
        if(!tabs->first || tabs->last <= tabs->first) return 0;
        size_t tabBytes = (size_t)(tabs->last - tabs->first);
        if(tabBytes % sizeof(MsvcVec) != 0) return 0;
        size_t tabCount = tabBytes / sizeof(MsvcVec);
        if(tabCount < 1 || tabCount > 16) return 0;
        MsvcVec *tv = (MsvcVec*)tabs->first; // equipment tab
        if(!tv->first || tv->last <= tv->first) return 0;
        size_t sb = (size_t)(tv->last - tv->first);
        if(sb % 0xA4 != 0) return 0;
        size_t sc = sb / 0xA4;
        if(sc > 4096) sc = 4096;
        for(size_t k = 0; k < sc; k++){
            BYTE *stack = tv->first + k * 0xA4;
            int qty = *(int*)stack;
            if(qty > 0) continue;
            *(int*)stack = 1;
            memcpy(stack + 4, item, 0xA0);
            return 1;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) { return 0; }
    return 0;
}

static int cloneDropTemplate(BYTE *player, BYTE *outItem){
    static const int kSlots[4] = {7, 6, 2, 1}; // weaponR, weaponL, chest, neck
    if(!player || !outItem) return 0;
    __try {
        for(int i = 0; i < 4; i++){
            BYTE *src = player + 0x278 + kSlots[i] * 0xA0;
            if(src[0] == 0) continue;
            memcpy(outItem, src, 0xA0);
            return 1;
        }
        memset(outItem, 0, 0xA0);
        outItem[0] = 3;          // weapon
        *(int*)(outItem + 4) = 1;
        outItem[0x1C] = 1;       // iron
        return 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) { return 0; }
}

static unsigned rarityRoll100(void){
    unsigned v = 0;
    if(rand_s(&v) != 0) v = GetTickCount();
    return v % 100u;
}

static void tryAwardRarityDrop(BYTE *player, int mythic, int boss, unsigned ring){
    if(!player) return;
    unsigned roll = rarityRoll100();
    int rarity = 0;
    if(mythic){
        if(ring >= 4 && roll < 8u) rarity = RARITY_RAINBOW;
        else if(roll < 28u) rarity = RARITY_RED;
    }else if(boss){
        if(ring >= 4 && roll < 5u) rarity = RARITY_RAINBOW;
        else if(roll < 18u) rarity = RARITY_RED;
    }
    if(!rarity) return;

    BYTE item[0xA0];
    if(!cloneDropTemplate(player, item)) return;
    item[0x14] = (BYTE)rarity;
    {
        unsigned mod = 0;
        if(rand_s(&mod) != 0) mod = GetTickCount();
        *(unsigned*)(item + 8) = (mod % 9000u) + 100u;
        __try {
            *(int*)(item + 0x0C) = *(int*)(player + 0x150);
            *(int*)(item + 0x10) = *(int*)(player + 0x154);
        } __except(EXCEPTION_EXECUTE_HANDLER) {}
    }
    if(inventoryGiveItem(player, item)){
        if(rarity == RARITY_RAINBOW)
            queueChat(L"[ของดรอป] ได้รับอุปกรณ์ระดับสีรุ้ง!", 1.0f, 0.55f, 0.95f);
        else
            queueChat(L"[ของดรอป] ได้รับอุปกรณ์ระดับสีแดง!", 1.0f, 0.28f, 0.28f);
        report("rarity drop", (unsigned)rarity);
    }else{
        queueChat(L"[ของดรอป] กระเป๋าอุปกรณ์เต็ม เก็บของระดับสูงไม่สำเร็จ", 1.0f, 0.55f, 0.35f);
    }
}
