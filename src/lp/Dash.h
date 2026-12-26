#pragma once
#include <stdint.h>
#include <math.h>
// Shared ground dash, independent of class, race and skill unlocks.
typedef struct {float distance,cost; unsigned durationMs,cooldownMs;} DashConfig;
typedef struct {uint64_t start,ready; float dx,dy; int started;} DashState;
static int dashBegin(DashState *s,DashConfig c,uint64_t now,int grounded,int blocked,
                     float x,float y,float *stamina){
    float len=hypotf(x,y);
    if(blocked || !grounded || now<s->ready || !(len>.01f) || !isfinite(len) ||
       !c.durationMs || c.cooldownMs<c.durationMs || !(c.distance>0) ||
       !(c.cost>=0 && c.cost<=*stamina))return 0;
    s->start=now;s->ready=now+c.cooldownMs;s->started=1;
    s->dx=x/len;s->dy=y/len;*stamina-=c.cost;return 1;
}
static float dashProgress(const DashState *s,DashConfig c,uint64_t now){
    if(!s->started || now<s->start || !c.durationMs)return 0;
    float t=fminf(1.f,(float)(now-s->start)/c.durationMs);
    return c.distance*t*(2.f-t);
}


typedef struct {
    DashState motion;
    uint64_t last;
    int64_t x,y,z;
    double sent;
    int active;
} DashRun;
static int dashLaunch(DashRun *r,DashConfig c,uint64_t now,float dx,float dy,
                      float *st,const int64_t *pos){
    if(r->active || !(*st>=0 && *st<=1) ||
       !dashBegin(&r->motion,c,now,1,0,dx,dy,st))return 0;
    r->x=pos[0];r->y=pos[1];r->z=pos[2];
    r->last=now;r->sent=0;r->active=1;
    return 1;
}
// Advance only XY. Stop on native collision corrections, jumps in world
// position, long frame stalls and region boundaries. Never repay lost travel.
static int dashAdvance(DashRun *r,DashConfig c,uint64_t now,int64_t *pos){
    if(!r->active || now<=r->last)return 0;
    double dx=(double)pos[0]-r->x,dy=(double)pos[1]-r->y;
    int stop=now-r->last>90 ? -1 :
             hypot(dx,dy)>131072. ? -2 :
             fabs((double)pos[2]-r->z)>81920. ? -3 :
             dx*r->motion.dx+dy*r->motion.dy < -2048. ? -4 : 0;
    if(stop){r->active=0;return stop;}
    r->last=now;
    double desired=dashProgress(&r->motion,c,now);
    double step=fmin(.32,fmax(0.,desired-r->sent));
    int64_t tx=pos[0]+llround(step*65536.*r->motion.dx);
    int64_t ty=pos[1]+llround(step*65536.*r->motion.dy);
    if((tx>>28)!=(pos[0]>>28) || (ty>>28)!=(pos[1]>>28)){
        r->active=0;return -5;
    }
    r->sent+=step;
    r->x=pos[0]=tx;r->y=pos[1]=ty;r->z=pos[2];
    if(r->sent>=c.distance-.00001 || now-r->motion.start>=c.durationMs+180)r->active=0;
    return 1;
}
