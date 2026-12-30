#pragma once
// ============================================================
// ThaiRPG v4.3.0.0 — Phase 2: Native Appearance Awakening & Titan Bosses
// Verified CWSDK cube::Creature::EntityData::Appearance offsets:
//   +0x84 float graphics_scale  (visual body scale)
//   +0xB4 float weapon_scale    (visual weapon voxel scale)
// Safety invariant: NEVER mutates hitbox_scale (+0x88) or physics_scale (+0x8C)
// so characters and bosses never clip through doors/floors or break collision!
// ============================================================

enum {
    APP_OFF_GFX_SCALE  = 0x84,
    APP_OFF_WEAP_SCALE = 0xB4,
    APP_WINGS = 0x9E, APP_WING_SCALE = 0xC0, APP_WING_POS = 0x11C,
    TITAN_STAGE_NONE   = 0,
    TITAN_STAGE_MYTHIC = 1,
    TITAN_STAGE_ENRAGE = 2
};

static int awakenVisualsEnabled = 1;

// CWSDK73 EntityData::Appearance ends with FloatVector3 wings_position.
// Ask the native appearance factory for a winged rig, never guess a sprite ID.
typedef void (*WingFactory)(int*,void*,void*,char);
static short awakeningWing;
static int wingProbed;
static short wingFromFactory(WingFactory generate){
    if(!generate)return 0;
    for(int r=16;r<=111;r++){
        int race=r;
        union { uint64_t align; BYTE bytes[0xB0]; } app={0};
        generate(&race,app.bytes,NULL,0);
        short model=*(short*)(app.bytes+APP_WINGS-0x78);
        float scale=*(float*)(app.bytes+APP_WING_SCALE-0x78);
        if(model>0 && model<2469 && scale>0.f && scale<10.f)return model;
    }
    return 0;
}
typedef struct {
    BYTE *player;
    short origWing,shownWing;
    float origWingScale,origWingPos[3];
    float origGfx, origWeap;
    float blend;
    uint64_t lastTick;
    int captured, applied;
} AwakenVisualState;

static AwakenVisualState g_awakenVis;

static int validVisualScale(float v){
    return (v == v) && v >= 0.2f && v <= 4.5f;
}

static void wingRestore(AwakenVisualState *av,BYTE *p){
    if(av->shownWing && *(short*)(p+APP_WINGS)==av->shownWing){
        *(short*)(p+APP_WINGS)=av->origWing;
        *(float*)(p+APP_WING_SCALE)=av->origWingScale;
        memcpy(p+APP_WING_POS,av->origWingPos,sizeof av->origWingPos);
    }
    av->shownWing=0;
}
static void awakenVisualsRestore(AwakenVisualState *av, BYTE *p){
    if(!av) return;
    if(av->applied && av->captured && p && p == av->player){
        wingRestore(av,p);
        *(float*)(p + APP_OFF_GFX_SCALE)  = av->origGfx;
        *(float*)(p + APP_OFF_WEAP_SCALE) = av->origWeap;
    }
    av->captured=0;
    av->applied = 0;
    av->blend = 0.f;
}

// Smoothly scale player body (+18%) and weapon (+28%) while [C] Awakening is active,
// and restore exact original scales cleanly when expired, dead, disabled, or character-switched.
static void awakenVisualsStep(AwakenVisualState *av, BYTE *p, uint64_t now, int awakeningActive){
    if(!av) return;
    if(!p){
        av->player = NULL; av->captured = 0; av->applied = 0; av->blend = 0.f;
        return;
    }
    if(av->player != p){
        // New creature pointer — do NOT write to stale pointer, reset capture cleanly.
        memset(av, 0, sizeof *av);
        av->player = p;
    }
    float dt = (av->lastTick && now > av->lastTick && now - av->lastTick < 250)
               ? ((float)(now - av->lastTick) * 0.001f) : 0.016f;
    av->lastTick = now;

    int alive = (*(float*)(p + 0x180) > 0.f);
    int want = (awakenVisualsEnabled && awakeningActive && alive);

    if(!av->captured){
        if(!want) return;
        float g = *(float*)(p + APP_OFF_GFX_SCALE);
        float w = *(float*)(p + APP_OFF_WEAP_SCALE);
        if(!validVisualScale(g) || !validVisualScale(w)) return;
        av->origWing=*(short*)(p+APP_WINGS);
        av->origWingScale=*(float*)(p+APP_WING_SCALE);
        memcpy(av->origWingPos,p+APP_WING_POS,sizeof av->origWingPos);
        av->shownWing=0;
        av->origGfx  = g;
        av->origWeap = w;
        av->captured = 1;
    }

    if(want){
        av->blend = fminf(1.f, av->blend + dt * 3.5f);
        *(float*)(p + APP_OFF_GFX_SCALE)  = av->origGfx  * (1.0f + 0.18f * av->blend);
        *(float*)(p + APP_OFF_WEAP_SCALE) = av->origWeap * (1.0f + 0.28f * av->blend);
        if(awakeningWing && *(short*)(p+APP_WINGS)==(av->shownWing?av->shownWing:av->origWing)){
            av->shownWing=awakeningWing;
            *(short*)(p+APP_WINGS)=av->shownWing;
            *(float*)(p+APP_WING_SCALE)=(1.25f+.08f*sinf((float)(now%1000)*.006283185f))*av->blend;
            float pos[3]={0.f,-.12f,.25f};
            memcpy(p+APP_WING_POS,pos,sizeof pos);
        }
        av->applied = 1;
    }else if(av->applied){
        av->blend = fmaxf(0.f, av->blend - dt * 4.5f);
        if(av->blend <= 0.001f || !alive || !awakenVisualsEnabled){
            wingRestore(av,p);
            *(float*)(p + APP_OFF_GFX_SCALE)  = av->origGfx;
            *(float*)(p + APP_OFF_WEAP_SCALE) = av->origWeap;
            av->applied = 0;
            av->blend = 0.f;
            av->captured = 0; // re-capture fresh next awakening in case player changed appearance
        }else{
            *(float*)(p + APP_OFF_GFX_SCALE)  = av->origGfx  * (1.0f + 0.18f * av->blend);
            *(float*)(p + APP_OFF_WEAP_SCALE) = av->origWeap * (1.0f + 0.28f * av->blend);
        }
    }
}

// ============================================================
// Titan Bosses & Mythic Monsters Visual Scaling (Zero Heap Allocation)
// ============================================================
typedef struct {
    uint64_t id;
    float origGfx, origWeap;
    unsigned stage;
} TitanScaleSlot;

static TitanScaleSlot g_titanCache[64];
static SRWLOCK g_titanLock = SRWLOCK_INIT;

static void titanScaleApply(BYTE *c, uint64_t id, unsigned stage){
    if(!awakenVisualsEnabled || !c || !id || stage == TITAN_STAGE_NONE) return;
    float targetGfxMult  = (stage == TITAN_STAGE_ENRAGE) ? 1.24f : 1.16f;
    float targetWeapMult = (stage == TITAN_STAGE_ENRAGE) ? 1.26f : 1.18f;
    float curGfx = 0.f, curWeap = 0.f;
    int readOk = 0;
    // Read creature scales BEFORE acquiring g_titanLock so an SEH fault can never leak the lock.
    __try {
        curGfx  = *(float*)(c + APP_OFF_GFX_SCALE);
        curWeap = *(float*)(c + APP_OFF_WEAP_SCALE);
        readOk = 1;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        return;
    }
    if(!readOk || !validVisualScale(curGfx) || !validVisualScale(curWeap)) return;

    float baseGfx = 0.f, baseWeap = 0.f;
    unsigned startIdx = (unsigned)((id ^ (id >> 32)) & 63u);

    AcquireSRWLockExclusive(&g_titanLock);
    TitanScaleSlot *slot = NULL;
    TitanScaleSlot *empty = NULL;
    for(unsigned step = 0; step < 64u; step++){
        TitanScaleSlot *cand = &g_titanCache[(startIdx + step) & 63u];
        if(cand->id == id){ slot = cand; break; }
        if(!empty && cand->id == 0) empty = cand;
    }
    if(!slot){
        slot = empty ? empty : &g_titanCache[startIdx];
        if(slot->id == 0){
            slot->id = id;
            slot->origGfx = curGfx;
            slot->origWeap = curWeap;
            slot->stage = TITAN_STAGE_NONE;
        }else{
            // Cache completely full (64 simultaneous live titans): do not evict and compound-scale.
            ReleaseSRWLockExclusive(&g_titanLock);
            return;
        }
    }
    if(slot->stage != stage){
        slot->stage = stage;
        baseGfx  = slot->origGfx;
        baseWeap = slot->origWeap;
    }
    ReleaseSRWLockExclusive(&g_titanLock);

    if(baseGfx > 0.f){
        __try {
            *(float*)(c + APP_OFF_GFX_SCALE)  = baseGfx  * targetGfxMult;
            *(float*)(c + APP_OFF_WEAP_SCALE) = baseWeap * targetWeapMult;
        } __except(EXCEPTION_EXECUTE_HANDLER) {}
    }
}

static void titanScaleRestore(BYTE *c, uint64_t id){
    if(!c || !id) return;
    unsigned startIdx = (unsigned)((id ^ (id >> 32)) & 63u);
    float baseGfx = 0.f, baseWeap = 0.f;
    AcquireSRWLockExclusive(&g_titanLock);
    for(unsigned step = 0; step < 64u; step++){
        TitanScaleSlot *slot = &g_titanCache[(startIdx + step) & 63u];
        if(slot->id == id){
            if(slot->stage != TITAN_STAGE_NONE){
                baseGfx  = slot->origGfx;
                baseWeap = slot->origWeap;
            }
            slot->id = 0;
            slot->origGfx = 0.f;
            slot->origWeap = 0.f;
            slot->stage = TITAN_STAGE_NONE;
            break;
        }
    }
    ReleaseSRWLockExclusive(&g_titanLock);
    if(baseGfx > 0.f){
        __try {
            *(float*)(c + APP_OFF_GFX_SCALE)  = baseGfx;
            *(float*)(c + APP_OFF_WEAP_SCALE) = baseWeap;
        } __except(EXCEPTION_EXECUTE_HANDLER) {}
    }
}
