#pragma once
#include <math.h>
// CWSDK 7.3 layout checked in dev/ThaiRPG32/mapOffsets.cpp. Copy data only on tick.
// Terrain grid 256x256 supports 3 zoom levels (step=1,2,3 blocks/cell) and full 360° rotation.
enum {
    MINI_GRID = 256,
    MINI_HALF = 128,
    MINI_W    = 360,
    MINI_H    = 388,
    MINI_VIEW = 340,
    MINI_MAX_DOTS = 160
};

enum {
    MDOT_HOSTILE      = 1,
    MDOT_ELITE        = 2,
    MDOT_MYTHIC       = 3,
    MDOT_BOSS         = 4,
    MDOT_NPC          = 5,
    MDOT_SMITH        = 6,
    MDOT_PET          = 7,
    MDOT_WILD_TAME    = 8,
    MDOT_WILD_HOSTILE = 9
};

typedef struct MiniZoneNode {struct MiniZoneNode *next,*prev;int x,y;BYTE *zone;} MiniZoneNode;
typedef struct {int x,y,kind;} MiniDot;
typedef struct {
    unsigned terrain[MINI_GRID*MINI_GRID];
    int16_t  elev[MINI_GRID*MINI_GRID];
    BYTE     water[MINI_GRID*MINI_GRID];
    int px,py,playerX,playerY,minutes,biome,zoneRing,n;
    int step; // blocks per terrain cell (1=close, 2=normal, 3=wide)
    float yaw;
    int hasHome,homeX,homeY;
    int hasDeath,deathX,deathY;
    int hasWp,wpX,wpY;
    MiniDot dots[MINI_MAX_DOTS];
} MiniSnapshot;

static MiniSnapshot mini;
static SRWLOCK miniLock=SRWLOCK_INIT;
static int fixedMiniMap=1,miniMapFrame=1,hideNativeMiniMap=1;
static int miniMapZoom=1;    // 0=ใกล้ (step 1), 1=ปกติ (step 2), 2=กว้าง (step 3)
static int miniMapShape=0;   // 0=ขอบเรียบ (สี่เหลี่ยม), 1=วงกลม
static int miniMapRotate=0;  // 0=ล็อกทิศเหนือ, 1=หมุนตามตัวละคร
static int miniMapAlpha=88;  // 40..100 (%)
static volatile LONG miniVisible;
static volatile LONG miniForceDirty;
static unsigned miniSerial;

static int g_nativeMapHidden,g_hasSavedMapPos;
static float g_savedMapPosX,g_savedMapPosY;

static int nodeSetVisible(BYTE *node,int vis){
    if(!node)return 0;
    __try {
        BYTE *display=*(BYTE**)(node+0x68);
        if(!display)return 0;
        unsigned frame=*(unsigned*)(display+0xac);
        int *data=*(int**)(display+0xe0), *end=*(int**)(display+0xe8);
        if(!data || frame>=65536 || (uintptr_t)end<=(uintptr_t)(data+frame))return 0;
        data[frame]=vis?1:0;
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}

// Hide Cube World's native top-right minimap (MapOverlayWidget) during gameplay
// while preserving the full-screen world map [M] (game+0x668) intact.
static void syncNativeMiniMap(BYTE *game,int inWorldNow){
    if(!g_isGameExe || retouch || !game)return;
    int mapOpen=0;
    __try { mapOpen=game[0x668]?1:0; } __except(EXCEPTION_EXECUTE_HANDLER){return;}
    int wantHide=(hideNativeMiniMap && inWorldNow && !mapOpen);
    __try {
        BYTE *mapW=*(BYTE**)(game+0x118+0x268);
        BYTE *mapNode=mapW?*(BYTE**)(mapW+0x178):NULL;
        float *posPtr=(float*)(game+0x1E48);
        if(wantHide){
            if(!g_hasSavedMapPos && posPtr[0]>-5000.f && posPtr[0]<5000.f && posPtr[1]>-5000.f && posPtr[1]<5000.f){
                g_savedMapPosX=posPtr[0];
                g_savedMapPosY=posPtr[1];
                g_hasSavedMapPos=1;
            }
            if(mapNode && nodeVisible(mapNode))nodeSetVisible(mapNode,0);
            if(posPtr[0]>-5000.f || posPtr[1]>-5000.f){
                posPtr[0]=-10000.f;
                posPtr[1]=-10000.f;
            }
            if(!g_nativeMapHidden){
                g_nativeMapHidden=1;
                static int loggedHide;
                if(!loggedHide){loggedHide=1;report("native minimap hidden",1);}
            }
        }else if(g_nativeMapHidden){
            if(mapNode)nodeSetVisible(mapNode,1);
            if(g_hasSavedMapPos && posPtr[0]<=-5000.f && posPtr[1]<=-5000.f){
                posPtr[0]=g_savedMapPosX;
                posPtr[1]=g_savedMapPosY;
            }
            g_nativeMapHidden=0;
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

// Landmarks (protected by miniLock or main tick thread)
static int miniDeathValid,miniDeathX,miniDeathY;
#include "lp/WaypointBook.h"
static wchar_t miniWpScope[WP_SCOPE_SIZE];
static int miniWpValid,miniWpX,miniWpY;
static int miniHomeBlkValid,miniHomeBlkX,miniHomeBlkY;
static wchar_t miniHomeCharKey[80];

static void miniSaveConfig(void){
    if(!file[0])return;
    wchar_t v[16];
    WritePrivateProfileStringW(L"Settings",L"FixedMiniMap",fixedMiniMap?L"1":L"0",file);
    WritePrivateProfileStringW(L"MiniMap",L"HideNative",hideNativeMiniMap?L"1":L"0",file);
    swprintf(v,16,L"%d",miniMapZoom);   WritePrivateProfileStringW(L"MiniMap",L"Zoom",v,file);
    swprintf(v,16,L"%d",miniMapShape);  WritePrivateProfileStringW(L"MiniMap",L"Shape",v,file);
    swprintf(v,16,L"%d",miniMapRotate); WritePrivateProfileStringW(L"MiniMap",L"Rotate",v,file);
    swprintf(v,16,L"%d",miniMapAlpha);  WritePrivateProfileStringW(L"MiniMap",L"Alpha",v,file);
}
static void miniLoadConfig(void){
    if(!file[0])return;
    hideNativeMiniMap=GetPrivateProfileIntW(L"MiniMap",L"HideNative",1,file)?1:0;
    int z=(int)GetPrivateProfileIntW(L"MiniMap",L"Zoom",1,file);
    int sh=(int)GetPrivateProfileIntW(L"MiniMap",L"Shape",0,file);
    int rot=(int)GetPrivateProfileIntW(L"MiniMap",L"Rotate",0,file);
    int al=(int)GetPrivateProfileIntW(L"MiniMap",L"Alpha",88,file);
    miniMapZoom=(z>=0 && z<=2)?z:1;
    miniMapShape=sh?1:0;
    miniMapRotate=rot?1:0;
    miniMapAlpha=(al>=40 && al<=100)?al:88;
}
static void miniTouchVisual(void){
    AcquireSRWLockExclusive(&miniLock);
    miniSerial++;
    ReleaseSRWLockExclusive(&miniLock);
    InterlockedExchange(&miniForceDirty,1);
}
static void miniToggleVisible(void){
    fixedMiniMap=!fixedMiniMap;
    miniSaveConfig();
    if(!fixedMiniMap)miniVisible=0;
    miniTouchVisual();
    queueChat(fixedMiniMap?L"[มินิแมพ] เปิดแสดงมินิแมพแล้ว (F10)":L"[มินิแมพ] ซ่อนมินิแมพแล้ว (กด F10 เพื่อเปิดกลับ)",.55f,.95f,.85f);
}
static void miniCycleZoom(int delta){
    miniMapZoom=(miniMapZoom+delta+3)%3;
    miniSaveConfig();
    miniTouchVisual();
    static const wchar_t *zn[]={L"ใกล้ (1.5x)",L"ปกติ (1x)",L"กว้าง (0.6x)"};
    wchar_t msg[96];swprintf(msg,96,L"[มินิแมพ] ระดับซูม: %ls",zn[miniMapZoom]);
    queueChat(msg,.55f,.95f,.85f);
}
static void miniToggleShape(void){
    miniMapShape=!miniMapShape;
    miniSaveConfig();
    miniTouchVisual();
    queueChat(miniMapShape?L"[มินิแมพ] รูปทรง: วงกลม ([)":L"[มินิแมพ] รูปทรง: ขอบเรียบ ([)",.55f,.95f,.85f);
}
static void miniToggleRotate(void){
    miniMapRotate=!miniMapRotate;
    miniSaveConfig();
    miniTouchVisual();
    queueChat(miniMapRotate?L"[มินิแมพ] โหมด: หมุนตามหน้าตัวละคร (\\)":L"[มินิแมพ] โหมด: ล็อกทิศเหนือ (\\)",.55f,.95f,.85f);
}
static void miniCycleAlpha(void){
    if(miniMapAlpha>=95)miniMapAlpha=85;
    else if(miniMapAlpha>=80)miniMapAlpha=70;
    else if(miniMapAlpha>=65)miniMapAlpha=55;
    else miniMapAlpha=100;
    miniSaveConfig();
    miniTouchVisual();
    wchar_t msg[96];swprintf(msg,96,L"[มินิแมพ] ความชัด: %d%% (Ctrl+F10)",miniMapAlpha);
    queueChat(msg,.55f,.95f,.85f);
}
static void miniSetAlphaPct(int pct){
    if(pct<40)pct=40;
    if(pct>100)pct=100;
    miniMapAlpha=pct;
    miniSaveConfig();
    miniTouchVisual();
    wchar_t msg[96];swprintf(msg,96,L"[มินิแมพ] ตั้งความชัดเป็น %d%% แล้ว",miniMapAlpha);
    queueChat(msg,.55f,.95f,.85f);
}
static void miniSetWaypointHere(void){
    AcquireSRWLockShared(&miniLock);
    int px=mini.playerX,py=mini.playerY,ok=miniVisible;
    ReleaseSRWLockShared(&miniLock);
    if(!ok){queueChat(L"[มินิแมพ] รอให้โหลดแผนที่ก่อนแล้วค่อยปักหมุด",1.f,.75f,.4f);return;}
    AcquireSRWLockExclusive(&miniLock);
    miniWpValid=1;miniWpX=px;miniWpY=py;
    mini.hasWp=1;mini.wpX=px;mini.wpY=py;miniSerial++;
    ReleaseSRWLockExclusive(&miniLock);
    wchar_t msg[120];swprintf(msg,120,L"[มินิแมพ] ปักหมุด Waypoint ที่ (%d, %d) แล้ว (กด Ctrl+F11 หรือ /wp clear เพื่อล้าง)",px,py);
    queueChat(msg,.45f,1.f,.92f);
}
static void miniSetWaypointTarget(int x,int y,const wchar_t *label){
    AcquireSRWLockExclusive(&miniLock);
    miniWpValid=1;miniWpX=x;miniWpY=y;
    mini.hasWp=1;mini.wpX=x;mini.wpY=y;miniSerial++;
    ReleaseSRWLockExclusive(&miniLock);
    wchar_t msg[120];swprintf(msg,120,L"[มินิแมพ] ปักหมุด Waypoint ไปที่%ls (%d, %d) แล้ว",label,x,y);
    queueChat(msg,.45f,1.f,.92f);
}
static void miniClearWaypoint(void){
    AcquireSRWLockExclusive(&miniLock);
    miniWpValid=0;mini.hasWp=0;miniSerial++;
    ReleaseSRWLockExclusive(&miniLock);
    queueChat(L"[มินิแมพ] ล้างหมุด Waypoint แล้ว",.75f,.88f,.95f);
}
static void miniRecordDeath(const BYTE *player){
    if(!player)return;
    __try {
        int dx=wsFloorDivI64(*(const int64_t*)(player+16),65536);
        int dy=wsFloorDivI64(*(const int64_t*)(player+24),65536);
        AcquireSRWLockExclusive(&miniLock);
        miniDeathValid=1;miniDeathX=dx;miniDeathY=dy;
        mini.hasDeath=1;mini.deathX=dx;mini.deathY=dy;miniSerial++;
        ReleaseSRWLockExclusive(&miniLock);
    }__except(EXCEPTION_EXECUTE_HANDLER){}
}

static unsigned miniSurface(BYTE *field,int *outElev,BYTE *outWater){
    if(outElev)*outElev=0;
    if(outWater)*outWater=0;
    MsvcVec *v=(MsvcVec*)(field+0x40);
    uintptr_t start=(uintptr_t)v->first,end=(uintptr_t)v->last;
    if(!start || end<=start || end>(uintptr_t)v->end || end-start>6*8192 || (end-start)%6)return 0;
    int baseZ=*(int*)(field+0x3c);
    int topZ=baseZ+(int)((end-start)/6);
    for(int k=0;k<32 && end>start;k++){
        end-=6;topZ--;
        BYTE *b=(BYTE*)end;
        switch(b[4]){
        case 0:continue;
        case 2:
            if(outElev)*outElev=topZ;
            if(outWater)*outWater=1;
            return 0x237bb5;
        case 7:
            if(outElev)*outElev=topZ;
            return 0x476235;
        case 8:
            if(outElev)*outElev=topZ;
            return 0x29643b;
        case 13:
            if(outElev)*outElev=topZ;
            return 0xe5c17c;
        case 17:
            if(outElev)*outElev=topZ;
            return 0xf17833;
        default:
            if(outElev)*outElev=topZ;
            return (b[0]<<16)|(b[1]<<8)|b[2];
        }
    }
    return 0;
}

static unsigned miniShadeColor(unsigned rgb,int dzx,int dzy,BYTE isWater){
    if(!rgb)return 0;
    int r=(int)((rgb>>16)&255),g=(int)((rgb>>8)&255),b=(int)(rgb&255);
    if(isWater){
        // Subtle shallow/deep edge highlight next to shoreline
        int slope=dzx+dzy;
        if(slope<-2){r+=10;g+=18;b+=22;}
        else if(slope>2){r-=8;g-=10;b-=6;}
    }else{
        int slope=dzx+dzy;
        if(slope<-10)slope=-10;
        if(slope>10)slope=10;
        // Directional NW->SE hillshade: positive slope (higher than W/N) gets sunlit
        int scale=256+slope*12;
        // Crisp contour darkening on steep cliffs (>= 4 blocks drop)
        int drop=(dzx<0?-dzx:dzx)+(dzy<0?-dzy:dzy);
        if(drop>=6)scale=(scale*212)/256;
        else if(drop>=4)scale=(scale*234)/256;
        r=(r*scale)>>8;g=(g*scale)>>8;b=(b*scale)>>8;
    }
    if(r<0)r=0; else if(r>255)r=255;
    if(g<0)g=0; else if(g>255)g=255;
    if(b<0)b=0; else if(b>255)b=255;
    return ((unsigned)r<<16)|((unsigned)g<<8)|(unsigned)b;
}

static void miniApplyElevationShading(MiniSnapshot *snap){
    for(int row=0;row<MINI_GRID;row++){
        for(int col=0;col<MINI_GRID;col++){
            int i=row*MINI_GRID+col;
            unsigned rgb=snap->terrain[i];
            if(!rgb)continue;
            int z=snap->elev[i];
            int zW=(col>0 && snap->terrain[i-1])?snap->elev[i-1]:z;
            int zN=(row>0 && snap->terrain[i-MINI_GRID])?snap->elev[i-MINI_GRID]:z;
            snap->terrain[i]=miniShadeColor(rgb,z-zW,z-zN,snap->water[i]);
        }
    }
}

static int miniSample(BYTE *world,MiniSnapshot *snap,int step){
    int found=0;
    CRITICAL_SECTION *cs=(CRITICAL_SECTION*)(world+0x3f0);
    if(!TryEnterCriticalSection(cs))return -1;
    __try{
        MiniZoneNode *head=*(MiniZoneNode**)(world+0x468);
        size_t count=*(size_t*)(world+0x470);
        if(!head || !count || count>65536)__leave;
        memset(snap->terrain,0,sizeof snap->terrain);
        memset(snap->elev,0,sizeof snap->elev);
        memset(snap->water,0,sizeof snap->water);
        int span=MINI_HALF*step;
        MiniZoneNode *node=head->next;
        for(size_t j=0;j<count && node && node!=head;j++,node=node->next){
            int64_t dx=(int64_t)node->x*64-snap->px,dy=(int64_t)node->y*64-snap->py;
            if(dx<-span-64 || dx>span || dy<-span-64 || dy>span)continue;
            BYTE *zone=node->zone;
            if(!zone || *(BYTE**)(zone+8)!=world || *(int*)(zone+16)!=node->x || *(int*)(zone+20)!=node->y)continue;
            for(int x=0;x<64;x+=step){
                int col=MINI_HALF+((int)dx+x)/step;if(col<0||col>=MINI_GRID)continue;
                for(int y=0;y<64;y+=step){
                    int row=MINI_HALF-((int)dy+y)/step;if(row<0||row>=MINI_GRID)continue;
                    int elev=0;BYTE wat=0;
                    unsigned rgb=miniSurface(zone+0x518+(x*64+y)*0x58,&elev,&wat);
                    int idx=row*MINI_GRID+col;
                    snap->terrain[idx]=rgb;
                    snap->elev[idx]=(int16_t)elev;
                    snap->water[idx]=wat;
                    if(rgb)found++;
                }
            }
        }
    }__finally{LeaveCriticalSection(cs);}
    if(found>0)miniApplyElevationShading(snap);
    return found;
}

static int miniDotPriority(int kind){
    switch(kind){
        case MDOT_BOSS:         return 9;
        case MDOT_MYTHIC:       return 8;
        case MDOT_WILD_TAME:    return 7;
        case MDOT_WILD_HOSTILE: return 7;
        case MDOT_PET:          return 6;
        case MDOT_SMITH:        return 5;
        case MDOT_ELITE:        return 4;
        case MDOT_NPC:          return 3;
        default:                return 1;
    }
}

static void updateMiniMap(BYTE *game,BYTE *world,BYTE *player){
    static MiniSnapshot work;
    static BYTE *priorWorld;
    static int priorStep;
    static ULONGLONG next,nextTerrain;
    static int ready;
    if(!fixedMiniMap || !game || !world || !player || !g_isGameExe || retouch || game[0x668]){
        miniVisible=0;ready=0;next=nextTerrain=0;return;
    }
    ULONGLONG now=GetTickCount64();
    if(world!=priorWorld){
        ready=0;next=nextTerrain=0;priorWorld=world;miniVisible=0;
        miniDeathValid=0;
    }
    int step=(miniMapZoom<=0)?1:(miniMapZoom==1?2:3);
    int force=(InterlockedExchange(&miniForceDirty,0)!=0) || (step!=priorStep);
    if(!force && now<next)return;
    next=now+50;
    __try{
        int px=wsFloorDivI64(*(int64_t*)(player+16),65536),py=wsFloorDivI64(*(int64_t*)(player+24),65536);
        // Track per-character home block coordinate for Home marker & /wp home
        if(state.key[0] && wcscmp(miniHomeCharKey,state.key)!=0){
            wcsncpy(miniHomeCharKey,state.key,79);miniHomeCharKey[79]=0;
            miniHomeBlkValid=0;miniDeathValid=0;
            if(file[0]){
                wchar_t hb[48]={0};
                GetPrivateProfileStringW(state.key,L"HomeBlock",L"",hb,48,file);
                int hx=0,hy=0;
                if(hb[0] && swscanf(hb,L"%d,%d",&hx,&hy)==2){
                    miniHomeBlkValid=1;miniHomeBlkX=hx;miniHomeBlkY=hy;
                }
            }
        }
        if(!miniHomeBlkValid && state.hasHome && state.hasRegion &&
           state.regX==state.homeX && state.regY==state.homeY){
            miniHomeBlkValid=1;miniHomeBlkX=px;miniHomeBlkY=py;
            if(state.key[0] && file[0]){
                wchar_t hb[48];swprintf(hb,48,L"%d,%d",px,py);
                WritePrivateProfileStringW(state.key,L"HomeBlock",hb,file);
            }
        }
        int recenterDist=step*10;
        if(force || now>=nextTerrain || abs(px-work.px)>recenterDist || abs(py-work.py)>recenterDist){
            nextTerrain=now+240;
            int oldX=work.px,oldY=work.py,oldStep=work.step;
            work.px=(px/step)*step;work.py=(py/step)*step;work.step=step;
            int cells=miniSample(world,&work,step);
            if(cells<0){
                work.px=oldX;work.py=oldY;work.step=oldStep;nextTerrain=now+50;
                if(abs(px-oldX)>140*step || abs(py-oldY)>140*step)miniVisible=0;
                return;
            }
            priorStep=step;
            static int logged=-1;
            if(logged!=(cells>0)){report("topdown map samples",cells);logged=cells>0;}
            if(!cells){ready=0;miniVisible=0;return;}
            ready=1;
        }
        if(!ready)return;
        work.playerX=px;work.playerY=py;work.step=step;
        float time=*(float*)(world+12);
        work.minutes=time>=0 && time<86400000?(int)(time/60000):-1;
        work.yaw=*(float*)(player+0x30);
        if(!(work.yaw>=-36000 && work.yaw<=36000))work.yaw=0;
        work.biome=state.curBiome;
        work.zoneRing=(int)state.zoneRing;
        if(miniHomeBlkValid){work.hasHome=1;work.homeX=miniHomeBlkX;work.homeY=miniHomeBlkY;}
        else if(state.hasHome){work.hasHome=1;work.homeX=state.homeX*4096+2048;work.homeY=state.homeY*4096+2048;}
        else work.hasHome=0;
        work.hasDeath=miniDeathValid;work.deathX=miniDeathX;work.deathY=miniDeathY;

        uint64_t myPetId=*(uint64_t*)(player+OFF_PET_ID);
        int maxDotDist=MINI_HALF*step;
        work.n=0;
        CreatureList *cl=(CreatureList*)(world+0x40);
        if(cl->head && cl->size<=8192){
            CreatureListNode *cur=cl->head->next;
            for(size_t i=0;i<cl->size && cur && cur!=cl->head && i<1024;i++,cur=cur->next){
                BYTE *c=cur->val;
                if(!c || c==player || !(*(float*)(c+0x180)>0))continue;
                int dx=wsFloorDivI64(*(int64_t*)(c+16),65536)-px;
                int dy=wsFloorDivI64(*(int64_t*)(c+24),65536)-py;
                if(abs(dx)>maxDotDist || abs(dy)>maxDotDist)continue;

                int kind=0;
                BYTE beh=c[0x60];
                int wid=wildId(c);
                if(beh==PET){
                    if(myPetId && *(uint64_t*)(c+8)==myPetId)kind=MDOT_PET;
                }else if(wid>=0){
                    kind=wildTameable(wid)?MDOT_WILD_TAME:MDOT_WILD_HOSTILE;
                }else if(beh==HOSTILE){
                    MobInfo mi=classifyMonster(c,state.zoneRing);
                    if(mi.isBoss)kind=MDOT_BOSS;
                    else if(mCfg.enableAffixes && mi.tier==MOB_MYTHIC)kind=MDOT_MYTHIC;
                    else if((mCfg.enableAffixes && mi.tier>=MOB_ELITE) || eliteMob(c))kind=MDOT_ELITE;
                    else kind=MDOT_HOSTILE;
                }else if(beh==NPC || beh==NPC_INTERACT){
                    if(isSmithNpcClass(c[0x14c]))kind=MDOT_SMITH;
                    else if(npcFindKindFrom(beh,c[0x14c]))kind=MDOT_NPC;
                }
                if(!kind)continue;
                if(work.n<MINI_MAX_DOTS){
                    work.dots[work.n++]=(MiniDot){dx,-dy,kind};
                }else{
                    // Replace a lower-priority normal hostile if buffer is full
                    int prio=miniDotPriority(kind);
                    for(int r=0;r<MINI_MAX_DOTS;r++){
                        if(miniDotPriority(work.dots[r].kind)<prio){
                            work.dots[r]=(MiniDot){dx,-dy,kind};break;
                        }
                    }
                }
            }
        }
        // Sort low-priority dots first so Boss/Mythic/Wild/Pet always paint cleanly on top
        for(int a=1;a<work.n;a++){
            MiniDot key=work.dots[a];int kp=miniDotPriority(key.kind),b=a-1;
            while(b>=0 && miniDotPriority(work.dots[b].kind)>kp){work.dots[b+1]=work.dots[b];b--;}
            work.dots[b+1]=key;
        }
        wchar_t scope[WP_SCOPE_SIZE];
        if(state.player!=player || !wpScope(scope,state.key,g_activeWorldId))scope[0]=0;
        AcquireSRWLockExclusive(&miniLock);
        if(wcscmp(scope,miniWpScope)){
            wcscpy(miniWpScope,scope);
            miniWpValid=0;
        }
        work.hasWp=miniWpValid;work.wpX=miniWpX;work.wpY=miniWpY;
        mini=work;miniSerial++;
        ReleaseSRWLockExclusive(&miniLock);
        miniVisible=1;
    }__except(EXCEPTION_EXECUTE_HANDLER){miniVisible=0;ready=0;nextTerrain=now+1000;}
}

static int wpTravelBusy(void);
static int miniBookCommand(const wchar_t *arg){
    int slot=0,action=wpAction(arg,&slot);
    if(!action)return 0;
    if(action<0){
        queueChat(L"[หมุด] /wp save 1 | /wp show 1 | /wp delete 1 (ช่อง 1–9)",1.f,.8f,.4f);
        return 1;
    }
    wchar_t scope[WP_SCOPE_SIZE],msg[128];
    AcquireSRWLockShared(&miniLock);
    int x=mini.playerX,y=mini.playerY,ready=miniVisible && miniWpScope[0];
    wcscpy(scope,miniWpScope);
    ReleaseSRWLockShared(&miniLock);
    if(!ready || !inWorld || wpTravelBusy()){
        queueChat(L"[หมุด] เปิดมินิแมพแล้วรอให้โหลดโลกเสร็จก่อน",1.f,.8f,.4f);
        return 1;
    }
    if(!wpEntry(file,scope,action,slot,&x,&y)){
        swprintf(msg,128,L"[หมุด] ช่อง %d ว่างหรืออ่านเขียนไม่ได้",slot);
        queueChat(msg,1.f,.8f,.4f);
    }else if(action==WP_SHOW){
        swprintf(msg,128,L"ช่อง %d",slot);
        miniSetWaypointTarget(x,y,msg);
    }else{
        if(action==WP_DELETE){
            wchar_t nameKey[24];swprintf(nameKey,24,L"Name%d",slot);
            WritePrivateProfileStringW(scope,nameKey,NULL,file);
        }
        if(action==WP_SAVE)swprintf(msg,128,L"[หมุด] บันทึกตำแหน่งปัจจุบัน (%d, %d) ในช่อง %d แล้ว",x,y,slot);
        else swprintf(msg,128,L"[หมุด] ลบช่อง %d แล้ว",slot);
        queueChat(msg,.45f,1.f,.92f);
    }
    return 1;
}
static int miniHandleChat(const wchar_t *cmd){
    if(!cmd)return 0;
    if(!_wcsicmp(cmd,L"/map") || !_wcsnicmp(cmd,L"/map ",5)){
        if(retouch){queueChat(L"[มินิแมพ] ใช้ได้เฉพาะโหมด ThaiRPG ปกติ",1.f,.75f,.35f);return 1;}
        const wchar_t *arg=cmd+4;
        while(*arg==L' ')arg++;
        if(!*arg){
            wchar_t line[200];
            static const wchar_t *zn[]={L"ใกล้",L"ปกติ",L"กว้าง"};
            swprintf(line,200,L"[มินิแมพ] %ls • ซูม:%ls • ทรง:%ls • โหมด:%ls • ชัด:%d%%",
                     fixedMiniMap?L"เปิด":L"ซ่อน",zn[miniMapZoom%3],
                     miniMapShape?L"วงกลม":L"ขอบเรียบ",miniMapRotate?L"หมุนตามตัว":L"ทิศเหนือ",miniMapAlpha);
            queueChat(line,.55f,.95f,.85f);
            queueChat(L"[ปุ่มลัดมินิแมพ] F10 ซ่อน/แสดง • Ctrl+F10 โปร่งใส • ] ซูม • [ วงกลม/เหลี่ยม • \\ หมุน/เหนือ • F11 ปักหมุด • /wp home|death|clear",.75f,.88f,.95f);
            return 1;
        }
        if(!_wcsicmp(arg,L"toggle") || !_wcsicmp(arg,L"on") || !_wcsicmp(arg,L"off")){
            if(!_wcsicmp(arg,L"on") && !fixedMiniMap)miniToggleVisible();
            else if(!_wcsicmp(arg,L"off") && fixedMiniMap)miniToggleVisible();
            else if(!_wcsicmp(arg,L"toggle"))miniToggleVisible();
            else queueChat(fixedMiniMap?L"[มินิแมพ] เปิดอยู่แล้ว":L"[มินิแมพ] ซ่อนอยู่แล้ว",.75f,.88f,.95f);
            return 1;
        }
        if(!_wcsicmp(arg,L"zoom")){miniCycleZoom(1);return 1;}
        if(!_wcsnicmp(arg,L"zoom ",5)){
            int z=_wtoi(arg+5);
            if(z>=1 && z<=3){miniMapZoom=z-1;miniSaveConfig();miniTouchVisual();miniCycleZoom(0);return 1;}
        }
        if(!_wcsicmp(arg,L"shape") || !_wcsicmp(arg,L"circle") || !_wcsicmp(arg,L"square")){
            if(!_wcsicmp(arg,L"circle"))miniMapShape=0;
            else if(!_wcsicmp(arg,L"square"))miniMapShape=1;
            miniToggleShape();
            return 1;
        }
        if(!_wcsicmp(arg,L"rotate") || !_wcsicmp(arg,L"north")){
            if(!_wcsicmp(arg,L"north"))miniMapRotate=1;
            miniToggleRotate();
            return 1;
        }
        if(!_wcsicmp(arg,L"native")){
            hideNativeMiniMap=!hideNativeMiniMap;
            miniSaveConfig();
            queueChat(hideNativeMiniMap?L"[มินิแมพ] ปิดมินิแมพเดิมของเกมแล้ว":L"[มินิแมพ] เปิดมินิแมพเดิมของเกมกลับมาแล้ว",.55f,.95f,.85f);
            return 1;
        }
        if(!_wcsnicmp(arg,L"alpha ",6)){
            miniSetAlphaPct(_wtoi(arg+6));
            return 1;
        }
        queueChat(L"[มินิแมพ] คำสั่ง: /map toggle | zoom [1-3] | shape | rotate | alpha <40-100>",1.f,.82f,.42f);
        return 1;
    }
    if(!_wcsicmp(cmd,L"/wp") || !_wcsnicmp(cmd,L"/wp ",4)){
        if(retouch){queueChat(L"[มินิแมพ] ใช้ได้เฉพาะโหมด ThaiRPG ปกติ",1.f,.75f,.35f);return 1;}
        const wchar_t *arg=cmd+3;
        while(*arg==L' ')arg++;
        if(!*arg){miniSetWaypointHere();return 1;}
        if(miniBookCommand(arg))return 1;
        if(!_wcsicmp(arg,L"clear") || !_wcsicmp(arg,L"off")){miniClearWaypoint();return 1;}
        if(!_wcsicmp(arg,L"home")){
            AcquireSRWLockShared(&miniLock);
            int ok=mini.hasHome,hx=mini.homeX,hy=mini.homeY;
            ReleaseSRWLockShared(&miniLock);
            if(ok)miniSetWaypointTarget(hx,hy,L"จุดเกิดบ้าน");
            else queueChat(L"[มินิแมพ] ยังไม่มีพิกัดจุดเกิดบ้าน",1.f,.75f,.4f);
            return 1;
        }
        if(!_wcsicmp(arg,L"death")){
            AcquireSRWLockShared(&miniLock);
            int ok=mini.hasDeath,dx=mini.deathX,dy=mini.deathY;
            ReleaseSRWLockShared(&miniLock);
            if(ok)miniSetWaypointTarget(dx,dy,L"จุดตายล่าสุด");
            else queueChat(L"[มินิแมพ] ยังไม่มีบันทึกจุดตายในรอบนี้",1.f,.75f,.4f);
            return 1;
        }
        int wx=0,wy=0;
        if(swscanf(arg,L"%d %d",&wx,&wy)==2 || swscanf(arg,L"%d,%d",&wx,&wy)==2){
            miniSetWaypointTarget(wx,wy,L"พิกัด");
            return 1;
        }
        queueChat(L"[หมุด] /wp | home | death | clear | X Y | save 1 | show 1 | delete 1 (ช่อง 1–9)",1.f,.82f,.42f);
        return 1;
    }
    return 0;
}
