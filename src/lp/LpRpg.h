#pragma once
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

// Active Class Ultimate Skill (unlocked at Level 10, 8s..12s duration, 45s..25s cooldown)
static const wchar_t *activeSkillName(unsigned cls){
    switch(cls){
        case CLS_WARRIOR: return L"โทสะไททัน";
        case CLS_RANGER:  return L"พายุสายลม";
        case CLS_MAGE:    return L"กระแสอาร์เคน";
        case CLS_ROGUE:   return L"เงาสังหาร";
        default:          return L"ปลุกพลัง";
    }
}
static const wchar_t *activeSpecSkillName(unsigned cls,unsigned spec){
    unsigned s=spec?1u:0u;
    switch(cls){
        case CLS_WARRIOR: return s?L"เกราะเทพการ์เดียน":L"โทสะเบอร์เซิร์ก";
        case CLS_RANGER:  return s?L"พายุสเกาท์":L"ศรปลิดวิญญาณ";
        case CLS_MAGE:    return s?L"ธาราอมตะ":L"เพลิงอาร์เคน";
        case CLS_ROGUE:   return s?L"นินจาไร้เงา":L"เงาสังหาร";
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
#include "ForgeBalance.h"
#include "Temper.h"
#include "Pillar4.h"
static void weaponKey(wchar_t *out,const BYTE *it){
    // Exclude region coordinates, which change during travel.
    swprintf(out,48,L"blade_%02X%02X_%08X_%08X_%02X%02X",
        it[0],it[1],*(const unsigned*)(it+4),*(const unsigned*)(it+8),it[20],it[21]);
}
static void readHand(State *s,BYTE *p,int slot){
    ForgeItemInfo *f=&s->forge[slot];
    BYTE *it=p+0x278+(slot+1)*0xA0;
    if(!it[0] || it[20]>6){*f=(ForgeItemInfo){0};return;}
    wchar_t k[48];weaponKey(k,it);
    unsigned spN=it[ITEM_OFF_NUM_SPIRITS]<=SPIRIT_MAX_CUBES?(unsigned)it[ITEM_OFF_NUM_SPIRITS]:SPIRIT_MAX_CUBES;
    if(!wcscmp(k,f->weaponKey)){f->spiritCount=spN;return;}
    *f=(ForgeItemInfo){0};
    wcscpy(f->weaponKey,k);
    unsigned code=GetPrivateProfileIntW(s->key,k,0,file);
    f->present=1;f->rarity=it[20];f->isPlus=itemIsPlus(it[20],*(unsigned*)(it+8));
    f->rank=code%16<=10?code%16:0;
    f->cracked=code>=16 && f->rank>=6 && f->rank<10;
    f->cost=temperPrice(f->rank,f->rarity,f->cracked);
    f->spiritCount=spN;
}
static int storeCount(State *s,const wchar_t *key,unsigned n){
    wchar_t val[24];swprintf(val,24,L"%u",n);
    return s->key[0] && WritePrivateProfileStringW(s->key,key,val,file);
}
static void bossStone(State *s,int boss){
    unsigned roll;
    if(!boss || rand_s(&roll) || roll%100>=30)return;
    if(storeCount(s,L"GuardStones",s->stones+1)){
        report("boss stone total",++s->stones);
        queueChat(L"[บอส] ได้หินป้องกัน 1 ก้อน • ใช้ที่โรงตีเหล็ก [U]",.4f,1.f,.9f);
    }
}
static const unsigned forgeStepCosts[13]={150,350,600,1000,1600,2500,3800,5500,8000,12000,18000,26000,36000};
static const wchar_t *rarityNames[7]={L"ทั่วไป",L"หายาก",L"ยอดเยี่ยม",L"ตำนาน",L"ศักดิ์สิทธิ์",L"สีแดง",L"สีรุ้ง"};
static const COLORREF rarityColors[7]={
    RGB(232,238,244),RGB(112,240,128),RGB(96,196,255),RGB(204,132,255),RGB(255,214,74),RGB(232,64,64),RGB(255,120,220)
};

static void refreshForgeSnapshot(State *s,BYTE *p){
    for(int j=0;j<FORGE_SLOTS;j++)if(!forgeHand(j))s->forge[j]=(ForgeItemInfo){0};
    if(!p)return;
    __try {
        for(int i=0;i<FORGE_SLOTS;i++){
            if(forgeHand(i)){readHand(s,p,i);continue;}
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
            s->forge[i].cost=forgeChance(i,step)?forgeStepCosts[step]:0;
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
    s->stones=GetPrivateProfileIntW(s->key,L"GuardStones",0,file);
    memset(&s->stats,0,sizeof s->stats);
    wchar_t buf[128]={0};
    GetPrivateProfileStringW(s->key,L"stats",L"",buf,128,file);
    swscanf(buf,L"%u,%u,%u,%u,%u",
        &s->stats.kills,&s->stats.elites,&s->stats.bosses,&s->stats.maxCombo,&s->stats.upgrades);
}

static int temperWeapon(State *s,BYTE *p,int slot,int guard){
    ForgeItemInfo f=s->forge[slot];
    if(!f.present || f.rank>=10 || !s->key[0])return 0;
    if(guard && (!s->stones || f.rank<3 || f.cracked)){
        queueChat(L"คลิกขวาใช้ได้เมื่อมีหินและเสี่ยงลดขั้นเท่านั้น",1,.7f,.3f);return 0;
    }
    int *gold=(int*)(p+0xAAC);
    if(*gold<(int)f.cost){queueChat(L"ทองไม่พอ",1,.6f,.3f);return 0;}
    unsigned roll=0;
    if(!f.cracked && rand_s(&roll))return 0;
    int result=temperRoll(&f.rank,&f.cracked,roll%100,guard);
    unsigned fee=forgeFee(f.cost,result==UP || result==REPAIRED);
    int ok=result==GUARDED?storeCount(s,L"GuardStones",s->stones-1):
        storeCount(s,f.weaponKey,f.rank+16*f.cracked);
    if(!ok){queueChat(L"บันทึกไม่ได้ ยกเลิกการตี ไม่เสียทอง",1,.5f,.3f);return 0;}
    if(result==GUARDED)s->stones--;
    s->gold=(*gold-=(int)fee);
    for(int j=5;j<=6;j++)if(!wcscmp(s->forge[j].weaponKey,f.weaponKey)){
        s->forge[j].weaponKey[0]=0;readHand(s,p,j);
    }
    if(result==UP){s->stats.upgrades++;saveStats(s);}
    if(result==UP || result==REPAIRED)queueSound(SFX_UPGRADE);
    const wchar_t *labels[]={L"พลาด",L"สำเร็จ",L"ลดขั้น",L"แตกร้าว",L"หินป้องกันทำงาน -1",L"ซ่อมแล้ว"};
    wchar_t msg[150];
    swprintf(msg,150,L"[ช่าง] %ls %ls +%u (-%u ทอง)",forgeSlotNames[slot],labels[result],f.rank,fee);
    queueChat(msg,1,.8f,.4f);report("temper result",result);report("temper rank",f.rank);
    return 1;
}
static int executeForgeUpgrade(State *s,BYTE *p,int slotIdx,int guard){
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
    if(forgeHand(slotIdx))return temperWeapon(s,p,slotIdx,guard);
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
        if(!it[0] || *rarPtr<0 || rar!=fi.rarity || itemIsPlus(rar,*modPtr)!=fi.isPlus)return 0;
        forgeAdvance(rarPtr,modPtr);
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
    wchar_t rnBuf[16]={0};
    GetPrivateProfileStringW(s->key,L"skillRune",L"",rnBuf,16,file);
    unsigned rn=0;
    if(rnBuf[0] && swscanf(rnBuf,L"%u",&rn)==1 && rn<SKILL_RUNE_COUNT)s->skillRune=rn;
    else s->skillRune=SKILL_RUNE_BALANCED;
    loadQuests(s);
    loadStats(s);
    loadPillar4Ini(&s->p4,s->key,file);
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
#include "../Monsters.h"
#include "../WorldGen.h"
#include "../WorldSelect.h"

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
            swprintf(msg,220,L"[ThaiRPG] เลเวล %u! ปลดล็อกสกิลปลุกพลัง [%ls] แล้ว • ฟื้น HP/MP/Stamina เต็ม!",level,activeSkillName(s->cls));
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
    floatNumber(s->player,RGB(116,204,255),L"+%u EXP",amount);
    if(level>s->level)floatNumber(s->player,RGB(255,203,92),L"เลเวล %u!",level);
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
