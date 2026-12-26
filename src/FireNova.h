#pragma once
#include <stddef.h>

// CWSDK 7.3 World::projectiles, release x64 MSVC list, cube::Projectile.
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
static float novaDamage(unsigned level,float spellPower){
    float lv=level>1000u?1000.f:(float)level;
    float sp=(spellPower>0.f && spellPower<1000000.f)?spellPower:0.f;
    float dmg=45.f+lv*4.5f+sp*3.5f;
    if(!(dmg>0.f) || dmg>500000.f)dmg=500000.f;
    return dmg;
}
static int novaBurst(NovaList *list,BYTE *p,unsigned level,float spellPower,NovaAlloc alloc){
    static const float dir[8][2]={
        {1,0},{.70710678f,.70710678f},{0,1},{-.70710678f,.70710678f},
        {-1,0},{-.70710678f,-.70710678f},{0,-1},{.70710678f,-.70710678f}
    };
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
    base.size=base.visual=base.scalar=1.f;
    base.type=4; // Fireball
    base.ttl=900;
    base.damage=novaDamage(level,spellPower);
    // Stage all nodes before linking. Keep any partial allocation for the next attempt.
    static NovaNode *spare[8];
    for(int i=0;i<8;i++){
        if(!spare[i])spare[i]=(NovaNode*)alloc(sizeof(NovaNode));
        if(!spare[i])return 0;
    }
    for(int i=0;i<8;i++){
        NovaNode *n=spare[i];
        n->shot=base;
        memcpy(n->shot.target,base.pos,24);
        for(int k=0;k<2;k++){
            n->shot.velocity[k]=dir[i][k]*20.f;
            n->shot.pos[k]+=(int64_t)(dir[i][k]*32768.f);
            n->shot.target[k]+=(int64_t)(dir[i][k]*18.f*65536.f);
        }
        n->prev=i?spare[i-1]:head->prev;
        n->next=i<7?spare[i+1]:head;
    }
    head->prev->next=spare[0];
    head->prev=spare[7];
    list->count+=8;
    memset(spare,0,sizeof spare);
    return 1;
}

static void castNova(State *s,BYTE *world,BYTE *p,ULONGLONG now,NovaAlloc alloc){
    if(!world || !p || p!=s->player || retouch || !alloc || !(*(float*)(p+0x180)>0))return;
    float *mp=(float*)(p+0x188);
    const wchar_t *error=NULL;
    wchar_t wait[80];
    float dmg=novaDamage(s->level,s->magic);
    if(s->cls!=CLS_MAGE || s->level<10)error=L"[V] Fire Nova สำหรับนักเวทเลเวล 10 ขึ้นไป";
    else if(now<s->novaReadyAt){
        swprintf(wait,80,L"[V] Fire Nova รออีก %u วินาที",(unsigned)((s->novaReadyAt-now+999)/1000));
        error=wait;
    }else if(!(*mp>=.25f))error=L"[V] Fire Nova ต้องใช้มานา 25%";
    else {
        int ok=0;
        __try {ok=novaBurst((NovaList*)(world+0x60),p,s->level,s->magic,alloc);}
        __except(EXCEPTION_EXECUTE_HANDLER){report("fire nova list error",1);}
        if(!ok)error=L"[V] Fire Nova สร้างลูกไฟไม่ได้";
    }
    if(error){showSkillToast(s,error,2,1.f,.7f,.3f);return;}
    *mp-=.25f;
    s->novaReadyAt=now+8000;
    s->novaFxUntil=now+550;
    queueSound(SFX_MAGE_ACTIVE);
    showSkillToast(s,L"[V] Fire Nova • ลูกไฟ 8 ทิศ • คูลดาวน์ 8 วินาที",1,1.f,.45f,.12f);
    report("fire nova projectiles",8);
    report("fire nova damage",(unsigned)(dmg+.5f));
}
