#pragma once
#include "WildPortraits.h"
#include "CastleScene.h"
static void wildPortrait(HDC d,int x,int y,int id,int size){
    int w=portraits[id].w,h=portraits[id].h;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        unsigned c=portraits[id].rgb[j*w+i];if(!c)continue;
        box(d,x+(i-w/2)*size,y+(j-h/2)*size,size,size,RGB(c>>16,c>>8,c));
    }
}
static void wildJournal(HDC d,const State *s){
    if(retouch || !wildEnabled)return;
    int activeJob=nqFindSlot(s,NQ_WILD)>=0;
    int offer=s->npcOfferPending && s->npcOfferType==NQ_WILD;
    if(!activeJob && !offer && !(s->wildQuest&64))return;
    alphaFrame(d,382,475,382,221,GOLD,CW_GLASS);
    wchar_t buf[100];SelectObject(d,getFont(FONT_NORMAL));
    swprintf(buf,100,L"รอยเท้าทั้งหก    %u / 6",wildCount(s->wildQuest));
    label(d,397,488,346,24,buf,GOLD,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    for(int i=0;i<6;i++){
        int x=407+(i/3)*176,y=535+(i%3)*36,found=s->wildQuest&(1u<<i);
        wildPortrait(d,x,y,i,1);
        label(d,x+16,y-12,144,24,wildBreeds[i].name,found?MINT:WHITE,DT_LEFT);
        if(found)box(d,x-9,y+12,18,2,MINT);
    }
    const wchar_t *line=(s->wildQuest&64)?L"ส่งบันทึกให้ชาวบ้านแล้ว":s->wildQuest==63?L"กลับไปคุยกับชาวบ้านเพื่อส่งบันทึก":offer?L"รับงานจากชาวบ้านด้วยปุ่ม Y หรือปุ่มรับเควส":L"เข้าใกล้ตัวพิเศษ 25 บล็อก • ใช้ /wild ช่วยค้นหา";
    label(d,397,641,351,27,line,CYAN,DT_LEFT);
}
enum { MOV_W=660,MOV_H=300 };
static void wildFrame(HDC d,unsigned ms){
    unsigned page=min(ms/4000,2u),t=ms%4000;
    const COLORREF sky[]={RGB(38,87,104),RGB(112,53,55),RGB(59,66,116)};
    const wchar_t *story[]={L"เมื่อคืนข้าเห็นเต่าหลังไฟเดินเคียงสุนัขขนขาว หิมะใต้เท้ามันไม่ละลายเลย",
        L"พอรุ่งสาง รอยเท้าแมวกับหมาป่าก็ทอดยาวไปทางยอดเขา",
        L"ตามหารอยเท้าทั้งหก แล้วกลับมาเล่าให้ข้าฟัง ไม่ต้องทำร้ายมัน"};
    SetBkMode(d,TRANSPARENT);
    box(d,0,0,MOV_W,MOV_H,RGB(8,14,26));
    vGrad(d,2,38,656,185,RGB(13,22,47),sky[page]);
    int moon=324+(int)t/240;
    for(int i=-8;i<=8;i++){
        int w=(int)sqrt(75-i*i)*4;box(d,moon-w,104+i*4,w*2,4,RGB(255,222,151));
    }
    for(int i=0;i<54;i++){
        unsigned seed=wgHash2D(i,12,377);
        int x=8+(seed%640+ms/150)%640,y=44+(seed>>16)%69;
        if(abs(moon-x)<38 || (y>78 && (abs(x-172)<58 || abs(x-488)<58)))continue;
        int width=1+(int)((i+ms/720)%3==0);
        box(d,x,y,width,width,WHITE);
    }
    for(int layer=0;layer<2;layer++)for(int x=2;x<658;x+=4){
        int y=154+layer*31+(int)(12*sin((x+ms*.009*(layer+1))*.023+layer)+8*cos(x*.051));
        box(d,x,y,4,223-y,layer?RGB(13,27,39):RGB(32,52,70));
    }
    for(int i=0;i<2;i++){
        int id=page*2+i,slide=(int)(48*exp(-.005*t));
        int x=i?488+slide:172-slide;
        wildPortrait(d,x,127+(int)(3*sin(t*.004+i)),id,id<4?8:6);
        SelectObject(d,getFont(FONT_NORMAL));
        label(d,x-104,191,208,24,wildBreeds[id].name,id<3?MINT:GOLD,DT_CENTER);
    }
    SelectObject(d,getFont(FONT_SMALL));
    label(d,16,6,305,26,L"บันทึกชาวบ้าน   /   รอยเท้าทั้งหก",GOLD,DT_LEFT);
    label(d,448,6,194,26,L"ข้าม  [F6]",MUTE,DT_RIGHT);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,8,239,644,34,story[page],WHITE,DT_CENTER);
    box(d,0,297,660*ms/12000,3,GOLD);
}
extern unsigned char paintOverlay(void*,const void*,int,int,int,int,int,int,int,float*);
static int showWildMovie(void *swap){
    LONG64 start=InterlockedCompareExchange64(&wildMovie,0,0);
    if(!start)return 0;
    uint64_t ms=GetTickCount64()-start;
    if(ms>=12000){InterlockedCompareExchange64(&wildMovie,0,start);return 0;}
    static HDC d;static unsigned *pixels;static uint64_t frame;
    if(!d){
        d=CreateCompatibleDC(NULL);BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),MOV_W,-MOV_H,1,32,BI_RGB};
        HBITMAP bmp=CreateDIBSection(d,&info,DIB_RGB_COLORS,(void**)&pixels,NULL,0);
        if(!bmp || !d){if(d)DeleteDC(d);if(bmp)DeleteObject(bmp);d=NULL;return 0;}
        SelectObject(d,bmp);
    }
    uint64_t stamp=start+ms/50;
    int dirty=stamp!=frame;
    if(dirty){
        int scene=InterlockedCompareExchange(&castleScene,0,0);
        if(scene>=1 && scene<=3)castleFrame(d,scene,(unsigned)ms);else wildFrame(d,(unsigned)ms);
        GdiFlush();
        for(int i=0;i<MOV_W*MOV_H;i++)pixels[i]|=0xff000000u;
        frame=stamp;
    }
    return paintOverlay(swap,pixels,MOV_W,MOV_H,-2,dirty,0,0,0,NULL);
}