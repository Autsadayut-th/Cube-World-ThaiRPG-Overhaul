#define _CRT_RAND_S
#include <stdlib.h>
// Cube World 1.0.0-1 — ThaiRPG Overhaul v3.9 (North-Up Minimap, Bottom-Center HUD, Package B RPG, Opt-In WorldGen, Hot-Swap)
// Features: RegionUnlock + 8 Real Races + 8 Real Synced Class Specializations (+0x14D) +
//           Real HP Regen + Bulk/Auto Point Allocation + Class Active Skill (Native 3D Aura) +
//           Town Blacksmith NPC Forge (U) + Quest & Boss Board (L) + Pet Scaling +
//           Hunting Stats & Fair Chat Commands (/stats, /quests, /zone, /help) + Mouse 3/4/5 Binds
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <share.h>
#include <wchar.h>
#include <string.h>
#include "PixelIcons.h"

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
    if(f){fprintf(f,"ThaiRPG 3.9 | %s = %u\n",event,value);fclose(f);}
}
static void reportHex(const char *event,uint64_t value){
    if(!diagnostic[0])return;
    FILE *f=_wfopen(diagnostic,L"ab");
    if(f){fprintf(f,"ThaiRPG 3.9 | %s = 0x%llX\n",event,(unsigned long long)value);fclose(f);}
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
    ACTIVE_UNLOCK_LEVEL = 10,
    ACTIVE_DURATION_MS  = 8000,
    ACTIVE_COOLDOWN_MS  = 45000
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
    CMD_FORGE_BASE   = 70, // 70..78 -> forge slots 0..8
    CMD_TAB_SETTINGS = 80,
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
    CMD_WS_CREATE_CONFIRM    = 235
};

enum {
    PANEL_NONE     = 0,
    PANEL_STATUS   = 1,
    PANEL_QUESTS   = 2,
    PANEL_FORGE    = 3,
    PANEL_SETTINGS = 4,
    PANEL_WORLDS   = 5
};

enum {
    WS_PER_PAGE  = 5,
    WS_ACT_NONE  = 0,
    WS_ACT_BACK  = 1,
    WS_ACT_ENTER = 2
};

// CWSDK 7.3 SoundEffect IDs & Buff IDs
enum {
    SFX_LEVEL_UP       = 0x1D,
    SFX_SKILL_UP       = 0x1E,
    SFX_QUEST_COMPLETE = 0x1F,
    SFX_PICKUP         = 0x30,
    SFX_UPGRADE        = 0x32,
    SFX_WAR_ACTIVE     = 0x60, // sound_bulwark (impactful shield slam)
    SFX_RANGER_ACTIVE  = 0x33, // sound_swirl (wind burst)
    SFX_MAGE_ACTIVE    = 0x5F, // sound_manashield (arcane burst)
    SFX_ROGUE_ACTIVE   = 0x33, // sound_swirl (sharp shadow whoosh)
    BUFF_WAR_FRENZY    = 0x02,
    BUFF_INSTANT_SHOOT = 0x0A,
    BUFF_SWIFTNESS     = 0x0C,
    BUFF_NINJUTSU      = 0x0D,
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
    int present;
    int rarity;   // 0..6 (5=red, 6=rainbow)
    int isPlus;   // 0 or 1
    int step;     // 0..9 (9 = max Gold+)
    unsigned cost;
} ForgeItemInfo;

typedef struct {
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
    RadarState radar;
    int inventoryX,inventoryY,inventorySynced; int hasRegion,regX,regY,hasHome,homeX,homeY,gold,comboQuestWaitReset,hasSavedSpec;
    int worldSeed,curBiome;
    unsigned zoneRing,lastGameSpec;
    float maxHP,power,magic;
    ULONGLONG until,lastDash,lastStamina,lastRegen,deathTime,levelUntil,questUntil,lastRegionSync,lastSmithScan,lastMobScan,lastNpcFindScan;
    ULONGLONG activeUntil,activeReadyAt,activeStartAt;
    ULONGLONG novaReadyAt,novaFxUntil;
    ULONGLONG skillToastUntil;
    unsigned skillToastKind; // 1=ok, 2=info, 3=fail
    wchar_t skillToast[96];
    wchar_t key[80];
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
static volatile LONG pendingSpecSync = 0; // 1 -> spec 0, 2 -> spec 1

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

static void addNativeBuff(BYTE *p,int buffType,float durationMs){
    if(!g_isGameExe || !g_gameBase || !p)return;
    typedef void* (*GameNewFn)(size_t);
    GameNewFn gameNew=(GameNewFn)(g_gameBase+0x392BAC);
    __try {
        MsvcList *bl=(MsvcList*)(p+0x980);
        if(!bl->head || bl->size>64 || !bl->head->prev)return;
        // Refresh existing buff if already present
        BuffListNode *cur=bl->head->next;
        for(size_t i=0;i<bl->size && cur && cur!=bl->head;i++,cur=cur->next){
            if(cur->type==buffType){
                cur->timeRemaining=durationMs;
                return;
            }
        }
        BuffListNode *node=(BuffListNode*)gameNew(sizeof(BuffListNode));
        if(!node)return;
        memset(node,0,sizeof *node);
        node->type=buffType;
        node->power=1.0f;
        node->timeRemaining=durationMs;
        BuffListNode *tail=bl->head->prev;
        node->next=bl->head;
        node->prev=tail;
        tail->next=node;
        bl->head->prev=node;
        bl->size++;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

// ============================================================
// Stats, 8 Playable Races, Class Passives & Active Skills
// ============================================================
static const wchar_t *statNames[STAT_COUNT]={
    L"พลังชีวิต",L"พลังโจมตี",L"พลังเวท",L"เกราะ",L"ต้านทาน",L"ฟื้นเลือด",L"ฟื้นมานา"
};
static const unsigned statPerPoint[STAT_COUNT]={4,4,4,4,4,5,5};

static float statFlatBonus(int statIdx,unsigned pts){
    if(!pts)return 0.0f;
    switch(statIdx){
        case 0: return 5.0f*(float)pts; // +5 MaxHP per point
        case 1: return 0.6f*(float)pts; // +0.6 Attack per point
        case 2: return 0.6f*(float)pts; // +0.6 Spell per point
        case 3: return 0.3f*(float)pts; // +0.3 Armor per point
        case 4: return 0.3f*(float)pts; // +0.3 Resist per point
        default:return 0.0f;
    }
}

static unsigned available(const State *s){
    unsigned total=0;
    for(int i=0;i<STAT_COUNT;i++)total+=s->points[i];
    return s->level>total ? s->level-1-total : 0;
}
static unsigned effective(unsigned rank){
    // Full 100 eff/rank through rank 20, then gentle diminishing returns up to rank 100
    if(rank<=20)return rank*100;
    unsigned x=min(rank,(unsigned)SKILL_CAP)-20;
    return 2000+3000*x/(x+120);
}
static float skillLeechCapFrac(unsigned leechRank){
    if(leechRank>=20u)return 0.12f;
    if(leechRank>=10u)return 0.10f;
    if(leechRank>=5u) return 0.08f;
    return 0.06f;
}
static float critMilestoneStamina(unsigned critRank){
    if(critRank>=20u)return 0.06f;
    if(critRank>=10u)return 0.04f;
    if(critRank>=5u) return 0.02f;
    return 0.0f;
}
static unsigned activeSkillDurationMs(unsigned masteryRank){
    unsigned steps=min(masteryRank/5u,4u);
    return (unsigned)ACTIVE_DURATION_MS+steps*1000u; // 8s..12s
}
static unsigned activeSkillCooldownMs(unsigned masteryRank){
    unsigned steps=min(masteryRank/5u,5u);
    unsigned cd=(unsigned)ACTIVE_COOLDOWN_MS-steps*4000u; // 45s..25s
    return cd<25000u?25000u:cd;
}
static unsigned skillBudget(const State *s){return s->level?min((unsigned)(SKILL_COUNT*SKILL_CAP),s->level-1):0;}
static unsigned skillUsed(const State *s){
    unsigned total=0;
    for(int i=0;i<SKILL_COUNT;i++)total+=s->skills[i];
    return total;
}
static int validSkills(const State *s){
    const unsigned *a=s->skills;
    for(int i=0;i<SKILL_COUNT;i++)if(a[i]>SKILL_CAP)return 0;
    return (!a[1]||a[0]) && (!a[3]||a[2]) && skillUsed(s)<=skillBudget(s);
}

static unsigned decodePlayableRace(unsigned rawRace){
    if(rawRace<=15)return rawRace/2; // 0..7
    return RACE_UNKNOWN;
}

// 8 Real Playable Race passives (hundredths of a percent)
// statIndex: 0=HP, 1=Attack, 2=Spell, 3=Armor, 4=Resist, 5=Crit(pts), 6=Haste, 7=Regen, 8=ManaGen
static unsigned raceStatHundredths(unsigned race,unsigned isNight,int statIndex){
    switch(race){
        case RACE_ELF:
            if(statIndex==6)return 600; // +6% Haste
            if(statIndex==5)return 200; // +2% Crit
            break;
        case RACE_HUMAN:
            if(statIndex<=4)return 300; // +3% balanced all core stats (+ +10% EXP in awardKill)
            break;
        case RACE_GOBLIN:
            if(statIndex==6)return 500; // +5% Haste (+ +15% Gold/Sell in economy)
            break;
        case RACE_LIZARDMAN:
            if(statIndex==3||statIndex==4)return 600; // +6% Armor & Resist
            break;
        case RACE_DWARF:
            if(statIndex==0)return 800; // +8% HP
            if(statIndex==3)return 600; // +6% Armor
            break;
        case RACE_ORC:
            if(statIndex==1)return 800; // +8% Attack
            if(statIndex==7)return 500; // +5% Regen
            break;
        case RACE_FROGMAN:
            if(statIndex==2)return 600;  // +6% Spell
            if(statIndex==8)return 1000; // +10% ManaGen
            break;
        case RACE_UNDEAD:
            if(isNight && (statIndex==1||statIndex==2))return 1000; // +10% Atk/Spell at night (+ leech)
            break;
    }
    return 0;
}

static const wchar_t *raceLabel(unsigned race){
    static const wchar_t *names[9]={
        L"เอลฟ์",L"มนุษย์",L"ก็อบลิน",L"มนุษย์กิ้งก่า",
        L"คนแคระ",L"ออร์ค",L"มนุษย์กบ",L"อันเดด",L"นักผจญภัย"
    };
    return names[race<=RACE_UNKNOWN?race:RACE_UNKNOWN];
}
static const wchar_t *raceDesc(unsigned race){
    static const wchar_t *desc[9]={
        L"เร็ว +6% • คริ +2%",
        L"EXP +10% • สมดุล +3%",
        L"ทอง/ขาย +15% • เร็ว +5%",
        L"เกราะ +6% • ต้านทาน +6%",
        L"เลือด +8% • เกราะ +6%",
        L"โจมตี +8% • ฟื้นเลือด +5%",
        L"เวท +6% • ฟื้นมานา +10%",
        L"ดูดเลือดคอมโบ • กลางคืน +10%",
        L"สมดุล"
    };
    return desc[race<=RACE_UNKNOWN?race:RACE_UNKNOWN];
}
static COLORREF raceColor(unsigned race){
    static const COLORREF cols[9]={
        RGB(130,248,176),RGB(246,220,130),RGB(168,244,108),RGB(110,222,255),
        RGB(255,188,108),RGB(255,132,102),RGB(118,214,255),RGB(238,128,162),RGB(200,220,235)
    };
    return cols[race<=RACE_UNKNOWN?race:RACE_UNKNOWN];
}

// Active Class Ultimate Skill (unlocked at Level 10, 8s duration, 45s cooldown)
static const wchar_t *activeSkillName(unsigned cls){
    switch(cls){
        case CLS_WARRIOR: return L"โทสะไททัน";
        case CLS_RANGER:  return L"พายุสายลม";
        case CLS_MAGE:    return L"กระแสอาร์เคน";
        case CLS_ROGUE:   return L"เงาสังหาร";
        default:          return L"ปลุกพลัง";
    }
}
static int vanillaUltAbility(unsigned cls,unsigned spec){
    unsigned s=spec?1u:0u;
    if(cls==CLS_WARRIOR)return s?0x95:0x94;
    if(cls==CLS_RANGER)return s?0x8E:0x8F;
    if(cls==CLS_MAGE)return s?0x90:0x2F;
    if(cls==CLS_ROGUE)return s?0x8D:0x6D;
    return 0;
}
static const wchar_t *vanillaUltName(unsigned cls,unsigned spec){
    unsigned s=spec?1u:0u;
    switch(cls){
        case CLS_WARRIOR: return s?L"เสียงคำรามผู้กล้า":L"หมัดศิลา";
        case CLS_RANGER:  return s?L"กับดักทรายดูด":L"นักยิงเงา";
        case CLS_MAGE:    return s?L"ฟองน้ำ":L"กระสุนไฟ";
        case CLS_ROGUE:   return s?L"วิชานินจา":L"พรางตัว";
        default:          return L"สกิลอัลติ";
    }
}
static float skillCooldownMs(BYTE *p,int ability){
    if(!p||ability<=0)return 0.0f;
    float left=0.0f;
    __try{
        BYTE *head=*(BYTE**)(p+0xB78);
        if(!head)return 0.0f;
        BYTE *node=*(BYTE**)(head+8);
        BYTE *best=head;
        int hops=0;
        while(node && hops++<64 && node[0x19]==0){
            int key=*(int*)(node+0x1C);
            if(key>=ability){best=node;node=*(BYTE**)node;}
            else node=*(BYTE**)(node+0x10);
        }
        if(best!=head && ability>=*(int*)(best+0x1C) && *(int*)(best+0x1C)==ability)
            left=*(float*)(best+0x20);
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0.0f;}
    return left>0.0f?left:0.0f;
}
static void showSkillToast(State *s,const wchar_t *msg,unsigned kind,float r,float g,float b){
    if(!s||!msg||!*msg)return;
    wcsncpy(s->skillToast,msg,95);
    s->skillToast[95]=0;
    s->skillToastUntil=GetTickCount64()+2800;
    s->skillToastKind=kind?kind:1;
    queueChat(msg,r,g,b);
}
static unsigned activeSkillStatHundredths(unsigned cls,int activeNow,int statIndex){
    if(!activeNow)return 0;
    switch(cls){
        case CLS_WARRIOR:
            if(statIndex==3)return 4500; // +45% Armor
            if(statIndex==1)return 2500; // +25% Attack
            break;
        case CLS_RANGER:
            if(statIndex==6)return 3500; // +35% Haste
            if(statIndex==5)return 1500; // +15% Crit
            break;
        case CLS_MAGE:
            if(statIndex==2)return 3500; // +35% Spell
            if(statIndex==8)return 6000; // +60% ManaGen
            break;
        case CLS_ROGUE:
            if(statIndex==1)return 3000; // +30% Attack
            if(statIndex==5)return 2000; // +20% Crit
            break;
    }
    return 0;
}

static unsigned classStatHundredths(unsigned cls,unsigned masteryRank,int statIndex){
    unsigned eff=effective(masteryRank);
    switch(cls){
        case CLS_WARRIOR:
            if(statIndex==0)return 800 + (eff*15)/10;
            if(statIndex==3)return 800 + eff*2;
            if(statIndex==7)return eff*2;
            break;
        case CLS_RANGER:
            if(statIndex==6)return 800 + eff*2;
            if(statIndex==5)return 300 + eff;
            break;
        case CLS_MAGE:
            if(statIndex==2)return 800 + (eff*15)/10;
            if(statIndex==8)return 1000 + eff*3;
            if(statIndex==4)return eff*2;
            break;
        case CLS_ROGUE:
            if(statIndex==1)return 800 + (eff*15)/10;
            if(statIndex==5)return 400 + eff;
            break;
    }
    return 0;
}
static const wchar_t *classLabel(unsigned cls){
    switch(cls){
        case CLS_WARRIOR: return L"นักรบ";
        case CLS_RANGER:  return L"นักธนู";
        case CLS_MAGE:    return L"นักเวท";
        case CLS_ROGUE:   return L"โจร";
        default:          return L"นักผจญภัย";
    }
}
static const wchar_t *classPassiveDesc(unsigned cls){
    switch(cls){
        case CLS_WARRIOR: return L"+8% เลือด/เกราะ";
        case CLS_RANGER:  return L"+8% เร็ว / +3% คริ";
        case CLS_MAGE:    return L"+8% เวท / +10% มานา";
        case CLS_ROGUE:   return L"+8% โจมตี / +4% คริ";
        default:          return L"สมดุล";
    }
}
static const wchar_t *masteryTitle(unsigned cls){
    switch(cls){
        case CLS_WARRIOR: return L"กายาเหล็ก";
        case CLS_RANGER:  return L"สายตาเหยี่ยว";
        case CLS_MAGE:    return L"กระแสมานา";
        case CLS_ROGUE:   return L"คมมีดเงา";
        default:          return L"ชำนาญอาชีพ";
    }
}
static COLORREF classAccent(unsigned cls){
    switch(cls){
        case CLS_WARRIOR: return RGB(255,156,92);
        case CLS_RANGER:  return RGB(122,245,152);
        case CLS_MAGE:    return RGB(114,218,255);
        case CLS_ROGUE:   return RGB(214,154,255);
        default:          return RGB(255,212,76);
    }
}

// ============================================================
// 8 Balanced Class Specializations (2 per class, 2 bonuses each)
// ============================================================
static const wchar_t *specTitle(unsigned cls,unsigned spec){
    unsigned s=spec?1u:0u;
    switch(cls){
        case CLS_WARRIOR: return s?L"การ์เดียน":L"เบอร์เซิร์กเกอร์";
        case CLS_RANGER:  return s?L"สเกาท์":L"สไนเปอร์";
        case CLS_MAGE:    return s?L"วารี":L"อัคคี";
        case CLS_ROGUE:   return s?L"นินจา":L"แอสซาซิน";
        default:          return s?L"สายป้องกัน":L"สายโจมตี";
    }
}
static const wchar_t *specSubDesc(unsigned cls,unsigned spec){
    unsigned s=spec?1u:0u;
    switch(cls){
        case CLS_WARRIOR: return s?L"พลังชีวิต +10% • เกราะ +10%":L"โจมตี +8% • เร็ว +8%";
        case CLS_RANGER:  return s?L"เร็ว +10% • ฟื้นมานา +12%":L"โจมตี +8% • คริ +5%";
        case CLS_MAGE:    return s?L"ฟื้นเลือด +12% • ฟื้นมานา +12%":L"พลังเวท +8% • คริ +5%";
        case CLS_ROGUE:   return s?L"เร็ว +10% • เกราะ +8%":L"คริ +5% • ดูดเลือด +4%";
        default:          return s?L"พลังชีวิต +8% • เกราะ +8%":L"โจมตี +6% • เร็ว +6%";
    }
}
static const wchar_t *specLongDesc(unsigned cls,unsigned spec){
    unsigned s=spec?1u:0u;
    switch(cls){
        case CLS_WARRIOR: return s?L"สายแทงค์ยืนชนบอส เพิ่มพลังชีวิตสูงสุดและเกราะป้องกันกายภาพอย่างมาก":
                                   L"สายคลั่งบุกทะลวง เพิ่มทั้งพลังโจมตีและความเร็วโจมตีต่อเนื่อง";
        case CLS_RANGER:  return s?L"สายสเกาท์เคลื่อนที่ไว เร่งความเร็วโจมตีและฟื้นมานาเพื่อใช้ท่าพิเศษรัวๆ":
                                   L"สายซุ่มยิงแม่นยำ เพิ่มพลังโจมตีและโอกาสติดคริติคอลสูง";
        case CLS_MAGE:    return s?L"สายวารีสนับสนุน เร่งฟื้นฟูเลือดและมานาให้ยืนร่ายเวทได้ไม่สะดุด":
                                   L"สายอัคคีทำลายล้าง เพิ่มพลังเวทมนตร์และโอกาสเวทติดคริติคอล";
        case CLS_ROGUE:   return s?L"สายนินจาพริ้วไหว เร่งความเร็วโจมตีพร้อมเพิ่มเกราะป้องกันตัว":
                                   L"สายแอสซาซินลอบสังหาร เพิ่มโอกาสคริติคอลและดูดเลือดเมื่อคอมโบ";
        default:          return s?L"สายเน้นความอึดและการป้องกัน":L"สายเน้นความเสียหายและความคล่องตัว";
    }
}
static unsigned specStatHundredths(unsigned cls,unsigned spec,int statIndex){
    unsigned s=spec?1u:0u;
    switch(cls){
        case CLS_WARRIOR:
            if(!s){ if(statIndex==1)return 800; if(statIndex==6)return 800; }
            else  { if(statIndex==0)return 1000; if(statIndex==3)return 1000; }
            break;
        case CLS_RANGER:
            if(!s){ if(statIndex==1)return 800; if(statIndex==5)return 500; }
            else  { if(statIndex==6)return 1000; if(statIndex==8)return 1200; }
            break;
        case CLS_MAGE:
            if(!s){ if(statIndex==2)return 800; if(statIndex==5)return 500; }
            else  { if(statIndex==7)return 1200; if(statIndex==8)return 1200; }
            break;
        case CLS_ROGUE:
            if(!s){ if(statIndex==5)return 500; } // +4% combo leech applied in playerTick
            else  { if(statIndex==6)return 1000; if(statIndex==3)return 800; }
            break;
        default:
            if(!s){ if(statIndex==1)return 600; if(statIndex==6)return 600; }
            else  { if(statIndex==0)return 800; if(statIndex==3)return 800; }
            break;
    }
    return 0;
}
static void specAutoWeights(unsigned cls,unsigned spec,unsigned w[STAT_COUNT]){
    // 0:HP, 1:Atk, 2:Spell, 3:Armor, 4:Resist, 5:Regen, 6:ManaGen
    static const unsigned tbl[5][2][STAT_COUNT]={
        {{2,3,0,2,1,1,1},{3,2,0,3,1,1,0}}, // Default
        {{2,4,0,1,1,2,0},{4,2,0,3,1,2,0}}, // Warrior: Berserker / Guardian
        {{2,4,0,1,1,1,1},{2,3,0,1,1,1,3}}, // Ranger:  Sniper / Scout
        {{2,0,4,1,1,1,2},{3,0,3,1,2,3,3}}, // Mage:    Fire / Water
        {{2,4,0,1,1,1,1},{3,3,0,3,1,1,0}}  // Rogue:   Assassin / Ninja
    };
    unsigned c=(cls>=1 && cls<=4)?cls:0u;
    unsigned s=spec?1u:0u;
    memcpy(w,tbl[c][s],STAT_COUNT*sizeof(unsigned));
}

// ============================================================
// Town Blacksmith Forge (Equipment Slots 1..9)
// ============================================================
static const wchar_t *forgeSlotNames[FORGE_SLOTS]={
    L"สร้อยคอ",L"เกราะอก",L"รองเท้า",L"ถุงมือ",L"เกราะไหล่",
    L"อาวุธซ้าย",L"อาวุธขวา",L"แหวนซ้าย",L"แหวนขวา"
};
static const int forgeSlotIcons[FORGE_SLOTS]={
    IC_NECK,IC_CHEST,IC_BOOTS,IC_GLOVES,IC_SHOULD,IC_SWORD,IC_SWORD,IC_RING,IC_RING
};
static const unsigned forgeStepCosts[13]={150,350,600,1000,1600,2500,3800,5500,8000,12000,18000,26000,36000};
static const wchar_t *rarityNames[7]={L"ทั่วไป",L"หายาก",L"ยอดเยี่ยม",L"ตำนาน",L"ศักดิ์สิทธิ์",L"สีแดง",L"สีรุ้ง"};
static const COLORREF rarityColors[7]={
    RGB(232,238,244),RGB(112,240,128),RGB(96,196,255),RGB(204,132,255),RGB(255,214,74),RGB(232,64,64),RGB(255,120,220)
};

static int itemIsPlus(int rarity,unsigned modifier){
    if(rarity<0)return 0;
    return (modifier % ((unsigned)(rarity+1)*10u))==0;
}
static void refreshForgeSnapshot(State *s,BYTE *p){
    memset(s->forge,0,sizeof s->forge);
    if(!p)return;
    __try {
        for(int i=0;i<FORGE_SLOTS;i++){
            BYTE *it=p+0x278+(i+1)*0xA0;
            if(it[0]==0)continue;
            int rar=(int)(signed char)it[0x14];
            if(rar<0)rar=0;
            if(rar>6)rar=6;
            unsigned modVal=*(unsigned*)(it+0x08);
            int plus=itemIsPlus(rar,modVal);
            int step=rar*2+plus;
            if(step>13)step=13;
            s->forge[i].present=1;
            s->forge[i].rarity=rar;
            s->forge[i].isPlus=plus;
            s->forge[i].step=step;
            s->forge[i].cost=(step<13)?forgeStepCosts[step]:0;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void saveStats(const State *s){
    wchar_t buf[128];
    swprintf(buf,128,L"%u,%u,%u,%u,%u",
        s->stats.kills,s->stats.elites,s->stats.bosses,s->stats.maxCombo,s->stats.upgrades);
    WritePrivateProfileStringW(s->key,L"stats",buf,file);
}
static void loadStats(State *s){
    memset(&s->stats,0,sizeof s->stats);
    wchar_t buf[128]={0};
    GetPrivateProfileStringW(s->key,L"stats",L"",buf,128,file);
    swscanf(buf,L"%u,%u,%u,%u,%u",
        &s->stats.kills,&s->stats.elites,&s->stats.bosses,&s->stats.maxCombo,&s->stats.upgrades);
}

static int executeForgeUpgrade(State *s,BYTE *p,int slotIdx){
    if(!p || slotIdx<0 || slotIdx>=FORGE_SLOTS)return 0;
    if(!s->nearSmith){
        queueChat(L"[โรงตีเหล็ก] กรุณายืนใกล้ช่างตีเหล็ก / ร้านอาวุธ / ร้านเกราะในเมืองเพื่อตีบวก!",1.0f,0.55f,0.55f);
        return 0;
    }
    refreshForgeSnapshot(s,p);
    ForgeItemInfo fi=s->forge[slotIdx];
    if(!fi.present){
        queueChat(L"[โรงตีเหล็ก] ไม่มีอุปกรณ์สวมใส่อยู่ในช่องนี้",1.0f,0.75f,0.45f);
        return 0;
    }
    if(fi.step>=13){
        queueChat(L"[โรงตีเหล็ก] อุปกรณ์ชิ้นนี้อยู่ระดับสูงสุด (สีรุ้ง+) แล้ว!",1.0f,0.88f,0.35f);
        return 0;
    }
    int curGold=0;
    __try { curGold=*(int*)(p+0xAAC); } __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    if(curGold<(int)fi.cost){
        wchar_t msg[160];
        swprintf(msg,160,L"[โรงตีเหล็ก] ทองไม่พอ! ต้องการ %u ทอง (คุณมี %d ทอง)",fi.cost,curGold);
        queueChat(msg,1.0f,0.52f,0.52f);
        return 0;
    }
    __try {
        BYTE *it=p+0x278+(slotIdx+1)*0xA0;
        unsigned *modPtr=(unsigned*)(it+0x08);
        signed char *rarPtr=(signed char*)(it+0x14);
        int rar=*rarPtr;
        if(rar<0)rar=0;
        if(itemIsPlus(rar,*modPtr)){
            if(rar<6){
                rar++;
                *rarPtr=(signed char)rar;
                if(itemIsPlus(rar,*modPtr)){
                    if(*modPtr==UINT32_MAX)*modPtr=1u;
                    else (*modPtr)++;
                }
            }
        }else{
            unsigned div=(unsigned)(rar+1)*10u;
            unsigned rem=(*modPtr)%div;
            if(rem){
                unsigned add=div-rem;
                if(*modPtr>UINT32_MAX-add)*modPtr-=rem;
                else *modPtr+=add;
            }
        }
        *(int*)(p+0xAAC)=curGold-(int)fi.cost;
        s->gold=curGold-(int)fi.cost;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}

    s->stats.upgrades++;
    saveStats(s);
    refreshForgeSnapshot(s,p);
    queueSound(SFX_UPGRADE);
    ForgeItemInfo after=s->forge[slotIdx];
    wchar_t msg[180];
    swprintf(msg,180,L"[โรงตีเหล็ก] ตีบวก %ls สำเร็จ! → ระดับ %ls%ls (-%u ทอง)",
             forgeSlotNames[slotIdx],rarityNames[after.rarity],after.isPlus?L"+":L"",fi.cost);
    queueChat(msg,1.0f,0.88f,0.35f);
    report("forge upgraded slot",slotIdx);
    return 1;
}

// ============================================================
// Quest & Boss Bounty System
// ============================================================
static unsigned questTargetFor(int slot,unsigned tier){
    if(slot==0)return min(30u, 8u + tier*2u);
    if(slot==1)return min(8u,  2u + tier/2u);
    if(slot==2)return min(5u,  1u + tier/3u);
    return min(40u, 12u + tier*3u);
}
static unsigned questExpReward(int slot,unsigned tier,unsigned mult){
    static const unsigned base[QUEST_COUNT]={120,260,500,160};
    static const unsigned step[QUEST_COUNT]={40,70,120,45};
    unsigned t=min(tier,25u);
    return (base[slot]+t*step[slot])*mult;
}
static unsigned questGoldReward(int slot,unsigned tier){
    static const unsigned base[QUEST_COUNT]={60,150,300,90};
    static const unsigned step[QUEST_COUNT]={25,45,80,30};
    unsigned t=min(tier,25u);
    return base[slot]+t*step[slot];
}
static const wchar_t *questTitle(int slot){
    static const wchar_t *t[QUEST_COUNT]={L"นักล่ามอนสเตอร์",L"ล่าศัตรู Elite",L"ผู้พิชิตบอส",L"จ้าวแห่งคอมโบ"};
    return t[slot&3];
}
static void initDefaultQuests(State *s){
    for(int i=0;i<QUEST_COUNT;i++){
        s->quests[i].progress=0;s->quests[i].tier=0;s->quests[i].target=questTargetFor(i,0);
    }
    s->questsDone=0;
}
static void saveQuests(const State *s){
    wchar_t buf[192];
    const QuestSlot *q=s->quests;
    swprintf(buf,192,L"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",
        q[0].progress,q[0].target,q[0].tier,
        q[1].progress,q[1].target,q[1].tier,
        q[2].progress,q[2].target,q[2].tier,
        q[3].progress,q[3].target,q[3].tier,
        s->questsDone);
    WritePrivateProfileStringW(s->key,L"quests",buf,file);
}
static void loadQuests(State *s){
    initDefaultQuests(s);
    wchar_t buf[192]={0};
    GetPrivateProfileStringW(s->key,L"quests",L"",buf,192,file);
    QuestSlot *q=s->quests;unsigned done=0;
    int got=swscanf(buf,L"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",
        &q[0].progress,&q[0].target,&q[0].tier,
        &q[1].progress,&q[1].target,&q[1].tier,
        &q[2].progress,&q[2].target,&q[2].tier,
        &q[3].progress,&q[3].target,&q[3].tier,&done);
    if(got<12){initDefaultQuests(s);return;}
    s->questsDone=(got>=13)?done:0;
    for(int i=0;i<QUEST_COUNT;i++){
        if(q[i].tier>500)q[i].tier=500;
        if(!q[i].target||q[i].target>100)q[i].target=questTargetFor(i,q[i].tier);
        if(q[i].progress>=q[i].target)q[i].progress=q[i].target-1;
    }
}

static void load(State *s){
    wchar_t buf[128]={0};
    GetPrivateProfileStringW(s->key,L"points",L"",buf,128,file);
    unsigned *a=s->points;
    if(swscanf(buf,L"%u,%u,%u,%u,%u",a,a+1,a+2,a+3,a+4)!=5)memset(a,0,5*sizeof(unsigned));
    unsigned *k=s->skills;
    if(swscanf(buf,L"%*u,%*u,%*u,%*u,%*u,%u,%u,%u,%u",k,k+1,k+2,k+3)!=4)
        memset(k,0,4*sizeof(unsigned));
    wchar_t ext[64]={0};
    GetPrivateProfileStringW(s->key,L"v24",L"",ext,64,file);
    unsigned p5=0,p6=0,s4=0;
    int got=swscanf(ext,L"%u,%u,%u",&p5,&p6,&s4);
    a[5]=(got>=1)?p5:0;
    a[6]=(got>=2)?p6:0;
    k[4]=(got>=3)?s4:0;
    if(!validSkills(s))memset(k,0,sizeof s->skills);
    unsigned sum=0;
    for(int j=0;j<STAT_COUNT;j++){
        if(a[j]>=s->level || (sum+=a[j])>=s->level){memset(a,0,sizeof s->points);break;}
    }
    wchar_t spBuf[16]={0};
    GetPrivateProfileStringW(s->key,L"spec",L"",spBuf,16,file);
    if(spBuf[0]){
        s->spec=(spBuf[0]==L'1')?1u:0u;
        s->hasSavedSpec=1;
    }else{
        s->hasSavedSpec=0;
    }
    loadQuests(s);
    loadStats(s);
}

static unsigned needed(unsigned level){return 100 + 20*(level>1?level-1:0);}
static void readXP(State *s){
    wchar_t buf[64]={0};
    unsigned extra=0,xp=0,gems=0;
    GetPrivateProfileStringW(s->key,L"combatV1",L"",buf,64,file);
    if(swscanf(buf,L"%u,%u,%u",&extra,&xp,&gems)>=2){
        if(extra>MAX_LEVEL-1)extra=MAX_LEVEL-1;
        s->extra=extra;s->gems=min(gems,25u);
        s->level=min((unsigned)MAX_LEVEL,s->base+extra);
        s->xp=(s->level>=MAX_LEVEL)?0u:min(xp,needed(s->level)-1);
    }
}

enum { PLAYER=0, HOSTILE=1, PASSIVE=2, NPC=3, NPC_INTERACT=4, PET=6, NAMED_BOSS=1u<<9, MINI_BOSS=1u<<17, BOSS=1u<<18 };
static int isTownNpcClass(unsigned ct){
    return ct>=128 && ct<=161;
}
static unsigned npcFindKindFrom(unsigned kind, unsigned ct){
    if(kind!=NPC && kind!=NPC_INTERACT) return 0;
    if(isTownNpcClass(ct)) return 2;
    return 1;
}
static const wchar_t *townNpcTitle(unsigned ct){
    switch(ct){
        case 128: return L"พ่อค้า";
        case 129: return L"ช่างอาวุธ";
        case 130: return L"ช่างเกราะ";
        case 131: return L"นักวิเคราะห์";
        case 132: return L"โรงแรม";
        case 133: return L"ช่างตีเหล็ก";
        case 134: return L"ช่างไม้";
        case 135: return L"ช่างตัดเสื้อ";
        case 136: return L"นักโบราณคดี";
        case 154: return L"จุดบิน";
        case 155: return L"กิลด์";
        case 156: return L"พ่อค้าอัญมณี";
        case 157: return L"คนส่งเสบียง";
        case 159: return L"คนเรือ";
        case 160: return L"คนร่อน";
        case 161: return L"สนามประลอง";
        default:  return L"เมือง";
    }
}
#include "Monsters.h"
#include "WorldGen.h"
#include "WorldSelect.h"

static unsigned g_activeCellId;
static void saveHomeRegion(const State *s);

static void loadHomeRegion(State *s){
    if(g_activeCellId>0u){
        int ox=0, oy=0;
        wsCellOriginRegion(g_activeCellId,&ox,&oy);
        s->hasHome=1; s->homeX=ox; s->homeY=oy;
        if(s->key[0]){
            wchar_t hk[80], buf[64]={0};
            wsHomeRegionKey(g_activeWorldId,hk,80);
            GetPrivateProfileStringW(s->key,hk,L"",buf,64,file);
            int hx=0, hy=0;
            if(swscanf(buf,L"%d,%d",&hx,&hy)!=2 || hx!=ox || hy!=oy){
                saveHomeRegion(s);
            }
        }
        return;
    }
    wchar_t hk[80], buf[64]={0};
    wsHomeRegionKey(g_activeWorldId,hk,80);
    GetPrivateProfileStringW(s->key,hk,L"",buf,64,file);
    int hx=0,hy=0;
    if(swscanf(buf,L"%d,%d",&hx,&hy)==2){
        const int64_t DOTS_PER_REGION=4096LL*65536LL;
        if(wsPosInWorldCell(0u,(int64_t)hx*DOTS_PER_REGION,(int64_t)hy*DOTS_PER_REGION)){
            s->hasHome=1;s->homeX=hx;s->homeY=hy;
        }
    }
}
static void saveHomeRegion(const State *s){
    if(!s->hasHome || !s->key[0])return;
    wchar_t hk[80], buf[64];
    wsHomeRegionKey(g_activeWorldId,hk,80);
    swprintf(buf,64,L"%d,%d",s->homeX,s->homeY);
    WritePrivateProfileStringW(s->key,hk,buf,file);
}
static unsigned firstTier=1;
static unsigned roll(unsigned count){
#ifdef TEST_ROLL
    return TEST_ROLL(count);
#else
    unsigned n,limit=UINT32_MAX-UINT32_MAX%count;
    do {if(rand_s(&n))return 0;} while(n>=limit);
    return n%count;
#endif
}
static unsigned luckFactor(unsigned n){return n<86?1:n<96?2:n<99?5:10;}
static unsigned levelPrize(unsigned n){return n<190?0:n<196?1:n<199?2:3;}
static unsigned killReward(const BYTE *target){
    unsigned kind=target[0x60];
    if(kind!=HOSTILE && kind!=PASSIVE && kind!=PLAYER && kind!=NPC && kind!=NPC_INTERACT && kind!=PET)return 0;
    unsigned flags=*(const unsigned*)(target+0x80);
    static const unsigned lo[]={10,25,50,100,200,500}, hi[]={30,60,120,250,500,1500};
    unsigned rank=*(const unsigned*)(target+0x144);
    unsigned tier=rank<=firstTier?0:min(rank-firstTier,4u);
    if(kind==HOSTILE && (flags&(BOSS|NAMED_BOSS|MINI_BOSS)))tier=5;
    unsigned base=lo[tier]+roll(hi[tier]-lo[tier]+1);
    return base*luckFactor(roll(100));
}

static int eliteMob(const BYTE *c){
    if(c[0x60]!=HOSTILE || (*(const unsigned*)(c+0x80)&(NAMED_BOSS|BOSS|MINI_BOSS)))return 0;
    uint64_t id=*(const uint64_t*)(c+8);
    if(!id || id==UINT64_MAX)return 0;
    return ((id^(id>>32))*2654435761u % 10)==0;
}
static int saveProgress(State *s,unsigned level,unsigned xp,unsigned gems){
    wchar_t buf[64];
    swprintf(buf,64,L"%u,%u,%u",level-s->base,xp,gems);
    return WritePrivateProfileStringW(s->key,L"combatV1",buf,file);
}
static unsigned awardKillFull(State *s,unsigned amount,int elite,int forceGem,unsigned extraGemPct){
    if(!amount || s->level>=MAX_LEVEL)return 0;
    if(amount>10000000u)amount=10000000u;
    if(s->race==RACE_HUMAN)amount=(unsigned)(((uint64_t)amount*110u+50u)/100u); // Human +10% EXP bonus
    if(s->skills[3] && roll(10000)<3*effective(s->skills[3]))amount=min(20000000u,amount*2u);
    unsigned rare=0;
    if(s->gems<25){
        if(forceGem)rare=1;
        else {
            unsigned bonus10k=effective(s->skills[3])+(elite?500:0)+extraGemPct*100u;
            unsigned thresh=(bonus10k>=9800)?0:(9800-bonus10k);
            rare=(roll(10000)>=thresh);
        }
    }
    uint64_t xp64=(uint64_t)s->xp+amount;
    unsigned level=s->level;
    while(level<MAX_LEVEL && xp64>=needed(level)){
        xp64-=needed(level);
        ++level;
    }
    unsigned xp=(level==MAX_LEVEL)?0:(unsigned)xp64;
    unsigned prize=levelPrize(roll(200));
    if(prize>MAX_LEVEL-level)prize=MAX_LEVEL-level;
    level+=prize;
    if(level==MAX_LEVEL)xp=0;
    int hitTenMilestone=(level>s->level && (level/10u)>(s->level/10u));
    if(hitTenMilestone && s->gems+rare<25)rare=1;
    if(!saveProgress(s,level,xp,s->gems+rare)){
        report("EXP save failed",GetLastError());
        return 0;
    }
    s->rare=rare;s->gems+=rare;s->elite=elite;s->lost=0;
    if(level!=s->level){
        unsigned gainedLv=level-s->level;
        s->gained=gainedLv;s->levelUntil=GetTickCount64()+3000;
        // Full HP / MP / Stamina restore on level-up for crisp ARPG feel
        if(s->player){
            __try {
                BYTE *pp=(BYTE*)s->player;
                float *hpPtr=(float*)(pp+0x180);
                float *mpPtr=(float*)(pp+0x188);
                float *stPtr=(float*)(pp+0x9A0);
                if(s->maxHP>0.0f && *hpPtr>0.0f)*hpPtr=s->maxHP;
                if(*mpPtr>=0.0f && *mpPtr<1.0f)*mpPtr=1.0f;
                if(*stPtr>=0.0f && *stPtr<1.0f)*stPtr=1.0f;
            }__except(EXCEPTION_EXECUTE_HANDLER){}
        }
        report("EXP level",level);
        queueSound(SFX_LEVEL_UP);
        wchar_t msg[220];
        if(s->level<ACTIVE_UNLOCK_LEVEL && level>=ACTIVE_UNLOCK_LEVEL){
            swprintf(msg,220,L"[ThaiRPG] เลเวล %u! ปลดล็อกสกิลปลุกพลัง [%ls] แล้ว (กด X หรือ Mouse 4) • ฟื้น HP/MP/Stamina เต็ม!",level,activeSkillName(s->cls));
        }else if(hitTenMilestone){
            swprintf(msg,220,L"[ThaiRPG] เลเวลอัป LV.%u (Milestone!) +%u แต้มสเตตัส/สกิล • ฟื้น HP/MP เต็ม!",level,gainedLv);
        }else{
            swprintf(msg,220,L"[ThaiRPG] เลเวลอัป LV.%u! (+%u แต้มสเตตัส/สกิล • ฟื้น HP/MP เต็ม • กด P)",level,gainedLv);
        }
        queueChat(msg,1.0f,0.88f,0.32f);
    }
    if(rare){
        queueSound(SFX_PICKUP);
        wchar_t msg[160];
        swprintf(msg,160,L"[ThaiRPG] ได้รับอัญมณีหายาก! (%u/25 — พลังโจมตี/เวท +%u%%)",s->gems,s->gems);
        queueChat(msg,0.48f,0.96f,0.65f);
    }
    s->xp=xp;s->level=level;s->extra=level-s->base;
    report("kill EXP awarded",amount);
    s->bonusLevels=prize;
    if(prize)report("bonus levels",prize);
    s->award=amount;s->until=GetTickCount64()+2000;
    return amount;
}
static void awardKillEx(State *s,unsigned amount,int elite,int forceGem){
    if(elite)amount*=2;
    awardKillFull(s,amount,elite,forceGem,0);
}
static void awardKill(State *s,unsigned amount,int elite){
    awardKillEx(s,amount,elite,0);
}

static volatile LONG chatActive,opened,inWorld;
static HWND owner;
static unsigned multiplier=2;

static void addPlayerGold(BYTE *p,unsigned gold){
    if(!p || !gold)return;
    __try {
        int *gp=(int*)(p+0xAAC);
        if(*gp>=0 && *gp<2000000000)*gp+=(int)gold;
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void completeQuest(State *s,int slot,BYTE *p){
    QuestSlot *q=&s->quests[slot];
    unsigned rewardExp=questExpReward(slot,q->tier,multiplier)*NQ_BOUNTY_EXP_PCT/100u;
    if(!rewardExp)rewardExp=1;
    unsigned rewardGold=questGoldReward(slot,q->tier);
    int forceGem=(slot==2);
    int eliteBonus=(slot==1 || slot==2);
    addPlayerGold(p,rewardGold);
    q->tier++;
    q->progress=0;
    q->target=questTargetFor(slot,q->tier);
    s->questsDone++;
    s->questBanner=1;
    s->questUntil=GetTickCount64()+2800;
    saveQuests(s);
    awardKillFull(s,rewardExp,eliteBonus,forceGem,0);
    queueSound(SFX_QUEST_COMPLETE);
    wchar_t msg[180];
    swprintf(msg,180,L"[ThaiRPG] เควสสำเร็จ: %ls! (+%u EXP, +%u ทอง%ls)",
             questTitle(slot),rewardExp,rewardGold,forceGem?L", อัญมณี":L"");
    queueChat(msg,0.45f,0.92f,1.0f);
    report("quest completed slot",slot);
}

static void advanceQuestKill(State *s,BYTE *p,int isElite,int isBoss){
    s->stats.kills++;
    if(isElite)s->stats.elites++;
    if(isBoss)s->stats.bosses++;
    saveStats(s);
    s->quests[0].progress++;
    if(s->quests[0].progress>=s->quests[0].target)completeQuest(s,0,p);
    if(isElite){
        s->quests[1].progress++;
        if(s->quests[1].progress>=s->quests[1].target)completeQuest(s,1,p);
    }
    if(isBoss){
        s->quests[2].progress++;
        if(s->quests[2].progress>=s->quests[2].target)completeQuest(s,2,p);
    }
    saveQuests(s);
}

// ============================================================
// Phase 1: Region Unlock + Town Blacksmith NPC Proximity Scanner
// ============================================================
typedef struct { BYTE *first,*last,*end; } MsvcVec;
typedef struct CreatureListNode {
    struct CreatureListNode *next,*prev;
    BYTE *val;
} CreatureListNode;
typedef struct {
    CreatureListNode *head;
    size_t size;
} CreatureList;

#include "ItemRarity.h"

static void reportI(const char *label,int val);
static unsigned syncItemRegion(BYTE *item,int rx,int ry){
    if(!item || item[0]==0)return 0;
    int *ix=(int*)(item+0x0C), *iy=(int*)(item+0x10);
    if(*ix==rx && *iy==ry)return 0;
    *ix=rx;*iy=ry;
    return 1;
}

static unsigned syncRegionUnlock(State *s,BYTE *p){
    if(retouch || !p)return 0;
    int rx=0,ry=0;
    int64_t px=0,py=0;
    const int64_t DOTS_PER_REGION=4096LL*65536LL;
    __try { rx=*(int*)(p+0x150); ry=*(int*)(p+0x154); px=*(int64_t*)(p+0x10); py=*(int64_t*)(p+0x18); }
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    // Inventory follows Creature.current_region, independent of the RPG grid.
    const int bagX=rx,bagY=ry;
    if(px!=0 || py!=0){
        // Derive region directly from authoritative dot coordinates so a stale player+0x150/0x154
        // on freshly created/loaded characters can never save home=(0,0) or trigger bogus Ring 50!
        rx=wsFloorDivI64(px,DOTS_PER_REGION);
        ry=wsFloorDivI64(py,DOTS_PER_REGION);
    }
    if(g_activeCellId>0u){
        int ox=0, oy=0;
        wsCellOriginRegion(g_activeCellId,&ox,&oy);
        if(!s->hasHome || s->homeX!=ox || s->homeY!=oy){
            s->hasHome=1; s->homeX=ox; s->homeY=oy;
            saveHomeRegion(s);
        }
    }else if(!s->hasHome && (rx!=0 || ry!=0)){
        if(wsPosInWorldCell(0u,(int64_t)rx*DOTS_PER_REGION,(int64_t)ry*DOTS_PER_REGION)){
            s->hasHome=1;s->homeX=rx;s->homeY=ry;
            saveHomeRegion(s);
        }
    }
    if(s->hasHome){
        InterlockedExchange(&g_wgHomeX,(LONG)s->homeX);
        InterlockedExchange(&g_wgHomeY,(LONG)s->homeY);
        InterlockedExchange(&g_wgHomeValid,1);
    }
    if(g_activeCellId>0u && !wsPosInWorldCell(g_activeCellId,(int64_t)rx*DOTS_PER_REGION,(int64_t)ry*DOTS_PER_REGION)){
        // Transient pre-teleport frame before player enters target cell: keep Ring 0 and avoid false alerts
        s->zoneRing=0u;
        return 0;
    }
    unsigned prevRing=s->zoneRing;
    s->zoneRing=s->hasHome?calcZoneRing(rx,ry,s->homeX,s->homeY):0u;
    ULONGLONG now=GetTickCount64();
    int regionChanged=(!s->hasRegion || rx!=s->regX || ry!=s->regY);
    int bagChanged=regionUnlock && (!s->inventorySynced || s->inventoryX!=bagX || s->inventoryY!=bagY);
    if(!regionChanged && !bagChanged && now<s->lastRegionSync)return 0;
    int wasInRegion=s->hasRegion;
    s->hasRegion=1;s->regX=rx;s->regY=ry;s->lastRegionSync=now+250;

    unsigned synced=0;
    if(!regionUnlock)s->inventorySynced=0;
    if(regionUnlock){
        if(bagChanged){
            reportI("inventory native X",bagX);reportI("inventory native Y",bagY);
            s->inventoryX=bagX;s->inventoryY=bagY;s->inventorySynced=1;
        }
        __try {
            for(int slot=1;slot<=9;slot++)synced+=syncItemRegion(p+0x278+slot*0xA0,bagX,bagY);
            synced+=syncItemRegion(p+0x1D8,bagX,bagY);
            MsvcVec *tabs=(MsvcVec*)(p+0x9F0);
            if(tabs->first && tabs->last > tabs->first){
                size_t tabBytes=(size_t)(tabs->last - tabs->first);
                size_t tabCount=tabBytes/sizeof(MsvcVec);
                if(tabBytes%sizeof(MsvcVec)==0 && tabCount>=1 && tabCount<=16){
                    for(size_t t=0;t<tabCount && t<2;t++){
                        MsvcVec *tv=(MsvcVec*)(tabs->first + t*sizeof(MsvcVec));
                        if(!tv->first || tv->last<=tv->first)continue;
                        size_t sb=(size_t)(tv->last - tv->first);
                        if(sb%0xA4!=0)continue;
                        size_t sc=sb/0xA4;
                        if(sc>4096)sc=4096;
                        for(size_t k=0;k<sc;k++){
                            BYTE *stack=tv->first + k*0xA4;
                            if(*(int*)stack>0)synced+=syncItemRegion(stack+4,bagX,bagY);
                        }
                    }
                }
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }

    static volatile LONG loggedOnce;
    if(synced && !InterlockedExchange(&loggedOnce,1))report("region unlock synced items",synced);
    if(regionChanged && wasInRegion){
        unsigned r=s->zoneRing;
        wchar_t msg[200];
        if(mCfg.enableZones){
            swprintf(msg,200,L"[โซน %u] เข้าสู่ \"%ls\" (แนะนำ Lv.%u–%u • EXP x%.1f • ทอง +%u%%)",
                     r,zoneTitle(r),zoneRecMin(r),zoneRecMax(r),zoneExpPct(r)/100.0,zoneGoldPct(r)>100?zoneGoldPct(r)-100:0);
            queueChat(msg,0.55f,0.95f,0.75f);
            if(s->level<zoneRecMin(r)){
                swprintf(msg,200,L"[คำเตือน!] เขตนี้แนะนำเลเวล %u ขึ้นไป (คุณเลเวล %u) มอนสเตอร์จะโหดมาก ระวังตัวด้วย!",zoneRecMin(r),s->level);
                queueChat(msg,1.0f,0.40f,0.40f);
            }
        }else if(regionUnlock){
            queueChat(L"[ThaiRPG] เข้าสู่ภูมิภาคใหม่ — อาวุธ ชุดเกราะ และพาหนะทั้งหมดพร้อมใช้งานเต็มพลัง!",0.55f,0.95f,0.75f);
        }
        (void)prevRing;
    }
    return synced;
}

static int calcCompassDir(int64_t dx,int64_t dy){
    // Cube World: +X = East, -X = West, +Y = North, -Y = South
    int64_t ax=dx<0?-dx:dx, ay=dy<0?-dy:dy;
    if(ax==0 && ay==0)return 0;
    if(ax*100 > ay*241)return dx>0?2:6; // E : W
    if(ay*100 > ax*241)return dy>0?0:4; // N : S
    if(dx>0)return dy>0?1:3;            // NE : SE
    return dy>0?7:5;                    // NW : SW
}
static const wchar_t *compassLabelTh(int dir){
    static const wchar_t *n[8]={
        L"เหนือ (N)",L"ตะวันออกเฉียงเหนือ (NE)",L"ตะวันออก (E)",L"ตะวันออกเฉียงใต้ (SE)",
        L"ใต้ (S)",L"ตะวันตกเฉียงใต้ (SW)",L"ตะวันตก (W)",L"ตะวันตกเฉียงเหนือ (NW)"
    };
    return n[dir&7];
}
static const wchar_t *compassShort(int dir){
    static const wchar_t *s[8]={L"N",L"NE",L"E",L"SE",L"S",L"SW",L"W",L"NW"};
    return s[dir&7];
}
static int isqrt64(uint64_t v){
    if(v==0)return 0;
    uint64_t r=v, x=(v+1)>>1;
    while(x<r){r=x;x=(x+v/x)>>1;}
    return (int)r;
}

static void scanNearbyMonsters(BYTE *world,BYTE *p,unsigned ring,RadarState *outRadar){
    if(outRadar)memset(outRadar,0,sizeof *outRadar);
    if(!world || !p)return;
    __try {
        int64_t px=*(int64_t*)(p+0x10), py=*(int64_t*)(p+0x18);
        CreatureList *cl=(CreatureList*)(world+0x40);
        if(!cl->head || cl->size==0 || cl->size>8192)return;
        CreatureListNode *cur=cl->head->next;
        const int64_t maxScan=85LL*65536LL;
        const int64_t bossRange=70LL*65536LL;
        int bestBossDist=999999, bestMythDist=999999;
        for(size_t i=0;i<cl->size && i<1024 && cur && cur!=cl->head;i++,cur=cur->next){
            BYTE *c=cur->val;
            if(!c || c==p)continue;
            if(wsCheckNpc && (c[0x60]==NPC || c[0x60]==NPC_INTERACT) && *(float*)(c+0x180)>0 &&
               InterlockedExchange(&wsCheckNpc,0))report("world travel living NPC",1);
            if(c[0x60]!=HOSTILE)continue;
            int64_t sdx=*(int64_t*)(c+0x10)-px, sdy=*(int64_t*)(c+0x18)-py;
            int64_t dx=sdx<0?-sdx:sdx, dy=sdy<0?-sdy:sdy;
            if(dx>maxScan || dy>maxScan)continue;
            float *hpPtr=(float*)(c+0x180);
            if(!(*hpPtr>0.0f))continue;

            if(wsCheckMob && InterlockedExchange(&wsCheckMob,0))
                report("world travel nearby living hostile",1);
            MobInfo mi=classifyMonster(c,ring);
            int distBlk=isqrt64((uint64_t)(dx>>16)*(uint64_t)(dx>>16)+(uint64_t)(dy>>16)*(uint64_t)(dy>>16));
            if(mi.isBoss){
                float maxHP=lookupMobMaxHP(mi.id,1);
                if(mCfg.enableBossEnrage && dx<=55LL*65536LL && dy<=55LL*65536LL){
                    if(maxHP>0.0f && *hpPtr >= maxHP*0.95f && isBossEnraged(mi.id)){
                        clearBossEnraged(mi.id);
                    }else if(maxHP>0.0f && *hpPtr < maxHP*(mCfg.bossEnrageHpPct*0.01f)){
                        if(markBossEnraged(mi.id)){
                            addNativeBuff(c,BUFF_WAR_FRENZY,30000.0f);
                            queueSound(SFX_BOSS_ROAR);
                            wchar_t msg[190];
                            swprintf(msg,190,L"[คำเตือน!] บอสเข้าสู่โหมดคลั่ง! (โจมตี +%u%%, ความเร็ว +%u%%, คริ +%u%%)",
                                     mCfg.bossEnrageAtkPct,mCfg.bossEnrageHastePct,mCfg.bossEnrageCritPct);
                            queueChat(msg,1.0f,0.32f,0.32f);
                            report("boss enraged",(unsigned)(mi.id&0xFFFFFFFFu));
                        }else{
                            addNativeBuff(c,BUFF_WAR_FRENZY,15000.0f);
                        }
                    }
                }
                if(outRadar && dx<=bossRange && dy<=bossRange && distBlk<bestBossDist){
                    bestBossDist=distBlk;
                    outRadar->hasBoss=1;
                    outRadar->bossId=mi.id;
                    outRadar->bossHP=*hpPtr;
                    outRadar->bossMaxHP=(maxHP>=*hpPtr && maxHP>0.0f)?maxHP:*hpPtr;
                    outRadar->bossFlags=*(const unsigned*)(c+0x80);
                    outRadar->bossEnraged=isBossEnraged(mi.id);
                    outRadar->bossDist=distBlk;
                    outRadar->bossDir=calcCompassDir(sdx,sdy);
                    memset(outRadar->bossName,0,sizeof outRadar->bossName);
                    for(int k=0;k<16;k++){
                        char ch=(char)c[0x958+k];
                        if(ch<32 || ch>126)break;
                        outRadar->bossName[k]=ch;
                    }
                }
            }else if(mCfg.enableAffixes && mi.tier==MOB_MYTHIC){
                if(dx<=55LL*65536LL && dy<=55LL*65536LL){
                    addNativeBuff(c,BUFF_FLAME_RUSH,15000.0f);
                    if(markMythicAnnounced(mi.id)){
                        wchar_t msg[190];
                        swprintf(msg,190,L"[ศัตรูระดับตำนาน!] พบมอนสเตอร์ Mythic ห่าง %d บล็อก ทิศ %ls! (EXP x%.1f • +%u ทอง)",
                                 distBlk,compassShort(calcCompassDir(sdx,sdy)),mCfg.mythicExpPct/100.0,mCfg.mythicGoldBonus);
                        queueChat(msg,1.0f,0.72f,0.28f);
                    }
                }
                if(outRadar && distBlk<bestMythDist){
                    bestMythDist=distBlk;
                    float mMax=lookupMobMaxHP(mi.id,0);
                    outRadar->hasMythic=1;
                    outRadar->mythicId=mi.id;
                    outRadar->mythicHP=*hpPtr;
                    outRadar->mythicMaxHP=(mMax>=*hpPtr && mMax>0.0f)?mMax:*hpPtr;
                    outRadar->mythicDist=distBlk;
                    outRadar->mythicDir=calcCompassDir(sdx,sdy);
                }
            }else if(mCfg.enableAffixes && mi.tier==MOB_CHAMPION && dx<=55LL*65536LL && dy<=55LL*65536LL){
                addNativeBuff(c,affixAuraBuff(mi.affix),15000.0f);
                if(mi.affix==AFFIX_REGEN && mCfg.affixRegenPerSecPct){
                    float maxHP=lookupMobMaxHP(mi.id,0);
                    if(maxHP>0.0f && *hpPtr<maxHP){
                        float heal=maxHP*(mCfg.affixRegenPerSecPct*0.01f*0.25f);
                        *hpPtr=min(maxHP,*hpPtr+heal);
                    }
                }
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static unsigned findNearbyBlacksmith(BYTE *world,BYTE *p,BYTE *game){
    if(!world || !p)return 0;
    unsigned found=0;
    __try {
        // 1. Check active shopkeeper classType in cube::Game (+0x1EA0)
        if(game){
            unsigned shopCls=(unsigned)(*(int*)(game+0x1EA0));
            if(isSmithNpcClass(shopCls))return shopCls;
        }
        // 2. Scan World::creatures (std::list<Creature*> at world + 0x40) for nearby Town Blacksmith/Vendor NPCs
        int64_t px=*(int64_t*)(p+0x10), py=*(int64_t*)(p+0x18), pz=*(int64_t*)(p+0x20);
        CreatureList *cl=(CreatureList*)(world+0x40);
        if(!cl->head || cl->size==0 || cl->size>8192)return 0;
        CreatureListNode *cur=cl->head->next;
        const int64_t maxXY=14LL*65536LL, maxZ=10LL*65536LL;
        for(size_t i=0;i<cl->size && i<1024 && cur && cur!=cl->head;i++,cur=cur->next){
            BYTE *c=cur->val;
            if(!c || c==p)continue;
            BYTE kind=c[0x60];
            if(kind!=NPC && kind!=NPC_INTERACT)continue;
            unsigned ct=c[0x14c];
            if(!isSmithNpcClass(ct))continue;
            int64_t dx=*(int64_t*)(c+0x10)-px; if(dx<0)dx=-dx;
            int64_t dy=*(int64_t*)(c+0x18)-py; if(dy<0)dy=-dy;
            int64_t dz=*(int64_t*)(c+0x20)-pz; if(dz<0)dz=-dz;
            if(dx<=maxXY && dy<=maxXY && dz<=maxZ){found=ct;break;}
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    return found;
}

static void scanNearbyQuestNpcs(State *s, BYTE *world, BYTE *p){
    if(!s) return;
    s->npcFindKind = 0;
    s->npcFindClass = 0;
    s->npcFindDist = 0;
    s->npcFindDir = 0;
    if(!world || !p) return;
    __try {
        int64_t px=*(int64_t*)(p+0x10), py=*(int64_t*)(p+0x18), pz=*(int64_t*)(p+0x20);
        CreatureList *cl=(CreatureList*)(world+0x40);
        if(!cl->head || cl->size==0 || cl->size>8192) return;
        CreatureListNode *cur=cl->head->next;
        const int64_t maxXY=280LL*65536LL, maxZ=80LL*65536LL;
        int bestDist=999999, bestKind=0, bestDir=0;
        unsigned bestClass=0;
        for(size_t i=0;i<cl->size && i<1024 && cur && cur!=cl->head;i++,cur=cur->next){
            BYTE *c=cur->val;
            if(!c || c==p) continue;
            unsigned kind=c[0x60];
            unsigned ct=c[0x14c];
            unsigned findKind=npcFindKindFrom(kind, ct);
            if(!findKind) continue;
            float hp=*(float*)(c+0x180);
            if(!(hp>0.0f)) continue;
            int64_t sdx=*(int64_t*)(c+0x10)-px, sdy=*(int64_t*)(c+0x18)-py, sdz=*(int64_t*)(c+0x20)-pz;
            int64_t dx=sdx<0?-sdx:sdx, dy=sdy<0?-sdy:sdy, dz=sdz<0?-sdz:sdz;
            if(dx>maxXY || dy>maxXY || dz>maxZ) continue;
            int distBlk=isqrt64((uint64_t)(dx>>16)*(uint64_t)(dx>>16)+(uint64_t)(dy>>16)*(uint64_t)(dy>>16));
            if(distBlk<bestDist || (distBlk==bestDist && findKind==1 && bestKind!=1)){
                bestDist=distBlk;
                bestKind=(int)findKind;
                bestClass=ct;
                bestDir=calcCompassDir(sdx,sdy);
            }
        }
        if(bestKind){
            s->npcFindKind=(unsigned)bestKind;
            s->npcFindClass=bestClass;
            s->npcFindDist=bestDist;
            s->npcFindDir=bestDir;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){
        s->npcFindKind=0;
    }
}

static void formatNpcFindHud(wchar_t *out, size_t cap, const State *s){
    if(!out || cap<2) return;
    out[0]=0;
    if(!s || !s->npcFindKind) return;
    const wchar_t *who = (s->npcFindKind==2) ? townNpcTitle(s->npcFindClass) : L"ชาวบ้าน";
    if(s->npcFindDist<=8) swprintf(out, cap, L"%lsอยู่ใกล้ — เข้าไปคุยเพื่อรับเควส", who);
    else swprintf(out, cap, L"%ls ห่าง %d บล็อก ทิศ %ls", who, s->npcFindDist, compassShort(s->npcFindDir));
}

// ============================================================
// Active Class Skill Trigger (Game Tick Thread)
// ============================================================
#include "FireNova.h"
static void triggerActiveSkill(State *s,BYTE *p){
    if(!s->player || !p)return;
    float hpNow=0.0f;
    __try { hpNow=*(float*)(p+0x180); } __except(EXCEPTION_EXECUTE_HANDLER){return;}
    if(!(hpNow>0.0f)){
        showSkillToast(s,L"[X] ใช้สกิลปลุกพลังไม่ได้ตอนนี้",3,1.0f,0.45f,0.45f);
        return;
    }
    ULONGLONG now=GetTickCount64();
    if(s->level<ACTIVE_UNLOCK_LEVEL){
        wchar_t msg[140];
        swprintf(msg,140,L"[X] สกิลปลุกพลัง (%ls) จะปลดล็อกเมื่อถึงเลเวล %u!",activeSkillName(s->cls),ACTIVE_UNLOCK_LEVEL);
        showSkillToast(s,msg,2,1.0f,0.75f,0.45f);
        return;
    }
    if(now<s->activeReadyAt){
        unsigned rem=(unsigned)((s->activeReadyAt-now+999)/1000);
        wchar_t msg[120];
        swprintf(msg,120,L"[X] %ls กำลังคูลดาวน์อีก %u วินาที",activeSkillName(s->cls),rem);
        showSkillToast(s,msg,2,0.75f,0.85f,1.0f);
        return;
    }
    unsigned durMs=activeSkillDurationMs(s->skills[4]);
    unsigned cdMs=activeSkillCooldownMs(s->skills[4]);
    s->activeStartAt=now;
    s->activeUntil=now+durMs;
    s->activeReadyAt=now+cdMs;
    int buffId=BUFF_WAR_FRENZY;
    int auraId=BUFF_BULWARK;
    unsigned sfx=SFX_WAR_ACTIVE;
    __try {
        float *hpPtr=(float*)(p+0x180);
        float *mpPtr=(float*)(p+0x188);
        float *stPtr=(float*)(p+0x9A0);
        float *v=(float*)(p+0x34);
        float *a=(float*)(p+0x40);
        int moving=(a[0]*a[0]+a[1]*a[1]>0.01f);
        if(s->cls==CLS_WARRIOR){
            buffId=BUFF_WAR_FRENZY; auraId=BUFF_BULWARK; sfx=SFX_WAR_ACTIVE;
            if(s->maxHP>0 && *hpPtr>0)*hpPtr=min(s->maxHP,*hpPtr+s->maxHP*0.25f);
            if(moving){v[0]+=a[0]*18.0f;v[1]+=a[1]*18.0f;}
        }else if(s->cls==CLS_RANGER){
            buffId=BUFF_SWIFTNESS; auraId=BUFF_INSTANT_SHOOT; sfx=SFX_RANGER_ACTIVE;
            *stPtr=1.0f;
            if(moving){v[0]+=a[0]*24.0f;v[1]+=a[1]*24.0f;}
        }else if(s->cls==CLS_MAGE){
            buffId=BUFF_ANCIENT_POWER; auraId=BUFF_MANA_SHIELD; sfx=SFX_MAGE_ACTIVE;
            *mpPtr=1.0f;
        }else if(s->cls==CLS_ROGUE){
            buffId=BUFF_NINJUTSU; auraId=BUFF_FLAME_RUSH; sfx=SFX_ROGUE_ACTIVE;
            *stPtr=1.0f;
            if(moving){v[0]+=a[0]*28.0f;v[1]+=a[1]*28.0f;}
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    addNativeBuff(p,buffId,(float)durMs);
    addNativeBuff(p,auraId,(float)durMs);
    queueSound(sfx);
    wchar_t msg[160];
    swprintf(msg,160,L"[X] เปิดใช้สกิลปลุกพลัง: %ls! (%u วินาที • CD %u วิ)",activeSkillName(s->cls),durMs/1000u,cdMs/1000u);
    showSkillToast(s,msg,1,1.0f,0.85f,0.32f);
    report("active skill triggered",s->cls);
}

static int g_vanillaUltWasDown;
static ULONGLONG g_vanillaUltCheckAt;
static int g_vanillaUltAbility;
static int g_xWasDown;

static void resetVanillaUltWatch(void){
    g_vanillaUltWasDown=0;
    g_vanillaUltCheckAt=0;
    g_vanillaUltAbility=0;
}

static void monitorVanillaUltimate(State *s,BYTE *game,BYTE *p){
    if(!s||!game||!p){resetVanillaUltWatch();return;}
    int down=0;
    __try{down=game[0x1A73]?1:0;}__except(EXCEPTION_EXECUTE_HANDLER){down=0;}
    unsigned spec=0,cls=s->cls;
    __try{spec=p[0x14d]?1u:0u;cls=p[0x14c]?p[0x14c]:s->cls;}__except(EXCEPTION_EXECUTE_HANDLER){}
    int ability=vanillaUltAbility(cls,spec);
    const wchar_t *name=vanillaUltName(cls,spec);
    ULONGLONG now=GetTickCount64();
    if(down && !g_vanillaUltWasDown){
        float cd=skillCooldownMs(p,ability);
        g_vanillaUltAbility=ability;
        wchar_t msg[96];
        if(cd>50.0f){
            unsigned rem=(unsigned)((cd+999.0f)/1000.0f);
            swprintf(msg,96,L"[R] %ls คูลดาวน์อีก %u วินาที",name,rem);
            showSkillToast(s,msg,2,0.75f,0.85f,1.0f);
            g_vanillaUltCheckAt=0;
            report("vanilla ultimate cooldown",rem);
        }else{
            swprintf(msg,96,L"[R] กดสกิลอัลติ: %ls",name);
            showSkillToast(s,msg,1,1.0f,0.88f,0.35f);
            g_vanillaUltCheckAt=now+90;
            report("vanilla ultimate pressed", (unsigned)ability);
        }
    }
    if(g_vanillaUltCheckAt && now>=g_vanillaUltCheckAt){
        float cd=skillCooldownMs(p,ability);
        BYTE action=0;
        float stun=0.0f,hp=0.0f;
        __try{action=p[0x68];stun=*(float*)(p+0x130);hp=*(float*)(p+0x180);}__except(EXCEPTION_EXECUTE_HANDLER){}
        wchar_t msg[96];
        if(cd>50.0f || action==(BYTE)g_vanillaUltAbility){
            swprintf(msg,96,L"[R] ใช้สกิลอัลติแล้ว: %ls",name);
            showSkillToast(s,msg,1,0.45f,0.95f,0.55f);
            report("vanilla ultimate used",(unsigned)g_vanillaUltAbility);
        }else if(!(hp>0.0f)){
            showSkillToast(s,L"[R] ใช้สกิลอัลติไม่ได้ตอนนี้",3,1.0f,0.45f,0.45f);
        }else if(stun>0.0f){
            showSkillToast(s,L"[R] ติดสถานะอยู่ ใช้สกิลอัลติไม่ได้",3,1.0f,0.55f,0.35f);
        }else if(action==0x32){
            showSkillToast(s,L"[R] กำลังทำท่าอื่น ใช้สกิลอัลติไม่ได้",3,1.0f,0.55f,0.35f);
        }else{
            swprintf(msg,96,L"[R] ใช้ %ls ไม่สำเร็จ",name);
            showSkillToast(s,msg,3,1.0f,0.55f,0.35f);
            report("vanilla ultimate failed",(unsigned)g_vanillaUltAbility);
        }
        g_vanillaUltCheckAt=0;
    }
    g_vanillaUltWasDown=down;
}

static void pollActiveSkillHotkey(void){
    if(!g_isGameExe || opened || chatActive){g_xWasDown=0;return;}
    if(owner && GetForegroundWindow()!=owner)return;
    int xDown=((GetAsyncKeyState('X')&0x8000)!=0) && ((GetAsyncKeyState(VK_CONTROL)&0x8000)==0);
    if(xDown && !g_xWasDown)InterlockedExchange(&pendingActiveSkill,1);
    g_xWasDown=xDown;
}

static volatile LONG g_wsPendingMidGameOpen,g_wsNeedNoiseApply;
static ULONGLONG g_wsSafeLandUntil,g_wsLastPosSaveMs;
static float g_wsSafeLandHp;
static int g_wsWasDead,g_wsForceMpTest,g_wsHasLivePos;
static char g_wsDeathWorldId[64],g_wsLiveWorldId[64];
static wchar_t g_wsLiveCharKey[80];
static int64_t g_wsLiveX,g_wsLiveY,g_wsLiveZ;

// ============================================================
// Fair Chat Commands (OnChat vt[1] — Read-Only Stats, Quests, Help)
// ============================================================
static const wchar_t *nqActiveTitle(const State *s);
static int onChat(Mod *m,MsvcWStr *msg){
    if(!active || !inWorld || !msg || !msg->size || msg->size>64)return 0;
    const wchar_t *s=(msg->res>=8)?msg->u.ptr:msg->u.buf;
    if(!s || s[0]!=L'/')return 0;
    wchar_t cmd[68];
    size_t len=msg->size;
    while(len && (s[len-1]==L' '||s[len-1]==L'\r'||s[len-1]==L'\n'))len--;
    if(!len)return 0;
    wmemcpy(cmd,s,len);cmd[len]=0;

    if(!_wcsicmp(cmd,L"/stats")){
        AcquireSRWLockShared(&lock);
        State snap=state;
        ReleaseSRWLockShared(&lock);
        wchar_t line1[200],line2[200];
        swprintf(line1,200,L"[ThaiRPG] เลเวล %u • %ls • เผ่า %ls (%ls) • อัญมณี %u/25 • ทอง %d",
                 snap.level,classLabel(snap.cls),raceLabel(snap.race),raceDesc(snap.race),snap.gems,snap.gold);
        swprintf(line2,200,L"[สถิติการล่า] มอน %u • Elite %u • บอส %u • คอมโบสูงสุด %u • เควส %u • ตีบวก %u",
                 snap.stats.kills,snap.stats.elites,snap.stats.bosses,snap.stats.maxCombo,snap.questsDone,snap.stats.upgrades);
        queueChat(line1,1.0f,0.90f,0.40f);
        queueChat(line2,0.65f,0.95f,0.80f);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/quests")){
        AcquireSRWLockShared(&lock);
        State snap=state;
        ReleaseSRWLockShared(&lock);
        wchar_t line[200];
        swprintf(line,200,L"[เควส] มอน %u/%u • Elite %u/%u • บอส %u/%u • คอมโบ %u/%u (สำเร็จแล้ว %u)",
                 snap.quests[0].progress,snap.quests[0].target,
                 snap.quests[1].progress,snap.quests[1].target,
                 snap.quests[2].progress,snap.quests[2].target,
                 snap.quests[3].progress,snap.quests[3].target,snap.questsDone);
        queueChat(line,0.55f,0.92f,1.0f);
        if(snap.npcOfferPending){
            wchar_t offer[180];
            swprintf(offer,180,L"[เควส NPC] มีข้อเสนอ: %ls  • กด [Y] รับ หรือ [N] ไว้ทีหลัง",snap.npcOfferTitle);
            queueChat(offer,1.0f,0.88f,0.32f);
        }
        if(snap.npcQuestCount){
            wchar_t npc[180];
            swprintf(npc,180,L"[เควส NPC] กำลังทำ: %ls  • ค้าง %u งาน • สำเร็จแล้ว %u",
                     nqActiveTitle(&snap),snap.npcQuestCount,snap.npcQuestsDone);
            queueChat(npc,0.45f,0.92f,1.0f);
        }else{
            queueChat(L"[เควส NPC] ยังไม่มีงานที่รับไว้ คุยกับชาวบ้านแล้วกด [Y]",0.75f,0.82f,0.90f);
        }
        if(snap.npcFindKind){
            wchar_t find[160];
            formatNpcFindHud(find,160,&snap);
            wchar_t line[180];
            swprintf(line,180,L"[หาคน] %ls",find);
            queueChat(line,0.55f,0.92f,1.0f);
        }else{
            queueChat(L"[หาคน] ยังไม่พบชาวบ้านหรือเมืองในระยะที่โหลดอยู่ ลองเดินต่อ",0.75f,0.82f,0.90f);
        }
        return 1;
    }
    if(!_wcsicmp(cmd,L"/zone")){
        AcquireSRWLockShared(&lock);
        State snap=state;
        ReleaseSRWLockShared(&lock);
        unsigned r=snap.zoneRing;
        wchar_t line1[200],line2[200];
        swprintf(line1,200,L"[โซน %u] %ls (แนะนำ Lv.%u–%u) • ห่างเขตเกิด %u เขต%ls",
                 r,zoneTitle(r),zoneRecMin(r),zoneRecMax(r),r,mCfg.enableZones?L"":L" [ปิดระบบโซน]");
        swprintf(line2,200,L"[พลังมอนในโซน] HP +%u%% • โจมตี +%u%% • เกราะ +%u%% • EXP x%.1f • ทอง x%.2f",
                 zoneHpPct(r),zoneAtkPct(r),zoneArmPct(r),zoneExpPct(r)/100.0,zoneGoldPct(r)/100.0);
        wchar_t line3[200];
        swprintf(line3,200,L"[ฝูงมอน] โซนนี้เพิ่มจุดเกิดศัตรู +%u จุด ตามระยะจากบ้าน",extraMobTarget(r));
        queueChat(line1,1.0f,0.88f,0.38f);
        queueChat(line2,0.65f,0.92f,1.0f);
        queueChat(line3,0.55f,0.92f,0.75f);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/world") || !_wcsicmp(cmd,L"/worlds")){
        if(retouch){
            queueChat(L"[ThaiRPG] โหมด Retouch ใช้ระบบเลือกโลกของ Retouch แทน",1.0f,0.75f,0.35f);
        }else{
            InterlockedExchange(&g_wsPendingMidGameOpen,1);
        }
        return 1;
    }
    if(!_wcsicmp(cmd,L"/help")){
        queueChat(L"[ThaiRPG ปุ่มลัด] [P] สเตตัส • [L] เควส • [U] โรงตีเหล็ก • [O] ตั้งค่า & สร้างโลก • [X/Mouse4] ปลุกพลัง",0.65f,0.92f,1.0f);
        queueChat(L"[ThaiRPG คำสั่ง] [F7] คูณ EXP • HUD กลางล่างเปิดตลอด • [F9] แถบเควส • [Y]/[N] รับเควส NPC • แชท: /world /stats /quests /zone /help",0.75f,0.88f,0.95f);
        queueChat(L"[ThaiRPG หาคน] HUD จะบอกชาวบ้านหรือเมืองที่ใกล้ที่สุดในระยะที่โหลดอยู่ โดยไม่สปอน NPC เพิ่ม",0.55f,0.92f,1.0f);
        queueChat(L"[ThaiRPG ไอเทม] ระดับสีแดง / สีรุ้ง ดรอปจาก Mythic และบอส • ตีบวกต่อได้ที่โรงตีเหล็ก",1.0f,0.45f,0.55f);
        return 1;
    }
    return 0;
}

// ============================================================
// Mouse 3 / 4 / 5 Custom Key Bindings ([Controls] in LevelPoints.ini)
// ============================================================
enum {
    MBIND_NONE   = 0,
    MBIND_ACTIVE = -1, // Trigger Active Class Skill
    MBIND_STATUS = -2, // Open Status Panel (P)
    MBIND_QUESTS = -3  // Open Quest Board (L)
};
static int mBind3, mBind4=MBIND_ACTIVE, mBind5; // DirectInput scancode (>0) or special (<0)
static wchar_t mBindName3[16]=L"NONE", mBindName4[16]=L"ACTIVE", mBindName5[16]=L"NONE";
static volatile LONG mHeld3, mHeld4, mHeld5;

typedef struct { const wchar_t *code; const wchar_t *label; } BindChoice;
static const BindChoice kBindChoices[] = {
    {L"NONE",   L"NONE (ไม่ตั้งค่า)"},
    {L"ACTIVE", L"ACTIVE (สกิล [X])"},
    {L"STATUS", L"STATUS (สเตตัส [P])"},
    {L"QUESTS", L"QUESTS (เควส [L])"},
    {L"SHIFT",  L"SHIFT (กลิ้งหลบ)"},
    {L"CTRL",   L"CTRL (กดค้าง)"},
    {L"SPACE",  L"SPACE (กระโดด)"},
    {L"TAB",    L"TAB (ปุ่ม Tab)"},
    {L"ALT",    L"ALT (ปุ่ม Alt)"},
    {L"Q",      L"Q (ปุ่ม Q)"},
    {L"E",      L"E (ปุ่ม E)"},
    {L"R",      L"R (ปุ่ม R)"},
    {L"F",      L"F (ปุ่ม F)"}
};
enum { BIND_CHOICE_COUNT = (int)(sizeof(kBindChoices)/sizeof(kBindChoices[0])) };

static int bindIndexFromCode(const wchar_t *code){
    if(!code||!code[0])return 0;
    for(int i=0;i<BIND_CHOICE_COUNT;i++)
        if(!_wcsicmp(code,kBindChoices[i].code))return i;
    return 0;
}

static int parseBindName(const wchar_t *name){
    if(!name || !name[0] || !_wcsicmp(name,L"NONE"))return MBIND_NONE;
    if(!_wcsicmp(name,L"ACTIVE")||!_wcsicmp(name,L"X"))return MBIND_ACTIVE;
    if(!_wcsicmp(name,L"STATUS")||!_wcsicmp(name,L"P"))return MBIND_STATUS;
    if(!_wcsicmp(name,L"QUESTS")||!_wcsicmp(name,L"L"))return MBIND_QUESTS;
    if(!_wcsicmp(name,L"SHIFT"))return 0x2A; // DIK_LSHIFT
    if(!_wcsicmp(name,L"CTRL"))return 0x1D;  // DIK_LCONTROL
    if(!_wcsicmp(name,L"SPACE"))return 0x39; // DIK_SPACE
    if(!_wcsicmp(name,L"TAB"))return 0x0F;   // DIK_TAB
    if(!_wcsicmp(name,L"ALT"))return 0x38;   // DIK_LMENU
    // Single letter A..Z -> DirectInput scancode via MapVirtualKeyW
    if(name[1]==0){
        wchar_t ch=name[0];
        if(ch>=L'a'&&ch<=L'z')ch-=(L'a'-L'A');
        if((ch>=L'A'&&ch<=L'Z')||(ch>=L'0'&&ch<=L'9')){
            UINT sc=MapVirtualKeyW((UINT)ch,MAPVK_VK_TO_VSC);
            if(sc>0 && sc<256)return (int)sc;
        }
    }
    return MBIND_NONE;
}

// Retouch log polling (kept for compatibility if someone runs Retouch)
static uint64_t retouchLogPos;
static int retouchLogReady;
static ULONGLONG retouchLogNextPoll;
static void syncRetouchLogEOF(void){
    if(!retouchLog[0])return;
    WIN32_FILE_ATTRIBUTE_DATA info;
    if(GetFileAttributesExW(retouchLog,GetFileExInfoStandard,&info)){
        retouchLogPos=((uint64_t)info.nFileSizeHigh<<32)|info.nFileSizeLow;
        retouchLogReady=1;
    }
}
static int parseRetouchLogLine(const char *line,unsigned *outAmount,int *outElite,int *outBoss){
    const char *k=strstr(line,"Kill credited:");
    if(k){
        const char *hpStr=strstr(k,"max health ");
        const char *elStr=strstr(k,"enemy level ");
        const char *xpStr=strstr(k,", +");
        unsigned maxHP=hpStr?(unsigned)strtoul(hpStr+11,NULL,10):0;
        unsigned elvl=elStr?(unsigned)strtoul(elStr+12,NULL,10):1;
        unsigned rxp=(xpStr && strstr(xpStr," XP"))?(unsigned)strtoul(xpStr+3,NULL,10):0;
        int isBoss=(maxHP>=1500 || rxp>=150);
        unsigned base=max(rxp*2u, 20u+min(elvl,200u)*8u);
        if(isBoss)base=max(base, 400u+min(elvl,200u)*20u);
        *outAmount=base*luckFactor(roll(100))*multiplier;
        *outElite=isBoss?1:(roll(10)==0);
        *outBoss=isBoss;
        return 1;
    }
    const char *q=strstr(line,"Quest complete");
    if(q){
        const char *xpStr=strstr(q,", +");
        unsigned qxp=(xpStr && strstr(xpStr," XP"))?(unsigned)strtoul(xpStr+3,NULL,10):0;
        if(qxp){*outAmount=max(qxp,200u)*multiplier;*outElite=1;*outBoss=0;return 1;}
    }
    return 0;
}
static void pollRetouchKills(State *s,BYTE *p){
    if(!retouch || !retouchLog[0] || !s->player)return;
    ULONGLONG now=GetTickCount64();
    if(now<retouchLogNextPoll)return;
    retouchLogNextPoll=now+250;
    if(!retouchLogReady){syncRetouchLogEOF();return;}
    WIN32_FILE_ATTRIBUTE_DATA info;
    if(!GetFileAttributesExW(retouchLog,GetFileExInfoStandard,&info))return;
    uint64_t sz=((uint64_t)info.nFileSizeHigh<<32)|info.nFileSizeLow;
    if(sz<retouchLogPos)retouchLogPos=0;
    if(sz==retouchLogPos)return;
    FILE *f=_wfsopen(retouchLog,L"rb",_SH_DENYNO);
    if(!f)return;
    if(_fseeki64(f,(long long)retouchLogPos,SEEK_SET)==0){
        char line[512];
        while(fgets(line,sizeof line,f)){
            size_t len=strlen(line);
            if(!len || line[len-1]!='\n')break;
            retouchLogPos=(uint64_t)_ftelli64(f);
            unsigned amt=0;int el=0,bs=0;
            if(parseRetouchLogLine(line,&amt,&el,&bs)){
                awardKill(s,amt,el);
                advanceQuestKill(s,p,el,bs);
            }
        }
    }
    fclose(f);
}

static int nodeVisible(BYTE *node){
    if(!node)return 0;
    BYTE *display=*(BYTE**)(node+0x68);
    if(!display)return 0;
    unsigned frame=*(unsigned*)(display+0xac);
    int *data=*(int**)(display+0xe0), *end=*(int**)(display+0xe8);
    return (data && frame<65536 && (uintptr_t)end>(uintptr_t)(data+frame) && data[frame])?1:0;
}
#include "NpcQuest.h"
static int menuVisible(BYTE *game){
    static const unsigned nodes[]={0,0x18,0x58,0x80,0xe8};
    if(!game)return 1;
    __try {
        for(unsigned i=0;i<sizeof(nodes)/sizeof(nodes[0]);++i){
            if(nodeVisible(*(BYTE**)(game+0x118+nodes[i])))return 1;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return 1;}
    return 0;
}
static int inventoryOpen(BYTE *game){
    // Inventory, character, crafting, recipe and vendor panels. The native
    // map overlay at 0x268 can stay visible throughout ordinary play.
    if(!game)return 0;
    __try {
        for(unsigned off=0x218;off<=0x238;off+=8){
            BYTE *widget=*(BYTE**)(game+0x118+off);
            if(widget && nodeVisible(*(BYTE**)(widget+0x178)))return 1;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    return 0;
}
static int gameWindowOpenExceptMapOverlay(BYTE *game,int skipOverlay){
    static const unsigned widgets[]={0x218,0x220,0x228,0x238,0x240,0x248,0x250,0x258,0x268,0x270,0x278};
    static unsigned lastLoggedWidget;
    if(!game)return 0;
    __try {
        for(unsigned i=0;i<sizeof(widgets)/sizeof(widgets[0]);++i){
            if(skipOverlay && widgets[i]==0x268)continue;
            BYTE *w=*(BYTE**)(game+0x118+widgets[i]);
            if(w && nodeVisible(*(BYTE**)(w+0x178))){
                if(lastLoggedWidget!=widgets[i]){
                    lastLoggedWidget=widgets[i];
                    report("hud blocked by widget",widgets[i]);
                }
                return 1;
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    return 0;
}

static void cycleSpeed(void){
    AcquireSRWLockExclusive(&lock);
    unsigned next=multiplier==1?2:multiplier==2?3:multiplier==3?5:1;
    wchar_t value[]={L'0'+next,0};
    if(WritePrivateProfileStringW(L"Settings",L"KillMultiplier",value,file)){
        multiplier=next;report("EXP multiplier",next);
    }else report("speed save failed",GetLastError());
    ReleaseSRWLockExclusive(&lock);
}
static void toggleSetting(int *flag,const wchar_t *key){
    AcquireSRWLockExclusive(&lock);
    *flag=!*flag;
    WritePrivateProfileStringW(L"Settings",key,*flag?L"1":L"0",file);
    ReleaseSRWLockExclusive(&lock);
}

static void playerTick(State *s,BYTE *p){
    unsigned combo=*(unsigned*)(p+0x70),hits=combo>s->combo?combo-s->combo:0;
    s->combo=combo;
    __try { s->gold=*(int*)(p+0xAAC); } __except(EXCEPTION_EXECUTE_HANDLER){}
    if(combo>s->stats.maxCombo){
        s->stats.maxCombo=combo;
        if(hits)saveStats(s);
    }
    if(combo==0)s->comboQuestWaitReset=0;
    if(!s->comboQuestWaitReset && hits>0 && combo>s->quests[3].progress){
        s->quests[3].progress=min(combo,s->quests[3].target);
        if(s->quests[3].progress>=s->quests[3].target){
            s->comboQuestWaitReset=1;
            completeQuest(s,3,p);
        }else saveQuests(s);
    }
    float *hp=(float*)(p+0x180);
    if(!(*hp>0))return;
    ULONGLONG now=GetTickCount64();
    int activeNow=(now<s->activeUntil);
    // Leech skill + Rogue Mastery + Assassin Spec (+4%) + Undead race + Rogue Active Skill 2x leech
    unsigned leechEff=effective(s->skills[1])
        +(s->cls==CLS_ROGUE?effective(s->skills[4])/2:0)
        +(s->cls==CLS_ROGUE && s->spec==0?200u:0u)
        +(s->race==RACE_UNDEAD?250u:0u);
    if(activeNow && s->cls==CLS_ROGUE)leechEff=leechEff*2+300;
    if(leechEff && hits && hits<=20 && s->maxHP>*hp){
        float heal=0.0002f*leechEff*max(s->power,s->magic)*hits;
        float capFrac=skillLeechCapFrac(s->skills[1]);
        if(heal>0)*hp+=min(heal,min(s->maxHP-*hp,capFrac*s->maxHP));
    }
    // Critical Milestone: combo hits restore stamina starting at rank 5/10/20
    if(hits && hits<=20){
        float stamGain=critMilestoneStamina(s->skills[0]);
        if(stamGain>0.0f){
            float *stam=(float*)(p+0x9A0);
            if(*stam>=0.0f && *stam<1.0f)*stam=min(1.0f,*stam+stamGain);
        }
    }
    // Real continuous HP Regeneration (points[5] + Water Mage + Orc + Warrior Mastery) — ticks every 250ms!
    unsigned hpRegenBp=min(1200u,s->points[5]*35u)
        +(s->cls==CLS_MAGE && s->spec==1?120u:0u)
        +(s->race==RACE_ORC?50u:0u)
        +(s->cls==CLS_WARRIOR?(effective(s->skills[4])*15u)/100u:0u);
    if(hpRegenBp && s->maxHP>*hp && now-s->lastRegen>=250){
        float heal=s->maxHP*(hpRegenBp*0.0001f)*0.25f;
        if(heal>0.0f)*hp=min(s->maxHP,*hp+heal);
        s->lastRegen=now;
    }
    // Stamina recovery boost: Agility + Ranger Mastery + Ranger Active Skill
    unsigned stamEff=effective(s->skills[2])
        +(s->cls==CLS_RANGER?effective(s->skills[4]):0)
        +(activeNow&&s->cls==CLS_RANGER?400:0);
    if(stamEff && now-s->lastStamina>=200){
        float *stam=(float*)(p+0x9A0);
        if(*stam>0.01f && *stam<1.0f){
            *stam=min(1.0f,*stam+0.000035f*stamEff);
        }
        s->lastStamina=now;
    }
    // Ground sprint pulse: Agility + Ranger Active Skill
    unsigned sprintEff=effective(s->skills[2])+(activeNow&&s->cls==CLS_RANGER?300:0);
    if(sprintEff && now-s->lastDash>=1500 && (*(unsigned*)(p+0x5c)&3)==1){
        float *v=(float*)(p+0x34), *a=(float*)(p+0x40);
        if(v[0]*a[0]+v[1]*a[1]>0 && v[0]*v[0]+v[1]*v[1]>0.01f){
            float boost=1.0f+0.0004f*sprintEff;
            v[0]*=boost;v[1]*=boost;s->lastDash=now;
        }
    }
}

static void reportI(const char *label,int val){
    if(!*diagnostic)return;
    FILE *fp=_wfopen(diagnostic,L"ab");
    if(fp){fprintf(fp,"ThaiRPG 3.9 | %s = %d\n",label,val);fclose(fp);}
}

static int g_xpHudInit;
static float g_xpTargetX,g_xpTargetY,g_goldTargetX,g_goldTargetY;
static ULONGLONG g_xpHudNextCheck;

static float xpAbsF(float x){return x<0.0f?-x:x;}

static int guiNodeWorldXY(BYTE *node,float *outX,float *outY){
    float mat[16]={0};
    if(!node || !g_isGameExe || !g_gameBase)return 0;
    __try {
        if(!*(void**)(node+0x60))return 0;
        typedef void (*LoadMatFn)(void*,float*);
        ((LoadMatFn)(g_gameBase+0x100EE0))(node,mat);
        if(!(mat[12]==mat[12]) || !(mat[13]==mat[13]))return 0;
        *outX=mat[12];
        *outY=mat[13];
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}

static int guiNodeGetLocalXY(BYTE *node,float *outX,float *outY){
    if(!node || !g_isGameExe || !g_gameBase)return 0;
    __try {
        BYTE *tr=*(BYTE**)(node+0x60);
        if(!tr)return 0;
        int frame=*(int*)(tr+0xAC);
        float *vec=*(float**)(tr+0xE0);
        if(!vec || frame<0 || frame>4096)return 0;
        float x=vec[frame*2], y=vec[frame*2+1];
        if(!(x==x) || !(y==y))return 0;
        *outX=x; *outY=y;
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}

static int guiNodeSetLocalXY(BYTE *node,float x,float y){
    if(!node || !g_isGameExe || !g_gameBase)return 0;
    __try {
        BYTE *tr=*(BYTE**)(node+0x60);
        if(!tr)return 0;
        int frame=*(int*)(tr+0xAC);
        float *vec=*(float**)(tr+0xE0);
        if(!vec || frame<0 || frame>4096)return 0;
        vec[frame*2]=x;
        vec[frame*2+1]=y;
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}

static void guiNodeSetParent(BYTE *node,BYTE *newParent){
    if(!node || !newParent || !g_isGameExe || !g_gameBase)return;
    __try {
        if(*(BYTE**)(node+0x40)==newParent)return;
        typedef void (*SetParentFn)(void*,void*);
        ((SetParentFn)(g_gameBase+0x3347F0))(node,newParent);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void repositionXpAndGoldHud(BYTE *game){
    if(retouch || !g_isGameExe || !g_gameBase || !game)return;
    ULONGLONG now=GetTickCount64();
    if(now<g_xpHudNextCheck)return;
    g_xpHudNextCheck=now+500ULL;

    BYTE *hpNode=NULL,*mpNode=NULL,*xpNode=NULL,*goldNode=NULL,*hpParent=NULL;
    __try {
        BYTE *gui=game+0x118;
        hpNode  =*(BYTE**)(gui+0x150);
        mpNode  =*(BYTE**)(gui+0x160);
        xpNode  =*(BYTE**)(gui+0x170);
        goldNode=*(BYTE**)(gui+0x200);
        hpParent=hpNode?*(BYTE**)(hpNode+0x40):NULL;
    }__except(EXCEPTION_EXECUTE_HANDLER){return;}
    if(!hpNode || !mpNode || !xpNode || !hpParent)return;

    float hpLX=0,hpLY=0,mpLX=0,mpLY=0,xpLX=0,xpLY=0,goldLX=0,goldLY=0;
    float hpWX=0,hpWY=0,mpWX=0,mpWY=0,xpWX=0,xpWY=0,goldWX=0,goldWY=0;
    if(!guiNodeGetLocalXY(hpNode,&hpLX,&hpLY) || !guiNodeGetLocalXY(mpNode,&mpLX,&mpLY) || !guiNodeGetLocalXY(xpNode,&xpLX,&xpLY))return;
    guiNodeWorldXY(hpNode,&hpWX,&hpWY);
    guiNodeWorldXY(mpNode,&mpWX,&mpWY);
    guiNodeWorldXY(xpNode,&xpWX,&xpWY);
    int hasGold=(goldNode && guiNodeGetLocalXY(goldNode,&goldLX,&goldLY));
    if(hasGold)guiNodeWorldXY(goldNode,&goldWX,&goldWY);

    if(!g_xpHudInit){
        BYTE *xpP=NULL,*gP=NULL;
        __try { xpP=*(BYTE**)(xpNode+0x40); gP=goldNode?*(BYTE**)(goldNode+0x40):NULL; }
        __except(EXCEPTION_EXECUTE_HANDLER){}
        reportI("hud hp localX",(int)hpLX); reportI("hud hp localY",(int)hpLY);
        reportI("hud mp localX",(int)mpLX); reportI("hud mp localY",(int)mpLY);
        reportI("hud xp localX",(int)xpLX); reportI("hud xp localY",(int)xpLY);
        reportI("hud xp worldX",(int)xpWX); reportI("hud xp worldY",(int)xpWY);
        reportI("hud xp sameParent",xpP==hpParent?1:0);
        if(hasGold){
            reportI("hud gold localX",(int)goldLX); reportI("hud gold localY",(int)goldLY);
            reportI("hud gold worldX",(int)goldWX); reportI("hud gold worldY",(int)goldWY);
            reportI("hud gold sameParent",gP==hpParent?1:0);
        }
        g_xpHudInit=1;
    }else if(xpAbsF(xpLX-g_xpTargetX)<=2.0f && xpAbsF(xpLY-g_xpTargetY)<=2.0f){
        if(!hasGold || (xpAbsF(goldLX-g_goldTargetX)<=2.0f && xpAbsF(goldLY-g_goldTargetY)<=2.0f))return;
    }

    int offX=file[0]?(int)GetPrivateProfileIntW(L"Settings",L"XpBarOffsetX",0,file):0;
    int offY=file[0]?(int)GetPrivateProfileIntW(L"Settings",L"XpBarOffsetY",0,file):0;

    // Reparent XP bar & gold display into the exact same container as HP/MP (gui+0x1A8)
    // so both share identical origin, resolution scaling, and gameplay visibility.
    guiNodeSetParent(xpNode,hpParent);
    if(hasGold)guiNodeSetParent(goldNode,hpParent);

    // Move XP bar right above the HP/MP pair in hpParent's local coordinate space.
    // Cube World world Y is negative downward (-72 top, -851 bottom -> UP is +Y!).
    float midX=(hpLX+mpLX)*0.5f;
    float barY=(hpLY+mpLY)*0.5f;
    // Local Y increases downward, independently of the world matrix.
    float targetXpX=midX+24.0f+(float)offX;
    float targetXpY=barY-52.0f+(float)offY;

    guiNodeSetLocalXY(xpNode,targetXpX,targetXpY);
    g_xpTargetX=targetXpX; g_xpTargetY=targetXpY;
    if(hasGold){
        // Place gold coin cleanly to the left of the XP bar
        float targetGoldX=targetXpX-215.0f;
        float targetGoldY=targetXpY;
        guiNodeSetLocalXY(goldNode,targetGoldX,targetGoldY);
        g_goldTargetX=targetGoldX; g_goldTargetY=targetGoldY;
    }
    static int movedOnce;
    if(!movedOnce){
        movedOnce=1;
        reportI("hud xp setLocalX",(int)targetXpX);
        reportI("hud xp setLocalY",(int)targetXpY);
    }
}

static void *volatile characterWidget;
#include "MiniMap.h"
__declspec(dllexport) int LevelPointsCharacterText(const void *widget,const wchar_t *text,
    size_t len,wchar_t *out,size_t capacity){

    if(!active || !inWorld || !widget || widget!=characterWidget ||
       !text || !len || len>=80 || !out || capacity<96)return 0;
    while(len && text[len-1]==L' ')--len;
    if(!len)return 0;
    wchar_t line[80];wmemcpy(line,text,len);line[len]=0;
    static const wchar_t *labels[]={
        L"พลังชีวิต",L"พลังโจมตี",L"พลังเวท",L"เกราะ",L"ต้านทาน",
        L"คริติคอล",L"ความเร็ว",L"ฟื้นฟู",L"ฟื้นฟูมานา"
    };
    static const wchar_t *english[]={
        L"HIT POINTS",L"ATTACK POWER",L"SPELL POWER",L"ARMOR",L"RESISTANCE",
        L"CRITICAL",L"HASTE",L"REGENERATION",L"MANA GENERATION"
    };
    static const wchar_t *prefix[]={L"เลเวล ",L"LEVEL ",L"LVL ",L"LV "};
    int row=-1;
    for(int i=0;i<4;i++){
        size_t n=wcslen(prefix[i]);
        if(len>n && !_wcsnicmp(line,prefix[i],n) && wcsspn(line+n,L"0123456789")==len-n){row=9;break;}
    }
    for(int i=0;i<9 && row<0;i++)
        if(!wcscmp(line,labels[i])||!_wcsicmp(line,english[i]))row=i;
    if(row<0 || !TryAcquireSRWLockShared(&lock))return 0;
    State snap=state;
    ReleaseSRWLockShared(&lock);
    if(!snap.player||!snap.level)return 0;
    static volatile LONG seen[10];
    if(!InterlockedExchange(&seen[row],1))report("character screen row",row);
    if(row==9){
        if(snap.level>=MAX_LEVEL)return swprintf(out,capacity,L"เลเวล %u   MAX",snap.level);
        return swprintf(out,capacity,L"เลเวล %u   EXP %u/%u",snap.level,snap.xp,needed(snap.level));
    }
    int activeNow=(GetTickCount64()<snap.activeUntil);
    unsigned clsH=classStatHundredths(snap.cls,snap.skills[4],row);
    unsigned spcH=specStatHundredths(snap.cls,snap.spec,row);
    unsigned racH=raceStatHundredths(snap.race,snap.isNight,row);
    unsigned actH=activeSkillStatHundredths(snap.cls,activeNow,row);
    unsigned hundredths=0;
    if(row==5){
        hundredths=2*effective(snap.skills[0])+clsH+spcH+racH+actH;
    }else if(row==6){
        double mult=(1.0+0.0004*effective(snap.skills[2]))*(1.0+clsH/10000.0)*(1.0+spcH/10000.0)*(1.0+racH/10000.0)*(1.0+actH/10000.0);
        hundredths=(unsigned)((mult-1.0)*10000.0+0.5);
    }else{
        int statIdx=(row<5)?row:(row==7?5:6);
        double mult=1.0+(statPerPoint[statIdx]*snap.points[statIdx])/100.0;
        if(row==1||row==2)mult*=(1.0+0.01*snap.gems);
        mult*=(1.0+clsH/10000.0)*(1.0+spcH/10000.0)*(1.0+racH/10000.0)*(1.0+actH/10000.0);
        hundredths=(unsigned)((mult-1.0)*10000.0+0.5);
    }
    if(!hundredths)return 0;
    if(hundredths%100)return swprintf(out,capacity,L"%ls (+%u.%02u%%)",labels[row],hundredths/100,hundredths%100);
    return swprintf(out,capacity,L"%ls (+%u%%)",labels[row],hundredths/100);
}

static volatile LONG inventoryCoversMap;
static volatile LONG needCursorRelease,needCursorRestore,hudBlocked;
static void migrateFromRetouchIfNeeded(State *s){
    if(retouch || !s->key[0])return;
    wchar_t test[32]={0};
    GetPrivateProfileStringW(s->key,L"combatV1",L"",test,32,file);
    if(test[0])return;
    GetPrivateProfileStringW(s->key,L"points",L"",test,32,file);
    if(test[0])return;
    const wchar_t *clsPart=wcsstr(s->key,L"-class");
    if(!clsPart)return;
    wchar_t oldKey[80];
    swprintf(oldKey,80,L"Retouch%ls",clsPart);
    unsigned extra=0,xp=0,gems=0;
    unsigned a[7]={0},k[5]={0};
    wchar_t buf[192]={0},pbuf[192]={0},vbuf[64]={0};
    GetPrivateProfileStringW(oldKey,L"combatV1",L"",buf,192,file);
    GetPrivateProfileStringW(oldKey,L"points",L"",pbuf,192,file);
    GetPrivateProfileStringW(oldKey,L"v24",L"",vbuf,64,file);
    if(!buf[0] && !pbuf[0])return;
    swscanf(buf,L"%u,%u,%u",&extra,&xp,&gems);
    swscanf(pbuf,L"%u,%u,%u,%u,%u,%u,%u,%u,%u",a,a+1,a+2,a+3,a+4,k,k+1,k+2,k+3);
    swscanf(vbuf,L"%u,%u,%u",a+5,a+6,k+4);
    unsigned sumP=0,sumK=0;
    for(int i=0;i<7;i++)sumP+=a[i];
    for(int i=0;i<5;i++)sumK+=k[i];
    unsigned minExtra=max(sumP,sumK);
    if(s->base+extra <= minExtra)extra=(minExtra>=s->base)?(minExtra-s->base+1):0;
    wchar_t cbuf[64];
    swprintf(cbuf,64,L"%u,%u,%u",extra,xp,gems);
    WritePrivateProfileStringW(s->key,L"combatV1",cbuf,file);
    if(pbuf[0])WritePrivateProfileStringW(s->key,L"points",pbuf,file);
    if(vbuf[0])WritePrivateProfileStringW(s->key,L"v24",vbuf,file);
}

static void processWorldSelectTick(BYTE *game);

static void tick(Mod *m,BYTE *game){
    BYTE *chat=active && game ? *(BYTE**)(game+0x118+0x280) : NULL;
    LONG isChat=(chat && chat[0x1D8])?1:0;
    InterlockedExchange(&chatActive,isChat);
    if(isChat){InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);}
    if(!active)return;
    processWorldSelectTick(game);
    int inMenu=menuVisible(game);
    BYTE *world=!inMenu?*(BYTE**)(game+8):NULL;
    BYTE *p=world?*(BYTE**)(world+0x448):NULL;
    unsigned level=p&&p[0x958]?(retouch?retouchLevelOnly(p):*(unsigned*)(p+0x144)):0;
    InterlockedExchange(&inventoryCoversMap,inventoryOpen(game));
    updateMiniMap(game,world,level && level<=MAX_LEVEL?p:NULL);
    unsigned night=0;
    if(world){
        __try {
            float wt=*(float*)(world+0x0C);
            if(wt>=0.0f && wt<86400000.0f)night=(wt<21600000.0f || wt>=64800000.0f);
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    State next={0};
    if(p && level && level<=MAX_LEVEL && p[0x958]){
        next.player=p;next.cls=p[0x14c];
        next.spec=p[0x14d]?1u:0u;next.lastGameSpec=next.spec;
        next.race=decodePlayableRace(*(unsigned*)(p+0x64));
        next.isNight=night;next.base=next.level=level;
        int n=retouch?swprintf(next.key,80,L"Retouch-class%u-",p[0x14c]):swprintf(next.key,80,L"slot%d-class%u-",*(int*)(game+0x2264),p[0x14c]);
        for(int i=0;i<16&&p[0x958+i];i++)n+=swprintf(next.key+n,80-n,L"%02X",p[0x958+i]);
    }
    AcquireSRWLockExclusive(&lock);
    if(!next.player){
        if(opened!=PANEL_WORLDS && InterlockedExchange(&opened,PANEL_NONE))InterlockedExchange(&needCursorRestore,1);
        resetVanillaUltWatch();
        g_xWasDown=0;
    }
    int charChanged=(next.player!=state.player || next.cls!=state.cls || wcscmp(next.key,state.key));
    static int vHeld;
    static ULONGLONG lastNovaInput;
    int vDown=g_isGameExe && (GetAsyncKeyState('V')&0x8000);
    int novaRequested=InterlockedExchange(&pendingNova,0) ||
        (vDown && !vHeld && !((GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_MENU))&0x8000));
    vHeld=vDown;
    if(charChanged || next.base!=state.base){
        if(next.player){
            migrateFromRetouchIfNeeded(&next);
            readXP(&next);load(&next);loadHomeRegion(&next);loadNpcQuests(&next);
            if(next.hasSavedSpec){
                // Sync saved specialization directly to real Creature::entity_data.specialization (+0x14D)!
                __try { p[0x14d]=(BYTE)(next.spec?1:0); } __except(EXCEPTION_EXECUTE_HANDLER){}
                next.lastGameSpec=next.spec;
            }
            if(next.key[0] && wcscmp(next.key,cachedStatKey)==0){
                next.maxHP=cachedMaxHP;
                next.power=cachedPower;
                next.magic=cachedMagic;
            }
            next.combo=*(unsigned*)(p+0x70);
            if(charChanged && retouch)syncRetouchLogEOF();
            report("character level",next.level);
        }
        state=next;report("level",next.level);
        if(state.player && !retouch)syncRegionUnlock(&state,p);
        if(state.player && world){
            __try { state.worldSeed=*(int*)(world+0x220); } __except(EXCEPTION_EXECUTE_HANDLER){}
            state.curBiome=queryCurrentBiome(world,state.regX,state.regY);
        }
    }else if(next.player){
        state.isNight=night;
        state.race=next.race;
        if(world){
            __try { state.worldSeed=*(int*)(world+0x220); } __except(EXCEPTION_EXECUTE_HANDLER){}
        }
        // Apply pending specialization switch from [P] directly into real Creature (+0x14D), or detect Guild Master switch!
        LONG spReq=InterlockedExchange(&pendingSpecSync,0);
        if(spReq>0){
            unsigned targetSp=(spReq==2)?1u:0u;
            __try {
                if((p[0x14d]?1u:0u)!=targetSp){
                    p[0x14d]=(BYTE)targetSp;
                    wchar_t msg[180];
                    swprintf(msg,180,L"[ThaiRPG] เปลี่ยนสายอาชีพจริงเป็น: %ls (%ls) แล้ว!",
                             specTitle(state.cls,targetSp),specSubDesc(state.cls,targetSp));
                    queueChat(msg,0.48f,0.95f,1.0f);
                    report("specialization switched",targetSp);
                }
            }__except(EXCEPTION_EXECUTE_HANDLER){}
            state.spec=targetSp;
            state.lastGameSpec=targetSp;
        }else{
            unsigned curGameSp=p[0x14d]?1u:0u;
            if(curGameSp!=state.lastGameSpec){
                state.lastGameSpec=curGameSp;
                state.spec=curGameSp;
                WritePrivateProfileStringW(state.key,L"spec",curGameSp?L"1":L"0",file);
            }
        }
        playerTick(&state,p);
        if(retouch)pollRetouchKills(&state,p);
        else syncRegionUnlock(&state,p);

        // Scan for nearby Town Blacksmith NPC (250ms) and Boss Bar / Mythic Radar / Enrage (250ms)
        ULONGLONG now=GetTickCount64();
        if(now>=state.lastSmithScan){
            state.lastSmithScan=now+250;
            state.nearSmith=findNearbyBlacksmith(world,p,game);
            state.curBiome=queryCurrentBiome(world,state.regX,state.regY);
        }
        if(now>=state.lastNpcFindScan){
            state.lastNpcFindScan=now+250;
            setSpawnBoostWorld(g_activeWorldId);
            scanNearbyQuestNpcs(&state,world,p);
        }
        if(now>=state.lastMobScan){
            state.lastMobScan=now+250;
            scanNearbyMonsters(world,p,state.zoneRing,&state.radar);
            if(g_isGameExe && wsTravelProbe && now>=wsTravelProbe){
                wsTravelProbe=0;
                report("world travel host running",game[0xC38]);
                report("world travel host creatures",(unsigned)*(size_t*)(game+0x6F0+0x48));
                report("world travel client creatures",(unsigned)*(size_t*)(world+0x48));
            }
        }
        nqPollSpeech(&state,game,p);
        nqPollSounds(&state,p);
        if(opened==PANEL_FORGE){
            refreshForgeSnapshot(&state,p);
            if(!state.nearSmith){
                if(InterlockedCompareExchange(&opened,PANEL_NONE,PANEL_FORGE)==PANEL_FORGE){
                    InterlockedExchange(&needCursorRestore,1);
                }
            }
        }
        LONG fSlot=InterlockedExchange(&pendingForgeSlot,-1);
        if(fSlot>=0 && fSlot<FORGE_SLOTS)executeForgeUpgrade(&state,p,(int)fSlot);
    }
    if(next.player){
        repositionXpAndGoldHud(game);
        if(novaRequested && !charChanged && !retouch && g_isGameExe && g_gameBase &&
           !opened && !chatActive && (!owner || GetForegroundWindow()==owner)){
            ULONGLONG inputTime=GetTickCount64();
            if(inputTime-lastNovaInput>=150){
                lastNovaInput=inputTime;
                if(game[0x668] || gameWindowOpenExceptMapOverlay(game,1))
                    report("fire nova blocked by menu",1);
                else {
                    report("fire nova key V",state.level);
                    castNova(&state,world,p,inputTime,(NovaAlloc)(g_gameBase+0x392BAC));
                }
            }
        }
        pollActiveSkillHotkey();
        if(InterlockedExchange(&pendingActiveSkill,0))triggerActiveSkill(&state,p);
        monitorVanillaUltimate(&state,game,p);
    }
    InterlockedExchangePointer(&characterWidget,next.player?*(void**)(game+0x118+0x220):NULL);
    // Keep sampling widget visibility for diagnostics, but never hide the level HUD in-world.
    InterlockedExchange(&hudBlocked,next.player?gameWindowOpenExceptMapOverlay(game,0):1);
    showHud=1;
    InterlockedExchange(&inWorld,next.player!=NULL);
    ReleaseSRWLockExclusive(&lock);

    if(next.player)flushGameEvents(game);
}

static int isLocalPlayer(const BYTE *entity,const BYTE *local){
    if(entity==local)return 1;
    if(entity[0x60]!=PLAYER)return 0;
    uint64_t id=*(const uint64_t*)(entity+8);
    if(id!=*(const uint64_t*)(local+8))return 0;
    if(id && id!=UINT64_MAX)return 1;
    return local[0x958] && entity[0x14c]==local[0x14c] &&
        !strncmp((const char*)entity+0x958,(const char*)local+0x958,16);
}
static void skipped(const char *why,unsigned kind){
    static volatile LONG count;
    if(InterlockedIncrement(&count)<=100)report(why,kind);
}
static void onDeath(Mod *m,BYTE *game,BYTE *target,BYTE *attacker){
    if(!active||retouch||!inWorld)return;
    if(!game||!target||!attacker){skipped("death missing game, target or attacker",0);return;}
    BYTE *world=*(BYTE**)(game+8);
    BYTE *local=world?*(BYTE**)(world+0x448):NULL;
    if(!local){skipped("death before local player",0);return;}
    if(target==attacker||isLocalPlayer(target,local)){skipped("self death",0);return;}
    // Always clear boss enrage cache when any hostile boss dies (even from NPC / environmental damage)
    if(target[0x60]==HOSTILE && (*(const unsigned*)(target+0x80)&(NAMED_BOSS|BOSS|MINI_BOSS))){
        clearBossEnraged(*(const uint64_t*)(target+8));
    }
    if(target[0x60]==PET){skipped("pet target",target[0x60]);return;}
    int byPlayer=isLocalPlayer(attacker,local);
    int byPet=0;
    if(!byPlayer && attacker[0x60]==PET){
        __try {
            int64_t dx=*(const int64_t*)(attacker+0x10)-*(const int64_t*)(local+0x10); if(dx<0)dx=-dx;
            int64_t dy=*(const int64_t*)(attacker+0x18)-*(const int64_t*)(local+0x18); if(dy<0)dy=-dy;
            if(dx<=90LL*65536LL && dy<=90LL*65536LL)byPet=1;
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    if(!byPlayer && !byPet){skipped("other attacker type",attacker[0x60]);return;}
    unsigned amount=killReward(target);
    if(!amount){skipped("excluded target type",target[0x60]);return;}
    AcquireSRWLockExclusive(&lock);
    if(state.player!=local)skipped("player not initialized",0);
    else if(state.level>=MAX_LEVEL){
        skipped("level cap",state.level);
        unsigned r=state.zoneRing;
        MobInfo mi=classifyMonster(target,r);
        tryAwardRarityDrop(local, mi.tier==MOB_MYTHIC, mi.isBoss, r);
    }
    else {
        unsigned r=state.zoneRing;
        MobInfo mi=classifyMonster(target,r);
        uint64_t exp64=(uint64_t)amount*multiplier*zoneExpPct(r)/100u;
        unsigned gemExtra=zoneGemBonus(r);
        int isEliteOrHigher=mCfg.enableAffixes?(mi.tier>=MOB_ELITE):eliteMob(target);
        if(mi.tier==MOB_ELITE){
            exp64=exp64*mCfg.eliteExpPct/100u;
        }else if(mi.tier==MOB_CHAMPION){
            exp64=exp64*mCfg.champExpPct/100u;
            gemExtra+=12;
        }else if(mi.tier==MOB_MYTHIC){
            exp64=exp64*mCfg.mythicExpPct/100u;
            gemExtra+=30;
        }
        exp64=exp64*(isEliteOrHigher||mi.isBoss?NQ_KILL_ELITE_EXP_PCT:NQ_KILL_EXP_PCT)/100u;
        unsigned expAmt=(unsigned)min(10000000ULL,exp64);
        unsigned finalExp=awardKillFull(&state,expAmt,isEliteOrHigher,0,gemExtra);
        if(mi.tier==MOB_CHAMPION){
            unsigned gBonus=(unsigned)min(1000000ULL,(uint64_t)mCfg.champGoldBonus*zoneGoldPct(r)/100u);
            addPlayerGold(local,gBonus);
            wchar_t msg[180];
            swprintf(msg,180,L"[ล่าแชมเปี้ยน!] กำจัดมอนฉายา [%ls] สำเร็จ! (+%u EXP, +%u ทอง)",affixName(mi.affix),finalExp?finalExp:expAmt,gBonus);
            queueChat(msg,0.55f,0.92f,1.0f);
        }else if(mi.tier==MOB_MYTHIC){
            unsigned gBonus=(unsigned)min(1000000ULL,(uint64_t)mCfg.mythicGoldBonus*zoneGoldPct(r)/100u);
            addPlayerGold(local,gBonus);
            wchar_t msg[180];
            swprintf(msg,180,L"[ระดับตำนาน!] กำจัดมอน Mythic สำเร็จ! (+%u EXP, +%u ทอง)",finalExp?finalExp:expAmt,gBonus);
            queueChat(msg,1.0f,0.72f,0.28f);
        }
        advanceQuestKill(&state,local,isEliteOrHigher,mi.isBoss);
        tryAwardRarityDrop(local, mi.tier==MOB_MYTHIC, mi.isBoss, r);
    }
    ReleaseSRWLockExclusive(&lock);
}
static void playerDeath(Mod *m,BYTE *game,BYTE *player,int cause){
    if(retouch||!inWorld||!player)return;
    AcquireSRWLockExclusive(&lock);
    ULONGLONG now=GetTickCount64();
    if(state.player && isLocalPlayer(player,state.player) && now-state.deathTime>2000){
        state.deathTime=now;
        unsigned loss=state.xp/20;
        if(loss && saveProgress(&state,state.level,state.xp-loss,state.gems)){
            state.xp-=loss;state.lost=loss;state.award=0;state.until=now+3000;
            state.levelUntil=0;state.rare=state.elite=0;report("death EXP lost",loss);
        }
    }
    ReleaseSRWLockExclusive(&lock);
}

// Economy Balance (CWSDK 7.3 vt[26] OnGetItemSellingPrice, vt[28] OnItemGetGoldBagValue) + Goblin +15% bonus
static void onSellPrice(Mod *m,void *item,int *price){
    if(!active||retouch||!price||*price<=0)return;
    AcquireSRWLockShared(&lock);
    unsigned luck=effective(state.skills[3]);
    int isGoblin=(state.race==RACE_GOBLIN);
    ReleaseSRWLockShared(&lock);
    double mult=1.5 + 0.00015*luck + (isGoblin?0.15:0.0);
    long long v=(long long)(*price * mult);
    if(v>1000000000LL)v=1000000000LL;
    *price=(int)v;
}
static void onGoldBag(Mod *m,void *item,int *gold){
    if(!active||retouch||!gold||*gold<=0)return;
    AcquireSRWLockShared(&lock);
    unsigned luck=effective(state.skills[3]);
    int isGoblin=(state.race==RACE_GOBLIN);
    unsigned zGold=zoneGoldPct(state.zoneRing);
    ReleaseSRWLockShared(&lock);
    double mult=(1.5 + 0.0002*luck + (isGoblin?0.15:0.0)) * (zGold/100.0);
    long long v=(long long)(*gold * mult);
    if(v>1000000000LL)v=1000000000LL;
    *gold=(int)v;
}

// i: 0=HP, 1=Attack, 2=Spell, 3=Armor, 4=Resist, 5=Crit, 6=Haste, 7=Regen, 8=ManaGen
static void bonus(void *who,float *value,int i){
    if(!active||!value||!who)return;
    int needStore=0;
    float stored=0.0f;
    AcquireSRWLockShared(&lock);
    if(state.player==who){
        static LONG seen[9];
        if(!InterlockedExchange(&seen[i],1))report("stat callback (0-4 base, 5 crit, 6 haste, 7 regen, 8 mana)",i);
        if(i<5 && state.points[i]){
            *value+=statFlatBonus(i,state.points[i]);
            *value*=1.0f+(statPerPoint[i]*0.01f)*state.points[i];
        }
        else if(i==7 && state.points[5])*value*=1.0f+(statPerPoint[5]*0.01f)*state.points[5];
        else if(i==8 && state.points[6])*value*=1.0f+(statPerPoint[6]*0.01f)*state.points[6];
        if(i==1||i==2)*value*=1.0f+0.01f*state.gems;
        int activeNow=(GetTickCount64()<state.activeUntil);
        unsigned clsH=classStatHundredths(state.cls,state.skills[4],i);
        unsigned spcH=specStatHundredths(state.cls,state.spec,i);
        unsigned racH=raceStatHundredths(state.race,state.isNight,i);
        unsigned actH=activeSkillStatHundredths(state.cls,activeNow,i);
        if(i==5){
            float add=0.0002f*effective(state.skills[0])+0.0001f*(clsH+spcH+racH+actH);
            if(add>0 && *value<1.0f)*value=min(1.0f,*value+add);
        }else if(i==6){
            *value*=(1.0f+0.0004f*effective(state.skills[2]))*(1.0f+0.0001f*clsH)*(1.0f+0.0001f*spcH)*(1.0f+0.0001f*racH)*(1.0f+0.0001f*actH);
        }else{
            if(clsH)*value*=1.0f+0.0001f*clsH;
            if(spcH)*value*=1.0f+0.0001f*spcH;
            if(racH)*value*=1.0f+0.0001f*racH;
            if(actH)*value*=1.0f+0.0001f*actH;
        }
        if((i==0 && state.maxHP!=*value)||(i==1 && state.power!=*value)||(i==2 && state.magic!=*value)){
            needStore=1;stored=*value;
        }
    }else if(inWorld && state.player && ((const BYTE*)who)[0x60]==PET){
        if(i<=4 || i==7){
            float petBonus=min(2.0f,0.015f*(state.level>1?state.level-1:0))+0.01f*state.gems;
            *value*=1.0f+petBonus;
        }
    }else if(inWorld && ((const BYTE*)who)[0x60]==HOSTILE){
        applyMonsterStatBonus((const BYTE*)who,value,i,state.zoneRing);
    }
    ReleaseSRWLockShared(&lock);
    if(needStore){
        AcquireSRWLockExclusive(&lock);
        if(state.player==who){
            if(state.key[0] && wcscmp(cachedStatKey,state.key)!=0){
                wcsncpy(cachedStatKey,state.key,79); cachedStatKey[79]=0;
                cachedMaxHP=cachedPower=cachedMagic=0.0f;
            }
            if(i==0){ state.maxHP=stored; if(state.key[0])cachedMaxHP=stored; }
            else if(i==1){ state.power=stored; if(state.key[0])cachedPower=stored; }
            else if(i==2){ state.magic=stored; if(state.key[0])cachedMagic=stored; }
        }
        ReleaseSRWLockExclusive(&lock);
    }
}
#define STAT(name,index) static void name(Mod *m,void *p,float *v){bonus(p,v,index);}
STAT(hp,0) STAT(attack,1) STAT(spell,2) STAT(armor,3) STAT(resist,4) STAT(crit,5) STAT(haste,6) STAT(regen,7) STAT(manaGen,8)

// ============================================================
// USER32.dll IAT Hooks: Free mouse cursor while Panel (P / L / U) is open
// ============================================================
static BOOL    (WINAPI *g_origSetCursorPos)(int,int) = NULL;
static HWND    (WINAPI *g_origSetCapture)(HWND)      = NULL;
static int     (WINAPI *g_origShowCursor)(BOOL)      = NULL;
static HCURSOR (WINAPI *g_origSetCursor)(HCURSOR)    = NULL;
static int g_cursorBoost = 0;

static BOOL WINAPI HookSetCursorPos(int x,int y){
    if(opened)return TRUE;
    return g_origSetCursorPos(x,y);
}
static HWND WINAPI HookSetCapture(HWND h){
    if(opened)return NULL;
    return g_origSetCapture(h);
}
static int WINAPI HookShowCursor(BOOL bShow){
    if(opened && !bShow)return 0;
    return g_origShowCursor(bShow);
}
static HCURSOR WINAPI HookSetCursor(HCURSOR hCur){
    if(opened && !hCur)return g_origSetCursor(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));
    return g_origSetCursor(hCur);
}
static int patchUser32IAT(const char *funcName,void *newFunc,void **outOrig){
    BYTE *base=g_gameBase;
    if(!base)return 0;
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER*)base;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE)return 0;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE)return 0;
    IMAGE_DATA_DIRECTORY impDir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if(!impDir.VirtualAddress)return 0;
    IMAGE_IMPORT_DESCRIPTOR *imp=(IMAGE_IMPORT_DESCRIPTOR*)(base+impDir.VirtualAddress);
    for(;imp->Name;imp++){
        const char *dll=(const char*)(base+imp->Name);
        if(_stricmp(dll,"USER32.dll")!=0 || !imp->OriginalFirstThunk)continue;
        IMAGE_THUNK_DATA64 *oft=(IMAGE_THUNK_DATA64*)(base+imp->OriginalFirstThunk);
        IMAGE_THUNK_DATA64 *ft =(IMAGE_THUNK_DATA64*)(base+imp->FirstThunk);
        for(;oft->u1.AddressOfData;oft++,ft++){
            if(IMAGE_SNAP_BY_ORDINAL64(oft->u1.Ordinal))continue;
            IMAGE_IMPORT_BY_NAME *ibn=(IMAGE_IMPORT_BY_NAME*)(base+oft->u1.AddressOfData);
            if(strcmp((const char*)ibn->Name,funcName)==0){
                DWORD oldProt=0;
                if(!VirtualProtect(&ft->u1.Function,sizeof(void*),PAGE_READWRITE,&oldProt))return 0;
                if(outOrig && !*outOrig)*outOrig=(void*)ft->u1.Function;
                ft->u1.Function=(ULONGLONG)newFunc;
                VirtualProtect(&ft->u1.Function,sizeof(void*),oldProt,&oldProt);
                return 1;
            }
        }
    }
    return 0;
}
static void installCursorHooks(void){
    int h1=patchUser32IAT("SetCursorPos",(void*)HookSetCursorPos,(void**)&g_origSetCursorPos);
    int h2=patchUser32IAT("SetCapture",(void*)HookSetCapture,(void**)&g_origSetCapture);
    int h3=patchUser32IAT("ShowCursor",(void*)HookShowCursor,(void**)&g_origShowCursor);
    int h4=patchUser32IAT("SetCursor",(void*)HookSetCursor,(void**)&g_origSetCursor);
    report("cursor IAT hooks",h1+h2+h3+h4);
}
static void releaseCursorOnUIThread(void){
    InterlockedExchange(&needCursorRestore,0);
    ReleaseCapture();
    ClipCursor(NULL);
    int (*showFn)(BOOL)=g_origShowCursor?g_origShowCursor:ShowCursor;
    HCURSOR (*setFn)(HCURSOR)=g_origSetCursor?g_origSetCursor:SetCursor;
    for(int tries=0;tries<16;tries++){
        int c=showFn(TRUE);
        g_cursorBoost++;
        if(c>=0)break;
    }
    setFn(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));
}
static void restoreCursorOnUIThread(void){
    InterlockedExchange(&needCursorRestore,0);
    int (*showFn)(BOOL)=g_origShowCursor?g_origShowCursor:ShowCursor;
    while(g_cursorBoost>0){showFn(FALSE);g_cursorBoost--;}
}

// ============================================================
// Cube World Native Voxel-Style UI Panels (P / L / U) + HUD
// ============================================================
typedef struct {
    int regionUnlock, enableZones, enableAffixes, enableBossEnrage, showHud, showTracker;
    unsigned killMult;
    unsigned eliteChance, champChance, mythicChance, bossEnrageHpPct;
    int bind3Idx, bind4Idx, bind5Idx;
    WorldGenConfig wg;
} SettingsDraft;

typedef struct {
    WorldRegistry reg;
    int selectedIdx, page, createMode, focusField; // focusField: 0=none, 1=name, 2=seed
    wchar_t newName[40], newSeedStr[16];
    WorldGenConfig newWg;
    int deleteConfirmIdx;
    ULONGLONG deleteConfirmUntil;
    int switching;
    wchar_t statusMsg[96];
    wchar_t charSummary[96];
    int fromSource; // 0=startmenu, 1=charselect, 2=charcreate
    int selectedSlot;
    int caretOn;
    int lastClickIdx;
    ULONGLONG lastClickMs;
} WorldSelectUI;

typedef struct {
    State initial, draft;
    SettingsDraft cfg;
    WorldSelectUI ws;
    int hover, mx, my, showMouse, failed, mode, step;
} Panel;

typedef struct {
    int mode, step;
    unsigned level,cls,spec,race,isNight,gems,questsDone,nearSmith,zoneRing;
    int gold,worldSeed,curBiome;
    unsigned points[STAT_COUNT];
    unsigned skills[SKILL_COUNT];
    QuestSlot quests[QUEST_COUNT];
    unsigned npcOfferPending,npcQuestCount,npcQuestsDone,npcOfferType;
    unsigned npcQuestType[6];
    HuntStats stats;
    ForgeItemInfo forge[FORGE_SLOTS];
    SettingsDraft cfg;
    int wsCount, wsSel, wsPage, wsCreate, wsFocus, wsDelIdx, wsSwitch, wsCaret;
    unsigned wsHash;
    WorldGenConfig wsNewWg;
    int hover,failed;
} VisualKey;

static unsigned hashWideStr(unsigned h, const wchar_t *s){
    if(!s) return h;
    for(const wchar_t *p = s; *p; p++) h = h * 131u + (unsigned)*p;
    return h;
}
static unsigned hashAsciiStr(unsigned h, const char *s){
    if(!s) return h;
    for(const unsigned char *p = (const unsigned char*)s; *p; p++) h = h * 131u + (unsigned)*p;
    return h;
}

static VisualKey makeVisualKey(const Panel *p){
    VisualKey k;
    memset(&k,0,sizeof k);
    k.mode=p->mode;k.step=p->step;
    k.level=p->draft.level;k.cls=p->draft.cls;k.spec=p->draft.spec;k.race=p->draft.race;
    k.isNight=p->draft.isNight;k.gems=p->draft.gems;
    k.questsDone=p->draft.questsDone;k.nearSmith=p->draft.nearSmith;k.zoneRing=p->draft.zoneRing;
    k.gold=p->draft.gold;k.worldSeed=p->draft.worldSeed;k.curBiome=p->draft.curBiome;
    memcpy(k.points,p->draft.points,sizeof k.points);
    memcpy(k.skills,p->draft.skills,sizeof k.skills);
    memcpy(k.quests,p->draft.quests,sizeof k.quests);
    k.npcOfferPending=p->draft.npcOfferPending;k.npcQuestCount=p->draft.npcQuestCount;
    k.npcQuestsDone=p->draft.npcQuestsDone;k.npcOfferType=p->draft.npcOfferType;
    memcpy(k.npcQuestType,p->draft.npcQuestType,sizeof k.npcQuestType);
    k.stats=p->draft.stats;
    memcpy(k.forge,p->draft.forge,sizeof k.forge);
    k.cfg=p->cfg;
    if(p->mode==PANEL_WORLDS){
        const WorldSelectUI *ws=&p->ws;
        k.wsCount=ws->reg.count; k.wsSel=ws->selectedIdx; k.wsPage=ws->page;
        k.wsCreate=ws->createMode; k.wsFocus=ws->focusField;
        k.wsDelIdx=ws->deleteConfirmIdx; k.wsSwitch=ws->switching; k.wsCaret=ws->caretOn;
        k.wsNewWg=ws->newWg;
        unsigned h=2166136261u;
        h=hashAsciiStr(h,ws->reg.activeId);
        h=hashWideStr(h,ws->newName);
        h=hashWideStr(h,ws->newSeedStr);
        h=hashWideStr(h,ws->statusMsg);
        h=hashWideStr(h,ws->charSummary);
        for(int i=0;i<ws->reg.count;i++){
            h=hashAsciiStr(h,ws->reg.worlds[i].id);
            h=hashWideStr(h,ws->reg.worlds[i].name);
            h=h*131u + ws->reg.worlds[i].seed + ws->reg.worlds[i].biomeMode*17u;
        }
        k.wsHash=h;
    }
    k.hover=p->hover;k.failed=p->failed;
    return k;
}

#define W  764
#define H  614
#define QW 764
#define QH 700
#define FW 764
#define FH 524
#define SW 764
#define SH 614
#define WW 764
#define WH 614
#define INK      RGB(0,0,0)
#define EDGE     RGB(238,246,255)
#define EDGE_SH  RGB(128,154,186)
#define EDGE_DK  RGB(84,100,120)
#define GOLD     RGB(255,222,88)
#define ALPHA_OR RGB(255,186,92)
#define OLIVE    RGB(224,202,110)
#define WHITE    RGB(248,252,255)
#define MUTE     RGB(168,192,214)
#define MINT     RGB(116,248,142)
#define CYAN     RGB(98,228,255)
#define CORAL    RGB(255,126,132)

#define VOID_BG  RGB(2,1,3)
#define CW_GLASS RGB(1,2,3)
#define CW_INSET RGB(1,3,2)
#define CW_SLOT  RGB(3,2,1)
#define CW_HDR   RGB(3,1,2)

static unsigned resolveAlphaPixel(unsigned c){
    if(c==0x020103)return 0x00000000u;
    if((c>>8)==0x0102u){
        unsigned lo=c&0xFFu;
        if(lo>=16u && lo<=31u){
            unsigned t=lo-16u;
            unsigned a=0xDCu - (t*12u)/15u;
            unsigned r=15u - (t*9u)/15u;
            unsigned g=23u - (t*13u)/15u;
            unsigned b=36u - (t*20u)/15u;
            return (a<<24)|(r<<16)|(g<<8)|b;
        }
        if(lo==3u)return 0xD60A101Au;
    }
    if(c==0x010302)return 0xDE0E1622u;
    if(c==0x030201)return 0xEE162232u;
    if(c==0x030102)return 0xEC18263Au;
    return c|0xFF000000u;
}

static void box(HDC dc,int x,int y,int w,int h,COLORREF c){
    if(w<=0||h<=0)return;
    RECT r={x,y,x+w,y+h};SetDCBrushColor(dc,c);FillRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void label(HDC dc,int x,int y,int w,int h,const wchar_t *text,COLORREF color,UINT align){
    RECT r={x,y,x+w,y+h};UINT f=align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX;
    static const int off[4][2]={{-1,0},{1,0},{0,-1},{0,1}};
    SetTextColor(dc,INK);
    for(int i=0;i<4;i++){
        RECT o=r;OffsetRect(&o,off[i][0],off[i][1]);DrawTextW(dc,text,-1,&o,f);
    }
    SetTextColor(dc,color);DrawTextW(dc,text,-1,&r,f);
}
static void labelWrap(HDC dc,int x,int y,int w,int h,const wchar_t *text,COLORREF color){
    RECT r={x,y,x+w,y+h};UINT f=DT_LEFT|DT_TOP|DT_WORDBREAK|DT_NOPREFIX;
    static const int off[4][2]={{-1,0},{1,0},{0,-1},{0,1}};
    SetTextColor(dc,INK);
    for(int i=0;i<4;i++){
        RECT o=r;OffsetRect(&o,off[i][0],off[i][1]);DrawTextW(dc,text,-1,&o,f);
    }
    SetTextColor(dc,color);DrawTextW(dc,text,-1,&r,f);
}
static int measureWrapH(HDC dc,int w,const wchar_t *text){
    RECT r={0,0,w,0};
    DrawTextW(dc,text,-1,&r,DT_LEFT|DT_TOP|DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
    return r.bottom-r.top;
}
static void stepBox(HDC d,int x,int y,int w,int h,int cut,COLORREF color){
    box(d,x+cut,y,w-2*cut,h,color);
    box(d,x,y+cut,w,h-2*cut,color);
}
// Polished Cube World Voxel Window: stepped black -> beveled silver-white -> black -> translucent navy glass gradient
static void alphaFrame(HDC d,int x,int y,int w,int h,COLORREF edge,COLORREF fill){
    stepBox(d,x,y,w,h,3,INK);
    stepBox(d,x+2,y+2,w-4,h-4,2,edge);
    box(d,x+5,y+h-4,w-10,2,lerpRGB(edge,INK,3,8)); // subtle bottom bevel shade
    stepBox(d,x+4,y+4,w-8,h-8,1,INK);
    if(fill==CW_GLASS)glassGrad(d,x+6,y+6,w-12,h-12);
    else box(d,x+6,y+6,w-12,h-12,fill);
    box(d,x+6,y+6,w-12,1,RGB(78,108,148)); // crisp inner specular highlight
}
static void cwFrame(HDC d,int x,int y,int w,int h,COLORREF edge,COLORREF fill){
    alphaFrame(d,x,y,w,h,edge,fill);
}
static void insetTray(HDC d,int x,int y,int w,int h,COLORREF border){
    box(d,x,y,w,h,INK);
    box(d,x+1,y+1,w-2,h-2,border);
    box(d,x+2,y+2,w-4,h-4,CW_INSET);
    box(d,x+2,y+2,w-4,1,RGB(34,50,74));
}

static int useThai;
static wchar_t thaiFontFace[64];
static unsigned rdBE16(const BYTE *p){return ((unsigned)p[0]<<8)|p[1];}
static unsigned rdBE32(const BYTE *p){return ((unsigned)p[0]<<24)|((unsigned)p[1]<<16)|((unsigned)p[2]<<8)|p[3];}
static int readTtfFamilyName(const wchar_t *path,wchar_t *out,size_t cap){
    if(!path||!out||cap<2)return 0;
    out[0]=0;
    FILE *f=_wfopen(path,L"rb");
    if(!f)return 0;
    BYTE hdr[12];
    if(fread(hdr,1,12,f)!=12){fclose(f);return 0;}
    unsigned numTables=rdBE16(hdr+4);
    if(numTables==0||numTables>256){fclose(f);return 0;}
    unsigned nameOff=0,nameLen=0;
    for(unsigned i=0;i<numTables;i++){
        BYTE rec[16];
        if(fread(rec,1,16,f)!=16)break;
        if(memcmp(rec,"name",4)==0){
            nameOff=rdBE32(rec+8);
            nameLen=rdBE32(rec+12);
            break;
        }
    }
    if(!nameOff||nameLen<6||nameLen>512*1024){fclose(f);return 0;}
    BYTE *tbl=(BYTE*)malloc(nameLen);
    if(!tbl){fclose(f);return 0;}
    int ok=0;
    if(fseek(f,(long)nameOff,SEEK_SET)==0 && fread(tbl,1,nameLen,f)==nameLen){
        unsigned count=rdBE16(tbl+2);
        unsigned strOff=rdBE16(tbl+4);
        int bestPri=0;
        for(unsigned i=0;i<count && 6+(i+1)*12<=nameLen;i++){
            const BYTE *r=tbl+6+i*12;
            unsigned pid=rdBE16(r), eid=rdBE16(r+2), lid=rdBE16(r+4), nid=rdBE16(r+6);
            unsigned slen=rdBE16(r+8), soff=rdBE16(r+10);
            if(nid!=1 || !slen || strOff+soff+slen>nameLen)continue;
            int pri=0;
            if(pid==3 && (eid==1||eid==10) && (slen%2)==0)pri=(lid==0x0409)?3:2;
            else if(pid==1 && eid==0)pri=1;
            if(pri<=bestPri)continue;
            const BYTE *sp=tbl+strOff+soff;
            size_t n=0;
            if(pid==3){
                size_t chars=slen/2;
                if(chars>=cap)chars=cap-1;
                for(size_t k=0;k<chars;k++){
                    wchar_t ch=(wchar_t)rdBE16(sp+k*2);
                    if(!ch)break;
                    out[n++]=ch;
                }
            }else{
                size_t chars=slen;
                if(chars>=cap)chars=cap-1;
                for(size_t k=0;k<chars;k++){
                    if(!sp[k]||sp[k]>=0x80)break;
                    out[n++]=(wchar_t)sp[k];
                }
            }
            if(n>0){out[n]=0;bestPri=pri;ok=1;}
        }
    }
    free(tbl);
    fclose(f);
    return ok;
}
static int loadThaiFont(const wchar_t *path){
    thaiFontFace[0]=0;
    if(AddFontResourceExW(path,FR_PRIVATE,NULL)<=0){useThai=0;return 0;}
    if(!readTtfFamilyName(path,thaiFontFace,64)){useThai=0;return 0;}
    useThai=1;
    return 1;
}
enum { FONT_TITLE=0, FONT_HUD16=1, FONT_NORMAL=2, FONT_SMALL=3, FONT_TINY=4, FONT_COUNT=5 };
static HFONT cachedFonts[FONT_COUNT];
static int cachedFontThai = -1;
static wchar_t cachedFontFace[64];
static HFONT getFont(int idx){
    static const int sizes[FONT_COUNT]={17,15,14,13,11};
    const wchar_t *face=(useThai && thaiFontFace[0])?thaiFontFace:L"Leelawadee UI";
    if(cachedFontThai!=useThai || wcscmp(cachedFontFace,face)!=0){
        for(int i=0;i<FONT_COUNT;i++){if(cachedFonts[i]){DeleteObject(cachedFonts[i]);cachedFonts[i]=NULL;}}
        cachedFontThai=useThai;
        wcsncpy(cachedFontFace,face,63);cachedFontFace[63]=0;
    }
    if(!cachedFonts[idx]){
        cachedFonts[idx]=CreateFontW(-sizes[idx],0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
    }
    return cachedFonts[idx];
}

static void alphaArrow(HDC d,int x,int y,int unlocked){
    COLORREF c=unlocked?GOLD:EDGE_DK;
    COLORREF hi=unlocked?WHITE:RGB(130,144,160);
    box(d,x,y+5,9,4,INK);
    box(d,x+6,y+1,3,12,INK);
    box(d,x+8,y+3,3,8,INK);
    box(d,x+10,y+5,3,4,INK);
    box(d,x+1,y+6,7,2,c);
    box(d,x+7,y+3,2,8,c);
    box(d,x+9,y+5,2,4,c);
    box(d,x+11,y+6,1,2,hi);
    box(d,x+1,y+6,7,1,hi);
}

// Glossy Beveled Cube World Voxel Tile with 16x16 outlined sprite & readable corner badge
static void alphaTile(HDC d,int x,int y,int sz,int iconId,COLORREF bgTop,COLORREF bgBot,int hot,int locked,int activeSpec,int silhouette,const wchar_t *numText,const wchar_t *topBadge){
    COLORREF edge=hot?GOLD:activeSpec?CYAN:locked?EDGE_DK:EDGE;
    stepBox(d,x,y,sz,sz,2,INK);
    stepBox(d,x+2,y+2,sz-4,sz-4,1,edge);
    box(d,x+4,y+4,sz-8,sz-8,INK);
    int ix=x+5, iy=y+5, isz=sz-10;
    if(silhouette){
        vGrad(d,ix,iy,isz,isz,RGB(28,36,48),RGB(14,18,26));
    }else if(locked){
        vGrad(d,ix,iy,isz,isz,RGB(52,60,72),RGB(30,36,44));
    }else{
        vGrad(d,ix,iy,isz,isz,bgTop,bgBot);
        // Glossy inner top highlight + bottom shade bevel
        box(d,ix,iy,isz,2,lerpRGB(bgTop,WHITE,4,10));
        box(d,ix,iy,2,isz,lerpRGB(bgTop,WHITE,2,10));
        box(d,ix,iy+isz-2,isz,2,lerpRGB(bgBot,INK,4,10));
        box(d,ix+isz-2,iy,2,isz,lerpRGB(bgBot,INK,3,10));
    }
    int unit=(sz>=62)?3:2;
    icon16(d,x+sz/2,y+sz/2,iconId,unit,silhouette);
    if(topBadge && *topBadge){
        SelectObject(d,getFont(FONT_TINY));
        box(d,x+4,y+4,24,13,RGB(12,16,24));
        label(d,x+4,y+3,24,14,topBadge,GOLD,DT_CENTER);
    }
    if(numText && *numText){
        SelectObject(d,getFont(FONT_TINY));
        int len=(int)wcslen(numText);
        int bw=max(18,min(sz-8,len*7+8));
        int bx=x+sz-bw-4, by=y+sz-18;
        box(d,bx-1,by-1,bw+2,15,INK);
        box(d,bx,by,bw,13,RGB(14,20,30));
        label(d,bx,by-1,bw,14,numText,hot?GOLD:WHITE,DT_CENTER);
    }
}

// Symmetrical 4-Column Grid inside Left Panel (w=368): colX = {29, 113, 197, 281}, tile = 58x56
static const int gridColX[4]={29, 113, 197, 281};
// Stat tiles: Row 1 (y=238): HP(0), Armor(3), Resist(4), Regen(5); Row 2 (y=313): Atk(1), Spell(2), Mana(6) [+ Gem at col 3]
static const int statTileX[STAT_COUNT]={29, 29, 113, 113, 197, 281, 197};
static const int statTileY[STAT_COUNT]={238, 313, 313, 238, 238, 238, 313};
static const wchar_t *statShort[STAT_COUNT]={L"พลังชีวิต",L"โจมตี",L"พลังเวท",L"เกราะ",L"ต้านทาน",L"ฟื้นเลือด",L"ฟื้นมานา"};
static const COLORREF statTop[STAT_COUNT]={
    RGB(218,58,76),  // 0 HP
    RGB(224,132,48), // 1 Atk
    RGB(154,78,232), // 2 Spell
    RGB(118,140,174),// 3 Armor
    RGB(52,152,238), // 4 Resist
    RGB(54,186,102), // 5 Regen
    RGB(48,136,232)  // 6 Mana
};
static const COLORREF statBot[STAT_COUNT]={
    RGB(118,22,34),
    RGB(122,60,18),
    RGB(76,30,136),
    RGB(56,68,90),
    RGB(22,74,142),
    RGB(22,94,48),
    RGB(20,64,134)
};
// Skills: Row 3 (y=418): Crit(0)->Leech(1) | Mastery(4) + Ult(col3); Row 4 (y=493): Agility(2)->Luck(3) | Pet(col2) + Race(col3)
static const int skillTileX[SKILL_COUNT]={29, 113, 29, 113, 197};
static const int skillTileY[SKILL_COUNT]={418, 418, 493, 493, 418};
static const wchar_t *skillShort[4]={L"คริติคอล",L"ดูดเลือด",L"คล่องตัว",L"โชคลาภ"};
static const COLORREF skillTop[SKILL_COUNT]={
    RGB(62,172,246), // 0 Crit
    RGB(224,58,92),  // 1 Leech
    RGB(56,192,214), // 2 Agility
    RGB(226,174,42), // 3 Luck
    RGB(156,82,234)  // 4 Mastery
};
static const COLORREF skillBot[SKILL_COUNT]={
    RGB(24,86,154),
    RGB(118,20,42),
    RGB(22,96,118),
    RGB(122,82,14),
    RGB(78,32,138)
};

static int hitTabs(int x,int y){
    if(y>=64 && y<90){
        if(x>=12  && x<95)  return CMD_TAB_STATUS;
        if(x>=99  && x<182) return CMD_TAB_QUESTS;
        if(x>=186 && x<269) return CMD_TAB_FORGE;
        if(x>=273 && x<356) return CMD_TAB_SETTINGS;
    }
    return 0;
}

static int hitStatus(int x,int y){
    if(x<0||x>=W||y<0||y>=H)return 0;
    int t=hitTabs(x,y); if(t)return t;
    // Top 2 Specialization Cards
    if(y>=98 && y<170){
        if(x>=12 && x<180)return CMD_SPEC_0;
        if(x>=188 && x<356)return CMD_SPEC_1;
    }
    // Bulk step bar + AUTO
    if(y>=178 && y<204){
        if(x>=12 && x<58)return CMD_STEP_1;
        if(x>=62 && x<108)return CMD_STEP_5;
        if(x>=112 && x<162)return CMD_STEP_10;
        if(x>=166 && x<216)return CMD_STEP_50;
        if(x>=220 && x<276)return CMD_STEP_MAX;
        if(x>=280 && x<356)return CMD_AUTO;
    }
    // 7 Stat tiles (58x56 + label)
    for(int i=0;i<STAT_COUNT;i++){
        if(x>=statTileX[i]-4 && x<statTileX[i]+62 && y>=statTileY[i] && y<statTileY[i]+72)return i+1;
    }
    // Gem showcase tile (Row 2 Col 3)
    if(x>=277 && x<343 && y>=313 && y<385)return CMD_GEM_INFO;
    // 5 Skill tiles
    for(int i=0;i<SKILL_COUNT;i++){
        if(x>=skillTileX[i]-4 && x<skillTileX[i]+62 && y>=skillTileY[i] && y<skillTileY[i]+72)return 20+i;
    }
    // Ultimate [X] (Row 3 Col 3), Pet (Row 4 Col 2), Race (Row 4 Col 3)
    if(x>=277 && x<343 && y>=418 && y<490)return CMD_ULT_INFO;
    if(x>=193 && x<259 && y>=493 && y<565)return CMD_PET_INFO;
    if(x>=277 && x<343 && y>=493 && y<565)return CMD_RACE_INFO;
    // Bottom actions
    if(y>=574 && y<604){
        if(x>=12 && x<120)return CMD_RESET;
        if(x>=128 && x<238)return CMD_CANCEL;
        if(x>=246 && x<356)return CMD_CONFIRM;
    }
    return 0;
}
static int hitQuest(int x,int y){
    if(x<0||x>=QW||y<0||y>=QH)return 0;
    int t=hitTabs(x,y); if(t)return t;
    if(y>=98 && y<132){
        if(x>=12 && x<180)return CMD_NQ_ACCEPT;
        if(x>=188 && x<356)return CMD_NQ_DECLINE;
    }
    for(int i=0;i<QUEST_COUNT;i++){
        int cy=268+i*58;
        if(x>=12 && x<356 && y>=cy && y<cy+54)return CMD_QROW_BASE+i;
    }
    if(y>=654 && y<686){
        if(x>=12 && x<180)return CMD_QREROLL;
        if(x>=188 && x<356)return CMD_QCLOSE;
    }
    return 0;
}
static int hitForge(int x,int y){
    if(x<0||x>=FW||y<0||y>=FH)return 0;
    int t=hitTabs(x,y); if(t)return t;
    for(int i=0;i<FORGE_SLOTS;i++){
        int col=i%3, row=i/3;
        int cx=20+col*112, cy=104+row*118;
        if(x>=cx && x<cx+104 && y>=cy && y<cy+98)return CMD_FORGE_BASE+i;
    }
    if(y>=476 && y<508 && x>=12 && x<356)return CMD_FCLOSE;
    return 0;
}

static int hitSettings(int x,int y){
    if(x<0||x>=SW||y<0||y>=SH)return 0;
    int t=hitTabs(x,y); if(t)return t;
    // Left Tray 1: Core toggles (3 rows x 2 cols)
    if(y>=124 && y<150){ if(x>=18&&x<180)return CMD_CFG_REGION; if(x>=188&&x<350)return CMD_CFG_ZONES; }
    if(y>=154 && y<180){ if(x>=18&&x<180)return CMD_CFG_AFFIX;  if(x>=188&&x<350)return CMD_CFG_ENRAGE; }
    if(y>=184 && y<210){ if(x>=18&&x<180)return CMD_CFG_HUD;    if(x>=188&&x<350)return CMD_CFG_TRACKER; }
    // EXP multiplier buttons
    if(y>=218 && y<244){
        if(x>=92  && x<152) return CMD_CFG_EXP1;
        if(x>=158 && x<218) return CMD_CFG_EXP2;
        if(x>=224 && x<284) return CMD_CFG_EXP3;
        if(x>=290 && x<350) return CMD_CFG_EXP5;
    }
    // Left Tray 2: Monster chances & Boss Enrage steppers
    static const int monCmds[4][2]={
        {CMD_CFG_ELITE_DEC,CMD_CFG_ELITE_INC},
        {CMD_CFG_CHAMP_DEC,CMD_CFG_CHAMP_INC},
        {CMD_CFG_MYTHIC_DEC,CMD_CFG_MYTHIC_INC},
        {CMD_CFG_ENRAGE_DEC,CMD_CFG_ENRAGE_INC}
    };
    for(int i=0;i<4;i++){
        int ry=286+i*30;
        if(y>=ry && y<ry+24){
            if(x>=220 && x<248)return monCmds[i][0];
            if(x>=318 && x<346)return monCmds[i][1];
            if(x>=248 && x<318)return monCmds[i][1]; // wheel/click area
        }
    }
    // Left Tray 3: Mouse 3/4/5 binds
    static const int mCmds[3][2]={
        {CMD_CFG_M3_PREV,CMD_CFG_M3_NEXT},
        {CMD_CFG_M4_PREV,CMD_CFG_M4_NEXT},
        {CMD_CFG_M5_PREV,CMD_CFG_M5_NEXT}
    };
    for(int i=0;i<3;i++){
        int ry=444+i*38;
        if(y>=ry && y<ry+28){
            if(x>=138 && x<164)return mCmds[i][0];
            if(x>=320 && x<346)return mCmds[i][1];
            if(x>=164 && x<320)return mCmds[i][1]; // click value advances
        }
    }
    // Left bottom buttons
    if(y>=574 && y<604){
        if(x>=12  && x<120) return CMD_CFG_RESET;
        if(x>=128 && x<238) return CMD_CANCEL;
        if(x>=246 && x<356) return CMD_CFG_SAVE;
    }
    // Right Floating Panel: Read-only World Info (WorldGen is managed in World Manager)
    if(y>=526 && y<560 && x>=406 && x<740)return CMD_CFG_OPEN_WORLDS;
    return 0;
}

static void alphaBtn(HDC d,int x,int y,int w,int h,const wchar_t *s,int hot,int activeOn,int primary,int disabled){
    COLORREF edge=disabled?EDGE_DK:hot?GOLD:activeOn?GOLD:primary?MINT:EDGE;
    COLORREF top =disabled?RGB(24,30,38):activeOn?RGB(46,126,208):hot?RGB(118,92,28):primary?RGB(34,116,66):RGB(38,52,74);
    COLORREF bot =disabled?RGB(14,18,24):activeOn?RGB(22,68,128):hot?RGB(64,48,14):primary?RGB(18,64,36):RGB(20,30,44);
    COLORREF txt =disabled?EDGE_DK:hot?GOLD:activeOn?WHITE:primary?RGB(218,255,224):WHITE;
    stepBox(d,x,y,w,h,2,INK);
    stepBox(d,x+2,y+2,w-4,h-4,1,edge);
    box(d,x+4,y+4,w-8,h-8,INK);
    vGrad(d,x+5,y+5,w-10,h-10,top,bot);
    if(!disabled)box(d,x+5,y+5,w-10,1,lerpRGB(top,WHITE,3,10));
    label(d,x,y-1,w,h,s,txt,DT_CENTER);
}

static void drawPanelHeader(HDC d,int w,int iconId,COLORREF accTop,COLORREF accBot,const wchar_t *titleTxt,const wchar_t *subTxt,const wchar_t *rLine1,COLORREF rCol1,const wchar_t *rLine2,COLORREF rCol2){
    vGrad(d,6,6,w-12,52,RGB(26,42,68),RGB(12,20,34));
    box(d,6,6,w-12,2,RGB(78,112,158));
    box(d,6,57,w-12,2,RGB(44,68,100));
    alphaTile(d,12,11,42,iconId,accTop,accBot,0,0,0,0,NULL,NULL);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,60,11,rLine1?178:(w-74),22,titleTxt,GOLD,DT_LEFT);
    SelectObject(d,getFont(FONT_TINY));
    label(d,60,35,rLine1?178:(w-74),18,subTxt,CYAN,DT_LEFT);
    if(rLine1){
        SelectObject(d,getFont(FONT_TINY));
        label(d,w-132,12,118,18,rLine1,rCol1,DT_RIGHT);
    }
    if(rLine2){
        SelectObject(d,getFont(FONT_TINY));
        label(d,w-132,33,118,18,rLine2,rCol2,DT_RIGHT);
    }
}

static void drawTopTabs(HDC d,const Panel *p,int curMode){
    SelectObject(d,getFont(FONT_TINY));
    alphaBtn(d,12, 64,83,26,L"[P] สกิล",   p->hover==CMD_TAB_STATUS,  curMode==PANEL_STATUS,  0,0);
    alphaBtn(d,99, 64,83,26,L"[L] เควส",   p->hover==CMD_TAB_QUESTS,  curMode==PANEL_QUESTS,  0,0);
    alphaBtn(d,186,64,83,26,L"[U] ตีบวก",  p->hover==CMD_TAB_FORGE,   curMode==PANEL_FORGE,   0,!p->draft.nearSmith && curMode!=PANEL_FORGE);
    alphaBtn(d,273,64,83,26,L"[O] ตั้งค่า",p->hover==CMD_TAB_SETTINGS,curMode==PANEL_SETTINGS,0,0);
}

// Dynamic Auto-Height Voxel Tooltip — tightly hugs content with zero empty dead space!
static void drawAlphaTooltip(HDC d,int x,int y,int w,int iconId,COLORREF accTop,COLORREF accBot,
    const wchar_t *titleTxt,const wchar_t *descTxt,
    const wchar_t *curHdr,const wchar_t *curTxt,
    const wchar_t *nextHdr,const wchar_t *nextTxt,
    const wchar_t *hintTxt){
    int ix=x+16, iw=w-32;
    SelectObject(d,getFont(FONT_SMALL));
    int hDesc=max(20,measureWrapH(d,iw,descTxt));
    int hCur =max(18,measureWrapH(d,iw-16,curTxt));
    int hNxt =max(18,measureWrapH(d,iw-16,nextTxt));
    int totalH=62 + hDesc + 12 + (30+hCur) + 10 + (30+hNxt) + 38;
    if(totalH<220)totalH=220;
    if(totalH>460)totalH=460;

    alphaFrame(d,x,y,w,totalH,accTop,CW_GLASS);
    // Colored top header band with 16x16 icon
    vGrad(d,x+6,y+6,w-12,46,lerpRGB(accTop,RGB(16,24,38),6,10),RGB(12,18,28));
    box(d,x+6,y+52,w-12,2,lerpRGB(accTop,INK,4,10));
    alphaTile(d,x+12,y+10,38,iconId,accTop,accBot,0,0,0,0,NULL,NULL);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,x+58,y+15,w-72,26,titleTxt,CYAN,DT_LEFT);

    int cy=y+60;
    SelectObject(d,getFont(FONT_SMALL));
    labelWrap(d,ix,cy,iw,hDesc+4,descTxt,WHITE);
    cy+=hDesc+12;

    // Current Level Tinted Card
    int cBoxH=28+hCur;
    insetTray(d,ix-2,cy,iw+4,cBoxH,RGB(78,70,40));
    SelectObject(d,getFont(FONT_TINY));
    label(d,ix+8,cy+5,iw-16,16,curHdr,OLIVE,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    labelWrap(d,ix+8,cy+22,iw-16,hCur+4,curTxt,MINT);
    cy+=cBoxH+10;

    // Next Level Tinted Card
    int nBoxH=28+hNxt;
    insetTray(d,ix-2,cy,iw+4,nBoxH,RGB(44,84,116));
    SelectObject(d,getFont(FONT_TINY));
    label(d,ix+8,cy+5,iw-16,16,nextHdr,CYAN,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    labelWrap(d,ix+8,cy+22,iw-16,hNxt+4,nextTxt,WHITE);

    // Bottom Hint Bar
    SelectObject(d,getFont(FONT_TINY));
    label(d,ix,y+totalH-28,iw,18,hintTxt,MUTE,DT_LEFT);
}

static void drawTotalSummary(HDC d,const Panel *p,int x,int y,int w){
    const State *s=&p->draft;
    int h=388;
    alphaFrame(d,x,y,w,h,EDGE,CW_GLASS);
    wchar_t buf[160];
    int ix=x+16, iw=w-32;

    // Header band
    vGrad(d,x+6,y+6,w-12,50,RGB(26,42,68),RGB(12,20,34));
    box(d,x+6,y+56,w-12,2,RGB(44,68,100));
    alphaTile(d,x+12,y+11,40,specIconId(s->cls,s->spec),RGB(54,148,228),RGB(24,72,138),0,0,1,0,NULL,NULL);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,x+58,y+11,iw-118,22,L"สรุปค่าพลังรวม",CYAN,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    swprintf(buf,160,L"Lv.%u/%u",s->level,MAX_LEVEL);
    label(d,x+w-102,y+13,86,20,buf,GOLD,DT_RIGHT);
    SelectObject(d,getFont(FONT_TINY));
    swprintf(buf,160,L"%ls (%ls) • เผ่า%ls • เพชร %u/25",
             classLabel(s->cls),specTitle(s->cls,s->spec),raceLabel(s->race),s->gems);
    label(d,x+58,y+34,w-72,18,buf,ALPHA_OR,DT_LEFT);

    // Spec bonus pill
    insetTray(d,ix-2,y+64,iw+4,26,RGB(44,86,120));
    SelectObject(d,getFont(FONT_TINY));
    swprintf(buf,160,L"สาย%ls: %ls",specTitle(s->cls,s->spec),specSubDesc(s->cls,s->spec));
    label(d,ix+6,y+66,iw-12,22,buf,MINT,DT_CENTER);

    unsigned rowH[9]={0};
    for(int r=0;r<9;r++){
        unsigned clsH=classStatHundredths(s->cls,s->skills[4],r);
        unsigned spcH=specStatHundredths(s->cls,s->spec,r);
        unsigned racH=raceStatHundredths(s->race,s->isNight,r);
        if(r==5)rowH[r]=2*effective(s->skills[0])+clsH+spcH+racH;
        else if(r==6){
            double m=(1.0+0.0004*effective(s->skills[2]))*(1.0+clsH/10000.0)*(1.0+spcH/10000.0)*(1.0+racH/10000.0);
            rowH[r]=(unsigned)((m-1.0)*10000.0+0.5);
        }else{
            int si=(r<5)?r:(r==7?5:6);
            double m=1.0+(statPerPoint[si]*s->points[si])/100.0;
            if(r==1||r==2)m*=(1.0+0.01*s->gems);
            m*=(1.0+clsH/10000.0)*(1.0+spcH/10000.0)*(1.0+racH/10000.0);
            rowH[r]=(unsigned)((m-1.0)*10000.0+0.5);
        }
    }
    unsigned leechH=2*effective(s->skills[1])+(s->cls==CLS_ROGUE?effective(s->skills[4]):0)+(s->cls==CLS_ROGUE&&s->spec==0?400:0)+(s->race==RACE_UNDEAD?500:0);
    unsigned petPct=(unsigned)min(200.0,1.5*(s->level>1?s->level-1:0))+s->gems;
    unsigned exp2H=3*effective(s->skills[3]);

    static const wchar_t *Lnames[6]={L"พลังชีวิต",L"พลังโจมตี",L"พลังเวท",L"เกราะป้องกัน",L"ต้านทานเวท",L"ฟื้นเลือด"};
    static const int Lidx[6]={0,1,2,3,4,7};
    static const wchar_t *Rnames[6]={L"ฟื้นมานา",L"คริติคอล",L"ดูดเลือด",L"ความเร็วตี",L"สัตว์เลี้ยง",L"EXP x2"};
    int colW=(iw-12)/2;
    SelectObject(d,getFont(FONT_SMALL));
    for(int i=0;i<6;i++){
        int ry=y+98+i*36;
        if((i&1)==0)box(d,ix-4,ry-2,iw+8,30,RGB(16,24,36));
        label(d,ix+2,ry,colW-64,24,Lnames[i],MUTE,DT_LEFT);
        swprintf(buf,160,L"+%.1f%%",rowH[Lidx[i]]/100.0);
        label(d,ix+colW-64,ry,64,24,buf,MINT,DT_RIGHT);

        int rx=ix+colW+12;
        label(d,rx+2,ry,colW-64,24,Rnames[i],MUTE,DT_LEFT);
        COLORREF vc=MINT;
        if(i==0){swprintf(buf,160,L"+%.1f%%",rowH[8]/100.0);}
        else if(i==1){swprintf(buf,160,L"+%.1f%%",rowH[5]/100.0);vc=GOLD;}
        else if(i==2){swprintf(buf,160,L"+%.1f%%",leechH/100.0);vc=CORAL;}
        else if(i==3){swprintf(buf,160,L"+%.1f%%",rowH[6]/100.0);vc=CYAN;}
        else if(i==4){swprintf(buf,160,L"+%u%%",petPct);vc=MINT;}
        else{swprintf(buf,160,L"+%.1f%%",exp2H/100.0);vc=GOLD;}
        label(d,rx+colW-64,ry,64,24,buf,vc,DT_RIGHT);
    }

    box(d,ix,y+h-60,iw,2,RGB(44,64,92));
    SelectObject(d,getFont(FONT_TINY));
    swprintf(buf,160,L"โบนัสเผ่า%ls: %ls",raceLabel(s->race),raceDesc(s->race));
    label(d,ix,y+h-52,iw,18,buf,raceColor(s->race),DT_LEFT);
    label(d,ix,y+h-30,iw,18,L"ชี้เมาส์ที่ไทล์เพื่อดูรายละเอียด • หมุนลูกกลิ้งเมาส์ปรับแต้มได้",MUTE,DT_LEFT);
}

static void render(HDC d,Panel *p){
    HFONT normal=getFont(FONT_NORMAL),small=getFont(FONT_SMALL),tiny=getFont(FONT_TINY);
    HGDIOBJ old=SelectObject(d,normal);SetBkMode(d,TRANSPARENT);
    wchar_t buf[200], buf2[96], r1[48], r2[48], num[24];
    int hover=p->hover;
    int step=(p->step>0)?p->step:1;
    unsigned sFree=available(&p->draft);
    unsigned kFree=skillBudget(&p->draft)>skillUsed(&p->draft)?skillBudget(&p->draft)-skillUsed(&p->draft):0;
    unsigned cls=p->draft.cls, spec=p->draft.spec, race=p->draft.race;

    box(d,0,0,W,H,VOID_BG);
    alphaFrame(d,0,0,368,H,EDGE,CW_GLASS);

    // Gradient Header Band
    swprintf(buf,200,L"สเตตัส & สกิล • Lv.%u",p->draft.level);
    swprintf(buf2,96,L"%ls (%ls) • %ls",classLabel(cls),specTitle(cls,spec),raceLabel(race));
    swprintf(r1,48,L"สเตตัสเหลือ: %u",sFree);
    swprintf(r2,48,L"สกิลเหลือ: %u",kFree);
    drawPanelHeader(d,368,specIconId(cls,spec),RGB(58,150,236),RGB(22,72,138),buf,buf2,r1,sFree?MINT:MUTE,r2,kFree?CYAN:MUTE);
    drawTopTabs(d,p,PANEL_STATUS);

    // 2 Side-by-Side Specialization Showcase Cards (y=98..170)
    COLORREF spT0=(cls==CLS_WARRIOR)?RGB(222,88,52):(cls==CLS_RANGER)?RGB(64,178,92):(cls==CLS_MAGE)?RGB(226,84,48):RGB(198,52,76);
    COLORREF spB0=(cls==CLS_WARRIOR)?RGB(118,34,18):(cls==CLS_RANGER)?RGB(24,88,44):(cls==CLS_MAGE)?RGB(118,32,16):RGB(98,20,36);
    COLORREF spT1=(cls==CLS_WARRIOR)?RGB(62,148,232):(cls==CLS_RANGER)?RGB(52,188,208):(cls==CLS_MAGE)?RGB(56,162,242):RGB(52,158,234);
    COLORREF spB1=(cls==CLS_WARRIOR)?RGB(24,68,136):(cls==CLS_RANGER)?RGB(20,92,114):(cls==CLS_MAGE)?RGB(22,78,146):RGB(22,76,138);
    for(unsigned si=0;si<2;si++){
        int cx=si?188:12, cy=98, cw=168, ch=72;
        int isOn=(spec==si), isHot=(hover==(si?CMD_SPEC_1:CMD_SPEC_0));
        COLORREF cEdge=isHot?GOLD:isOn?CYAN:EDGE_DK;
        insetTray(d,cx,cy,cw,ch,cEdge);
        if(isOn)vGrad(d,cx+2,cy+2,cw-4,ch-4,RGB(22,44,72),RGB(12,24,40));
        alphaTile(d,cx+7,cy+8,56,specIconId(cls,si),si?spT1:spT0,si?spB1:spB0,isHot,0,isOn,!isOn,NULL,NULL);
        SelectObject(d,small);
        label(d,cx+68,cy+10,cw-74,20,specTitle(cls,si),isOn?CYAN:WHITE,DT_LEFT);
        SelectObject(d,tiny);
        label(d,cx+68,cy+30,cw-74,16,isOn?L"★ กำลังใช้งาน":L"คลิกเพื่อสลับ",isOn?MINT:MUTE,DT_LEFT);
        // Short bonus indicator
        const wchar_t *shortTag=L"2 โบนัสสาย";
        if(cls==CLS_WARRIOR)shortTag=si?L"HP+10 เกราะ+10":L"โจมตี+8 เร็ว+8";
        else if(cls==CLS_RANGER)shortTag=si?L"เร็ว+10 มานา+12":L"โจมตี+8 คริ+5";
        else if(cls==CLS_MAGE)shortTag=si?L"ฟื้น+12 มานา+12":L"เวท+8 คริ+5";
        else if(cls==CLS_ROGUE)shortTag=si?L"เร็ว+10 เกราะ+8":L"คริ+5 ดูดเลือด+4";
        label(d,cx+68,cy+48,cw-74,16,shortTag,isOn?GOLD:MUTE,DT_LEFT);
    }

    // Bulk Step Multiplier Bar + AUTO (y=178..204)
    SelectObject(d,tiny);
    alphaBtn(d,12,178,46,26,L"x1",  hover==CMD_STEP_1,  step==1,   0,0);
    alphaBtn(d,62,178,46,26,L"x5",  hover==CMD_STEP_5,  step==5,   0,0);
    alphaBtn(d,112,178,50,26,L"x10",hover==CMD_STEP_10, step==10,  0,0);
    alphaBtn(d,166,178,50,26,L"x50",hover==CMD_STEP_50, step==50,  0,0);
    alphaBtn(d,220,178,56,26,L"MAX",hover==CMD_STEP_MAX,step>=9999,0,0);
    alphaBtn(d,280,178,76,26,L"AUTO",hover==CMD_AUTO,   0,         1,!(sFree||kFree));

    // Symmetrical 4x2 Stat Tray (y=212..386)
    insetTray(d,12,212,344,174,RGB(48,68,96));
    vGrad(d,14,214,340,20,RGB(24,38,60),RGB(16,26,42));
    SelectObject(d,tiny);
    label(d,22,215,324,18,L"ค่าสถานะหลัก (คลิกซ้าย + / คลิกขวา - / ลูกกลิ้งเมาส์)",GOLD,DT_LEFT);

    for(int i=0;i<STAT_COUNT;i++){
        swprintf(num,24,L"%u",p->draft.points[i]);
        alphaTile(d,statTileX[i],statTileY[i],58,i,statTop[i],statBot[i],hover==i+1,0,0,0,num,NULL);
        SelectObject(d,tiny);
        label(d,statTileX[i]-8,statTileY[i]+57,74,15,statShort[i],hover==i+1?GOLD:WHITE,DT_CENTER);
    }
    // Row 2 Col 3: Gem Showcase Tile (completes 4x2 symmetry!)
    swprintf(num,24,L"%u/25",p->draft.gems);
    alphaTile(d,281,313,58,IC_GEM,RGB(72,202,246),RGB(24,96,156),hover==CMD_GEM_INFO,0,0,0,num,NULL);
    SelectObject(d,tiny);
    label(d,273,370,74,15,L"อัญมณี",hover==CMD_GEM_INFO?GOLD:CYAN,DT_CENTER);

    // Symmetrical 4x2 Skill Tree & Special Abilities Tray (y=392..566)
    insetTray(d,12,392,344,174,RGB(48,68,96));
    vGrad(d,14,394,340,20,RGB(24,38,60),RGB(16,26,42));
    SelectObject(d,tiny);
    label(d,22,395,324,18,L"สายสกิลติดตัว (ตัน 100) & ความสามารถพิเศษ",ALPHA_OR,DT_LEFT);

    static const int skIcons[SKILL_COUNT]={IC_CRIT,IC_LEECH,IC_AGILITY,IC_LUCK,IC_CROWN};
    unsigned *k=p->draft.skills;
    for(int i=0;i<SKILL_COUNT;i++){
        int locked=((i==1 && !k[0])||(i==3 && !k[2]));
        int ic=(i==4)?(cls==CLS_WARRIOR?IC_SHIELD:cls==CLS_RANGER?IC_AGILITY:cls==CLS_MAGE?IC_ORB:cls==CLS_ROGUE?IC_SWORD:IC_CROWN):skIcons[i];
        swprintf(num,24,L"%u",k[i]);
        alphaTile(d,skillTileX[i],skillTileY[i],58,ic,skillTop[i],skillBot[i],hover==20+i,locked,0,0,num,NULL);
        SelectObject(d,tiny);
        label(d,skillTileX[i]-10,skillTileY[i]+57,78,15,(i==4)?masteryTitle(cls):skillShort[i],hover==20+i?GOLD:locked?MUTE:WHITE,DT_CENTER);
    }
    // Arrows + center divider
    alphaArrow(d,92,439,k[0]>0);
    alphaArrow(d,92,514,k[2]>0);
    box(d,182,420,2,140,RGB(46,66,94));

    // Row 3 Col 3: Active Ultimate [X]
    alphaTile(d,281,418,58,IC_ULT,RGB(168,74,238),RGB(78,24,132),hover==CMD_ULT_INFO,p->draft.level<ACTIVE_UNLOCK_LEVEL,0,0,L"X",L"ULT");
    SelectObject(d,tiny);
    label(d,273,475,74,15,L"ปลุกพลัง",hover==CMD_ULT_INFO?GOLD:MINT,DT_CENTER);

    // Row 4 Col 2: Pet Scaling Tile
    unsigned petPct=(unsigned)min(200.0,1.5*(p->draft.level>1?p->draft.level-1:0))+p->draft.gems;
    swprintf(num,24,L"+%u%%",petPct);
    alphaTile(d,197,493,58,IC_PAW,RGB(196,136,64),RGB(108,62,24),hover==CMD_PET_INFO,0,0,0,num,NULL);
    SelectObject(d,tiny);
    label(d,189,550,74,15,L"สัตว์เลี้ยง",hover==CMD_PET_INFO?GOLD:WHITE,DT_CENTER);

    // Row 4 Col 3: Playable Race Trait Tile
    alphaTile(d,281,493,58,IC_RACE,RGB(56,174,108),RGB(24,88,52),hover==CMD_RACE_INFO,0,0,0,L"เผ่า",NULL);
    SelectObject(d,tiny);
    label(d,273,550,74,15,raceLabel(race),hover==CMD_RACE_INFO?GOLD:raceColor(race),DT_CENTER);

    // Bottom Actions (y=574..604)
    SelectObject(d,small);
    alphaBtn(d,12,574,108,30,L"รีเซ็ต", hover==CMD_RESET,  0,0,0);
    alphaBtn(d,128,574,110,30,L"ยกเลิก",hover==CMD_CANCEL, 0,0,0);
    alphaBtn(d,246,574,110,30,p->failed?L"บันทึกล้ม!":L"ยืนยัน",hover==CMD_CONFIRM,0,1,0);

    // Floating Right Window: Compact Summary (default) OR Dynamic-Height Tooltip (on tile hover)
    int tx=382, ty=44, tw=382;
    if(hover>=1 && hover<=STAT_COUNT){
        int idx=hover-1;
        unsigned cur=p->draft.points[idx];
        unsigned inc=(step>=9999)?max(1u,sFree):(unsigned)step;
        wchar_t tTitle[80],tDesc[180],tCurH[80],tCur[120],tNxtH[80],tNxt[140],tHint[120];
        static const wchar_t *sDescs[STAT_COUNT]={
            L"เพิ่มพลังชีวิตสูงสุดของตัวละคร ทำให้ยืนชนมอนสเตอร์และบอสคลั่งได้นานขึ้น",
            L"เพิ่มพลังโจมตีกายภาพของอาวุธและสกิลโจมตีทุกชนิด",
            L"เพิ่มพลังเวทมนตร์และประสิทธิภาพการฟื้นฟูของสายเวท",
            L"เพิ่มค่าเกราะกายภาพ ลดความเสียหายจากการโจมตีปกติของศัตรูทุกโซน",
            L"เพิ่มค่าต้านทานเวทมนตร์ ลดความเสียหายจากบอสและมอนสาย Arcane",
            L"เร่งอัตราการฟื้นฟูพลังชีวิตอัตโนมัติต่อเนื่องผ่านระบบตัวเกมโดยตรง",
            L"เพิ่มความเร็วสะสมมานา (MP) ให้ใช้ท่าพิเศษคลิกขวาได้บ่อยขึ้น"
        };
        if(idx<5){
            double curFlat=statFlatBonus(idx,cur);
            double nxtFlat=statFlatBonus(idx,cur+inc);
            swprintf(tTitle,80,L"%ls (+%.1f และ +%u%% ต่อแต้ม)",statNames[idx],statFlatBonus(idx,1),statPerPoint[idx]);
            swprintf(tCur,120,L"โบนัสปัจจุบัน: +%.1f คงที่ • +%u%%",curFlat,cur*statPerPoint[idx]);
            swprintf(tNxt,140,L"เมื่ออัป: +%.1f คงที่ • +%u%%",(double)nxtFlat,(cur+inc)*statPerPoint[idx]);
        }else{
            swprintf(tTitle,80,L"%ls (+%u%% ต่อแต้ม)",statNames[idx],statPerPoint[idx]);
            swprintf(tCur,120,L"โบนัสค่าสถานะเพิ่มขึ้น +%u%%",cur*statPerPoint[idx]);
            swprintf(tNxt,140,L"โบนัสจะเพิ่มเป็น +%u%% (เพิ่มอีก +%u%%)",(cur+inc)*statPerPoint[idx],inc*statPerPoint[idx]);
        }
        wcscpy(tDesc,sDescs[idx]);
        swprintf(tCurH,80,L"ระดับปัจจุบัน • %u แต้ม",cur);
        swprintf(tNxtH,80,L"เมื่อกดอัป (+%u แต้ม)",inc);
        if(step>=9999)wcscpy(tHint,L"คลิกซ้าย ลงหมด (MAX) • คลิกขวา คืนช่องนี้ทั้งหมด");
        else swprintf(tHint,120,L"คลิกซ้าย +%d • คลิกขวา -%d • หมุนลูกกลิ้งเมาส์ได้",step,step);
        drawAlphaTooltip(d,tx,ty+110,tw,idx,statTop[idx],statBot[idx],tTitle,tDesc,tCurH,tCur,tNxtH,tNxt,tHint);
    }else if(hover>=20 && hover<20+SKILL_COUNT){
        int si=hover-20;
        unsigned r=k[si];
        unsigned addAmt=(step>=9999)?max(1u,min(kFree,(unsigned)(SKILL_CAP-r))):min((unsigned)step,(unsigned)(SKILL_CAP-r));
        unsigned nr=min((unsigned)SKILL_CAP,r+max(1u,addAmt));
        unsigned er=effective(r), enr=effective(nr);
        int ic=(si==4)?(cls==CLS_WARRIOR?IC_SHIELD:cls==CLS_RANGER?IC_AGILITY:cls==CLS_MAGE?IC_ORB:cls==CLS_ROGUE?IC_SWORD:IC_CROWN):skIcons[si];
        wchar_t tTitle[96],tDesc[200],tCurH[80],tCur[140],tNxtH[80],tNxt[140],tHint[120];
        swprintf(tCurH,80,L"ระดับปัจจุบัน • ขั้น %u / %u",r,SKILL_CAP);
        swprintf(tNxtH,80,L"ระดับถัดไป • ขั้น %u",nr);
        if(si==0){
            wcscpy(tTitle,L"คริติคอล (CRITICAL)");
            wcscpy(tDesc,L"เพิ่มโอกาสคริ • ขั้น 5/10/20 ฟื้น Stamina เมื่อตีคอมโบ (+2/+4/+6%)");
            swprintf(tCur,140,L"คริ +%.2f%% • คืน Stamina +%.0f%%",er*0.02,critMilestoneStamina(r)*100.0f);
            swprintf(tNxt,140,L"คริ +%.2f%% • คืน Stamina +%.0f%%",enr*0.02,critMilestoneStamina(nr)*100.0f);
            wcscpy(tHint,L"คลิกซ้ายเรียน • เต็ม 100 eff/ขั้น ถึงขั้น 20");
        }else if(si==1){
            wcscpy(tTitle,L"ดูดเลือด (LIFE LEECH)");
            wcscpy(tDesc,L"คอมโบฟื้นเลือด • ขั้น 5/10/20 ขยายเพดานเป็น 8% / 10% / 12% MaxHP");
            swprintf(tCur,140,L"ดูดเลือด +%.2f%% (เพดาน %.0f%% MaxHP)",er*0.02,skillLeechCapFrac(r)*100.0f);
            swprintf(tNxt,140,L"ดูดเลือด +%.2f%% (เพดาน %.0f%% MaxHP)",enr*0.02,skillLeechCapFrac(nr)*100.0f);
            wcscpy(tHint,L"เงื่อนไข: ต้องมีสกิล คริติคอล อย่างน้อย 1 ขั้น");
        }else if(si==2){
            wcscpy(tTitle,L"คล่องตัว (AGILITY)");
            wcscpy(tDesc,L"เพิ่มความเร็วโจมตี เร่งความเร็ววิ่งบนพื้นเป็นจังหวะ และฟื้นความอึด (Stamina) ไวขึ้น");
            swprintf(tCur,140,L"ความเร็วโจมตีและวิ่งพุ่ง +%.2f%%",er*0.04);
            swprintf(tNxt,140,L"ความเร็วโจมตีและวิ่งพุ่ง +%.2f%%",enr*0.04);
            wcscpy(tHint,L"ปลดล็อก โชคลาภ • เต็ม 100 eff/ขั้น ถึงขั้น 20");
        }else if(si==3){
            wcscpy(tTitle,L"โชคลาภ (FORTUNE)");
            wcscpy(tDesc,L"เพิ่มโอกาสได้รับ EXP สองเท่า อัญมณีหายาก และโบนัสทองจากถุงทอง/ขายอุปกรณ์");
            swprintf(tCur,140,L"EXP x2 +%.1f%% • อัญมณี/ทอง +%.1f%%",er*0.03,er*0.01);
            swprintf(tNxt,140,L"EXP x2 +%.1f%% • อัญมณี/ทอง +%.1f%%",enr*0.03,enr*0.01);
            wcscpy(tHint,L"เงื่อนไข: ต้องมีสกิล คล่องตัว อย่างน้อย 1 ขั้น");
        }else{
            swprintf(tTitle,96,L"%ls (สกิลเฉพาะ%ls)",masteryTitle(cls),classLabel(cls));
            swprintf(tDesc,200,L"ทุก 5 ขั้น: ลดคูลดาวน์ [X] -4 วิ (ต่ำสุด 25 วิ) • เพิ่มเวลานาน +1 วิ (สูงสุด 12 วิ)");
            if(cls==CLS_WARRIOR){
                swprintf(tCur,140,L"เลือด +%.1f%% • เกราะ/ฟื้น +%.1f%% • [X] %us/%us",er*0.015,er*0.02,activeSkillDurationMs(r)/1000u,activeSkillCooldownMs(r)/1000u);
                swprintf(tNxt,140,L"เลือด +%.1f%% • เกราะ/ฟื้น +%.1f%% • [X] %us/%us",enr*0.015,enr*0.02,activeSkillDurationMs(nr)/1000u,activeSkillCooldownMs(nr)/1000u);
            }else if(cls==CLS_RANGER){
                swprintf(tCur,140,L"เร็ว +%.1f%% • คริ +%.1f%% • [X] %us/%us",er*0.02,er*0.01,activeSkillDurationMs(r)/1000u,activeSkillCooldownMs(r)/1000u);
                swprintf(tNxt,140,L"เร็ว +%.1f%% • คริ +%.1f%% • [X] %us/%us",enr*0.02,enr*0.01,activeSkillDurationMs(nr)/1000u,activeSkillCooldownMs(nr)/1000u);
            }else if(cls==CLS_MAGE){
                swprintf(tCur,140,L"เวท +%.1f%% • มานา +%.1f%% • [X] %us/%us",er*0.015,er*0.03,activeSkillDurationMs(r)/1000u,activeSkillCooldownMs(r)/1000u);
                swprintf(tNxt,140,L"เวท +%.1f%% • มานา +%.1f%% • [X] %us/%us",enr*0.015,enr*0.03,activeSkillDurationMs(nr)/1000u,activeSkillCooldownMs(nr)/1000u);
            }else{
                swprintf(tCur,140,L"โจมตี +%.1f%% • คริ/ดูด +%.1f%% • [X] %us/%us",er*0.015,er*0.01,activeSkillDurationMs(r)/1000u,activeSkillCooldownMs(r)/1000u);
                swprintf(tNxt,140,L"โจมตี +%.1f%% • คริ/ดูด +%.1f%% • [X] %us/%us",enr*0.015,enr*0.01,activeSkillDurationMs(nr)/1000u,activeSkillCooldownMs(nr)/1000u);
            }
            wcscpy(tHint,L"สกิลนี้ปรับผลและลดคูลดาวน์ [X] อัตโนมัติตามอาชีพ");
        }
        drawAlphaTooltip(d,tx,ty+220,tw,ic,skillTop[si],skillBot[si],tTitle,tDesc,tCurH,tCur,tNxtH,tNxt,tHint);
    }else if(hover==CMD_SPEC_0 || hover==CMD_SPEC_1){
        unsigned si=(hover==CMD_SPEC_1)?1u:0u;
        wchar_t tTitle[96];
        swprintf(tTitle,96,L"สายอาชีพ: %ls (%ls)",specTitle(cls,si),classLabel(cls));
        drawAlphaTooltip(d,tx,ty+40,tw,specIconId(cls,si),si?spT1:spT0,si?spB1:spB0,
            tTitle,specLongDesc(cls,si),
            (spec==si)?L"สถานะ: กำลังใช้งานสายนี้":L"สถานะ: ยังไม่ได้เลือก (คลิกเพื่อสลับ)",
            specSubDesc(cls,si),
            L"การทำงานร่วมกับปุ่ม AUTO",
            L"กดปุ่ม AUTO เพื่อแจกแต้มคงเหลือทั้งหมดตามสัดส่วนที่เหมาะกับสายอาชีพนี้ทันที",
            L"คลิกซ้ายเพื่อสลับสาย แล้วกดปุ่มยืนยันเพื่อบันทึก");
    }else if(hover==CMD_ULT_INFO){
        wchar_t tTitle[96],tCur[160];
        swprintf(tTitle,96,L"สกิลปลุกพลัง [X] • %ls",activeSkillName(cls));
        if(cls==CLS_WARRIOR)wcscpy(tCur,L"เกราะ +45% • พลังโจมตี +25% + ออร่า War Frenzy");
        else if(cls==CLS_RANGER)wcscpy(tCur,L"ความเร็ว +35% • คริ +15% • ฟื้นความอึดไว + ออร่า Swiftness");
        else if(cls==CLS_MAGE)wcscpy(tCur,L"พลังเวท +35% • ฟื้นมานา +60% + ออร่า Ancient Power");
        else wcscpy(tCur,L"พลังโจมตี +30% • คริ +20% • ดูดเลือด 2 เท่า + ออร่า Ninjutsu");
        drawAlphaTooltip(d,tx,ty+220,tw,IC_ULT,RGB(168,74,238),RGB(78,24,132),
            tTitle,
            L"ท่าไม้ตายปลุกพลังประจำอาชีพ แสดงเอฟเฟกต์ออร่า 3 มิติรอบตัวละครขณะทำงาน",
            p->draft.level>=ACTIVE_UNLOCK_LEVEL?L"สถานะ: ปลดล็อกพร้อมใช้งาน":L"สถานะ: ล็อกอยู่ (ปลดล็อกที่ Lv.10)",
            tCur,
            L"ระยะเวลาและคูลดาวน์",
            L"แสดงผลนาน 8 วินาที • คูลดาวน์ 45 วินาที (ใช้ได้เมื่อยังมีพลังชีวิต)",
            L"กด [X] หรือ Mouse 4 ในโลกเกมเพื่อเปิดใช้งาน");
    }else if(hover==CMD_GEM_INFO){
        wchar_t tCur[140],tNxt[140];
        swprintf(tCur,140,L"สะสมแล้ว %u / 25 ชิ้น • โจมตี/เวท +%u%% • สัตว์เลี้ยง +%u%%",p->draft.gems,p->draft.gems,p->draft.gems);
        swprintf(tNxt,140,L"หาเพิ่มจากการล่ามอน Elite/Champion/Mythic และเควสล่าบอส (การันตี +1)");
        drawAlphaTooltip(d,tx,ty+160,tw,IC_GEM,RGB(72,202,246),RGB(24,96,156),
            L"อัญมณีสะสม (GEMS)",
            L"อัญมณีหายากที่ช่วยเสริมพลังโจมตี พลังเวท และพลังสัตว์เลี้ยงแบบถาวร (+1% ต่อชิ้น)",
            L"โบนัสปัจจุบัน",tCur,
            L"วิธีหาเพิ่มเติม",tNxt,
            L"อัปสกิล โชคลาภ เพื่อเพิ่มโอกาสดรอปอัญมณีจากศัตรูทุกตัว");
    }else if(hover==CMD_PET_INFO){
        wchar_t tCur[140];
        unsigned lvPet=(unsigned)min(200.0,1.5*(p->draft.level>1?p->draft.level-1:0));
        swprintf(tCur,140,L"รวมโบนัสสัตว์เลี้ยง +%u%% (จากเลเวล +%u%% + อัญมณี +%u%%)",lvPet+p->draft.gems,lvPet,p->draft.gems);
        drawAlphaTooltip(d,tx,ty+240,tw,IC_PAW,RGB(196,136,64),RGB(108,62,24),
            L"พลังสัตว์เลี้ยง (PET SCALING)",
            L"สัตว์เลี้ยงที่เรียกออกมาจะแข็งแกร่งขึ้นตามเลเวลและอัญมณีของคุณโดยอัตโนมัติ",
            L"โบนัสปัจจุบัน",tCur,
            L"สเตตัสที่สัตว์เลี้ยงได้รับ",
            L"เพิ่มทั้ง HP, พลังโจมตี, พลังเวท, เกราะ, ต้านทาน และฟื้นฟูเลือด (+1.5%/เวล สูงสุด +200%)",
            L"มอนสเตอร์ที่สัตว์เลี้ยงช่วยฆ่าในระยะ 90 บล็อกนับ EXP และเควสให้ด้วย");
    }else if(hover==CMD_RACE_INFO){
        wchar_t tTitle[96],tCur[160];
        swprintf(tTitle,96,L"โบนัสประจำเผ่า: %ls",raceLabel(race));
        swprintf(tCur,160,L"%ls%ls",raceDesc(race),(race==RACE_UNDEAD&&p->draft.isNight)?L" [กำลังทำงานช่วงกลางคืน!]":L"");
        drawAlphaTooltip(d,tx,ty+240,tw,IC_RACE,RGB(56,174,108),RGB(24,88,52),
            tTitle,
            L"ความสามารถติดตัวจากเผ่าจริงของตัวละครที่สร้างไว้ มีผลตลอดเวลาโดยไม่ต้องอัปแต้ม",
            L"โบนัสเผ่าปัจจุบัน",tCur,
            L"โบนัสอาชีพติดตัว (ตั้งแต่ Lv.1)",
            classPassiveDesc(cls),
            L"แสดงผลรวมอัตโนมัติในหน้าตัวละครและช่องสรุปค่าพลังรวม");
    }else{
        drawTotalSummary(d,p,tx,ty+20,tw);
    }

    SelectObject(d,old);
}

static void renderQuests(HDC d,Panel *p){
    HFONT normal=getFont(FONT_NORMAL),small=getFont(FONT_SMALL),tiny=getFont(FONT_TINY);
    HGDIOBJ old=SelectObject(d,normal);SetBkMode(d,TRANSPARENT);
    wchar_t buf[200], num[24];
    int hover=p->hover;

    box(d,0,0,QW,QH,VOID_BG);
    alphaFrame(d,0,0,368,QH,EDGE,CW_GLASS);

    if(p->draft.npcOfferPending)swprintf(buf,200,L"ข้อเสนอ: %ls",p->draft.npcOfferTitle);
    else swprintf(buf,200,L"เควส NPC %u • ค่าหัว %u • ทอง %d",p->draft.npcQuestsDone,p->draft.questsDone,p->draft.gold);
    drawPanelHeader(d,368,IC_CROWN,RGB(232,174,42),RGB(128,82,16),L"กระดานเควสจากชาวบ้าน",buf,NULL,0,NULL,0);
    drawTopTabs(d,p,PANEL_QUESTS);

    SelectObject(d,small);
    if(p->draft.npcOfferPending){
        alphaBtn(d,12,98,168,32,L"รับเควส [Y]",hover==CMD_NQ_ACCEPT,1,0,0);
        alphaBtn(d,188,98,168,32,L"ไว้ทีหลัง [N]",hover==CMD_NQ_DECLINE,0,0,0);
    }else{
        label(d,16,104,336,20,p->draft.npcQuestCount?L"เควสที่รับจากชาวบ้าน":L"คุยกับชาวบ้านเพื่อรับเควส แล้วกด [Y]",CYAN,DT_LEFT);
    }
    for(unsigned i=0;i<p->draft.npcQuestCount && i<3;i++){
        int cy=136+(int)i*40;
        insetTray(d,12,cy,344,36,RGB(48,68,96));
        SelectObject(d,small);
        swprintf(buf,200,L"• %ls",p->draft.npcQuestTitle[i]);
        label(d,20,cy+8,328,20,buf,GOLD,DT_LEFT);
    }

    static const int qIcons[QUEST_COUNT]={IC_SWORD,IC_CRIT,IC_CROWN,IC_AGILITY};
    static const COLORREF qTop[QUEST_COUNT]={RGB(62,168,246),RGB(232,164,38),RGB(224,62,84),RGB(52,190,126)};
    static const COLORREF qBot[QUEST_COUNT]={RGB(24,82,152),RGB(128,74,14),RGB(118,22,38),RGB(20,96,62)};
    int selQ=(hover>=CMD_QROW_BASE && hover<CMD_QROW_BASE+QUEST_COUNT)?(hover-CMD_QROW_BASE):0;

    SelectObject(d,tiny);
    label(d,16,250,336,16,L"ค่าหัวข้างทาง",MUTE,DT_LEFT);
    for(int i=0;i<QUEST_COUNT;i++){
        int cy=268+i*58;
        const QuestSlot *q=&p->draft.quests[i];
        int hot=(hover==CMD_QROW_BASE+i);
        insetTray(d,12,cy,344,54,hot?GOLD:RGB(48,68,96));
        if(hot)vGrad(d,14,cy+2,340,50,RGB(28,44,68),RGB(14,24,38));
        swprintf(num,24,L"%u/%u",q->progress,q->target);
        alphaTile(d,18,cy+4,44,qIcons[i],qTop[i],qBot[i],hot,0,0,0,num,NULL);

        SelectObject(d,small);
        label(d,70,cy+4,200,18,questTitle(i),hot?GOLD:CYAN,DT_LEFT);
        swprintf(buf,200,L"ระดับ %u",q->tier+1);
        label(d,274,cy+4,74,18,buf,GOLD,DT_RIGHT);

        int bx=70, by=cy+28, bw=276, bh=16;
        box(d,bx,by,bw,bh,INK);
        box(d,bx+1,by+1,bw-2,bh-2,EDGE_SH);
        box(d,bx+2,by+2,bw-4,bh-4,RGB(12,18,28));
        int fill=q->target?(int)((uint64_t)(bw-4)*min(q->progress,q->target)/q->target):0;
        if(fill>0)vGrad(d,bx+2,by+2,fill,bh-4,qTop[i],qBot[i]);
        SelectObject(d,tiny);
        swprintf(buf,200,L"%u / %u",q->progress,q->target);
        label(d,bx,by-1,bw,bh+1,buf,WHITE,DT_CENTER);
    }

    insetTray(d,12,506,344,70,RGB(48,68,96));
    vGrad(d,14,508,340,20,RGB(24,38,60),RGB(16,26,42));
    unsigned r=p->draft.zoneRing;
    SelectObject(d,tiny);
    swprintf(buf,200,L"โซนปัจจุบัน: %ls R%u (EXP x%.1f • ทอง x%.1f)",
             zoneTitle(r),r,zoneExpPct(r)/100.0,zoneGoldPct(r)/100.0);
    label(d,20,509,328,18,buf,GOLD,DT_LEFT);
    SelectObject(d,small);
    swprintf(buf,200,L"ฆ่า %u  •  Elite %u  •  บอส %u",
             p->draft.stats.kills,p->draft.stats.elites,p->draft.stats.bosses);
    label(d,20,532,328,18,buf,WHITE,DT_LEFT);
    swprintf(buf,200,L"คอมโบสูงสุด %u ฮิต  •  ตีบวก %u ครั้ง",
             p->draft.stats.maxCombo,p->draft.stats.upgrades);
    label(d,20,552,328,18,buf,CYAN,DT_LEFT);

    SelectObject(d,small);
    alphaBtn(d,12,654,168,32,L"รีเซ็ตความคืบหน้า",hover==CMD_QREROLL,0,0,0);
    alphaBtn(d,188,654,168,32,L"ปิด [L]",hover==CMD_QCLOSE,0,1,0);

    // Dynamic Right Tooltip for Selected/Hovered Quest
    const QuestSlot *sq=&p->draft.quests[selQ];
    wchar_t tTitle[96],tDesc[180],tCur[120],tRew[160];
    swprintf(tTitle,96,L"%ls (ระดับ %u)",questTitle(selQ),sq->tier+1);
    if(selQ==0)wcscpy(tDesc,L"กำจัดมอนสเตอร์ทั่วไปในโลกเพื่อสะสมค่าประสบการณ์และทองอย่างต่อเนื่อง");
    else if(selQ==1)wcscpy(tDesc,L"กำจัดมอนสเตอร์ระดับ Elite, Champion หรือ Mythic เพื่อรับรางวัลโบนัสและโอกาสอัญมณี");
    else if(selQ==2)wcscpy(tDesc,L"กำจัดบอสหรือมินิบอสประจำดันเจี้ยน การันตีรับอัญมณีสะสมเพิ่มพลังทันทีเมื่อสำเร็จ");
    else wcscpy(tDesc,L"โจมตีต่อเนื่องจนคอมโบแตะเป้าหมายในรอบเดียว เพื่อรับ EXP และทองเสริม");
    unsigned pct=sq->target?(unsigned)(min(sq->progress,sq->target)*100u/sq->target):0u;
    swprintf(tCur,120,L"ทำไปแล้ว %u / %u (%u%%)",sq->progress,sq->target,pct);
    swprintf(tRew,160,L"ได้รับ +%u EXP และ +%u ทอง%ls",
             questExpReward(selQ,sq->tier,multiplier)*NQ_BOUNTY_EXP_PCT/100u,questGoldReward(selQ,sq->tier),
             selQ==2?L" • การันตีอัญมณี +1":selQ==1?L" • โอกาสรับอัญมณี":L"");
    if(p->draft.npcOfferPending || p->draft.npcQuestCount){
        wchar_t nTitle[96],nDesc[180],nCur[120],nRew[160];
        unsigned nType=p->draft.npcOfferPending?p->draft.npcOfferType:p->draft.npcQuestType[0];
        wcscpy(nTitle,p->draft.npcOfferPending?p->draft.npcOfferTitle:p->draft.npcQuestTitle[0]);
        wcscpy(nDesc,L"รับงานจากชาวบ้าน แล้วไปทำตามหมุดบนแผนที่ [M] เพื่อรับ EXP ก้อนหลัก");
        wcscpy(nCur,p->draft.npcOfferPending?L"รอรับเควส • กด [Y] หรือปุ่มรับเควส":L"รับแล้ว • ไปทำให้สำเร็จตามจุดบนแผนที่");
        swprintf(nRew,160,L"สำเร็จแล้วได้ประมาณ +%u EXP",nqRewardExp(&p->draft,nType));
        drawAlphaTooltip(d,382,92,382,IC_CROWN,RGB(232,174,42),RGB(128,82,16),nTitle,nDesc,
            L"สถานะเควส NPC",nCur,
            L"รางวัลเมื่อสำเร็จ",nRew,
            L"ฆ่ามอนระหว่างทางได้ EXP น้อยลง • ค่าหัวเป็นงานเสริม");
    }else{
        drawAlphaTooltip(d,382,92,382,qIcons[selQ],qTop[selQ],qBot[selQ],tTitle,tDesc,
            L"ความคืบหน้าปัจจุบัน",tCur,
            L"รางวัลเมื่อสำเร็จ",tRew,
            L"ค่าหัวเป็นงานเสริม • ทางหลักคือรับเควสจากชาวบ้าน");
    }

    SelectObject(d,old);
}

// Render Town Blacksmith Forge Panel (Polished Voxel Style 764x524)
static void renderForge(HDC d,Panel *p){
    HFONT normal=getFont(FONT_NORMAL),small=getFont(FONT_SMALL),tiny=getFont(FONT_TINY);
    HGDIOBJ old=SelectObject(d,normal);SetBkMode(d,TRANSPARENT);
    wchar_t buf[200], num[16];
    int hover=p->hover;

    box(d,0,0,FW,FH,VOID_BG);
    alphaFrame(d,0,0,368,FH,EDGE,CW_GLASS);

    wchar_t hdr[80];
    swprintf(hdr,80,L"โรงตีเหล็ก (%ls)",smithNpcTitle(p->draft.nearSmith));
    swprintf(buf,200,L"ทองของคุณ: %d ทอง • ตีบวกไม่แตก 100%%",p->draft.gold);
    drawPanelHeader(d,368,IC_SWORD,RGB(234,176,44),RGB(128,80,16),hdr,buf,NULL,0,NULL,0);
    drawTopTabs(d,p,PANEL_FORGE);

    static const COLORREF rarTop[7]={
        RGB(136,150,170),RGB(62,196,94),RGB(58,162,246),RGB(172,88,242),RGB(242,192,48),RGB(220,52,52),RGB(255,96,210)
    };
    static const COLORREF rarBot[7]={
        RGB(66,76,92),RGB(24,102,44),RGB(24,78,152),RGB(86,34,142),RGB(134,88,16),RGB(112,18,22),RGB(72,28,128)
    };
    int selF=-1;
    if(hover>=CMD_FORGE_BASE && hover<CMD_FORGE_BASE+FORGE_SLOTS)selF=hover-CMD_FORGE_BASE;
    else{
        for(int i=0;i<FORGE_SLOTS;i++)if(p->draft.forge[i].present){selF=i;break;}
        if(selF<0)selF=0;
    }

    insetTray(d,12,96,344,370,RGB(48,68,96));
    for(int i=0;i<FORGE_SLOTS;i++){
        int col=i%3, row=i/3;
        int cx=20+col*112, cy=104+row*118;
        const ForgeItemInfo *fi=&p->draft.forge[i];
        int hot=(hover==CMD_FORGE_BASE+i);
        if(!fi->present)wcscpy(num,L"—");
        else if(fi->step>=13)wcscpy(num,L"MAX");
        else if(fi->isPlus)wcscpy(num,L"+");
        else swprintf(num,16,L"T%d",fi->rarity+1);
        alphaTile(d,cx+18,cy+6,68,forgeSlotIcons[i],
                  fi->present?rarTop[fi->rarity]:RGB(38,46,58),
                  fi->present?rarBot[fi->rarity]:RGB(20,24,32),
                  hot,!fi->present,0,!fi->present,num,NULL);
        SelectObject(d,tiny);
        label(d,cx,cy+78,104,18,forgeSlotNames[i],hot?GOLD:fi->present?WHITE:MUTE,DT_CENTER);
    }

    SelectObject(d,small);
    alphaBtn(d,12,476,344,32,L"ปิด [U]",hover==CMD_FCLOSE,0,1,0);

    // Dynamic Right Tooltip for Selected/Hovered Forge Slot
    const ForgeItemInfo *sf=&p->draft.forge[selF];
    wchar_t tTitle[96],tCur[120],tNxt[160],tHint[120];
    if(!sf->present){
        swprintf(tTitle,96,L"%ls (ไม่ได้สวมใส่)",forgeSlotNames[selF]);
        drawAlphaTooltip(d,382,92,382,forgeSlotIcons[selF],RGB(96,110,128),RGB(46,54,66),tTitle,
            L"ยังไม่ได้สวมใส่อุปกรณ์ในช่องนี้ กรุณาสวมใส่ก่อนตีบวก",
            L"สถานะปัจจุบัน",L"ไม่มีอุปกรณ์ให้ตีบวก",
            L"วิธีใช้งาน",L"สวมใส่อุปกรณ์ในช่องนี้ แล้วเดินมาใกล้ช่างตีเหล็ก / ร้านอาวุธ / ร้านเกราะในเมือง",
            L"กด [U] เมื่ออยู่ใกล้ช่างในระยะ 14 บล็อก");
    }else{
        int isMax=(sf->step>=13);
        int canAfford=(!isMax && p->draft.gold>=(int)sf->cost);
        swprintf(tTitle,96,L"%ls • %ls%ls",forgeSlotNames[selF],rarityNames[sf->rarity],sf->isPlus?L"+":L"");
        swprintf(tCur,120,L"ความหายาก %ls%ls (ขั้น %d / 13)",rarityNames[sf->rarity],sf->isPlus?L"+":L"",sf->step);
        if(isMax){
            wcscpy(tNxt,L"อุปกรณ์ชิ้นนี้ถึงขั้นสูงสุด (สีรุ้ง+) แล้ว!");
            wcscpy(tHint,L"ไม่สามารถตีบวกเพิ่มได้อีก • กด [Esc/U] ปิด");
        }else{
            int ns=sf->step+1, nr=ns/2, np=ns%2;
            swprintf(tNxt,160,L"เลื่อนเป็น %ls%ls • ใช้ %u ทอง (มี %d ทอง)%ls",
                     rarityNames[nr],np?L"+":L"",sf->cost,p->draft.gold,canAfford?L" [พร้อมตีบวก]":L" [ทองไม่พอ]");
            wcscpy(tHint,canAfford?L"คลิกซ้ายที่ไอคอนอุปกรณ์เพื่อตีบวกทันที! (ของไม่แตก 100%)":L"หาทองเพิ่มจากการล่ามอน / เควส / ขายของ");
        }
        drawAlphaTooltip(d,382,92,382,forgeSlotIcons[selF],rarTop[sf->rarity],rarBot[sf->rarity],tTitle,
            L"ตีบวกเลื่อนขั้นความหายากและปลดล็อกสถานะ + ให้กับอุปกรณ์ที่สวมใส่อยู่ โดยของไม่แตก 100%",
            L"ระดับปัจจุบัน",tCur,
            isMax?L"ระดับสูงสุดแล้ว":L"ระดับถัดไป",tNxt,tHint);
    }

    SelectObject(d,old);
}

static void drawToggleRow(HDC d,int x,int y,int w,int h,const wchar_t *txt,int on,int hot){
    COLORREF bd=hot?GOLD:on?MINT:EDGE_DK;
    insetTray(d,x,y,w,h,bd);
    if(on)vGrad(d,x+2,y+2,w-4,h-4,RGB(22,52,44),RGB(12,30,26));
    int bx=x+6, by=y+(h-14)/2;
    box(d,bx,by,14,14,INK);
    box(d,bx+1,by+1,12,12,on?MINT:EDGE_DK);
    box(d,bx+2,by+2,10,10,on?RGB(24,132,72):RGB(14,20,30));
    if(on){
        box(d,bx+4,by+6,2,4,WHITE);
        box(d,bx+6,by+8,2,2,WHITE);
        box(d,bx+8,by+4,2,4,WHITE);
    }
    SelectObject(d,getFont(FONT_TINY));
    label(d,x+24,y,w-28,h,txt,hot?GOLD:on?WHITE:MUTE,DT_LEFT);
}

static void renderSettings(HDC d,Panel *p){
    HFONT normal=getFont(FONT_NORMAL),small=getFont(FONT_SMALL),tiny=getFont(FONT_TINY);
    HGDIOBJ old=SelectObject(d,normal);SetBkMode(d,TRANSPARENT);
    const SettingsDraft *c=&p->cfg;
    int hover=p->hover;
    wchar_t buf[200];

    box(d,0,0,SW,SH,VOID_BG);
    alphaFrame(d,0,0,368,SH,EDGE,CW_GLASS);

    drawPanelHeader(d,368,IC_WARD,RGB(62,168,246),RGB(24,78,152),
        L"ตั้งค่า ThaiRPG • v3.9",L"ปรับค่าและใช้งานทันทีในเกม",NULL,0,NULL,0);
    drawTopTabs(d,p,PANEL_SETTINGS);

    // Tray 1: Core Systems + EXP Multiplier (y=96..252)
    insetTray(d,12,96,344,156,RGB(48,68,96));
    vGrad(d,14,98,340,20,RGB(24,38,60),RGB(16,26,42));
    SelectObject(d,tiny);
    label(d,20,99,328,18,L"ระบบหลัก ThaiRPG & อัตราคูณ EXP",GOLD,DT_LEFT);

    drawToggleRow(d,18, 124,162,26,L"ปลดล็อกข้ามโซน",   c->regionUnlock,     hover==CMD_CFG_REGION);
    drawToggleRow(d,188,124,162,26,L"โซนความโหด R0–5+",  c->enableZones,      hover==CMD_CFG_ZONES);
    drawToggleRow(d,18, 154,162,26,L"มอนสเตอร์ฉายา",     c->enableAffixes,    hover==CMD_CFG_AFFIX);
    drawToggleRow(d,188,154,162,26,L"บอสคลั่งเฟส 2",     c->enableBossEnrage, hover==CMD_CFG_ENRAGE);
    drawToggleRow(d,18, 184,162,26,L"HUD กลางล่างเปิดตลอด", 1,                 hover==CMD_CFG_HUD);
    drawToggleRow(d,188,184,162,26,L"แถบเควสบน HUD",     c->showTracker,      hover==CMD_CFG_TRACKER);

    SelectObject(d,tiny);
    label(d,20,218,70,26,L"คูณ EXP:",GOLD,DT_LEFT);
    alphaBtn(d,92, 218,60,26,L"x1",hover==CMD_CFG_EXP1,c->killMult==1,0,0);
    alphaBtn(d,158,218,60,26,L"x2",hover==CMD_CFG_EXP2,c->killMult==2,0,0);
    alphaBtn(d,224,218,60,26,L"x3",hover==CMD_CFG_EXP3,c->killMult==3,0,0);
    alphaBtn(d,290,218,60,26,L"x5",hover==CMD_CFG_EXP5,c->killMult==5,0,0);

    // Tray 2: Monster Chances & Boss Enrage (y=258..406)
    insetTray(d,12,258,344,148,RGB(48,68,96));
    vGrad(d,14,260,340,20,RGB(24,38,60),RGB(16,26,42));
    SelectObject(d,tiny);
    label(d,20,261,328,18,L"ความโหดมอนฉายา & บอสคลั่ง (ลูกกลิ้งเมาส์ปรับได้)",ALPHA_OR,DT_LEFT);

    static const wchar_t *mLabels[4]={
        L"โอกาสเกิด Elite (%)",L"โอกาสเกิด Champion (%)",L"โอกาสเกิด Mythic (%)",L"HP บอสเข้าเฟสคลั่ง (%)"
    };
    const unsigned mVals[4]={c->eliteChance,c->champChance,c->mythicChance,c->bossEnrageHpPct};
    static const int mCmds[4][2]={
        {CMD_CFG_ELITE_DEC,CMD_CFG_ELITE_INC},
        {CMD_CFG_CHAMP_DEC,CMD_CFG_CHAMP_INC},
        {CMD_CFG_MYTHIC_DEC,CMD_CFG_MYTHIC_INC},
        {CMD_CFG_ENRAGE_DEC,CMD_CFG_ENRAGE_INC}
    };
    for(int i=0;i<4;i++){
        int ry=286+i*30;
        SelectObject(d,tiny);
        label(d,20,ry,196,24,mLabels[i],WHITE,DT_LEFT);
        alphaBtn(d,220,ry,28,24,L"-",hover==mCmds[i][0],0,0,0);
        insetTray(d,252,ry,62,24,RGB(64,86,118));
        swprintf(buf,200,L"%u%%",mVals[i]);
        label(d,252,ry,62,24,buf,(mVals[i]==0&&i<3)?MUTE:GOLD,DT_CENTER);
        alphaBtn(d,318,ry,28,24,L"+",hover==mCmds[i][1],0,0,0);
    }

    // Tray 3: Mouse 3 / 4 / 5 Custom Key Binds (y=412..566)
    insetTray(d,12,412,344,154,RGB(48,68,96));
    vGrad(d,14,414,340,20,RGB(24,38,60),RGB(16,26,42));
    SelectObject(d,tiny);
    label(d,20,415,328,18,L"ปุ่มเมาส์เสริม [Controls] (คลิก < > หรือลูกกลิ้ง)",CYAN,DT_LEFT);

    static const wchar_t *mbLbl[3]={L"Mouse 3 (กลาง)",L"Mouse 4 (ข้างล่าง)",L"Mouse 5 (ข้างบน)"};
    const int mbIdx[3]={c->bind3Idx,c->bind4Idx,c->bind5Idx};
    static const int mbCmds[3][2]={
        {CMD_CFG_M3_PREV,CMD_CFG_M3_NEXT},
        {CMD_CFG_M4_PREV,CMD_CFG_M4_NEXT},
        {CMD_CFG_M5_PREV,CMD_CFG_M5_NEXT}
    };
    for(int i=0;i<3;i++){
        int ry=444+i*38;
        int idx=(mbIdx[i]>=0 && mbIdx[i]<BIND_CHOICE_COUNT)?mbIdx[i]:0;
        SelectObject(d,tiny);
        label(d,20,ry,116,28,mbLbl[i],WHITE,DT_LEFT);
        alphaBtn(d,138,ry,26,28,L"<",hover==mbCmds[i][0],0,0,0);
        insetTray(d,168,ry,148,28,hover==mbCmds[i][1]?GOLD:RGB(64,86,118));
        label(d,172,ry,140,28,kBindChoices[idx].label,idx?MINT:MUTE,DT_CENTER);
        alphaBtn(d,320,ry,26,28,L">",hover==mbCmds[i][1],0,0,0);
    }

    // Bottom Actions (y=574..604)
    SelectObject(d,small);
    alphaBtn(d,12, 574,108,30,L"ค่าเริ่มต้น",  hover==CMD_CFG_RESET,0,0,0);
    alphaBtn(d,128,574,110,30,L"ยกเลิก",      hover==CMD_CANCEL,   0,0,0);
    alphaBtn(d,246,574,110,30,p->failed?L"บันทึกล้ม!":L"บันทึกใช้งาน",hover==CMD_CFG_SAVE,0,1,0);

    // Right Floating Window: Read-Only World Info (managed via World Manager /world)
    int rx=382, ry0=28, rw=382, rh=558;
    alphaFrame(d,rx,ry0,rw,rh,c->wg.enableWorldGen?MINT:EDGE,CW_GLASS);
    vGrad(d,rx+6,ry0+6,rw-12,50,RGB(22,52,48),RGB(12,24,28));
    box(d,rx+6,ry0+56,rw-12,2,RGB(44,92,84));
    alphaTile(d,rx+12,ry0+11,40,IC_RACE,RGB(56,184,112),RGB(22,90,52),0,0,c->wg.enableWorldGen,0,NULL,NULL);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,rx+58,ry0+11,rw-72,22,L"ข้อมูลโลกปัจจุบัน (WorldGen)",MINT,DT_LEFT);
    SelectObject(d,tiny);
    label(d,rx+58,ry0+34,rw-72,18,L"แสดงค่าอย่างเดียว • สร้าง/สลับโลกได้ที่ตัวจัดการโลก",CYAN,DT_LEFT);

    // WorldGen Tray A: 2x2 Read-Only Status Badges (y=92..162)
    insetTray(d,rx+14,92,rw-28,70,RGB(48,80,76));
    SelectObject(d,tiny);
    insetTray(d,rx+22, 98, 166,26,c->wg.enableWorldGen?RGB(44,122,96):RGB(44,54,72));
    label(d,rx+28,98,154,26,c->wg.enableWorldGen?L"ปรับแต่งโลก: เปิดใช้งาน":L"ปรับแต่งโลก: ปิด (ปกติ)",c->wg.enableWorldGen?MINT:MUTE,DT_CENTER);
    insetTray(d,rx+194,98, 166,26,c->wg.noOcean?RGB(44,122,96):RGB(44,54,72));
    label(d,rx+200,98,154,26,c->wg.noOcean?L"ปิดมหาสมุทร: เปิด":L"ปิดมหาสมุทร: ปิด",c->wg.noOcean?MINT:MUTE,DT_CENTER);
    insetTray(d,rx+22, 128,166,26,c->wg.autoRandomSeed?RGB(122,102,44):RGB(44,54,72));
    label(d,rx+28,128,154,26,c->wg.autoRandomSeed?L"สุ่ม Seed เปิดเกม: เปิด":L"สุ่ม Seed เปิดเกม: ปิด",c->wg.autoRandomSeed?GOLD:MUTE,DT_CENTER);
    insetTray(d,rx+194,128,166,26,c->wg.unrestrictedSpawn?RGB(44,122,96):RGB(44,54,72));
    label(d,rx+200,128,154,26,c->wg.unrestrictedSpawn?L"จุดเกิด: ทุกไบโอม":L"จุดเกิด: ปกติ",c->wg.unrestrictedSpawn?MINT:MUTE,DT_CENTER);

    // WorldGen Tray B: Read-Only World Parameters (y=168..316)
    insetTray(d,rx+14,168,rw-28,148,RGB(48,68,96));
    SelectObject(d,tiny);
    label(d,rx+22,174,116,26,L"โหมดไบโอม:",GOLD,DT_LEFT);
    insetTray(d,rx+142,174,218,26,RGB(56,74,102));
    label(d,rx+148,174,206,26,wgBiomeModeLabel(c->wg.biomeMode),c->wg.enableWorldGen?CYAN:MUTE,DT_CENTER);

    label(d,rx+22,210,116,26,L"ความสูงภูเขา:",GOLD,DT_LEFT);
    insetTray(d,rx+142,210,218,26,RGB(56,74,102));
    label(d,rx+148,210,206,26,wgTerrainLabel(c->wg.terrainScalePct),c->wg.enableWorldGen?WHITE:MUTE,DT_CENTER);

    label(d,rx+22,246,116,26,L"ฝูงมอนเพิ่ม/โซน:",GOLD,DT_LEFT);
    insetTray(d,rx+142,246,218,26,RGB(56,74,102));
    if(c->wg.extraMobSpawns==0)wcscpy(buf,L"+0 จุด (ปกติ)");
    else swprintf(buf,200,L"+%u จุด/โซนใหม่",c->wg.extraMobSpawns);
    label(d,rx+148,246,206,26,buf,(c->wg.enableWorldGen&&c->wg.extraMobSpawns)?MINT:MUTE,DT_CENTER);

    label(d,rx+22,282,116,26,L"World Seed:",GOLD,DT_LEFT);
    insetTray(d,rx+142,282,218,26,RGB(56,74,102));
    if(c->wg.worldSeed==0)wcscpy(buf,L"เดิม (ตามเกม)");
    else swprintf(buf,200,L"%u",c->wg.worldSeed);
    label(d,rx+148,282,206,26,buf,c->wg.worldSeed?GOLD:MUTE,DT_CENTER);

    // WorldGen Tray C: Live World Info & Mode Description (y=324..574)
    insetTray(d,rx+14,324,rw-28,250,RGB(48,68,96));
    vGrad(d,rx+16,326,rw-32,22,RGB(24,38,60),RGB(16,26,42));
    SelectObject(d,tiny);
    label(d,rx+24,328,rw-48,18,L"สถานะโลกปัจจุบัน & รายละเอียดโหมดไบโอม",GOLD,DT_LEFT);

    SelectObject(d,small);
    swprintf(buf,200,L"ไบโอมตอนนี้: %ls",biomeNameTh(p->draft.curBiome));
    label(d,rx+24,356,rw-48,22,buf,CYAN,DT_LEFT);
    if(c->wg.worldSeed)
        swprintf(buf,200,L"Seed ใช้งาน: %u (เกมเดิม %d) • R%u",c->wg.worldSeed,p->draft.worldSeed,p->draft.zoneRing);
    else
        swprintf(buf,200,L"World Seed: %d   •   โซน Ring %u",p->draft.worldSeed,p->draft.zoneRing);
    label(d,rx+24,384,rw-48,22,buf,WHITE,DT_LEFT);

    SelectObject(d,tiny);
    swprintf(buf,200,L"Hook ไบโอม: %ls • ภูเขา: %ls • จุดเกิด: %ls",
             (g_biomeHookReady && wgNeedBiomeHook(&c->wg))?L"พร้อม":L"ปกติ",
             (g_terrainHookReady && wgNeedTerrainHook(&c->wg))?L"พร้อม":L"ปกติ",
             (c->wg.enableWorldGen&&c->wg.unrestrictedSpawn)?L"ทุกไบโอม":L"ปกติ");
    label(d,rx+24,412,rw-48,18,buf,MINT,DT_LEFT);

    box(d,rx+24,436,rw-48,1,RGB(46,66,94));
    const wchar_t *modeDesc=L"ใช้ไบโอมเดิมของ Cube World (หากสุ่ม Seed หรือปิดมหาสมุทร โซนใหม่จะเปลี่ยนแผนที่ไบโอมตาม Seed ที่เลือก)";
    if(c->wg.biomeMode==WG_BIOME_RING_RPG)
        modeDesc=L"โหมด RPG Progression: Ring 0 ทุ่งหญ้า/ป่าเขียว → Ring 1 ป่าดิบ/สะวันนา → Ring 2 ทะเลทราย/ภูเขา → Ring 3 ป่ามืด/หิมะ → Ring 4–5+ แดนคนตาย/แดนเพลิง!";
    else if(c->wg.biomeMode==WG_BIOME_LUSH)
        modeDesc=L"โหมดป่าเขียวแฟนตาซี: เน้นทุ่งหญ้า เนินเขา ป่าเขียว ป่าดงดิบ และป่าหิมะ เหมาะกับการผจญภัยสบายตา";
    else if(c->wg.biomeMode==WG_BIOME_DARK)
        modeDesc=L"โหมดแดนมืดและภูเขาไฟ: เปลี่ยนโซนใหม่เป็นป่ามืด แดนคนตาย แดนเพลิง และภูเขาสูง ท้าทายสุดขีด";
    else if(c->wg.biomeMode==WG_BIOME_FROZEN)
        modeDesc=L"โหมดดินแดนหิมะและภูเขาสูง: ปกคลุมด้วยป่าหิมะ แดนหิมะ และยอดเขาสูงตระหง่านทั่วภูมิภาคใหม่";
    labelWrap(d,rx+24,444,rw-48,58,modeDesc,WHITE);
    label(d,rx+24,504,rw-48,18,L"หมายเหตุ: แก้ไขการสร้างโลกได้ที่หน้าตัวจัดการโลกเท่านั้น",MUTE,DT_LEFT);

    SelectObject(d,small);
    alphaBtn(d,rx+24,526,rw-48,34,L"เลือก / สลับ / สร้างโลกใหม่ (หรือพิมพ์ /world)",hover==CMD_CFG_OPEN_WORLDS,0,1,retouch);

    SelectObject(d,old);
}

static const wchar_t *wgBiomeModeDesc(unsigned mode){
    if(mode==WG_BIOME_RING_RPG)
        return L"โหมด RPG Progression: Ring 0 ทุ่งหญ้า/ป่าเขียว → Ring 1 ป่าดิบ/สะวันนา → Ring 2 ทะเลทราย/ภูเขา → Ring 3 ป่ามืด/หิมะ → Ring 4–5+ แดนคนตาย/แดนเพลิง";
    if(mode==WG_BIOME_LUSH)
        return L"โหมดป่าเขียวแฟนตาซี: เน้นทุ่งหญ้า เนินเขา ป่าเขียว ป่าดงดิบ และป่าหิมะ เหมาะกับการผจญภัยสบายตา";
    if(mode==WG_BIOME_DARK)
        return L"โหมดแดนมืดและภูเขาไฟ: เปลี่ยนโซนใหม่เป็นป่ามืด แดนคนตาย แดนเพลิง และภูเขาสูง ท้าทายสุดขีด";
    if(mode==WG_BIOME_FROZEN)
        return L"โหมดดินแดนหิมะและภูเขาสูง: ปกคลุมด้วยป่าหิมะ แดนหิมะ และยอดเขาสูงตระหง่านทั่วภูมิภาคใหม่";
    return L"ใช้ไบโอมเดิมของ Cube World (หากสุ่ม Seed หรือปิดมหาสมุทร โซนใหม่จะเปลี่ยนแผนที่ไบโอมตาม Seed ที่เลือก)";
}

static int hitWorldSelect(int x,int y,const WorldSelectUI *ws){
    if(!ws)return 0;
    int totalPages=(ws->reg.count+WS_PER_PAGE-1)/WS_PER_PAGE;
    if(totalPages<1)totalPages=1;
    int page=ws->page;
    if(page<0)page=0;
    if(page>=totalPages)page=totalPages-1;
    int startIdx=page*WS_PER_PAGE;

    // Left panel world cards (5 rows)
    for(int i=0;i<WS_PER_PAGE;i++){
        int idx=startIdx+i;
        if(idx>=ws->reg.count)break;
        int ry=94+i*72;
        if(x>=18 && x<350 && y>=ry && y<ry+66)return CMD_WS_ROW_BASE+i;
    }
    // Pagination
    if(y>=458 && y<486){
        if(x>=18 && x<114)return CMD_WS_PAGE_PREV;
        if(x>=254 && x<350)return CMD_WS_PAGE_NEXT;
    }
    // Left footer row 1
    if(y>=504 && y<536){
        if(x>=12 && x<108)return CMD_WS_BACK;
        if(x>=114 && x<254)return CMD_WS_NEW;
        if(x>=260 && x<356)return CMD_WS_DELETE;
    }
    // Left footer row 2: Primary Enter World button
    if(x>=12 && x<356 && y>=544 && y<582)return CMD_WS_ENTER;

    // Right panel interactive controls (Mode B: Create New World)
    if(ws->createMode){
        int rx=382, rw=382;
        if(x>=rx+22 && x<rx+rw-22 && y>=96 && y<128)return CMD_WS_CREATE_NAME;
        if(y>=160 && y<190){
            if(x>=rx+22 && x<rx+208)return CMD_WS_CREATE_SEED;
            if(x>=rx+214 && x<rx+296)return CMD_WS_CREATE_RAND;
            if(x>=rx+302 && x<rx+360)return CMD_WS_CREATE_CLEARSEED;
        }
        if(y>=218 && y<244){
            if(x>=rx+22 && x<rx+188)return CMD_WS_CREATE_ENABLE;
            if(x>=rx+194 && x<rx+360)return CMD_WS_CREATE_NOOCEAN;
        }
        if(y>=248 && y<274){
            if(x>=rx+22 && x<rx+188)return CMD_WS_CREATE_SPAWN;
            if(x>=rx+194 && x<rx+360)return CMD_WS_CREATE_AUTORND;
        }
        if(y>=284 && y<310){
            if(x>=rx+120 && x<rx+146)return CMD_WS_CREATE_BIOME_PREV;
            if(x>=rx+150 && x<rx+360)return CMD_WS_CREATE_BIOME_NEXT;
        }
        if(y>=318 && y<344){
            if(x>=rx+120 && x<rx+146)return CMD_WS_CREATE_TERR_PREV;
            if(x>=rx+150 && x<rx+360)return CMD_WS_CREATE_TERR_NEXT;
        }
        if(y>=352 && y<378){
            if(x>=rx+150 && x<rx+178)return CMD_WS_CREATE_MOBS_DEC;
            if(x>=rx+182 && x<rx+360)return CMD_WS_CREATE_MOBS_INC;
        }
        if(y>=544 && y<582){
            if(x>=rx+14 && x<rx+134)return CMD_WS_CREATE_CANCEL;
            if(x>=rx+142 && x<rx+368)return CMD_WS_CREATE_CONFIRM;
        }
    }
    return 0;
}

static void renderWorldSelect(HDC d,const Panel *p){
    HFONT normal=getFont(FONT_NORMAL),small=getFont(FONT_SMALL),tiny=getFont(FONT_TINY);
    HGDIOBJ old=SelectObject(d,normal);SetBkMode(d,TRANSPARENT);
    const WorldSelectUI *ws=&p->ws;
    int hover=p->hover;
    wchar_t buf[200];

    int totalPages=(ws->reg.count+WS_PER_PAGE-1)/WS_PER_PAGE;
    if(totalPages<1)totalPages=1;
    int page=ws->page;
    if(page<0)page=0;
    if(page>=totalPages)page=totalPages-1;
    int startIdx=page*WS_PER_PAGE;
    int selIdx=ws->selectedIdx;
    if(selIdx<0 || selIdx>=ws->reg.count)selIdx=0;
    const WorldProfile *sel=(ws->reg.count>0)?&ws->reg.worlds[selIdx]:NULL;
    int selIsActive=(sel && strcmp(sel->id,ws->reg.activeId)==0);

    box(d,0,0,WW,WH,VOID_BG);

    // =========================================================================
    // LEFT PANEL: World List (x=0..368, y=0..614)
    // =========================================================================
    alphaFrame(d,0,0,368,WH,EDGE,CW_GLASS);
    drawPanelHeader(d,368,IC_CROWN,RGB(246,192,64),RGB(142,88,20),
        L"เลือกโลกผจญภัย",
        ws->charSummary[0]?ws->charSummary:L"เลือกโลกที่ต้องการเล่นต่อ หรือสร้างโลกใหม่",
        NULL,0,NULL,0);

    // World list tray (y=66..494)
    insetTray(d,12,66,344,428,RGB(48,68,96));
    vGrad(d,14,68,340,20,RGB(24,38,60),RGB(16,26,42));
    SelectObject(d,tiny);
    swprintf(buf,200,L"รายการโลกทั้งหมด (%d โลก) • ดับเบิลคลิกเพื่อเข้าเล่น",ws->reg.count);
    label(d,20,69,328,18,buf,GOLD,DT_LEFT);

    for(int i=0;i<WS_PER_PAGE;i++){
        int idx=startIdx+i;
        int ry=94+i*72;
        if(idx>=ws->reg.count){
            insetTray(d,18,ry,332,66,RGB(34,46,66));
            continue;
        }
        const WorldProfile *w=&ws->reg.worlds[idx];
        int isSel=(idx==selIdx);
        int isAct=(strcmp(w->id,ws->reg.activeId)==0);
        int isHov=(hover==CMD_WS_ROW_BASE+i);
        COLORREF bd=isSel?GOLD:(isHov?CYAN:(isAct?MINT:RGB(56,78,108)));
        box(d,18,ry,332,66,INK);
        box(d,19,ry+1,330,64,bd);
        if(isSel)vGrad(d,21,ry+3,326,60,RGB(44,72,112),RGB(22,38,64));
        else if(isHov)vGrad(d,21,ry+3,326,60,RGB(34,54,84),RGB(18,30,50));
        else vGrad(d,21,ry+3,326,60,RGB(22,34,54),RGB(14,22,36));

        // Active indicator dot + World Name
        SelectObject(d,small);
        int nameW=isAct?224:310;
        swprintf(buf,200,L"%ls%ls",isSel?L"▸ ":L"",w->name);
        label(d,28,ry+8,nameW,22,buf,isSel?GOLD:WHITE,DT_LEFT);

        if(isAct){
            box(d,258,ry+9,84,20,RGB(16,66,42));
            box(d,259,ry+10,82,18,RGB(24,96,58));
            SelectObject(d,tiny);
            label(d,258,ry+9,84,20,L"● โหลดอยู่",MINT,DT_CENTER);
        }

        // Line 2: Seed + Biome Mode
        SelectObject(d,tiny);
        wchar_t seedTxt[32];
        if(w->seed==0)wcscpy(seedTxt,L"Seed เดิม");
        else swprintf(seedTxt,32,L"Seed %u",w->seed);
        swprintf(buf,200,L"%ls • %ls",seedTxt,wgBiomeModeLabel(w->biomeMode));
        label(d,28,ry+33,312,16,buf,isSel?CYAN:MUTE,DT_LEFT);

        // Line 3: Separate DB file status & Last played
        if(w->dbExists){
            double mb = (double)w->dbSizeBytes / (1024.0 * 1024.0);
            if(mb >= 1.0)
                swprintf(buf,200,L"ไฟล์โลก: %.1f MB • เล่นล่าสุด: %hs",mb,w->lastPlayed[0]?w->lastPlayed:"-");
            else
                swprintf(buf,200,L"ไฟล์โลก: %u KB • เล่นล่าสุด: %hs",(unsigned)(w->dbSizeBytes/1024ULL),w->lastPlayed[0]?w->lastPlayed:"-");
        }else{
            swprintf(buf,200,L"ไฟล์โลกใหม่ (เริ่มที่ 0,0) • สร้าง: %hs",w->createdAt[0]?w->createdAt:"-");
        }
        label(d,28,ry+49,312,14,buf,RGB(132,158,184),DT_LEFT);
    }

    // Pagination bar (y=458..486)
    SelectObject(d,tiny);
    alphaBtn(d,18,458,96,28,L"< ก่อนหน้า",hover==CMD_WS_PAGE_PREV,0,0,page<=0);
    swprintf(buf,200,L"หน้า %d / %d",page+1,totalPages);
    label(d,118,458,132,28,buf,MUTE,DT_CENTER);
    alphaBtn(d,254,458,96,28,L"ถัดไป >",hover==CMD_WS_PAGE_NEXT,0,0,page+1>=totalPages);

    // Footer Row 1 (y=504..536)
    SelectObject(d,small);
    alphaBtn(d,12, 504,96, 32,L"ย้อนกลับ",       hover==CMD_WS_BACK,  0,0,ws->switching);
    alphaBtn(d,114,504,140,32,L"+ สร้างโลกใหม่", hover==CMD_WS_NEW,   ws->createMode,0,ws->switching || ws->reg.count>=WS_MAX_WORLDS);
    int selIsDefault=(sel && strcmp(sel->id,"world_default")==0);
    int delDisabled=(ws->switching || ws->reg.count<=1 || selIsActive || selIsDefault);
    int delArmed=(ws->deleteConfirmIdx==selIdx && !delDisabled);
    alphaBtn(d,260,504,96, 32,delArmed?L"ยืนยันลบ?":L"ลบโลก",hover==CMD_WS_DELETE,delArmed,0,delDisabled);

    // Footer Row 2 (y=544..582): Primary Enter button
    const wchar_t *enterLbl=selIsActive?L"▶  เข้าเล่นโลกนี้ (โลกปัจจุบัน)":L"▶  สลับโลก & เข้าเล่นทันที";
    alphaBtn(d,12,544,344,38,enterLbl,hover==CMD_WS_ENTER,0,1,!sel);

    SelectObject(d,tiny);
    label(d,12,588,344,18,L"Enter เข้าเล่น • Esc ย้อนกลับ • ↑↓ เลือกรายการโลก",MUTE,DT_CENTER);

    // =========================================================================
    // RIGHT PANEL: Mode A (World Details) or Mode B (Create New World)
    // =========================================================================
    int rx=382, rw=382;
    if(!ws->createMode){
        alphaFrame(d,rx,0,rw,WH,selIsActive?MINT:EDGE,CW_GLASS);
        vGrad(d,rx+6,6,rw-12,50,RGB(22,48,64),RGB(12,22,34));
        box(d,rx+6,56,rw-12,2,RGB(44,82,110));
        alphaTile(d,rx+12,11,40,IC_RACE,RGB(56,184,112),RGB(22,90,52),0,0,selIsActive,0,NULL,NULL);
        SelectObject(d,getFont(FONT_TITLE));
        label(d,rx+58,11,rw-72,22,sel?sel->name:L"รายละเอียดโลก",selIsActive?MINT:GOLD,DT_LEFT);
        SelectObject(d,tiny);
        label(d,rx+58,34,rw-72,18,selIsActive?L"โลกที่โหลดอยู่ในเกมตอนนี้ (พร้อมเข้าเล่นทันที)":L"รายละเอียดและการตั้งค่า WorldGen ของโลกนี้",CYAN,DT_LEFT);

        if(sel){
            // Tray 1: Main World Info (y=66..218)
            insetTray(d,rx+14,66,rw-28,152,RGB(48,68,96));
            vGrad(d,rx+16,68,rw-32,20,RGB(24,38,60),RGB(16,26,42));
            SelectObject(d,tiny);
            label(d,rx+24,69,rw-48,18,L"ข้อมูลโลกผจญภัย",GOLD,DT_LEFT);

            SelectObject(d,small);
            swprintf(buf,200,L"ชื่อโลก: %ls",sel->name);
            label(d,rx+24,96,rw-48,22,buf,WHITE,DT_LEFT);
            if(sel->seed==0)wcscpy(buf,L"World Seed: เดิม (ตามตัวเกม)");
            else swprintf(buf,200,L"World Seed: %u",sel->seed);
            label(d,rx+24,122,rw-48,22,buf,GOLD,DT_LEFT);

            SelectObject(d,tiny);
            if(sel->dbExists){
                double mb = (double)sel->dbSizeBytes / (1024.0 * 1024.0);
                if(mb >= 1.0)
                    swprintf(buf,200,L"ไฟล์เซฟโลก: %hs (%.1f MB • แยกอิสระ)",selIsActive?"Save\\world.db":"ThaiRPG_Worlds\\*.db",mb);
                else
                    swprintf(buf,200,L"ไฟล์เซฟโลก: %hs (%u KB • แยกอิสระ)",selIsActive?"Save\\world.db":"ThaiRPG_Worlds\\*.db",(unsigned)(sel->dbSizeBytes/1024ULL));
            }else{
                wcscpy(buf,L"ไฟล์เซฟโลก: ยังไม่สร้าง (จะสร้าง .db ใหม่เริ่มที่ 0,0)");
            }
            label(d,rx+24,150,rw-48,18,buf,selIsDefault?MINT:CYAN,DT_LEFT);

            swprintf(buf,200,L"สร้างเมื่อ: %hs",sel->createdAt[0]?sel->createdAt:"-");
            label(d,rx+24,172,rw-48,18,buf,MUTE,DT_LEFT);
            swprintf(buf,200,L"เล่นล่าสุด: %hs",sel->lastPlayed[0]?sel->lastPlayed:"-");
            label(d,rx+24,192,rw-48,18,buf,MUTE,DT_LEFT);

            // Tray 2: WorldGen Summary (y=226..382)
            insetTray(d,rx+14,226,rw-28,156,RGB(48,80,76));
            vGrad(d,rx+16,228,rw-32,20,RGB(20,44,44),RGB(14,28,30));
            SelectObject(d,tiny);
            label(d,rx+24,229,rw-48,18,L"การตั้งค่าการสร้างโลก (WorldGen)",MINT,DT_LEFT);

            swprintf(buf,200,L"• ปรับแต่งสร้างโลก: %ls",sel->enableWorldGen?L"เปิดใช้งาน":L"ปิด (วานิลลา)");
            label(d,rx+24,256,rw-48,18,buf,sel->enableWorldGen?MINT:MUTE,DT_LEFT);
            swprintf(buf,200,L"• โหมดไบโอม: %ls",wgBiomeModeLabel(sel->biomeMode));
            label(d,rx+24,278,rw-48,18,buf,sel->enableWorldGen?CYAN:MUTE,DT_LEFT);
            swprintf(buf,200,L"• ปิดมหาสมุทร (NoOcean): %ls",sel->noOcean?L"เปิด":L"ปิด");
            label(d,rx+24,300,rw-48,18,buf,sel->noOcean?WHITE:MUTE,DT_LEFT);
            swprintf(buf,200,L"• ปลดจุดเกิดทุกไบโอม: %ls",sel->unrestrictedSpawn?L"เปิด (ทุกไบโอม)":L"ปิด (ปกติ)");
            label(d,rx+24,322,rw-48,18,buf,sel->unrestrictedSpawn?WHITE:MUTE,DT_LEFT);
            swprintf(buf,200,L"• ความสูงภูเขา: %ls   •   ฝูงมอนเพิ่ม: +%u จุด",wgTerrainLabel(sel->terrainScalePct),sel->extraMobSpawns);
            label(d,rx+24,344,rw-48,18,buf,WHITE,DT_LEFT);

            // Tray 3: Mode Description & Switch Info (y=390..598)
            insetTray(d,rx+14,390,rw-28,208,RGB(48,68,96));
            vGrad(d,rx+16,392,rw-32,20,RGB(24,38,60),RGB(16,26,42));
            label(d,rx+24,393,rw-48,18,L"รายละเอียดโหมดไบโอม & การสลับโลก",GOLD,DT_LEFT);

            labelWrap(d,rx+24,420,rw-48,74,wgBiomeModeDesc(sel->biomeMode),WHITE);
            box(d,rx+24,500,rw-48,1,RGB(46,66,94));

            if(ws->statusMsg[0]){
                labelWrap(d,rx+24,510,rw-48,76,ws->statusMsg,ws->switching?MINT:GOLD);
            }else if(selIsActive){
                labelWrap(d,rx+24,510,rw-48,76,L"โลกนี้กำลังใช้งานอยู่ — กด \"เข้าเล่นโลกนี้\" หรือ Enter เพื่อลุยต่อทันที (พิมพ์ /world กลางเกมเพื่อกลับมาหน้านี้ได้ทุกเมื่อ)",MINT);
            }else{
                labelWrap(d,rx+24,510,rw-48,76,L"แต่ละโลกแยกไฟล์ world.db อิสระ เมื่อสลับโลก ระบบจะสำรองไฟล์ก่อน แล้วย้ายโดยไม่ทับโลกอื่น แล้วโหลดตัวละครเดิมโดยไม่ปิดเกม",CYAN);
            }
        }
    }else{
        // Mode B: Create New World inline
        alphaFrame(d,rx,0,rw,WH,MINT,CW_GLASS);
        vGrad(d,rx+6,6,rw-12,50,RGB(20,56,48),RGB(12,26,28));
        box(d,rx+6,56,rw-12,2,RGB(44,104,88));
        alphaTile(d,rx+12,11,40,IC_ORB,RGB(78,224,148),RGB(24,104,64),0,0,1,0,NULL,NULL);
        SelectObject(d,getFont(FONT_TITLE));
        label(d,rx+58,11,rw-72,22,L"สร้างโลกใหม่",MINT,DT_LEFT);
        SelectObject(d,tiny);
        label(d,rx+58,34,rw-72,18,L"ตั้งชื่อโลก สุ่ม Seed และเลือกโหมดไบโอมในหน้านี้",CYAN,DT_LEFT);

        // Tray 1: World Name + Seed (y=66..202)
        insetTray(d,rx+14,66,rw-28,136,RGB(48,80,76));
        SelectObject(d,tiny);
        label(d,rx+22,74,rw-44,18,L"ชื่อโลก (คลิกช่องด้านล่างแล้วพิมพ์ไทย / อังกฤษได้):",GOLD,DT_LEFT);
        {
            int nf=(ws->focusField==1);
            COLORREF nbd=nf?GOLD:(hover==CMD_WS_CREATE_NAME?CYAN:RGB(68,94,126));
            box(d,rx+22,96,rw-44,32,INK);
            box(d,rx+23,97,rw-46,30,nbd);
            box(d,rx+25,99,rw-50,26,RGB(12,20,34));
            SelectObject(d,small);
            if(ws->newName[0]){
                swprintf(buf,200,L"%ls%ls",ws->newName,(nf && ws->caretOn)?L"|":L"");
                label(d,rx+32,96,rw-64,32,buf,WHITE,DT_LEFT);
            }else if(nf){
                label(d,rx+32,96,rw-64,32,ws->caretOn?L"|":L"",GOLD,DT_LEFT);
            }else{
                SelectObject(d,tiny);
                label(d,rx+32,96,rw-64,32,L"เว้นว่าง = ตั้งชื่ออัตโนมัติ (โลกใหม่ #...)",RGB(118,142,168),DT_LEFT);
            }
        }

        SelectObject(d,tiny);
        label(d,rx+22,138,rw-44,18,L"World Seed (ตัวเลขสูงสุด 9 หลัก • 0 = เดิมตามเกม):",GOLD,DT_LEFT);
        {
            int sf=(ws->focusField==2);
            COLORREF sbd=sf?GOLD:(hover==CMD_WS_CREATE_SEED?CYAN:RGB(68,94,126));
            box(d,rx+22,160,186,30,INK);
            box(d,rx+23,161,184,28,sbd);
            box(d,rx+25,163,180,24,RGB(12,20,34));
            SelectObject(d,small);
            if(ws->newSeedStr[0]){
                swprintf(buf,200,L"%ls%ls",ws->newSeedStr,(sf && ws->caretOn)?L"|":L"");
                label(d,rx+30,160,170,30,buf,GOLD,DT_LEFT);
            }else if(sf){
                label(d,rx+30,160,170,30,ws->caretOn?L"|":L"",GOLD,DT_LEFT);
            }else{
                SelectObject(d,tiny);
                label(d,rx+30,160,170,30,L"0 (เดิมตามเกม)",MUTE,DT_LEFT);
            }
            SelectObject(d,tiny);
            alphaBtn(d,rx+214,160,82,30,L"สุ่ม Seed",hover==CMD_WS_CREATE_RAND,0,1,0);
            alphaBtn(d,rx+302,160,58,30,L"เดิม (0)",hover==CMD_WS_CREATE_CLEARSEED,0,0,0);
        }

        // Tray 2: WorldGen Controls (y=210..442)
        insetTray(d,rx+14,210,rw-28,232,RGB(48,68,96));
        drawToggleRow(d,rx+22, 218,166,26,L"เปิดปรับแต่งสร้างโลก",   ws->newWg.enableWorldGen,    hover==CMD_WS_CREATE_ENABLE);
        drawToggleRow(d,rx+194,218,166,26,L"ปิดมหาสมุทร (NoOcean)",  ws->newWg.noOcean,           hover==CMD_WS_CREATE_NOOCEAN);
        drawToggleRow(d,rx+22, 248,166,26,L"ปลดจุดเกิดทุกไบโอม",     ws->newWg.unrestrictedSpawn, hover==CMD_WS_CREATE_SPAWN);
        drawToggleRow(d,rx+194,248,166,26,L"สุ่ม Seed ทุกเปิดเกม",   ws->newWg.autoRandomSeed,    hover==CMD_WS_CREATE_AUTORND);

        SelectObject(d,tiny);
        label(d,rx+22,284,96,26,L"โหมดไบโอม:",GOLD,DT_LEFT);
        alphaBtn(d,rx+120,284,26,26,L"<",hover==CMD_WS_CREATE_BIOME_PREV,0,0,0);
        insetTray(d,rx+150,284,180,26,hover==CMD_WS_CREATE_BIOME_NEXT?GOLD:RGB(64,86,118));
        label(d,rx+154,284,172,26,wgBiomeModeLabel(ws->newWg.biomeMode),ws->newWg.enableWorldGen?CYAN:MUTE,DT_CENTER);
        alphaBtn(d,rx+334,284,26,26,L">",hover==CMD_WS_CREATE_BIOME_NEXT,0,0,0);

        label(d,rx+22,318,96,26,L"ความสูงภูเขา:",GOLD,DT_LEFT);
        alphaBtn(d,rx+120,318,26,26,L"<",hover==CMD_WS_CREATE_TERR_PREV,0,0,0);
        insetTray(d,rx+150,318,180,26,hover==CMD_WS_CREATE_TERR_NEXT?GOLD:RGB(64,86,118));
        label(d,rx+154,318,172,26,wgTerrainLabel(ws->newWg.terrainScalePct),ws->newWg.enableWorldGen?WHITE:MUTE,DT_CENTER);
        alphaBtn(d,rx+334,318,26,26,L">",hover==CMD_WS_CREATE_TERR_NEXT,0,0,0);

        label(d,rx+22,352,122,26,L"ฝูงมอนเพิ่ม/โซน:",GOLD,DT_LEFT);
        alphaBtn(d,rx+150,352,28,26,L"-",hover==CMD_WS_CREATE_MOBS_DEC,0,0,0);
        insetTray(d,rx+182,352,148,26,hover==CMD_WS_CREATE_MOBS_INC?GOLD:RGB(64,86,118));
        if(ws->newWg.extraMobSpawns==0)wcscpy(buf,L"+0 จุด (ปกติ)");
        else swprintf(buf,200,L"+%u จุด/โซนใหม่",ws->newWg.extraMobSpawns);
        label(d,rx+186,352,140,26,buf,(ws->newWg.enableWorldGen&&ws->newWg.extraMobSpawns)?MINT:MUTE,DT_CENTER);
        alphaBtn(d,rx+334,352,26,26,L"+",hover==CMD_WS_CREATE_MOBS_INC,0,0,0);

        box(d,rx+22,382,rw-44,1,RGB(46,66,94));
        labelWrap(d,rx+22,388,rw-44,50,wgBiomeModeDesc(ws->newWg.biomeMode),MUTE);

        // Tray 3: Tip / Status (y=450..534)
        insetTray(d,rx+14,450,rw-28,84,RGB(48,68,96));
        SelectObject(d,tiny);
        if(ws->statusMsg[0]){
            labelWrap(d,rx+24,460,rw-48,66,ws->statusMsg,ws->switching?MINT:GOLD);
        }else{
            labelWrap(d,rx+24,460,rw-48,66,L"เมื่อกด \"สร้าง & เข้าเล่นเลย\" ระบบจะสร้างไฟล์ world.db ใหม่แยกอิสระสำหรับโลกนี้ ปรับภูมิประเทศตาม Seed แล้วโหลดตัวละครเดิมโดยไม่ปิดเกม (กด Tab สลับช่องพิมพ์)",MUTE);
        }

        // Footer buttons (y=544..582)
        SelectObject(d,small);
        alphaBtn(d,rx+14, 544,120,38,L"ยกเลิก",hover==CMD_WS_CREATE_CANCEL,0,0,ws->switching);
        alphaBtn(d,rx+142,544,226,38,ws->switching?L"กำลังสร้างโลก...":L"✓  สร้าง & เข้าเล่นเลย",hover==CMD_WS_CREATE_CONFIRM,0,1,ws->switching);
    }

    SelectObject(d,old);
}

static SettingsDraft snapshotSettings(void){
    SettingsDraft c;
    memset(&c,0,sizeof c);
    AcquireSRWLockShared(&lock);
    c.regionUnlock     = regionUnlock;
    c.enableZones      = (int)mCfg.enableZones;
    c.enableAffixes    = (int)mCfg.enableAffixes;
    c.enableBossEnrage = (int)mCfg.enableBossEnrage;
    c.showHud          = 1;
    c.showTracker      = showTracker;
    c.killMult         = multiplier;
    c.eliteChance      = mCfg.eliteChance;
    c.champChance      = mCfg.championChance;
    c.mythicChance     = mCfg.mythicChance;
    c.bossEnrageHpPct  = mCfg.bossEnrageHpPct;
    c.bind3Idx         = bindIndexFromCode(mBindName3);
    c.bind4Idx         = bindIndexFromCode(mBindName4);
    c.bind5Idx         = bindIndexFromCode(mBindName5);
    c.wg               = wgCfg;
    ReleaseSRWLockShared(&lock);
    return c;
}

static void resetSettingsDraft(SettingsDraft *c){
    c->regionUnlock     = 1;
    c->enableZones      = 1;
    c->enableAffixes    = 1;
    c->enableBossEnrage = 1;
    c->showHud          = 1;
    c->showTracker      = 1;
    c->killMult         = 2;
    c->eliteChance      = 14;
    c->champChance      = 6;
    c->mythicChance     = 2;
    c->bossEnrageHpPct  = 40;
    c->bind3Idx         = bindIndexFromCode(L"NONE");
    c->bind4Idx         = bindIndexFromCode(L"ACTIVE");
    c->bind5Idx         = bindIndexFromCode(L"NONE");
}

static void applySettingsCmd(SettingsDraft *c,int cmd){
    if(cmd==CMD_CFG_REGION)      { c->regionUnlock=!c->regionUnlock; return; }
    if(cmd==CMD_CFG_ZONES)       { c->enableZones=!c->enableZones; return; }
    if(cmd==CMD_CFG_AFFIX)       { c->enableAffixes=!c->enableAffixes; return; }
    if(cmd==CMD_CFG_ENRAGE)      { c->enableBossEnrage=!c->enableBossEnrage; return; }
    if(cmd==CMD_CFG_HUD)         { c->showHud=1; return; }
    if(cmd==CMD_CFG_TRACKER)     { c->showTracker=!c->showTracker; return; }
    if(cmd==CMD_CFG_EXP1)        { c->killMult=1; return; }
    if(cmd==CMD_CFG_EXP2)        { c->killMult=2; return; }
    if(cmd==CMD_CFG_EXP3)        { c->killMult=3; return; }
    if(cmd==CMD_CFG_EXP5)        { c->killMult=5; return; }
    if(cmd==CMD_CFG_ELITE_DEC)   { if(c->eliteChance>=2)c->eliteChance-=2; else c->eliteChance=0; return; }
    if(cmd==CMD_CFG_ELITE_INC)   { c->eliteChance=min(80u,c->eliteChance+2u); return; }
    if(cmd==CMD_CFG_CHAMP_DEC)   { if(c->champChance>=1)c->champChance-=1; return; }
    if(cmd==CMD_CFG_CHAMP_INC)   { c->champChance=min(50u,c->champChance+1u); return; }
    if(cmd==CMD_CFG_MYTHIC_DEC)  { if(c->mythicChance>=1)c->mythicChance-=1; return; }
    if(cmd==CMD_CFG_MYTHIC_INC)  { c->mythicChance=min(30u,c->mythicChance+1u); return; }
    if(cmd==CMD_CFG_ENRAGE_DEC)  { c->bossEnrageHpPct=(c->bossEnrageHpPct>15u)?(c->bossEnrageHpPct-5u):10u; return; }
    if(cmd==CMD_CFG_ENRAGE_INC)  { c->bossEnrageHpPct=min(90u,c->bossEnrageHpPct+5u); return; }
    if(cmd==CMD_CFG_M3_PREV)     { c->bind3Idx=(c->bind3Idx+BIND_CHOICE_COUNT-1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M3_NEXT)     { c->bind3Idx=(c->bind3Idx+1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M4_PREV)     { c->bind4Idx=(c->bind4Idx+BIND_CHOICE_COUNT-1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M4_NEXT)     { c->bind4Idx=(c->bind4Idx+1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M5_PREV)     { c->bind5Idx=(c->bind5Idx+BIND_CHOICE_COUNT-1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_M5_NEXT)     { c->bind5Idx=(c->bind5Idx+1)%BIND_CHOICE_COUNT; return; }
    if(cmd==CMD_CFG_RESET)       { resetSettingsDraft(c); return; }
    if(cmd==CMD_WG_ENABLE)       { c->wg.enableWorldGen=!c->wg.enableWorldGen; return; }
    if(cmd==CMD_WG_NOOCEAN)      { c->wg.noOcean=!c->wg.noOcean; return; }
    if(cmd==CMD_WG_BIOME_PREV)   { c->wg.biomeMode=(c->wg.biomeMode+WG_BIOME_COUNT-1)%WG_BIOME_COUNT; return; }
    if(cmd==CMD_WG_BIOME_NEXT)   { c->wg.biomeMode=(c->wg.biomeMode+1)%WG_BIOME_COUNT; return; }
    if(cmd==CMD_WG_TERRAIN_PREV) {
        unsigned p=sanitizeTerrainScale(c->wg.terrainScalePct);
        c->wg.terrainScalePct=(p==75)?150:(p==100)?75:(p==125)?100:125; return;
    }
    if(cmd==CMD_WG_TERRAIN_NEXT) {
        unsigned p=sanitizeTerrainScale(c->wg.terrainScalePct);
        c->wg.terrainScalePct=(p==75)?100:(p==100)?125:(p==125)?150:75; return;
    }
    if(cmd==CMD_WG_MOBS_DEC)     { if(c->wg.extraMobSpawns>0)c->wg.extraMobSpawns--; return; }
    if(cmd==CMD_WG_MOBS_INC)     { if(c->wg.extraMobSpawns<4)c->wg.extraMobSpawns++; return; }
    if(cmd==CMD_WG_SEED_RAND)    { c->wg.worldSeed=generateRandomWorldSeed(); c->wg.enableWorldGen=1; return; }
    if(cmd==CMD_WG_SEED_CLEAR)   { c->wg.worldSeed=0; return; }
    if(cmd==CMD_WG_AUTOSEED)     { c->wg.autoRandomSeed=!c->wg.autoRandomSeed; return; }
    if(cmd==CMD_WG_SPAWN)        { c->wg.unrestrictedSpawn=!c->wg.unrestrictedSpawn; return; }
}

static int commitSettings(const SettingsDraft *c){
    if(!c || !file[0])return 0;
    wchar_t b[32];
    int ok=1;
    AcquireSRWLockExclusive(&lock);
    ok &= WritePrivateProfileStringW(L"Settings",L"RegionUnlock",c->regionUnlock?L"1":L"0",file)!=0;
    ok &= WritePrivateProfileStringW(L"Settings",L"ShowHud",L"1",file)!=0;
    ok &= WritePrivateProfileStringW(L"Settings",L"ShowTracker",c->showTracker?L"1":L"0",file)!=0;
    swprintf(b,32,L"%u",(c->killMult==1||c->killMult==3||c->killMult==5)?c->killMult:2u);
    ok &= WritePrivateProfileStringW(L"Settings",L"KillMultiplier",b,file)!=0;

    ok &= WritePrivateProfileStringW(L"Zones",L"EnableZones",c->enableZones?L"1":L"0",file)!=0;
    ok &= WritePrivateProfileStringW(L"Monsters",L"EnableAffixes",c->enableAffixes?L"1":L"0",file)!=0;
    ok &= WritePrivateProfileStringW(L"Monsters",L"EnableBossEnrage",c->enableBossEnrage?L"1":L"0",file)!=0;
    swprintf(b,32,L"%u",min(80u,c->eliteChance));
    ok &= WritePrivateProfileStringW(L"Monsters",L"EliteChance",b,file)!=0;
    swprintf(b,32,L"%u",min(50u,c->champChance));
    ok &= WritePrivateProfileStringW(L"Monsters",L"ChampionChance",b,file)!=0;
    swprintf(b,32,L"%u",min(30u,c->mythicChance));
    ok &= WritePrivateProfileStringW(L"Monsters",L"MythicChance",b,file)!=0;
    swprintf(b,32,L"%u",max(10u,min(90u,c->bossEnrageHpPct)));
    ok &= WritePrivateProfileStringW(L"Monsters",L"BossEnrageHpPct",b,file)!=0;

    int i3=(c->bind3Idx>=0&&c->bind3Idx<BIND_CHOICE_COUNT)?c->bind3Idx:0;
    int i4=(c->bind4Idx>=0&&c->bind4Idx<BIND_CHOICE_COUNT)?c->bind4Idx:0;
    int i5=(c->bind5Idx>=0&&c->bind5Idx<BIND_CHOICE_COUNT)?c->bind5Idx:0;
    ok &= WritePrivateProfileStringW(L"Controls",L"Mouse3",kBindChoices[i3].code,file)!=0;
    ok &= WritePrivateProfileStringW(L"Controls",L"Mouse4",kBindChoices[i4].code,file)!=0;
    ok &= WritePrivateProfileStringW(L"Controls",L"Mouse5",kBindChoices[i5].code,file)!=0;

    if(ok){
        regionUnlock          = c->regionUnlock?1:0;
        showHud               = 1;
        showTracker           = c->showTracker?1:0;
        multiplier            = (c->killMult==1||c->killMult==3||c->killMult==5)?c->killMult:2u;
        mCfg.enableZones      = c->enableZones?1u:0u;
        mCfg.enableAffixes    = c->enableAffixes?1u:0u;
        mCfg.enableBossEnrage = c->enableBossEnrage?1u:0u;
        mCfg.eliteChance      = min(80u,c->eliteChance);
        mCfg.championChance   = min(50u,c->champChance);
        mCfg.mythicChance     = min(30u,c->mythicChance);
        mCfg.bossEnrageHpPct  = max(10u,min(90u,c->bossEnrageHpPct));
        wcsncpy(mBindName3,kBindChoices[i3].code,15); mBindName3[15]=0;
        wcsncpy(mBindName4,kBindChoices[i4].code,15); mBindName4[15]=0;
        wcsncpy(mBindName5,kBindChoices[i5].code,15); mBindName5[15]=0;
        mBind3 = parseBindName(mBindName3);
        mBind4 = parseBindName(mBindName4);
        mBind5 = parseBindName(mBindName5);
        InterlockedExchange(&mHeld3,0); InterlockedExchange(&mHeld4,0); InterlockedExchange(&mHeld5,0);
        // WorldGen is intentionally NOT overwritten from [O] — create/switch worlds via World Manager (/world)
        queueSound(SFX_SKILL_UP);
        queueChat(L"[ThaiRPG] บันทึกการตั้งค่าเรียบร้อยแล้ว (มีผลใช้งานทันที!)",0.45f,0.95f,0.75f);
        report("settings saved ingame",1);
    }
    ReleaseSRWLockExclusive(&lock);
    return ok;
}

static int panelDirty(const Panel *p){
    return memcmp(p->draft.points,p->initial.points,sizeof p->draft.points)!=0 ||
           memcmp(p->draft.skills,p->initial.skills,sizeof p->draft.skills)!=0 ||
           (p->draft.spec?1u:0u)!=(p->initial.spec?1u:0u);
}

static int commitPanel(Panel *p){
    int ok=0;
    AcquireSRWLockExclusive(&lock);
    if(state.player && state.player==p->initial.player && state.level>=p->initial.level &&
       !wcscmp(state.key,p->initial.key) && !memcmp(state.points,p->initial.points,sizeof state.points) && validSkills(&p->draft)){
        unsigned *a=p->draft.points, *k=p->draft.skills;
        unsigned newSpec=p->draft.spec?1u:0u;
        wchar_t buf[128],ext[64],spBuf[8];
        swprintf(buf,128,L"%u,%u,%u,%u,%u,%u,%u,%u,%u",a[0],a[1],a[2],a[3],a[4],k[0],k[1],k[2],k[3]);
        swprintf(ext,64,L"%u,%u,%u",a[5],a[6],k[4]);
        swprintf(spBuf,8,L"%u",newSpec);
        if(WritePrivateProfileStringW(state.key,L"points",buf,file) &&
           WritePrivateProfileStringW(state.key,L"v24",ext,file) &&
           WritePrivateProfileStringW(state.key,L"spec",spBuf,file)){
            memcpy(state.points,a,sizeof state.points);
            memcpy(state.skills,k,sizeof state.skills);
            state.spec=newSpec;
            memcpy(p->initial.points,a,sizeof p->initial.points);
            memcpy(p->initial.skills,k,sizeof p->initial.skills);
            p->initial.spec=newSpec;
            InterlockedExchange(&pendingSpecSync,(LONG)(newSpec?2:1));
            queueSound(SFX_SKILL_UP);
            ok=1;
        }
    }
    ReleaseSRWLockExclusive(&lock);return ok;
}

static void autoAllocateDraft(State *s){
    unsigned w[STAT_COUNT]={0};
    specAutoWeights(s->cls,s->spec,w);
    unsigned sumW=0;
    for(int i=0;i<STAT_COUNT;i++)sumW+=w[i];
    unsigned rem=available(s);
    if(rem>0 && sumW>0){
        unsigned base=rem;
        for(int i=0;i<STAT_COUNT;i++){
            unsigned add=(unsigned)(((uint64_t)base*w[i])/sumW);
            s->points[i]+=add;
            rem-=add;
        }
        unsigned k=0;
        while(rem>0 && k<STAT_COUNT*4){
            int idx=(int)(k%STAT_COUNT);
            if(w[idx]>0){s->points[idx]++;rem--;}
            k++;
        }
    }
    unsigned srem=skillBudget(s)>skillUsed(s)?skillBudget(s)-skillUsed(s):0;
    static const int order[SKILL_COUNT]={4,0,1,2,3};
    while(srem>0){
        int progressed=0;
        for(int j=0;j<SKILL_COUNT && srem>0;j++){
            int si=order[j];
            if((si==1 && !s->skills[0])||(si==3 && !s->skills[2]))continue;
            if(s->skills[si]<SKILL_CAP){s->skills[si]++;srem--;progressed=1;}
        }
        if(!progressed)break;
    }
}

static void chooseStep(Panel *p,int cmd,int amt){
    if(amt<=0)amt=1;
    if(cmd==CMD_STEP_1){p->step=1;return;}
    if(cmd==CMD_STEP_5){p->step=5;return;}
    if(cmd==CMD_STEP_10){p->step=10;return;}
    if(cmd==CMD_STEP_50){p->step=50;return;}
    if(cmd==CMD_STEP_MAX){p->step=9999;return;}
    if(cmd==CMD_SPEC_0){p->draft.spec=0;return;}
    if(cmd==CMD_SPEC_1){p->draft.spec=1;return;}
    if(cmd==CMD_AUTO){autoAllocateDraft(&p->draft);return;}
    if(cmd==CMD_RESET){memset(p->draft.points,0,sizeof p->draft.points);memset(p->draft.skills,0,sizeof p->draft.skills);return;}
    if(cmd>=1 && cmd<=STAT_COUNT){
        unsigned freeP=available(&p->draft);
        unsigned add=(amt>=9999)?freeP:min((unsigned)amt,freeP);
        p->draft.points[cmd-1]+=add;
        return;
    }
    if(cmd>=11 && cmd<=10+STAT_COUNT){
        unsigned cur=p->draft.points[cmd-11];
        unsigned sub=(amt>=9999)?cur:min((unsigned)amt,cur);
        p->draft.points[cmd-11]-=sub;
        return;
    }
    if(cmd>=20 && cmd<20+SKILL_COUNT){
        int i=cmd-20;
        if((i==1 && !p->draft.skills[0])||(i==3 && !p->draft.skills[2]))return;
        unsigned kFree=skillBudget(&p->draft)>skillUsed(&p->draft)?skillBudget(&p->draft)-skillUsed(&p->draft):0;
        unsigned room=(p->draft.skills[i]<SKILL_CAP)?(SKILL_CAP-p->draft.skills[i]):0;
        unsigned capAdd=min(kFree,room);
        unsigned add=(amt>=9999)?capAdd:min((unsigned)amt,capAdd);
        p->draft.skills[i]+=add;
        return;
    }
    if(cmd>=30 && cmd<30+SKILL_COUNT){
        int i=cmd-30;
        unsigned minKeep=((i==0 && p->draft.skills[1]>0)||(i==2 && p->draft.skills[3]>0))?1u:0u;
        unsigned canSub=(p->draft.skills[i]>minKeep)?(p->draft.skills[i]-minKeep):0u;
        unsigned sub=(amt>=9999)?canSub:min((unsigned)amt,canSub);
        p->draft.skills[i]-=sub;
        return;
    }
}
static void choose(Panel *p,int cmd){
    chooseStep(p,cmd,p->step>0?p->step:1);
}

static INT_PTR CALLBACK panelProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    Panel *p=(Panel*)GetWindowLongPtrW(h,DWLP_USER);
    if(msg==WM_INITDIALOG){
        p=(Panel*)lp;SetWindowLongPtrW(h,DWLP_USER,lp);
        RECT r;GetWindowRect(GetWindow(h,GW_OWNER),&r);
        int x=(r.left+r.right-W)/2,y=(r.top+r.bottom-H)/2;
        MONITORINFO mi={sizeof mi};GetMonitorInfoW(MonitorFromRect(&r,MONITOR_DEFAULTTONEAREST),&mi);
        x=max(mi.rcWork.left,min(x,mi.rcWork.right-W));y=max(mi.rcWork.top,min(y,mi.rcWork.bottom-H));
        SetWindowPos(h,HWND_TOP,x,y,W,H,SWP_NOACTIVATE);
        ClipCursor(NULL);p->mx=W/2;p->my=80;p->showMouse=1;
        SetCursor(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));SetFocus(h);return FALSE;
    }
    if(!p)return FALSE;
    int cmd=0,prevHover=p->hover;
    switch(msg){
        case WM_ERASEBKGND:return TRUE;
        case WM_SETCURSOR:SetCursor(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));return TRUE;
        case WM_PAINT:{
            PAINTSTRUCT ps;HDC dest=BeginPaint(h,&ps),d=CreateCompatibleDC(dest);
            HBITMAP surface=CreateCompatibleBitmap(dest,W,H);HGDIOBJ old=SelectObject(d,surface);
            render(d,p);BitBlt(dest,0,0,W,H,d,0,0,SRCCOPY);
            SelectObject(d,old);DeleteObject(surface);DeleteDC(d);EndPaint(h,&ps);return TRUE;
        }
        case WM_MOUSEMOVE:case WM_RBUTTONDOWN:case WM_LBUTTONDOWN:{
            p->mx=(short)LOWORD(lp);p->my=(short)HIWORD(lp);p->showMouse=1;
            p->hover=hitStatus(p->mx,p->my);
            if(msg==WM_LBUTTONDOWN)cmd=p->hover;
            else if(msg==WM_RBUTTONDOWN){if((p->hover>=1&&p->hover<=STAT_COUNT)||(p->hover>=20&&p->hover<20+SKILL_COUNT))cmd=10+p->hover;}
            else {TRACKMOUSEEVENT t={sizeof t,TME_LEAVE,h,0};TrackMouseEvent(&t);if(p->hover==prevHover)return TRUE;}
            break;
        }
        case WM_MOUSEWHEEL:{
            POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
            ScreenToClient(h,&pt);
            int hh=hitStatus(pt.x,pt.y);
            if((hh>=1&&hh<=STAT_COUNT)||(hh>=20&&hh<20+SKILL_COUNT)){
                cmd=((short)HIWORD(wp)>0)?hh:(hh+10);
            }else return TRUE;
            break;
        }
        case WM_MOUSELEAVE:p->showMouse=0;p->hover=0;if(prevHover==0)return TRUE;break;
        case WM_COMMAND:cmd=LOWORD(wp)==IDOK?CMD_CONFIRM:CMD_CANCEL;break;
        case WM_CLOSE:cmd=CMD_CANCEL;break;
        case WM_KEYDOWN:case WM_SYSKEYDOWN:
            if(lp&(1L<<30))return TRUE;
            if(wp>='1'&&wp<='7')cmd=(int)wp-'0'+((GetKeyState(VK_SHIFT)&0x8000)?10:0);
            else if(wp==VK_RETURN)cmd=CMD_CONFIRM;
            else if(wp==VK_ESCAPE||wp=='P')cmd=CMD_CANCEL;
            else return FALSE;
            break;
        default:return FALSE;
    }
    if(cmd==CMD_CANCEL){EndDialog(h,0);return TRUE;}
    if(cmd==CMD_CONFIRM){if(commitPanel(p)){EndDialog(h,1);return TRUE;}p->failed=1;}
    else choose(p,cmd);
    InvalidateRect(h,NULL,FALSE);return TRUE;
}

static int fallbackWindow(Mod *m,HWND hwnd,UINT msg,WPARAM key,LPARAM lp){
    static int showing;
    if(!active||showing||(msg!=WM_KEYDOWN&&msg!=WM_SYSKEYDOWN)||key!='P'||(lp&(1L<<30)))return 0;
    Panel panel={0};
    AcquireSRWLockShared(&lock);panel.draft=panel.initial=state;ReleaseSRWLockShared(&lock);
    if(!panel.initial.player)return 0;
    showing=1;
    struct {DLGTEMPLATE dlg;WORD menu,cls,title;} spec={0};
    spec.dlg.style=WS_POPUP|DS_CENTER;spec.dlg.cx=240;spec.dlg.cy=240;
    POINT pos;RECT clip;BOOL hadClip=GetClipCursor(&clip),hadPos=GetCursorPos(&pos);
    HCURSOR prev=GetCursor();
    INT_PTR result=DialogBoxIndirectParamW(GetModuleHandleW(NULL),&spec.dlg,hwnd,panelProc,(LPARAM)&panel);
    if(hadPos)SetCursorPos(pos.x,pos.y);
    if(hadClip&&GetForegroundWindow()==hwnd)ClipCursor(&clip);
    SetCursor(prev);report("panel",result==-1?2:(unsigned)result);
    showing=0;return 1;
}

extern unsigned char paintOverlay(void *swap,const void *pixels,int w,int h,int hud,int dirty,int showCursor,int cx,int cy,float *outRect);
extern unsigned char paintSkillFx(void *swap,float r,float g,float b,float flashAlpha,float edgeAlpha,float burstProgress,float pulsePhase);

static void drawSkillFx(void *swap){
    if(retouch || !active)return;
    ULONGLONG now=GetTickCount64();
    ULONGLONG actStart=0,actUntil=0,lvUntil=0;
    unsigned cls=0;
    AcquireSRWLockShared(&lock);
    actStart=state.activeStartAt;
    ULONGLONG novaUntil=state.novaFxUntil;
    actUntil=state.activeUntil;
    lvUntil=state.levelUntil;
    cls=state.cls;
    ReleaseSRWLockShared(&lock);

    if(now<novaUntil){
        float remaining=min(1.f,(float)(novaUntil-now)/550.f);
        paintSkillFx(swap,1.f,.29f,.035f,remaining,.48f*remaining,1.f-remaining,1.f-remaining);
    }else if(now<actUntil){
        float r=1.0f,g=0.80f,b=0.25f;
        if(cls==CLS_WARRIOR){r=1.0f;g=0.38f;b=0.14f;}
        else if(cls==CLS_RANGER){r=0.22f;g=0.96f;b=0.56f;}
        else if(cls==CLS_MAGE){r=0.48f;g=0.62f;b=1.0f;}
        else if(cls==CLS_ROGUE){r=0.96f;g=0.22f;b=0.58f;}
        ULONGLONG elapsed=(now>=actStart)?(now-actStart):9999ULL;
        float burst=(elapsed<550ULL)?((float)elapsed/550.0f):1.0f;
        float flash=(elapsed<550ULL)?(1.0f-burst):0.0f;
        float remFrac=(float)(actUntil-now)/1200.0f;
        if(remFrac>1.0f)remFrac=1.0f;
        float edge=0.55f*remFrac;
        float phase=(float)(now%2000ULL)/2000.0f;
        paintSkillFx(swap,r,g,b,flash,edge,burst,phase);
    }else if(now<lvUntil){
        ULONGLONG rem=lvUntil-now;
        if(rem>2300ULL){
            float burst=(float)(3000ULL-rem)/700.0f;
            if(burst<0.0f)burst=0.0f; if(burst>1.0f)burst=1.0f;
            paintSkillFx(swap,1.0f,0.85f,0.24f,(1.0f-burst)*0.85f,0.35f*(1.0f-burst),burst,burst);
        }
    }
}
static Panel ui;
static SRWLOCK panelLock=SRWLOCK_INIT;
static volatile LONG seenMouse,seenFrame,broken;
static float panelRect[5];

static void panelDims(int mode,int *pw,int *ph){
    if(mode==PANEL_QUESTS){*pw=QW;*ph=QH;}
    else if(mode==PANEL_FORGE){*pw=FW;*ph=FH;}
    else if(mode==PANEL_SETTINGS){*pw=SW;*ph=SH;}
    else if(mode==PANEL_WORLDS){*pw=WW;*ph=WH;}
    else{*pw=W;*ph=H;}
}
static int panelHit(int mode,int x,int y){
    if(mode==PANEL_QUESTS)return hitQuest(x,y);
    if(mode==PANEL_FORGE)return hitForge(x,y);
    if(mode==PANEL_SETTINGS)return hitSettings(x,y);
    if(mode==PANEL_WORLDS)return hitWorldSelect(x,y,&ui.ws);
    return hitStatus(x,y);
}

static void command(int cmd){
    if(cmd==CMD_CANCEL || cmd==CMD_QCLOSE || cmd==CMD_FCLOSE){opened=PANEL_NONE;return;}
    if(cmd==CMD_CFG_SAVE){
        if(commitSettings(&ui.cfg)){opened=PANEL_NONE;}
        else ui.failed=1;
        return;
    }
    if(cmd==CMD_CFG_OPEN_WORLDS){
        if(!retouch){
            opened=PANEL_NONE;
            InterlockedExchange(&g_wsPendingMidGameOpen,1);
        }
        return;
    }
    if(cmd>=CMD_CFG_REGION && cmd<=CMD_CFG_RESET){
        applySettingsCmd(&ui.cfg,cmd);
        return;
    }
    if(cmd>=CMD_FORGE_BASE && cmd<CMD_FORGE_BASE+FORGE_SLOTS){
        InterlockedExchange(&pendingForgeSlot,cmd-CMD_FORGE_BASE);
        return;
    }
    if(cmd==CMD_NQ_ACCEPT){
        AcquireSRWLockExclusive(&lock);
        nqAccept(&state);
        ui.draft=state;
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    if(cmd==CMD_NQ_DECLINE){
        AcquireSRWLockExclusive(&lock);
        nqDecline(&state);
        ui.draft=state;
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    if(cmd==CMD_QREROLL){
        AcquireSRWLockExclusive(&lock);
        for(int i=0;i<QUEST_COUNT;i++)state.quests[i].progress=0;
        saveQuests(&state);
        memcpy(ui.draft.quests,state.quests,sizeof state.quests);
        ReleaseSRWLockExclusive(&lock);
        return;
    }
    if(cmd==CMD_CONFIRM){
        if(commitPanel(&ui)){opened=PANEL_NONE;report("saved",1);}
        else ui.failed=1;
    }else choose(&ui,cmd);
}

static int clientToPanel(HWND h,int cx,int cy,int pw,int ph,int *outPx,int *outPy){
    RECT rc;
    if(!h || !GetClientRect(h,&rc) || rc.right<=rc.left || rc.bottom<=rc.top)return 0;
    float cw=(float)(rc.right-rc.left), ch=(float)(rc.bottom-rc.top);
    float rSnap[5];
    AcquireSRWLockShared(&panelLock);
    memcpy(rSnap,panelRect,sizeof rSnap);
    ReleaseSRWLockShared(&panelLock);
    float px0=rSnap[0], py0=rSnap[1], sc=rSnap[2], bbW=rSnap[3], bbH=rSnap[4];
    if(sc<=0.0f || bbW<=0.0f || bbH<=0.0f){
        bbW=cw;bbH=ch;
        float sx=(bbW-8.0f)/pw, sy=(bbH-8.0f)/ph;
        sc=sx<sy?sx:sy;
        if(sc>1.0f)sc=1.0f;
        if(sc<=0.0f)return 0;
        px0=(opened==PANEL_WORLDS)?(float)(int)((bbW-pw*sc)/2.0f)
                                  :((bbW>=pw*sc+56.0f)?28.0f:(float)(int)((bbW-pw*sc)/2.0f));
        py0=(float)(int)((bbH-ph*sc)/2.0f);
    }
    float bx=cx*(bbW/cw), by=cy*(bbH/ch);
    int px=(int)((bx-px0)/sc), py=(int)((by-py0)/sc);
    if(outPx)*outPx=px;
    if(outPy)*outPy=py;
    return (px>=0 && px<pw && py>=0 && py<ph);
}

enum { HUD_W=464, HUD_H=80 };
static void drawLevelBar(void *swap){
    static HDC d;
    static unsigned *pixels;
    static unsigned lastLevel,lastFree,lastXP,lastAward,lastSpeed,lastPrize,lastEffect,lastLost,lastGained,lastCls,lastSpec,lastQ0,lastQ2,lastTrk,lastActKey,lastSmith,lastRing,lastToastKind;
    static wchar_t lastToast[96];
    static int failed,failStreak,hasDrawn,retryWait;
    if(!active)return;
    if(failed){
        if(++retryWait<120)return;
        failed=0;failStreak=0;retryWait=0;hasDrawn=0;
    }
    if(owner && IsIconic(owner))return;
    AcquireSRWLockShared(&lock);
    unsigned level=state.player?state.level:0, freePoints=available(&state),xp=state.xp,cls=state.cls,spec=state.spec;
    unsigned speed=multiplier,prize=state.bonusLevels,smith=state.nearSmith,ring=state.zoneRing;
    unsigned npcFindKind=state.npcFindKind,npcFindClass=state.npcFindClass;
    int npcFindDist=state.npcFindDist,npcFindDir=state.npcFindDir;
    ULONGLONG now=GetTickCount64();
    unsigned award=now<state.until?state.award:0,lost=now<state.until?state.lost:0;
    unsigned gained=now<state.levelUntil?state.gained:0;
    unsigned qDoneBanner=(now<state.questUntil && state.questBanner)?1:0;
    unsigned effect=(award&&state.elite?1:0)|(award&&state.rare?2:0)|(gained?4+((now/200)%2)*4:0)|(qDoneBanner?16:0);
    unsigned q0p=state.quests[0].progress, q0t=state.quests[0].target;
    unsigned q2p=state.quests[2].progress, q2t=state.quests[2].target;
    unsigned trk=(unsigned)showTracker;
    wchar_t npcHud[96];
    npcHud[0]=0;
    if(state.npcOfferPending)swprintf(npcHud,96,L"[Y] รับเควส: %ls",state.npcOfferTitle);
    else if(state.npcQuestCount)swprintf(npcHud,96,L"เควส: %ls • [M]",nqActiveTitle(&state));
    wchar_t npcFindHud[96];
    State findSnap;
    memset(&findSnap,0,sizeof findSnap);
    findSnap.npcFindKind=npcFindKind;findSnap.npcFindClass=npcFindClass;
    findSnap.npcFindDist=npcFindDist;findSnap.npcFindDir=npcFindDir;
    formatNpcFindHud(npcFindHud,96,&findSnap);
    unsigned npcHudKey=state.npcOfferPending*100u+state.npcQuestCount*10u+state.npcQuestsDone;
    unsigned actState=0, actSec=0; // 0=locked, 1=ready, 2=active, 3=cooldown
    if(level>=ACTIVE_UNLOCK_LEVEL){
        if(now<state.activeUntil){actState=2;actSec=(unsigned)((state.activeUntil-now+999)/1000);}
        else if(now<state.activeReadyAt){actState=3;actSec=(unsigned)((state.activeReadyAt-now+999)/1000);}
        else actState=1;
    }
    unsigned toastKind=(now<state.skillToastUntil)?state.skillToastKind:0;
    wchar_t toast[96];
    if(toastKind){wcsncpy(toast,state.skillToast,95);toast[95]=0;}
    else toast[0]=0;
    ReleaseSRWLockShared(&lock);
    if(!level)return;
    if(!d){
        BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),HUD_W,-HUD_H,1,32,BI_RGB};
        d=CreateCompatibleDC(NULL);
        HBITMAP surface=d?CreateDIBSection(d,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0):NULL;
        if(!surface){failed=1;report("HUD bitmap error",1);return;}
        SelectObject(d,surface);SetBkMode(d,TRANSPARENT);
    }
    unsigned q0Key=(q0p<<16)|q0t, q2Key=(q2p<<16)|q2t, actKey=(actState<<16)|actSec;
    static unsigned lastNpcHudKey;
    static wchar_t lastNpcHud[96];
    static wchar_t lastNpcFindHud[96];
    int dirty=!hasDrawn || level!=lastLevel||freePoints!=lastFree||xp!=lastXP||award!=lastAward||speed!=lastSpeed||prize!=lastPrize||effect!=lastEffect||lost!=lastLost||gained!=lastGained||cls!=lastCls||spec!=lastSpec||q0Key!=lastQ0||q2Key!=lastQ2||trk!=lastTrk||actKey!=lastActKey||smith!=lastSmith||ring!=lastRing||toastKind!=lastToastKind||wcscmp(toast,lastToast)||npcHudKey!=lastNpcHudKey||wcscmp(npcHud,lastNpcHud)||wcscmp(npcFindHud,lastNpcFindHud);
    if(dirty){
        unsigned total=needed(level);
        wchar_t buf[96], corner[16];
        box(d,0,0,HUD_W,HUD_H,VOID_BG);
        // Leave the center clear for the native interaction key.
        alphaFrame(d,0,0,190,52,effect&4?GOLD:EDGE,CW_GLASS);
        alphaFrame(d,274,0,190,52,EDGE,CW_GLASS);

        HGDIOBJ old=SelectObject(d,getFont(FONT_HUD16));
        swprintf(buf,96,L"LV.%u • %ls",level,specTitle(cls,spec));
        label(d,53,5,130,20,buf,ALPHA_OR,DT_LEFT|DT_END_ELLIPSIS);
        SelectObject(d,getFont(FONT_TINY));
        // Alpha White-Bordered EXP Bar
        int bx=0, by=54, bw=HUD_W, bh=24;
        box(d,bx,by,bw,bh,INK);
        box(d,bx+1,by+1,bw-2,bh-2,EDGE);
        box(d,bx+2,by+2,bw-4,bh-4,RGB(12,18,26));
        int barW=bw-4;
        int filled=level>=MAX_LEVEL?barW:(int)((uint64_t)barW*xp/total);
        if(filled>0){
            vGrad(d,bx+2,by+2,filled,bh-4,RGB(98,202,255),RGB(28,112,208));
            box(d,bx+2,by+2,filled,2,RGB(184,238,255));
        }
        SelectObject(d,getFont(FONT_TINY));
        if(level>=MAX_LEVEL)swprintf(buf,96,L"MAX LEVEL (%u)",MAX_LEVEL);
        else swprintf(buf,96,L"EXP %u / %u",xp,total);
        label(d,bx,by-1,bw,bh+1,buf,WHITE,DT_CENTER|DT_END_ELLIPSIS);

        swprintf(buf,96,L"[F7] x%u",speed);
        label(d,15,by,120,bh,buf,WHITE,DT_LEFT);
        if(award&&prize)swprintf(buf,96,L"+%u EXP +%u LV",award,prize);
        else if(award)swprintf(buf,96,L"+%u EXP",award);
        else if(freePoints)swprintf(buf,96,L"[P] %u แต้ม",freePoints);
        else wcscpy(buf,L"[P] สกิล");
        label(d,308,by,140,bh,buf,(award||freePoints)?MINT:CYAN,DT_RIGHT);

        
        // Player info: [X] Ultimate Glossy Tile + Zone & Quest lines
        if(actState==0)wcscpy(corner,L"10");
        else if(actState==1)wcscpy(corner,L"X");
        else swprintf(corner,16,L"%u",actSec);
        COLORREF uTop=(actState==2)?RGB(238,176,42):(actState==1)?RGB(162,72,234):RGB(54,64,78);
        COLORREF uBot=(actState==2)?RGB(132,78,14):(actState==1)?RGB(76,24,132):RGB(28,34,44);
        alphaTile(d,8,7,38,IC_ULT,uTop,uBot,actState==2,actState==0||actState==3,actState==1,0,corner,NULL);

        SelectObject(d,getFont(FONT_TINY));
        if(mCfg.enableZones && !retouch){
            int underLvl=(level<zoneRecMin(ring));
            COLORREF zCol=underLvl?CORAL:(ring==0?MINT:ring<=2?GOLD:RGB(255,136,92));
            if(ring==0)swprintf(buf,96,L"%ls (Lv.%u–%u)",zoneTitle(ring),zoneRecMin(ring),zoneRecMax(ring));
            else swprintf(buf,96,L"%ls%ls R%u • EXP x%.1f",underLvl?L"! ":L"",zoneTitle(ring),ring,zoneExpPct(ring)/100.0);
            label(d,53,26,130,20,buf,zCol,DT_LEFT|DT_END_ELLIPSIS);
        }else{
            swprintf(buf,96,L"[X] %ls",activeSkillName(cls));
            label(d,53,26,130,20,buf,actState==2?GOLD:actState==1?MINT:MUTE,DT_LEFT|DT_END_ELLIPSIS);
        }

        if(npcHud[0]){
            label(d,282,5,174,20,npcHud,GOLD,DT_LEFT|DT_END_ELLIPSIS);
        }else if(trk){
            swprintf(buf,96,L"[L] มอน %u/%u • บอส %u/%u",q0p,q0t,q2p,q2t);
            label(d,282,5,174,20,buf,CYAN,DT_LEFT|DT_END_ELLIPSIS);
        }else{
            if(actState==2)swprintf(buf,96,L"★ %ls ทำงาน (%u วิ)",activeSkillName(cls),actSec);
            else if(actState==3)swprintf(buf,96,L"คูลดาวน์ %ls (%u วิ)",activeSkillName(cls),actSec);
            else if(actState==1)swprintf(buf,96,L"[X] %ls พร้อมใช้งาน!",activeSkillName(cls));
            else swprintf(buf,96,L"%ls ปลดล็อกที่ Lv.%u",activeSkillName(cls),ACTIVE_UNLOCK_LEVEL);
            label(d,282,5,174,20,buf,actState==2?GOLD:actState==1?MINT:MUTE,DT_LEFT|DT_END_ELLIPSIS);
        }

        // Status message / Blacksmith Proximity Banner
        if(toastKind){
            COLORREF tcol=(toastKind==3)?CORAL:(toastKind==2)?CYAN:GOLD;
            alphaFrame(d,280,25,178,22,tcol,CW_GLASS);
            SelectObject(d,getFont(FONT_TINY));
            label(d,282,26,174,20,toast,tcol,DT_CENTER|DT_END_ELLIPSIS);
        }else if(effect||lost){
            alphaFrame(d,280,25,178,22,lost?CORAL:GOLD,CW_GLASS);
            SelectObject(d,getFont(FONT_TINY));
            if(lost)swprintf(buf,96,L"เสีย %u EXP",lost);
            else if(effect&16)wcscpy(buf,L"เควสสำเร็จ! รับรางวัลแล้ว");
            else{
                wchar_t up[28]={0};
                if(gained)swprintf(up,28,L"LEVEL UP +%u  ",gained);
                swprintf(buf,96,L"%ls%ls%ls",up,(effect&1)?L"ELITE  ":L"",(effect&2)?L"อัญมณี +1":L"");
            }
            label(d,282,26,174,20,buf,lost?CORAL:effect&8?MINT:GOLD,DT_CENTER|DT_END_ELLIPSIS);
        }else if(smith){
            alphaFrame(d,280,25,178,22,GOLD,CW_GLASS);
            SelectObject(d,getFont(FONT_TINY));
            swprintf(buf,96,L"[U] ตีบวก • %ls",smithNpcTitle(smith));
            label(d,282,26,174,20,buf,GOLD,DT_CENTER|DT_END_ELLIPSIS);
        }else if(npcFindHud[0]){
            alphaFrame(d,280,25,178,22,CYAN,CW_GLASS);
            SelectObject(d,getFont(FONT_TINY));
            label(d,282,26,174,20,npcFindHud,CYAN,DT_CENTER|DT_END_ELLIPSIS);
        }

        SelectObject(d,old);GdiFlush();
        for(int i=0;i<HUD_W*HUD_H;i++)pixels[i]=resolveAlphaPixel(pixels[i]&0xffffff);
        lastLevel=level;lastFree=freePoints;lastXP=xp;lastAward=award;lastSpeed=speed;lastPrize=prize;lastEffect=effect;lastLost=lost;lastGained=gained;lastCls=cls;lastSpec=spec;lastQ0=q0Key;lastQ2=q2Key;lastTrk=trk;lastActKey=actKey;lastSmith=smith;lastRing=ring;lastToastKind=toastKind;wcsncpy(lastToast,toast,95);lastToast[95]=0;
        lastNpcHudKey=npcHudKey;wcsncpy(lastNpcHud,npcHud,95);lastNpcHud[95]=0;
        wcsncpy(lastNpcFindHud,npcFindHud,95);lastNpcFindHud[95]=0;
        hasDrawn=1;
    }
    if(!paintOverlay(swap,pixels,HUD_W,HUD_H,2,dirty,0,0,0,NULL)){
        if(++failStreak>=60){failed=1;retryWait=0;report("HUD draw error",failStreak);}
    }else{
        static int hudOnce;
        if(!hudOnce){
            hudOnce=1;
            report("HUD overlay drawn",level);
            if(pixels)report("HUD pixel sample",(pixels[20*HUD_W+20]>>24)&0xFFu);
        }
        failStreak=0;
    }
}

enum { BOSS_W=468, BOSS_H=114 };
static void renderBossOverlay(HDC d,const RadarState *r,unsigned pulse){
    HGDIOBJ old=SelectObject(d,getFont(FONT_HUD16));
    SetBkMode(d,TRANSPARENT);
    box(d,0,0,BOSS_W,BOSS_H,VOID_BG);
    wchar_t buf[160], nameW[48];
    int yOff=0;

    if(r->hasBoss){
        int enraged=r->bossEnraged;
        COLORREF border=enraged?((pulse&1)?CORAL:GOLD):GOLD;
        alphaFrame(d,0,0,BOSS_W,68,border,CW_GLASS);
        vGrad(d,6,6,BOSS_W-12,28,enraged?RGB(58,18,24):RGB(26,38,62),RGB(14,18,30));
        alphaTile(d,10,12,44,IC_CROWN,
                  enraged?RGB(246,72,56):RGB(234,174,42),
                  enraged?RGB(132,20,18):RGB(128,82,16),
                  enraged&&(pulse&1),0,0,0,enraged?L"P2":NULL,NULL);

        const wchar_t *kind=(r->bossFlags&NAMED_BOSS)?L"บอสตำนาน":(r->bossFlags&MINI_BOSS)?L"มินิบอส":L"บอสประจำเขต";
        if(r->bossName[0]){
            int n=MultiByteToWideChar(CP_UTF8,0,r->bossName,-1,nameW,47);
            if(n>0)swprintf(buf,160,L"%ls • %ls",kind,nameW);
            else wcscpy(buf,kind);
        }else{
            wcscpy(buf,kind);
        }
        SelectObject(d,getFont(FONT_HUD16));
        label(d,60,9,240,22,buf,enraged?CORAL:GOLD,DT_LEFT);

        SelectObject(d,getFont(FONT_TINY));
        if(enraged){
            swprintf(buf,160,L"★ คลั่ง PHASE 2! (%d บล็อก %ls)",r->bossDist,compassShort(r->bossDir));
            label(d,294,10,162,20,buf,(pulse&1)?GOLD:CORAL,DT_RIGHT);
        }else{
            swprintf(buf,160,L"ห่าง %d บล็อก • ทิศ %ls",r->bossDist,compassShort(r->bossDir));
            label(d,294,10,162,20,buf,CYAN,DT_RIGHT);
        }

        // Boss HP Bar with Phase 2 threshold tick
        int bx=60, by=37, bw=BOSS_W-72, bh=20;
        box(d,bx,by,bw,bh,INK);
        box(d,bx+1,by+1,bw-2,bh-2,enraged?CORAL:EDGE);
        box(d,bx+2,by+2,bw-4,bh-4,RGB(24,10,14));
        float maxH=(r->bossMaxHP>1.0f)?r->bossMaxHP:1.0f;
        float curH=(r->bossHP>0.0f)?min(r->bossHP,maxH):0.0f;
        int innerW=bw-4;
        int fill=(int)((double)innerW*curH/maxH);
        if(fill>0){
            vGrad(d,bx+2,by+2,fill,bh-4,
                  enraged?RGB(255,108,38):RGB(236,52,64),
                  enraged?RGB(178,24,18):RGB(134,18,26));
            box(d,bx+2,by+2,fill,2,enraged?RGB(255,214,132):RGB(255,152,156));
        }
        if(mCfg.enableBossEnrage && mCfg.bossEnrageHpPct>5 && mCfg.bossEnrageHpPct<95){
            int tx=bx+2+(int)((uint64_t)innerW*mCfg.bossEnrageHpPct/100u);
            box(d,tx,by+2,2,bh-4,GOLD);
        }
        unsigned pct=(unsigned)((double)curH*100.0/maxH+0.5);
        if(pct==0 && curH>0.0f)pct=1;
        SelectObject(d,getFont(FONT_TINY));
        swprintf(buf,160,L"HP %u / %u  (%u%%)",(unsigned)curH,(unsigned)maxH,pct);
        label(d,bx,by-1,bw,bh+1,buf,WHITE,DT_CENTER);
        yOff=74;
    }

    if(r->hasMythic){
        int mh=r->hasBoss?38:52;
        COLORREF mBorder=(pulse&1)?GOLD:RGB(255,132,52);
        alphaFrame(d,0,yOff,BOSS_W,mh,mBorder,CW_GLASS);
        if(r->hasBoss){
            SelectObject(d,getFont(FONT_SMALL));
            swprintf(buf,160,L"★ เรดาร์ Mythic! ห่าง %d บล็อก • ทิศ %ls",r->mythicDist,compassLabelTh(r->mythicDir));
            label(d,12,yOff+4,BOSS_W-24,30,buf,RGB(255,186,74),DT_CENTER);
        }else{
            alphaTile(d,10,yOff+8,36,IC_ULT,RGB(246,124,38),RGB(142,44,14),(pulse&1),0,0,0,L"★",NULL);
            SelectObject(d,getFont(FONT_SMALL));
            label(d,54,yOff+7,BOSS_W-66,20,L"เรดาร์ศัตรูระดับตำนาน (MYTHIC) อยู่ใกล้คุณ!",GOLD,DT_LEFT);
            SelectObject(d,getFont(FONT_TINY));
            swprintf(buf,160,L"ห่าง %d บล็อก • ทิศ %ls • EXP x%.1f • +%u ทอง",
                     r->mythicDist,compassLabelTh(r->mythicDir),mCfg.mythicExpPct/100.0,mCfg.mythicGoldBonus);
            label(d,54,yOff+27,BOSS_W-66,18,buf,CYAN,DT_LEFT);
        }
    }
    SelectObject(d,old);
}

static void drawBossBar(void *swap){
    static HDC d;
    static unsigned *pixels;
    static int failed,failStreak,hasDrawn;
    static RadarState lastR;
    static unsigned lastPulse;
    if(failed||!active)return;
    if(owner && IsIconic(owner))return;
    AcquireSRWLockShared(&lock);
    RadarState r=state.radar;
    ReleaseSRWLockShared(&lock);
    if(!r.hasBoss && !r.hasMythic)return;

    if(!d){
        BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),BOSS_W,-BOSS_H,1,32,BI_RGB};
        d=CreateCompatibleDC(NULL);
        HBITMAP surface=d?CreateDIBSection(d,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0):NULL;
        if(!surface){failed=1;report("BossBar bitmap error",1);return;}
        SelectObject(d,surface);SetBkMode(d,TRANSPARENT);
    }
    unsigned pulse=(r.bossEnraged || r.hasMythic)?(unsigned)((GetTickCount64()/350)&1):0u;
    int dirty=!hasDrawn || pulse!=lastPulse || memcmp(&lastR,&r,sizeof r)!=0;
    if(dirty){
        renderBossOverlay(d,&r,pulse);
        GdiFlush();
        for(int i=0;i<BOSS_W*BOSS_H;i++)pixels[i]=resolveAlphaPixel(pixels[i]&0xffffff);
        lastR=r;lastPulse=pulse;hasDrawn=1;
    }
    if(!paintOverlay(swap,pixels,BOSS_W,BOSS_H,4,dirty,0,0,0,NULL)){
        if(++failStreak>=60){failed=1;report("BossBar draw error",failStreak);}
    }else failStreak=0;
}

static volatile LONG g_wsPendingAction;

static void initWorldSelectUI(WorldSelectUI *ws,int slot,int fromSource,const wchar_t *charSummary){
    if(!ws)return;
    memset(ws,0,sizeof *ws);
    ws->deleteConfirmIdx=-1;
    ws->lastClickIdx=-1;
    ws->selectedSlot=slot;
    ws->fromSource=fromSource;
    if(charSummary && charSummary[0]){
        wcsncpy(ws->charSummary,charSummary,95);
        ws->charSummary[95]=0;
    }
    wsLoadRegistry(&ws->reg,&wgCfg);
    int actIdx=wsFindById(&ws->reg,ws->reg.activeId);
    ws->selectedIdx=(actIdx>=0)?actIdx:0;
    ws->page=ws->selectedIdx/WS_PER_PAGE;
}

static void wsEnterCreateMode(WorldSelectUI *ws){
    if(!ws)return;
    ws->createMode=1;
    ws->focusField=1;
    ws->deleteConfirmIdx=-1;
    ws->newName[0]=0;
    ws->statusMsg[0]=0;
    initWorldGenDefaults(&ws->newWg);
    ws->newWg.enableWorldGen=1;
    ws->newWg.unrestrictedSpawn=1;
    ws->newWg.biomeMode=WG_BIOME_RING_RPG;
    ws->newWg.worldSeed=generateRandomWorldSeed();
    swprintf(ws->newSeedStr,16,L"%u",ws->newWg.worldSeed);
}

static void wsSyncSeedFromStr(WorldSelectUI *ws){
    if(!ws)return;
    if(!ws->newSeedStr[0]){ ws->newWg.worldSeed=0; return; }
    unsigned long v=wcstoul(ws->newSeedStr,NULL,10);
    if(v>999999999ul)v=999999999ul;
    ws->newWg.worldSeed=(unsigned)v;
}

static int handleWorldSelectChar(WorldSelectUI *ws,wchar_t ch){
    if(!ws || !ws->createMode || ws->switching)return 0;
    if(ws->focusField==1){
        size_t len=wcslen(ws->newName);
        if(ch==L'\b'){
            if(len>0){ ws->newName[len-1]=0; return 1; }
            return 0;
        }
        if(ch<0x20 || ch==0x7F)return 0;
        if(len>=WS_NAME_MAX)return 0;
        ws->newName[len]=ch;
        ws->newName[len+1]=0;
        return 1;
    }
    if(ws->focusField==2){
        size_t len=wcslen(ws->newSeedStr);
        if(ch==L'\b'){
            if(len>0){ ws->newSeedStr[len-1]=0; wsSyncSeedFromStr(ws); return 1; }
            return 0;
        }
        if(ch<L'0' || ch>L'9')return 0;
        if(len>=9)return 0;
        ws->newSeedStr[len]=ch;
        ws->newSeedStr[len+1]=0;
        wsSyncSeedFromStr(ws);
        return 1;
    }
    return 0;
}

static int applyWorldSelectCmd(WorldSelectUI *ws,int cmd,ULONGLONG nowMs){
    if(!ws || !cmd || ws->switching)return WS_ACT_NONE;
    if(cmd!=CMD_WS_DELETE){ ws->deleteConfirmIdx=-1; }

    int totalPages=(ws->reg.count+WS_PER_PAGE-1)/WS_PER_PAGE;
    if(totalPages<1)totalPages=1;

    if(cmd>=CMD_WS_ROW_BASE && cmd<CMD_WS_ROW_BASE+WS_PER_PAGE){
        int idx=ws->page*WS_PER_PAGE+(cmd-CMD_WS_ROW_BASE);
        if(idx>=0 && idx<ws->reg.count){
            ws->selectedIdx=idx;
            ws->createMode=0;
            ws->focusField=0;
            ws->statusMsg[0]=0;
        }
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_PAGE_PREV){
        if(ws->page>0){ ws->page--; ws->selectedIdx=ws->page*WS_PER_PAGE; ws->lastClickIdx=-1; }
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_PAGE_NEXT){
        if(ws->page+1<totalPages){ ws->page++; ws->selectedIdx=ws->page*WS_PER_PAGE; ws->lastClickIdx=-1; }
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_BACK)return WS_ACT_BACK;
    if(cmd==CMD_WS_NEW){
        if(ws->reg.count>=WS_MAX_WORLDS){
            wcscpy(ws->statusMsg,L"สร้างโลกครบสูงสุด 32 โลกแล้ว กรุณาลบโลกที่ไม่ใช้ก่อน");
            return WS_ACT_NONE;
        }
        if(ws->createMode){ ws->createMode=0; ws->focusField=0; }
        else wsEnterCreateMode(ws);
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_DELETE){
        if(ws->reg.count<=1){
            wcscpy(ws->statusMsg,L"ต้องมีอย่างน้อย 1 โลกอยู่ในรายการ");
            return WS_ACT_NONE;
        }
        int idx=ws->selectedIdx;
        if(idx<0 || idx>=ws->reg.count)return WS_ACT_NONE;
        if(strcmp(ws->reg.worlds[idx].id,"world_default")==0){
            wcscpy(ws->statusMsg,L"ไม่สามารถลบโลกหลัก (Open World) ได้");
            return WS_ACT_NONE;
        }
        if(strcmp(ws->reg.worlds[idx].id,ws->reg.activeId)==0){
            wcscpy(ws->statusMsg,L"ไม่สามารถลบโลกที่กำลังโหลดอยู่ได้ กรุณาสลับไปโลกอื่นก่อนแล้วค่อยลบ");
            return WS_ACT_NONE;
        }
        if(ws->deleteConfirmIdx==idx && nowMs<=ws->deleteConfirmUntil){
            wchar_t delName[64]; wcscpy(delName,ws->reg.worlds[idx].name);
            ws->deleteConfirmIdx=-1;
            if(wsDeleteWorld(&ws->reg,idx)){
                if(ws->selectedIdx>=ws->reg.count)ws->selectedIdx=ws->reg.count-1;
                if(ws->selectedIdx<0)ws->selectedIdx=0;
                ws->page=ws->selectedIdx/WS_PER_PAGE;
                swprintf(ws->statusMsg,96,L"ลบโลก \"%ls\" เรียบร้อยแล้ว",delName);
            }else{
                wcscpy(ws->statusMsg,L"ลบโลกไม่สำเร็จ กรุณาลองใหม่อีกครั้ง");
            }
        }else{
            ws->deleteConfirmIdx=idx;
            ws->deleteConfirmUntil=nowMs+5000ULL;
            swprintf(ws->statusMsg,96,L"คลิกปุ่ม \"ยืนยันลบ?\" อีกครั้งภายใน 5 วิ เพื่อลบโลก \"%ls\"",ws->reg.worlds[idx].name);
        }
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_ENTER){
        if(ws->reg.count>0 && ws->selectedIdx>=0 && ws->selectedIdx<ws->reg.count){
            return WS_ACT_ENTER;
        }
        return WS_ACT_NONE;
    }

    // Create World controls (Mode B)
    if(!ws->createMode)return WS_ACT_NONE;
    if(cmd==CMD_WS_CREATE_NAME){ ws->focusField=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_SEED){ ws->focusField=2; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_RAND){
        ws->newWg.worldSeed=generateRandomWorldSeed();
        ws->newWg.enableWorldGen=1;
        swprintf(ws->newSeedStr,16,L"%u",ws->newWg.worldSeed);
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_CREATE_CLEARSEED){
        ws->newWg.worldSeed=0;
        wcscpy(ws->newSeedStr,L"0");
        return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_CREATE_ENABLE){ ws->newWg.enableWorldGen=ws->newWg.enableWorldGen?0u:1u; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_NOOCEAN){ ws->newWg.noOcean=ws->newWg.noOcean?0u:1u; if(ws->newWg.noOcean)ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_SPAWN){ ws->newWg.unrestrictedSpawn=ws->newWg.unrestrictedSpawn?0u:1u; if(ws->newWg.unrestrictedSpawn)ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_AUTORND){ ws->newWg.autoRandomSeed=ws->newWg.autoRandomSeed?0u:1u; if(ws->newWg.autoRandomSeed)ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_BIOME_PREV){ ws->newWg.biomeMode=(ws->newWg.biomeMode+WG_BIOME_COUNT-1)%WG_BIOME_COUNT; ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_BIOME_NEXT){ ws->newWg.biomeMode=(ws->newWg.biomeMode+1)%WG_BIOME_COUNT; ws->newWg.enableWorldGen=1; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_TERR_PREV){
        unsigned p=sanitizeTerrainScale(ws->newWg.terrainScalePct);
        ws->newWg.terrainScalePct=(p==75)?150:(p==100)?75:(p==125)?100:125;
        ws->newWg.enableWorldGen=1; return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_CREATE_TERR_NEXT){
        unsigned p=sanitizeTerrainScale(ws->newWg.terrainScalePct);
        ws->newWg.terrainScalePct=(p==75)?100:(p==100)?125:(p==125)?150:75;
        ws->newWg.enableWorldGen=1; return WS_ACT_NONE;
    }
    if(cmd==CMD_WS_CREATE_MOBS_DEC){ if(ws->newWg.extraMobSpawns>0)ws->newWg.extraMobSpawns--; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_MOBS_INC){ if(ws->newWg.extraMobSpawns<4){ws->newWg.extraMobSpawns++;ws->newWg.enableWorldGen=1;} return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_CANCEL){ ws->createMode=0; ws->focusField=0; ws->statusMsg[0]=0; return WS_ACT_NONE; }
    if(cmd==CMD_WS_CREATE_CONFIRM){
        wsSyncSeedFromStr(ws);
        int newIdx=-1;
        if(wsCreateWorld(&ws->reg,ws->newName,&ws->newWg,&newIdx) && newIdx>=0){
            ws->selectedIdx=newIdx;
            ws->page=newIdx/WS_PER_PAGE;
            ws->createMode=0;
            ws->focusField=0;
            ws->statusMsg[0]=0;
            return WS_ACT_ENTER;
        }
        wcscpy(ws->statusMsg,L"สร้างโลกใหม่ไม่สำเร็จ กรุณาตรวจสอบสิทธิ์เขียนโฟลเดอร์ Save");
        return WS_ACT_NONE;
    }
    return WS_ACT_NONE;
}

static int handleWorldSelectKey(WorldSelectUI *ws,WPARAM vk){
    if(!ws || ws->switching)return WS_ACT_NONE;
    if(ws->createMode){
        if(vk==VK_ESCAPE){
            ws->createMode=0; ws->focusField=0; ws->statusMsg[0]=0;
            return WS_ACT_NONE;
        }
        if(vk==VK_TAB){
            ws->focusField=(ws->focusField==1)?2:1;
            return WS_ACT_NONE;
        }
        if(vk==VK_RETURN){
            return applyWorldSelectCmd(ws,CMD_WS_CREATE_CONFIRM,GetTickCount64());
        }
        return WS_ACT_NONE;
    }
    if(vk==VK_ESCAPE)return WS_ACT_BACK;
    if(vk==VK_RETURN)return applyWorldSelectCmd(ws,CMD_WS_ENTER,GetTickCount64());
    if(vk==VK_UP && ws->reg.count>0){
        if(ws->selectedIdx>0)ws->selectedIdx--;
        ws->page=ws->selectedIdx/WS_PER_PAGE;
        ws->deleteConfirmIdx=-1;
        return WS_ACT_NONE;
    }
    if(vk==VK_DOWN && ws->reg.count>0){
        if(ws->selectedIdx+1<ws->reg.count)ws->selectedIdx++;
        ws->page=ws->selectedIdx/WS_PER_PAGE;
        ws->deleteConfirmIdx=-1;
        return WS_ACT_NONE;
    }
    return WS_ACT_NONE;
}

enum {WS_IDLE,WS_MENU_WAIT,WS_LOAD_SLOT};
static struct {
    volatile LONG phase;
    int slot;
    wchar_t character[80];
    WorldProfile target;
    ULONGLONG readyAt,deadline;
} travel;

static int g_wsPrevInMenu, g_wsLastMenuSrc, g_wsConfirmed, g_wsDryRunSwapTest;
static PendingWorldEnter g_bootPending;
static char g_wsPendingRestoreWorldId[64];

static void wsResetMenuFlowState(void){
    travel.phase=WS_IDLE;
    g_wsPrevInMenu=0; g_wsLastMenuSrc=0; g_wsConfirmed=0;
    g_wsSafeLandUntil=0; g_wsSafeLandHp=0.0f; g_wsWasDead=0; g_wsDeathWorldId[0]=0;
    g_wsLastPosSaveMs=0; g_wsHasLivePos=0;
    g_wsPendingRestoreWorldId[0]=0;
    InterlockedExchange(&g_wgMpClientBypass,0);
    memset(&g_bootPending,0,sizeof g_bootPending);
    InterlockedExchange(&g_wsPendingAction,WS_ACT_NONE);
    InterlockedExchange(&g_wsPendingMidGameOpen,0);
    InterlockedExchange(&g_wsNeedNoiseApply,0);
}

static int wsIsMultiplayerClient(BYTE *game){
    if(g_wsForceMpTest)return 1;
    if(!g_isGameExe || !game)return 0;
    int clientOnly=0;
    __try { clientOnly=(*(BYTE*)(game+0xC38)==0)?1:0; } __except(EXCEPTION_EXECUTE_HANDLER){ clientOnly=0; }
    return clientOnly;
}

static void wsFindSafeSpawnInCell(BYTE *world,unsigned cellId,int64_t *outX,int64_t *outY,int64_t *outZ){
    int ox=0, oy=0;
    wsCellOriginRegion(cellId,&ox,&oy);
    int bestRx=ox, bestRy=oy;
    int foundDry=0;
    for(int r=0; r<=6 && !foundDry; r++){
        for(int dy=-r; dy<=r && !foundDry; dy++){
            for(int dx=-r; dx<=r && !foundDry; dx++){
                if(r>0 && abs(dx)!=r && abs(dy)!=r)continue;
                int rx=ox+dx, ry=oy+dy;
                int b=queryCurrentBiome(world,rx,ry);
                if(b<0 || b!=BIOME_OCEAN){
                    bestRx=rx; bestRy=ry; foundDry=1;
                }
            }
        }
    }
    int zx=bestRx*64+32, zy=bestRy*64+32;
    int64_t bx=(int64_t)zx*64LL+32LL;
    int64_t by=(int64_t)zy*64LL+32LL;
    float h=queryZoneHeight(world,(int)bx,(int)by);
    if(outX)*outX=bx*65536LL+32768LL;
    if(outY)*outY=by*65536LL+32768LL;
    if(outZ)*outZ=(int64_t)(h+6.0f)*65536LL;
}

static void wsApplyTeleport(BYTE *game,BYTE *player,int64_t dx,int64_t dy,int64_t dz,int armFeatherFall){
    if(!game || !player)return;
    __try {
        *(int64_t*)(player+0x10)=dx;
        *(int64_t*)(player+0x18)=dy;
        *(int64_t*)(player+0x20)=dz;
        *(float*)(player+0x34)=0.0f;
        *(float*)(player+0x38)=0.0f;
        *(float*)(player+0x3C)=0.0f;
        const int64_t DOTS_PER_REGION=4096LL*65536LL;
        *(int*)(player+0x150)=wsFloorDivI64(dx,DOTS_PER_REGION);
        *(int*)(player+0x154)=wsFloorDivI64(dy,DOTS_PER_REGION);
        // Sync camera & map positions so map opens centered on the destination world
        *(int64_t*)(game+0x1DC0)=dx; *(int64_t*)(game+0x1DC8)=dy; *(int64_t*)(game+0x1DD0)=dz;
        *(int64_t*)(game+0x1DD8)=dx; *(int64_t*)(game+0x1DE0)=dy; *(int64_t*)(game+0x1DE8)=dz;
        *(int64_t*)(game+0x1E20)=dx; *(int64_t*)(game+0x1E28)=dy; *(int64_t*)(game+0x1E30)=dz;
        if(armFeatherFall){
            float hpNow=*(float*)(player+0x180);
            g_wsSafeLandHp=(hpNow>1.0f)?hpNow:1.0f;
            g_wsSafeLandUntil=GetTickCount64()+4500ULL;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void wsBuildCharKeyFromPlayer(BYTE *game,BYTE *p,wchar_t *outKey,size_t cap){
    if(!outKey || !cap)return;
    outKey[0]=0;
    if(!game || !p)return;
    __try {
        if(!p[0x958])return;
        int n=swprintf(outKey,cap,L"slot%d-class%u-",*(int*)(game+0x2264),(unsigned)p[0x14c]);
        for(int i=0;i<16 && p[0x958+i] && (size_t)n+3<cap;i++){
            n+=swprintf(outKey+n,cap-n,L"%02X",(unsigned)p[0x958+i]);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){ outKey[0]=0; }
}

static void wsGoToStartMenu(BYTE *game);
static int wsEnterWorldWithSlot(BYTE *game,int slot);
#include "WorldHotSwap.h"

static int wsRequestWorldDbSwapRestart(BYTE *game,const WorldProfile *target,int slot){
    if(retouch || !game || !target || !wsIsValidId(target->id) || !g_wsGameDir[0])return 0;
    if(wsIsMultiplayerClient(game))return 0;
    if(strcmp(target->id,g_activeWorldId)==0)return 0;

    if(!g_wsDryRunSwapTest && (!owner || !IsWindow(owner)))return 0;
    // Persist live character position for the current world (only if valid non-cell Open World coords)
    if(!g_wsDryRunSwapTest){
        BYTE *world=NULL,*player=NULL;
        int64_t curX=0,curY=0,curZ=0;
        float curHp=0.0f;
        wchar_t charKey[80]={0};
        __try {
            world=*(BYTE**)(game+8);
            player=world?*(BYTE**)(world+0x448):NULL;
            if(player){
                curX=*(int64_t*)(player+0x10);
                curY=*(int64_t*)(player+0x18);
                curZ=*(int64_t*)(player+0x20);
                curHp=*(float*)(player+0x180);
                wsBuildCharKeyFromPlayer(game,player,charKey,80);
            }
        }__except(EXCEPTION_EXECUTE_HANDLER){}
        if(player && curHp>0.0f && charKey[0] && wsPosInWorldCell(g_activeCellId,curX,curY)){
            wsSaveCharWorldPos(file,charKey,g_activeWorldId,curX,curY,curZ);
        }else if(g_wsHasLivePos && g_wsLiveCharKey[0] && strcmp(g_wsLiveWorldId,g_activeWorldId)==0 && wsPosInWorldCell(g_activeCellId,g_wsLiveX,g_wsLiveY)){
            wsSaveCharWorldPos(file,g_wsLiveCharKey,g_activeWorldId,g_wsLiveX,g_wsLiveY,g_wsLiveZ);
        }
    }

    if(!wsSavePendingEnter(file,slot,target->id,wsNowUnixSec()))return 0;

    char lastPlayed[24]={0};
    wsFormatNow(lastPlayed,sizeof lastPlayed);
    WorldGenConfig nextWg;
    wsProfileToWorldGen(target,&nextWg);
    nextWg.autoRandomSeed=0u;

    wsEnsureWorldsDir();
    wchar_t swapExe[MAX_PATH], reqPath[MAX_PATH];
    swprintf(swapExe,MAX_PATH,L"%ls\\Mods\\ThaiRPG-Swap.exe",g_wsGameDir);
    swprintf(reqPath,MAX_PATH,L"%ls\\Save\\ThaiRPG_Worlds\\swap_req.ini",g_wsGameDir);

    wchar_t b[32], oldIdW[80]={0}, tgtIdW[80]={0}, lpW[40]={0};
    MultiByteToWideChar(CP_UTF8,0,g_activeWorldId,-1,oldIdW,79);
    MultiByteToWideChar(CP_UTF8,0,target->id,-1,tgtIdW,79);
    MultiByteToWideChar(CP_UTF8,0,lastPlayed,-1,lpW,39);

    int wok=1;
    DeleteFileW(reqPath);
    swprintf(b,32,L"%lu",(unsigned long)GetCurrentProcessId());
    wok &= WritePrivateProfileStringW(L"Swap",L"Pid",b,reqPath)!=0;
    wok &= WritePrivateProfileStringW(L"Swap",L"GameDir",g_wsGameDir,reqPath)!=0;
    wok &= WritePrivateProfileStringW(L"Swap",L"OldId",oldIdW,reqPath)!=0;
    wok &= WritePrivateProfileStringW(L"Swap",L"TargetId",tgtIdW,reqPath)!=0;
    wok &= WritePrivateProfileStringW(L"Swap",L"LastPlayed",lpW,reqPath)!=0;
    // Launch cubeworld.exe directly (UseSteam=0) for fast ~2-3s restart without waiting on steam:// timeout
    wok &= WritePrivateProfileStringW(L"Swap",L"UseSteam",g_wsDryRunSwapTest?L"2":L"0",reqPath)!=0;
    swprintf(b,32,L"%u",nextWg.enableWorldGen?1u:0u); wok &= WritePrivateProfileStringW(L"Swap",L"EnableWorldGen",b,reqPath)!=0;
    swprintf(b,32,L"%u",nextWg.noOcean?1u:0u);        wok &= WritePrivateProfileStringW(L"Swap",L"NoOcean",b,reqPath)!=0;
    swprintf(b,32,L"%u",nextWg.unrestrictedSpawn?1u:0u); wok &= WritePrivateProfileStringW(L"Swap",L"UnrestrictedSpawn",b,reqPath)!=0;
    swprintf(b,32,L"%u",min(nextWg.biomeMode,(unsigned)(WG_BIOME_COUNT-1))); wok &= WritePrivateProfileStringW(L"Swap",L"BiomeMode",b,reqPath)!=0;
    swprintf(b,32,L"%u",sanitizeTerrainScale(nextWg.terrainScalePct)); wok &= WritePrivateProfileStringW(L"Swap",L"TerrainScalePct",b,reqPath)!=0;
    swprintf(b,32,L"%u",min(nextWg.extraMobSpawns,4u)); wok &= WritePrivateProfileStringW(L"Swap",L"ExtraMobSpawns",b,reqPath)!=0;
    swprintf(b,32,L"%u",min(nextWg.worldSeed,999999999u)); wok &= WritePrivateProfileStringW(L"Swap",L"WorldSeed",b,reqPath)!=0;
    swprintf(b,32,L"%u",nextWg.autoRandomSeed?1u:0u); wok &= WritePrivateProfileStringW(L"Swap",L"AutoRandomSeed",b,reqPath)!=0;
    if(!wok){
        DeleteFileW(reqPath);
        wsClearPendingEnter(file);
        return 0;
    }

    if(!g_wsDryRunSwapTest){
        DWORD attr=GetFileAttributesW(swapExe);
        if(attr==INVALID_FILE_ATTRIBUTES || (attr&FILE_ATTRIBUTE_DIRECTORY)){
            DeleteFileW(reqPath);
            wsClearPendingEnter(file);
            report("worldselect swap exe missing",1);
            return 0;
        }
        wchar_t cmdLine[MAX_PATH*2];
        swprintf(cmdLine,MAX_PATH*2,L"\"%ls\" \"%ls\"",swapExe,reqPath);
        STARTUPINFOW si={0}; si.cb=sizeof si;
        PROCESS_INFORMATION pi={0};
        // Native GUI-subsystem (-mwindows) helper launched cleanly with CREATE_NEW_PROCESS_GROUP
        // (never combine CREATE_NO_WINDOW | DETACHED_PROCESS!)
        if(!CreateProcessW(swapExe,cmdLine,NULL,NULL,FALSE,CREATE_NEW_PROCESS_GROUP,NULL,g_wsGameDir,&si,&pi)){
            DeleteFileW(reqPath);
            wsClearPendingEnter(file);
            report("worldselect swap launch failed",(unsigned)GetLastError());
            return 0;
        }
        // Confirm helper is alive before closing Cube World
        DWORD ec=0;
        Sleep(80);
        if(GetExitCodeProcess(pi.hProcess,&ec) && ec!=STILL_ACTIVE){
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            DeleteFileW(reqPath);
            wsClearPendingEnter(file);
            report("worldselect swap exited early",ec);
            return 0;
        }
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);

        wchar_t msg[200];
        swprintf(msg,200,L"[ThaiRPG] กำลังบันทึกและสลับไปยังไฟล์โลก \"%ls\" (เกมจะเปิดใหม่ให้อัตโนมัติ)...",target->name);
        queueChat(msg,0.45f,0.95f,0.75f);
        report("worldselect db swap requested",nextWg.worldSeed);
        if(owner)PostMessageW(owner,WM_CLOSE,0,0);
    }
    return 1;
}

static int wsSwitchToWorldInstant(BYTE *game,const WorldProfile *target,WorldRegistry *reg){
    if(retouch || !game || !target || !wsIsValidId(target->id))return 0;
    if(wsIsMultiplayerClient(game))return 0;

    BYTE *world=NULL,*player=NULL;
    int64_t curX=0,curY=0,curZ=0;
    float curHp=0.0f;
    wchar_t charKey[80]={0};
    __try {
        world=*(BYTE**)(game+8);
        player=world?*(BYTE**)(world+0x448):NULL;
        if(player){
            curX=*(int64_t*)(player+0x10);
            curY=*(int64_t*)(player+0x18);
            curZ=*(int64_t*)(player+0x20);
            curHp=*(float*)(player+0x180);
            wsBuildCharKeyFromPlayer(game,player,charKey,80);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    if(!charKey[0]){
        AcquireSRWLockShared(&lock);
        wcsncpy(charKey,state.key,79); charKey[79]=0;
        ReleaseSRWLockShared(&lock);
    }

    g_wsWasDead=0; g_wsDeathWorldId[0]=0;

    int sameWorld=(strcmp(target->id,g_activeWorldId)==0);
    // Save current position ONLY to the actual world cell that (curX, curY) belongs to (prevents cross-character clobbering!)
    if(player && curHp>0.0f && charKey[0]){
        const int64_t DOTS_PER_REGION=4096LL*65536LL;
        int curRx=wsFloorDivI64(curX,DOTS_PER_REGION);
        int curRy=wsFloorDivI64(curY,DOTS_PER_REGION);
        const char *actualWorldId=NULL;
        if(reg){
            int ai=wsFindWorldByRegion(reg,curRx,curRy);
            if(ai>=0)actualWorldId=reg->worlds[ai].id;
        }else if(wsPosInWorldCell(g_activeCellId,curX,curY)){
            actualWorldId=g_activeWorldId;
        }
        if(actualWorldId && wsIsValidId(actualWorldId)){
            wsSaveCharWorldPos(file,charKey,actualWorldId,curX,curY,curZ);
        }
    }

    // Apply target world's WorldGen, 163 terrain noise constants & 77 seeded_rand_buf ints live!
    // NOTE: Do NOT call wsSyncActiveWorldGen(reg, &wgCfg) here — every real WorldGen edit
    // ([O] Settings, autoRandomSeed) already persists to worlds.json, whereas Start Menu entry
    // pre-loads wgCfg with target's settings before wsEnterWorldWithSlot!
    WorldGenConfig nextWg;
    wsProfileToWorldGen(target,&nextWg);
    wgCfg=nextWg;
    saveWorldGenConfig(file,&wgCfg);
    unsigned effSeed=wgCfg.enableWorldGen?wgCfg.worldSeed:0u;
    wgApplySeedTerrain(game,effSeed);
    g_spawnUnlockReady=applyUnrestrictedSpawnPatch(wgCfg.enableWorldGen && wgCfg.unrestrictedSpawn);

    strncpy(g_activeWorldId,target->id,sizeof(g_activeWorldId)-1);
    g_activeWorldId[sizeof(g_activeWorldId)-1]=0;
    g_activeCellId=target->cellId;

    if(reg){
        strncpy(reg->activeId,target->id,sizeof(reg->activeId)-1);
        reg->activeId[sizeof(reg->activeId)-1]=0;
        int ti=wsFindById(reg,target->id);
        if(ti>=0)wsFormatNow(reg->worlds[ti].lastPlayed,sizeof reg->worlds[ti].lastPlayed);
        wsSaveRegistry(reg);
    }

    // Lock HomeRegion immediately so biome hooks & Ring 0 are exact from frame 0!
    // Custom Seed Worlds (cellId > 0) always anchor Ring 0 to cell origin (ox, oy) across all characters.
    AcquireSRWLockExclusive(&lock);
    if(target->cellId>0u){
        int ox=0, oy=0;
        wsCellOriginRegion(target->cellId,&ox,&oy);
        state.hasHome=1; state.homeX=ox; state.homeY=oy;
        if(charKey[0]){
            State homeSave={0};
            wcsncpy(homeSave.key,charKey,79);
            homeSave.hasHome=1; homeSave.homeX=ox; homeSave.homeY=oy;
            saveHomeRegion(&homeSave);
        }
        wgSetActiveCellBounds(target->cellId,ox,oy,WS_CELL_RADIUS_REGIONS);
        InterlockedExchange(&g_wgHomeX,(LONG)ox);
        InterlockedExchange(&g_wgHomeY,(LONG)oy);
        InterlockedExchange(&g_wgHomeValid,1);
    }else{
        wgSetActiveCellBounds(0u,0,0,0);
        State homeProbe={0};
        if(charKey[0]){
            wcsncpy(homeProbe.key,charKey,79);
            loadHomeRegion(&homeProbe);
        }
        state.hasHome=homeProbe.hasHome; state.homeX=homeProbe.homeX; state.homeY=homeProbe.homeY;
        if(homeProbe.hasHome){
            InterlockedExchange(&g_wgHomeX,(LONG)homeProbe.homeX);
            InterlockedExchange(&g_wgHomeY,(LONG)homeProbe.homeY);
            InterlockedExchange(&g_wgHomeValid,1);
        }else{
            InterlockedExchange(&g_wgHomeValid,0);
        }
    }
    ReleaseSRWLockExclusive(&lock);

    // Resolve destination coordinates in target cell:
    // If already standing inside target->cellId, keep live/characters.db position (NO backwards rubber-banding!)
    if(player){
        int64_t dx=curX, dy=curY, dz=curZ;
        int needTeleport=0;
        if(wsPosInWorldCell(target->cellId,curX,curY)){
            needTeleport=0;
            if(charKey[0] && curHp>0.0f)wsSaveCharWorldPos(file,charKey,target->id,curX,curY,curZ);
        }else if(charKey[0] && wsLoadCharWorldPos(file,charKey,target->id,&dx,&dy,&dz) && wsPosInWorldCell(target->cellId,dx,dy)){
            needTeleport=1;
        }else{
            wsFindSafeSpawnInCell(world,target->cellId,&dx,&dy,&dz);
            needTeleport=1;
        }
        if(needTeleport){
            wsApplyTeleport(game,player,dx,dy,dz,1);
        }
    }

    wchar_t chatBuf[200];
    if(effSeed>0)
        swprintf(chatBuf,200,L"[ThaiRPG] เข้าสู่โลก \"%ls\" (Seed %u • %ls) แล้ว!",target->name,effSeed,wgBiomeModeLabel(wgCfg.biomeMode));
    else
        swprintf(chatBuf,200,L"[ThaiRPG] เข้าสู่โลก \"%ls\" (Open World) แล้ว!",target->name);
    queueChat(chatBuf,0.45f,0.95f,0.75f);
    queueSound(SFX_SKILL_UP);
    report("worldselect instant switch",effSeed);
    return 1;
}

static void setNodeVisible(BYTE *node,int vis){
    if(!node)return;
    __try {
        BYTE *display=*(BYTE**)(node+0x68);
        if(!display)return;
        unsigned frame=*(unsigned*)(display+0xac);
        int *data=*(int**)(display+0xe0), *end=*(int**)(display+0xe8);
        if(data && frame<65536 && (uintptr_t)end>(uintptr_t)(data+frame)){
            data[frame]=vis?1:0;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static void wsGoToStartMenu(BYTE *game){
    if(!game)return;
    if(g_isGameExe && g_gameBase){
        __try {
            typedef void (*GoStartFn)(void*);
            ((GoStartFn)(g_gameBase+0x9FDF0))(game);
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }
    __try {
        setNodeVisible(*(BYTE**)(game+0x118+0x00),1); // startmenu_node
        setNodeVisible(*(BYTE**)(game+0x118+0x18),0); // character_selection_node
        setNodeVisible(*(BYTE**)(game+0x118+0x58),0); // character_creation_node
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static int wsEnterWorldWithSlot(BYTE *game,int slot){
    if(!game)return 0;
    int ok=1;
    __try {
        applyWorldSeedOnMenu(game);
        if(slot>=0)*(int*)(game+0x2264)=slot;
        if(g_isGameExe && g_gameBase){
            BYTE *world=*(BYTE**)(game+8);
            BYTE *player=world?*(BYTE**)(world+0x448):NULL;
            if(!world || !player)return 0;
            typedef void (*LoadCharFn)(void*,int,void*);
            ((LoadCharFn)(g_gameBase+0x9BB20))(game,slot,player);
        }
        if(travel.phase==WS_LOAD_SLOT){
            BYTE *world=hsClientWorld(game);
            if(!world)return 0;
            BYTE *player=*(BYTE**)(world+HS_WORLD_LOCAL);
            if(!player || !player[0x958])return 0;
            wchar_t key[80]={0};
            int64_t x,y,z;
            wsBuildCharKeyFromPlayer(game,player,key,80);
            if(!key[0] || (travel.character[0] && wcscmp(key,travel.character)))return 0;
            if(!wsLoadCharWorldPos(file,key,travel.target.id,&x,&y,&z) ||
               !wsPosInWorldCell(travel.target.cellId,x,y))
                wsFindSafeSpawnInCell(world,travel.target.cellId,&x,&y,&z);
            wsApplyTeleport(game,player,x,y,z,1);
        }
        if(g_isGameExe && g_gameBase){
            BYTE *world=hsClientWorld(game);
            typedef void (*WorldEnterFn)(void*);
            *(float*)(game+0x1DB4)=8.0f; // camera_distance
            *(float*)(game+0x1DB8)=8.0f; // target_camera_distance
            // Match native Continue: dismiss the menu before world initialization.
            setNodeVisible(*(BYTE**)(game+0x118),0);
            ((WorldEnterFn)(g_gameBase+0x2E0B50))(world);
        }
        setNodeVisible(*(BYTE**)(game+0x118+0x00),0); // startmenu_node
        setNodeVisible(*(BYTE**)(game+0x118+0x08),1); // startmenu_buttons_node
        setNodeVisible(*(BYTE**)(game+0x118+0x18),0); // character_selection_node
        setNodeVisible(*(BYTE**)(game+0x118+0x58),0); // character_creation_node
    }__except(EXCEPTION_EXECUTE_HANDLER){ ok=0; }
    return ok;
}

static int wsCheckSavedSlotBounds(BYTE *game,int slot){
    if(slot<0 || slot>256)return 0;
    if(!g_isGameExe)return 1;
    int ok=0;
    __try {
        void **beg=*(void***)(game+0x1778);
        void **end=*(void***)(game+0x1780);
        if(beg && end>beg && (size_t)slot<(size_t)(end-beg))ok=1;
    }__except(EXCEPTION_EXECUTE_HANDLER){ ok=0; }
    return ok;
}

static const wchar_t *wsClassNameTh(unsigned cls){
    switch(cls){
        case CLS_WARRIOR: return L"นักรบ";
        case CLS_RANGER:  return L"เรนเจอร์";
        case CLS_MAGE:    return L"นักเวท";
        case CLS_ROGUE:   return L"โจร";
        default:          return L"นักผจญภัย";
    }
}

static void wsBuildCharSummary(BYTE *game,int slot,wchar_t *out,size_t cap){
    if(!out || !cap)return;
    out[0]=0;
    unsigned cls=0, sp=0, lv=0;
    __try {
        BYTE *world=game?*(BYTE**)(game+8):NULL;
        BYTE *p=world?*(BYTE**)(world+0x448):NULL;
        if(p && p[0x958]){
            cls=p[0x14c];
            sp=p[0x14d]?1u:0u;
            lv=*(unsigned*)(p+0x144);
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    if(cls>=1 && cls<=4 && lv>0 && lv<=MAX_LEVEL){
        swprintf(out,cap,L"ตัวละครช่อง #%d • %ls (%ls) Lv.%u",slot+1,wsClassNameTh(cls),specTitle(cls,sp),lv);
    }else if(slot>=0){
        swprintf(out,cap,L"ตัวละครช่อง #%d • เลือกโลกที่ต้องการเข้าเล่น",slot+1);
    }else{
        wcscpy(out,L"เลือกโลกที่ต้องการเล่นต่อ หรือสร้างโลกใหม่");
    }
}

// A menu boundary keeps the previous player and zone pointers out of the
// new session. Never quit the process or fall back to a file-only switch.
static int wsBeginTravel(BYTE *game,const WorldProfile *target,int slot,int midgame){
    if(!game || !target || travel.phase || retouch || !wsIsValidId(target->id) ||
       !strcmp(target->id,g_activeWorldId) || slot<0 || slot>256 ||
       (midgame && wsIsMultiplayerClient(game)))return 0;
    if(g_isGameExe && !g_origZoneGen)return 0;
    WorldRegistry reg;
    if(!wsLoadRegistry(&reg,&wgCfg) || strcmp(reg.activeId,g_activeWorldId) ||
       wsFindById(&reg,target->id)<0)return 0;
    travel.character[0]=0;
    if(midgame){
        BYTE *world=hsClientWorld(game);
        BYTE *p=world?*(BYTE**)(world+HS_WORLD_LOCAL):NULL;
        if(!p || *(int*)(game+0x2264)!=slot || !(*(float*)(p+0x180)>0))return 0;
        wchar_t key[80]={0};
        wsBuildCharKeyFromPlayer(game,p,key,80);
        int64_t x=*(int64_t*)(p+0x10),y=*(int64_t*)(p+0x18),z=*(int64_t*)(p+0x20);
        if(!key[0] || !wsPosInWorldCell(g_activeCellId,x,y))return 0;
        wcscpy(travel.character,key);
        wsSaveCharWorldPos(file,key,g_activeWorldId,x,y,z);
        int64_t a,b,c;
        if(!wsLoadCharWorldPos(file,key,g_activeWorldId,&a,&b,&c) || a!=x || b!=y || c!=z)return 0;
    }
    travel.target=*target;
    travel.slot=slot;
    travel.phase=WS_MENU_WAIT;
    travel.readyAt=GetTickCount64()+350;
    travel.deadline=travel.readyAt+10000;
    g_wsHasLivePos=0;g_wsSafeLandUntil=0;g_wsWasDead=0;
    g_wsPendingRestoreWorldId[0]=0;
    InterlockedExchange(&pendingNova,0);
    InterlockedExchange(&pendingActiveSkill,0);
    InterlockedExchange(&g_wsPendingMidGameOpen,0);
    InterlockedExchange(&inWorld,0);
    InterlockedExchange(&needCursorRestore,1);
    if(!menuVisible(game))wsGoToStartMenu(game);
    else {
        setNodeVisible(*(BYTE**)(game+0x118),1);
        setNodeVisible(*(BYTE**)(game+0x118+0x18),0);
        setNodeVisible(*(BYTE**)(game+0x118+0x58),0);
    }
    setNodeVisible(*(BYTE**)(game+0x118+8),0);
    report("world travel leaving slot",slot);
    return 1;
}

static void wsEndTravel(BYTE *game,int success){
    travel.phase=WS_IDLE;
    opened=PANEL_NONE;
    g_wsConfirmed=success;
    g_wsPrevInMenu=!success;
    InterlockedExchange(&g_wsPendingAction,WS_ACT_NONE);
    InterlockedExchange(&needCursorRestore,1);
    InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);
    if(!success){
        setNodeVisible(*(BYTE**)(game+0x118),1);
        setNodeVisible(*(BYTE**)(game+0x118+8),1);
        report("world travel stopped in menu",travel.slot);
        return;
    }
    wchar_t msg[160];
    swprintf(msg,160,L"[ThaiRPG] เข้าสู่โลก %ls แล้ว",travel.target.name);
    queueChat(msg,.45f,.95f,.75f);
    InterlockedExchange(&wsCheckMob,1);
    InterlockedExchange(&wsCheckNpc,1);
    wsTravelProbe=GetTickCount64()+5000;
    InterlockedExchange(&wsCheckInteract,1);
    InterlockedExchange(&wsInteractDiagBudget,16);
    InterlockedExchange(&wsPrevDiE,0);
    InterlockedExchange(&wsPrevWmE,0);
    report("world travel entered slot",travel.slot);
    report("world travel active cell",g_activeCellId);
}

static void wsAdvanceTravel(BYTE *game,int startVis,int (*swapDb)(BYTE*,const WorldProfile*)){
    ULONGLONG now=GetTickCount64();
    if(now>travel.deadline){wsEndTravel(game,0);return;}
    if(!startVis || now<travel.readyAt || g_wsHotSwapBusy || g_hsWorldsLocked)return;
    if(travel.phase==WS_MENU_WAIT){
        if(!swapDb(game,&travel.target)){wsEndTravel(game,0);return;}
        hsSyncHomeForActiveWorld(game,&travel.target);
        setSpawnBoostWorld(g_activeWorldId);
        wgApplySeedTerrain(game,wgCfg.enableWorldGen?wgCfg.worldSeed:0u);
        travel.phase=WS_LOAD_SLOT;
        travel.readyAt=GetTickCount64()+150;
        travel.deadline=travel.readyAt+10000;
        return;
    }
    InterlockedExchange(&g_wgInMenu,0);
    InterlockedExchange(&wsCheckZone,1);
    int ok=wsEnterWorldWithSlot(game,travel.slot);
    if(!ok)InterlockedExchange(&wsCheckZone,0);
    if(!ok)InterlockedExchange(&g_wgInMenu,1);
    wsEndTravel(game,ok);
}

static void processWorldSelectTick(BYTE *game){
    if(retouch || !game)return;
    BYTE *startNode=NULL,*startBtns=NULL,*charNode=NULL,*createNode=NULL;
    __try {
        startNode =*(BYTE**)(game+0x118+0x00);
        startBtns =*(BYTE**)(game+0x118+0x08);
        charNode  =*(BYTE**)(game+0x118+0x18);
        createNode=*(BYTE**)(game+0x118+0x58);
    }__except(EXCEPTION_EXECUTE_HANDLER){ return; }

    int startVis =nodeVisible(startNode);
    int charVis  =nodeVisible(charNode);
    int createVis=nodeVisible(createNode);
    int inMenuNow=menuVisible(game);
    InterlockedExchange(&g_wgInMenu,inMenuNow?1:0);

    if(travel.phase){wsAdvanceTravel(game,startVis,hsHotSwapWorldDb);return;}

    // Apply live terrain noise update requested from [O] Settings
    if(InterlockedExchange(&g_wsNeedNoiseApply,0) && !wsIsMultiplayerClient(game)){
        wgApplySeedTerrain(game,wgCfg.enableWorldGen?wgCfg.worldSeed:0u);
    }

    // Multiplayer client guard: restore vanilla terrain noise, bypass WorldGen hooks & block local world switching
    if(!inMenuNow && wsIsMultiplayerClient(game)){
        InterlockedExchange(&g_wgMpClientBypass,1);
        if(g_appliedTerrainSeed!=0u)wgApplySeedTerrain(game,0u);
        if(opened==PANEL_WORLDS){
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS)opened=PANEL_NONE;
            ReleaseSRWLockExclusive(&panelLock);
            InterlockedExchange(&needCursorRestore,1);
        }
        if(InterlockedExchange(&g_wsPendingMidGameOpen,0)){
            queueChat(L"[ThaiRPG] ไม่สามารถสลับโลกขณะเข้าร่วมห้องเพื่อนได้",1.0f,0.65f,0.35f);
        }
        return;
    }
    InterlockedExchange(&g_wgMpClientBypass,0);

    // 1. Legacy boot PendingEnter auto-enter (if triggered externally)
    if(g_bootPending.active && startVis && opened==PANEL_NONE){
        int slot=g_bootPending.slot;
        int idMatches=(strcmp(g_bootPending.worldId,g_activeWorldId)==0);
        if(!idMatches || !wsCheckSavedSlotBounds(game,slot)){
            g_bootPending.active=0;
            wsClearPendingEnter(file);
        }else if(wsEnterWorldWithSlot(game,slot)){
            strncpy(g_wsPendingRestoreWorldId,g_bootPending.worldId,sizeof(g_wsPendingRestoreWorldId)-1);
            g_wsPendingRestoreWorldId[sizeof(g_wsPendingRestoreWorldId)-1]=0;
            g_bootPending.active=0;
            wsClearPendingEnter(file);
            g_wsConfirmed=1;
            g_wsPrevInMenu=0;
            report("worldselect auto-entered slot",(unsigned)slot);
            return;
        }
    }

    // 2. Mid-game World Switcher request (/world chat or [O] Settings button)
    if(!inMenuNow && opened==PANEL_NONE && InterlockedExchange(&g_wsPendingMidGameOpen,0)){
        int slot=0;
        __try { slot=*(int*)(game+0x2264); } __except(EXCEPTION_EXECUTE_HANDLER){ slot=0; }
        wchar_t summary[96];
        wsBuildCharSummary(game,slot,summary,96);
        AcquireSRWLockExclusive(&panelLock);
        initWorldSelectUI(&ui.ws,slot,3,summary); // fromSource == 3 (mid-game)
        ui.mode=PANEL_WORLDS;
        ui.hover=0; ui.mx=WW/2; ui.my=WH/2; ui.showMouse=1;
        panelRect[2]=0.0f;
        opened=PANEL_WORLDS;
        ReleaseSRWLockExclusive(&panelLock);
        InterlockedExchange(&needCursorRelease,1);
        report("worldselect opened midgame",3);
        return;
    }

    // 3. Process queued actions while PANEL_WORLDS is open
    if(opened==PANEL_WORLDS){
        LONG act=InterlockedExchange(&g_wsPendingAction,WS_ACT_NONE);
        if(act==WS_ACT_BACK){
            int fromSrc=0;
            AcquireSRWLockExclusive(&panelLock);
            fromSrc=ui.ws.fromSource;
            opened=PANEL_NONE;
            ReleaseSRWLockExclusive(&panelLock);
            InterlockedExchange(&needCursorRestore,1);
            if(fromSrc==3)return; // Mid-game: return straight to gameplay!
            g_wsConfirmed=0;
            setNodeVisible(startBtns,1);
            if(fromSrc!=0){
                setNodeVisible(startNode,0);
                setNodeVisible(createNode,0);
                setNodeVisible(charNode,1);
                g_wsLastMenuSrc=1;
            }else{
                setNodeVisible(charNode,0);
                setNodeVisible(createNode,0);
                setNodeVisible(startNode,1);
                g_wsLastMenuSrc=0;
            }
            g_wsPrevInMenu=1;
            return;
        }
        if(act==WS_ACT_ENTER){
            WorldProfile target={0};
            WorldRegistry regCopy={0};
            int slot=0, fromSrc=0, valid=0;
            AcquireSRWLockExclusive(&panelLock);
            if(ui.ws.reg.count>0 && ui.ws.selectedIdx>=0 && ui.ws.selectedIdx<ui.ws.reg.count){
                target=ui.ws.reg.worlds[ui.ws.selectedIdx];
                regCopy=ui.ws.reg;
                slot=ui.ws.selectedSlot;
                fromSrc=ui.ws.fromSource;
                valid=1;
                opened=PANEL_NONE;
            }
            ReleaseSRWLockExclusive(&panelLock);

            if(!valid)return;
            InterlockedExchange(&needCursorRestore,1);
            // Alpha-style separate world.db swap when switching to a different world
            if(strcmp(target.id,g_activeWorldId)!=0){
                if(wsBeginTravel(game,&target,slot,fromSrc==3)){
                    return;
                }
                queueChat(L"[ThaiRPG] ไม่สามารถสลับไฟล์โลกได้ กรุณาลองใหม่อีกครั้ง",1.0f,0.42f,0.42f);
                return;
            }
            if(fromSrc==3 && strcmp(target.id,g_activeWorldId)==0){
                return; // Mid-game: already inside this world!
            }
            if(fromSrc!=3){
                // Apply target seed/noise/unrestrictedSpawn BEFORE CW_2E0B50 / MaybeLoadCharacter!
                WorldGenConfig savedOldWg=wgCfg;
                WorldGenConfig preWg;
                wsProfileToWorldGen(&target,&preWg);
                wgCfg=preWg;
                wgApplySeedTerrain(game,wgCfg.enableWorldGen?wgCfg.worldSeed:0u);
                g_spawnUnlockReady=applyUnrestrictedSpawnPatch(wgCfg.enableWorldGen && wgCfg.unrestrictedSpawn);
                setNodeVisible(startBtns,1);
                if(!wsEnterWorldWithSlot(game,slot)){
                    wgCfg=savedOldWg;
                    wgApplySeedTerrain(game,wgCfg.enableWorldGen?wgCfg.worldSeed:0u);
                    g_spawnUnlockReady=applyUnrestrictedSpawnPatch(wgCfg.enableWorldGen && wgCfg.unrestrictedSpawn);
                    return;
                }
                g_wsConfirmed=1;
                g_wsPrevInMenu=0;
            }
            // Same-world entry or legacy cell-mode instant switch
            wsSwitchToWorldInstant(game,&target,&regCopy);
            return;
        }
        // Keep background menu paused cleanly while PANEL_WORLDS is visible from menu
        int fromSrc=0;
        AcquireSRWLockShared(&panelLock);
        fromSrc=ui.ws.fromSource;
        ReleaseSRWLockShared(&panelLock);
        if(fromSrc!=3){
            setNodeVisible(startNode,1);
            setNodeVisible(startBtns,0);
        }
        return;
    }

    // 4. Track menu state & intercept Continue / Character Select / Character Creation -> Gameplay
    if(inMenuNow){
        if(!g_wsPrevInMenu && g_wsHasLivePos && g_wsLiveCharKey[0] && wsIsValidId(g_wsLiveWorldId)){
            wsSaveCharWorldPos(file,g_wsLiveCharKey,g_wsLiveWorldId,g_wsLiveX,g_wsLiveY,g_wsLiveZ);
        }
        g_wsHasLivePos=0;
        g_wsWasDead=0; g_wsDeathWorldId[0]=0;
        InterlockedExchange(&g_wsPendingMidGameOpen,0);
        g_wsConfirmed=0;
        g_wsPrevInMenu=1;
        if(createVis)g_wsLastMenuSrc=2;
        else if(charVis)g_wsLastMenuSrc=1;
        else if(startVis)g_wsLastMenuSrc=0;
        return;
    }

    if(g_wsPrevInMenu && !g_wsConfirmed){
        int slot=0;
        __try { slot=*(int*)(game+0x2264); } __except(EXCEPTION_EXECUTE_HANDLER){ slot=0; }
        wchar_t summary[96];
        wsBuildCharSummary(game,slot,summary,96);

        wsGoToStartMenu(game);
        setNodeVisible(startNode,1);
        setNodeVisible(startBtns,0);
        setNodeVisible(charNode,0);
        setNodeVisible(createNode,0);

        AcquireSRWLockExclusive(&panelLock);
        initWorldSelectUI(&ui.ws,slot,g_wsLastMenuSrc,summary);
        ui.mode=PANEL_WORLDS;
        ui.hover=0; ui.mx=WW/2; ui.my=WH/2; ui.showMouse=1;
        panelRect[2]=0.0f;
        opened=PANEL_WORLDS;
        ReleaseSRWLockExclusive(&panelLock);
        InterlockedExchange(&needCursorRelease,1);

        g_wsPrevInMenu=1;
        report("worldselect opened",(unsigned)g_wsLastMenuSrc);
        return;
    }

    // 5. In-World Runtime Guards: Feather-Fall Safe Landing, Position Auto-Save, Database-bound Respawn
    BYTE *world=NULL,*player=NULL;
    __try {
        world=*(BYTE**)(game+8);
        player=world?*(BYTE**)(world+0x448):NULL;
    }__except(EXCEPTION_EXECUTE_HANDLER){ return; }
    if(!world || !player)return;

    ULONGLONG now=GetTickCount64();
    // 5a. Feather-fall safe landing guard
    if(g_wsSafeLandUntil && now<g_wsSafeLandUntil){
        __try {
            float *vz=(float*)(player+0x3C);
            if(*vz<-2.5f)*vz=-2.5f;
            float *hpPtr=(float*)(player+0x180);
            if(*hpPtr>0.0f && *hpPtr<g_wsSafeLandHp)*hpPtr=g_wsSafeLandHp;
        }__except(EXCEPTION_EXECUTE_HANDLER){}
    }else if(g_wsSafeLandUntil){
        g_wsSafeLandUntil=0;
    }

    // 5b. Read live position & HP
    int64_t px=0,py=0,pz=0;
    float hpNow=0.0f;
    __try {
        px=*(int64_t*)(player+0x10);
        py=*(int64_t*)(player+0x18);
        pz=*(int64_t*)(player+0x20);
        hpNow=*(float*)(player+0x180);
    }__except(EXCEPTION_EXECUTE_HANDLER){ return; }

    // The open database owns the profile. A newly loaded character can
    // still carry coordinates from a different file, even after respawn.
    if(wsIsMultiplayerClient(game))return;
    int pendingRestore=g_wsPendingRestoreWorldId[0] &&
        strcmp(g_wsPendingRestoreWorldId,g_activeWorldId)==0;
    if(hpNow>0.0f && player[0x958] &&
       (pendingRestore || !wsPosInWorldCell(g_activeCellId,px,py))){
        wchar_t key[80]={0};
        int64_t x=0,y=0,z=0;
        wsBuildCharKeyFromPlayer(game,player,key,80);
        int saved=key[0] && wsLoadCharWorldPos(file,key,g_activeWorldId,&x,&y,&z) &&
                  wsPosInWorldCell(g_activeCellId,x,y);
        if(saved || !wsPosInWorldCell(g_activeCellId,px,py)){
            if(!saved)wsFindSafeSpawnInCell(world,g_activeCellId,&x,&y,&z);
            wsApplyTeleport(game,player,x,y,z,1);
            px=x;py=y;pz=z;
        }
        if(pendingRestore){
            g_wsPendingRestoreWorldId[0]=0;
            report("worldselect restored cell",g_activeCellId);
            queueChat(saved?L"[ThaiRPG] กลับสู่ตำแหน่งเดิมของโลกที่เลือกแล้ว":L"[ThaiRPG] เข้าสู่จุดเกิดของโลกที่เลือกแล้ว",0.45f,0.95f,0.75f);
        }
    }

    // Ensure initial noise patch matches active world on first in-world tick
    unsigned wantSeed=wgCfg.enableWorldGen?wgCfg.worldSeed:0u;
    if(g_appliedTerrainSeed!=wantSeed){
        wgApplySeedTerrain(game,wantSeed);
    }

    if(hpNow<=0.0f){
        if(!g_wsWasDead){
            g_wsWasDead=1;
            strncpy(g_wsDeathWorldId,g_activeWorldId,sizeof(g_wsDeathWorldId)-1);
            g_wsDeathWorldId[sizeof(g_wsDeathWorldId)-1]=0;
        }
        return;
    }

    g_wsWasDead=0;

    // 5d. Track latest live position for flush on return-to-menu + periodic auto-save every 10s
    if(!g_wsSafeLandUntil){
        wchar_t ck[80]={0};
        wsBuildCharKeyFromPlayer(game,player,ck,80);
        if(ck[0] && wsIsValidId(g_activeWorldId) && wsPosInWorldCell(g_activeCellId,px,py)){
            wcsncpy(g_wsLiveCharKey,ck,79); g_wsLiveCharKey[79]=0;
            strncpy(g_wsLiveWorldId,g_activeWorldId,sizeof(g_wsLiveWorldId)-1); g_wsLiveWorldId[sizeof(g_wsLiveWorldId)-1]=0;
            g_wsLiveX=px; g_wsLiveY=py; g_wsLiveZ=pz; g_wsHasLivePos=1;
            if(now-g_wsLastPosSaveMs>=10000ULL){
                g_wsLastPosSaveMs=now;
                wsSaveCharWorldPos(file,ck,g_activeWorldId,px,py,pz);
            }
        }
    }
}

#include "MiniMapDraw.h"
static void present(Mod *m,void *swap,UINT sync,UINT flags){
    if(!InterlockedExchange(&seenFrame,1))report("Direct3D present",1);
    if(!inWorld && opened!=PANEL_WORLDS)return;
    if(owner && IsIconic(owner))return;
    int curMode=(int)opened;
    if(curMode==PANEL_NONE){drawSkillFx(swap);drawLevelBar(swap);drawBossBar(swap);if(!inventoryCoversMap)drawMiniFrame(swap);return;}
    if(broken)return;

    int pw=W,ph=H;panelDims(curMode,&pw,&ph);
    POINT pt;
    int insidePanel=0, px=0, py=0;
    int focused=(!owner || GetForegroundWindow()==owner);
    if(focused && owner && GetCursorPos(&pt) && ScreenToClient(owner,&pt)){
        insidePanel=clientToPanel(owner,pt.x,pt.y,pw,ph,&px,&py);
    }

    AcquireSRWLockExclusive(&panelLock);
    curMode=(int)opened;
    if(curMode==PANEL_NONE || (curMode!=PANEL_WORLDS && !focused)){
        if(curMode!=PANEL_NONE){opened=PANEL_NONE;InterlockedExchange(&needCursorRestore,1);}
        ReleaseSRWLockExclusive(&panelLock);
        return;
    }
    panelDims(curMode,&pw,&ph);
    if(curMode==PANEL_QUESTS || curMode==PANEL_FORGE || curMode==PANEL_SETTINGS){
        AcquireSRWLockShared(&lock);
        memcpy(ui.draft.quests,state.quests,sizeof state.quests);
        memcpy(ui.draft.forge,state.forge,sizeof state.forge);
        ui.draft.stats=state.stats;
        ui.draft.zoneRing=state.zoneRing;
        ui.draft.questsDone=state.questsDone;
        ui.draft.gold=state.gold;
        ui.draft.gems=state.gems;
        ui.draft.nearSmith=state.nearSmith;
        ui.draft.worldSeed=state.worldSeed;
        ui.draft.curBiome=state.curBiome;
        ReleaseSRWLockShared(&lock);
    }else if(curMode==PANEL_WORLDS){
        ULONGLONG now=GetTickCount64();
        ui.ws.caretOn=(ui.ws.createMode && ui.ws.focusField)?(int)((now/480ULL)&1ULL):0;
        if(ui.ws.deleteConfirmIdx>=0 && now>ui.ws.deleteConfirmUntil){
            ui.ws.deleteConfirmIdx=-1;
        }
    }
    if(owner && focused){
        if(insidePanel){ui.mx=px;ui.my=py;ui.hover=panelHit(curMode,px,py);ui.showMouse=1;}
        else{ui.hover=0;ui.showMouse=0;}
    }else if(!focused){
        ui.hover=0;ui.showMouse=0;
    }
    Panel copy=ui;
    ReleaseSRWLockExclusive(&panelLock);

    static HDC d;static HBITMAP curBmp;static unsigned *pixels;static int curW,curH;
    static VisualKey lastVis;static int hasPanelVis,panelFailStreak;
    if(!d || curW!=pw || curH!=ph){
        if(d){DeleteDC(d);d=NULL;}
        if(curBmp){DeleteObject(curBmp);curBmp=NULL;}
        d=CreateCompatibleDC(NULL);BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),pw,-ph,1,32,BI_RGB};
        curBmp=d?CreateDIBSection(d,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0):NULL;
        if(!curBmp||!d){broken=1;opened=PANEL_NONE;InterlockedExchange(&needCursorRestore,1);return;}
        SelectObject(d,curBmp);
        curW=pw;curH=ph;hasPanelVis=0;panelRect[2]=0.0f;
    }

    VisualKey vis=makeVisualKey(&copy);
    int dirty=!hasPanelVis || memcmp(&lastVis,&vis,sizeof vis)!=0;
    if(dirty){
        if(curMode==PANEL_QUESTS)renderQuests(d,&copy);
        else if(curMode==PANEL_FORGE)renderForge(d,&copy);
        else if(curMode==PANEL_SETTINGS)renderSettings(d,&copy);
        else if(curMode==PANEL_WORLDS)renderWorldSelect(d,&copy);
        else render(d,&copy);
        GdiFlush();
        for(int i=0;i<pw*ph;i++)pixels[i]=resolveAlphaPixel(pixels[i]&0xffffff);
        lastVis=vis;hasPanelVis=1;
    }

    CURSORINFO ci={sizeof ci};
    int osCursorShown=(GetCursorInfo(&ci) && (ci.flags&CURSOR_SHOWING));
    int drawPixelCursor=(!osCursorShown && copy.showMouse);
    float rectOut[5]={0};
    int hudMode=(curMode==PANEL_WORLDS)?-1:0;
    if(!paintOverlay(swap,pixels,pw,ph,hudMode,dirty,drawPixelCursor,min(copy.mx,pw-20),min(copy.my,ph-28),rectOut)){
        if(++panelFailStreak>=10){
            broken=1;
            report("Direct3D error",panelFailStreak);
            if(curMode==PANEL_WORLDS)InterlockedExchange(&g_wsPendingAction,WS_ACT_BACK);
            else{ opened=PANEL_NONE; InterlockedExchange(&needCursorRestore,1); }
        }else if(curMode!=PANEL_WORLDS){
            opened=PANEL_NONE; InterlockedExchange(&needCursorRestore,1);
        }
    }else{
        if(rectOut[2]>0.0f){
            AcquireSRWLockExclusive(&panelLock);
            memcpy(panelRect,rectOut,sizeof panelRect);
            ReleaseSRWLockExclusive(&panelLock);
        }
        panelFailStreak=0;
        static int once;if(!once){once=1;report("overlay drawn",1);}
    }
}

// Bitmask for E-key and crash diagnostics (never modifies or simulates input):
// bit0=inWorld, bit1=chatActive, bit2=opened!=0, bit3=travel.phase!=0, bit4=hudBlocked, bit5=wasDead
static unsigned wsInteractStateMask(void){
    unsigned mask=0;
    if(inWorld)mask|=1u;
    if(chatActive)mask|=2u;
    if(opened)mask|=4u;
    if(travel.phase)mask|=8u;
    if(hudBlocked)mask|=16u;
    if(g_wsWasDead)mask|=32u;
    return mask;
}
static int wsTakeInteractDiagSlot(void){
    LONG cur=InterlockedCompareExchange(&wsInteractDiagBudget,0,0);
    while(cur>0){
        if(InterlockedCompareExchange(&wsInteractDiagBudget,cur-1,cur)==cur)return 1;
        cur=InterlockedCompareExchange(&wsInteractDiagBudget,0,0);
    }
    return 0;
}
static LONG WINAPI thaiCrashFilter(EXCEPTION_POINTERS *ep){
    if(ep && ep->ExceptionRecord){
        DWORD code=ep->ExceptionRecord->ExceptionCode;
        uintptr_t addr=(uintptr_t)ep->ExceptionRecord->ExceptionAddress;
        reportHex("crash exception code",(uint64_t)code);
        reportHex("crash fault addr",(uint64_t)addr);
        if(g_gameBase && addr>=(uintptr_t)g_gameBase && addr-(uintptr_t)g_gameBase<0x4000000u)
            reportHex("crash rva cubeworld",(uint64_t)(addr-(uintptr_t)g_gameBase));
        if(g_selfBase && addr>=(uintptr_t)g_selfBase && addr-(uintptr_t)g_selfBase<0x1000000u)
            reportHex("crash rva LevelPoints",(uint64_t)(addr-(uintptr_t)g_selfBase));
        report("crash state mask",wsInteractStateMask() | (g_wsHotSwapBusy?64u:0u));
    }
    return g_prevCrashFilter?g_prevCrashFilter(ep):EXCEPTION_CONTINUE_SEARCH;
}

static void keys(Mod *m,BYTE *k){
    if(!k)return;
    int rawE=(k[0x12]&0x80)?1:0;
    if(opened || travel.phase){
        LONG prev=InterlockedExchange(&wsPrevDiE,rawE);
        if(rawE && !prev && wsTakeInteractDiagSlot())
            report("world travel E blocked by mod",wsInteractStateMask());
        memset(k,0,256);
        return;
    }
    int passE=(k[0x12]&0x80)?1:0;
    if(InterlockedExchange(&wsPrevDiE,passE)!=passE && wsTakeInteractDiagSlot())
        report(passE?"world travel E di down":"world travel E di up",wsInteractStateMask());
    if(wsCheckInteract && inWorld && !chatActive && passE &&
       InterlockedExchange(&wsCheckInteract,0))report("world travel E passed to game",1);
    if(!chatActive && inWorld){
        if(mHeld3 && mBind3>0 && mBind3<256)k[mBind3]=0x80;
        if(mHeld4 && mBind4>0 && mBind4<256)k[mBind4]=0x80;
        if(mHeld5 && mBind5>0 && mBind5<256)k[mBind5]=0x80;
    }
}
typedef struct {LONG x,y,wheel;BYTE buttons[4];} Mouse;
static void mouse(Mod *m,Mouse *input){
    if(!input)return;
    if(!InterlockedExchange(&seenMouse,1))report("DirectInput mouse",1);
    if(opened || travel.phase)memset(input,0,sizeof *input);
}

static int openPanelMode(HWND h,int targetMode){
    int wasClosed=(opened==PANEL_NONE);
    AcquireSRWLockExclusive(&panelLock);
    AcquireSRWLockShared(&lock);
    State snap=state;
    ReleaseSRWLockShared(&lock);
    if(targetMode==PANEL_FORGE){
        if(!snap.nearSmith){
            ReleaseSRWLockExclusive(&panelLock);
            queueChat(L"[ThaiRPG] ต้องไปหาช่างตีเหล็ก / ร้านอาวุธ / ร้านเกราะในเมืองเพื่อตีบวกอุปกรณ์!",1.0f,0.72f,0.35f);
            return 1;
        }
        refreshForgeSnapshot(&snap,(BYTE*)snap.player);
    }
    int pw=W,ph=H;panelDims(targetMode,&pw,&ph);
    int prevStep=(ui.step==5||ui.step==10||ui.step==50||ui.step==9999)?ui.step:1;
    SettingsDraft cfgSnap=snapshotSettings();
    ui=(Panel){.initial=snap,.draft=snap,.cfg=cfgSnap,.mx=pw/2,.my=70,.showMouse=1,.mode=targetMode,.step=prevStep};
    owner=h;panelRect[2]=0.0f;
    opened=ui.initial.player!=NULL ? targetMode : PANEL_NONE;
    ReleaseSRWLockExclusive(&panelLock);
    if(wasClosed && opened && h){
        InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);
        releaseCursorOnUIThread();
    }
    return opened!=PANEL_NONE;
}

static int handleMouseBindAction(HWND h,int bind,int down){
    if(bind==MBIND_NONE)return 0;
    if(bind>0)return 1; // Scancode injection handled in keys()
    if(!down)return 1;
    if(bind==MBIND_ACTIVE){InterlockedExchange(&pendingActiveSkill,1);return 1;}
    if(bind==MBIND_STATUS)return openPanelMode(h,PANEL_STATUS);
    if(bind==MBIND_QUESTS)return openPanelMode(h,PANEL_QUESTS);
    return 0;
}

static int window(Mod *m,HWND h,UINT msg,WPARAM key,LPARAM lp){
    if(h && !owner)owner=h;
    if(InterlockedExchange(&needCursorRelease,0) && h)releaseCursorOnUIThread();
    if(InterlockedExchange(&needCursorRestore,0) && h)restoreCursorOnUIThread();
    if(key=='E'){
        if((msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN) && !(lp&(1L<<30))){
            InterlockedExchange(&wsPrevWmE,1);
            if(wsTakeInteractDiagSlot())report("world travel E wm down",wsInteractStateMask());
        }else if(msg==WM_KEYUP || msg==WM_SYSKEYUP){
            InterlockedExchange(&wsPrevWmE,0);
            if(wsTakeInteractDiagSlot())report("world travel E wm up",wsInteractStateMask());
        }
    }

    if(travel.phase)return 0;
    // Dedicated modal input handling for In-Game World Selection (PANEL_WORLDS)
    if(opened==PANEL_WORLDS){
        if(msg==WM_KILLFOCUS || (msg==WM_ACTIVATEAPP && !key)){
            InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);
            return 0; // Keep PANEL_WORLDS open across Alt-Tab!
        }
        if(msg==WM_SETCURSOR){
            if(LOWORD(lp)==HTCLIENT){
                HCURSOR (*setFn)(HCURSOR)=g_origSetCursor?g_origSetCursor:SetCursor;
                setFn(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));
                return 1;
            }
            return 0;
        }
        if(msg==WM_CHAR){
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS)handleWorldSelectChar(&ui.ws,(wchar_t)key);
            ReleaseSRWLockExclusive(&panelLock);
            return 1;
        }
        if(msg==WM_MOUSEMOVE){
            int px=0,py=0;
            int inside=clientToPanel(h,(short)LOWORD(lp),(short)HIWORD(lp),WW,WH,&px,&py);
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS){
                if(inside){ui.mx=px;ui.my=py;ui.hover=hitWorldSelect(px,py,&ui.ws);ui.showMouse=1;}
                else{ui.hover=0;ui.showMouse=0;}
            }
            ReleaseSRWLockExclusive(&panelLock);
            return 1;
        }
        if(msg==WM_LBUTTONDOWN || msg==WM_LBUTTONDBLCLK || msg==WM_RBUTTONDOWN){
            int px=0,py=0;
            int inside=clientToPanel(h,(short)LOWORD(lp),(short)HIWORD(lp),WW,WH,&px,&py);
            int act=WS_ACT_NONE;
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS){
                if(!inside){
                    ui.ws.focusField=0;
                    ui.ws.deleteConfirmIdx=-1;
                    ui.ws.lastClickIdx=-1;
                }else if(msg!=WM_RBUTTONDOWN){
                    ui.mx=px;ui.my=py;
                    int hit=hitWorldSelect(px,py,&ui.ws);
                    ui.hover=hit;
                    ULONGLONG now=GetTickCount64();
                    if(hit>=CMD_WS_ROW_BASE && hit<CMD_WS_ROW_BASE+WS_PER_PAGE){
                        int absIdx=ui.ws.page*WS_PER_PAGE+(hit-CMD_WS_ROW_BASE);
                        int dbl=(msg==WM_LBUTTONDBLCLK) || (absIdx==ui.ws.lastClickIdx && (now-ui.ws.lastClickMs)<=GetDoubleClickTime());
                        ui.ws.lastClickIdx=absIdx; ui.ws.lastClickMs=now;
                        applyWorldSelectCmd(&ui.ws,hit,now);
                        if(dbl)act=applyWorldSelectCmd(&ui.ws,CMD_WS_ENTER,now);
                    }else{
                        ui.ws.lastClickIdx=-1;
                        if(hit)act=applyWorldSelectCmd(&ui.ws,hit,now);
                    }
                }
            }
            ReleaseSRWLockExclusive(&panelLock);
            if(act!=WS_ACT_NONE)InterlockedExchange(&g_wsPendingAction,act);
            return 1;
        }
        if(msg==WM_LBUTTONUP || msg==WM_RBUTTONUP)return 1;
        if(msg==WM_MOUSEWHEEL){
            POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
            int px=0,py=0;
            if(h && ScreenToClient(h,&pt) && clientToPanel(h,pt.x,pt.y,WW,WH,&px,&py)){
                int delta=(short)HIWORD(key);
                AcquireSRWLockExclusive(&panelLock);
                if(opened==PANEL_WORLDS){
                    ui.mx=px;ui.my=py;
                    int hh=hitWorldSelect(px,py,&ui.ws);
                    ui.hover=hh;
                    ULONGLONG now=GetTickCount64();
                    if(px<368){
                        applyWorldSelectCmd(&ui.ws,delta>0?CMD_WS_PAGE_PREV:CMD_WS_PAGE_NEXT,now);
                    }else if(ui.ws.createMode){
                        if(hh==CMD_WS_CREATE_BIOME_PREV||hh==CMD_WS_CREATE_BIOME_NEXT)
                            applyWorldSelectCmd(&ui.ws,delta>0?CMD_WS_CREATE_BIOME_NEXT:CMD_WS_CREATE_BIOME_PREV,now);
                        else if(hh==CMD_WS_CREATE_TERR_PREV||hh==CMD_WS_CREATE_TERR_NEXT)
                            applyWorldSelectCmd(&ui.ws,delta>0?CMD_WS_CREATE_TERR_NEXT:CMD_WS_CREATE_TERR_PREV,now);
                        else if(hh==CMD_WS_CREATE_MOBS_DEC||hh==CMD_WS_CREATE_MOBS_INC)
                            applyWorldSelectCmd(&ui.ws,delta>0?CMD_WS_CREATE_MOBS_INC:CMD_WS_CREATE_MOBS_DEC,now);
                    }
                }
                ReleaseSRWLockExclusive(&panelLock);
            }
            return 1;
        }
        if(msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN){
            if(lp&(1L<<30))return 1;
            int act=WS_ACT_NONE;
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_WORLDS)act=handleWorldSelectKey(&ui.ws,key);
            ReleaseSRWLockExclusive(&panelLock);
            if(act!=WS_ACT_NONE)InterlockedExchange(&g_wsPendingAction,act);
            return 1; // Consume all keys while World Selection is active
        }
        if(msg==WM_KEYUP || msg==WM_SYSKEYUP)return 1;
        return 0;
    }

    if(!inWorld)return 0;
    int questKey=retouch?'J':'L';

    // Always release held custom mouse keys on button-up or focus loss (prevents stuck Shift/Space!)
    if(msg==WM_MBUTTONUP && mBind3){InterlockedExchange(&mHeld3,0);if(!opened && !chatActive)return 1;}
    if(msg==WM_XBUTTONUP){
        WORD xb=HIWORD(key);
        if(xb==XBUTTON1 && mBind4){InterlockedExchange(&mHeld4,0);if(!opened && !chatActive)return 1;}
        if(xb==XBUTTON2 && mBind5){InterlockedExchange(&mHeld5,0);if(!opened && !chatActive)return 1;}
    }
    if(msg==WM_KILLFOCUS || (msg==WM_ACTIVATEAPP && !key)){
        InterlockedExchange(&mHeld3,0);InterlockedExchange(&mHeld4,0);InterlockedExchange(&mHeld5,0);
    }

    // Mouse 3 / 4 / 5 custom binds while in-game
    if(!opened && !chatActive){
        if(msg==WM_MBUTTONDOWN && mBind3){InterlockedExchange(&mHeld3,1);return handleMouseBindAction(h,mBind3,1);}
        if(msg==WM_XBUTTONDOWN){
            WORD xb=HIWORD(key);
            if(xb==XBUTTON1 && mBind4){InterlockedExchange(&mHeld4,1);return handleMouseBindAction(h,mBind4,1);}
            if(xb==XBUTTON2 && mBind5){InterlockedExchange(&mHeld5,1);return handleMouseBindAction(h,mBind5,1);}
        }
    }

    if(!opened && !chatActive && msg==WM_KEYDOWN){
        if(key=='V' && !retouch && !(GetKeyState(VK_CONTROL)&0x8000) && !(GetKeyState(VK_MENU)&0x8000)){
            if(!(lp&(1L<<30)))InterlockedExchange(&pendingNova,1);
            return 1;
        }
        if(key==VK_F7){if(!(lp&(1L<<30)))cycleSpeed();return 1;}
        if(key==VK_F8){if(!(lp&(1L<<30))){showHud=1;WritePrivateProfileStringW(L"Settings",L"ShowHud",L"1",file);}return 1;}
        if(key==VK_F9){if(!(lp&(1L<<30)))toggleSetting(&showTracker,L"ShowTracker");return 1;}
        if(key=='X' && !(GetKeyState(VK_CONTROL)&0x8000)){
            if(!(lp&(1L<<30)))InterlockedExchange(&pendingActiveSkill,1);
            return 1;
        }
        if((key=='Y'||key=='N') && !(lp&(1L<<30))){
            AcquireSRWLockExclusive(&lock);
            if(state.npcOfferPending){
                if(key=='Y')nqAccept(&state);
                else nqDecline(&state);
                ReleaseSRWLockExclusive(&lock);
                return 1;
            }
            ReleaseSRWLockExclusive(&lock);
        }
    }
    if((key=='P'||key==(WPARAM)questKey||key=='U'||key=='O') && (chatActive || msg==WM_SYSKEYDOWN || (GetKeyState(VK_CONTROL)&0x8000)))return 0;
    if(!active||!seenFrame||!seenMouse||broken)return fallbackWindow(m,h,msg,key,lp);

    if(!opened){
        if((msg!=WM_KEYDOWN&&msg!=WM_SYSKEYDOWN)||(lp&(1L<<30)))return 0;
        if(key=='P')return openPanelMode(h,PANEL_STATUS);
        if(key==(WPARAM)questKey)return openPanelMode(h,PANEL_QUESTS);
        if(key=='U')return openPanelMode(h,PANEL_FORGE);
        if(key=='O')return openPanelMode(h,PANEL_SETTINGS);
        return 0;
    }

    int curMode=(int)opened;
    int pw=W,ph=H;panelDims(curMode,&pw,&ph);

    if(msg==WM_KILLFOCUS || (msg==WM_ACTIVATEAPP && !key)){
        AcquireSRWLockExclusive(&panelLock);opened=PANEL_NONE;ReleaseSRWLockExclusive(&panelLock);
        if(h)restoreCursorOnUIThread();
        return 0;
    }
    if(msg==WM_SETCURSOR){
        if(LOWORD(lp)==HTCLIENT){
            HCURSOR (*setFn)(HCURSOR)=g_origSetCursor?g_origSetCursor:SetCursor;
            setFn(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));
            return 1;
        }
        return 0;
    }
    if(msg==WM_MOUSEMOVE){
        int px=0,py=0;
        int inside=clientToPanel(h,(short)LOWORD(lp),(short)HIWORD(lp),pw,ph,&px,&py);
        AcquireSRWLockExclusive(&panelLock);
        if(opened){
            if(inside){ui.mx=px;ui.my=py;ui.hover=panelHit((int)opened,px,py);ui.showMouse=1;}
            else{ui.hover=0;ui.showMouse=0;}
        }
        ReleaseSRWLockExclusive(&panelLock);
        return 1;
    }
    if(msg==WM_LBUTTONDOWN || msg==WM_RBUTTONDOWN){
        int px=0,py=0;
        int inside=clientToPanel(h,(short)LOWORD(lp),(short)HIWORD(lp),pw,ph,&px,&py);
        int closedNow=0, switchTo=0;
        AcquireSRWLockExclusive(&panelLock);
        if(opened){
            if(!inside){
                if(opened==PANEL_STATUS && panelDirty(&ui))commitPanel(&ui);
                opened=PANEL_NONE;closedNow=1;
            }else{
                ui.mx=px;ui.my=py;ui.hover=panelHit((int)opened,px,py);
                if(msg==WM_LBUTTONDOWN && (ui.hover==CMD_TAB_STATUS || ui.hover==CMD_TAB_QUESTS || ui.hover==CMD_TAB_FORGE || ui.hover==CMD_TAB_SETTINGS)){
                    if(opened==PANEL_STATUS && panelDirty(&ui))commitPanel(&ui);
                    switchTo=(ui.hover==CMD_TAB_STATUS)?PANEL_STATUS:(ui.hover==CMD_TAB_QUESTS)?PANEL_QUESTS:(ui.hover==CMD_TAB_FORGE)?PANEL_FORGE:PANEL_SETTINGS;
                }else{
                    int modStep=(GetKeyState(VK_CONTROL)&0x8000)?10:(GetKeyState(VK_SHIFT)&0x8000)?5:0;
                    int effStep=modStep?modStep:(ui.step>0?ui.step:1);
                    if(msg==WM_LBUTTONDOWN && ui.hover){
                        int isBulk=(opened==PANEL_STATUS && ((ui.hover>=1&&ui.hover<=STAT_COUNT)||(ui.hover>=20&&ui.hover<20+SKILL_COUNT)));
                        if(isBulk)chooseStep(&ui,ui.hover,effStep);
                        else command(ui.hover);
                    }else if(msg==WM_RBUTTONDOWN && opened==PANEL_STATUS){
                        if((ui.hover>=1&&ui.hover<=STAT_COUNT)||(ui.hover>=20&&ui.hover<20+SKILL_COUNT)){
                            chooseStep(&ui,ui.hover+10,effStep);
                        }
                    }
                    if(!opened)closedNow=1;
                }
            }
        }
        ReleaseSRWLockExclusive(&panelLock);
        if(switchTo)openPanelMode(h,switchTo);
        else if(closedNow && h)restoreCursorOnUIThread();
        return 1;
    }
    if(msg==WM_MOUSEWHEEL){
        if(curMode==PANEL_STATUS || curMode==PANEL_SETTINGS){
            POINT pt={(short)LOWORD(lp),(short)HIWORD(lp)};
            int px=0,py=0;
            if(h && ScreenToClient(h,&pt) && clientToPanel(h,pt.x,pt.y,pw,ph,&px,&py)){
                AcquireSRWLockExclusive(&panelLock);
                int delta=(short)HIWORD(key);
                if(opened==PANEL_STATUS){
                    ui.mx=px;ui.my=py;ui.hover=panelHit(PANEL_STATUS,px,py);
                    if((ui.hover>=1&&ui.hover<=STAT_COUNT)||(ui.hover>=20&&ui.hover<20+SKILL_COUNT)){
                        int effStep=(ui.step>0)?ui.step:1;
                        chooseStep(&ui,delta>0?ui.hover:(ui.hover+10),effStep);
                    }
                }else if(opened==PANEL_SETTINGS){
                    ui.mx=px;ui.my=py;ui.hover=panelHit(PANEL_SETTINGS,px,py);
                    int hh=ui.hover;
                    if(hh==CMD_CFG_ELITE_DEC||hh==CMD_CFG_ELITE_INC)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_ELITE_INC:CMD_CFG_ELITE_DEC);
                    else if(hh==CMD_CFG_CHAMP_DEC||hh==CMD_CFG_CHAMP_INC)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_CHAMP_INC:CMD_CFG_CHAMP_DEC);
                    else if(hh==CMD_CFG_MYTHIC_DEC||hh==CMD_CFG_MYTHIC_INC)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_MYTHIC_INC:CMD_CFG_MYTHIC_DEC);
                    else if(hh==CMD_CFG_ENRAGE_DEC||hh==CMD_CFG_ENRAGE_INC)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_ENRAGE_INC:CMD_CFG_ENRAGE_DEC);
                    else if(hh==CMD_CFG_M3_PREV||hh==CMD_CFG_M3_NEXT)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_M3_NEXT:CMD_CFG_M3_PREV);
                    else if(hh==CMD_CFG_M4_PREV||hh==CMD_CFG_M4_NEXT)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_M4_NEXT:CMD_CFG_M4_PREV);
                    else if(hh==CMD_CFG_M5_PREV||hh==CMD_CFG_M5_NEXT)applySettingsCmd(&ui.cfg,delta>0?CMD_CFG_M5_NEXT:CMD_CFG_M5_PREV);
                }
                ReleaseSRWLockExclusive(&panelLock);
            }
        }
        return 1;
    }
    if(msg==WM_LBUTTONUP || msg==WM_RBUTTONUP)return 1;
    if(msg==WM_KEYDOWN||msg==WM_SYSKEYDOWN){
        if(lp&(1L<<30))return 1;
        int cmd=0, switchTo=0;
        if(curMode==PANEL_QUESTS){
            if(key==VK_ESCAPE||key==(WPARAM)questKey)cmd=CMD_QCLOSE;
            else if(key=='P')switchTo=PANEL_STATUS;
            else if(key=='U')switchTo=PANEL_FORGE;
            else if(key=='O')switchTo=PANEL_SETTINGS;
        }else if(curMode==PANEL_FORGE){
            if(key==VK_ESCAPE||key=='U')cmd=CMD_FCLOSE;
            else if(key=='P')switchTo=PANEL_STATUS;
            else if(key==(WPARAM)questKey)switchTo=PANEL_QUESTS;
            else if(key=='O')switchTo=PANEL_SETTINGS;
        }else if(curMode==PANEL_SETTINGS){
            if(key==VK_ESCAPE||key=='O')cmd=CMD_CANCEL;
            else if(key==VK_RETURN)cmd=CMD_CFG_SAVE;
            else if(key=='P')switchTo=PANEL_STATUS;
            else if(key==(WPARAM)questKey)switchTo=PANEL_QUESTS;
            else if(key=='U')switchTo=PANEL_FORGE;
        }else{
            if(key>='1'&&key<='7')cmd=(int)key-'0'+((GetKeyState(VK_SHIFT)&0x8000)?10:0);
            else if(key==VK_ESCAPE)cmd=CMD_CANCEL;
            else if(key=='P'||key==VK_RETURN)cmd=CMD_CONFIRM;
            else if(key==(WPARAM)questKey)switchTo=PANEL_QUESTS;
            else if(key=='U')switchTo=PANEL_FORGE;
            else if(key=='O')switchTo=PANEL_SETTINGS;
        }
        if(switchTo){
            AcquireSRWLockExclusive(&panelLock);
            if(opened==PANEL_STATUS && panelDirty(&ui))commitPanel(&ui);
            ReleaseSRWLockExclusive(&panelLock);
            openPanelMode(h,switchTo);
            return 1;
        }
        if(cmd){
            int closedNow=0;
            AcquireSRWLockExclusive(&panelLock);
            command(cmd);
            if(!opened)closedNow=1;
            ReleaseSRWLockExclusive(&panelLock);
            if(closedNow && h)restoreCursorOnUIThread();
            return 1;
        }
    }
    return 0;
}

static int stub(void *m,...){return 0;}
static void init(Mod *m){
    g_gameBase=(BYTE*)GetModuleHandleW(NULL);
    retouch=GetModuleHandleW(L"CubeWorldRetouch.fip")!=NULL;
    if(!retouch && !GetModuleHandleW(L"CubeModLoader.fip"))return;
    g_isGameExe=1;
    DWORD n=GetModuleFileNameW(NULL,file,MAX_PATH);
    wchar_t *slash=n&&n<MAX_PATH?wcsrchr(file,L'\\'):NULL;
    if(!slash||slash-file>MAX_PATH-48)return;
    wcscpy(slash,L"\\Mods\\CubeWorldRetouch\\progress.ini");wcscpy(progress,file);
    wcscpy(slash,L"\\Mods\\CubeWorldRetouch\\log.txt");wcscpy(retouchLog,file);
    wcscpy(slash,L"\\Mods\\LevelPoints.log");wcscpy(diagnostic,file);
    WIN32_FILE_ATTRIBUTE_DATA logInfo;
    if(GetFileAttributesExW(diagnostic,GetFileExInfoStandard,&logInfo) && logInfo.nFileSizeLow>65536){
        FILE *f=_wfopen(diagnostic,L"wb");if(f)fclose(f);
    }
    wcscpy(slash,L"\\Mods\\ThaiMod\\font.ttf");loadThaiFont(file);
    report("Retouch",retouch);
    wcscpy(slash,L"\\Mods\\LevelPoints.ini");
    unsigned speed=GetPrivateProfileIntW(L"Settings",L"KillMultiplier",2,file);
    multiplier=(speed==1||speed==3||speed==5)?speed:2;
    firstTier=GetPrivateProfileIntW(L"Settings",L"FirstTier",1,file)?1:0;
    fixedMiniMap=GetPrivateProfileIntW(L"Settings",L"FixedMiniMap",1,file)?1:0;
    miniMapFrame=GetPrivateProfileIntW(L"Settings",L"MiniMapFrame",1,file)?1:0;
    regionUnlock=GetPrivateProfileIntW(L"Settings",L"RegionUnlock",1,file)?1:0;
    showHud=1;
    WritePrivateProfileStringW(L"Settings",L"ShowHud",L"1",file);
    showTracker=GetPrivateProfileIntW(L"Settings",L"ShowTracker",1,file)?1:0;
    // Load Mouse 3 / 4 / 5 binds ([Controls] section)
    GetPrivateProfileStringW(L"Controls",L"Mouse3",L"NONE",mBindName3,16,file);   mBind3=parseBindName(mBindName3);
    GetPrivateProfileStringW(L"Controls",L"Mouse4",L"ACTIVE",mBindName4,16,file); mBind4=parseBindName(mBindName4);
    GetPrivateProfileStringW(L"Controls",L"Mouse5",L"NONE",mBindName5,16,file);   mBind5=parseBindName(mBindName5);
    loadMonsterConfig(file);
    loadWorldGenConfig(file);
    wsInitGameDir(file);
    setSpawnBoostWorld(g_activeWorldId);
    {
        WorldRegistry bootReg;
        if(wsLoadRegistry(&bootReg,&wgCfg)){
            strncpy(g_activeWorldId,bootReg.activeId,sizeof(g_activeWorldId)-1);
            g_activeWorldId[sizeof(g_activeWorldId)-1]=0;
            int bi=wsFindById(&bootReg,g_activeWorldId);
            g_activeCellId=(bi>=0)?bootReg.worlds[bi].cellId:0u;
            setSpawnBoostWorld(g_activeWorldId);
            InterlockedExchange(&g_wgInMenu,1);
            if(g_activeCellId>0u){
                int ox=0, oy=0;
                wsCellOriginRegion(g_activeCellId,&ox,&oy);
                wgSetActiveCellBounds(g_activeCellId,ox,oy,WS_CELL_RADIUS_REGIONS);
                InterlockedExchange(&g_wgHomeX,(LONG)ox);
                InterlockedExchange(&g_wgHomeY,(LONG)oy);
                InterlockedExchange(&g_wgHomeValid,1);
            }else{
                wgSetActiveCellBounds(0u,0,0,0);
            }
        }
    }
    wsLoadPendingEnter(file,wsNowUnixSec(),&g_bootPending);
    if(wgCfg.enableWorldGen && wgCfg.autoRandomSeed){
        WorldRegistry seedReg;
        int allowAuto = 1;
        if(wsLoadRegistry(&seedReg,&wgCfg)){
            int ai = wsFindById(&seedReg, seedReg.activeId);
            if(ai >= 0 && seedReg.worlds[ai].cellId > 0u) allowAuto = 0; // Only randomize Open World!
        }
        if(allowAuto){
            wgCfg.worldSeed=generateRandomWorldSeed();
            saveWorldGenConfig(file,&wgCfg);
            if(wsLoadRegistry(&seedReg,&wgCfg)) wsSyncActiveWorldGen(&seedReg,&wgCfg);
            report("auto randomized world seed",wgCfg.worldSeed);
        }
    }
    installWorldGenHooks();
    installRarityHooks();
    installNpcQuestHooks();
    if(!retouch)installZoneGenHook();
    report("RegionUnlock",regionUnlock);
    if(retouch)syncRetouchLogEOF();
    installCursorHooks();
    {
        HMODULE hSelf=NULL;
        if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)&init,&hSelf))
            g_selfBase=(BYTE*)hSelf;
        g_prevCrashFilter=SetUnhandledExceptionFilter(thaiCrashFilter);
    }
    active=1;
}
__declspec(dllexport) int ModMajorVersion(void){return 7;}
__declspec(dllexport) int ModMinorVersion(void){return GetModuleHandleW(L"CubeWorldRetouch.fip")?1:3;}
__declspec(dllexport) void ModPreInitialize(void){}
__declspec(dllexport) void *MakeMod(void){
    for(int i=0;i<64;i++)vt[i]=(void*)stub;
    mod.vt=vt;memset(mod.priority,2,sizeof mod.priority);
    vt[0]=init;vt[1]=onChat;vt[4]=tick;vt[5]=onZoneGenerated;vt[7]=window;vt[8]=keys;vt[9]=mouse;vt[10]=present;
    vt[11]=armor;vt[12]=crit;vt[13]=attack;vt[14]=spell;vt[15]=haste;vt[16]=hp;vt[17]=resist;
    vt[18]=regen;vt[19]=manaGen;
    vt[22]=playerDeath;vt[23]=onDeath;
    vt[26]=onSellPrice;vt[28]=onGoldBag;
    return &mod;
}
