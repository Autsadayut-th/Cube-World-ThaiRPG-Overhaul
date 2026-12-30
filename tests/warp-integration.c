#include "../src/LevelPoints.c"
#include <assert.h>
static _Alignas(16) BYTE gameBuf[0x3000],hero[0x2000],worldBuf[0x600],zoneBuf[0x59000];
static void runWarp(const wchar_t *cmd){
    assert(warpChat(cmd));
    warpTick(gameBuf,worldBuf,hero);
    assert(!warpPending.player);
}
int main(void){
    active=inWorld=1;
    state.player=hero;
    wcscpy(state.key,L"Bew");
    wchar_t tmp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"wrp",0,file));
    *(float*)(hero+0x180)=100;
    int64_t *pos=(int64_t*)(hero+0x10);
    const int64_t dest=-32LL*65536+32768,origin=dest+5*65536;
    pos[0]=dest-100;pos[1]=32*65536+32768;pos[2]=72*65536;
    *(int*)(hero+0x150)=123;
    CRITICAL_SECTION *cs=(CRITICAL_SECTION*)(worldBuf+0x3f0);
    InitializeCriticalSection(cs);
    MiniZoneNode head={0},node={.next=&head,.x=-1,.zone=zoneBuf};
    head.next=&node;
    *(MiniZoneNode**)(worldBuf+0x468)=&head;
    *(size_t*)(worldBuf+0x470)=1;
    *(BYTE**)(zoneBuf+8)=worldBuf;
    *(int*)(zoneBuf+16)=-1;
    BYTE block[6]={1,2,3,4,1,0};
    for(int i=0;i<4096;i++){
        BYTE *field=zoneBuf+0x518+i*0x58;
        *(int*)(field+0x3c)=70;
        MsvcVec *v=(MsvcVec*)(field+0x40);
        v->first=block;v->last=v->end=block+6;
    }
    assert(!warpChat(L"/warped"));
    runWarp(L"/warp save 9");
    pos[0]=origin;
    runWarp(L"/WARP 9");
    assert(pos[0]==dest && pos[2]==72*65536 && *(int*)(hero+0x150)==123 && *(float*)(hero+0x180)==100);
    assert(*(int64_t*)(gameBuf+0x1dc0)==pos[0]);
    runWarp(L"/warp back");
    assert(pos[0]==origin && pos[2]==72*65536);
    runWarp(L"/warp -1 0oops");
    runWarp(L"/warp 9999999999999 0");
    runWarp(L"/warp 410000000 410000000");
    assert(pos[0]==origin);
    assert(warpChat(L"/warp 9"));
    strcpy(g_activeWorldId,"other");
    warpTick(gameBuf,worldBuf,hero);
    runWarp(L"/warp back");runWarp(L"/warp 9");
    assert(pos[0]==origin);
    strcpy(g_activeWorldId,"world_default");
    wcscpy(state.key,L"Other");
    runWarp(L"/warp 9");runWarp(L"/warp back");
    wcscpy(state.key,L"Bew");
    g_wgMpClientBypass=1;runWarp(L"/warp 9");g_wgMpClientBypass=0;
    *(float*)(hero+0x180)=0;runWarp(L"/warp 9");
    assert(pos[0]==origin);
    *(float*)(hero+0x180)=100;
    runWarp(L"/warp -32,32");
    assert(pos[0]==dest);
    runWarp(L"/warp back");
    assert(wpScope(miniWpScope,state.key,g_activeWorldId));
    miniWpValid=1;miniWpX=-32;miniWpY=32;
    runWarp(L"/warp wp");
    assert(pos[0]==dest);
    mini.hasHome=mini.hasDeath=1;
    mini.homeX=mini.deathX=-32;mini.homeY=mini.deathY=32;
    miniVisible=1;
    mini.n=1;
    mini.playerY=34;mini.playerX=-31;
    mini.dots[0].x=-1;mini.dots[0].y=2;
    const wchar_t *targets[]={L"/warp home",L"/warp death",L"/warp smith",L"/warp town",
                              L"/warp boss",L"/warp npc",L"/warp wild"};
    int kinds[]={0,0,NAV_SMITH,NAV_SMITH,NAV_BOSS,NAV_NPC,NAV_WILD};
    for(int i=0;i<7;i++){
        mini.dots[0].kind=miniDotForNavKind(kinds[i]);
        pos[0]=origin;
        runWarp(targets[i]);
        int dx=wsFloorDivI64(pos[0],65536)+32,dy=wsFloorDivI64(pos[1],65536)-32;
        int gap=i<2?0:i==4?18:i==6?12:4;
        assert(dx*dx+dy*dy>=gap*gap && (gap || (!dx && !dy)));
    }
    pos[0]=origin;
    miniVisible=0;
    runWarp(L"/warp wild");
    assert(pos[0]==origin);
    mini.n=0;
    block[4]=2;
    assert(warpChat(L"/warp 9"));
    warpTick(gameBuf,worldBuf,hero);
    assert(warpPending.player && pos[0]==origin);
    warpPending.when-=1800;warpPending.retry=0;
    warpTick(gameBuf,worldBuf,hero);
    assert(!warpPending.player && pos[0]==origin);
    block[4]=1;
    BYTE water[6]={1,2,3,4,2,0};
    MsvcVec *center=(MsvcVec*)(zoneBuf+0x518+(32*64+32)*0x58+0x40);
    center->first=water;center->last=center->end=water+6;
    runWarp(L"/warp 9");
    assert(pos[0]!=dest && pos[0]!=origin);
    int64_t original[3];
    memcpy(original,pos,sizeof original);
    g_isGameExe=1;
    assert(warpChat(L"/warp 3000 3000"));
    warpTick(gameBuf,worldBuf,hero);
    assert(warpLoading());
    assert(warpChat(L"/warp 9") && warpLoading());
    warpPending.when-=4600;warpPending.retry=0;
    warpTick(gameBuf,worldBuf,hero);
    assert(!warpLoading() && !memcmp(original,pos,sizeof original));
    DeleteCriticalSection(cs);
    DeleteFileW(file);
    return 0;
}
