#pragma once

// Chat submits one short-lived request. Only the game update may move a player.
typedef struct {
    BYTE *player;
    wchar_t scope[WP_SCOPE_SIZE],arg[65];
    ULONGLONG when,retry;
    int staging,x,y;
    int64_t ox,oy,oz;
} WarpRequest;
static WarpRequest warpPending;
// Called by world travel on the same update thread, before warpTick.
static int warpLoading(void){
    return warpPending.player && warpPending.staging && GetTickCount64()-warpPending.when<5000;
}
static struct {
    wchar_t scope[WP_SCOPE_SIZE];
    int64_t x,y;
} warpBack;

static void warpNotice(const wchar_t *text){queueChat(text,.6f,.93f,1.f);}
static int warpChat(const wchar_t *cmd){
    if(_wcsnicmp(cmd,L"/warp",5) || (cmd[5] && cmd[5]!=L' '))return 0;
    const wchar_t *arg=cmd+5;
    while(*arg==L' ')arg++;
    if(!*arg || !_wcsicmp(arg,L"help")){
        warpNotice(L"[วาร์ป] /warp save 1 • /warp 1–9 • /warp back • /wp delete 1");
        warpNotice(L"/warp home | death | wp | smith | npc | boss | wild | X Y");
        return 1;
    }
    AcquireSRWLockExclusive(&lock);
    if(warpPending.player){
        warpNotice(L"[วาร์ป] กำลังตรวจจุดลง กรุณารอสักครู่");
    }else if(retouch || g_wgMpClientBypass || !state.player || wpTravelBusy() ||
       !wpScope(warpPending.scope,state.key,g_activeWorldId)){
        warpPending.player=NULL;
        warpNotice(L"[วาร์ป] ใช้ได้เมื่อเข้าโลก ThaiRPG ปกติแล้วเท่านั้น");
    }else{
        warpPending.retry=0;warpPending.staging=0;
        warpPending.player=state.player;
        warpPending.when=GetTickCount64();
        wcscpy(warpPending.arg,arg);
    }
    ReleaseSRWLockExclusive(&lock);
    return 1;
}

static int warpCoords(const wchar_t *arg,int *x,int *y){
    wchar_t *end;
    errno=0;
    long a=wcstol(arg,&end,10);
    if(errno || end==arg || (*end!=L' ' && *end!=L','))return 0;
    const wchar_t *second=end+1;
    long b=wcstol(second,&end,10);
    if(errno || end==second || *end)return 0;
    *x=a;*y=b;
    return 1;
}

static int warpTarget(const wchar_t *scope,const wchar_t *arg,int *x,int *y){
    if(arg[0]>=L'1' && arg[0]<=L'9' && !arg[1])
        return wpEntry(file,scope,WP_SHOW,arg[0]-L'0',x,y);
    if(warpCoords(arg,x,y))return 1;
    int ok=0;
    AcquireSRWLockShared(&miniLock);
    if(!wcscmp(scope,miniWpScope)){
        if(!_wcsicmp(arg,L"home")){ok=mini.hasHome;*x=mini.homeX;*y=mini.homeY;}
        else if(!_wcsicmp(arg,L"death")){ok=mini.hasDeath;*x=mini.deathX;*y=mini.deathY;}
        else if(!_wcsicmp(arg,L"wp")){ok=miniWpValid;*x=miniWpX;*y=miniWpY;}
        else if(miniVisible){
            int kind=!_wcsicmp(arg,L"smith") || !_wcsicmp(arg,L"town")?NAV_SMITH:
                     !_wcsicmp(arg,L"npc")?NAV_NPC:!_wcsicmp(arg,L"boss")?NAV_BOSS:
                     !_wcsicmp(arg,L"wild")?NAV_WILD:0;
            int dist;
            if(kind)ok=miniFindNearestDot(&mini,miniDotForNavKind(kind),x,y,&dist);
        }
    }
    ReleaseSRWLockShared(&miniLock);
    return ok;
}

// // Only borrow zone pointers while holding the terrain lock. No game calls,
// logging or waiting on another lock inside this section.
typedef struct { int zx,zy; BYTE *zone[5][5]; } WarpGrid;
static int warpDry(WarpGrid *g,int x,int y,int *h){
    int u=wsFloorDivI64(x,64),v=wsFloorDivI64(y,64);
    int i=u-g->zx+2,j=v-g->zy+2;
    if((unsigned)i>=5 || (unsigned)j>=5 || !g->zone[i][j])return 0;
    BYTE *field=g->zone[i][j]+0x518+((x-u*64)*64+(y-v*64))*0x58;
    BYTE water=0;
    return miniSurface(field,h,&water) && !water && *h>=-8192 && *h<=8192;
}

typedef struct { int x,y,gap; } WarpAvoid;
static int warpSafe(WarpGrid *g,int x,int y,WarpAvoid *avoid,int count,int *h){
    if(!warpDry(g,x,y,h))return 0;
    for(int n=0;n<count;n++){
        int64_t dx=(int64_t)x-avoid[n].x,dy=(int64_t)y-avoid[n].y;
        int gap=avoid[n].gap;
        if(dx>-gap && dx<gap && dy>-gap && dy<gap && dx*dx+dy*dy<gap*gap)return 0;
    }
    for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
        int k;
        if((i||j) && (!warpDry(g,x+i,y+j,&k) || abs(k-*h)>1))return 0;
    }
    return 1;
}

enum { WARP_BUSY, WARP_MISSING, WARP_UNSAFE, WARP_OK };
static int warpLanding(BYTE *world,const wchar_t *scope,int x,int y,int gap,int *lx,int *ly,int *height){
    WarpAvoid avoid[MINI_MAX_DOTS+1];
    int count=0;
    if(gap)avoid[count++]=(WarpAvoid){x,y,gap};
    if(!TryAcquireSRWLockShared(&miniLock))return WARP_BUSY;
    if(!wcscmp(scope,miniWpScope)){
        for(int i=0;i<mini.n && i<MINI_MAX_DOTS;i++){
            MiniDot d=mini.dots[i];
            int radius=(d.kind==MDOT_BOSS || d.kind==MDOT_MYTHIC)?18:
                (d.kind==MDOT_WILD_HOSTILE || d.kind==MDOT_ELITE || d.kind==MDOT_HOSTILE)?10:
                d.kind==MDOT_WILD_TAME?6:0;
            if(radius)avoid[count++]=(WarpAvoid){mini.playerX+d.x,mini.playerY-d.y,radius};
        }
    }
    ReleaseSRWLockShared(&miniLock);
    WarpGrid g={.zx=wsFloorDivI64(x,64),.zy=wsFloorDivI64(y,64)};
    CRITICAL_SECTION *cs=(CRITICAL_SECTION*)(world+0x3f0);
    if(!TryEnterCriticalSection(cs))return WARP_BUSY;
    int result=WARP_MISSING;
    __try{
        MiniZoneNode *head=*(MiniZoneNode**)(world+0x468);
        size_t size=*(size_t*)(world+0x470);
        if(!head || size>65536)__leave;
        MiniZoneNode *n=head->next;
        for(size_t k=0;k<size && n && n!=head;k++,n=n->next){
            int64_t i=(int64_t)n->x-g.zx+2,j=(int64_t)n->y-g.zy+2;
            if(i<0 || i>=5 || j<0 || j>=5)continue;
            BYTE *zone=n->zone;
            if(zone && *(BYTE**)(zone+8)==world && *(int*)(zone+16)==n->x && *(int*)(zone+20)==n->y)
                g.zone[i][j]=zone;
        }
        if(!g.zone[2][2])__leave;
        result=WARP_UNSAFE;
        // Dense close to the goal, then sample wider rings to find shore.
        for(int r=gap;r<=96;r+=r<16?1:4){
            int step=r<16?1:4;
            for(int t=-r;t<=r;t+=step)for(int side=0;side<(r?4:1);side++){
                int a=x+(side<2?t:side==2?-r:r),b=y+(side>=2?t:side?-r:r);
                if(!wsPosInWorldCell(g_activeCellId,(int64_t)a*65536,(int64_t)b*65536))continue;
                if(warpSafe(&g,a,b,avoid,count,height)){
                    *lx=a;*ly=b;result=WARP_OK;__leave;
                }
            }
        }
    }__except(EXCEPTION_EXECUTE_HANDLER){result=WARP_BUSY;}
    LeaveCriticalSection(cs);
    return result;
}

static void warpTick(BYTE *game,BYTE *world,BYTE *p){
    if(!warpPending.player)return;
    ULONGLONG now=GetTickCount64();
    if(now<warpPending.retry)return;
    WarpRequest r=warpPending;
    warpPending.player=NULL;
    wchar_t scope[WP_SCOPE_SIZE],msg[128];
    if(!game || !world || !p || p!=r.player || p!=state.player || !inWorld ||
       retouch || g_wgMpClientBypass || wpTravelBusy() ||
       !wpScope(scope,state.key,g_activeWorldId) || wcscmp(scope,r.scope) ||
       !(*(float*)(p+0x180)>0)){
        warpNotice(L"[วาร์ป] ยกเลิก เพราะตัวละครหรือโลกยังไม่พร้อม");return;
    }
    int64_t px=*(int64_t*)(p+0x10),py=*(int64_t*)(p+0x18),pz=*(int64_t*)(p+0x20);
    if(!wsPosInWorldCell(g_activeCellId,px,py))return;
    if(!r.staging && now-r.when>3000){warpNotice(L"[วาร์ป] หมดเวลาตรวจพื้นที่");return;}
    int slot=0,x=0,y=0;
    if(wpAction(r.arg,&slot)==WP_SAVE){
        x=wsFloorDivI64(px,65536);y=wsFloorDivI64(py,65536);
        if(!wpEntry(file,scope,WP_SAVE,slot,&x,&y)){warpNotice(L"[วาร์ป] บันทึกไม่ได้");return;}
        swprintf(msg,128,L"[วาร์ป] บันทึกช่อง %d (%d, %d) แล้ว",slot,x,y);
        warpNotice(msg);return;
    }
    int back=!_wcsicmp(r.arg,L"back");
    int64_t dx,dy,dz;
    if(r.staging){
        x=r.x;y=r.y;dx=(int64_t)x*65536+32768;dy=(int64_t)y*65536+32768;
        px=r.ox;py=r.oy;pz=r.oz;
    }else if(back){
        if(wcscmp(scope,warpBack.scope)){warpNotice(L"[วาร์ป] ยังไม่มีจุดย้อนกลับ");return;}
        dx=warpBack.x;dy=warpBack.y;
        x=wsFloorDivI64(dx,65536);y=wsFloorDivI64(dy,65536);
    }else{
        if(!warpTarget(scope,r.arg,&x,&y)){
            warpNotice(L"[วาร์ป] ไม่พบจุดหมาย • พิมพ์ /warp ดูวิธีใช้");return;
        }
        dx=(int64_t)x*65536+32768;dy=(int64_t)y*65536+32768;
    }
    const int64_t limit=(int64_t)WS_CELL_MIN_BOUND*4096*65536;
    if(!wsPosInWorldCell(g_activeCellId,dx,dy) ||
       (!g_activeCellId && (dx<=-limit || dx>=limit || dy<=-limit || dy>=limit))){
        warpNotice(L"[วาร์ป] พิกัดอยู่นอกขอบเขตโลก");return;
    }
        int gap=!_wcsicmp(r.arg,L"boss")?18:!_wcsicmp(r.arg,L"wild")?12:
        (!_wcsicmp(r.arg,L"town") || !_wcsicmp(r.arg,L"smith") || !_wcsicmp(r.arg,L"npc"))?4:0;
    int lx,ly,h;
    int status=warpLanding(world,scope,x,y,gap,&lx,&ly,&h);
    if(status!=WARP_OK){
        // Distant zones stream around the player. Wait above terrain until
        // the real columns load, then land or return to the original position.
        if(status==WARP_MISSING && !r.staging && g_isGameExe &&
           (llabs(px-dx)>128LL*65536 || llabs(py-dy)>128LL*65536)){
            r.staging=1;r.x=x;r.y=y;r.ox=px;r.oy=py;r.oz=pz;r.when=now;
            warpNotice(L"[วาร์ป] กำลังโหลดพื้นที่");
        }
        if(now-r.when<(r.staging?4500:1500)){
            if(r.staging)wsMovePosition(game,p,dx,dy,320LL*65536);
            r.retry=now+80;warpPending=r;return;
        }
        if(r.staging)wsMovePosition(game,p,px,py,pz);
        warpNotice(L"[วาร์ป] ไม่พบพื้นแห้งที่ปลอดภัย ยกเลิกการวาร์ป");return;
    }
    // Let the engine update native inventory regions. Writing 4096-block
    // RPG indices here transiently unequips gear and rescales health.
    dx=(int64_t)lx*65536+32768;dy=(int64_t)ly*65536+32768;
    dz=((int64_t)h+2)*65536;
    wsMovePosition(game,p,dx,dy,dz);
    wcscpy(warpBack.scope,scope);
    warpBack.x=px;warpBack.y=py;
    swprintf(msg,128,L"[วาร์ป] ถึง (%d, %d) • /warp back ย้อนกลับ",wsFloorDivI64(dx,65536),wsFloorDivI64(dy,65536));
    warpNotice(msg);
}
