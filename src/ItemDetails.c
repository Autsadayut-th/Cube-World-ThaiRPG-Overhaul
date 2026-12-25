#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <wchar.h>
#include <string.h>
#include <stdlib.h>
typedef struct{void **vt;BYTE priority[64];} Mod;
static void *vt[64];static Mod mod;
extern unsigned char paintOverlay(void*,const void*,int,int,int,const float*);
extern int locateItemCard(void*,int,float*);
#define W 392
#define H 148
#define LIMIT 768
static const wchar_t *tabs[]={L"สัตว์เลี้ยง",L"อุปกรณ์",L"ไอเทม",L"วัตถุดิบ",L"ของพิเศษ",L"อาร์ติแฟกต์"};
typedef struct {wchar_t name[96],kind[128],tip[192],english[32];int group;} Item;
static Item list[LIMIT];static int count,thai;
static wchar_t thaiFontFace[64];
static wchar_t logfile[MAX_PATH];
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
        if(memcmp(rec,"name",4)==0){nameOff=rdBE32(rec+8);nameLen=rdBE32(rec+12);break;}
    }
    if(!nameOff||nameLen<6||nameLen>512*1024){fclose(f);return 0;}
    BYTE *tbl=(BYTE*)malloc(nameLen);
    if(!tbl){fclose(f);return 0;}
    int ok=0;
    if(fseek(f,(long)nameOff,SEEK_SET)==0 && fread(tbl,1,nameLen,f)==nameLen){
        unsigned nRec=rdBE16(tbl+2), strOff=rdBE16(tbl+4);
        int bestPri=0;
        for(unsigned i=0;i<nRec && 6+(i+1)*12<=nameLen;i++){
            const BYTE *r=tbl+6+i*12;
            unsigned pid=rdBE16(r),eid=rdBE16(r+2),lid=rdBE16(r+4),nid=rdBE16(r+6);
            unsigned slen=rdBE16(r+8),soff=rdBE16(r+10);
            if(nid!=1||!slen||strOff+soff+slen>nameLen)continue;
            int pri=0;
            if(pid==3&&(eid==1||eid==10)&&(slen%2)==0)pri=(lid==0x0409)?3:2;
            else if(pid==1&&eid==0)pri=1;
            if(pri<=bestPri)continue;
            const BYTE *sp=tbl+strOff+soff;
            size_t n=0;
            if(pid==3){
                size_t chars=slen/2;if(chars>=cap)chars=cap-1;
                for(size_t k=0;k<chars;k++){wchar_t ch=(wchar_t)rdBE16(sp+k*2);if(!ch)break;out[n++]=ch;}
            }else{
                size_t chars=slen;if(chars>=cap)chars=cap-1;
                for(size_t k=0;k<chars;k++){if(!sp[k]||sp[k]>=0x80)break;out[n++]=(wchar_t)sp[k];}
            }
            if(n>0){out[n]=0;bestPri=pri;ok=1;}
        }
    }
    free(tbl);fclose(f);return ok;
}
static void note(const char *what,int n){
    if(!*logfile)return;FILE *f=_wfopen(logfile,L"ab");
    if(f){fprintf(f,"ItemDetails 1.7 %s %d\n",what,n);fclose(f);}
}
static const wchar_t *tabsEn[]={L"Pets",L"Equipment",L"Items",L"Ingredients",L"Special",L"Artifacts"};
static int group(const wchar_t *s){
    for(int i=0;i<6;i++)if(!wcscmp(s,tabs[i])||!_wcsicmp(s,tabsEn[i]))return i;
    return -1;
}
static void readData(const wchar_t *path){
    FILE *fp=_wfopen(path,L"rb");if(!fp)return;
    char line[2048];wchar_t buf[1024];
    while(count<LIMIT&&fgets(line,sizeof line,fp)){
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,line,-1,buf,1024))continue;
        wchar_t *fields[5]={buf+(buf[0]==0xfeff)};int k=1;
        for(wchar_t *p=buf;*p&&k<5;p++)if(*p==9){*p=0;fields[k++]=p+1;}
        if(k!=5||!*fields[0]||wcslen(fields[0])>=96||wcslen(fields[2])>=128||wcslen(fields[3])>=192)continue;
        size_t elen=wcslen(fields[4]);
        while(elen&&(fields[4][elen-1]==L'\r'||fields[4][elen-1]==L'\n'))fields[4][--elen]=0;
        if(!elen||elen>=32)continue;
        int tab=group(fields[1]);if(tab<0)continue;
        Item *it=list+count++;it->group=tab;
        wcscpy(it->name,fields[0]);wcscpy(it->kind,fields[2]);wcscpy(it->tip,fields[3]);wcscpy(it->english,fields[4]);
    }fclose(fp);
}
static int isWordSep(wchar_t c){
    return c==0 || c==L' ' || c==L'\t' || c==L'+' || c==L'-' || c==L'(' || c==L')' ||
           c==L'[' || c==L']' || c==L'/' || c==L'.' || c==L':' || c==L',';
}
static int hasWordBounded(const wchar_t *hay,const wchar_t *needle,size_t nlen){
    const wchar_t *p=hay;
    while((p=wcsstr(p,needle))!=NULL){
        int leftOk=(p==hay || isWordSep(p[-1]));
        int rightOk=isWordSep(p[nlen]);
        if(leftOk && rightOk)return 1;
        p++;
    }
    return 0;
}
static int match(const wchar_t *s){
    int best=-1;size_t longest=0;
    if(!s||!*s)return -1;
    wchar_t clean[192];
    wcsncpy(clean,s,191);clean[191]=0;
    // Strip trailing stack count like " (6)" so "Mushroom (6)" matches "Mushroom"
    size_t clen=wcslen(clean);
    if(clen>3 && clean[clen-1]==L')'){
        size_t j=clen-1;
        while(j>0 && clean[j-1]>=L'0' && clean[j-1]<=L'9')j--;
        if(j>1 && j<clen-1 && clean[j-1]==L'(' && clean[j-2]==L' '){
            clean[j-2]=0;
            while((clen=wcslen(clean))>0 && clean[clen-1]==L' ')clean[clen-1]=0;
        }
    }
    // 1. Exact match (Thai or English)
    for(int i=0;i<count;i++){
        if(!wcscmp(clean,list[i].name))return i;
        if(list[i].english[0]&&!_wcsicmp(clean,list[i].english))return i;
    }
    // 2. Word-bounded prefix match (e.g. "โล่ เหล็ก มีรอยขีดข่วน" -> "โล่" rather than "เหล็ก")
    for(int i=0;i<count;i++){
        size_t len=wcslen(list[i].name);
        if(len>longest && len>=3 && clen>=len && wmemcmp(clean,list[i].name,len)==0 && isWordSep(clean[len])){
            longest=len;best=i;
        }
    }
    if(best>=0)return best;
    // 3. Word-bounded substring match (never matches glued substrings like "ความเร็วเดินเรือ" or "รัศมีแสง")
    for(int i=0;i<count;i++){
        size_t len=wcslen(list[i].name);
        if(len>longest && len>=3 && hasWordBounded(clean,list[i].name,len)){longest=len;best=i;}
    }
    if(best>=0)return best;
    for(int i=0;i<count;i++){
        size_t len=wcslen(list[i].english);
        if(len>longest && len>=4 && hasWordBounded(clean,list[i].english,len)){longest=len;best=i;}
    }
    return best;
}
typedef struct {const void *widget;float x,y;int id;} Seen;
static int lastHovered=-1;
static Seen seen[144];static int total,tab=-1,pick=-1,manual=-1,hidden;
static SRWLOCK guard=SRWLOCK_INIT;
__declspec(dllexport) void ItemDetailsText(const void *widget,const wchar_t *s,size_t n,float x,float y){
    if(!count||!s||n<2||n>190)return;
    wchar_t name[192];wmemcpy(name,s,n);name[n]=0;
    name[wcscspn(name,L"\r\n")]=0;
    wchar_t *start=name;while(*start==L' ')start++;
    size_t len=wcslen(start);while(len&&start[len-1]==L' ')start[--len]=0;
    if(!len)return;
    // ThaiMod passes the raw label BEFORE translating English -> Thai, so accept both.
    int g=group(start);
    AcquireSRWLockExclusive(&guard);
    if(g>=0){tab=g;ReleaseSRWLockExclusive(&guard);return;}
    if(total<144){
        int id=match(start);
        if(id>=0){
            for(int i=0;i<total;i++){
                if(seen[i].id!=id)continue;
                if(seen[i].widget!=widget || x-seen[i].x>25 || seen[i].x-x>25 || y-seen[i].y>20 || seen[i].y-y>20){
                    pick=id;
                }
            }
            seen[total++]=(Seen){widget,x,y,id};
        }
    }
    ReleaseSRWLockExclusive(&guard);
}
static int resolve(void){
    int id=pick;
    // A real hover draws the item name at least twice (inventory row + tooltip title).
    // Do NOT trigger on a single-occurrence label (e.g. a 1-item tab with no hover).
    if(id<0 && total){
        for(int i=0;i<total && id<0;i++){
            int k=seen[i].id;
            if(tab>=0 && list[k].group!=tab)continue;
            for(int j=0;j<i;j++)if(seen[j].id==k){id=k;break;}
        }
    }
    total=0;tab=-1;pick=-1;return id;
}
static int step(int index,int dir,int byTab){
    int from=list[index].group;
    for(int i=1;i<=count;i++){
        int n=(index+count+dir*i)%count;
        if(byTab?list[n].group==(from+dir+6)%6:list[n].group==from)return n;
    }
    return index;
}
static int keys(Mod *m,HWND hwnd,UINT msg,WPARAM key,LPARAM lp){
    if(!count||msg!=WM_KEYDOWN)return 0;
    int handled=1;
    AcquireSRWLockExclusive(&guard);
    if(key==VK_F2){if(!(lp&(1L<<30)))manual=manual<0?(lastHovered>=0?lastHovered:0):-1;}
    else if(manual<0)handled=0;
    else if(key==VK_ESCAPE)manual=-1;
    else if(key==VK_LEFT||key==VK_RIGHT)manual=step(manual,key==VK_LEFT?-1:1,1);
    else if(key==VK_UP||key==VK_DOWN||key==VK_PRIOR||key==VK_NEXT){
        int dir=key==VK_UP||key==VK_PRIOR?-1:1;
        for(int i=0;i<((key==VK_PRIOR||key==VK_NEXT)?5:1);i++)manual=step(manual,dir,0);
    }else handled=0;
    ReleaseSRWLockExclusive(&guard);return handled;
}
static void keyboard(Mod*m,BYTE*k){if(manual>=0&&k){k[0xc8]=k[0xd0]=k[0xcb]=k[0xcd]=k[0xc9]=k[0xd1]=0;}}
static void rect(HDC d,int x,int y,int w,int h,COLORREF c){
    RECT r={x,y,x+w,y+h};SetDCBrushColor(d,c);FillRect(d,&r,GetStockObject(DC_BRUSH));
}
static HFONT font(int n){
    const wchar_t *face=(thai&&thaiFontFace[0])?thaiFontFace:L"Leelawadee UI";
    return CreateFontW(-n,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
}
static void label(HDC d,int x,int y,int w,int h,const wchar_t*s,COLORREF c,UINT f){
    RECT r={x,y,x+w,y+h};SetTextColor(d,0);
    for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){RECT a=r;OffsetRect(&a,i,j);DrawTextW(d,s,-1,&a,f|DT_NOPREFIX);}
    SetTextColor(d,c);DrawTextW(d,s,-1,&r,f|DT_NOPREFIX);
}
static void draw(HDC d,int id,int book){
    Item *t=&list[id];COLORREF white=RGB(250,250,250),gold=RGB(255,202,68),green=RGB(140,249,88);
    rect(d,0,0,W,H,0);rect(d,2,2,W-4,H-4,white);rect(d,4,4,W-8,H-8,0);rect(d,6,6,W-12,H-12,RGB(5,18,25));
    SetBkMode(d,TRANSPARENT);
    HFONT a=font(19),b=font(16),c=font(14);HGDIOBJ old=SelectObject(d,a);
    label(d,15,10,253,27,t->name,green,DT_SINGLELINE|DT_END_ELLIPSIS);
    SelectObject(d,c);label(d,272,13,104,22,tabs[t->group],white,DT_RIGHT|DT_SINGLELINE);
    rect(d,15,39,W-30,1,RGB(65,83,80));
    SelectObject(d,b);label(d,15,44,W-30,23,t->kind,gold,DT_SINGLELINE);
    label(d,15,69,W-30,46,t->tip,white,DT_WORDBREAK|DT_END_ELLIPSIS);
    SelectObject(d,c);wchar_t hint[144];
    if(book){
        int n=0,pos=0;for(int j=0;j<count;j++)if(list[j].group==t->group){n++;if(j<=id)pos++;}
        swprintf(hint,144,L"%d/%d    ซ้ายขวา เปลี่ยนหมวด    ขึ้นลง เลือกของ    F2 ปิด",pos,n);
    }else wcscpy(hint,L"F2   เปิดคู่มือไอเทมทุกหมวด");
    label(d,15,117,W-30,21,hint,RGB(167,207,234),DT_SINGLELINE);
    SelectObject(d,old);DeleteObject(a);DeleteObject(b);DeleteObject(c);
}
enum { CARD_W=190,CARD_H=187 };
static void itemCard(HDC d,int id){
    Item *t=&list[id];
    rect(d,0,0,CARD_W,CARD_H,RGB(5,18,25));
    SetBkMode(d,TRANSPARENT);
    HFONT body=font(16),small=font(14);
    HGDIOBJ old=SelectObject(d,body);
    label(d,3,0,184,46,t->kind,RGB(255,201,68),DT_WORDBREAK|DT_END_ELLIPSIS);
    label(d,3,48,184,104,t->tip,RGB(248,249,253),DT_WORDBREAK|DT_END_ELLIPSIS);
    SelectObject(d,small);
    label(d,3,158,184,24,L"F2   เปิดคู่มือไอเทม",RGB(151,215,255),DT_SINGLELINE);
    SelectObject(d,old);DeleteObject(body);DeleteObject(small);
}
static void present(Mod*m,void*swap,UINT sync,UINT flags){
    static HDC dc[2];static unsigned *pixels[2];static int prev=-1,book=-1,once,failStreak;
    AcquireSRWLockExclusive(&guard);
    int rows=total,groupId=tab;
    int id=resolve(),mode=manual>=0;
    static ULONGLONG lastSeen;
    ULONGLONG now=GetTickCount64();
    if(id>=0){lastHovered=id;lastSeen=now;}
    else if(rows && now-lastSeen<90)id=lastHovered;
    else lastHovered=-1;
    if(mode)id=manual;
    ReleaseSRWLockExclusive(&guard);
    float card[4];
    int compact=locateItemCard(swap,!hidden&&!mode&&id>=0?id:-1,card);
    static int lastDiag=-999;
    int diag=id>=0?(compact>0?10000:0)+id:-(rows+1);
    if(!mode && (rows||id>=0) && diag!=lastDiag){
        lastDiag=diag;note("labels",rows);note("tab",groupId);note("item",id);note("card",compact);
    }
    if(id<0||hidden||(!mode&&compact<=0))return;
    int w=compact?CARD_W:W,h=compact?CARD_H:H;
    if(!dc[compact]){
        dc[compact]=CreateCompatibleDC(NULL);BITMAPINFO info={0};info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
        HBITMAP bmp=CreateDIBSection(dc[compact],&info,DIB_RGB_COLORS,(void**)&pixels[compact],NULL,0);
        if(!dc[compact]||!bmp){hidden=1;return;}SelectObject(dc[compact],bmp);
    }
    int dirty=(id!=prev||book!=mode+2*compact);
    unsigned *px=pixels[compact];
    if(dirty){
        if(compact)itemCard(dc[1],id);else draw(dc[0],id,mode);
        GdiFlush();
        for(int i=0;i<w*h;i++){unsigned c=px[i]&0xffffff;px[i]=c|(c==0x051219?(compact?0:0xd9000000):0xff000000);}
        prev=id;book=mode+2*compact;
    }
    if(!paintOverlay(swap,px,w,h,dirty,compact?card:NULL)){
        if(++failStreak>=60){hidden=1;note("render error",failStreak);}
    }else{
        failStreak=0;
        if(!(once&(1<<mode))){once|=1<<mode;note(mode?"guide":"hover",id);}
    }
}
static void init(Mod*m){
    wchar_t path[MAX_PATH];DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!n||n>=MAX_PATH-50)return;wchar_t *tail=wcsrchr(path,L'\\');if(!tail)return;
    wcscpy(tail,L"\\Mods\\ItemDetails\\items-th.tsv");readData(path);
    wcscpy(tail,L"\\Mods\\ThaiMod\\font.ttf");
    thai=(AddFontResourceExW(path,FR_PRIVATE,NULL)>0 && readTtfFamilyName(path,thaiFontFace,64));
    wcscpy(tail,L"\\Mods\\ItemDetails\\items.log");wcscpy(logfile,path);
    note("items",count);
    // Do NOT hook 0x15E710: that belongs to cube::Speech (NPC dialogue/quests), not the inventory hover tooltip.
}
static int stub(void *m,...){return 0;}
__declspec(dllexport) int ModMajorVersion(void){return 7;}
__declspec(dllexport) int ModMinorVersion(void){return 1;}
__declspec(dllexport) void ModPreInitialize(void){}
__declspec(dllexport) void *MakeMod(void){
    for(int i=0;i<64;i++)vt[i]=stub;
    mod.vt=vt;memset(mod.priority,2,sizeof mod.priority);
    vt[0]=init;vt[7]=keys;vt[8]=keyboard;vt[10]=present;
    return &mod;
}
