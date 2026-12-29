#pragma once
// All mutations run under the existing State lock. Never retain a Creature pointer.
enum { LW_ARENA=1,LW_PORTAL,LW_RAID, LW_BOOK=512 };
typedef struct { int x,y; unsigned reputation; } Village43;
typedef struct {
    unsigned honor,stones,stance,unlocked,bounty,progress,completed;
    unsigned short kills[LW_BOOK];
    Village43 towns[64];
} Guild43;
// A live trial with end == 0 is preparing. Only ready waves accept kills.
typedef struct {
    int kind,x,y,wave,count;
    ULONGLONG end;
    unsigned serial,attempts;
    ULONGLONG retryAt;
} Trial43;
static int waveSpawns=1;
static unsigned waveSerial;
typedef struct {
    Guild43 book;
    Trial43 trial;
    wchar_t key[80],world[80];
    int ready,alive,px,py,nearTown,tx,ty,camp,cx,cy,alternate;
    ULONGLONG next;
    uint64_t ids[16],times[16];
    unsigned slot;
} Living43;
static Living43 lw;
static const wchar_t *const lwNames[]={L"สงบ",L"อารีนา",L"ประตูปีศาจ",L"โจรบุก"};
static const wchar_t *const lwPaths[]={L"ปกติ",L"นักพรตหมัดวายุ",L"เนโครแมนเซอร์"};
static void lwSay(const wchar_t *msg){queueChat(msg,.46f,.8f,1.f);}
static int lwBlock(const BYTE *c,int axis){return (int)(*(const int64_t*)(c+axis)>>16);}
static int lwAvailable(void){return lw.ready && lw.alive && !retouch && !g_wgMpClientBypass;}
static void lwReset(void){memset(&lw,0,sizeof lw);}
static void lwStop(ULONGLONG now){lw.trial=(Trial43){0};lw.next=now+300000;}
static void lwReadyNatural(ULONGLONG now,int blocked){
    if(!blocked && lwAvailable() && lw.trial.kind && !lw.trial.end &&
       (!waveSpawns || lw.trial.kind==LW_RAID))lw.trial.end=now+300000;
}
static void lwSync(const State *s,const BYTE *p,ULONGLONG now){
    if(!p || !s->key[0] || !g_activeWorldId[0] || retouch || g_wgMpClientBypass){lwReset();return;}
    wchar_t world[80]=L"Guild43_";
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,g_activeWorldId,-1,world+8,72)){lwReset();return;}
    if(wcscmp(lw.key,s->key) || wcscmp(lw.world,world)){
        lwReset();lwStop(now);
        wcscpy(lw.key,s->key);wcscpy(lw.world,world);
        wchar_t probe[4];
        GetPrivateProfileStringW(lw.key,lw.world,L"-",probe,4,file);
        Guild43 b={0};
        if(wcscmp(probe,L"-") && (!GetPrivateProfileStructW(lw.key,lw.world,&b,sizeof b,file)
           || b.stance>2 || b.unlocked>3 || (b.stance && !(b.unlocked&(1u<<(b.stance-1))))
           || b.bounty>2 || b.progress>3 || b.honor>1000000 || b.stones>1000000)){
            lwSay(L"ข้อมูลกิลด์เสียหาย • ระงับการบันทึก");return;
        }
        lw.book=b;lw.ready=1;
    }
    lw.px=lwBlock(p,0x10);lw.py=lwBlock(p,0x18);
    lw.alive=*(const float*)(p+0x180)>0;
    if(!lw.alive)lwStop(now);
    if(lw.trial.end && now>=lw.trial.end){lwStop(now);lwSay(L"หมดเวลาท้าทาย");}
}
static int lwSave(Guild43 b){
    if(!lwAvailable() || !WritePrivateProfileStructW(lw.key,lw.world,&b,sizeof b,file)){
        lwSay(L"บันทึกกิลด์ไม่ได้ • ยกเลิกการเปลี่ยนแปลง");return 0;
    }
    lw.book=b;return 1;
}
static unsigned lwRep(Guild43 *b,int add,int x,int y){
    Village43 *empty=NULL;
    for(int i=0;i<64;i++){
        Village43 *v=&b->towns[i];
        if(!v->reputation){if(!empty)empty=v;continue;}
        if(v->x==x && v->y==y){
            if(add)v->reputation=min(v->reputation,100u-add)+add;
            return v->reputation;
        }
    }
    if(add && empty)*empty=(Village43){x,y,(unsigned)add};
    return empty?(unsigned)add:0;
}
static unsigned lwLocal(void){return lw.nearTown?lwRep(&lw.book,0,lw.tx>>8,lw.ty>>8):0;}
static unsigned lwDiscount(unsigned rep){return rep>=30?10:rep>=10?5:0;}
static void onBuyPrice(Mod *m,void *item,int *price){
    if(!active || !inWorld || !price || *price<=1 || !TryAcquireSRWLockShared(&lock))return;
    unsigned pct=lwAvailable()?lwDiscount(lwLocal()):0;
    ReleaseSRWLockShared(&lock);
    *price-=(int)((int64_t)*price*pct/100);
}
static const wchar_t *lwRank(unsigned honor){return honor>=100?L"ตำนาน":honor>=30?L"วีรบุรุษ":L"คนแปลกหน้า";}
static int lwInZone(const BYTE *c){
    double x=(double)lwBlock(c,0x10)-lw.trial.x,y=(double)lwBlock(c,0x18)-lw.trial.y;
    return x*x+y*y<=256.*256.;
}
static void lwStart(int kind,ULONGLONG now){
    if(!lwAvailable())return;
    if(lw.trial.kind){lwSay(L"มีภารกิจอยู่ • /guild cancel เพื่อยกเลิก");return;}
    if(kind==LW_RAID && !lw.nearTown){lwSay(L"เข้าใกล้ NPC ร้านค้าก่อน");return;}
    int x=kind==LW_RAID?lw.tx:kind==LW_PORTAL && lw.camp?lw.cx:lw.px;
    int y=kind==LW_RAID?lw.ty:kind==LW_PORTAL && lw.camp?lw.cy:lw.py;
    if(!++waveSerial)++waveSerial;
    lw.trial=(Trial43){.kind=kind,.x=x,.y=y,.wave=1,.serial=waveSerial};
    lwSay(kind==LW_RAID?L"โจรบุก • ปราบศัตรู 6 ตัวใกล้เมืองใน 5 นาที":
          kind==LW_PORTAL?L"ปิดประตูปีศาจ • ปราบ 4 ตัว แล้วล่าอีลิตหรือบอส":
          L"อารีนา • ล่า 3 ตัว → อีลิต 2 ตัว → บอส 1 ตัว • เวฟละ 5 นาที");
}
static void lwAuto(ULONGLONG now){
    if(!lwAvailable() || lw.trial.kind || now<lw.next || !lw.camp)return;
    int raid=lw.nearTown && !lw.alternate;
    lwStart(raid?LW_RAID:LW_PORTAL,now);lw.alternate=raid;
}
static int lwGoal(Trial43 t){
    if(t.kind==LW_RAID)return 6;
    if(t.kind==LW_PORTAL)return t.wave==1?4:1;
    return 4-t.wave;
}
static const wchar_t *lwTarget(Trial43 t){
    return t.wave==3?L"บอส":t.wave==2?L"อีลิต+":L"ศัตรู";
}
static void lwKill(const BYTE *c,int elite,int boss,ULONGLONG now){
    if(!lwAvailable() || c[0x60]!=HOSTILE)return;
    uint64_t id=*(const uint64_t*)(c+8);
    if(waveElite(id))elite=1;
    if(!id)id=(uintptr_t)c;
    for(int i=0;i<16;i++)if(lw.ids[i]==id && now-lw.times[i]<3000)return;
    Guild43 b=lw.book;
    unsigned race=*(const unsigned*)(c+0x64);
    if(race<LW_BOOK && b.kills[race]<65535)b.kills[race]++;
    int paid=0,won=0,advanced=0;
    if((b.bounty==1 && (elite||boss)) || (b.bounty==2 && boss)){
        if(++b.progress>=(b.bounty==1?3u:1u)){
            b.bounty=b.progress=0;b.completed++;paid=1;
        }
    }
    Trial43 t=lw.trial;
    if(t.kind && now<t.end && lwInZone(c) && (t.wave==1 || boss || (t.wave==2 && elite))){
        if(++t.count>=lwGoal(t)){
            won=t.kind==LW_RAID || t.wave==(t.kind==LW_ARENA?3:2);
            if(!won){
                t.count=0;t.wave++;t.end=0;
                t.attempts=0;t.retryAt=0;advanced=1;
            }
        }
    }
    int prize=won?(t.kind==LW_ARENA?30:15):0;
    b.honor=min(1000000u,b.honor+prize+paid*10);
    b.stones=min(1000000u,b.stones+prize/15+paid);
    if(won && t.kind==LW_RAID)lwRep(&b,10,t.x>>8,t.y>>8);
    else if(lw.nearTown)lwRep(&b,1,lw.tx>>8,lw.ty>>8);
    if(memcmp(&b,&lw.book,sizeof b) && !lwSave(b))return;
    unsigned k=lw.slot++%16;lw.ids[k]=id;lw.times[k]=now;
    lw.trial=t;
    if(paid)lwSay(L"ค่าหัวสำเร็จ • เกียรติยศ +10 • หินวิญญาณ +1");
    if(advanced)lwSay(t.wave==2?L"เวฟ 2 • ล่าอีลิตหรือบอส":L"เวฟสุดท้าย • ล่าบอส");
    if(won){lwStop(now);lwSay(prize==30?L"ชนะอารีนา • เกียรติยศ +30 • หินวิญญาณ +2":L"ป้องกันสำเร็จ • เกียรติยศ +15 • หินวิญญาณ +1");}
}
static float lwStat(int i,ULONGLONG now){
    if(!lwAvailable() || now>=state.activeUntil)return 1;
    if(lw.book.stance==1 && (i==1 || i==3 || i==6))return 1.12f;
    if(lw.book.stance==2 && (i==2 || i==7 || i==8))return 1.18f;
    return 1;
}
typedef struct {
    unsigned honor,stones,stance,bounty,progress,rep,species,seconds,unlocked;
    int ready,nearTown;
    Trial43 trial;
    unsigned ids[4],kills[4];
} GuildView;
static GuildView lwView(ULONGLONG now){
    GuildView v={0};
    v.ready=lwAvailable();v.nearTown=lw.nearTown;
    v.honor=lw.book.honor;v.stones=lw.book.stones;v.stance=lw.book.stance;v.unlocked=lw.book.unlocked;
    v.bounty=lw.book.bounty;v.progress=lw.book.progress;v.rep=lwLocal();v.trial=lw.trial;
    if(v.trial.end>now)v.seconds=(unsigned)((v.trial.end-now+999)/1000);
    for(unsigned i=0;i<LW_BOOK;i++)if(lw.book.kills[i]){
        if(v.species<4){v.ids[v.species]=i;v.kills[v.species]=lw.book.kills[i];}
        v.species++;
    }
    return v;
}
static const wchar_t *const lwCommands[]={L"/arena",L"/guild portal",L"/guild raid",L"/guild cancel",
    L"/guild elite",L"/guild boss",L"/guild monk",L"/guild necro",L"/guild off"};
static int lwChat(const wchar_t *cmd){
    if(_wcsicmp(cmd,L"/arena") && _wcsicmp(cmd,L"/arena cancel") &&
       _wcsicmp(cmd,L"/guild") && _wcsnicmp(cmd,L"/guild ",7))return 0;
    AcquireSRWLockExclusive(&lock);
    Guild43 b=lw.book;
    int op=-1;
    for(int i=0;i<9;i++)if(!_wcsicmp(cmd,lwCommands[i]))op=i;
    if(!_wcsicmp(cmd,L"/arena cancel"))op=3;
    if(!lwAvailable())lwSay(L"กิลด์ยังไม่พร้อม • ใช้ในโลก ThaiRPG ส่วนตัว");
    else if(op>=0 && op<=2)lwStart(op+1,GetTickCount64());
    else if(op==3){lwStop(GetTickCount64());lwSay(L"สิ้นสุดกิจกรรม");}
    else if(op==4 || op==5){
        if(b.bounty)lwSay(L"มีค่าหัวค้างอยู่");
        else{
            b.bounty=op-3;b.progress=0;
            if(lwSave(b))lwSay(op==4?L"รับค่าหัว • อีลิตหรือบอส 3 ตัว":L"รับค่าหัว • บอส 1 ตัว");
        }
    }else if(op>=6){
        unsigned stance=op==8?0:op-5,bit=stance?1u<<(stance-1):0;
        if(stance && !(b.unlocked&bit) && (b.honor<30 || b.stones<2))
            lwSay(L"ต้องเป็นวีรบุรุษและใช้หินวิญญาณ 2 ก้อนต่อสาย");
        else{
            if(stance && !(b.unlocked&bit)){b.unlocked|=bit;b.stones-=2;}
            b.stance=stance;
            if(lwSave(b))lwSay(lwPaths[stance]);
        }
    }else if(!_wcsicmp(cmd,L"/guild book") || !_wcsnicmp(cmd,L"/guild book ",12)){
        int page=wcslen(cmd)>12?_wtoi(cmd+12):1;
        if(page<1 || page>128)page=1;
        int n=0;
        for(unsigned i=0;i<LW_BOOK;i++)if(b.kills[i] && n++/4==page-1){
            wchar_t msg[80];swprintf(msg,80,L"มอนสเตอร์ #%u • ปราบ %u ตัว",i,b.kills[i]);lwSay(msg);
        }
        if(n<=(page-1)*4)lwSay(L"ยังไม่มีข้อมูลหน้านี้");
    }else{
        wchar_t msg[128];
        swprintf(msg,128,L"%ls • เกียรติยศ %u • หิน %u • ส่วนลด %u%% • %ls",lwRank(b.honor),b.honor,b.stones,lwDiscount(lwLocal()),lwPaths[b.stance]);
        lwSay(msg);lwSay(L"/arena • /guild portal, raid, cancel, elite, boss, book, monk, necro, off");
    }
    ReleaseSRWLockExclusive(&lock);return 1;
}
