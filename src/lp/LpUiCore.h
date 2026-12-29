#pragma once
// ============================================================
// USER32.dll IAT Hooks: Free mouse cursor while Panel (P / L / U) is open
// ============================================================
static BOOL    (WINAPI *g_origSetCursorPos)(int,int) = NULL;
static HWND    (WINAPI *g_origSetCapture)(HWND)      = NULL;
static int     (WINAPI *g_origShowCursor)(BOOL)      = NULL;
static HCURSOR (WINAPI *g_origSetCursor)(HCURSOR)    = NULL;
static int g_cursorBoost = 0;

static BOOL WINAPI HookSetCursorPos(int x,int y){
    if(opened)return TRUE;
    return g_origSetCursorPos(x,y);
}
static HWND WINAPI HookSetCapture(HWND h){
    if(opened)return NULL;
    return g_origSetCapture(h);
}
static int WINAPI HookShowCursor(BOOL bShow){
    if(opened && !bShow)return 0;
    return g_origShowCursor(bShow);
}
static HCURSOR WINAPI HookSetCursor(HCURSOR hCur){
    if(opened && !hCur)return g_origSetCursor(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));
    return g_origSetCursor(hCur);
}
static int patchUser32IAT(const char *funcName,void *newFunc,void **outOrig){
    BYTE *base=g_gameBase;
    if(!base)return 0;
    const IMAGE_DOS_HEADER *dos=(const IMAGE_DOS_HEADER*)base;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE)return 0;
    const IMAGE_NT_HEADERS64 *nt=(const IMAGE_NT_HEADERS64*)(base+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE)return 0;
    IMAGE_DATA_DIRECTORY impDir=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if(!impDir.VirtualAddress)return 0;
    IMAGE_IMPORT_DESCRIPTOR *imp=(IMAGE_IMPORT_DESCRIPTOR*)(base+impDir.VirtualAddress);
    for(;imp->Name;imp++){
        const char *dll=(const char*)(base+imp->Name);
        if(_stricmp(dll,"USER32.dll")!=0 || !imp->OriginalFirstThunk)continue;
        IMAGE_THUNK_DATA64 *oft=(IMAGE_THUNK_DATA64*)(base+imp->OriginalFirstThunk);
        IMAGE_THUNK_DATA64 *ft =(IMAGE_THUNK_DATA64*)(base+imp->FirstThunk);
        for(;oft->u1.AddressOfData;oft++,ft++){
            if(IMAGE_SNAP_BY_ORDINAL64(oft->u1.Ordinal))continue;
            IMAGE_IMPORT_BY_NAME *ibn=(IMAGE_IMPORT_BY_NAME*)(base+oft->u1.AddressOfData);
            if(strcmp((const char*)ibn->Name,funcName)==0){
                DWORD oldProt=0;
                if(!VirtualProtect(&ft->u1.Function,sizeof(void*),PAGE_READWRITE,&oldProt))return 0;
                if(outOrig && !*outOrig)*outOrig=(void*)ft->u1.Function;
                ft->u1.Function=(ULONGLONG)newFunc;
                VirtualProtect(&ft->u1.Function,sizeof(void*),oldProt,&oldProt);
                return 1;
            }
        }
    }
    return 0;
}
static void installCursorHooks(void){
    int h1=patchUser32IAT("SetCursorPos",(void*)HookSetCursorPos,(void**)&g_origSetCursorPos);
    int h2=patchUser32IAT("SetCapture",(void*)HookSetCapture,(void**)&g_origSetCapture);
    int h3=patchUser32IAT("ShowCursor",(void*)HookShowCursor,(void**)&g_origShowCursor);
    int h4=patchUser32IAT("SetCursor",(void*)HookSetCursor,(void**)&g_origSetCursor);
    report("cursor IAT hooks",h1+h2+h3+h4);
}
static void releaseCursorOnUIThread(void){
    InterlockedExchange(&needCursorRestore,0);
    ReleaseCapture();
    ClipCursor(NULL);
    int (*showFn)(BOOL)=g_origShowCursor?g_origShowCursor:ShowCursor;
    HCURSOR (*setFn)(HCURSOR)=g_origSetCursor?g_origSetCursor:SetCursor;
    for(int tries=0;tries<16;tries++){
        int c=showFn(TRUE);
        g_cursorBoost++;
        if(c>=0)break;
    }
    setFn(LoadCursorW(NULL,MAKEINTRESOURCEW(32512)));
}
static void restoreCursorOnUIThread(void){
    InterlockedExchange(&needCursorRestore,0);
    int (*showFn)(BOOL)=g_origShowCursor?g_origShowCursor:ShowCursor;
    while(g_cursorBoost>0){showFn(FALSE);g_cursorBoost--;}
}

// ============================================================
// Cube World Native Voxel-Style UI Panels (P / L / U) + HUD
// ============================================================
typedef struct {
    int regionUnlock, enableZones, enableAffixes, enableBossEnrage, showHud, showTracker, nativeUi, floatText;
    unsigned killMult;
    unsigned eliteChance, champChance, mythicChance, bossEnrageHpPct, difficulty;
    int bind3Idx, bind4Idx, bind5Idx;
    unsigned skillOrder;
    WorldGenConfig wg;
} SettingsDraft;

typedef struct {
    WorldRegistry reg;
    int selectedIdx, page, createMode, focusField; // focusField: 0=none, 1=name, 2=seed
    wchar_t newName[40], newSeedStr[16];
    WorldGenConfig newWg;
    int deleteConfirmIdx;
    ULONGLONG deleteConfirmUntil;
    int switching;
    wchar_t statusMsg[96];
    wchar_t charSummary[96];
    int fromSource; // 0=startmenu, 1=charselect, 2=charcreate
    int selectedSlot;
    int caretOn;
    int lastClickIdx;
    ULONGLONG lastClickMs;
} WorldSelectUI;

typedef struct {
    State initial, draft;
    struct JournalView {
        GuildView guild;
        int page,slot,job,confirm,editing,ready,hud;
        wchar_t scope[WP_SCOPE_SIZE],names[9][25],edit[25],note[96];
        int used[9],x[9],y[9];
        HuntSession hunt;
        ContractProgress contracts;
        int chapter,contract,contractsReady;
        uint64_t seconds;
    } journal;
    BeastView beast;
    unsigned beastChoice;
    SettingsDraft cfg;
    WorldSelectUI ws;
    int forgeIndex;
    unsigned legendPreview;
    int stashPage;
    BagEquipEntry bagItems[8];
    int bagCount,bagPage,bagTotal;
    int rail,jobPage,wheelRemainder,wheelList;
    int hover, pressed, mx, my, showMouse, failed, mode, step;
} Panel;

static int bagPageCount(int total){return total>0?(total+7)/8:1;}

static void refreshBagPage(Panel *p,BYTE *player){
    BagEquipEntry all[BAG_SCAN_LIMIT]={0};
    p->bagTotal=scanBagEquipItems(player,all,BAG_SCAN_LIMIT);
    int pages=bagPageCount(p->bagTotal);
    if(p->bagPage>=pages)p->bagPage=pages-1;
    if(p->bagPage<0)p->bagPage=0;
    int first=p->bagPage*8;
    p->bagCount=min(8,p->bagTotal-first);
    memset(p->bagItems,0,sizeof p->bagItems);
    memcpy(p->bagItems,all+first,p->bagCount*sizeof(*all));
}

typedef struct {
    int mode, step;
    unsigned level,cls,spec,race,isNight,gems,questsDone,nearSmith,zoneRing,skillRune;
    int gold,worldSeed,curBiome;
    unsigned points[STAT_COUNT];
    unsigned skills[SKILL_COUNT];
    QuestSlot quests[QUEST_COUNT];
    unsigned npcOfferPending,npcQuestCount,npcQuestsDone,npcOfferType;
    unsigned npcQuestType[6];
    HuntStats stats;
    ForgeItemInfo forge[FORGE_SLOTS];
    SettingsDraft cfg;
    int wsCount, wsSel, wsPage, wsCreate, wsFocus, wsDelIdx, wsSwitch, wsCaret;
    unsigned wsHash;
    WorldGenConfig wsNewWg;
    unsigned castle,stones,wildQuest,jobProgress;
    int forgeIndex, stashPage, bagCount, bagPage, bagTotal;
    unsigned legendPreview;
    int rail,jobPage;
    struct JournalView journal;
    BeastView beast;
    unsigned beastChoice;
    BagEquipEntry bagItems[8];
    unsigned stashCount, recipeCount;
    int hasPetActive;
    SetBonusSummary setBonus;
    Pillar4State p4;
    int hover,pressed,nativeUi,plasmaBacked,failed;
} VisualKey;

static unsigned hashWideStr(unsigned h, const wchar_t *s){
    if(!s) return h;
    for(const wchar_t *p = s; *p; p++) h = h * 131u + (unsigned)*p;
    return h;
}
static unsigned hashAsciiStr(unsigned h, const char *s){
    if(!s) return h;
    for(const unsigned char *p = (const unsigned char*)s; *p; p++) h = h * 131u + (unsigned)*p;
    return h;
}

static VisualKey makeVisualKey(const Panel *p){
    VisualKey k;
    memset(&k,0,sizeof k);
    k.mode=p->mode;k.step=p->step;
    k.rail=p->rail;k.jobPage=p->jobPage;
    if(p->mode==PANEL_JOURNAL)k.journal=p->journal;
    k.level=p->draft.level;k.cls=p->draft.cls;k.spec=p->draft.spec;k.race=p->draft.race;
    k.isNight=p->draft.isNight;k.gems=p->draft.gems;
    k.questsDone=p->draft.questsDone;k.nearSmith=p->draft.nearSmith;k.zoneRing=p->draft.zoneRing;
    k.skillRune=clampSkillRune(p->draft.skillRune);
    k.gold=p->draft.gold;k.worldSeed=p->draft.worldSeed;k.curBiome=p->draft.curBiome;
    memcpy(k.points,p->draft.points,sizeof k.points);
    memcpy(k.skills,p->draft.skills,sizeof k.skills);
    memcpy(k.quests,p->draft.quests,sizeof k.quests);
    k.npcOfferPending=p->draft.npcOfferPending;k.npcQuestCount=p->draft.npcQuestCount;
    k.npcQuestsDone=p->draft.npcQuestsDone;k.npcOfferType=p->draft.npcOfferType;
    memcpy(k.npcQuestType,p->draft.npcQuestType,sizeof k.npcQuestType);
    k.stats=p->draft.stats;
    memcpy(k.forge,p->draft.forge,sizeof k.forge);
    k.legendPreview=p->legendPreview;
    k.cfg=p->cfg;
    if(p->mode==PANEL_WORLDS){
        const WorldSelectUI *ws=&p->ws;
        k.wsCount=ws->reg.count; k.wsSel=ws->selectedIdx; k.wsPage=ws->page;
        k.wsCreate=ws->createMode; k.wsFocus=ws->focusField;
        k.wsDelIdx=ws->deleteConfirmIdx; k.wsSwitch=ws->switching; k.wsCaret=ws->caretOn;
        k.wsNewWg=ws->newWg;
        unsigned h=2166136261u;
        h=hashAsciiStr(h,ws->reg.activeId);
        h=hashWideStr(h,ws->newName);
        h=hashWideStr(h,ws->newSeedStr);
        h=hashWideStr(h,ws->statusMsg);
        h=hashWideStr(h,ws->charSummary);
        for(int i=0;i<ws->reg.count;i++){
            h=hashAsciiStr(h,ws->reg.worlds[i].id);
            h=hashWideStr(h,ws->reg.worlds[i].name);
            h=h*131u + ws->reg.worlds[i].seed + ws->reg.worlds[i].biomeMode*17u;
        }
        k.wsHash=h;
    }
    k.castle=p->draft.castle;
    k.jobProgress=p->draft.jobProgress;
    k.wildQuest=p->draft.wildQuest;k.stones=p->draft.stones;k.forgeIndex=p->forgeIndex;
    k.stashPage=p->stashPage;k.bagCount=p->bagCount;
    if(p->mode==PANEL_STASH){
        k.bagPage=p->bagPage;k.bagTotal=p->bagTotal;
        memcpy(k.bagItems,p->bagItems,sizeof k.bagItems);
    }
    k.stashCount=p->draft.stashCount;k.recipeCount=p->draft.recipeCount;
    k.hasPetActive=p->draft.hasPetActive;
    if(p->mode==PANEL_ADVENTURE){k.beast=p->beast;k.beastChoice=p->beastChoice;}
    k.setBonus=p->draft.setBonus;
    k.p4=p->draft.p4;
    k.hover=p->hover;k.pressed=p->pressed;
    k.nativeUi=(p->mode==PANEL_SETTINGS)?p->cfg.nativeUi:nativeUi;
    k.plasmaBacked=(p->mode==PANEL_STATUS && g_plasmaHostActive!=0)?1:0;
    k.failed=p->failed;
    return k;
}

#define W  764
#define H  614
#define QW 764
#define QH 700
#define FW 764
#define FH 596
#define SW 764
#define SH 614
#define WW 764
#define WH 614
#define INK      RGB(0,0,0)
#define EDGE     RGB(84,112,140)
#define EDGE_SH  RGB(128,154,186)
#define EDGE_DK  RGB(84,100,120)
#define GOLD     RGB(255,205,115)
#define ALPHA_OR RGB(255,186,92)
#define OLIVE    RGB(224,202,110)
#define WHITE    RGB(248,252,255)
#define MUTE     RGB(168,192,214)
#define MINT     RGB(116,204,255)
#define CYAN     RGB(180,224,255)
#define CORAL    RGB(255,126,132)

#define VOID_BG  RGB(2,1,3)
#define CW_GLASS RGB(1,2,3)
#define CW_INSET RGB(1,3,2)
#define CW_SLOT  RGB(3,2,1)
#define CW_HDR   RGB(3,1,2)

static unsigned resolveAlphaPixel(unsigned c){
    if(c==0x020103)return 0x00000000u;
    if((c>>8)==0x0102u){
        unsigned lo=c&0xFFu;
        if(lo>=16u && lo<=31u){
            unsigned t=lo-16u;
            unsigned a=0xF6u - (t*6u)/15u;
            unsigned r=15u - (t*9u)/15u;
            unsigned g=23u - (t*13u)/15u;
            unsigned b=36u - (t*20u)/15u;
            return (a<<24)|(r<<16)|(g<<8)|b;
        }
        if(lo>=32u && lo<=47u){
            unsigned t=lo-32u;
            unsigned a=0xD8u + (t*12u)/15u;
            unsigned r=16u - (t*5u)/15u;
            unsigned g=18u - (t*5u)/15u;
            unsigned b=22u - (t*6u)/15u;
            return (a<<24)|(r<<16)|(g<<8)|b;
        }
        if(lo==3u)return 0xD60A101Au;
        if(lo==4u)return 0xDC0E1014u;
        if(lo==5u)return 0x380A1018u;
    }
    if(c==0x010302)return 0xF0142234u;
    if(c==0x010304)return 0xCC080A0Du;
    if(c==0x030201)return 0xEE162232u;
    if(c==0x030204)return 0xD412151Au;
    if(c==0x030102)return 0xEC18263Au;
    if(c==0x030104)return 0xEC16191Fu;
    return c|0xFF000000u;
}

static void box(HDC dc,int x,int y,int w,int h,COLORREF c){
    if(w<=0||h<=0)return;
    RECT r={x,y,x+w,y+h};SetDCBrushColor(dc,c);FillRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void label(HDC dc,int x,int y,int w,int h,const wchar_t *text,COLORREF color,UINT align){
    // Expand tight vertical clip rects symmetrically so Thai upper tone marks & lower vowels never clip.
    int pad=(h>0 && h<22)?2:0;
    RECT r={x,y-pad,x+w,y+h+pad};UINT f=align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX;
    static const int off[4][2]={{-1,0},{1,0},{0,-1},{0,1}};
    SetTextColor(dc,INK);
    for(int i=0;i<4;i++){
        RECT o=r;OffsetRect(&o,off[i][0],off[i][1]);DrawTextW(dc,text,-1,&o,f);
    }
    SetTextColor(dc,color);DrawTextW(dc,text,-1,&r,f);
}
static void labelWrap(HDC dc,int x,int y,int w,int h,const wchar_t *text,COLORREF color){
    RECT r={x,y,x+w,y+h+4};UINT f=DT_LEFT|DT_TOP|DT_WORDBREAK|DT_NOPREFIX;
    static const int off[4][2]={{-1,0},{1,0},{0,-1},{0,1}};
    SetTextColor(dc,INK);
    for(int i=0;i<4;i++){
        RECT o=r;OffsetRect(&o,off[i][0],off[i][1]);DrawTextW(dc,text,-1,&o,f);
    }
    SetTextColor(dc,color);DrawTextW(dc,text,-1,&r,f);
}
static int measureWrapH(HDC dc,int w,const wchar_t *text){
    RECT r={0,0,w,0};
    DrawTextW(dc,text,-1,&r,DT_LEFT|DT_TOP|DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
    return r.bottom-r.top;
}
static void stepBox(HDC d,int x,int y,int w,int h,int cut,COLORREF color){
    box(d,x+cut,y,w-2*cut,h,color);
    box(d,x,y+cut,w,h-2*cut,color);
}
#include "NativeUiTheme.h"
// Polished Cube World Voxel Window: Native Plasma 4.2.2 or Legacy 4.2.1 fallback
static void alphaFrame(HDC d,int x,int y,int w,int h,COLORREF edge,COLORREF fill){
    if(uiIsNative()){drawNativeFrame(d,x,y,w,h,edge,fill);return;}
    stepBox(d,x,y,w,h,5,INK);
    stepBox(d,x+1,y+1,w-2,h-2,4,edge);
    stepBox(d,x+2,y+2,w-4,h-4,3,RGB(18,30,47));
    if(fill==CW_GLASS)glassGrad(d,x+5,y+5,w-10,h-10);
    else box(d,x+5,y+5,w-10,h-10,fill);
    for(int side=0;side<2;side++){
        int a=side?x+w-20:x+5;
        box(d,a,y+1,15,2,lerpRGB(edge,WHITE,3,10));
        box(d,a,y+h-3,15,2,edge);
    }
}
static void cwFrame(HDC d,int x,int y,int w,int h,COLORREF edge,COLORREF fill){
    alphaFrame(d,x,y,w,h,edge,fill);
}
static void insetTray(HDC d,int x,int y,int w,int h,COLORREF border){
    if(uiIsNative()){drawNativeTray(d,x,y,w,h,border);return;}
    box(d,x,y,w,h,INK);
    box(d,x+1,y+1,w-2,h-2,border);
    box(d,x+2,y+2,w-4,h-4,CW_INSET);
    box(d,x+2,y+2,w-4,1,RGB(34,50,74));
}

static int useThai;
static wchar_t thaiFontFace[64];
static unsigned rdBE16(const BYTE *p){return ((unsigned)p[0]<<8)|p[1];}
static unsigned rdBE32(const BYTE *p){return ((unsigned)p[0]<<24)|((unsigned)p[1]<<16)|((unsigned)p[2]<<8)|p[3];}
static int readTtfFamilyName(const wchar_t *path,wchar_t *out,size_t cap){
    if(!path||!out||cap<2)return 0;
    out[0]=0;
    FILE *f=_wfopen(path,L"rb");
    if(!f)return 0;
    BYTE hdr[12];
    if(fread(hdr,1,12,f)!=12){fclose(f);return 0;}
    unsigned numTables=rdBE16(hdr+4);
    if(numTables==0||numTables>256){fclose(f);return 0;}
    unsigned nameOff=0,nameLen=0;
    for(unsigned i=0;i<numTables;i++){
        BYTE rec[16];
        if(fread(rec,1,16,f)!=16)break;
        if(memcmp(rec,"name",4)==0){
            nameOff=rdBE32(rec+8);
            nameLen=rdBE32(rec+12);
            break;
        }
    }
    if(!nameOff||nameLen<6||nameLen>512*1024){fclose(f);return 0;}
    BYTE *tbl=(BYTE*)malloc(nameLen);
    if(!tbl){fclose(f);return 0;}
    int ok=0;
    if(fseek(f,(long)nameOff,SEEK_SET)==0 && fread(tbl,1,nameLen,f)==nameLen){
        unsigned count=rdBE16(tbl+2);
        unsigned strOff=rdBE16(tbl+4);
        int bestPri=0;
        for(unsigned i=0;i<count && 6+(i+1)*12<=nameLen;i++){
            const BYTE *r=tbl+6+i*12;
            unsigned pid=rdBE16(r), eid=rdBE16(r+2), lid=rdBE16(r+4), nid=rdBE16(r+6);
            unsigned slen=rdBE16(r+8), soff=rdBE16(r+10);
            if(nid!=1 || !slen || strOff+soff+slen>nameLen)continue;
            int pri=0;
            if(pid==3 && (eid==1||eid==10) && (slen%2)==0)pri=(lid==0x0409)?3:2;
            else if(pid==1 && eid==0)pri=1;
            if(pri<=bestPri)continue;
            const BYTE *sp=tbl+strOff+soff;
            size_t n=0;
            if(pid==3){
                size_t chars=slen/2;
                if(chars>=cap)chars=cap-1;
                for(size_t k=0;k<chars;k++){
                    wchar_t ch=(wchar_t)rdBE16(sp+k*2);
                    if(!ch)break;
                    out[n++]=ch;
                }
            }else{
                size_t chars=slen;
                if(chars>=cap)chars=cap-1;
                for(size_t k=0;k<chars;k++){
                    if(!sp[k]||sp[k]>=0x80)break;
                    out[n++]=(wchar_t)sp[k];
                }
            }
            if(n>0){out[n]=0;bestPri=pri;ok=1;}
        }
    }
    free(tbl);
    fclose(f);
    return ok;
}
static int loadThaiFont(const wchar_t *path){
    thaiFontFace[0]=0;
    if(AddFontResourceExW(path,FR_PRIVATE,NULL)<=0){useThai=0;return 0;}
    if(!readTtfFamilyName(path,thaiFontFace,64)){useThai=0;return 0;}
    useThai=1;
    return 1;
}
enum { FONT_TITLE=0, FONT_HUD16=1, FONT_NORMAL=2, FONT_SMALL=3, FONT_TINY=4, FONT_COUNT=5 };
static HFONT cachedFonts[FONT_COUNT];
static int cachedFontThai = -1;
static wchar_t cachedFontFace[64];
static HFONT getFont(int idx){
    static const int sizes[FONT_COUNT]={17,15,14,13,11};
    const wchar_t *face=(useThai && thaiFontFace[0])?thaiFontFace:L"Leelawadee UI";
    if(cachedFontThai!=useThai || wcscmp(cachedFontFace,face)!=0){
        for(int i=0;i<FONT_COUNT;i++){if(cachedFonts[i]){DeleteObject(cachedFonts[i]);cachedFonts[i]=NULL;}}
        cachedFontThai=useThai;
        wcsncpy(cachedFontFace,face,63);cachedFontFace[63]=0;
    }
    if(!cachedFonts[idx]){
        cachedFonts[idx]=CreateFontW(-sizes[idx],0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
    }
    return cachedFonts[idx];
}

static void alphaArrow(HDC d,int x,int y,int unlocked){
    COLORREF c=unlocked?GOLD:EDGE_DK;
    COLORREF hi=unlocked?WHITE:RGB(130,144,160);
    box(d,x,y+5,9,4,INK);
    box(d,x+6,y+1,3,12,INK);
    box(d,x+8,y+3,3,8,INK);
    box(d,x+10,y+5,3,4,INK);
    box(d,x+1,y+6,7,2,c);
    box(d,x+7,y+3,2,8,c);
    box(d,x+9,y+5,2,4,c);
    box(d,x+11,y+6,1,2,hi);
    box(d,x+1,y+6,7,1,hi);
}

// Glossy Beveled Cube World Voxel Tile with 16x16 outlined sprite & readable corner badge
static void alphaTile(HDC d,int x,int y,int sz,int iconId,COLORREF bgTop,COLORREF bgBot,int hot,int locked,int activeSpec,int silhouette,const wchar_t *numText,const wchar_t *topBadge){
    COLORREF edge=hot?GOLD:activeSpec?CYAN:locked?uiChromeEdge(EDGE_DK):uiChromeEdge(EDGE);
    stepBox(d,x,y,sz,sz,2,INK);
    stepBox(d,x+2,y+2,sz-4,sz-4,1,edge);
    if(uiIsNative() && !locked && !silhouette){
        box(d,x+3,y+2,sz-6,1,lerpRGB(edge,WHITE,4,10));
        box(d,x+3,y+sz-3,sz-6,1,lerpRGB(edge,INK,3,10));
    }
    box(d,x+4,y+4,sz-8,sz-8,INK);
    int ix=x+5, iy=y+5, isz=sz-10;
    if(silhouette){
        vGrad(d,ix,iy,isz,isz,RGB(28,36,48),RGB(14,18,26));
    }else if(locked){
        vGrad(d,ix,iy,isz,isz,RGB(52,60,72),RGB(30,36,44));
    }else{
        vGrad(d,ix,iy,isz,isz,bgTop,bgBot);
        // Glossy inner top highlight + bottom shade bevel
        box(d,ix,iy,isz,2,lerpRGB(bgTop,WHITE,4,10));
        box(d,ix,iy,2,isz,lerpRGB(bgTop,WHITE,2,10));
        box(d,ix,iy+isz-2,isz,2,lerpRGB(bgBot,INK,4,10));
        box(d,ix+isz-2,iy,2,isz,lerpRGB(bgBot,INK,3,10));
    }
    int unit=(sz>=62)?3:2;
    icon16(d,x+sz/2,y+sz/2,iconId,unit,silhouette);
    if(topBadge && *topBadge){
        SelectObject(d,getFont(FONT_TINY));
        box(d,x+4,y+4,24,13,RGB(12,16,24));
        label(d,x+4,y+3,24,14,topBadge,GOLD,DT_CENTER);
    }
    if(numText && *numText){
        SelectObject(d,getFont(FONT_TINY));
        int len=(int)wcslen(numText);
        int bw=max(18,min(sz-8,len*7+8));
        int bx=x+sz-bw-4, by=y+sz-18;
        box(d,bx-1,by-1,bw+2,15,INK);
        box(d,bx,by,bw,13,RGB(14,20,30));
        label(d,bx,by-1,bw,14,numText,hot?GOLD:WHITE,DT_CENTER);
    }
}

// Symmetrical 4-Column Grid inside Left Panel (w=368): colX = {29, 113, 197, 281}, tile = 58x56
static const int gridColX[4]={29, 113, 197, 281};
// Stat tiles: Row 1 (y=238): HP(0), Armor(3), Resist(4), Regen(5); Row 2 (y=313): Atk(1), Spell(2), Mana(6) [+ Gem at col 3]
static const int statTileX[STAT_COUNT]={29, 29, 113, 113, 197, 281, 197};
static const int statTileY[STAT_COUNT]={238, 313, 313, 238, 238, 238, 313};
static const wchar_t *statShort[STAT_COUNT]={L"พลังชีวิต",L"โจมตี",L"พลังเวท",L"เกราะ",L"ต้านทาน",L"ฟื้นเลือด",L"ฟื้นมานา"};
static const COLORREF statTop[STAT_COUNT]={
    RGB(218,58,76),  // 0 HP
    RGB(224,132,48), // 1 Atk
    RGB(154,78,232), // 2 Spell
    RGB(118,140,174),// 3 Armor
    RGB(52,152,238), // 4 Resist
    RGB(72,158,214), // 5 Regen
    RGB(48,136,232)  // 6 Mana
};
static const COLORREF statBot[STAT_COUNT]={
    RGB(118,22,34),
    RGB(122,60,18),
    RGB(76,30,136),
    RGB(56,68,90),
    RGB(22,74,142),
    RGB(28,74,126),
    RGB(20,64,134)
};
// Skills: Row 3 (y=418): Crit(0)->Leech(1) | Mastery(4) + Ult(col3); Row 4 (y=493): Agility(2)->Luck(3) | Pet(col2) + Race(col3)
static const int skillTileX[SKILL_COUNT]={29, 113, 29, 113, 197};
static const int skillTileY[SKILL_COUNT]={418, 418, 493, 493, 418};
static const wchar_t *skillShort[4]={L"คริติคอล",L"ดูดเลือด",L"คล่องตัว",L"โชคลาภ"};
static const COLORREF skillTop[SKILL_COUNT]={
    RGB(62,172,246), // 0 Crit
    RGB(224,58,92),  // 1 Leech
    RGB(56,192,214), // 2 Agility
    RGB(226,174,42), // 3 Luck
    RGB(156,82,234)  // 4 Mastery
};
static const COLORREF skillBot[SKILL_COUNT]={
    RGB(24,86,154),
    RGB(118,20,42),
    RGB(22,96,118),
    RGB(122,82,14),
    RGB(78,32,138)
};

static int hitTabs(int x,int y){
    if(y>=64 && y<90){
        static const int cmds[]={CMD_TAB_STATUS,CMD_TAB_QUESTS,CMD_TAB_FORGE,CMD_TAB_STASH,CMD_TAB_ADVENTURE,CMD_TAB_SETTINGS,CMD_TAB_JOURNAL};
        if(x>=12 && x<360 && (x-12)%50<48)return cmds[(x-12)/50];
    }
    return 0;
}

static int hitStash(int x,int y){
    if(y>=232 && y<258){
        if(x>=606 && x<642)return CMD_BAG_PREV;
        if(x>=716 && x<752)return CMD_BAG_NEXT;
    }
    if(x<0||x>=W||y<0||y>=H)return 0;
    int t=hitTabs(x,y); if(t)return t;
    if(y>=98 && y<122){
        if(x>=12 && x<180)return CMD_STASH_PAGE_0;
        if(x>=188 && x<356)return CMD_STASH_PAGE_1;
    }
    for(int i=0;i<STASH_PER_PAGE;i++){
        int col=i%3, row=i/3;
        int cx=12+col*116, cy=132+row*104;
        if(x>=cx && x<cx+112 && y>=cy && y<cy+96)return CMD_STASH_WITHDRAW_BASE+i;
    }
    if(y>=574 && y<604 && x>=12 && x<356)return CMD_CANCEL;
    for(int i=0;i<8;i++){
        int ry=262+i*27;
        if(x>=394 && x<752 && y>=ry && y<ry+24)return CMD_STASH_DEPOSIT_BASE+i;
    }
    if(y>=564 && y<594){
        if(x>=394 && x<568)return CMD_RECIPE_SCAN;
        if(x>=576 && x<752)return CMD_RECIPE_RESTORE;
    }
    return 0;
}

static int hitAdventure(int x,int y){
    if(x<0||x>=W||y<0||y>=H)return 0;
    int t=hitTabs(x,y); if(t)return t;
    for(int i=0;i<ADV_COUNT;i++){
        int ry=102+i*55;
        if(x>=254 && x<352 && y>=ry+14 && y<ry+44)return CMD_ADV_UP_BASE+i;
    }
    if(y>=522 && y<552){
        if(x>=20 && x<226)return CMD_LANTERN_UPGRADE;
        if(x>=234 && x<350)return CMD_LANTERN_TOGGLE;
    }
    if(y>=574 && y<604 && x>=12 && x<356)return CMD_CANCEL;
    for(int i=0;i<TRAVEL_COUNT;i++){
        int ry=76+i*50;
        if(x>=640 && x<750 && y>=ry+8 && y<ry+38)return CMD_TRAVEL_BUY_BASE+i;
    }
    if(y>=452 && y<484){
        if(x>=396 && x<508)return CMD_PET_SPEC_BASE+0;
        if(x>=514 && x<626)return CMD_PET_SPEC_BASE+1;
        if(x>=632 && x<750)return CMD_PET_SPEC_BASE+2;
    }
    return 0;
}

static int hitStatus(int x,int y){
    if(x<0||x>=W||y<0||y>=H)return 0;
    int t=hitTabs(x,y); if(t)return t;
    // Top 2 Specialization Cards
    if(y>=98 && y<170){
        if(x>=12 && x<180)return CMD_SPEC_0;
        if(x>=188 && x<356)return CMD_SPEC_1;
    }
    // Bulk step bar + AUTO
    if(y>=178 && y<204){
        if(x>=12 && x<58)return CMD_STEP_1;
        if(x>=62 && x<108)return CMD_STEP_5;
        if(x>=112 && x<162)return CMD_STEP_10;
        if(x>=166 && x<216)return CMD_STEP_50;
        if(x>=220 && x<276)return CMD_STEP_MAX;
        if(x>=280 && x<356)return CMD_AUTO;
    }
    // 7 Stat tiles (58x56 + label)
    for(int i=0;i<STAT_COUNT;i++){
        if(x>=statTileX[i]-4 && x<statTileX[i]+62 && y>=statTileY[i] && y<statTileY[i]+72)return i+1;
    }
    // Gem showcase tile (Row 2 Col 3)
    if(x>=277 && x<343 && y>=313 && y<385)return CMD_GEM_INFO;
    // 5 Skill tiles
    for(int i=0;i<SKILL_COUNT;i++){
        if(x>=skillTileX[i]-4 && x<skillTileX[i]+62 && y>=skillTileY[i] && y<skillTileY[i]+72)return 20+i;
    }
    // Ultimate [X] (Row 3 Col 3), Pet (Row 4 Col 2), Race (Row 4 Col 3)
    if(x>=277 && x<343 && y>=418 && y<490)return CMD_ULT_INFO;
    if(x>=193 && x<259 && y>=493 && y<565)return CMD_PET_INFO;
    if(x>=277 && x<343 && y>=493 && y<565)return CMD_RACE_INFO;
    // Bottom actions
    if(y>=574 && y<604){
        if(x>=12 && x<120)return CMD_RESET;
        if(x>=128 && x<238)return CMD_CANCEL;
        if(x>=246 && x<356)return CMD_CONFIRM;
    }
    // Right bottom Skill Rune selector buttons (382..764, y=576..604)
    if(y>=576 && y<604){
        if(x>=394 && x<510)return CMD_RUNE_0;
        if(x>=516 && x<632)return CMD_RUNE_1;
        if(x>=638 && x<752)return CMD_RUNE_2;
    }
    return 0;
}
static int hitQuest(int x,int y){
    if(x<0||x>=QW||y<0||y>=QH)return 0;
    int t=hitTabs(x,y); if(t)return t;
    if(y>=98 && y<132){
        if(x>=12 && x<180)return CMD_NQ_ACCEPT;
        if(x>=188 && x<356)return CMD_NQ_DECLINE;
    }
    for(int i=0;i<QUEST_COUNT;i++){
        int cy=268+i*58;
        if(x>=12 && x<356 && y>=cy && y<cy+54)return CMD_QROW_BASE+i;
    }
    if(y>=654 && y<686){
        if(x>=12 && x<180)return CMD_QREROLL;
        if(x>=188 && x<356)return CMD_QCLOSE;
    }
    return 0;
}
// Paper doll layout. Inventory indices never change with the screen order.
static const int forgeGrid[FORGE_SLOTS]={
    4,0,3, // shoulder, neck, gloves
    6,1,5, // right hand, chest, left hand
    7,2,8  // left ring, boots, right ring
};
static int hitForge(int x,int y){
    if(x<0||x>=FW||y<0||y>=FH)return 0;
    int t=hitTabs(x,y); if(t)return t;
    for(int i=0;i<FORGE_SLOTS;i++){
        int col=i%3, row=i/3;
        int cx=20+col*112, cy=104+row*118;
        if(x>=cx && x<cx+104 && y>=cy && y<cy+98)return CMD_FORGE_BASE+forgeGrid[i];
    }
    if(y>=476 && y<508 && x>=12 && x<356)return CMD_FCLOSE;
    if(y>=462 && y<506){
        if(x>=394 && x<566)return CMD_TEMPER;
        if(x>=574 && x<746)return CMD_GUARD;
    }
    if(y>=546 && y<576){
        if(x>=394 && x<464)return CMD_SPIRIT_FIRE;
        if(x>=468 && x<538)return CMD_SPIRIT_ICE;
        if(x>=542 && x<612)return CMD_SPIRIT_WIND;
        if(x>=616 && x<686)return CMD_SPIRIT_UNHOLY;
        if(x>=690 && x<746)return CMD_SPIRIT_CLEAR;
    }
    return 0;
}

static int hitSettings(int x,int y){
    if(x<0||x>=SW||y<0||y>=SH)return 0;
    int t=hitTabs(x,y); if(t)return t;
    // Left Tray 1: Core toggles (3 rows x 2 cols)
    if(y>=124 && y<150){ if(x>=18&&x<180)return CMD_CFG_REGION; if(x>=188&&x<350)return CMD_CFG_ZONES; }
    if(y>=154 && y<180){ if(x>=18&&x<180)return CMD_CFG_AFFIX;  if(x>=188&&x<350)return CMD_CFG_ENRAGE; }
    if(y>=184 && y<210){ if(x>=18&&x<180)return CMD_CFG_HUD;    if(x>=188&&x<350)return CMD_CFG_TRACKER; }
    // EXP multiplier buttons
    if(y>=218 && y<244){
        if(x>=92  && x<152) return CMD_CFG_EXP1;
        if(x>=158 && x<218) return CMD_CFG_EXP2;
        if(x>=224 && x<284) return CMD_CFG_EXP3;
        if(x>=290 && x<350) return CMD_CFG_EXP5;
    }
    // Left Tray 2: Difficulty selector + Monster chances & Boss Enrage steppers
    if(y>=259 && y<281 && x>=214 && x<350)return CMD_CFG_DIFFICULTY;
    static const int monCmds[4][2]={
        {CMD_CFG_ELITE_DEC,CMD_CFG_ELITE_INC},
        {CMD_CFG_CHAMP_DEC,CMD_CFG_CHAMP_INC},
        {CMD_CFG_MYTHIC_DEC,CMD_CFG_MYTHIC_INC},
        {CMD_CFG_ENRAGE_DEC,CMD_CFG_ENRAGE_INC}
    };
    for(int i=0;i<4;i++){
        int ry=286+i*30;
        if(y>=ry && y<ry+24){
            if(x>=220 && x<248)return monCmds[i][0];
            if(x>=318 && x<346)return monCmds[i][1];
            if(x>=248 && x<318)return monCmds[i][1]; // wheel/click area
        }
    }
    // Left Tray 3: Mouse 3/4/5 binds
    static const int mCmds[3][2]={
        {CMD_CFG_M3_PREV,CMD_CFG_M3_NEXT},
        {CMD_CFG_M4_PREV,CMD_CFG_M4_NEXT},
        {CMD_CFG_M5_PREV,CMD_CFG_M5_NEXT}
    };
    for(int i=0;i<3;i++){
        int ry=444+i*38;
        if(y>=ry && y<ry+28){
            if(x>=138 && x<164)return mCmds[i][0];
            if(x>=320 && x<346)return mCmds[i][1];
            if(x>=164 && x<320)return mCmds[i][1]; // click value advances
        }
    }
    // Left bottom buttons
    if(y>=574 && y<604){
        if(x>=12  && x<120) return CMD_CFG_RESET;
        if(x>=128 && x<238) return CMD_CANCEL;
        if(x>=246 && x<356) return CMD_CFG_SAVE;
    }
    // Right Floating Panel: Read-only World Info + Native UI 4.2.2 Toggle
    if(y>=520 && y<554 && x>=406 && x<740)return CMD_CFG_OPEN_WORLDS;
    if(y>=574 && y<604 && x>=382 && x<568)return CMD_CFG_NATIVE_UI;
    if(y>=574 && y<604 && x>=574 && x<764)return CMD_CFG_FLOAT_TEXT;
    return 0;
}

static void alphaBtnEx(HDC d,int x,int y,int w,int h,const wchar_t *s,int hot,int down,int activeOn,int primary,int disabled){
    if(uiIsNative()){drawNativeBtn(d,x,y,w,h,s,hot,down,activeOn,primary,disabled);return;}
    COLORREF edge=disabled?RGB(49,65,82):hot?GOLD:activeOn?MINT:primary?GOLD:RGB(68,93,119);
    COLORREF top=disabled?RGB(29,40,54):down?RGB(26,40,58):hot?RGB(93,67,37):activeOn?RGB(34,82,118):primary?RGB(168,96,18):RGB(40,59,82);
    stepBox(d,x,y,w,h,3,edge);
    stepBox(d,x+1,y+1,w-2,h-2,2,top);
    vGrad(d,x+2,y+2,w-4,h-4,top,lerpRGB(top,INK,3,10));
    if(activeOn || hot)box(d,x+5,y+h-3,w-10,2,edge);
    label(d,x,y+(down?0:-1),w,h,s,disabled?MUTE:hot?GOLD:WHITE,DT_CENTER);
}
static void alphaBtn(HDC d,int x,int y,int w,int h,const wchar_t *s,int hot,int activeOn,int primary,int disabled){
    int down=(hot && g_uiRenderPressed!=0 && g_uiRenderPressed==g_uiRenderHover);
    alphaBtnEx(d,x,y,w,h,s,hot,down,activeOn,primary,disabled);
}
static void uiBtn(HDC d,const Panel *p,int x,int y,int w,int h,const wchar_t *s,int cmd,int activeOn,int primary,int disabled){
    int hot=(p && cmd && p->hover==cmd);
    int down=(p && cmd && p->pressed==cmd && hot);
    alphaBtnEx(d,x,y,w,h,s,hot,down,activeOn,primary,disabled);
}

static void drawPanelHeader(HDC d,int w,int iconId,COLORREF accTop,COLORREF accBot,const wchar_t *titleTxt,const wchar_t *subTxt,const wchar_t *rLine1,COLORREF rCol1,const wchar_t *rLine2,COLORREF rCol2){
    int nat=uiIsNative();
    COLORREF ht=nat?NAT_HDR_TOP:RGB(30,51,74);
    COLORREF hb=nat?NAT_HDR_BOT:RGB(17,30,47);
    COLORREF line=nat?NAT_SUB_DIV:RGB(44,68,100);
    vGrad(d,nat?5:6,nat?5:6,w-(nat?10:12),52,ht,hb);
    if(!nat)box(d,6,6,w-12,2,accTop);
    box(d,nat?5:6,57,w-(nat?10:12),nat?1:2,line);
    alphaTile(d,12,11,42,iconId,accTop,accBot,0,0,0,0,NULL,NULL);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,60,11,rLine1?178:(w-74),22,titleTxt,WHITE,DT_LEFT);
    SelectObject(d,getFont(FONT_TINY));
    label(d,60,35,rLine1?178:(w-74),18,subTxt,MUTE,DT_LEFT);
    if(rLine1){
        SelectObject(d,getFont(FONT_TINY));
        label(d,w-132,12,118,18,rLine1,rCol1,DT_RIGHT);
    }
    if(rLine2){
        SelectObject(d,getFont(FONT_TINY));
        label(d,w-132,33,118,18,rLine2,rCol2,DT_RIGHT);
    }
}

#include "PanelNav.h"
static void drawTopTabs(HDC d,const Panel *p,int curMode){
    SelectObject(d,getFont(FONT_TINY));
    if(p->rail){
        insetTray(d,12,64,344,26,uiIsNative()?NAT_TRAY_BD:RGB(53,84,108));
        label(d,21,66,326,22,panelHint(p,curMode),CYAN,DT_LEFT|DT_END_ELLIPSIS);
        return;
    }
    static const wchar_t *shortName[]={L"สกิล",L"เควส",L"ช่าง",L"คลัง",L"ผจญภัย",L"ตั้งค่า",L"บันทึก"};
    for(int i=0;i<NAV_ROWS;i++){
        const NavEntry *n=navItems+i;
        uiBtn(d,p,12+50*i,64,48,26,shortName[i],n->cmd,curMode==n->mode,0,
            (i==2 && !p->draft.nearSmith && curMode!=PANEL_FORGE) || (retouch && (i==3 || i==4 || i==6)));
    }
}

// Dynamic Auto-Height Voxel Tooltip — tightly hugs content with zero empty dead space!
static void drawAlphaTooltip(HDC d,int x,int y,int w,int iconId,COLORREF accTop,COLORREF accBot,
    const wchar_t *titleTxt,const wchar_t *descTxt,
    const wchar_t *curHdr,const wchar_t *curTxt,
    const wchar_t *nextHdr,const wchar_t *nextTxt,
    const wchar_t *hintTxt){
    int ix=x+16, iw=w-32;
    SelectObject(d,getFont(FONT_SMALL));
    int hDesc=max(20,measureWrapH(d,iw,descTxt));
    int hCur =max(18,measureWrapH(d,iw-16,curTxt));
    int hNxt =max(18,measureWrapH(d,iw-16,nextTxt));
    int totalH=62 + hDesc + 12 + (30+hCur) + 10 + (30+hNxt) + 38;
    if(totalH<220)totalH=220;
    if(totalH>460)totalH=460;

    alphaFrame(d,x,y,w,totalH,accTop,CW_GLASS);
    // Colored top header band with 16x16 icon
    vGrad(d,x+6,y+6,w-12,46,lerpRGB(accTop,RGB(16,24,38),6,10),RGB(12,18,28));
    box(d,x+6,y+52,w-12,2,lerpRGB(accTop,INK,4,10));
    alphaTile(d,x+12,y+10,38,iconId,accTop,accBot,0,0,0,0,NULL,NULL);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,x+58,y+15,w-72,26,titleTxt,CYAN,DT_LEFT);

    int cy=y+60;
    SelectObject(d,getFont(FONT_SMALL));
    labelWrap(d,ix,cy,iw,hDesc+4,descTxt,WHITE);
    cy+=hDesc+12;

    // Current Level Tinted Card
    int cBoxH=28+hCur;
    insetTray(d,ix-2,cy,iw+4,cBoxH,RGB(78,70,40));
    SelectObject(d,getFont(FONT_TINY));
    label(d,ix+8,cy+5,iw-16,16,curHdr,OLIVE,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    labelWrap(d,ix+8,cy+22,iw-16,hCur+4,curTxt,MINT);
    cy+=cBoxH+10;

    // Next Level Tinted Card
    int nBoxH=28+hNxt;
    insetTray(d,ix-2,cy,iw+4,nBoxH,RGB(44,84,116));
    SelectObject(d,getFont(FONT_TINY));
    label(d,ix+8,cy+5,iw-16,16,nextHdr,CYAN,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    labelWrap(d,ix+8,cy+22,iw-16,hNxt+4,nextTxt,WHITE);

    // Bottom Hint Bar
    SelectObject(d,getFont(FONT_TINY));
    label(d,ix,y+totalH-28,iw,18,hintTxt,MUTE,DT_LEFT);
}

static void drawTotalSummary(HDC d,const Panel *p,int x,int y,int w){
    const State *s=&p->draft;
    int h=388;
    alphaFrame(d,x,y,w,h,EDGE,CW_GLASS);
    wchar_t buf[160];
    int ix=x+16, iw=w-32;

    // Header band
    vGrad(d,x+5,y+5,w-10,50,uiIsNative()?NAT_HDR_TOP:RGB(26,42,68),uiIsNative()?NAT_HDR_BOT:RGB(12,20,34));
    box(d,x+5,y+55,w-10,uiIsNative()?1:2,uiIsNative()?NAT_SUB_DIV:RGB(44,68,100));
    alphaTile(d,x+12,y+11,40,specIconId(s->cls,s->spec),RGB(54,148,228),RGB(24,72,138),0,0,1,0,NULL,NULL);
    SelectObject(d,getFont(FONT_TITLE));
    label(d,x+58,y+11,iw-118,22,L"สรุปค่าพลังรวม",CYAN,DT_LEFT);
    SelectObject(d,getFont(FONT_SMALL));
    swprintf(buf,160,L"Lv.%u/%u",s->level,MAX_LEVEL);
    label(d,x+w-102,y+13,86,20,buf,GOLD,DT_RIGHT);
    SelectObject(d,getFont(FONT_TINY));
    swprintf(buf,160,L"%ls (%ls) • เผ่า%ls • เพชร %u/25",
             classLabel(s->cls),specTitle(s->cls,s->spec),raceLabel(s->race),s->gems);
    label(d,x+58,y+34,w-72,18,buf,ALPHA_OR,DT_LEFT);

    // Spec bonus pill
    insetTray(d,ix-2,y+64,iw+4,26,RGB(44,86,120));
    SelectObject(d,getFont(FONT_TINY));
    swprintf(buf,160,L"สาย%ls: %ls",specTitle(s->cls,s->spec),specSubDesc(s->cls,s->spec));
    label(d,ix+6,y+66,iw-12,22,buf,MINT,DT_CENTER);

    unsigned rowH[9]={0};
    for(int r=0;r<9;r++){
        unsigned clsH=classStatHundredths(s->cls,s->skills[4],r);
        unsigned spcH=specStatHundredths(s->cls,s->spec,r);
        unsigned racH=raceStatHundredths(s->race,s->isNight,r);
        if(r==5)rowH[r]=2*effective(s->skills[0])+clsH+spcH+racH;
        else if(r==6){
            double m=(1.0+0.0004*effective(s->skills[2]))*(1.0+clsH/10000.0)*(1.0+spcH/10000.0)*(1.0+racH/10000.0);
            rowH[r]=(unsigned)((m-1.0)*10000.0+0.5);
        }else{
            int si=(r<5)?r:(r==7?5:6);
            double m=1.0+(statPerPoint[si]*s->points[si])/100.0;
            if(r==1||r==2)m*=(1.0+0.01*s->gems);
            m*=(1.0+clsH/10000.0)*(1.0+spcH/10000.0)*(1.0+racH/10000.0);
            rowH[r]=(unsigned)((m-1.0)*10000.0+0.5);
        }
    }
    unsigned leechH=2*effective(s->skills[1])+(s->cls==CLS_ROGUE?effective(s->skills[4]):0)+(s->cls==CLS_ROGUE&&s->spec==0?400:0)+(s->race==RACE_UNDEAD?500:0);
    unsigned petPct=(unsigned)min(200.0,1.5*(s->level>1?s->level-1:0))+s->gems;
    unsigned exp2H=3*effective(s->skills[3]);

    static const wchar_t *Lnames[6]={L"พลังชีวิต",L"พลังโจมตี",L"พลังเวท",L"เกราะป้องกัน",L"ต้านทานเวท",L"ฟื้นเลือด"};
    static const int Lidx[6]={0,1,2,3,4,7};
    static const wchar_t *Rnames[6]={L"ฟื้นมานา",L"คริติคอล",L"ดูดเลือด",L"ความเร็วตี",L"สัตว์เลี้ยง",L"EXP x2"};
    int colW=(iw-12)/2;
    SelectObject(d,getFont(FONT_SMALL));
    for(int i=0;i<6;i++){
        int ry=y+98+i*36;
        if((i&1)==0)box(d,ix-4,ry-2,iw+8,30,uiIsNative()?NAT_ROW_ALT:RGB(16,24,36));
        label(d,ix+2,ry,colW-64,24,Lnames[i],MUTE,DT_LEFT);
        swprintf(buf,160,L"+%.1f%%",rowH[Lidx[i]]/100.0);
        label(d,ix+colW-64,ry,64,24,buf,MINT,DT_RIGHT);

        int rx=ix+colW+12;
        label(d,rx+2,ry,colW-64,24,Rnames[i],MUTE,DT_LEFT);
        COLORREF vc=MINT;
        if(i==0){swprintf(buf,160,L"+%.1f%%",rowH[8]/100.0);}
        else if(i==1){swprintf(buf,160,L"+%.1f%%",rowH[5]/100.0);vc=GOLD;}
        else if(i==2){swprintf(buf,160,L"+%.1f%%",leechH/100.0);vc=CORAL;}
        else if(i==3){swprintf(buf,160,L"+%.1f%%",rowH[6]/100.0);vc=CYAN;}
        else if(i==4){swprintf(buf,160,L"+%u%%",petPct);vc=MINT;}
        else{swprintf(buf,160,L"+%.1f%%",exp2H/100.0);vc=GOLD;}
        label(d,rx+colW-64,ry,64,24,buf,vc,DT_RIGHT);
    }

    box(d,ix,y+h-60,iw,2,RGB(44,64,92));
    SelectObject(d,getFont(FONT_TINY));
    swprintf(buf,160,L"โบนัสเผ่า%ls: %ls",raceLabel(s->race),raceDesc(s->race));
    label(d,ix,y+h-52,iw,18,buf,raceColor(s->race),DT_LEFT);
    label(d,ix,y+h-30,iw,18,L"ชี้เมาส์ที่ไทล์เพื่อดูรายละเอียด • หมุนลูกกลิ้งเมาส์ปรับแต้มได้",MUTE,DT_LEFT);
}

static void drawSkillRuneCard(HDC d,const Panel *p,int x,int y,int w){
    const State *s=&p->draft;
    unsigned rune=clampSkillRune(s->skillRune);
    const SpecSkillDef *zDef=getZSkillDef(s->cls,s->spec);
    const SpecSkillDef *vDef=getVSkillDef(s->cls,s->spec);
    int h=154;
    alphaFrame(d,x,y,w,h,EDGE,CW_GLASS);
    drawSubHeader(d,x+5,y+5,w-10,25);

    wchar_t buf[160];
    int ix=x+14, iw=w-28;
    SelectObject(d,getFont(FONT_TINY));
    swprintf(buf,160,L"สกิลลัด   /   รูน%ls",skillRuneName(rune));
    label(d,ix,y+9,iw,18,buf,GOLD,DT_LEFT);

    unsigned zCd=(skillEffectiveCooldownMs(zDef->cdMs,s->skills[4],rune)+500)/1000;
    unsigned vCd=(skillEffectiveCooldownMs(vDef->cdMs,s->skills[4],rune)+500)/1000;
    int vShots=skillEffectiveShotCount(vDef,rune);
    unsigned vDmg=(unsigned)(skillEffectiveDamage(vDef,s)+0.5f);
    unsigned xDur=activeSkillDurationMs(s->skills[4])/1000u;
    unsigned xCd=activeSkillCooldownMs(s->skills[4]);
    if(rune==SKILL_RUNE_OVERCHARGE){xCd=(xCd*85u+50u)/100u;if(xCd<20000u)xCd=20000u;}
    xCd=(xCd+500)/1000;

    swprintf(buf,160,L"[%lc] %ls  Lv.5  •  %uวิ  •  %ls",modernKey(0),zDef->name,zCd,zDef->shortDesc);
    label(d,ix,y+36,iw,18,buf,CYAN,DT_LEFT|DT_END_ELLIPSIS);
    swprintf(buf,160,L"[%lc] %ls (Lv.10 • %dนัด • ~%u • CD %uวิ)",modernKey(1),vDef->name,vShots,vDmg,vCd);
    label(d,ix,y+56,iw,18,buf,ALPHA_OR,DT_LEFT|DT_END_ELLIPSIS);
    swprintf(buf,160,L"[%lc] %ls (Lv.10 • นาน %uวิ • CD %uวิ)",modernKey(2),activeSpecSkillName(s->cls,s->spec),xDur,xCd);
    label(d,ix,y+76,iw,18,buf,MINT,DT_LEFT|DT_END_ELLIPSIS);

    swprintf(buf,160,L"รูน%ls: %ls",skillRuneName(rune),skillRuneShortDesc(rune));
    label(d,ix,y+97,iw,18,buf,WHITE,DT_LEFT|DT_END_ELLIPSIS);

    uiBtn(d,p,x+12, y+118,116,28,L"สมดุล",        CMD_RUNE_0,rune==SKILL_RUNE_BALANCED,  0,0);
    uiBtn(d,p,x+134,y+118,116,28,L"พายุ (+4นัด)", CMD_RUNE_1,rune==SKILL_RUNE_TEMPEST,   0,0);
    uiBtn(d,p,x+256,y+118,114,28,L"อัดแน่น +28%", CMD_RUNE_2,rune==SKILL_RUNE_OVERCHARGE,0,0);
}
