#pragma once
#include <math.h>
#include <stdint.h>
#include "FootDust.h"
typedef struct {
    uint64_t jumpUntil; int jumping;
    uint64_t last,start,moved,charged,airStart; int64_t airZ; unsigned graceExtended,graceBlocked; int airStep; unsigned steps,bridges,resets;
    int64_t x,y,z,rawX,rawY;
    double distance,normal;
    float measured,remaining,base;
    int running,exhausted,tracking,air;
    uint64_t upUntil,downUntil;
    unsigned ups,downs,saves,upStops,downStops;
    FootDust dust; int stopCause; unsigned longSteps,longDown,longOther;
    uint64_t rollCarryUntil; float rollBase; double rollNormal;
} Sprint;

// rawX/Y are pre-write samples used for telemetry. x/y are post-write
// samples: subtract them to avoid feeding the extra step into the next one.
static int sprintNativeStep(Sprint *s,uint64_t now,int held,int eligible,float bonus,
                        float drain,const float *v,float *st,int64_t *pos){
    uint64_t dt=now-s->last;
    s->last=now;
    if(!held)s->exhausted=0;
    if(held && *st<=0)s->exhausted=1;
    float speed=hypotf(v[0],v[1]);
    // eligible: 0 blocked, 1 grounded, 2 brief loss of ground contact.
    // Keep phase and calibration but let native physics handle airborne motion.
    if(held && eligible==2 && s->tracking && dt<=85 && !s->exhausted && *st>0 && *st<=1){
        if(!s->air){s->airStart=now;s->airZ=s->z;s->air=1;s->airStep=0;}
        double travel=hypot((double)pos[0]-s->rawX,(double)pos[1]-s->rawY);
        // Extend contact grace only for a real height transition, never on a flat stall.
        double rise=fabs((double)pos[2]-s->airZ);
        if(rise>=2048 && s->running)s->airStep=1;
        uint64_t grace=s->airStep?320:180;
        if(now-s->airStart<=grace && rise<=131072 && travel<=65536){
            s->distance+=travel/65536.;
            s->rawX=s->x=pos[0];s->rawY=s->y=pos[1];s->z=pos[2];
            s->charged=s->moved=now;
            return s->running;
        }
    }
    if(s->air && eligible==1 && s->tracking){
        s->bridges++;
        if(s->airStep && now-s->airStart>180)s->graceExtended++;
    }else if(s->air && eligible==2 && s->running)s->graceBlocked++;
    s->air=0;
    if(held && eligible==1 && s->tracking && speed<=.1f && now-s->moved<140 &&
       *st>0 && !s->exhausted && fabs((double)pos[2]-s->z)<=81920 &&
       hypot((double)pos[0]-s->x,(double)pos[1]-s->y)<32768){
        s->distance+=hypot((double)pos[0]-s->rawX,(double)pos[1]-s->rawY)/65536.;
        s->rawX=s->x=pos[0];s->rawY=s->y=pos[1];s->z=pos[2];s->charged=now;
        return s->running;
    }
    if(!held || eligible!=1 || s->exhausted || !(*st>0 && *st<=1) ||
        !(speed>.1f && speed<25.f)){
        s->running=s->tracking=0;
        return 0;
    }
    int64_t x=pos[0],y=pos[1],z=pos[2];
    double dx=(double)x-s->x,dy=(double)y-s->y;
    double len=hypot(dx,dy);
    double net=hypot((double)x-s->rawX,(double)y-s->rawY);
    if(!s->running && s->rollCarryUntil && now<=s->rollCarryUntil &&
       s->rollBase>.5f && s->rollNormal>.5 && speed>.1f && speed<25.f){
        // Native Roll-to-Sprint Momentum Handoff: resume immediately without 120ms recalibration.
        s->base=s->rollBase; s->normal=s->rollNormal; s->remaining=*st;
        s->running=1; s->tracking=1; s->start=s->moved=s->charged=now; s->distance=0;
        s->rollCarryUntil=0;
        s->rawX=s->x=x; s->rawY=s->y=y; s->z=z;
        return 1;
    }
    if(!s->tracking || dt>85 || len>32768 || net>65536 ||
       fabs((double)z-s->z)>81920 || dx*v[0]+dy*v[1]<0){
        s->moved=s->charged=now;s->tracking=1;s->running=0;s->start=now;s->distance=0;
        s->measured=0;s->normal=0;
        s->rawX=s->x=x;s->rawY=s->y=y;s->z=z;
        return 0;
    }
    if(fabs((double)z-s->z)>16384)s->steps++;
    s->rawX=s->x=x;s->rawY=s->y=y;s->z=z;
    s->distance+=net/65536.;
    if(len<1){
        if(now-s->moved>=140)s->tracking=s->running=0;
        return s->running;
    }
    s->moved=now;
    if(!s->running)s->charged=now;
    uint64_t calibMs=s->running?300:120;
    if(now-s->start>=calibMs){
        double bps=s->distance*1000./(now-s->start);
        s->distance=0;s->start=now;
        if(!s->running){
            if(bps<.5 || bps>24)return 0;
            s->normal=bps;s->base=speed;s->remaining=*st;s->running=1;
        }else s->measured=(float)(bps/s->normal);
    }
    if(!s->running)return 0;
    if(dx*v[0]+dy*v[1]<.35*speed*len || speed>s->base*2.05f){
        s->running=s->tracking=0;return 0;
    }
    double mult=(bonus>0.f)?fmin(bonus,20972./len):0.;
    int64_t tx=x+llround(dx*mult),ty=y+llround(dy*mult);
    // Leave crossings between world regions to native movement.
    if((x>>28)!=(tx>>28) || (y>>28)!=(ty>>28))return s->running;
    s->remaining=fmaxf(0.f,fminf(*st,s->remaining)-drain*(now-s->charged)*.001f); s->charged=now;
    *st=s->remaining;
    if(!s->remaining){
        s->running=s->tracking=0;s->exhausted=1;return 0;
    }
    if(mult>0.){pos[0]=s->x=tx;pos[1]=s->y=ty;}
    return 1;
}



// Preserve Test 9 on level ground and descent. Bridge only a confirmed rise.
// A collision sample never contributes a bonus step or a later catch-up jump.
static int sprintTravel(Sprint *s,uint64_t now,int held,int eligible,float bonus,
                        float drain,const float *v,float *st,int64_t *pos){
    // Only carry an established sprint through a deliberate jump.
    // Reuse the grounded XY limits. Never write Z or boost a ledge snap.
    if(eligible==3){
        double jdx=(double)pos[0]-s->x, jdy=(double)pos[1]-s->y;
        double jlen=hypot(jdx,jdy);
        double jnet=hypot((double)pos[0]-s->rawX,(double)pos[1]-s->rawY);
        if(!held || !s->running || !s->tracking || now>s->jumpUntil ||
           now-s->last>85 || fabs((double)pos[2]-s->z)>81920 ||
           jlen>2.*65536.){
            eligible=0;
        }else if(jlen>32768 || jnet>65536){
            // High-speed jump launch or AuraSwiftness stride (>0.50 blk): bridge smoothly
            // without double-boosting instead of dropping sprint mid-air.
            s->jumping=1;
            s->distance+=jnet/65536.;
            s->x=s->rawX=pos[0]; s->y=s->rawY=pos[1]; s->z=pos[2];
            s->last=now; s->air=0; s->moved=now;
            s->remaining=fmaxf(0.f,fminf(*st,s->remaining)-drain*(now-s->charged)*.001f);
            s->charged=now; *st=s->remaining;
            if(*st>0)return 1;
            s->exhausted=1; s->running=s->tracking=0; s->jumping=0; s->jumpUntil=0; s->stopCause=1;
            return 0;
        }else{
            s->jumping=1;
            int active=sprintNativeStep(s,now,held,1,bonus,drain,v,st,pos);
            if(!active){s->jumping=0;s->jumpUntil=0;s->stopCause=s->exhausted?1:3;}
            return active;
        }
    }
    s->jumping=0;
    if(!held || !eligible || now>s->jumpUntil)s->jumpUntil=0;
    double dz=(double)pos[2]-s->z;
    double dx=(double)pos[0]-s->x,dy=(double)pos[1]-s->y;
    double len=hypot(dx,dy);
    uint64_t dt=now-s->last;
    // Classify elevation before filtering displacement. Native ledge snaps can
    // exceed half a block. Accept the new origin, never multiply that displacement.
    int valid=held && eligible && s->tracking && dt<=85 && fabs(dz)<=81920;
    if(!valid){s->upUntil=s->downUntil=0;}
    else if(dz>1024){
        if(dz>16384 || !s->upUntil || now>s->upUntil)s->ups++;
        s->upUntil=now+260;s->downUntil=0;
    }else if(dz<0){
        if(dz<-16384 || (dz<-1024 && now>s->downUntil))s->downs++;
        s->upUntil=0;if(dz<-1024)s->downUntil=now+260;
    }
    int uphill=s->upUntil && now<=s->upUntil;
    double net=hypot((double)pos[0]-s->rawX,(double)pos[1]-s->rawY);
    int downhill=s->downUntil && now<=s->downUntil;
    // A horizontal correction can precede the Z change by one or more ticks.
    // Classify for diagnostics only. Re-anchor without applying extra distance.
    const double stepLimit=2.*65536.;
    if(valid && s->running && eligible==1 && !s->exhausted &&
       (len>32768 || net>65536) && len<=stepLimit && net<=stepLimit+20972 &&
       *st>0 && *st<=1 && hypotf(v[0],v[1])<25.f){
        s->distance+=net/65536.;
        s->x=s->rawX=pos[0];s->y=s->rawY=pos[1];s->z=pos[2];
        s->last=now;s->air=0;
        s->moved=now; if(fabs(dz)>16384)s->steps++;
        s->remaining=fmaxf(0.f,fminf(*st,s->remaining)-drain*(now-s->charged)*.001f);
        s->charged=now;*st=s->remaining;
        if(*st>0){
            if(uphill){s->longSteps++;s->saves++;}
            else if(downhill)s->longDown++;
            else s->longOther++;
            return 1;
        }
        s->exhausted=1;s->running=s->tracking=0;s->stopCause=1;
        if(uphill)s->upStops++;else if(downhill)s->downStops++;
        return 0;
    }
    Sprint before=*s;
    int active=sprintNativeStep(s,now,held,eligible,bonus,drain,v,st,pos);
    if(active || !before.running || !held)return active;
    int up=before.upUntil && now<=before.upUntil;
    float speed=hypotf(v[0],v[1]);
    if((up || downhill) && eligible==1 && valid && len<=32768 && !s->exhausted && *st>0 && *st<=1 &&
       speed<25.f && speed<=before.base*2.05f && now-before.moved<=260 &&
       hypot((double)pos[0]-before.rawX,(double)pos[1]-before.rawY)<=65536){
        *s=before;
        s->last=now;s->air=0;
        s->distance+=hypot((double)pos[0]-s->rawX,(double)pos[1]-s->rawY)/65536.;
        s->x=s->rawX=pos[0];s->y=s->rawY=pos[1];s->z=pos[2];
        s->remaining=fmaxf(0.f,fminf(s->remaining,*st)-drain*(now-s->charged)*.001f);
        s->charged=now;*st=s->remaining;
        if(*st>0){if(up)s->saves++;return 1;}
        s->exhausted=1;s->running=s->tracking=0;
    }
    if(up)s->upStops++;
    else if(before.downUntil && now<=before.downUntil)s->downStops++;
    s->stopCause=s->exhausted?1:!eligible?2:eligible==2?3:dt>85?4:
        fabs(dz)>81920?5:len>32768?6:len<1?7:speed<=.1f?8:
        speed>before.base*2.05f?9:dx*v[0]+dy*v[1]<.35*speed*len?10:11;
    return active;
}
