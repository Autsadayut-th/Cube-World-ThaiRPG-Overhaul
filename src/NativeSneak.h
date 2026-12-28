#pragma once
// No victim pointer survives a frame. Critical chance uses CWSDK's stat callback.
// Apply recoil only when one nearby hostile loses HP on the player's combo edge.
typedef struct {
    BYTE *player;
    uint64_t id,last,readyUntil;
    float base,written,charge;
    int ownsValue,ownsBit,spent,count;
    char world[64];
    struct {uint64_t id;float hp;} seen[12];
} SneakState;
static SneakState sneak;
static void sneakReset(BYTE *p){
    if(p && p==sneak.player && *(uint64_t*)(p+8)==sneak.id){
        if(sneak.ownsBit)*(uint16_t*)(p+0x128)&=~0x0400u;
        if(sneak.ownsValue && *(float*)(p+0x18C)==sneak.written)
            *(float*)(p+0x18C)=sneak.base;
    }
    memset(&sneak,0,sizeof sneak);
}
static int sneakReady(uint64_t now){
    return sneak.charge>=1.f && now<=sneak.readyUntil;
}
static int ambushFront(BYTE *p,BYTE *c,float *nx,float *ny){
    double x=((double)*(int64_t*)(c+0x10)-*(int64_t*)(p+0x10))/65536.;
    double y=((double)*(int64_t*)(c+0x18)-*(int64_t*)(p+0x18))/65536.;
    double z=((double)*(int64_t*)(c+0x20)-*(int64_t*)(p+0x20))/65536.;
    double d=x*x+y*y;
    if(d<.01 || d>36. || fabs(z)>3.)return 0;
    *nx=(float)(x/sqrt(d));*ny=(float)(y/sqrt(d));
    float a=*(float*)(p+0x30)*.01745329252f;
    return -*nx*sinf(a)+*ny*cosf(a)>.35f;
}
static void ambushObserve(BYTE *world,BYTE *p,int hit){
    CreatureList *list=(CreatureList*)(world+0x40);
    if((uintptr_t)list->head<0x10000ULL || !list->size || list->size>8192){sneak.count=0;return;}
    CreatureListNode *it=list->head->next;
    int n=0,changes=0;
    BYTE *victim=NULL;
    float vx=0,vy=0,damage=0;
    for(size_t i=0;i<list->size && it && it!=list->head;i++,it=it->next){
        BYTE *c=it->val;
        if(!c || c==p || c[0x60]!=HOSTILE)continue;
        float x,y;
        if(!ambushFront(p,c,&x,&y))continue;
        float hp=*(float*)(c+0x180);
        uint64_t id=*(uint64_t*)(c+8);
        if(!id || !(hp>0))continue;
        if(hit){
            for(int j=0;j<sneak.count;j++)if(sneak.seen[j].id==id && hp<sneak.seen[j].hp){
                victim=c;vx=x;vy=y;damage=sneak.seen[j].hp-hp;changes++;break;
            }
        }else if(n<12){
            sneak.seen[n].id=id;sneak.seen[n++].hp=hp;
        }
    }
    sneak.count=n;
    if(changes!=1)return;
    if(damage>0 && damage<1e9f)floatNumber(victim,RGB(255,178,55),L"คริซุ่มโจมตี ~%u",(unsigned)ceilf(damage));
    float yaw=*(float*)(victim+0x30)*.01745329252f;
    int rear=-vx*sinf(yaw)+vy*cosf(yaw)>.5f;
    float *retreat=(float*)(victim+0x4C);
    if(isfinite(retreat[0]) && isfinite(retreat[1]) && fabsf(retreat[0])<5 && fabsf(retreat[1])<5){
        float force=rear?4.f:2.f;
        retreat[0]+=vx*force;retreat[1]+=vy*force;
    }
    queueChat(rear?L"[ลอบโจมตี] ซุ่มโจมตีจากด้านหลัง":L"[ลอบโจมตี] ซุ่มโจมตี",1,.8f,.4f);
}
static void sneakTick(State *s,BYTE *world,BYTE *p,uint64_t now,int held,int blocked){
    if(!p || !world || retouch || g_wgMpClientBypass || blocked || !(*(float*)(p+0x180)>0)){
        sneakReset(p);return;
    }
    uint64_t id=*(uint64_t*)(p+8);
    if(p!=sneak.player || id!=sneak.id || strcmp(sneak.world,g_activeWorldId)){
        sneakReset(p);sneak.player=p;sneak.id=id;
        memcpy(sneak.world,g_activeWorldId,sizeof sneak.world);
        sneak.last=now;
    }
    uint16_t *flags=(uint16_t*)(p+0x128);
    if(sneak.ownsBit && !held){*flags&=~0x0400u;sneak.ownsBit=0;}
    if(held && !(*flags&0x0400u)){*flags|=0x0400u;sneak.ownsBit=1;}
    int crouched=(*flags&0x0400u)!=0;
    unsigned delta=(unsigned)min(now-sneak.last,200ULL);
    sneak.last=now;
    if(*(unsigned*)(p+0x70)>s->combo){
        if(sneakReady(now))ambushObserve(world,p,1);
        sneakReset(p);sneak.spent=crouched;sneak.player=p;sneak.id=id;sneak.last=now;
        memcpy(sneak.world,g_activeWorldId,sizeof sneak.world);
        return;
    }
    if(!crouched && !sneakReady(now)){sneakReset(p);return;}
    if(sneak.spent)return;
    if(crouched){
        sneak.charge=fminf(1.f,sneak.charge+delta/(s->cls==CLS_ROGUE?1500.f:3000.f));
        sneak.readyUntil=now+650;
        float *v=(float*)(p+0x18C);
        if(*v>=0 && *v<=1 && *v<sneak.charge){
            if(!sneak.ownsValue || *v!=sneak.written)sneak.base=*v;
            *v=sneak.written=sneak.charge;sneak.ownsValue=1;
        }
    }
    if(sneakReady(now))ambushObserve(world,p,0);
}
