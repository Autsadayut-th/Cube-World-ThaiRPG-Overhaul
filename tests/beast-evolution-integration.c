#include "../src/LevelPoints.c"
#include <assert.h>
static BYTE hero[0x2000],cat[0x2000],mob[0x2000],bag[0xa4];
static MsvcVec tabs[5];
static void observe(void){
    wildPetIdentity(hero,cat,wildId(cat),0);
    wildPetIdentity(hero,cat,wildId(cat),0);
    beastObserve(hero,cat);
}
static void hunt(void){
    for(int i=1;i<=BEAST_GOAL;i++){
        *(uint64_t*)(mob+8)=i;
        beastKill(hero,mob,hero,1);
        beastKill(hero,mob,hero,1);
        assert(beast.view.bond==i);
    }
}
static void clickBeast(int x){
    opened=ui.mode=PANEL_ADVENTURE;ui.beast=beast.view;
    int cmd=panelHit(opened,x,565);assert(cmd>=CMD_BEAST_ATTACK && cmd<=CMD_BEAST_CANCEL);
    command(cmd);
}
int main(void){
    wchar_t tmp[MAX_PATH];assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"b44",0,file));
    wcscpy(state.key,L"hero");state.player=hero;wildEnabled=1;
    *(MsvcVec*)(hero+0x9f0)=(MsvcVec){(BYTE*)tabs,(BYTE*)(tabs+5),(BYTE*)(tabs+5)};
    BYTE *eq=hero+OFF_EQUIP_PET;eq[0]=20;eq[4]=30;eq[8]=11;
    *(uint64_t*)(hero+OFF_PET_ID)=*(uint64_t*)(cat+8)=123;
    cat[0x60]=PET;*(int*)(cat+0x64)=30;*(float*)(cat+0x180)=100;
    mob[0x60]=HOSTILE;wildStyle(cat+0x78,2);
    observe();assert(!beastLive());
    beastEnabled=1;observe();assert(beastLive() && !beast.view.bond);
    *(uint64_t*)(mob+8)=77;beastKill(hero,mob,mob,0);assert(!beast.view.bond);
    hunt();clickBeast(450);assert(ui.beastChoice==BEAST_ATTACK);
    clickBeast(450);observe();assert(!beast.view.path && !beastPending && !ui.beastChoice);
    clickBeast(450);clickBeast(650);assert(beastPending);
    eq[8]=12;observe();assert(!beast.view.bond && !beast.view.path && !beastPending);
    hunt();clickBeast(650);clickBeast(450);observe();
    assert(beastBonus(hero,3)==500 && !beastBonus(hero,1));
    eq[8]=11;assert(!beastBonus(hero,3));observe();
    assert(beast.view.bond==BEAST_GOAL && !beast.view.path);
    clickBeast(450);clickBeast(650);observe();
    assert(beastBonus(hero,1)==300 && beastBonus(hero,2)==300 && !beastBonus(hero,3));
    beastReset();wildResetPets();eq[1]=0xaa;
    *(uint64_t*)(hero+OFF_PET_ID)=*(uint64_t*)(cat+8)=987;
    observe();assert(beastBonus(hero,1)==300);
    strcpy(g_activeWorldId,"world_other");observe();assert(!beast.view.bond && !beastBonus(hero,1));
    strcpy(g_activeWorldId,"world_default");wcscpy(state.key,L"another");observe();assert(!beast.view.bond);
    wcscpy(state.key,L"hero");observe();assert(beastBonus(hero,1)==300);
    *(int*)bag=1;memcpy(bag+4,eq,0xa0);bag[5]=0;
    tabs[4]=(MsvcVec){bag,bag+sizeof bag,bag+sizeof bag};
    observe();assert(beast.view.blocked && !beastBonus(hero,1));
    bag[12]=13;observe();assert(beastBonus(hero,1)==300);
    eq[0]=0;assert(!beastBonus(hero,1));observe();assert(!beast.view.session);
    eq[0]=20;observe();assert(beastLive());
    assert(WritePrivateProfileStringW(state.key,beast.key,L"corrupt",file));
    beastReset();observe();assert(beast.view.blocked && !beastBonus(hero,1));
    assert(DeleteFileW(file));
    puts("PASS mooncat progression, previews, cancel, stale confirmation, both paths, reload, scopes, duplicates, detach, corrupt save");
}
