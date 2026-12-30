#pragma once
// Read the world on the update thread. Present receives projected quads only.
typedef struct {FloatQuad q[FX_CAP];unsigned count;uint64_t stamp;} MotionFrame;
static MotionFrame motionFrame;
typedef struct {
    unsigned combo,action,flip,bossAction,tracking;
    uint64_t slashAt,drawAt,bossId;
    float lastCast;
    int delay;
} MotionWatch;
static MotionWatch motionWatch;
static unsigned motionFlags=15;
typedef struct {float x,y,scale;} MotionPoint;
static int motionProject(const FloatCamera *cam,const int64_t *pos,double dx,double dy,double dz,MotionPoint *q){
    if(!cam->valid)return 0;
    double yaw=cam->yaw*.0174532925199433,pitch=cam->pitch*.0174532925199433;
    double x=((double)pos[0]-cam->eye[0])/65536.+dx,y=((double)pos[1]-cam->eye[1])/65536.+dy;
    double z=((double)pos[2]-cam->eye[2])/65536.+dz;
    double h=x*sin(yaw)-y*cos(yaw),depth=h*sin(pitch)+z*cos(pitch);
    if(!(depth>.25 && depth<128+cam->distance))return 0;
    q->scale=(float)(1./(depth*tan(floatFov*.00872664625997165)));
    q->x=(float)((-x*cos(yaw)-y*sin(yaw))*q->scale);
    q->y=(float)((h*cos(pitch)-z*sin(pitch))*q->scale);
    return fabsf(q->x)<5 && fabsf(q->y)<1.6f;
}
static void motionQuad(MotionFrame *f,unsigned kind,MotionPoint center,float side,float phase,
                       float ax,float ay,unsigned color,float strength){
    if(f->count>=FX_CAP || !(side>.004f && side<=1.6f) || !isfinite(ax)||!isfinite(ay))return;
    FloatQuad *q=f->q+f->count++;
    q->row=-1;q->x=center.x;q->y=center.y;q->side=side;q->fxMask=kind;
    q->fxAge=phase;q->axisX=ax;q->axisY=ay;q->tint=color;
    q->fxStrength=strength*(combatFxDetail==1?.52f:1.f);
}
static void motionLine(MotionFrame *f,unsigned kind,MotionPoint a,MotionPoint b,float phase,unsigned color){
    float x=b.x-a.x,y=b.y-a.y,len=sqrtf(x*x+y*y);
    if(!(len>.008f && len<1.f))return;
    MotionPoint mid={(a.x+b.x)*.5f,(a.y+b.y)*.5f,0};
    motionQuad(f,kind,mid,len*1.24f,phase,x/len,y/len,color,kind==FX_GLOW?.72f:.95f);
}
static unsigned motionColor(const BYTE *it){
    SpiritSummary s;spiritInspectItem(it,&s);
    unsigned n=max(max(s.fire,s.ice),max(s.wind,s.unholy));
    if(n)return n==s.fire?0xff6324:n==s.ice?0x52cdff:n==s.wind?0x4bffb5:0xca69ff;
    static const unsigned colors[]={0xaecde3,0x51ed9a,0x4cafff,0xc575ff,0xffc748,0xff4456,0x65fff6};
    return colors[it[20]<=6?it[20]:0];
}
static void motionHands(MotionFrame *f,const FloatCamera *cam,const BYTE *p,uint64_t now,int pressing){
    float yaw=*(const float*)(p+0x30);
    if(!isfinite(yaw)||fabsf(yaw)>36000)return;
    float r=yaw*.01745329252f,s=sinf(r),c=cosf(r);
    const int64_t *pos=(const int64_t*)(p+16);
    unsigned combo=*(const unsigned*)(p+0x70),action=p[0x68],blade=0;
    MotionWatch *w=&motionWatch;
    int comboStep=w->tracking && combo>w->combo && combo-w->combo==1;
    if(action || pressing || comboStep)w->drawAt=now;
    int weaponDrawn=action || pressing || (w->drawAt && now-w->drawAt<900);
    for(int slot=ITEM_SLOT_WEP_LEFT;slot<=ITEM_SLOT_WEP_RIGHT;slot++){
        const BYTE *it=p+0x278+slot*0xa0;
        if(it[0]!=3)continue;
        int id=*(const int*)(it+4);
        if(id<0||id>255)continue;
        unsigned color=motionColor(it);
        if(id==0||id==5||id==15)blade=color;
        if(!(motionFlags&1) || !weaponDrawn)continue;
        // Project on actual right/left hand side (-side*c, -side*s) and forward (+s, -c) at hand height.
        float side=slot==ITEM_SLOT_WEP_LEFT?-.46f:.46f;
        MotionPoint a,b;
        if(motionProject(cam,pos,-side*c+.22f*s,-side*s-.22f*c,.58,&a) &&
           motionProject(cam,pos,-side*1.08f*c+.62f*s,-side*1.08f*s-.62f*c,1.16,&b))
            motionLine(f,FX_GLOW,a,b,(now%1600)/1600.f,color);
    }
    if(!blade)w->slashAt=0;
    else if((motionFlags&2) && ((action && action!=w->action && pressing) ||
        comboStep) && (!w->slashAt||now-w->slashAt>=195)){
        w->slashAt=now;w->flip^=1;
    }
    w->tracking=1;w->combo=combo;w->action=action;
    if(blade && (motionFlags&2) && w->slashAt && now-w->slashAt<235){
        MotionPoint center;
        if(motionProject(cam,pos,s*.85,-c*.85,.92,&center))
            motionQuad(f,FX_SLASH,center,fminf(.95f,center.scale*3.45f),
                (now-w->slashAt)/235.f,w->flip?1.f:-1.f,0,blade,1);
    }
}
static void motionArrows(MotionFrame *f,const FloatCamera *cam,const NovaList *list,uint64_t uid){
    if(!uid||uid==UINT64_MAX||!list->head||!list->count||list->count>8192)return;
    const NovaNode *node=list->head->next;
    unsigned left=combatFxDetail==1?4:12;
    for(size_t i=0;i<list->count&&i<256&&left&&node&&node!=list->head;i++,node=node->next){
        const NovaShot *a=&node->shot;
        if(a->type!=PROJ_ARROW || a->owner!=uid || !(a->age>=0) || (a->ttl>0&&a->age>=a->ttl))continue;
        float x=a->velocity[0],y=a->velocity[1],z=a->velocity[2],v=sqrtf(x*x+y*y+z*z);
        if(!(v>.01f&&v<10000.f))continue;
        float len=fminf(3.6f,v*.10f)/v;
        MotionPoint tail,tip;
        if(motionProject(cam,a->pos,0,0,0,&tip)&&motionProject(cam,a->pos,-x*len,-y*len,-z*len,&tail)){
            motionLine(f,FX_ARROW,tail,tip,0,0x54efc2);
            left--;
        }
    }
}
typedef int (*MotionDelay)(BYTE*,int);
static void motionBoss(MotionFrame *f,const FloatCamera *cam,const CreatureList *list,uint64_t id,MotionDelay getDelay){
    MotionWatch *w=&motionWatch;
    if(!id||!getDelay||(uintptr_t)list->head<0x10000ULL||!list->size||list->size>8192)return;
    CreatureListNode *node=list->head->next;
    for(size_t i=0;i<list->size&&i<1024&&node&&node!=list->head;i++,node=node->next){
        BYTE *c=node->val;
        if((uintptr_t)c<0x10000ULL||c[0x60]!=HOSTILE||*(uint64_t*)(c+8)!=id)continue;
        unsigned action=c[0x68];
        float age=*(float*)(c+0x6c);
        if(!action||!(age>=0 && age<10000)||!(*(float*)(c+0x180)>0)){
            w->bossAction=0;return;
        }
        if(id!=w->bossId||action!=w->bossAction||age<w->lastCast){
            w->delay=getDelay(c,action);
            w->bossId=id;w->bossAction=action;
            static volatile LONG warnLogged;
            if(InterlockedIncrement(&warnLogged)<=8)report("boss warning delay ms",(unsigned)(w->delay>0?w->delay:0));
        }
        w->lastCast=age;
        if(w->delay<100||w->delay>10000||age>=w->delay)return;
        MotionPoint center;
        if(motionProject(cam,(int64_t*)(c+16),0,0,.06,&center)){
            float tilt=fmaxf(.23f,fabsf(cosf((float)cam->pitch*.01745329252f)));
            motionQuad(f,FX_WARNING,center,fminf(1.48f,fmaxf(.15f,center.scale*6.f)),
                       age/w->delay,tilt,0,0xff3921,.96f);
        }
        return;
    }
}
static void motionPublish(const MotionFrame *frame){
    AcquireSRWLockExclusive(&floatLock);
    motionFrame=*frame;
    ReleaseSRWLockExclusive(&floatLock);
}
static void motionReset(void){
    MotionFrame empty={0};memset(&motionWatch,0,sizeof motionWatch);motionPublish(&empty);
}
static void motionTick(BYTE *world,BYTE *p,const RadarState *radar,uint64_t now,int blocked){
    if(!combatFxDetail||!motionFlags||retouch||g_wgMpClientBypass||!world||!p||blocked||
       !(*(float*)(p+0x180)>0)){motionReset();return;}
    AcquireSRWLockShared(&floatLock);
    FloatCamera cam=floatCamera;
    ReleaseSRWLockShared(&floatLock);
    MotionFrame f={0};f.stamp=now;
    __try{
        if(cam.valid){
            if((motionFlags&8)&&radar&&radar->hasBoss&&g_isGameExe&&g_gameBase)
                motionBoss(&f,&cam,(CreatureList*)(world+0x40),radar->bossId,
                    (MotionDelay)(g_gameBase+0x4EAD0)); // CWSDK73 Creature::GetCastingDelay
            if(motionFlags&3)motionHands(&f,&cam,p,now,GetAsyncKeyState(VK_LBUTTON)&0x8000);
            if(motionFlags&4)motionArrows(&f,&cam,(NovaList*)(world+0x60),*(uint64_t*)(p+8));
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){f.count=0;}
    motionPublish(&f);
}
