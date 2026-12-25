#pragma once
#include <math.h>
// CWSDK 7.3 layout checked in dev/ThaiRPG32/mapOffsets.cpp. Copy data only on tick.
enum { MINI_COLS=190, MINI_ROWS=140, MINI_W=400, MINI_H=300 };
typedef struct MiniZoneNode {struct MiniZoneNode *next,*prev;int x,y;BYTE *zone;} MiniZoneNode;
typedef struct {int x,y,kind;} MiniDot;
typedef struct {
    unsigned terrain[MINI_COLS*MINI_ROWS];
    int px,py,playerX,playerY,minutes,biome,n;
    float yaw;
    MiniDot dots[96];
} MiniSnapshot;
static MiniSnapshot mini;
static SRWLOCK miniLock=SRWLOCK_INIT;
static int fixedMiniMap=1,miniMapFrame=1;
static volatile LONG miniVisible;
static unsigned miniSerial;
static unsigned miniSurface(BYTE *field){
    MsvcVec *v=(MsvcVec*)(field+0x40);
    uintptr_t start=(uintptr_t)v->first,end=(uintptr_t)v->last;
    if(!start || end<=start || end>(uintptr_t)v->end || end-start>6*8192 || (end-start)%6)return 0;
    for(int k=0;k<32 && end>start;k++){
        end-=6;BYTE *b=(BYTE*)end;
        switch(b[4]){
        case 0:continue;
        case 2:return 0x237bb5;
        case 7:return 0x476235;
        case 8:return 0x29643b;
        case 13:return 0xe5c17c;
        case 17:return 0xf17833;
        default:return (b[0]<<16)|(b[1]<<8)|b[2];
        }
    }
    return 0;
}
static int miniSample(BYTE *world,MiniSnapshot *snap){
    int found=0;
    CRITICAL_SECTION *cs=(CRITICAL_SECTION*)(world+0x3f0);
    if(!TryEnterCriticalSection(cs))return -1;
    __try{
        MiniZoneNode *head=*(MiniZoneNode**)(world+0x468);
        size_t count=*(size_t*)(world+0x470);
        if(!head || !count || count>65536)__leave;
        memset(snap->terrain,0,sizeof snap->terrain);
        MiniZoneNode *node=head->next;
        for(size_t j=0;j<count && node && node!=head;j++,node=node->next){
            int64_t dx=(int64_t)node->x*64-snap->px,dy=(int64_t)node->y*64-snap->py;
            if(dx< -254 || dx>190 || dy< -204 || dy>140)continue;
            BYTE *zone=node->zone;
            if(!zone || *(BYTE**)(zone+8)!=world || *(int*)(zone+16)!=node->x || *(int*)(zone+20)!=node->y)continue;
            for(int x=0;x<64;x+=2){
                int col=95+((int)dx+x)/2;if(col<0||col>=MINI_COLS)continue;
                for(int y=0;y<64;y+=2){
                    int row=70-((int)dy+y)/2;if(row<0||row>=140)continue;
                    unsigned rgb=miniSurface(zone+0x518+(x*64+y)*0x58);
                    snap->terrain[row*MINI_COLS+col]=rgb;if(rgb)found++;
                }
            }
        }
    }__finally{LeaveCriticalSection(cs);}
    return found;
}
static void updateMiniMap(BYTE *game,BYTE *world,BYTE *player){
    static MiniSnapshot work;
    static BYTE *priorWorld;
    static ULONGLONG next,nextTerrain;
    static int ready;
    if(!fixedMiniMap || !game || !world || !player || !g_isGameExe || retouch || game[0x668]){
        miniVisible=0;ready=0;next=nextTerrain=0;return;
    }
    ULONGLONG now=GetTickCount64();
    if(world!=priorWorld){ready=0;next=nextTerrain=0;priorWorld=world;miniVisible=0;}
    if(now<next)return;
    next=now+50;
    __try{
        int px=wsFloorDivI64(*(int64_t*)(player+16),65536),py=wsFloorDivI64(*(int64_t*)(player+24),65536);
        if(now>=nextTerrain || abs(px-work.px)>12 || abs(py-work.py)>12){
            nextTerrain=now+240;
            int oldX=work.px,oldY=work.py;
            work.px=px&~1;work.py=py&~1;
            int cells=miniSample(world,&work);
            if(cells<0){
                work.px=oldX;work.py=oldY;nextTerrain=now+50;
                if(abs(px-oldX)>140 || abs(py-oldY)>140)miniVisible=0;
                return;
            }
            static int logged=-1;
            if(logged!=(cells>0)){report("topdown map samples",cells);logged=cells>0;}
            if(!cells){ready=0;miniVisible=0;return;}
            ready=1;
        }
        if(!ready)return;
        work.playerX=px;work.playerY=py;
        float time=*(float*)(world+12);
        work.minutes=time>=0 && time<86400000?(int)(time/60000):-1;
        work.yaw=*(float*)(player+0x30);
        if(!(work.yaw>=-36000 && work.yaw<=36000))work.yaw=0;
        work.biome=state.curBiome;work.n=0;
        CreatureList *cl=(CreatureList*)(world+0x40);
        if(cl->head && cl->size<=8192){
            CreatureListNode *cur=cl->head->next;
            for(size_t i=0;i<cl->size && cur && cur!=cl->head && i<1024 && work.n<96;i++,cur=cur->next){
                BYTE *c=cur->val;
                if(!c || c==player || !(*(float*)(c+0x180)>0))continue;
                int dx=wsFloorDivI64(*(int64_t*)(c+16),65536)-work.px,dy=wsFloorDivI64(*(int64_t*)(c+24),65536)-work.py;
                if(abs(dx)>184 || abs(dy)>134)continue;
                int kind=c[0x60]==HOSTILE?1:npcFindKindFrom(c[0x60],c[0x14c])?2:0;
                if(kind)work.dots[work.n++]=(MiniDot){dx,-dy,kind};
            }
        }
        AcquireSRWLockExclusive(&miniLock);mini=work;miniSerial++;ReleaseSRWLockExclusive(&miniLock);
        miniVisible=1;
    }__except(EXCEPTION_EXECUTE_HANDLER){miniVisible=0;ready=0;nextTerrain=now+1000;}
}
