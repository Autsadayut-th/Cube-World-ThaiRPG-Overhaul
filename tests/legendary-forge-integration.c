#include "../src/LevelPoints.c"
#include <assert.h>

static BYTE hero[0x2000],bag[0xa4*2];
static MsvcVec tab;
static int *wallet;
static void scanForge(void){
    refreshForgeSnapshot(&state,hero);
    legendTick(&state,hero,1);
    ui.draft=state;
}
static void clickForge(int x,int y,int expected){
    int cmd=panelHit(opened,x,y);
    assert(cmd==expected);
    command(cmd);
}
static void preview(void){
    clickForge(100,560,CMD_LEGEND_PREVIEW);
    assert(ui.legendPreview);
    assert(!panelHit(opened,450,480) && !panelHit(opened,710,560));
}
static void buy(void){
    clickForge(460,432,CMD_LEGEND_BUY);
    assert(!ui.legendPreview && !panelHit(opened,460,432));
    scanForge();
}
int main(void){
    wchar_t tmp[MAX_PATH],path[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"lgf",0,file));
    assert(GetTempFileNameW(tmp,L"lgs",0,path) && DeleteFileW(path));
    wcscpy(state.key,L"LegendTest");state.player=hero;state.nearSmith=1;
    state.gems=12;state.stones=4;active=1;g_stashLoaded=1;
    tab=(MsvcVec){bag,bag+sizeof bag,bag+sizeof bag};
    *(MsvcVec*)(hero+0x9f0)=(MsvcVec){(BYTE*)&tab,(BYTE*)(&tab+1),(BYTE*)(&tab+1)};
    BYTE *a=hero+0x278+6*0xa0,*b=a+0xa0,original[0xa0];
    a[0]=3;a[4]=32;a[8]=77;a[20]=3;a[28]=1;
    memcpy(original,a,sizeof original);
    wallet=(int*)(hero+0xaac);state.gold=*wallet=100000;
    ui.mode=opened=PANEL_FORGE;ui.forgeIndex=5;
    scanForge();assert(!state.forge[5].legend.token);
    legendEnabled=1;scanForge();
    LegendView v=state.forge[5].legend;
    assert(v.price==300 && v.token && v.next && !v.gem);
    preview();
    HDC dc=CreateCompatibleDC(NULL);
    HBITMAP bmp=CreateCompatibleBitmap(dc,FW,FH);assert(bmp);
    HGDIOBJ old=SelectObject(dc,bmp);renderForge(dc,&ui);
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
    clickForge(620,430,CMD_LEGEND_BACK);scanForge();
    assert(!ui.legendPreview && *wallet==100000 && !state.forge[5].legend.gem);
    preview();*wallet=299;buy();assert(*wallet==299 && !state.forge[5].legend.gem);
    *wallet=100000;preview();state.nearSmith=0;buy();assert(*wallet==100000);
    state.nearSmith=1;scanForge();preview();a[8]++;buy();assert(*wallet==100000);
    a[8]--;scanForge();v=state.forge[5].legend;
    preview();buy();assert(*wallet==99700 && state.forge[5].legend.gem==v.next);
    assert(!legendBuy(&state,hero,5,v.token) && !memcmp(original,a,sizeof original));
    assert(state.gems==12 && state.stones==4);
    v=state.forge[5].legend;assert(v.price==150 && v.gem!=v.next);
    preview();buy();assert(*wallet==99550 && state.forge[5].legend.gem==v.next);
    unsigned gem=v.next,stat=legendGems[gem].stat;
    assert(legendBonus(&state,hero,stat)==100*legendGems[gem].pct);
    assert(storeCount(&state,state.forge[5].weaponKey,16+7));
    state.forge[5]=(ForgeItemInfo){0};scanForge();
    assert(state.forge[5].cracked && executeForgeUpgrade(&state,hero,5,0));
    assert(storeCount(&state,state.forge[5].weaponKey,10));
    state.forge[5]=(ForgeItemInfo){0};scanForge();
    assert(state.forge[5].rank==10 && state.forge[5].legend.gem==gem);
    assert(spiritInfuseItem(a,0,NULL,NULL)==1);scanForge();
    assert(state.forge[5].legend.gem==gem && state.forge[5].spiritCount==1);
    memcpy(b,a,0xa0);b[12]=21;b[1]=33;scanForge();
    assert(state.forge[5].legend.blocked && state.forge[6].legend.blocked);
    assert(!legendBonus(&state,hero,stat));
    b[8]++;scanForge();assert(legendBuy(&state,hero,6,state.forge[6].legend.token));
    unsigned sum=0;
    for(int i=0;i<9;i++)sum+=legendBonus(&state,hero,i);
    assert(sum==100*legendGems[state.forge[6].legend.gem].pct);
    if(state.forge[6].legend.gem==gem)
        assert(legendBuy(&state,hero,6,state.forge[6].legend.token));
    assert(storeCount(&state,state.forge[6].weaponKey,10));
    state.forge[6]=(ForgeItemInfo){0};state.stats.bosses=1;
    lw.ready=lw.alive=1;lw.book.stones=2;scanForge();
    assert(legendPair(&state,-1) && legendBonus(&state,hero,4)==200);
    float resist=100;bonus(hero,&resist,4);
    lw.book.stones=1;float base=100;bonus(hero,&base,4);
    assert(fabsf(resist-base*1.02f)<.001f && !legendBonus(&state,hero,4));
    lw.book.stones=2;assert(legendBonus(&state,hero,4)==200);
    b[0]=0;assert(!legendBonus(&state,hero,4));
    memset(b,0,0xa0);assert(inventoryGiveItem(hero,a));scanForge();
    assert(state.forge[5].legend.blocked);
    memset(a,0,0xa0);scanForge();assert(!legendBonus(&state,hero,stat));
    assert(stashDepositFromBag(hero,0,&g_stash,path)==1);
    memset(&g_stash,0,sizeof g_stash);assert(stashLoadFromPath(path,&g_stash));
    assert(stashUsedCount(&g_stash)==1);
    *(int*)(hero+0x150)=999;
    assert(stashWithdrawToBag(hero,0,&g_stash,NULL)==1);
    memcpy(b,bag+4,0xa0);memset(bag,0,sizeof bag);
    memset(legendHands,0,sizeof legendHands);scanForge();
    assert(state.forge[6].legend.gem==gem && state.forge[6].rank==10);
    assert(!stashUsedCount(&g_stash) && *(int*)(b+12)==999);
    wcscpy(state.key,L"Other");scanForge();assert(!state.forge[6].legend.gem);
    wcscpy(state.key,L"LegendTest");scanForge();assert(state.forge[6].legend.gem==gem);
    assert(WritePrivateProfileStringW(state.key,legendHands[1].key,L"broken",file));
    memset(legendHands,0,sizeof legendHands);scanForge();
    assert(state.forge[6].legend.blocked==2 && !legendBonus(&state,hero,stat));
    assert(DeleteFileW(file) && DeleteFileW(path));
    puts("PASS Legendary Forge preview, cancel, gold, stale weapon, reroll, temper, repair, spirits, duplicates, stash, reload and corrupt record");
}
