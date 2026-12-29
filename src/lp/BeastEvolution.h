#pragma once
// Prototype. Only the game thread reads inventory. UI requests include a
// session number so a click cannot follow the player to another pet.
enum { BEAST_GOAL=20, BEAST_ATTACK=1, BEAST_GUARD=2 };
typedef struct { unsigned session,bond,path; int blocked; } BeastView;
typedef struct { unsigned bond,path; } BeastSave;
static int beastEnabled;
static unsigned beastSerial;
static struct {
    BeastView view;
    wchar_t character[80],key[112];
    char world[64];
    uint64_t uid,hash,last,kill[16],time[16];
    unsigned cursor;
} beast;
static volatile LONG64 beastPending;
// Confirm on the opposite side to avoid accidental evolution on double click.
static int beastButton(unsigned choice,int right){
    if(!choice)return right?CMD_BEAST_GUARD:CMD_BEAST_ATTACK;
    return (choice==BEAST_ATTACK)==right?CMD_BEAST_CONFIRM:CMD_BEAST_CANCEL;
}
static void beastReset(void){
    memset(&beast,0,sizeof beast);
    InterlockedExchange64(&beastPending,0);
}
// Item padding, bag positions and transient creature IDs cannot distinguish
// two identical saved items. Refuse ambiguous or incomplete inventory reads.
static int beastUnique(const BYTE *p,uint64_t hash){
    const MsvcVec *tabs=(const MsvcVec*)(p+0x9f0);
    uintptr_t a=(uintptr_t)tabs->first,b=(uintptr_t)tabs->last;
    if(!a || b<a || b>(uintptr_t)tabs->end || (b-a)%sizeof(MsvcVec) ||
       b-a<5*sizeof(MsvcVec) || b-a>16*sizeof(MsvcVec))return 0;
    const MsvcVec *pets=(const MsvcVec*)tabs->first+4;
    a=(uintptr_t)pets->first;b=(uintptr_t)pets->last;
    if((!a && b) || b<a || b>(uintptr_t)pets->end || (b-a)%0xa4 || b-a>256*0xa4)return 0;
    for(size_t i=0;i<(b-a)/0xa4;i++){
        const BYTE *st=pets->first+i*0xa4;
        if(*(const int*)st>0 && st[4]==20 && wildPetItemHash(st+4)==hash)return 0;
    }
    return 1;
}
static int beastLive(void){
    return beastEnabled && wildEnabled && !retouch && !g_wgMpClientBypass && !inventoryCoversMap &&
        beast.view.session && !beast.view.blocked && wildActive.stable && wildActive.player==state.player &&
        wildActive.uid==beast.uid && wildActive.hash==beast.hash && GetTickCount64()-beast.last<750 &&
        !wcscmp(beast.character,state.key) && !strcmp(beast.world,g_activeWorldId);
}
static int beastWrite(unsigned bond,unsigned path){
    BeastSave save={bond,path};
    if(!WritePrivateProfileStructW(beast.character,beast.key,&save,sizeof save,file)){
        queueChat(L"บันทึกสายสัมพันธ์ไม่ได้ • คงค่าเดิม",1,.6f,.3f);return 0;
    }
    beast.view.bond=bond;beast.view.path=path;
    return 1;
}
static void beastObserve(const BYTE *p,const BYTE *pet){
    if(!beastEnabled || !wildEnabled || retouch || g_wgMpClientBypass || inventoryCoversMap ||
       !p || p!=state.player || !pet || !wildActive.stable || wildActive.entity!=pet ||
       wildActive.player!=p || wildId(pet)!=2 || pet[0x60]!=PET || !(*(const float*)(pet+0x180)>0) ||
       *(const uint64_t*)(p+OFF_PET_ID)!=wildActive.uid || *(const uint64_t*)(pet+8)!=wildActive.uid ||
       p[OFF_EQUIP_PET]!=20 || wildPetItemHash(p+OFF_EQUIP_PET)!=wildActive.hash ||
       !state.key[0] || !g_activeWorldId[0] || !file[0]){beastReset();return;}
    uint64_t hash=wildActive.hash;
    int unique=0;
    __try { unique=beastUnique(p,hash); } __except(EXCEPTION_EXECUTE_HANDLER){unique=0;}
    if(!unique){beastReset();beast.view.blocked=1;return;}
    if(!beastLive()){
        beastReset();
        wcscpy(beast.character,state.key);strcpy(beast.world,g_activeWorldId);
        beast.hash=hash;beast.uid=wildActive.uid;
        wchar_t world[64];
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,beast.world,-1,world,64))return;
        swprintf(beast.key,112,L"Beast44_%ls_%016llx",world,(unsigned long long)hash);
        BeastSave saved={0};wchar_t probe[4];
        GetPrivateProfileStringW(state.key,beast.key,L"-",probe,4,file);
        if(wcscmp(probe,L"-") && (!GetPrivateProfileStructW(state.key,beast.key,&saved,sizeof saved,file) ||
           saved.bond>BEAST_GOAL || saved.path>BEAST_GUARD || (saved.path && saved.bond<BEAST_GOAL))){
            beast.view.blocked=1;return;
        }
        if(!++beastSerial)++beastSerial;
        beast.view=(BeastView){beastSerial,saved.bond,saved.path,0};
    }
    beast.last=GetTickCount64();
    uint64_t request=InterlockedExchange64(&beastPending,0);
    unsigned path=(unsigned)request;
    if((request>>32)==beast.view.session && (path==BEAST_ATTACK || path==BEAST_GUARD) &&
       beast.view.bond==BEAST_GOAL && !beast.view.path && beastWrite(BEAST_GOAL,path))
        queueChat(path==BEAST_ATTACK?L"แมวเงาจันทร์ • ปลดล็อกกรงเล็บจันทร์":L"แมวเงาจันทร์ • ปลดล็อกเกราะจันทร์",.5f,1,.8f);
}
static void beastKill(const BYTE *p,const BYTE *target,const BYTE *attacker,int byPlayer){
    if(!beastLive() || p!=state.player || target[0x60]!=HOSTILE || beast.view.bond>=BEAST_GOAL ||
       *(const uint64_t*)(p+OFF_PET_ID)!=beast.uid || wildPetItemHash(p+OFF_EQUIP_PET)!=beast.hash ||
       (!byPlayer && (attacker[0x60]!=PET || *(const uint64_t*)(attacker+8)!=beast.uid)))return;
    uint64_t id=*(const uint64_t*)(target+8),now=GetTickCount64();
    if(!id)return;
    for(int i=0;i<16;i++)if(id==beast.kill[i] && now-beast.time[i]<3000)return;
    if(!beastWrite(beast.view.bond+1,0))return;
    unsigned slot=beast.cursor++%16;beast.kill[slot]=id;beast.time[slot]=now;
    if(beast.view.bond==BEAST_GOAL)queueChat(L"แมวเงาจันทร์พร้อมวิวัฒนาการ • เปิดหน้าผจญภัย",.5f,1,.8f);
}
static unsigned beastBonus(const BYTE *p,int stat){
    if(stat<1 || stat>3 || !beastLive() || p!=state.player ||
       *(const uint64_t*)(p+OFF_PET_ID)!=beast.uid || wildPetItemHash(p+OFF_EQUIP_PET)!=beast.hash)return 0;
    if(beast.view.path==BEAST_ATTACK && (stat==1 || stat==2))return 300;
    if(beast.view.path==BEAST_GUARD && stat==3)return 500;
    return 0;
}
