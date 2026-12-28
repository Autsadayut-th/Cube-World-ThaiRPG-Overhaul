#include "../src/LevelPoints.c"
#include <assert.h>
static BYTE p[0x1600],enemy[0x1600],world[0x100];
static void charge(int cls,int ms){
    state.cls=cls;
    for(int t=0;t<=ms;t+=100)sneakTick(&state,world,p,10000+t,1,0);
}
static void extraSneakChecks(void){
    static BYTE p[0x1600],w[0x100],mobs[2][0x1600];
    *(float*)(p+0x180)=100;
    *(uint64_t*)(p+8)=10;
    state=(State){.player=p};sneakReset(NULL);
    CreatureListNode root={0},first={.val=mobs[0]},second={.val=mobs[1]};
    root.next=&first;first.next=&second;second.next=&root;
    *(CreatureList*)(w+0x40)=(CreatureList){&root,2};
    for(int i=0;i<2;i++){
        mobs[i][0x60]=HOSTILE;*(uint64_t*)(mobs[i]+8)=i+1;
        *(int64_t*)(mobs[i]+0x18)=65536*(2+i);
        *(float*)(mobs[i]+0x180)=100;
    }
    for(int t=0;t<=3000;t+=100)sneakTick(&state,w,p,t,1,0);
    assert(sneak.count==2);
    for(int i=0;i<2;i++)*(float*)(mobs[i]+0x180)=50;
    *(unsigned*)(p+0x70)=1;
    sneakTick(&state,w,p,3100,1,0);
    for(int i=0;i<2;i++)assert(*(float*)(mobs[i]+0x50)==0);
    state.combo=1;sneakTick(&state,w,p,3200,0,0);
    *(uint16_t*)(p+0x128)=0x400;
    *(float*)(p+0x18c)=.4f;
    for(int t=3300;t<=6400;t+=100)sneakTick(&state,w,p,t,0,0);
    assert(sneak.charge==1);
    strcpy(g_activeWorldId,"other");
    sneakTick(&state,w,p,6500,0,0);
    assert(sneak.charge==0 && *(float*)(p+0x18c)==.4f && *(uint16_t*)(p+0x128)==0x400);
    for(int i=0;i<6;i++){
        int y=102+i*55;
        assert(hitAdventure(254,y+14)==CMD_ADV_UP_BASE+i && hitAdventure(351,y+43)==CMD_ADV_UP_BASE+i);
        assert(hitAdventure(351,y+44)!=CMD_ADV_UP_BASE+i);
    }
    puts("PASS ambiguous hits, world reset, native flag ownership, all adventure hit boundaries");
}

int main(void){
    active=inWorld=1;state.player=p;
    *(float*)(p+0x180)=100;*(uint64_t*)(p+8)=1;
    *(float*)(p+0x18C)=.15f;*(uint16_t*)(p+0x128)=0x41;
    *(uint64_t*)(enemy+8)=2;enemy[0x60]=HOSTILE;
    *(float*)(enemy+0x180)=100;*(int64_t*)(enemy+0x18)=2*65536;
    CreatureListNode head={0},unit={.val=enemy};
    head.next=&unit;unit.next=&head;*(CreatureList*)(world+0x40)=(CreatureList){&head,1};
    charge(CLS_WARRIOR,1500);assert(sneak.charge>.49f && sneak.charge<.51f);
    assert(*(uint16_t*)(p+0x128)==0x441);
    sneakTick(&state,world,p,11600,1,1);
    assert(!sneak.charge && *(float*)(p+0x18C)==.15f && *(uint16_t*)(p+0x128)==0x41);
    charge(CLS_ROGUE,1500);assert(sneakReady(11500) && !sneakReady(12151));
    sneak.readyUntil=GetTickCount64()+1000;
    float chance=.1f;crit(NULL,p,&chance);assert(chance==1.f);
    sneak.readyUntil=12150;
    *(unsigned*)(p+0x70)=1;*(float*)(enemy+0x180)=90;
    sneakTick(&state,world,p,11600,1,0);
    assert(*(float*)(enemy+0x50)==4.f && !sneak.charge && sneak.spent);
    assert(*(float*)(p+0x18C)==.15f);
    state.combo=1;sneakTick(&state,world,p,11700,0,0);
    charge(CLS_WARRIOR,3000);assert(sneakReady(13000));
    *(unsigned*)(p+0x70)=2;
    sneakTick(&state,world,p,13100,0,0);
    assert(*(float*)(enemy+0x50)==4.f && !sneak.charge);
    state.combo=2;charge(CLS_ROGUE,1500);
    *(float*)(p+0x180)=0;sneakTick(&state,world,p,11600,1,0);
    assert(!sneak.charge && *(uint16_t*)(p+0x128)==0x41);
    assert(ADV_COUNT==6 && hitAdventure(260,400)==CMD_ADV_UP_BASE+ADV_DIVE);
    assert(hitAdventure(650,90)==CMD_TRAVEL_BUY_BASE && CMD_TRAVEL_BUY_BASE!=CMD_ADV_UP_BASE+ADV_DIVE);
    wchar_t tmp[MAX_PATH];assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"div",0,file));
    WritePrivateProfileStringW(L"hero",L"AdvSkill1",L"3",file);
    WritePrivateProfileStringW(L"hero",L"AdvSkill4",L"9",file);
    Pillar4State a;loadPillar4Ini(&a,L"hero",file);
    assert(a.advRank[ADV_SAIL]==9 && !a.advRank[ADV_DIVE]);
    applyAdventureSkillsToCreature(p,10,&a);
    int baseline=*(int*)(p+0xB60);assert(baseline==*(int*)(p+0xB64));
    a.advRank[ADV_DIVE]=2;savePillar4Ini(&a,L"hero",file);
    loadPillar4Ini(&a,L"hero",file);assert(a.advRank[ADV_DIVE]==2);
    applyAdventureSkillsToCreature(p,10,&a);applyAdventureSkillsToCreature(p,10,&a);
    assert(*(int*)(p+0xB60)==baseline && *(int*)(p+0xB64)==baseline+12);
    assert(DeleteFileW(file));
    extraSneakChecks();
    puts("PASS sneak, charge, ambush, recoil, death, dive, legacy INI and hitboxes");
}
