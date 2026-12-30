// ThaiRPG Overhaul v3.4 — Zone Danger Rings, Monster Tiers & Affixes, Boss Enrage, Full INI Config
#pragma once

enum {
    DIFF_NORMAL    = 0,
    DIFF_HARD      = 1,
    DIFF_NIGHTMARE = 2,
    DIFF_HELL      = 3,
    DIFF_COUNT     = 4,

    MOB_NORMAL   = 0,
    MOB_ELITE    = 1,
    MOB_CHAMPION = 2,
    MOB_MYTHIC   = 3,

    AFFIX_ARMORED  = 0,
    AFFIX_FRENZIED = 1,
    AFFIX_REGEN    = 2,
    AFFIX_ARCANE   = 3,

    BUFF_BULWARK      = 0x01,
    BUFF_MANA_SHIELD  = 0x06,
    BUFF_FLAME_RUSH   = 0x10,
    BUFF_REGENERATION = 0x11,
    SFX_BOSS_ROAR     = 0x1C
};

typedef struct {
    // Master toggles & Global Difficulty (0=Normal, 1=Hard, 2=Nightmare, 3=Hell)
    unsigned enableZones, enableAffixes, enableBossEnrage, difficulty;
    // Zone Danger Rings (Ring 0..4 explicit, Ring 5+ adds per-ring step)
    unsigned ringHpPct[5],    ring5HpStep;
    unsigned ringAtkPct[5],   ring5AtkStep;
    unsigned ringArmPct[5],   ring5ArmStep;
    unsigned ringHastePct[5], ring5HasteStep;
    unsigned ringCritPct[5],  ring5CritStep;
    unsigned ringExpPct[5],   ring5ExpStep;
    unsigned ringGoldPct[5],  ring5GoldStep;
    unsigned ringGemBonus[5], ring5GemStep;
    // Monster Tier spawn chances (%)
    unsigned eliteChance, championChance, mythicChance, ringAffixBonus;
    // Elite stats & rewards
    unsigned eliteHpPct, eliteAtkPct, eliteArmPct, eliteExpPct;
    // Champion rewards & 4 Affix stats
    unsigned champExpPct, champGoldBonus;
    unsigned affixArmoredHpPct, affixArmoredArmPct;
    unsigned affixFrenziedHastePct, affixFrenziedCritPct, affixFrenziedAtkPct;
    unsigned affixRegenHpPct, affixRegenPerSecPct;
    unsigned affixArcaneSpellPct, affixArcaneManaPct, affixArcaneResPct;
    // Mythic stats & rewards
    unsigned mythicHpPct, mythicAtkPct, mythicArmPct, mythicHastePct, mythicCritPct;
    unsigned mythicExpPct, mythicGoldBonus;
    // Boss base & Enrage Phase 2
    unsigned bossBaseHpPct;
    unsigned bossEnrageHpPct, bossEnrageAtkPct, bossEnrageHastePct, bossEnrageCritPct;
} MonsterConfig;

static MonsterConfig mCfg;

static void initMonsterConfigDefaults(MonsterConfig *c){
    memset(c,0,sizeof *c);
    c->enableZones=1; c->enableAffixes=1; c->enableBossEnrage=1; c->difficulty=DIFF_NORMAL;

    static const unsigned dHp[5]    ={  0, 40, 85,140,200};
    static const unsigned dAtk[5]   ={  0, 22, 48, 78,110};
    static const unsigned dArm[5]   ={  0, 18, 35, 55, 75};
    static const unsigned dHaste[5] ={  0,  4,  8, 12, 16};
    static const unsigned dCrit[5]  ={  0,  0,  3,  6,  9};
    static const unsigned dExp[5]   ={100,120,145,175,210};
    static const unsigned dGold[5]  ={100,125,150,175,200};
    static const unsigned dGem[5]   ={  0,  1,  2,  3,  5};
    memcpy(c->ringHpPct,dHp,sizeof dHp);         c->ring5HpStep=60;
    memcpy(c->ringAtkPct,dAtk,sizeof dAtk);      c->ring5AtkStep=28;
    memcpy(c->ringArmPct,dArm,sizeof dArm);      c->ring5ArmStep=18;
    memcpy(c->ringHastePct,dHaste,sizeof dHaste);c->ring5HasteStep=2;
    memcpy(c->ringCritPct,dCrit,sizeof dCrit);   c->ring5CritStep=2;
    memcpy(c->ringExpPct,dExp,sizeof dExp);      c->ring5ExpStep=55;
    memcpy(c->ringGoldPct,dGold,sizeof dGold);   c->ring5GoldStep=30;
    memcpy(c->ringGemBonus,dGem,sizeof dGem);    c->ring5GemStep=1;

    c->eliteChance=11; c->championChance=4; c->mythicChance=1; c->ringAffixBonus=1;
    c->eliteHpPct=45; c->eliteAtkPct=28; c->eliteArmPct=20; c->eliteExpPct=165;

    c->champExpPct=260; c->champGoldBonus=55;
    c->affixArmoredHpPct=80; c->affixArmoredArmPct=45;
    c->affixFrenziedHastePct=35; c->affixFrenziedCritPct=20; c->affixFrenziedAtkPct=25;
    c->affixRegenHpPct=75; c->affixRegenPerSecPct=2;
    c->affixArcaneSpellPct=50; c->affixArcaneManaPct=60; c->affixArcaneResPct=35;

    c->mythicHpPct=140; c->mythicAtkPct=48; c->mythicArmPct=32;
    c->mythicHastePct=15; c->mythicCritPct=12; c->mythicExpPct=380; c->mythicGoldBonus=160;

    c->bossBaseHpPct=22;
    c->bossEnrageHpPct=40; c->bossEnrageAtkPct=28; c->bossEnrageHastePct=20; c->bossEnrageCritPct=12;
}

static unsigned cfgReadOrWrite(const wchar_t *ini,const wchar_t *sec,const wchar_t *key,unsigned defVal,unsigned maxVal){
    wchar_t buf[32]={0};
    GetPrivateProfileStringW(sec,key,L"",buf,32,ini);
    if(!buf[0]){
        swprintf(buf,32,L"%u",defVal);
        WritePrivateProfileStringW(sec,key,buf,ini);
        return defVal;
    }
    wchar_t *end=NULL;
    unsigned long v=wcstoul(buf,&end,10);
    if(end==buf)return defVal;
    if(v>maxVal)v=maxVal;
    return (unsigned)v;
}

static void loadMonsterConfig(const wchar_t *ini){
    initMonsterConfigDefaults(&mCfg);
    if(!ini || !ini[0])return;
    MonsterConfig *c=&mCfg;

    // [Zones]
    c->enableZones=cfgReadOrWrite(ini,L"Zones",L"EnableZones",c->enableZones,1);
    for(int r=0;r<5;r++){
        wchar_t k[40];
        swprintf(k,40,L"Ring%dHpPct",r);    c->ringHpPct[r]   =cfgReadOrWrite(ini,L"Zones",k,c->ringHpPct[r],5000);
        swprintf(k,40,L"Ring%dAtkPct",r);   c->ringAtkPct[r]  =cfgReadOrWrite(ini,L"Zones",k,c->ringAtkPct[r],2000);
        swprintf(k,40,L"Ring%dArmPct",r);   c->ringArmPct[r]  =cfgReadOrWrite(ini,L"Zones",k,c->ringArmPct[r],2000);
        swprintf(k,40,L"Ring%dHastePct",r); c->ringHastePct[r]=cfgReadOrWrite(ini,L"Zones",k,c->ringHastePct[r],300);
        swprintf(k,40,L"Ring%dCritPct",r);  c->ringCritPct[r] =cfgReadOrWrite(ini,L"Zones",k,c->ringCritPct[r],100);
        swprintf(k,40,L"Ring%dExpPct",r);   c->ringExpPct[r]  =cfgReadOrWrite(ini,L"Zones",k,c->ringExpPct[r],5000);
        swprintf(k,40,L"Ring%dGoldPct",r);  c->ringGoldPct[r] =cfgReadOrWrite(ini,L"Zones",k,c->ringGoldPct[r],2000);
        swprintf(k,40,L"Ring%dGemBonus",r); c->ringGemBonus[r]=cfgReadOrWrite(ini,L"Zones",k,c->ringGemBonus[r],50);
    }
    c->ring5HpStep   =cfgReadOrWrite(ini,L"Zones",L"Ring5PlusHpStep",c->ring5HpStep,2000);
    c->ring5AtkStep  =cfgReadOrWrite(ini,L"Zones",L"Ring5PlusAtkStep",c->ring5AtkStep,1000);
    c->ring5ArmStep  =cfgReadOrWrite(ini,L"Zones",L"Ring5PlusArmStep",c->ring5ArmStep,1000);
    c->ring5HasteStep=cfgReadOrWrite(ini,L"Zones",L"Ring5PlusHasteStep",c->ring5HasteStep,100);
    c->ring5CritStep =cfgReadOrWrite(ini,L"Zones",L"Ring5PlusCritStep",c->ring5CritStep,50);
    c->ring5ExpStep  =cfgReadOrWrite(ini,L"Zones",L"Ring5PlusExpStep",c->ring5ExpStep,1000);
    c->ring5GoldStep =cfgReadOrWrite(ini,L"Zones",L"Ring5PlusGoldStep",c->ring5GoldStep,500);
    c->ring5GemStep  =cfgReadOrWrite(ini,L"Zones",L"Ring5PlusGemStep",c->ring5GemStep,20);

    // [Monsters]
    c->difficulty      =cfgReadOrWrite(ini,L"Monsters",L"Difficulty",c->difficulty,DIFF_COUNT-1);
    c->enableAffixes   =cfgReadOrWrite(ini,L"Monsters",L"EnableAffixes",c->enableAffixes,1);
    c->enableBossEnrage=cfgReadOrWrite(ini,L"Monsters",L"EnableBossEnrage",c->enableBossEnrage,1);
    c->eliteChance     =cfgReadOrWrite(ini,L"Monsters",L"EliteChance",c->eliteChance,80);
    c->championChance  =cfgReadOrWrite(ini,L"Monsters",L"ChampionChance",c->championChance,50);
    c->mythicChance    =cfgReadOrWrite(ini,L"Monsters",L"MythicChance",c->mythicChance,30);
    c->ringAffixBonus  =cfgReadOrWrite(ini,L"Monsters",L"ZoneAffixBonusPerRing",c->ringAffixBonus,10);

    c->eliteHpPct =cfgReadOrWrite(ini,L"Monsters",L"EliteHpPct",c->eliteHpPct,2000);
    c->eliteAtkPct=cfgReadOrWrite(ini,L"Monsters",L"EliteAtkPct",c->eliteAtkPct,1000);
    c->eliteArmPct=cfgReadOrWrite(ini,L"Monsters",L"EliteArmPct",c->eliteArmPct,1000);
    c->eliteExpPct=cfgReadOrWrite(ini,L"Monsters",L"EliteExpPct",c->eliteExpPct,2000);

    c->champExpPct          =cfgReadOrWrite(ini,L"Monsters",L"ChampExpPct",c->champExpPct,3000);
    c->champGoldBonus       =cfgReadOrWrite(ini,L"Monsters",L"ChampGoldBonus",c->champGoldBonus,50000);
    c->affixArmoredHpPct    =cfgReadOrWrite(ini,L"Monsters",L"AffixArmoredHpPct",c->affixArmoredHpPct,2000);
    c->affixArmoredArmPct   =cfgReadOrWrite(ini,L"Monsters",L"AffixArmoredArmPct",c->affixArmoredArmPct,1000);
    c->affixFrenziedHastePct=cfgReadOrWrite(ini,L"Monsters",L"AffixFrenziedHastePct",c->affixFrenziedHastePct,300);
    c->affixFrenziedCritPct =cfgReadOrWrite(ini,L"Monsters",L"AffixFrenziedCritPct",c->affixFrenziedCritPct,100);
    c->affixFrenziedAtkPct  =cfgReadOrWrite(ini,L"Monsters",L"AffixFrenziedAtkPct",c->affixFrenziedAtkPct,1000);
    c->affixRegenHpPct      =cfgReadOrWrite(ini,L"Monsters",L"AffixRegenHpPct",c->affixRegenHpPct,2000);
    c->affixRegenPerSecPct  =cfgReadOrWrite(ini,L"Monsters",L"AffixRegenPerSecPct",c->affixRegenPerSecPct,25);
    c->affixArcaneSpellPct  =cfgReadOrWrite(ini,L"Monsters",L"AffixArcaneSpellPct",c->affixArcaneSpellPct,1000);
    c->affixArcaneManaPct   =cfgReadOrWrite(ini,L"Monsters",L"AffixArcaneManaPct",c->affixArcaneManaPct,1000);
    c->affixArcaneResPct    =cfgReadOrWrite(ini,L"Monsters",L"AffixArcaneResPct",c->affixArcaneResPct,1000);

    c->mythicHpPct    =cfgReadOrWrite(ini,L"Monsters",L"MythicHpPct",c->mythicHpPct,5000);
    c->mythicAtkPct   =cfgReadOrWrite(ini,L"Monsters",L"MythicAtkPct",c->mythicAtkPct,2000);
    c->mythicArmPct   =cfgReadOrWrite(ini,L"Monsters",L"MythicArmPct",c->mythicArmPct,2000);
    c->mythicHastePct =cfgReadOrWrite(ini,L"Monsters",L"MythicHastePct",c->mythicHastePct,300);
    c->mythicCritPct  =cfgReadOrWrite(ini,L"Monsters",L"MythicCritPct",c->mythicCritPct,100);
    c->mythicExpPct   =cfgReadOrWrite(ini,L"Monsters",L"MythicExpPct",c->mythicExpPct,5000);
    c->mythicGoldBonus=cfgReadOrWrite(ini,L"Monsters",L"MythicGoldBonus",c->mythicGoldBonus,100000);

    c->bossBaseHpPct     =cfgReadOrWrite(ini,L"Monsters",L"BossBaseHpPct",c->bossBaseHpPct,2000);
    c->bossEnrageHpPct   =cfgReadOrWrite(ini,L"Monsters",L"BossEnrageHpPct",c->bossEnrageHpPct,90);
    c->bossEnrageAtkPct  =cfgReadOrWrite(ini,L"Monsters",L"BossEnrageAtkPct",c->bossEnrageAtkPct,1000);
    c->bossEnrageHastePct=cfgReadOrWrite(ini,L"Monsters",L"BossEnrageHastePct",c->bossEnrageHastePct,300);
    c->bossEnrageCritPct =cfgReadOrWrite(ini,L"Monsters",L"BossEnrageCritPct",c->bossEnrageCritPct,100);
}

// ============================================================
// Global Difficulty Tier Helpers (0=Normal, 1=Hard, 2=Nightmare, 3=Hell)
// ============================================================
static const wchar_t *difficultyLabel(unsigned d){
    static const wchar_t *lbl[DIFF_COUNT]={L"ปกติ (Normal)",L"ยาก (Hard)",L"โหดมาก (Nightmare)",L"นรก (Hell)"};
    return lbl[d%DIFF_COUNT];
}
static const wchar_t *difficultyShort(unsigned d){
    static const wchar_t *lbl[DIFF_COUNT]={L"ปกติ",L"ยาก",L"โหดมาก",L"นรก"};
    return lbl[d%DIFF_COUNT];
}
static unsigned difficultyHpPct(unsigned d){
    static const unsigned v[DIFF_COUNT]={100,145,210,320};
    return v[d%DIFF_COUNT];
}
static unsigned difficultyAtkPct(unsigned d){
    static const unsigned v[DIFF_COUNT]={100,135,175,235};
    return v[d%DIFF_COUNT];
}
static unsigned difficultyArmPct(unsigned d){
    static const unsigned v[DIFF_COUNT]={100,125,150,185};
    return v[d%DIFF_COUNT];
}
static unsigned difficultyHastePct(unsigned d){
    static const unsigned v[DIFF_COUNT]={100,110,120,135};
    return v[d%DIFF_COUNT];
}
static unsigned difficultyCritAddPct(unsigned d){
    static const unsigned v[DIFF_COUNT]={0,5,10,18};
    return v[d%DIFF_COUNT];
}
static unsigned difficultyExpPct(unsigned d){
    static const unsigned v[DIFF_COUNT]={100,125,160,220};
    return v[d%DIFF_COUNT];
}
static unsigned difficultyGoldPct(unsigned d){
    static const unsigned v[DIFF_COUNT]={100,120,150,200};
    return v[d%DIFF_COUNT];
}
static unsigned difficultyTierBonus(unsigned d){
    static const unsigned v[DIFF_COUNT]={0,5,12,20};
    return v[d%DIFF_COUNT];
}

// ============================================================
// Zone Danger Ring Helpers (Fixed per region distance from Home)
// ============================================================
static unsigned calcZoneRing(int rx,int ry,int hx,int hy){
    int dx=rx-hx; if(dx<0)dx=-dx;
    int dy=ry-hy; if(dy<0)dy=-dy;
    int d=dx>dy?dx:dy;
    if(d>50)d=50;
    return (unsigned)d;
}
static const wchar_t *zoneTitle(unsigned ring){
    if(ring==0)return L"เขตเริ่มต้น";
    if(ring==1)return L"เขตรอบนอก";
    if(ring==2)return L"เขตอันตราย";
    if(ring==3)return L"เขตต้องห้าม";
    if(ring==4)return L"เขตหายนะ";
    return L"ดินแดนอเวจี";
}
static unsigned zoneRecMin(unsigned ring){
    static const unsigned lo[5]={1,15,30,50,80};
    if(ring<5)return lo[ring];
    return 120+(ring-5)*40;
}
static unsigned zoneRecMax(unsigned ring){
    static const unsigned hi[5]={15,30,50,80,120};
    if(ring<5)return hi[ring];
    return 160+(ring-5)*40;
}
static unsigned zoneHpPct(unsigned r)   {return !mCfg.enableZones?0:(r<5?mCfg.ringHpPct[r]:mCfg.ringHpPct[4]+(r-4)*mCfg.ring5HpStep);}
static unsigned zoneAtkPct(unsigned r)  {return !mCfg.enableZones?0:(r<5?mCfg.ringAtkPct[r]:mCfg.ringAtkPct[4]+(r-4)*mCfg.ring5AtkStep);}
static unsigned zoneArmPct(unsigned r)  {return !mCfg.enableZones?0:(r<5?mCfg.ringArmPct[r]:mCfg.ringArmPct[4]+(r-4)*mCfg.ring5ArmStep);}
static unsigned zoneHastePct(unsigned r){return !mCfg.enableZones?0:(r<5?mCfg.ringHastePct[r]:min(200u,mCfg.ringHastePct[4]+(r-4)*mCfg.ring5HasteStep));}
static unsigned zoneCritPct(unsigned r) {return !mCfg.enableZones?0:(r<5?mCfg.ringCritPct[r]:min(60u,mCfg.ringCritPct[4]+(r-4)*mCfg.ring5CritStep));}
static unsigned zoneExpPct(unsigned r)  {return !mCfg.enableZones?100:(r<5?mCfg.ringExpPct[r]:mCfg.ringExpPct[4]+(r-4)*mCfg.ring5ExpStep);}
static unsigned zoneGoldPct(unsigned r) {return !mCfg.enableZones?100:(r<5?mCfg.ringGoldPct[r]:mCfg.ringGoldPct[4]+(r-4)*mCfg.ring5GoldStep);}
static unsigned zoneGemBonus(unsigned r){return !mCfg.enableZones?0:(r<5?mCfg.ringGemBonus[r]:min(40u,mCfg.ringGemBonus[4]+(r-4)*mCfg.ring5GemStep));}

// ============================================================
// Monster Classification, Affixes & Boss Enrage State
// ============================================================
typedef struct {
    uint64_t id;
    int isBoss;
    int tier;  // MOB_NORMAL..MOB_MYTHIC
    int affix; // AFFIX_ARMORED..AFFIX_ARCANE (for Champion)
} MobInfo;

static const wchar_t *affixName(int affix){
    static const wchar_t *names[4]={L"จอมถึก",L"คลั่งเร็ว",L"ฟื้นคืนชีพ",L"จอมเวทคลั่ง"};
    return names[affix&3];
}
static int affixAuraBuff(int affix){
    static const int buffs[4]={BUFF_BULWARK,BUFF_SWIFTNESS,BUFF_REGENERATION,BUFF_MANA_SHIELD};
    return buffs[affix&3];
}

// Only the two live elite slots of the current wave bypass the random roll.
static volatile LONG64 waveEliteIds[2];
static void waveEliteSet(int index,uint64_t id){
    if((unsigned)index<2)InterlockedExchange64(&waveEliteIds[index],(LONG64)id);
}
static int waveElite(uint64_t id){
    return id && (id==(uint64_t)InterlockedCompareExchange64(&waveEliteIds[0],0,0) ||
                  id==(uint64_t)InterlockedCompareExchange64(&waveEliteIds[1],0,0));
}
static MobInfo classifyMonster(const BYTE *c,unsigned ring){
    MobInfo mi={0,0,MOB_NORMAL,0};
    if(!c || c[0x60]!=HOSTILE)return mi;
    uint64_t id=*(const uint64_t*)(c+8);
    mi.id=id;
    unsigned flags=*(const unsigned*)(c+0x80);
    if(flags&(NAMED_BOSS|BOSS|MINI_BOSS)){
        mi.isBoss=1;
        return mi;
    }
    if(waveElite(id)){mi.tier=MOB_ELITE;return mi;}
    if(!mCfg.enableAffixes || !id || id==UINT64_MAX)return mi;
    unsigned h=(unsigned)((id^(id>>32))*2654435761u);
    unsigned roll100=h%100;
    unsigned bonus=(mCfg.enableZones?min(10u,ring*mCfg.ringAffixBonus):0)+difficultyTierBonus(mCfg.difficulty);
    unsigned mythC =mCfg.mythicChance   ? min(30u,mCfg.mythicChance   + bonus/2) : 0;
    unsigned champC=mCfg.championChance ? min(40u,mCfg.championChance + bonus)   : 0;
    unsigned eliteC=mCfg.eliteChance    ? min(60u,mCfg.eliteChance    + bonus)   : 0;
    if(roll100<mythC){
        mi.tier=MOB_MYTHIC;
    }else if(roll100<mythC+champC){
        mi.tier=MOB_CHAMPION;
        mi.affix=(int)((h>>8)&3);
    }else if(roll100<mythC+champC+eliteC){
        mi.tier=MOB_ELITE;
    }
    return mi;
}

// Fixed-size caches for Boss Enrage & Mob MaxHP (zero heap allocation, separate boss cache avoids collisions!)
typedef struct { uint64_t id; float maxHP; } MobHpEntry;
static MobHpEntry mobHpCache[256];
static MobHpEntry bossHpCache[64];
static uint64_t enragedBossIds[32];
static unsigned enragedBossCursor;
static uint64_t announcedMythicIds[32];
static unsigned announcedMythicCursor;
static SRWLOCK mobStateLock=SRWLOCK_INIT;

static int markMythicAnnounced(uint64_t id){
    if(!id)return 0;
    int added=0;
    AcquireSRWLockExclusive(&mobStateLock);
    int exists=0;
    for(int i=0;i<32;i++)if(announcedMythicIds[i]==id){exists=1;break;}
    if(!exists){
        announcedMythicIds[announcedMythicCursor&31]=id;
        announcedMythicCursor++;
        added=1;
    }
    ReleaseSRWLockExclusive(&mobStateLock);
    return added;
}

static void cacheMobMaxHP(uint64_t id,float maxHP,int isBoss){
    if(!id || !(maxHP>0.0f))return;
    AcquireSRWLockExclusive(&mobStateLock);
    if(isBoss){
        unsigned idx=(unsigned)((id^(id>>32))&63);
        bossHpCache[idx].id=id;
        bossHpCache[idx].maxHP=maxHP;
    }else{
        unsigned idx=(unsigned)((id^(id>>32))&255);
        mobHpCache[idx].id=id;
        mobHpCache[idx].maxHP=maxHP;
    }
    ReleaseSRWLockExclusive(&mobStateLock);
}
static float lookupMobMaxHP(uint64_t id,int isBoss){
    if(!id)return 0.0f;
    float v=0.0f;
    AcquireSRWLockShared(&mobStateLock);
    if(isBoss){
        unsigned idx=(unsigned)((id^(id>>32))&63);
        if(bossHpCache[idx].id==id)v=bossHpCache[idx].maxHP;
    }else{
        unsigned idx=(unsigned)((id^(id>>32))&255);
        if(mobHpCache[idx].id==id)v=mobHpCache[idx].maxHP;
    }
    ReleaseSRWLockShared(&mobStateLock);
    return v;
}
static int isBossEnraged(uint64_t id){
    if(!id || !mCfg.enableBossEnrage)return 0;
    int found=0;
    AcquireSRWLockShared(&mobStateLock);
    for(int i=0;i<32;i++)if(enragedBossIds[i]==id){found=1;break;}
    ReleaseSRWLockShared(&mobStateLock);
    return found;
}
static int markBossEnraged(uint64_t id){
    if(!id || !mCfg.enableBossEnrage)return 0;
    int added=0;
    AcquireSRWLockExclusive(&mobStateLock);
    int exists=0;
    for(int i=0;i<32;i++)if(enragedBossIds[i]==id){exists=1;break;}
    if(!exists){
        enragedBossIds[enragedBossCursor&31]=id;
        enragedBossCursor++;
        added=1;
    }
    ReleaseSRWLockExclusive(&mobStateLock);
    return added;
}
static void clearBossEnraged(uint64_t id){
    if(!id)return;
    AcquireSRWLockExclusive(&mobStateLock);
    for(int i=0;i<32;i++)if(enragedBossIds[i]==id)enragedBossIds[i]=0;
    ReleaseSRWLockExclusive(&mobStateLock);
}

static void clampMonsterStatInPlace(float *value,int statIdx){
    if(!value)return;
    float v=*value;
    if(!(v > -1e30f && v < 1e30f)){ // NaN or Inf
        *value=(statIdx==0)?1.0f:0.0f;
        return;
    }
    if(statIdx==0){
        if(v>10000000.0f)*value=10000000.0f; // Safely far below INT32_MAX (avoids -2147483648 HP UI overflow)
    }else if(statIdx==5){
        if(v>0.95f)*value=0.95f;
    }else if(statIdx==6){
        if(v>10.0f)*value=10.0f;
    }else{
        if(v>1000000.0f)*value=1000000.0f;
    }
}

// Apply Zone Ring + Boss/Enrage + Monster Tier/Affix bonuses inside bonus() callback
// statIdx: 0=HP, 1=Attack, 2=Spell, 3=Armor, 4=Resist, 5=Crit, 6=Haste, 7=Regen, 8=ManaGen
static void applyMonsterStatBonus(const BYTE *c,float *value,int statIdx,unsigned ring){
    if(!c || c[0x60]!=HOSTILE || !value)return;
    clampMonsterStatInPlace(value,statIdx);
    MobInfo mi=classifyMonster(c,ring);

    // 0. Global Difficulty Scaling (applies to ALL hostile mobs & bosses including Ring 0)
    if(mCfg.difficulty>DIFF_NORMAL){
        unsigned d=mCfg.difficulty;
        if(statIdx==0)*value*=difficultyHpPct(d)*0.01f;
        else if(statIdx==1||statIdx==2)*value*=difficultyAtkPct(d)*0.01f;
        else if(statIdx==3||statIdx==4)*value*=difficultyArmPct(d)*0.01f;
        else if(statIdx==6)*value*=difficultyHastePct(d)*0.01f;
        else if(statIdx==5){
            float add=difficultyCritAddPct(d)*0.01f;
            if(add>0 && *value<0.90f)*value=min(0.90f,*value+add);
        }
    }

    // 1. Zone Danger Ring scaling (fixed per zone, never scales with player level!)
    if(mCfg.enableZones && ring>0){
        if(statIdx==0)*value*=1.0f+zoneHpPct(ring)*0.01f;
        else if(statIdx==1||statIdx==2)*value*=1.0f+zoneAtkPct(ring)*0.01f;
        else if(statIdx==3||statIdx==4)*value*=1.0f+zoneArmPct(ring)*0.01f;
        else if(statIdx==6)*value*=1.0f+zoneHastePct(ring)*0.01f;
        else if(statIdx==5){
            float add=zoneCritPct(ring)*0.01f;
            if(add>0 && *value<0.85f)*value=min(0.85f,*value+add);
        }
    }

    // 2. Boss Base HP + Enrage Phase 2 (<40% HP)
    if(mi.isBoss){
        if(statIdx==0 && mCfg.bossBaseHpPct)*value*=1.0f+mCfg.bossBaseHpPct*0.01f;
        if(isBossEnraged(mi.id)){
            if(statIdx==1||statIdx==2)*value*=1.0f+mCfg.bossEnrageAtkPct*0.01f;
            else if(statIdx==6)*value*=1.0f+mCfg.bossEnrageHastePct*0.01f;
            else if(statIdx==5 && *value<0.90f)*value=min(0.90f,*value+mCfg.bossEnrageCritPct*0.01f);
        }
        clampMonsterStatInPlace(value,statIdx);
        if(statIdx==0)cacheMobMaxHP(mi.id,*value,1);
        return;
    }

    // 3. Monster Tiers & 4 Champion Affixes
    if(mi.tier==MOB_ELITE){
        if(statIdx==0)*value*=1.0f+mCfg.eliteHpPct*0.01f;
        else if(statIdx==1||statIdx==2)*value*=1.0f+mCfg.eliteAtkPct*0.01f;
        else if(statIdx==3||statIdx==4)*value*=1.0f+mCfg.eliteArmPct*0.01f;
    }else if(mi.tier==MOB_CHAMPION){
        if(mi.affix==AFFIX_ARMORED){
            if(statIdx==0)*value*=1.0f+mCfg.affixArmoredHpPct*0.01f;
            else if(statIdx==3||statIdx==4)*value*=1.0f+mCfg.affixArmoredArmPct*0.01f;
        }else if(mi.affix==AFFIX_FRENZIED){
            if(statIdx==1||statIdx==2)*value*=1.0f+mCfg.affixFrenziedAtkPct*0.01f;
            else if(statIdx==6)*value*=1.0f+mCfg.affixFrenziedHastePct*0.01f;
            else if(statIdx==5 && *value<0.85f)*value=min(0.85f,*value+mCfg.affixFrenziedCritPct*0.01f);
        }else if(mi.affix==AFFIX_REGEN){
            if(statIdx==0){
                *value*=1.0f+mCfg.affixRegenHpPct*0.01f;
                clampMonsterStatInPlace(value,statIdx);
                cacheMobMaxHP(mi.id,*value,0);
            }
        }else if(mi.affix==AFFIX_ARCANE){
            if(statIdx==2)*value*=1.0f+mCfg.affixArcaneSpellPct*0.01f;
            else if(statIdx==8)*value*=1.0f+mCfg.affixArcaneManaPct*0.01f;
            else if(statIdx==4)*value*=1.0f+mCfg.affixArcaneResPct*0.01f;
        }
    }else if(mi.tier==MOB_MYTHIC){
        if(statIdx==0)*value*=1.0f+mCfg.mythicHpPct*0.01f;
        else if(statIdx==1||statIdx==2)*value*=1.0f+mCfg.mythicAtkPct*0.01f;
        else if(statIdx==3||statIdx==4)*value*=1.0f+mCfg.mythicArmPct*0.01f;
        else if(statIdx==6)*value*=1.0f+mCfg.mythicHastePct*0.01f;
        else if(statIdx==5 && *value<0.90f)*value=min(0.90f,*value+mCfg.mythicCritPct*0.01f);
    }
    clampMonsterStatInPlace(value,statIdx);
}
