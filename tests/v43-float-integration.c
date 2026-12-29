#include "../src/LevelPoints.c"
#include <assert.h>
int main(void){
    static BYTE game[0x2000],p[0x1600];
    *(double*)(game+0x1D80)=90;
    *(float*)(game+0x1DB4)=8;
    *(int64_t*)(game+0x1DC0)=12345678901234LL;
    floatsCamera(game);
    assert(floatCamera.valid && floatCamera.distance==8);
    FloatEvent e={.born=100,.serial=1,.pos={12345678901234LL,-655360,-108134}};
    FloatQuad q={0};
    assert(floatProject(&floatCamera,&e,100,&q) && fabs(q.x)<1e-5 && fabs(q.y)<1e-5 && q.alpha==1);
    assert(floatProject(&floatCamera,&e,1150,&q) && q.alpha>0 && q.alpha<1 && q.y<0);
    assert(!floatProject(&floatCamera,&e,1350,&q));
    e.pos[1]=655360;assert(!floatProject(&floatCamera,&e,110,&q));
    floatCamera.yaw=90;e.pos[0]+=655360;e.pos[1]=0;
    assert(floatProject(&floatCamera,&e,110,&q) && fabs(q.x)<.001);
    *(double*)(game+0x1D90)=NAN;floatsCamera(game);
    assert(!floatProject(&floatCamera,&e,110,&q));
    floatsReset();
    floatNumber(p,0,L"+%u EXP",10);floatSpirit(p,15);
    assert(floatEvents[1].lane==0 && floatEvents[2].lane==1 && wcsstr(floatEvents[2].label,L"ไฟ"));
    for(int i=0;i<40;i++)floatLabel(p,1,L"บอสคลั่ง!");
    assert(floatSerial==42 && floatEvents[2].serial==42);
    wchar_t tmp[MAX_PATH];assert(GetTempPathW(MAX_PATH,tmp) && GetTempFileNameW(tmp,L"flt",0,file));
    opened=PANEL_SETTINGS;ui.cfg=snapshotSettings();
    assert(hitSettings(630,585)==CMD_CFG_FLOAT_TEXT && hitSettings(500,585)==CMD_CFG_NATIVE_UI);
    int oldNative=ui.cfg.nativeUi;
    command(panelHit(opened,500,585));assert(ui.cfg.nativeUi!=oldNative);
    command(panelHit(opened,500,585));assert(ui.cfg.nativeUi==oldNative);
    for(unsigned i=0;i<DIFF_COUNT;i++){
        unsigned next=(ui.cfg.difficulty+1)%DIFF_COUNT;
        command(panelHit(opened,265,270));assert(ui.cfg.difficulty==next);
        command(panelHit(opened,288,585));assert(opened==PANEL_NONE);
        assert(GetPrivateProfileIntW(L"Monsters",L"Difficulty",99,file)==next);
        opened=PANEL_SETTINGS;ui.cfg=snapshotSettings();assert(ui.cfg.difficulty==next);
    }
    command(panelHit(opened,630,585));assert(!ui.cfg.floatText);
    command(panelHit(opened,288,585));assert(opened==PANEL_NONE);
    floatLabel(p,1,L"off");assert(!floatingText && !floatEvents[2].serial && floatSerial==42);
    assert(GetPrivateProfileIntW(L"Settings",L"FloatingText",1,file)==0);
    opened=PANEL_SETTINGS;ui.cfg=snapshotSettings();assert(!ui.cfg.floatText);
    command(panelHit(opened,630,585));command(panelHit(opened,288,585));
    floatLabel(p,1,L"on");assert(floatingText && floatSerial==43);
    assert(GetPrivateProfileIntW(L"Settings",L"FloatingText",0,file)==1);
    assert(DeleteFileW(file));
    puts("PASS 3D camera, depth, lifetime, lanes, Thai labels, bounded queue and O toggle");
}
