#pragma once
#include "FloatLayout.h"
// Store positions by value. Only the tick thread reads the game's camera.
typedef struct {
    int64_t eye[3];
    double pitch,yaw,distance;
    int valid;
} FloatCamera;
typedef struct {
    int64_t pos[3];
    uint64_t born;
    unsigned serial,lane,fxMask;
    COLORREF color;
    wchar_t label[48];
} FloatEvent;
static SRWLOCK floatLock=SRWLOCK_INIT;
static FloatEvent floatEvents[FT_SLOTS];
static FloatCamera floatCamera;
static unsigned floatSerial;
static int floatFov=60;
static unsigned combatFxDetail=2; // 0 off, 1 reduced, 2 full
static volatile LONG floatingText=1;
static void floatsReset(void){
    AcquireSRWLockExclusive(&floatLock);
    memset(floatEvents,0,sizeof floatEvents);floatCamera.valid=0;
    ReleaseSRWLockExclusive(&floatLock);
}
static void floatsCamera(BYTE *game){
    FloatCamera c={0};
    memcpy(c.eye,game+0x1DC0,sizeof c.eye);
    c.pitch=*(double*)(game+0x1D80);c.yaw=*(double*)(game+0x1D90);
    c.distance=*(float*)(game+0x1DB4);
    c.valid=fabs(c.pitch)<36000 && fabs(c.yaw)<36000 && c.distance>=0 && c.distance<10000;
    AcquireSRWLockExclusive(&floatLock);
    floatCamera=c;
    ReleaseSRWLockExclusive(&floatLock);
}
static void floatImpactLabel(const BYTE *p,COLORREF color,const wchar_t *label,unsigned mask){
    if(!floatingText || retouch || !p || !*label)return;
    FloatEvent e={0};memcpy(e.pos,p+0x10,sizeof e.pos);
    e.born=GetTickCount64();e.color=color;e.fxMask=mask&31u;
    wcsncpy(e.label,label,47);
    AcquireSRWLockExclusive(&floatLock);
    unsigned used=0;
    for(int i=0;i<FT_SLOTS;i++){
        FloatEvent *old=floatEvents+i;
        if(old->serial && e.born-old->born<550 &&
           fabs((double)old->pos[0]-e.pos[0])<131072 && fabs((double)old->pos[1]-e.pos[1])<131072)
            used|=1u<<old->lane;
    }
    while(e.lane<FT_SLOTS-1 && (used&(1u<<e.lane)))e.lane++;
    e.serial=++floatSerial;
    floatEvents[e.serial%FT_SLOTS]=e;
    ReleaseSRWLockExclusive(&floatLock);
}
static void floatLabel(const BYTE *p,COLORREF color,const wchar_t *label){
    floatImpactLabel(p,color,label,0);
}
static void floatCrit(const BYTE *p,const wchar_t *format,unsigned n){
    if(!n || !floatingText)return;
    wchar_t label[48];swprintf(label,48,format,n);
    floatImpactLabel(p,RGB(255,178,55),label,16);
}
static void floatNumber(const BYTE *p,COLORREF color,const wchar_t *format,unsigned n){
    if(!n || !floatingText)return;
    wchar_t label[48];swprintf(label,48,format,n);floatLabel(p,color,label);
}
static void floatSpirit(const BYTE *p,unsigned mask){
    if(!mask)return;
    wchar_t label[48];
    swprintf(label,48,L"ธาตุ%ls%ls%ls%ls",mask&1?L" ไฟ":L"",mask&2?L" น้ำแข็ง":L"",
        mask&4?L" ลม":L"",mask&8?L" เงา":L"");
    COLORREF color=mask==1?RGB(255,137,62):mask==2?RGB(135,229,255):
        mask==4?RGB(105,251,176):mask==8?RGB(206,147,255):RGB(198,223,255);
    floatImpactLabel(p,color,label,mask&15u);
}
// CWSDK Game::TraceCrosshairToBlock subtracts the outward camera vector.
// Coordinates below are in half-screen heights; D3D supplies the actual aspect.
static int floatProject(const FloatCamera *c,const FloatEvent *e,uint64_t now,FloatQuad *q){
    if(!c->valid || !e->serial || now-e->born>=1250)return 0;
    double yaw=c->yaw*.0174532925199433,pitch=c->pitch*.0174532925199433;
    double x=((double)e->pos[0]-c->eye[0])/65536.,y=((double)e->pos[1]-c->eye[1])/65536.;
    double z=((double)e->pos[2]-c->eye[2])/65536.+1.65;
    double horizontal=x*sin(yaw)-y*cos(yaw);
    double depth=horizontal*sin(pitch)+z*cos(pitch);
    if(!(depth>.05 && depth<256+c->distance))return 0;
    double scale=1./(depth*tan(floatFov*.00872664625997165));
    float age=(now-e->born)/1250.f;
    q->x=(float)((-x*cos(yaw)-y*sin(yaw))*scale);
    q->y=(float)((horizontal*cos(pitch)-z*sin(pitch))*scale)-.18f*age;
    // Keep impact anchored while the text rises and separates into lanes.
    q->impactY=q->y+.18f*age+.052f;
    unsigned duration=e->fxMask==16?360:540;
    q->fxAge=fminf(1.f,(float)(now-e->born)/duration);
    q->fxMask=combatFxDetail && q->fxAge<1.f?e->fxMask:0;
    q->fxStrength=combatFxDetail==1?.43f:.92f;
    q->alpha=fminf(1.f,3.f*(1.f-age));
    return fabsf(q->x)<5 && fabsf(q->y)<1.4f;
}
