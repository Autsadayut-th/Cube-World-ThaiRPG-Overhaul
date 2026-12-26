#include "../src/LevelPoints.c"
#include <assert.h>
int main(void){
    wchar_t tmp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"fge",0,file));
    _Alignas(16) BYTE player[0x2000]={0};
    BYTE *a=player+0x278+6*0xA0,*b=a+0xA0;
    int *gold=(int*)(player+0xAAC);
    *gold=1000000;a[0]=3;a[1]=2;a[4]=32;a[8]=77;a[20]=3;
    wcscpy(state.key,L"Demo");state.player=player;state.nearSmith=1;
    active=1;
    readHand(&state,player,5);
    assert(!state.forge[5].rank);
    float base=100;bonus(player,&base,1);
    assert(storeCount(&state,state.forge[5].weaponKey,16+7));
    state.forge[5]=(ForgeItemInfo){0};
    readHand(&state,player,5);
    float v=100;bonus(player,&v,1);assert(v==base && state.forge[5].cracked);
    int old=*gold;
    assert(executeForgeUpgrade(&state,player,5,0));
    assert(*gold==old-(int)temperPrice(7,3,1));
    assert(!state.forge[5].cracked && state.forge[5].rank==7);
    v=100;bonus(player,&v,1);assert(fabsf(v-base*1.105f)<.001f);
    memcpy(b,a,160);a[0]=0;b[12]=33;
    refreshForgeSnapshot(&state,player);
    assert(!state.forge[5].present && state.forge[6].rank==7);
    old=*gold;
    assert(!executeForgeUpgrade(&state,player,6,1) && *gold==old);
    for(int i=0;i<100;i++)bossStone(&state,0);
    assert(state.stones==0);
    for(int i=0;i<500 && state.stones<20;i++)bossStone(&state,1);
    assert(state.stones==20);
    for(int i=0;i<100 && state.forge[6].rank<10 && state.stones;i++)
        assert(executeForgeUpgrade(&state,player,6,1));
    assert(state.forge[6].rank==10);
    old=*gold;assert(!executeForgeUpgrade(&state,player,6,0) && *gold==old);
    State other={0};wcscpy(other.key,L"Other");readHand(&other,player,6);assert(!other.forge[6].rank);
    State reload={0};wcscpy(reload.key,L"Demo");loadStats(&reload);readHand(&reload,player,6);
    assert(reload.stones==state.stones && reload.forge[6].rank==10);
    assert(b[20]==3 && b[8]==77);
    DeleteFileW(file);
    puts("PASS repair, stat callbacks, swap, boss, protection, cap, reload, character isolation");
}
