#pragma once
#include "../ThaiRpgVersion.h"
typedef struct {void **vt; BYTE priority[64];} Mod;
static void *vt[64];
static Mod mod;
static SRWLOCK lock=SRWLOCK_INIT;
static wchar_t file[MAX_PATH];
static int active;
static int retouch;
static int regionUnlock=1;
static int showHud=1; // HUD stays on for the whole play session
static int showTracker=1;
static int nativeUi=1; // 1 = v4.2.2 Native UI Overhaul, 0 = Legacy v4.2.1 UI
static volatile LONG g_titleScreenVisible;
static volatile LONG g_plasmaHostActive;
static BYTE *g_gameBase;
static BYTE *g_selfBase;
static int g_isGameExe;
static volatile LONG wsCheckZone,wsCheckMob,wsCheckInteract,wsCheckNpc;
static volatile LONG wsInteractDiagBudget=8,wsPrevDiE,wsPrevWmE;
static LPTOP_LEVEL_EXCEPTION_FILTER g_prevCrashFilter;
static ULONGLONG wsTravelProbe;
static wchar_t progress[MAX_PATH],diagnostic[MAX_PATH],retouchLog[MAX_PATH];
static wchar_t cachedStatKey[80];
static float cachedMaxHP,cachedPower,cachedMagic;

static void report(const char *event,unsigned value){
    if(!diagnostic[0])return;
    FILE *f=_wfopen(diagnostic,L"ab");
    if(f){fprintf(f,THAIRPG_LOG_PREFIX "%s = %u\n",event,value);fclose(f);}
}
static void reportHex(const char *event,uint64_t value){
    if(!diagnostic[0])return;
    FILE *f=_wfopen(diagnostic,L"ab");
    if(f){fprintf(f,THAIRPG_LOG_PREFIX "%s = 0x%llX\n",event,(unsigned long long)value);fclose(f);}
}

enum {
    STAT_COUNT  = 7,   // 0:HP, 1:Attack, 2:Spell, 3:Armor, 4:Resist, 5:Regen, 6:ManaGen
    SKILL_COUNT = 5,   // 0:Crit, 1:Leech, 2:Agility, 3:Luck, 4:ClassMastery
    QUEST_COUNT = 4,   // 0:Hunt, 1:Elite, 2:Boss, 3:Combo
    NQ_KILL_EXP_PCT       = 25,
    NQ_KILL_ELITE_EXP_PCT = 40,
    NQ_BOUNTY_EXP_PCT     = 30,
    FORGE_SLOTS = 9,   // Equipment slots 1..9: neck, chest, feet, hands, shoulder, wepL, wepR, ringL, ringR
    // RARITY_* live in ItemRarity.h (included later). Forge uses 0..6.
    SKILL_CAP   = 100,
    MAX_LEVEL   = 1000,
    CLS_WARRIOR = 1,
    CLS_RANGER  = 2,
    CLS_MAGE    = 3,
    CLS_ROGUE   = 4,
    // Playable races from Cube World Character Creation (Creature::race / 2)
    RACE_ELF       = 0,
    RACE_HUMAN     = 1,
    RACE_GOBLIN    = 2,
    RACE_LIZARDMAN = 3,
    RACE_DWARF     = 4,
    RACE_ORC       = 5,
    RACE_FROGMAN   = 6,
    RACE_UNDEAD    = 7,
    RACE_UNKNOWN   = 8,
    // Active skill timing
    SKILL_Z_UNLOCK_LEVEL = 5,
    ACTIVE_UNLOCK_LEVEL  = 10,
    ACTIVE_DURATION_MS   = 8000,
    ACTIVE_COOLDOWN_MS   = 45000,
    // Skill Runes (Pillar 1)
    SKILL_RUNE_BALANCED   = 0,
    SKILL_RUNE_TEMPEST    = 1,
    SKILL_RUNE_OVERCHARGE = 2,
    SKILL_RUNE_COUNT      = 3
};

enum {
    CMD_RESET      = 40,
    CMD_CANCEL     = 41,
    CMD_CONFIRM    = 42,
    CMD_STEP_1     = 43,
    CMD_STEP_5     = 44,
    CMD_STEP_10    = 45,
    CMD_STEP_50    = 46,
    CMD_STEP_MAX   = 47,
    CMD_AUTO       = 48,
    CMD_QREROLL    = 50,
    CMD_QCLOSE     = 51,
    CMD_SPEC_0     = 52,
    CMD_SPEC_1     = 53,
    CMD_ULT_INFO   = 54,
    CMD_TAB_STATUS   = 55,
    CMD_TAB_QUESTS   = 56,
    CMD_TAB_FORGE    = 57,
    CMD_GEM_INFO     = 58,
    CMD_PET_INFO     = 59,
    CMD_FCLOSE       = 60,
    CMD_RACE_INFO    = 61,
    CMD_QROW_BASE    = 62, // 62..65 -> quest rows 0..3
    CMD_RUNE_0       = 66, // Pillar 1 Skill Rune: Balanced
    CMD_RUNE_1       = 67, // Pillar 1 Skill Rune: Tempest
    CMD_RUNE_2       = 68, // Pillar 1 Skill Rune: Overcharge
    CMD_FORGE_BASE   = 70, // 70..78 -> forge slots 0..8
    CMD_TAB_SETTINGS = 80,
    CMD_TEMPER=81, CMD_GUARD=82,
    CMD_TAB_STASH    = 83,
    CMD_TAB_ADVENTURE = 84,
    // In-game Settings [O] commands
    CMD_CFG_REGION      = 90,
    CMD_CFG_ZONES       = 91,
    CMD_CFG_AFFIX       = 92,
    CMD_CFG_ENRAGE      = 93,
    CMD_CFG_HUD         = 94,
    CMD_CFG_TRACKER     = 95,
    CMD_CFG_EXP1        = 96,
    CMD_CFG_EXP2        = 97,
    CMD_CFG_EXP3        = 98,
    CMD_CFG_EXP5        = 99,
    CMD_CFG_ELITE_DEC   = 100,
    CMD_CFG_ELITE_INC   = 101,
    CMD_CFG_CHAMP_DEC   = 102,
    CMD_CFG_CHAMP_INC   = 103,
    CMD_CFG_MYTHIC_DEC  = 104,
    CMD_CFG_MYTHIC_INC  = 105,
    CMD_CFG_ENRAGE_DEC  = 106,
    CMD_CFG_ENRAGE_INC  = 107,
    CMD_NQ_ACCEPT       = 130,
    CMD_NQ_DECLINE      = 131,
    CMD_CFG_M3_PREV     = 108,
    CMD_CFG_M3_NEXT     = 109,
    CMD_CFG_M4_PREV     = 110,
    CMD_CFG_M4_NEXT     = 111,
    CMD_CFG_M5_PREV     = 112,
    CMD_CFG_M5_NEXT     = 113,
    CMD_CFG_RESET       = 114,
    CMD_CFG_SAVE        = 115,
    CMD_WG_ENABLE       = 120,
    CMD_WG_NOOCEAN      = 121,
    CMD_WG_BIOME_PREV   = 122,
    CMD_WG_BIOME_NEXT   = 123,
    CMD_WG_TERRAIN_PREV = 124,
    CMD_WG_TERRAIN_NEXT = 125,
    CMD_WG_MOBS_DEC     = 126,
    CMD_WG_MOBS_INC     = 127,
    CMD_WG_SEED_RAND    = 128,
    CMD_WG_SEED_CLEAR   = 129,
    CMD_WG_AUTOSEED     = 130,
    CMD_WG_SPAWN        = 131,
    CMD_CFG_OPEN_WORLDS = 132,
    CMD_CFG_FLOAT_TEXT  = 135,
    CMD_CFG_NATIVE_UI   = 133,
    CMD_CFG_DIFFICULTY  = 134,
    // In-Game World Selection & Creation (PANEL_WORLDS)
    CMD_WS_ROW_BASE     = 200, // 200..204 (5 rows per page)
    CMD_WS_PAGE_PREV    = 210,
    CMD_WS_PAGE_NEXT    = 211,
    CMD_WS_BACK         = 212,
    CMD_WS_NEW          = 213,
    CMD_WS_DELETE       = 214,
    CMD_WS_ENTER        = 215,
    CMD_WS_CREATE_NAME       = 220,
    CMD_WS_CREATE_SEED       = 221,
    CMD_WS_CREATE_RAND       = 222,
    CMD_WS_CREATE_CLEARSEED  = 223,
    CMD_WS_CREATE_ENABLE     = 224,
    CMD_WS_CREATE_NOOCEAN    = 225,
    CMD_WS_CREATE_SPAWN      = 226,
    CMD_WS_CREATE_AUTORND    = 227,
    CMD_WS_CREATE_BIOME_PREV = 228,
    CMD_WS_CREATE_BIOME_NEXT = 229,
    CMD_WS_CREATE_TERR_PREV  = 230,
    CMD_WS_CREATE_TERR_NEXT  = 231,
    CMD_WS_CREATE_MOBS_DEC   = 232,
    CMD_WS_CREATE_MOBS_INC   = 233,
    CMD_WS_CREATE_CANCEL     = 234,
    CMD_WS_CREATE_CONFIRM    = 235,
    // Pillar 3 (Shared Stash + Permanent Recipes + Set Bonuses)
    CMD_STASH_WITHDRAW_BASE  = 240, // 240..251 -> 12 slots on current page
    CMD_STASH_PAGE_0         = 252,
    CMD_STASH_PAGE_1         = 253,
    CMD_STASH_DEPOSIT_BASE   = 254, // 254..261 -> up to 8 visible bag items
    CMD_RECIPE_SCAN          = 262,
    CMD_RECIPE_RESTORE       = 263,
    CMD_BAG_PREV             = 264,
    CMD_BAG_NEXT             = 265,
    CMD_JOB_PREV             = 266,
    CMD_JOB_NEXT             = 267,
    // Pillar 4 (Adventure Skills + Travel Shop + Pet RPG + Lantern)
    CMD_ADV_UP_BASE          = 270, // 270..275 -> 6 adventure skills
    CMD_TRAVEL_BUY_BASE      = 295, // 295..298 -> 4 travel passes
    CMD_PET_SPEC_BASE        = 279, // 279..281 -> Guardian/Striker/Gale
    CMD_LANTERN_UPGRADE      = 282,
    CMD_LANTERN_TOGGLE       = 283,
    // v4.3.0.0 Phase 1: Native Spirit Cubes Elemental Weapon Infusion
    CMD_SPIRIT_FIRE          = 284,
    CMD_SPIRIT_ICE           = 285,
    CMD_SPIRIT_WIND          = 286,
    CMD_SPIRIT_UNHOLY        = 287,
    CMD_SPIRIT_CLEAR         = 288,
    CMD_TAB_JOURNAL=290, J_TAB=300, J_ROW=310, J_SAVE=320, J_SHOW, J_NAME, J_DELETE, J_CLEAR, J_TRACK, J_HUD, J_RESET,
    J_CHAPTER=330, J_GUILD=340,
    CMD_BEAST_ATTACK=360,CMD_BEAST_GUARD,CMD_BEAST_CONFIRM,CMD_BEAST_CANCEL,
    CMD_LEGEND_PREVIEW=370,CMD_LEGEND_BUY,CMD_LEGEND_BACK
};

enum {
    PANEL_NONE      = 0,
    PANEL_STATUS    = 1,
    PANEL_QUESTS    = 2,
    PANEL_FORGE     = 3,
    PANEL_SETTINGS  = 4,
    PANEL_WORLDS    = 5,
    PANEL_STASH     = 6,
    PANEL_ADVENTURE = 7,
    PANEL_JOURNAL = 8
};

enum {
    WS_PER_PAGE  = 5,
    WS_ACT_NONE  = 0,
    WS_ACT_BACK  = 1,
    WS_ACT_ENTER = 2
};

// CWSDK 7.3 SoundEffect IDs & Buff IDs
enum {
    SFX_SLAM_GROUND    = 0x0C,
    SFX_SALVO          = 0x16,
    SFX_SHIELD_SLAM    = 0x19,
    SFX_LEVEL_UP       = 0x1D,
    SFX_SKILL_UP       = 0x1E,
    SFX_QUEST_COMPLETE = 0x1F,
    SFX_FIREBALL       = 0x29,
    SFX_WATER_SPLASH   = 0x2C,
    SFX_PICKUP         = 0x30,
    SFX_UPGRADE        = 0x32,
    SFX_SWIRL          = 0x33,
    SFX_EXPLOSION      = 0x54,
    SFX_WAR_ACTIVE     = 0x60, // sound_bulwark (impactful shield slam)
    SFX_RANGER_ACTIVE  = 0x33, // sound_swirl (wind burst)
    SFX_MAGE_ACTIVE    = 0x5F, // sound_manashield (arcane burst)
    SFX_ROGUE_ACTIVE   = 0x33, // sound_swirl (sharp shadow whoosh)
    BUFF_WAR_FRENZY    = 0x02,
    BUFF_CAMOUFLAGE    = 0x03,
    BUFF_INSTANT_FIRE  = 0x09,
    BUFF_INSTANT_SHOOT = 0x0A,
    BUFF_DODGE         = 0x0B,
    BUFF_SWIFTNESS     = 0x0C,
    BUFF_NINJUTSU      = 0x0D,
    BUFF_SHADOW_CLONE  = 0x0F,
    BUFF_ANCIENT_POWER = 0x21
};

// Town Blacksmith / Craftsman NPC ClassTypes (CWSDK Creature::ClassType)
enum {
    NPC_WEAPON_VENDOR = 129,
    NPC_ARMOR_VENDOR  = 130,
    NPC_SMITHY        = 133,
    NPC_CARPENTER     = 134,
    NPC_TAILOR        = 135
};

static int isSmithNpcClass(unsigned ct){
    return ct==NPC_SMITHY || ct==NPC_WEAPON_VENDOR || ct==NPC_ARMOR_VENDOR ||
           ct==NPC_CARPENTER || ct==NPC_TAILOR;
}
static const wchar_t *smithNpcTitle(unsigned ct){
    switch(ct){
        case NPC_SMITHY:        return L"ช่างตีเหล็ก";
        case NPC_WEAPON_VENDOR: return L"ช่างอาวุธ";
        case NPC_ARMOR_VENDOR:  return L"ช่างเกราะ";
        case NPC_CARPENTER:     return L"ช่างไม้";
        case NPC_TAILOR:        return L"ช่างตัดเสื้อ";
        default:                return L"โรงตีเหล็ก";
    }
}

static unsigned retouchLevelOnly(const BYTE *p){
    static char previous[48];
    static ULONGLONG refresh;
    static unsigned cachedLevel;
    char section[48];
    snprintf(section,sizeof section,"%.16s#%u",(const char*)(p+0x958),p[0x14c]);
    ULONGLONG now=GetTickCount64();
    if(strcmp(previous,section)){strcpy(previous,section);refresh=0;cachedLevel=0;}
    if(now>=refresh){
        refresh=now+1000;
        FILE *f=_wfsopen(progress,L"rb",_SH_DENYNO);
        if(f){
            char line[512],match[60];int inside=0;
            snprintf(match,sizeof match,"[%s]",section);
            unsigned level=1;
            while(fgets(line,sizeof line,f)){
                line[strcspn(line,"\r\n")]=0;
                if(line[0]=='['){if(inside)break;inside=!strcmp(line,match);continue;}
                if(inside && !strncmp(line,"Level=",6)){
                    char *end=NULL;unsigned long n=strtoul(line+6,&end,10);
                    if(!*end && n>=1 && n<=MAX_LEVEL)level=(unsigned)n;
                    break;
                }
            }
            if(!ferror(f))cachedLevel=level;
            fclose(f);
        }
    }
    return cachedLevel;
}

typedef struct {
    unsigned progress,target,tier;
} QuestSlot;

typedef struct {
    unsigned kills,elites,bosses,maxCombo,upgrades;
} HuntStats;

typedef struct {
    struct LegendView { unsigned token,gem,next,price,blocked,setReady; } legend;
    wchar_t weaponKey[48];
    unsigned rank,cracked;
    int present;
    int rarity;   // 0..6 (5=red, 6=rainbow)
    int isPlus;   // 0 or 1
    int step;     // 0..9 (9 = max Gold+)
    unsigned cost;
    unsigned spiritCount; // v4.3.0.0: 0..32 native Spirit Cubes on weapon
} ForgeItemInfo;

typedef struct {
    int castleBoss;
    int hasBoss;
    uint64_t bossId;
    float bossHP, bossMaxHP;
    unsigned bossFlags;
    int bossEnraged, bossDist, bossDir;
    char bossName[20];
    int hasMythic;
    uint64_t mythicId;
    float mythicHP, mythicMaxHP;
    int mythicDist, mythicDir;
} RadarState;

#define P34_TYPES_DEFINED
typedef struct {
    unsigned rarTier;
    unsigned rarCount;
    unsigned matGroup;
    unsigned matCount;
    unsigned temperTier;
    unsigned bonusH[7];
    unsigned rarPieces[7],matPieces[6],temperRank;
} SetBonusSummary;

typedef struct {
    unsigned advRank[6];
    unsigned travelOwnedMask;
    unsigned petLevel;
    unsigned petXp;
    unsigned petSpec;
    unsigned lanternTier;
    unsigned lanternOn;
    unsigned travelTplMask;
} Pillar4State;

typedef struct {
    void *player;
    unsigned cls,spec,race,isNight,nearSmith;
    unsigned level,base,extra,xp,award,bonusLevels;
    unsigned points[STAT_COUNT],skills[SKILL_COUNT];
    unsigned gems,combo,gained,lost,rare,elite;
    unsigned questsDone,questBanner;
    QuestSlot quests[QUEST_COUNT];
    unsigned npcOfferType,npcQuestCount,npcQuestsDone,npcOfferPending;
    unsigned npcQuestType[6],npcQuestStatus[6];
    wchar_t npcOfferTitle[48],npcQuestTitle[6][48];
    char npcWorldId[64];
    unsigned npcFindKind,npcFindClass;
    int npcFindDist,npcFindDir;
    HuntStats stats;
    ForgeItemInfo forge[FORGE_SLOTS];
    unsigned castle,castleLater;
    unsigned stones,wildQuest,jobProgress,jobDone,jobNext;
    RadarState radar;
    int inventoryX,inventoryY,inventorySynced; int hasRegion,regX,regY,hasHome,homeX,homeY,gold,comboQuestWaitReset,hasSavedSpec;
    int worldSeed,curBiome;
    unsigned zoneRing,lastGameSpec;
    float maxHP,power,magic;
    ULONGLONG until,lastDash,lastStamina,lastRegen,deathTime,levelUntil,questUntil,lastRegionSync,lastSmithScan,lastMobScan,lastNpcFindScan;
    ULONGLONG activeUntil,activeReadyAt,activeStartAt;
    ULONGLONG novaReadyAt,novaFxUntil;
    ULONGLONG zReadyAt,zFxUntil;
    unsigned skillRune;
    float skillFxR,skillFxG,skillFxB;
    ULONGLONG skillToastUntil;
    unsigned skillToastKind; // 1=ok, 2=info, 3=fail
    wchar_t skillToast[96];
    wchar_t key[80];
    Sprint sprint;
    SetBonusSummary setBonus;
    Pillar4State p4;
    unsigned recipeCount, stashCount;
    int hasPetActive;
    // v4.3.0.0 Phase 1: Equipped weapon Spirit Cubes summary
    unsigned spiritTotal, spiritFire, spiritIce, spiritWind, spiritUnholy;
} State;
static State state;

// Safe game-thread event queue (sounds + Thai chat + forge/active-skill/spec-sync requests)
typedef struct {
    wchar_t text[200];
    float r,g,b;
} ChatMsg;
static SRWLOCK eventLock=SRWLOCK_INIT;
static unsigned queuedSound;
static ChatMsg chatQueue[10];
static int chatHead,chatTail;
static volatile LONG pendingForgeSlot = -1;
static volatile LONG pendingActiveSkill = 0;
static volatile LONG pendingSkillZ = 0;
static volatile LONG pendingSpecSync = 0; // 1 -> spec 0, 2 -> spec 1
static volatile LONG pendingP3Cmd = 0;
static volatile LONG pendingP4Cmd = 0;
static volatile LONG pendingSpiritCmd = 0; // (slot<<8) | (1..4 elem, 9=clear)
static volatile LONG pendingOpenPanel = 0;

static void queueSound(unsigned sfx){
    AcquireSRWLockExclusive(&eventLock);
    if(!queuedSound || sfx==SFX_LEVEL_UP || sfx==SFX_QUEST_COMPLETE || sfx==SFX_UPGRADE)queuedSound=sfx;
    ReleaseSRWLockExclusive(&eventLock);
}
static void queueChat(const wchar_t *msg,float r,float g,float b){
    if(!msg||!*msg)return;
    AcquireSRWLockExclusive(&eventLock);
    int next=(chatTail+1)%10;
    if(next!=chatHead){
        wcsncpy(chatQueue[chatTail].text,msg,198);
        chatQueue[chatTail].text[198]=0;
        chatQueue[chatTail].r=r;chatQueue[chatTail].g=g;chatQueue[chatTail].b=b;
        chatTail=next;
    }
    ReleaseSRWLockExclusive(&eventLock);
}

typedef struct {
    union { wchar_t buf[8]; const wchar_t *ptr; } u;
    size_t size,res;
} MsvcWStr;

static volatile LONG g_nqSelfSfx;
static void *g_origPlaySfx;
static void flushGameEvents(BYTE *game){
    if(!g_isGameExe || !g_gameBase || !game)return;
    unsigned sfx=0;
    ChatMsg msgs[10];int count=0;
    AcquireSRWLockExclusive(&eventLock);
    sfx=queuedSound;queuedSound=0;
    while(chatHead!=chatTail && count<10){
        msgs[count++]=chatQueue[chatHead];
        chatHead=(chatHead+1)%10;
    }
    ReleaseSRWLockExclusive(&eventLock);

    if(sfx){
        typedef void (*PlaySfxFn)(void*,unsigned,void*,float,float,char);
        PlaySfxFn fn=g_origPlaySfx?(PlaySfxFn)g_origPlaySfx:(PlaySfxFn)(g_gameBase+0x0A0420);
        InterlockedExchange(&g_nqSelfSfx,1);
        __try { fn(game,sfx,game+0x1DC0,0.85f,1.0f,1); }
        __except(EXCEPTION_EXECUTE_HANDLER){}
        InterlockedExchange(&g_nqSelfSfx,0);
    }
    if(count>0){
        BYTE *chat=*(BYTE**)(game+0x118+0x280);
        if(chat){
            typedef void (*ChatPrintFn)(void*,MsvcWStr*,float*);
            ChatPrintFn fn=(ChatPrintFn)(g_gameBase+0x26BF10);
            for(int i=0;i<count;i++){
                wchar_t buf[208];
                size_t len=wcslen(msgs[i].text);
                if(len>198)len=198;
                wmemcpy(buf,msgs[i].text,len);
                if(len==0||buf[len-1]!=L'\n')buf[len++]=L'\n';
                buf[len]=0;
                MsvcWStr ws={0};ws.u.ptr=buf;ws.size=len;ws.res=207;
                float col[4]={msgs[i].r,msgs[i].g,msgs[i].b,1.0f};
                __try { fn(chat,&ws,col); }
                __except(EXCEPTION_EXECUTE_HANDLER){}
            }
        }
    }
}

// Native Cube World 3D Aura Buff injection (allocated via cubeworld.exe operator new at 0x392BAC)
typedef struct BuffListNode {
    struct BuffListNode *next,*prev;
    int type;
    float power;
    float timeRemaining;
    int f10,f14,f18;
} BuffListNode;
typedef struct {
    BuffListNode *head;
    size_t size;
} MsvcList;

static int nativeBuffListValid(const MsvcList *bl){
    if(!bl || (uintptr_t)bl->head<0x10000ULL || bl->size>64)return 0;
    BuffListNode *head=bl->head;
    if((uintptr_t)head->next<0x10000ULL || (uintptr_t)head->prev<0x10000ULL)return 0;
    if(head->prev->next!=head || head->next->prev!=head)return 0;
    if((bl->size==0)!=(head->next==head) || (bl->size==0)!=(head->prev==head))return 0;
    return 1;
}

static void reportBuffListInvalid(unsigned why){
    static volatile LONG logged;
    if(!InterlockedExchange(&logged,1))report("native buff list invalid",why);
}

static void addNativeBuff(BYTE *p,int buffType,float durationMs){
    if(!g_isGameExe || !g_gameBase || !p)return;
    if(!(durationMs>0.0f && durationMs<1e9f))return;
    typedef void* (*GameNewFn)(size_t);
    GameNewFn gameNew=(GameNewFn)(g_gameBase+0x392BAC);
    __try {
        MsvcList *bl=(MsvcList*)(p+0x980);
        if(!nativeBuffListValid(bl)){reportBuffListInvalid(1);return;}
        // Walk and validate links before refreshing or allocating
        BuffListNode *head=bl->head;
        BuffListNode *prev=head;
        BuffListNode *cur=head->next;
        size_t seen=0;
        for(;seen<=bl->size && cur!=head;seen++){
            if((uintptr_t)cur<0x10000ULL || cur->prev!=prev){reportBuffListInvalid(2);return;}
            if(cur->type==buffType){
                cur->timeRemaining=durationMs;
                return;
            }
            prev=cur;
            cur=cur->next;
        }
        if(cur!=head || seen!=bl->size){reportBuffListInvalid(3);return;}
        BuffListNode *node=(BuffListNode*)gameNew(sizeof(BuffListNode));
        if(!node)return;
        memset(node,0,sizeof *node);
        node->type=buffType;
        node->power=1.0f;
        node->timeRemaining=durationMs;
        BuffListNode *tail=head->prev;
        node->next=head;
        node->prev=tail;
        tail->next=node;
        head->prev=node;
        bl->size++;
    }__except(EXCEPTION_EXECUTE_HANDLER){reportBuffListInvalid(4);}
}

#define THAIRPG_NATIVE_BUFF_AVAILABLE 1
// Pulse a short-lived native buff (e.g. Sprint AuraSwiftness) without ever shortening
// an existing longer buff (such as Ranger Scout's Swiftness skill).
static void pulseNativeBuff(BYTE *p,int buffType,float durationMs){
    if(!g_isGameExe || !g_gameBase || !p)return;
    if(!(durationMs>0.0f && durationMs<1e9f))return;
    typedef void* (*GameNewFn)(size_t);
    GameNewFn gameNew=(GameNewFn)(g_gameBase+0x392BAC);
    __try {
        MsvcList *bl=(MsvcList*)(p+0x980);
        if(!nativeBuffListValid(bl)){reportBuffListInvalid(5);return;}
        BuffListNode *head=bl->head;
        BuffListNode *prev=head;
        BuffListNode *cur=head->next;
        size_t seen=0;
        for(;seen<=bl->size && cur!=head;seen++){
            if((uintptr_t)cur<0x10000ULL || cur->prev!=prev){reportBuffListInvalid(6);return;}
            if(cur->type==buffType){
                if(cur->timeRemaining<durationMs)cur->timeRemaining=durationMs;
                return;
            }
            prev=cur;
            cur=cur->next;
        }
        if(cur!=head || seen!=bl->size){reportBuffListInvalid(7);return;}
        BuffListNode *node=(BuffListNode*)gameNew(sizeof(BuffListNode));
        if(!node)return;
        memset(node,0,sizeof *node);
        node->type=buffType;
        node->power=1.0f;
        node->timeRemaining=durationMs;
        BuffListNode *tail=head->prev;
        node->next=head;
        node->prev=tail;
        tail->next=node;
        head->prev=node;
        bl->size++;
    }__except(EXCEPTION_EXECUTE_HANDLER){reportBuffListInvalid(8);}
}
