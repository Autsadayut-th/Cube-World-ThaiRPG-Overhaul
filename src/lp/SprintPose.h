#pragma once
// CWSDK cube/Creature.h: AnimationState lives at 0xc38, ends at 0x1520.
// Only transient local pose fields. Do not edit appearance, equipment or matrices.
typedef struct {
    float original[8],written[8],anchor[4],phase,blend,hz;
    uint64_t tick, pauseUntil; int pauseReason;
    uintptr_t player;
    int applied;
} SprintPose;
static int sprintPoseStep(SprintPose *q,unsigned char *p,uint64_t now,int run,int action,float speedRatio){
    static const unsigned offsets[]={0x68,0x38,0x44,0x24,0x30,0x28,0x34,0xcc}; // AnimationState::some_feet_rot
    unsigned char *anim=p+0xc38;
    if(q->player!=(uintptr_t)p){*q=(SprintPose){0};q->player=(uintptr_t)p;}
    if(*(void**)anim!=(void*)p){q->applied=0; q->blend=0;return 2;}
    float dt=now-q->tick<100?(now-q->tick)*.001f:.016f;
    q->tick=now;
    if(q->applied){
        for(int i=0;i<8;i++){
            float *f=(float*)(anim+offsets[i]);
            if(*f==q->written[i])*f=q->original[i];
        }
        q->applied=0;
    }
    // Ability IDs and timers can stay nonzero in locomotion. Gate on controls instead.
    if(action){
        q->pauseUntil=now+(action==5?550:350);
        q->pauseReason=action;
    }
    if(!run || now<q->pauseUntil){
        q->blend=0; q->phase=0; q->hz=0;return run?q->pauseReason:0;
    }
    for(int i=0;i<8;i++){
        float f=*(float*)(anim+offsets[i]);
        if(!isfinite(f) || fabsf(f)>360.f)return 4;
        q->original[i]=f;
    }
    q->blend=fminf(1.f,q->blend+dt*7.f);
        // One complete left/right cycle per phase. Filter small changes in ground speed.
    float hz=fminf(3.45f,fmaxf(.5f,1.9f*speedRatio));
    q->hz=q->hz>0 ? q->hz+(hz-q->hz)*fminf(1.f,dt*12.f) : hz;
    q->phase=fmodf(q->phase+dt*6.2831853f*q->hz,6.2831853f);
    float swing=sinf(q->phase),lift=1.f-cosf(2.f*q->phase);
    float targets[]={-8.f,52.f*swing,-52.f*swing,2.65f*swing,-2.65f*swing,
                     .45f*lift+.65f*swing,.45f*lift-.65f*swing,-24.f*swing};
    if(run==2){
        // Dash uses normalized time instead of the running cadence.
        float t=fminf(1.f,fmaxf(0.f,speedRatio));
        q->blend=fmaxf(0.f,sinf(3.14159265f*(.08f+.92f*t)));
        float reach=cosf(3.14159265f*t);
        targets[0]=-27.f;
        targets[1]=42.f+18.f*reach;targets[2]=-32.f+18.f*reach;
        targets[3]=1.8f;targets[4]=-1.8f;
        targets[5]=1.1f;targets[6]=.4f;targets[7]=-28.f*reach;
    }
    for(int i=0;i<8;i++){
        // Blend rotations toward bounded targets so partial game interpolation
        // cannot accumulate a progressively deeper lean. Keep hand socket origins.
        float start=q->original[i];
        float end=targets[i];
        if(i>=3 && i<=6){
            if(run==2 || q->blend<=dt*7.f)q->anchor[i-3]=start;
            end+=q->anchor[i-3];
        }
        q->written[i]=start+(end-start)*q->blend;
        *(float*)(anim+offsets[i])=q->written[i];
    }
    q->applied=1;
    return 1;
}
