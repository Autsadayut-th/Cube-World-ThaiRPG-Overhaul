#pragma once
// ============================================================
// v4.2.2.0 Native UI Overhaul — Cube World Vanilla Voxel Chrome
// Matches Cube World's real in-game HP/MP/Inventory voxel style:
// crisp black outer outline + crisp white inner rim + neutral smoked-charcoal glass.
// ============================================================
// Reserved alpha keys for Vanilla smoked-charcoal glass/trays (stateless in resolveAlphaPixel)
#define CW_NAT_GLASS RGB(1,2,4)
#define CW_NAT_INSET RGB(1,3,4)
#define CW_NAT_SLOT  RGB(3,2,4)
#define CW_NAT_HDR   RGB(3,1,4)

// Cube World Vanilla black-and-white voxel palette
#define NAT_EDGE        RGB(244,246,250)
#define NAT_EDGE_HI     RGB(255,255,255)
#define NAT_EDGE_DK     RGB(186,192,202)
#define NAT_TRAY_BD     RGB(82,89,100)
#define NAT_TRAY_HI     RGB(118,126,138)
#define NAT_TRAY_SH     RGB(42,46,54)
#define NAT_HDR_TOP     RGB(24,27,33)
#define NAT_HDR_BOT     RGB(14,16,20)
#define NAT_SUB_DIV     RGB(72,79,90)
#define NAT_ROW_ALT     RGB(22,25,31)

#define NAT_BTN_NORM_T  RGB(38,42,50)
#define NAT_BTN_NORM_B  RGB(26,29,36)
#define NAT_BTN_HOV_T   RGB(56,64,76)
#define NAT_BTN_HOV_B   RGB(38,44,54)
#define NAT_BTN_DOWN_T  RGB(18,21,26)
#define NAT_BTN_DOWN_B  RGB(30,34,42)
#define NAT_BTN_ACT_T   RGB(38,111,184)
#define NAT_BTN_ACT_B   RGB(24,78,136)
#define NAT_BTN_PRI_T   RGB(206,120,20)
#define NAT_BTN_PRI_B   RGB(144,74,10)
#define NAT_BTN_DIS_T   RGB(26,29,34)
#define NAT_BTN_DIS_B   RGB(20,22,26)
#define NAT_TEXT_HOV    RGB(255,224,102)
#define NAT_TEXT_DIS    RGB(112,120,132)

enum { TITLE_BADGE_W = 340, TITLE_BADGE_H = 48 };

// Current render-pass UI mode & input state (defaults to global nativeUi; Settings panel previews draft live)
static int g_uiRenderNative = -1;
static int g_uiRenderMode = 0;
static int g_uiRenderHover = 0;
static int g_uiRenderPressed = 0;
static int g_uiPlasmaBacked = 0;

static int uiIsNative(void){
    return (g_uiRenderNative >= 0) ? (g_uiRenderNative != 0) : (nativeUi != 0);
}

static COLORREF uiChromeEdge(COLORREF edge){
    if(!uiIsNative())return edge;
    if(edge==EDGE)return NAT_EDGE;
    if(edge==EDGE_DK)return NAT_TRAY_BD;
    return edge;
}

// Unified neutral charcoal sub-tray header bar across all 8 panels
static void drawSubHeader(HDC d,int x,int y,int w,int h){
    if(uiIsNative()){
        vGrad(d,x,y,w,h,NAT_HDR_TOP,NAT_HDR_BOT);
        box(d,x,y+h-1,w,1,NAT_SUB_DIV);
    }else{
        vGrad(d,x,y,w,h,RGB(24,38,60),RGB(16,26,42));
    }
}

// Cube World Vanilla Voxel Window: 2px pure black outer -> 2px crisp white rim -> 1px black seam -> neutral smoked charcoal
static void drawNativeFrame(HDC d,int x,int y,int w,int h,COLORREF edge,COLORREF fill){
    COLORREF e=uiChromeEdge(edge);
    box(d,x,y,w,h,INK);
    box(d,x+2,y+2,w-4,h-4,e);
    box(d,x+4,y+4,w-8,h-8,INK);
    if(fill==CW_GLASS)nativeGlassGrad(d,x+5,y+5,w-10,h-10);
    else box(d,x+5,y+5,w-10,h-10,fill);
}

// Recessed neutral dark-charcoal slot/tray cavity
static void drawNativeTray(HDC d,int x,int y,int w,int h,COLORREF border){
    COLORREF bd=(border==EDGE||border==EDGE_DK||border==RGB(48,68,96)||border==RGB(53,84,108)||border==RGB(48,80,76)||border==RGB(64,86,118)||border==RGB(56,74,102))?NAT_TRAY_BD:border;
    box(d,x,y,w,h,INK);
    box(d,x+1,y+1,w-2,h-2,bd);
    box(d,x+2,y+2,w-4,h-4,CW_NAT_INSET);
}

// Cube World Vanilla Voxel Button with 5 unmistakable states: normal, hover, pressed, selected, disabled
static void drawNativeBtn(HDC d,int x,int y,int w,int h,const wchar_t *s,int hot,int down,int activeOn,int primary,int disabled){
    COLORREF edge, top, bot, txt;
    int shiftY = 0;
    if(disabled){
        edge=RGB(68,74,84);
        top=NAT_BTN_DIS_T; bot=NAT_BTN_DIS_B;
        txt=NAT_TEXT_DIS;
    }else if(down){
        edge=RGB(176,184,196);
        top=NAT_BTN_DOWN_T; bot=NAT_BTN_DOWN_B;
        txt=hot?NAT_TEXT_HOV:WHITE;
        shiftY=1;
    }else if(hot){
        edge=NAT_EDGE_HI;
        if(primary){ top=RGB(232,144,32); bot=RGB(168,90,14); }
        else if(activeOn){ top=RGB(50,132,212); bot=RGB(30,92,158); }
        else{ top=NAT_BTN_HOV_T; bot=NAT_BTN_HOV_B; }
        txt=primary?WHITE:NAT_TEXT_HOV;
    }else if(activeOn){
        edge=NAT_EDGE_HI;
        top=NAT_BTN_ACT_T; bot=NAT_BTN_ACT_B;
        txt=WHITE;
    }else if(primary){
        edge=NAT_EDGE_HI;
        top=NAT_BTN_PRI_T; bot=NAT_BTN_PRI_B;
        txt=WHITE;
    }else{
        edge=RGB(200,207,216);
        top=NAT_BTN_NORM_T; bot=NAT_BTN_NORM_B;
        txt=WHITE;
    }
    box(d,x,y,w,h,INK);
    box(d,x+1,y+1,w-2,h-2,edge);
    vGrad(d,x+2,y+2,w-4,h-4,top,bot);
    if(!disabled){
        if(down){
            box(d,x+2,y+2,w-4,2,RGB(8,10,14));
            box(d,x+2,y+2,1,h-4,RGB(10,12,16));
        }else{
            box(d,x+2,y+2,w-4,1,lerpRGB(top,WHITE,3,10));
            box(d,x+2,y+h-3,w-4,1,lerpRGB(bot,INK,5,10));
        }
    }
    // Center text with Thai tone-mark headroom; avoid ellipsis clipping on narrow stepper buttons (<40px)
    if(w<40)label(d,x,y+shiftY,w,h,s,txt,DT_CENTER);
    else label(d,x+2,y+shiftY,w-4,h,s,txt,DT_CENTER|DT_END_ELLIPSIS);
}

static HFONT getFont(int idx);
static void alphaTile(HDC d,int x,int y,int sz,int iconId,COLORREF bgTop,COLORREF bgBot,int hot,int locked,int activeSpec,int silhouette,const wchar_t *numText,const wchar_t *topBadge);

static void drawTitleBadgeSurface(HDC d,int w,int h){
    int saved=SaveDC(d);
    SetBkMode(d,TRANSPARENT);
    int prevNative=g_uiRenderNative;
    g_uiRenderNative=1;
    box(d,0,0,w,h,VOID_BG);
    drawNativeFrame(d,0,0,w,h,NAT_EDGE,CW_GLASS);
    vGrad(d,5,5,w-10,h-10,NAT_HDR_TOP,NAT_HDR_BOT);
    alphaTile(d,10,8,32,IC_CROWN,RGB(74,166,242),RGB(28,84,154),0,0,1,0,NULL,NULL);
    SelectObject(d,getFont(3)); // FONT_SMALL
    label(d,48,7,68,20,L"ThaiRPG",GOLD,DT_LEFT);
    SelectObject(d,getFont(4)); // FONT_TINY
    label(d,114,8,100,18,L"v" THAIRPG_VERSION_W,WHITE,DT_LEFT);
    label(d,48,25,172,16,L"Native UI Overhaul",RGB(184,196,210),DT_LEFT);
    box(d,w-116,10,1,h-20,NAT_SUB_DIV);
    label(d,w-110,14,98,20,L"[O] ตั้งค่าในเกม",MUTE,DT_RIGHT);
    g_uiRenderNative=prevNative;
    if(saved)RestoreDC(d,saved);
}
