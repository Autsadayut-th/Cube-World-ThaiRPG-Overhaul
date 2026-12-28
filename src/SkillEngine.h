#pragma once
#include <stddef.h>
#include <math.h>

// ============================================================
// Pillar 1: Skill Engine & 8-Spec Mastery (CWSDK 7.3)
// - [V] Signature Burst Skill (Lv.10+, 8 specs, projectile burst + spec effects)
// - [Z] Tactical Mobility / Utility Skill (Lv.5+, 8 specs, avoids vanilla [C] Crafting)
// - [X] Awakening Ultimate (Lv.10+, 8-spec enhanced in LpCombat.h)
// - 3 Skill Runes: Balanced (0), Tempest (+4 shots/+25% range), Overcharge (+28% power/-20% CD)
// - Keeps legacy novaDamage/novaBurst/castNova API 100% intact for TEST 41.
// ============================================================

typedef struct {
    uint64_t owner;
    int64_t pos[3],target[3];
    int field38,field3c,field40;
    float velocity[3],damage,size,visual,scalar;
    int field60;
    BYTE field64,pad65[3];
    int type;
    BYTE subtype,pad6d[3];
    float age;
    int ttl,field78,pad;
} NovaShot;
typedef struct NovaNode {struct NovaNode *next,*prev; NovaShot shot;} NovaNode;
typedef struct {NovaNode *head; size_t count;} NovaList;
typedef char NovaLayoutCheck[(sizeof(NovaShot)==128 && offsetof(NovaShot,type)==104 &&
    offsetof(NovaShot,velocity)==68 && sizeof(NovaNode)==144)?1:-1];

static volatile LONG pendingNova;
typedef void *(*NovaAlloc)(size_t);

enum {
    PROJ_ARROW     = 0,
    PROJ_BULLET    = 1,
    PROJ_SHURIKEN  = 2,
    PROJ_FIREBALL  = 4,
    PROJ_BOOMERANG = 5
};

enum {
    SCALE_SPELL    = 0,
    SCALE_ATTACK   = 1,
    SCALE_GUARDIAN = 2
};

enum {
    SKILL_MAX_SHOTS = 16
};

typedef struct {
    const wchar_t *name;
    const wchar_t *shortDesc;
    int projType;       // -1 = no projectiles
    int projCount;      // base radial or forward fan count
    int directional;    // 0 = 360 radial, 1 = forward fan
    float speed;
    float size;
    int ttlMs;
    int scaleMode;      // SCALE_SPELL / SCALE_ATTACK / SCALE_GUARDIAN
    float baseDmg;
    float lvScale;
    float statScale;
    float mpCost;       // 0..1 fraction of MP
    float stCost;       // 0..1 fraction of Stamina
    unsigned cdMs;
    int buffId;         // 0 = none
    int buffId2;        // 0 = none
    float buffMs;
    float healFrac;     // instant heal fraction of maxHP
    float mpGain;       // instant MP gain fraction
    float stGain;       // instant stamina gain fraction
    float dashSpeed;    // >0 forward dash, <0 backward leap
    float jumpVel;      // upward velocity impulse
    int setStealth;     // 1 = fill stealth to 1.0
    unsigned sfx;
    float fxR,fxG,fxB;
} SpecSkillDef;

static unsigned clampSkillRune(unsigned rune){
    return rune<SKILL_RUNE_COUNT?rune:SKILL_RUNE_BALANCED;
}
static const wchar_t *skillRuneName(unsigned rune){
    switch(clampSkillRune(rune)){
        case SKILL_RUNE_TEMPEST:    return L"พายุ";
        case SKILL_RUNE_OVERCHARGE: return L"อัดแน่น";
        default:                    return L"สมดุล";
    }
}
static const wchar_t *skillRuneShortDesc(unsigned rune){
    switch(clampSkillRune(rune)){
        case SKILL_RUNE_TEMPEST:    return L"+4 นัด (12 ทิศ) • ระยะ +25% • CD +15%";
        case SKILL_RUNE_OVERCHARGE: return L"แรง/ฮีล +28% • CD -20% • ใช้พลัง +10%";
        default:                    return L"มาตรฐาน 8 ทิศ • คูลดาวน์และค่าร่ายสมดุล";
    }
}
static const wchar_t *skillRuneBadge(unsigned rune){
    switch(clampSkillRune(rune)){
        case SKILL_RUNE_TEMPEST:    return L"12";
        case SKILL_RUNE_OVERCHARGE: return L"++";
        default:                    return NULL;
    }
}

// 8-Spec [V] Signature Burst definitions (index = (cls-1)*2 + spec)
static const SpecSkillDef *getVSkillDef(unsigned cls,unsigned spec){
    static const SpecSkillDef tbl[8]={
        // 0: Warrior Berserker
        {L"คลื่นปฐพี",L"คลื่นกระแทก 8 ทิศ + บัฟคลั่ง",PROJ_FIREBALL,8,0,16.f,1.35f,450,
         SCALE_ATTACK,50.f,4.5f,3.2f,0.25f,0.f,7000,BUFF_WAR_FRENZY,0,3000.f,0.f,0.f,0.f,10.f,0.f,0,
         SFX_SLAM_GROUND,1.0f,0.38f,0.12f},
        // 1: Warrior Guardian
        {L"คลื่นโล่พิทักษ์",L"คลื่นโล่ 8 ทิศ + เกราะ + ฮีล 12%",PROJ_BULLET,8,0,15.f,1.25f,480,
         SCALE_GUARDIAN,45.f,4.0f,2.6f,0.25f,0.f,8000,BUFF_BULWARK,0,4000.f,0.12f,0.f,0.f,0.f,0.f,0,
         SFX_SHIELD_SLAM,0.32f,0.68f,1.0f},
        // 2: Ranger Sniper
        {L"ฝนธนูสังหาร",L"ศรเจาะเกราะ 8 ทิศ ระยะไกล",PROJ_ARROW,8,0,28.f,1.0f,950,
         SCALE_ATTACK,48.f,4.5f,3.4f,0.25f,0.f,7000,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0,
         SFX_SALVO,0.25f,0.95f,0.48f},
        // 3: Ranger Scout
        {L"พายุศรวายุ",L"ศรวายุ 8 ทิศ + เร่งความเร็ว",PROJ_BOOMERANG,8,0,26.f,1.0f,850,
         SCALE_ATTACK,42.f,4.2f,3.0f,0.25f,0.f,6000,BUFF_SWIFTNESS,0,3500.f,0.f,0.f,0.20f,0.f,0.f,0,
         SFX_SWIRL,0.20f,0.90f,0.82f},
        // 4: Mage Fire (exact Fire Nova v3.9 base numbers!)
        {L"โนวาอัคคี",L"ลูกไฟ 8 ทิศ สเกลพลังเวท",PROJ_FIREBALL,8,0,20.f,1.0f,900,
         SCALE_SPELL,45.f,4.5f,3.5f,0.25f,0.f,8000,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0,
         SFX_MAGE_ACTIVE,1.0f,0.29f,0.035f},
        // 5: Mage Water
        {L"คลื่นวารี",L"คลื่นน้ำ 8 ทิศ + ฮีล 18% + ฟื้นฟู",PROJ_BULLET,8,0,21.f,1.1f,850,
         SCALE_SPELL,40.f,4.0f,3.1f,0.25f,0.f,8000,BUFF_REGENERATION,0,4000.f,0.18f,0.f,0.f,0.f,0.f,0,
         SFX_WATER_SPLASH,0.24f,0.78f,1.0f},
        // 6: Rogue Assassin
        {L"ดาวกระจายพิษ",L"ดาวกระจาย 8 ทิศ + พรางตัวสั้น",PROJ_SHURIKEN,8,0,25.f,1.0f,750,
         SCALE_ATTACK,46.f,4.4f,3.4f,0.25f,0.f,6000,BUFF_CAMOUFLAGE,0,2500.f,0.f,0.f,0.f,0.f,0.f,0,
         SFX_SWIRL,0.94f,0.22f,0.46f},
        // 7: Rogue Ninja
        {L"วงแหวนเงา",L"ดาวกระจาย 8 ทิศ + หลบหลีก + ความอึด",PROJ_SHURIKEN,8,0,24.f,1.0f,800,
         SCALE_ATTACK,42.f,4.2f,3.1f,0.25f,0.f,6000,BUFF_DODGE,0,3000.f,0.f,0.f,0.25f,0.f,0.f,0,
         SFX_SWIRL,0.58f,0.34f,1.0f}
    };
    unsigned c=(cls>=CLS_WARRIOR && cls<=CLS_ROGUE)?(cls-1u):2u;
    unsigned s=spec?1u:0u;
    return &tbl[c*2u+s];
}

// 8-Spec [Z] Tactical Utility / Mobility definitions (Lv.5+)
static const SpecSkillDef *getZSkillDef(unsigned cls,unsigned spec){
    static const SpecSkillDef tbl[8]={
        // 0: Warrior Berserker
        {L"พุ่งคลั่ง",L"พุ่งทะลวง + ออร่าเพลิง + สะเก็ด 4 ทิศ",PROJ_FIREBALL,4,0,15.f,1.1f,350,
         SCALE_ATTACK,32.f,3.0f,2.2f,0.f,0.20f,12000,BUFF_FLAME_RUSH,0,4000.f,0.f,0.f,0.f,26.f,0.f,0,
         SFX_SLAM_GROUND,1.0f,0.42f,0.16f},
        // 1: Warrior Guardian
        {L"ปราการเหล็ก",L"เกราะเหล็ก + ฟื้นฟู 6 วิ + ฮีล 20%",-1,0,0,0.f,1.f,0,
         SCALE_GUARDIAN,0.f,0.f,0.f,0.20f,0.f,15000,BUFF_BULWARK,BUFF_REGENERATION,6000.f,0.20f,0.f,0.f,0.f,0.f,0,
         SFX_SHIELD_SLAM,0.38f,0.76f,1.0f},
        // 2: Ranger Sniper
        {L"ถอยยิงปลิดชีพ",L"ดีดตัวถอย + ยิงฉับพลัน + ศรหน้า 3 นัด",PROJ_ARROW,3,1,30.f,1.0f,850,
         SCALE_ATTACK,38.f,3.5f,2.6f,0.f,0.20f,12000,BUFF_INSTANT_SHOOT,0,4000.f,0.f,0.f,0.f,-20.f,6.5f,0,
         SFX_SALVO,0.34f,0.96f,0.52f},
        // 3: Ranger Scout
        {L"ย่างก้าววายุ",L"พุ่งลมกรด + เร็ว 5 วิ + ความอึด 50%",-1,0,0,0.f,1.f,0,
         SCALE_ATTACK,0.f,0.f,0.f,0.15f,0.f,11000,BUFF_SWIFTNESS,0,5000.f,0.f,0.f,0.50f,26.f,0.f,0,
         SFX_SWIRL,0.24f,0.94f,0.84f},
        // 4: Mage Fire
        {L"วาร์ปเพลิง",L"พุ่งเพลิง + ร่ายไฟฉับพลัน + ไฟ 4 ทิศ",PROJ_FIREBALL,4,0,18.f,1.0f,400,
         SCALE_SPELL,34.f,3.2f,2.5f,0.20f,0.f,12000,BUFF_INSTANT_FIRE,0,4000.f,0.f,0.f,0.f,24.f,0.f,0,
         SFX_FIREBALL,1.0f,0.44f,0.10f},
        // 5: Mage Water
        {L"เกราะธารา",L"เกราะมานา + ฟื้นฟู 6 วิ + ฮีล 25% + มานา 30%",-1,0,0,0.f,1.f,0,
         SCALE_SPELL,0.f,0.f,0.f,0.15f,0.f,14000,BUFF_MANA_SHIELD,BUFF_REGENERATION,6000.f,0.25f,0.30f,0.f,0.f,0.f,0,
         SFX_WATER_SPLASH,0.30f,0.82f,1.0f},
        // 6: Rogue Assassin
        {L"ม่านเงาสังหาร",L"พรางตัว 5 วิ + ซ่อนเร้นเต็ม + พุ่งเงา",-1,0,0,0.f,1.f,0,
         SCALE_ATTACK,0.f,0.f,0.f,0.f,0.20f,13000,BUFF_CAMOUFLAGE,0,5000.f,0.f,0.f,0.f,22.f,0.f,1,
         SFX_SWIRL,0.92f,0.26f,0.58f},
        // 7: Rogue Ninja
        {L"ร่างแยกเงา",L"ร่างแยก + หลบหลีก + ดาวกระจาย 4 ทิศ",PROJ_SHURIKEN,4,0,22.f,1.0f,450,
         SCALE_ATTACK,30.f,3.0f,2.3f,0.f,0.20f,12000,BUFF_SHADOW_CLONE,BUFF_DODGE,4500.f,0.f,0.f,0.40f,0.f,0.f,0,
         SFX_SWIRL,0.64f,0.42f,1.0f}
    };
    unsigned c=(cls>=CLS_WARRIOR && cls<=CLS_ROGUE)?(cls-1u):2u;
    unsigned s=spec?1u:0u;
    return &tbl[c*2u+s];
}

// Class Mastery steps (0..5, 1 step per 5 mastery ranks)
static unsigned skillMasterySteps(unsigned masteryRank){
    return min(masteryRank/5u,5u);
}

static unsigned skillEffectiveCooldownMs(unsigned baseCdMs,unsigned masteryRank,unsigned rune){
    unsigned steps=skillMasterySteps(masteryRank);
    // Mastery reduces cooldown by 5% per step (up to -25%)
    unsigned pct=100u-steps*5u;
    unsigned r=clampSkillRune(rune);
    if(r==SKILL_RUNE_TEMPEST)pct=(pct*115u+50u)/100u;
    else if(r==SKILL_RUNE_OVERCHARGE)pct=(pct*80u+50u)/100u;
    unsigned cd=(unsigned)(((uint64_t)baseCdMs*pct+50u)/100u);
    return cd<3000u?3000u:cd;
}

static float skillEffectiveResourceCost(float baseCost,unsigned rune){
    if(baseCost<=0.f)return 0.f;
    if(clampSkillRune(rune)==SKILL_RUNE_OVERCHARGE){
        float c=baseCost+0.10f;
        return c>0.60f?0.60f:c;
    }
    return baseCost;
}

static int skillEffectiveShotCount(const SpecSkillDef *def,unsigned rune){
    if(!def || def->projType<0 || def->projCount<=0)return 0;
    int cnt=def->projCount;
    if(clampSkillRune(rune)==SKILL_RUNE_TEMPEST){
        cnt += def->directional ? 2 : 4;
    }
    if(cnt>SKILL_MAX_SHOTS)cnt=SKILL_MAX_SHOTS;
    return cnt;
}

static float skillEffectiveDamage(const SpecSkillDef *def,const State *s){
    if(!def || def->projType<0)return 0.f;
    float lv=s->level>1000u?1000.f:(float)s->level;
    float stat=0.f;
    if(def->scaleMode==SCALE_SPELL){
        stat=(s->magic>0.f && s->magic<1000000.f)?s->magic:0.f;
    }else if(def->scaleMode==SCALE_GUARDIAN){
        float atk=(s->power>0.f && s->power<1000000.f)?s->power:0.f;
        float hp=(s->maxHP>0.f && s->maxHP<10000000.f)?s->maxHP:0.f;
        stat=atk+hp*0.08f;
    }else{
        stat=(s->power>0.f && s->power<1000000.f)?s->power:0.f;
    }
    float dmg=def->baseDmg+lv*def->lvScale+stat*def->statScale;
    unsigned steps=skillMasterySteps(s->skills[4]);
    if(steps)dmg*=1.0f+0.06f*(float)steps;
    if(clampSkillRune(s->skillRune)==SKILL_RUNE_OVERCHARGE)dmg*=1.28f;
    if(!(dmg>0.f) || dmg>500000.f)dmg=500000.f;
    return dmg;
}

static float skillEffectiveHealFrac(const SpecSkillDef *def,const State *s){
    if(!def || def->healFrac<=0.f)return 0.f;
    float h=def->healFrac;
    unsigned steps=skillMasterySteps(s->skills[4]);
    if(steps)h*=1.0f+0.05f*(float)steps;
    if(clampSkillRune(s->skillRune)==SKILL_RUNE_OVERCHARGE)h*=1.28f;
    return h>0.55f?0.55f:h;
}

static void skillForwardDir(const BYTE *p,int preferAccel,float *outX,float *outY){
    float dx=0.f,dy=1.f;
    if(preferAccel){
        const float *a=(const float*)(p+0x40);
        float len2=a[0]*a[0]+a[1]*a[1];
        if(len2>0.01f && len2<10000.f){
            float inv=1.f/sqrtf(len2);
            *outX=a[0]*inv; *outY=a[1]*inv;
            return;
        }
    }
    float yaw=*(const float*)(p+0x30);
    if(yaw>=-36000.f && yaw<=36000.f){
        float rad=yaw*0.01745329252f;
        dx=-sinf(rad);
        dy=cosf(rad);
    }
    *outX=dx; *outY=dy;
}

// Generalized projectile burst spawner (radial 360 or forward cone fan, up to SKILL_MAX_SHOTS)
static int skillSpawnBurst(NovaList *list,BYTE *p,int projType,int count,int directional,
                           float speed,float size,int ttlMs,float damage,NovaAlloc alloc){
    if(!list || !p || !alloc || projType<0 || count<=0 || count>SKILL_MAX_SHOTS)return 0;
    NovaNode *head=list->head;
    if(!head || list->count>1024 || !head->prev || !head->next ||
       head->prev->next!=head || head->next->prev!=head ||
       (list->count==0)!=(head->next==head) || (list->count==0)!=(head->prev==head))return 0;
    NovaShot base={0};
    memcpy(&base.owner,p+8,8);
    if(base.owner==UINT64_MAX)return 0;
    memcpy(base.pos,p+0x10,24);
    for(int k=0;k<3;k++)if(base.pos[k]>INT64_MAX-2000000 || base.pos[k]<INT64_MIN+2000000)return 0;
    base.pos[2]+=65536;
    base.field38=base.field3c=base.field40=base.field60=base.field64=base.field78=1;
    base.size=size>0.f?size:1.f;
    base.visual=base.size;
    base.scalar=1.f;
    base.type=projType;
    base.ttl=ttlMs>0?ttlMs:800;
    base.damage=damage;

    // Stage all nodes before linking so partial allocation never leaks or corrupts the list.
    static NovaNode *spare[SKILL_MAX_SHOTS];
    for(int i=0;i<count;i++){
        if(!spare[i])spare[i]=(NovaNode*)alloc(sizeof(NovaNode));
        if(!spare[i])return 0;
    }

    float baseAngle=0.f;
    if(directional){
        float fx=0.f,fy=1.f;
        skillForwardDir(p,0,&fx,&fy);
        baseAngle=atan2f(fy,fx);
    }
    const float twoPi=6.283185307f;
    const float fanSpread=0.22f; // ~12.6 deg per arrow step
    for(int i=0;i<count;i++){
        float ang=0.f;
        if(directional){
            float offset=(float)i - 0.5f*(float)(count-1);
            ang=baseAngle + offset*fanSpread;
        }else{
            ang=twoPi*(float)i/(float)count;
        }
        float dirX=cosf(ang), dirY=sinf(ang);
        if(fabsf(dirX)<1e-5f)dirX=0.f;
        if(fabsf(dirY)<1e-5f)dirY=0.f;
        NovaNode *n=spare[i];
        n->shot=base;
        memcpy(n->shot.target,base.pos,24);
        n->shot.velocity[0]=dirX*speed;
        n->shot.velocity[1]=dirY*speed;
        n->shot.pos[0]+=(int64_t)(dirX*32768.f);
        n->shot.pos[1]+=(int64_t)(dirY*32768.f);
        n->shot.target[0]+=(int64_t)(dirX*18.f*65536.f);
        n->shot.target[1]+=(int64_t)(dirY*18.f*65536.f);
        n->prev=i?spare[i-1]:head->prev;
        n->next=i<count-1?spare[i+1]:head;
    }
    head->prev->next=spare[0];
    head->prev=spare[count-1];
    list->count+=(size_t)count;
    for(int i=0;i<count;i++)spare[i]=NULL;
    return 1;
}

// ============================================================
// Legacy Fire Nova API (kept intact for TEST 41 regression coverage)
// ============================================================
static float novaDamage(unsigned level,float spellPower){
    float lv=level>1000u?1000.f:(float)level;
    float sp=(spellPower>0.f && spellPower<1000000.f)?spellPower:0.f;
    float dmg=45.f+lv*4.5f+sp*3.5f;
    if(!(dmg>0.f) || dmg>500000.f)dmg=500000.f;
    return dmg;
}
static int novaBurst(NovaList *list,BYTE *p,unsigned level,float spellPower,NovaAlloc alloc){
    return skillSpawnBurst(list,p,PROJ_FIREBALL,8,0,20.f,1.f,900,novaDamage(level,spellPower),alloc);
}
static void castNova(State *s,BYTE *world,BYTE *p,ULONGLONG now,NovaAlloc alloc){
    if(!world || !p || p!=s->player || retouch || !alloc || !(*(float*)(p+0x180)>0))return;
    float *mp=(float*)(p+0x188);
    const wchar_t *error=NULL;
    wchar_t wait[80];
    float dmg=novaDamage(s->level,s->magic);
    if(s->cls!=CLS_MAGE || s->level<10)error=L"Fire Nova สำหรับนักเวทเลเวล 10 ขึ้นไป";
    else if(now<s->novaReadyAt){
        swprintf(wait,80,L"Fire Nova รออีก %u วินาที",(unsigned)((s->novaReadyAt-now+999)/1000));
        error=wait;
    }else if(!(*mp>=.25f))error=L"Fire Nova ต้องใช้มานา 25%";
    else {
        int ok=0;
        __try {ok=novaBurst((NovaList*)(world+0x60),p,s->level,s->magic,alloc);}
        __except(EXCEPTION_EXECUTE_HANDLER){report("fire nova list error",1);}
        if(!ok)error=L"Fire Nova สร้างลูกไฟไม่ได้";
    }
    if(error){showSkillToast(s,error,2,1.f,.7f,.3f);return;}
    *mp-=.25f;
    s->novaReadyAt=now+8000;
    s->novaFxUntil=now+550;
    s->skillFxR=1.f; s->skillFxG=0.29f; s->skillFxB=0.035f;
    queueSound(SFX_MAGE_ACTIVE);
    showSkillToast(s,L"Fire Nova • ลูกไฟ 8 ทิศ • คูลดาวน์ 8 วินาที",1,1.f,.45f,.12f);
    report("fire nova projectiles",8);
    report("fire nova damage",(unsigned)(dmg+.5f));
}

// ============================================================
// Pillar 1 Unified Spec Skill Executor ([V] Slot 1 & [Z] Slot 2)
// ============================================================
static int executeSpecSkill(State *s,BYTE *world,BYTE *p,ULONGLONG now,NovaAlloc alloc,int isSlotZ){
    if(!s || !p || p!=s->player || retouch)return 0;
    float hpNow=0.f;
    __try { hpNow=*(float*)(p+0x180); } __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    if(!(hpNow>0.f))return 0;

    const SpecSkillDef *def=isSlotZ?getZSkillDef(s->cls,s->spec):getVSkillDef(s->cls,s->spec);
    const wchar_t *keyTag=modernTag(isSlotZ?0:1);
    unsigned unlockLv=isSlotZ?(unsigned)SKILL_Z_UNLOCK_LEVEL:(unsigned)ACTIVE_UNLOCK_LEVEL;
    ULONGLONG *readyAt=isSlotZ?&s->zReadyAt:&s->novaReadyAt;
    ULONGLONG *fxUntil=isSlotZ?&s->zFxUntil:&s->novaFxUntil;

    wchar_t msg[128];
    if(s->cls<CLS_WARRIOR || s->cls>CLS_ROGUE){
        swprintf(msg,128,L"%ls ยังไม่รองรับอาชีพนี้",keyTag);
        showSkillToast(s,msg,2,1.f,0.7f,0.3f);
        return 0;
    }
    if(s->level<unlockLv){
        swprintf(msg,128,L"%ls %ls ปลดล็อกที่เลเวล %u",keyTag,def->name,unlockLv);
        showSkillToast(s,msg,2,1.f,0.75f,0.35f);
        return 0;
    }
    if(now<*readyAt){
        unsigned rem=(unsigned)((*readyAt-now+999)/1000);
        swprintf(msg,128,L"%ls %ls รออีก %u วินาที",keyTag,def->name,rem);
        showSkillToast(s,msg,2,0.75f,0.85f,1.0f);
        return 0;
    }

    unsigned rune=clampSkillRune(s->skillRune);
    float mpCost=skillEffectiveResourceCost(def->mpCost,rune);
    float stCost=skillEffectiveResourceCost(def->stCost,rune);
    float *mpPtr=(float*)(p+0x188);
    float *stPtr=(float*)(p+0x9A0);
    float mpCur=0.f,stCur=0.f;
    __try { mpCur=*mpPtr; stCur=*stPtr; } __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
    if(mpCost>0.f && !(mpCur>=mpCost-0.0001f)){
        swprintf(msg,128,L"%ls %ls ต้องใช้มานา %u%%",keyTag,def->name,(unsigned)(mpCost*100.f+0.5f));
        showSkillToast(s,msg,2,0.55f,0.78f,1.0f);
        return 0;
    }
    if(stCost>0.f && !(stCur>=stCost-0.0001f)){
        swprintf(msg,128,L"%ls %ls ต้องใช้ความอึด %u%%",keyTag,def->name,(unsigned)(stCost*100.f+0.5f));
        showSkillToast(s,msg,2,0.95f,0.82f,0.38f);
        return 0;
    }

    int shots=skillEffectiveShotCount(def,rune);
    float dmg=skillEffectiveDamage(def,s);
    // v4.3.0.0 Phase 1: Spirit Cubes combat procs on [Z]/[X] skills
    // Calculate damage before allocation; never heal or buff a failed cast.
    if(shots>0 && s->spiritFire)dmg*=1.f+min(.35f,.025f*s->spiritFire);
    if(shots>0){
        if(!world || !alloc){
            swprintf(msg,128,L"%ls %ls ไม่พร้อมใช้งานตอนนี้",keyTag,def->name);
            showSkillToast(s,msg,3,1.f,0.45f,0.45f);
            return 0;
        }
        float speed=def->speed*(rune==SKILL_RUNE_OVERCHARGE?1.20f:1.0f);
        int ttl=(int)(def->ttlMs*(rune==SKILL_RUNE_TEMPEST?1.25f:1.0f));
        int ok=0;
        __try {
            ok=skillSpawnBurst((NovaList*)(world+0x60),p,def->projType,shots,def->directional,
                               speed,def->size,ttl,dmg,alloc);
        }__except(EXCEPTION_EXECUTE_HANDLER){report("skill burst list error",1);}
        if(!ok){
            swprintf(msg,128,L"%ls %ls สร้างสกิลไม่ได้",keyTag,def->name);
            showSkillToast(s,msg,3,1.f,0.45f,0.45f);
            return 0;
        }
    }

    if(s->spiritTotal){
        SpiritSummary cast={s->spiritTotal,0,0,s->spiritWind,s->spiritUnholy};
        unsigned mask=spiritTriggerProcs(p,NULL,&cast,s->maxHP,0,NULL);
        if(shots>0 && s->spiritFire)mask|=1;
        floatSpirit(p,mask);
    }
    // Consume resource & apply utility effects (heal / MP / stamina / dash / stealth / buffs)
    float healFrac=skillEffectiveHealFrac(def,s);
    float buffMs=def->buffMs*(rune==SKILL_RUNE_OVERCHARGE?1.20f:1.0f);
    __try {
        if(mpCost>0.f)*mpPtr=max(0.f,*mpPtr-mpCost);
        if(stCost>0.f)*stPtr=max(0.f,*stPtr-stCost);
        if(healFrac>0.f && s->maxHP>0.f){
            float *hpPtr=(float*)(p+0x180);
            if(*hpPtr>0.f)*hpPtr=min(s->maxHP,*hpPtr+s->maxHP*healFrac);
        }
        if(def->mpGain>0.f)*mpPtr=min(1.f,*mpPtr+def->mpGain);
        if(def->stGain>0.f)*stPtr=min(1.f,*stPtr+def->stGain);
        if(def->setStealth)*(float*)(p+0x18C)=1.0f;
        if(def->dashSpeed!=0.f || def->jumpVel!=0.f){
            float dx=0.f,dy=1.f;
            skillForwardDir(p,def->dashSpeed>0.f,&dx,&dy);
            float *v=(float*)(p+0x34);
            v[0]+=dx*def->dashSpeed;
            v[1]+=dy*def->dashSpeed;
            v[2]+=def->jumpVel;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    if(def->buffId>0 && buffMs>0.f)addNativeBuff(p,def->buffId,buffMs);
    if(def->buffId2>0 && buffMs>0.f)addNativeBuff(p,def->buffId2,buffMs);

    unsigned cdMs=skillEffectiveCooldownMs(def->cdMs,s->skills[4],rune);
    *readyAt=now+cdMs;
    *fxUntil=now+550;
    s->skillFxR=def->fxR; s->skillFxG=def->fxG; s->skillFxB=def->fxB;
    queueSound(def->sfx);

    if(shots>0){
        swprintf(msg,128,L"%ls %ls (%ls) • %d นัด • CD %u วิ",
                 keyTag,def->name,skillRuneName(rune),shots,(cdMs+500)/1000);
        report(isSlotZ?"skill Z projectiles":"skill V projectiles",(unsigned)shots);
        report(isSlotZ?"skill Z damage":"skill V damage",(unsigned)(dmg+0.5f));
    }else{
        swprintf(msg,128,L"%ls %ls (%ls) • CD %u วิ",
                 keyTag,def->name,skillRuneName(rune),(cdMs+500)/1000);
        report(isSlotZ?"skill Z cast":"skill V cast",s->cls*10u+(s->spec?1u:0u));
    }
    showSkillToast(s,msg,1,def->fxR,def->fxG,def->fxB);
    return 1;
}

static int castSignatureSkill(State *s,BYTE *world,BYTE *p,ULONGLONG now,NovaAlloc alloc){
    return executeSpecSkill(s,world,p,now,alloc,0);
}
static int castTacticalSkill(State *s,BYTE *world,BYTE *p,ULONGLONG now,NovaAlloc alloc){
    return executeSpecSkill(s,world,p,now,alloc,1);
}
