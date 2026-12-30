#pragma once
// Game::PlaySoundEffect(sound_hit_arrow_critical, LongVector3&). Copy only
// the position; the callback can arrive off the update thread.
typedef struct { uint64_t time; int64_t xyz[3]; } ArrowCue;
static SRWLOCK arrowLock=SRWLOCK_INIT;
static ArrowCue arrowCue;
static void hitArrowCue(const void *pos,uint64_t now){
    if(!pos)return;
    AcquireSRWLockExclusive(&arrowLock);
    arrowCue.time=now;memcpy(arrowCue.xyz,pos,24);
    ReleaseSRWLockExclusive(&arrowLock);
}
static int hitArrowMatch(const BYTE *c,uint64_t now){
    int match=0;
    AcquireSRWLockExclusive(&arrowLock);
    if(arrowCue.time && now-arrowCue.time<=150){
        double d=0;
        for(int i=0;i<3;i++){
            double a=((double)*(const int64_t*)(c+16+i*8)-arrowCue.xyz[i])/65536.;
            d+=a*a;
        }
        if(d<=9.){arrowCue.time=0;match=1;}
    }
    ReleaseSRWLockExclusive(&arrowLock);
    return match;
}
typedef struct {uint64_t id;float hp;unsigned frame;} HitSample;
static struct { HitSample slots[256];unsigned frame;uint64_t last,procAt; } hits43;
static volatile LONG guaranteedCritAt;
static void hitReset(void){
    memset(&hits43,0,sizeof hits43);
    InterlockedExchange(&guaranteedCritAt,0);
    AcquireSRWLockExclusive(&arrowLock);arrowCue.time=0;ReleaseSRWLockExclusive(&arrowLock);
}
// Projectile::Puddle / FireTrailPuddle. Use the game's allocator and list
// just like skillSpawnBurst; never grant the victim AuraInstantFire (fast cast).
static int hitFireTrail(NovaList *list,const BYTE *p,const BYTE *target,float damage,NovaAlloc alloc){
    if(!alloc || !list || !p || !target || !(damage>0) || !isfinite(damage))return 0;
    NovaNode *head=list->head;
    if(!head || list->count>=1024 || !head->prev || !head->next ||
       head->prev->next!=head || head->next->prev!=head ||
       (list->count==0)!=(head->next==head) || (list->count==0)!=(head->prev==head))return 0;
    NovaShot shot={0};
    memcpy(&shot.owner,p+8,8);
    if(shot.owner==UINT64_MAX)return 0;
    memcpy(shot.pos,target+0x10,sizeof shot.pos);
    memcpy(shot.target,shot.pos,sizeof shot.pos);
    shot.type=6;shot.subtype=5;shot.ttl=350;
    shot.field38=shot.field3c=shot.field40=shot.field60=shot.field64=shot.field78=1;
    shot.scalar=1;shot.visual=shot.size=1.2f;shot.damage=damage;
    NovaNode *n=alloc(sizeof *n);
    if(!n)return 0;
    n->shot=shot;n->next=head;n->prev=head->prev;
    n->prev->next=n;head->prev=n;list->count++;
    return 1;
}
static unsigned hitSpirit(BYTE *world,BYTE *p,BYTE *target,const SpiritSummary *sp,float maxHP,float damage,uint64_t now){
    if(!sp->total || !target || !( *(float*)(target+0x180)>0 ) ||
       (hits43.procAt && now-hits43.procAt<450))return 0;
    hits43.procAt=now;
    unsigned mask=spiritTriggerProcs(p,target,sp,maxHP,0,NULL);
    if(sp->fire && g_isGameExe && g_gameBase &&
       hitFireTrail((NovaList*)(world+0x60),p,target,damage*min(.35f,.025f*sp->fire),
                    (NovaAlloc)(g_gameBase+0x392BAC)))mask|=1;
    floatSpirit(target,mask);
    return mask;
}
static void hitObserve(State *s,BYTE *world,BYTE *p,uint64_t now){
    if(retouch || g_wgMpClientBypass || !world || !p || !(*(float*)(p+0x180)>0))return;
    if(!floatingText && !s->spiritTotal){hits43.last=0;return;}
    CreatureList *list=(CreatureList*)(world+0x40);
    unsigned frame=++hits43.frame;
    if(!list->head || !list->size || list->size>8192)return;
    unsigned combo=*(unsigned*)(p+0x70);
    int edge=combo>s->combo && combo-s->combo==1 && now-hits43.last<=200;
    hits43.last=now;
    BYTE *victim=NULL;
    unsigned changed=0;
    float diff=0;
    CreatureListNode *node=list->head->next;
    for(size_t n=0;n<list->size && n<1024 && node && node!=list->head;n++,node=node->next){
        BYTE *c=node->val;
        if(!c || c==p || c[0x60]!=HOSTILE)continue;
        if(fabs((double)*(int64_t*)(c+16)-*(int64_t*)(p+16))>80.*65536 ||
           fabs((double)*(int64_t*)(c+24)-*(int64_t*)(p+24))>80.*65536)continue;
        uint64_t id=*(uint64_t*)(c+8);
        float hp=*(float*)(c+0x180);
        if(!id || id==UINT64_MAX || !isfinite(hp))continue;
        HitSample *slot=&hits43.slots[(id^(id>>32))%256];
        if(edge && slot->id==id && slot->frame+1==frame && slot->hp>0 && slot->hp>hp){
            changed++;victim=c;diff=slot->hp-max(0.f,hp);
        }
        *slot=(HitSample){id,hp,frame};
    }
    if(changed!=1 || !(diff>0 && diff<1e9f))return;
    int arrow=hitArrowMatch(victim,now);
    DWORD guaranteed=(DWORD)InterlockedExchange(&guaranteedCritAt,0);
    if(!(sneak.player==p && sneakReady(now))){
        int crit=arrow || (guaranteed && (DWORD)now-guaranteed<=120);
        if(crit)floatCrit(victim,L"คริ ~%u",(unsigned)ceilf(diff));
        else floatNumber(victim,RGB(232,241,255),L"~%u",(unsigned)ceilf(diff));
    }
    SpiritSummary sp={s->spiritTotal,s->spiritFire,s->spiritIce,s->spiritWind,s->spiritUnholy};
    hitSpirit(world,p,victim,&sp,s->maxHP,diff,now);
}
