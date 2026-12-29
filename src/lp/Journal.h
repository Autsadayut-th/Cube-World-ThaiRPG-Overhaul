#pragma once
static volatile LONG huntHud;
typedef struct JournalView Journal;

static void journalLoad(Journal *j){
    AcquireSRWLockShared(&miniLock);
    wcscpy(j->scope,miniWpScope);
    j->ready=miniVisible && j->scope[0];
    ReleaseSRWLockShared(&miniLock);
    for(int i=0;i<9;i++){
        wchar_t key[24];swprintf(key,24,L"Name%d",i+1);
        j->used[i]=wpEntry(file,j->scope,WP_SHOW,i+1,&j->x[i],&j->y[i]);
        memset(j->names[i],0,sizeof j->names[i]);
        if(j->used[i])GetPrivateProfileStructW(j->scope,key,j->names[i],sizeof j->names[i],file);
        j->names[i][24]=0;
    }
}
static int journalHit(const Panel *p,int x,int y){
    const Journal *j=&p->journal;
    if(x>=382 && x<760 && y>=20 && y<64 && (x-382)%63<60)return J_TAB+(x-382)/63;
    if(j->page==5 && x>=398 && x<746 && y>=94 && y<526 && (y-94)%48<40)return J_GUILD+(y-94)/48;
    if(j->page==4 && x>=16 && x<356 && y>=440 && y<482 && (x-16)%85<81)return J_CHAPTER+(x-16)/85;
    if(x>=16 && x<358 && y>=114 && (y-114)%48<44){
        int i=(y-114)/48;
        if((!j->page && i<9)||(j->page==1 && i<6 && i<(int)p->draft.npcQuestCount)||(j->page==4 && i<6))return J_ROW+i;
    }
    if(x<398 || x>=746)return 0;
    if(!j->page && y>=296 && y<536 && (y-296)%48<40)return J_SAVE+(y-296)/48;
    if(j->page==1 && y>=440 && y<480)return J_TRACK;
    if(j->page==2 && y>=392 && y<432)return J_HUD;
    if(j->page==2 && y>=440 && y<480)return J_RESET;
    return 0;
}
static int journalScope(Journal *j){
    AcquireSRWLockShared(&miniLock);
    int ok=miniVisible && j->scope[0] && !wcscmp(j->scope,miniWpScope);
    ReleaseSRWLockShared(&miniLock);
    return ok && !wpTravelBusy() && inWorld;
}
static void journalAction(Panel *p,int cmd){
    Journal *j=&p->journal;
    int prev=j->confirm,i=j->slot;
    j->confirm=0;j->note[0]=0;
    if(cmd>=J_CHAPTER && cmd<J_CHAPTER+4 && j->page==4){
        j->chapter=cmd-J_CHAPTER;j->contract=0;return;
    }
    if(j->page==5 && cmd>=J_GUILD && cmd<J_GUILD+9){
        lwChat(lwCommands[cmd-J_GUILD]);return;
    }
    if(cmd>=J_TAB && cmd<J_TAB+6){
        j->page=cmd-J_TAB;j->editing=0;
        if(!j->page)journalLoad(j);
        if(j->page==4){
            AcquireSRWLockExclusive(&lock);
            j->contractsReady=contractSync(&state);
            if(j->contractsReady)j->contracts=contractBook;
            ReleaseSRWLockExclusive(&lock);
        }
        return;
    }
    if(cmd>=J_ROW && cmd<J_ROW+9){
        if(!j->page)j->slot=cmd-J_ROW;
        else if(j->page==1)j->job=cmd-J_ROW;
        else if(j->page==4 && cmd<J_ROW+6)j->contract=cmd-J_ROW;
        j->editing=0;return;
    }
    if(cmd==J_TRACK && j->page==1){
        AcquireSRWLockExclusive(&lock);
        int ok=j->job<(int)state.npcQuestCount && state.player==p->draft.player &&
            state.npcQuestType[j->job]==p->draft.npcQuestType[j->job] && nqPromote(&state,j->job);
        ReleaseSRWLockExclusive(&lock);
        if(ok)j->job=0;
        wcscpy(j->note,ok?L"ติดตามงานนี้แล้ว":L"เลือกงานที่รับไว้ก่อน");return;
    }
    if(cmd==J_HUD && j->page==2){j->hud=!huntHud;InterlockedExchange(&huntHud,j->hud);return;}
    if(cmd==J_RESET && j->page==2){
        if(prev!=cmd){j->confirm=cmd;return;}
        huntCommand(L"/hunt reset");return;
    }
    if(j->page)return;
    if(cmd==J_CLEAR){miniClearWaypoint();return;}
    if(cmd<J_SAVE || cmd>J_DELETE)return;
    if(!journalScope(j)){wcscpy(j->note,L"เปิดมินิแมพแล้วเลือกแท็บหมุดอีกครั้ง");return;}
    if(!j->used[i] && cmd!=J_SAVE)return;
    if((cmd==J_DELETE || (cmd==J_SAVE && j->used[i])) && prev!=cmd){
        j->confirm=cmd;j->editing=0;return;
    }
    wchar_t key[24];swprintf(key,24,L"Name%d",i+1);
    if(cmd==J_NAME){
        if(!j->editing){wcscpy(j->edit,j->names[i]);j->editing=1;return;}
        if(!WritePrivateProfileStructW(j->scope,key,j->edit,sizeof j->edit,file)){
            wcscpy(j->note,L"บันทึกชื่อไม่ได้");return;
        }
        j->editing=0;journalLoad(j);wcscpy(j->note,L"บันทึกชื่อแล้ว");return;
    }
    j->editing=0;
    if(cmd==J_SHOW){miniSetWaypointTarget(j->x[i],j->y[i],j->names[i][0]?j->names[i]:L"หมุด");wcscpy(j->note,L"ชี้ทางบนมินิแมพแล้ว");return;}
    AcquireSRWLockShared(&miniLock);
    int x=mini.playerX,y=mini.playerY;
    ReleaseSRWLockShared(&miniLock);
    if(!wpEntry(file,j->scope,cmd==J_SAVE?WP_SAVE:WP_DELETE,i+1,&x,&y)){
        wcscpy(j->note,L"บันทึกการเปลี่ยนแปลงไม่ได้");return;
    }
    if(cmd==J_DELETE || !j->used[i])WritePrivateProfileStringW(j->scope,key,NULL,file);
    journalLoad(j);
    wcscpy(j->note,cmd==J_SAVE?L"เก็บพิกัดแล้ว":L"ลบช่องแล้ว");
}
static void journalChar(Panel *p,wchar_t ch){
    Journal *j=&p->journal;
    size_t n=wcslen(j->edit);
    if(ch==13)journalAction(p,J_NAME);
    else if(ch==8 && n)j->edit[n-1]=0;
    else if(ch>=32 && n<24 && !(ch>=0xd800 && ch<=0xdfff)){j->edit[n]=ch;j->edit[n+1]=0;}
}

static void journalBar(HDC d,int x,int y,int w,unsigned have,unsigned goal,COLORREF color){
    box(d,x,y,w,8,RGB(46,63,85));
    if(goal)box(d,x,y,(int)(min(have,goal)*w/goal),8,color);
}
static void renderJournal(HDC d,const Panel *p){
    const Journal *j=&p->journal;
    static const wchar_t *tabs[]={L"หมุด",L"เควสต์",L"รอบล่า",L"เซ็ต",L"สัญญา",L"กิลด์"};
    static const wchar_t *titles[]={L"หมุดประจำโลก",L"สมุดเควสต์ NPC",L"สรุปรอบล่า",L"ความคืบหน้าเซ็ต",L"กระดานสัญญาล่า",L"กิลด์นักผจญภัย"};
    static const int icons[]={IC_AGILITY,IC_CROWN,IC_SWORD,IC_SHIELD,IC_CRIT,IC_CROWN};
    wchar_t b[160];int page=j->page;
    box(d,0,0,W,H,VOID_BG);
    alphaFrame(d,0,0,370,H,EDGE,CW_GLASS);
    alphaFrame(d,378,0,386,H,EDGE,CW_GLASS);
    drawPanelHeader(d,368,icons[page],RGB(46,156,178),RGB(22,66,98),titles[page],L"บันทึกการเดินทาง",NULL,0,NULL,0);
    drawTopTabs(d,p,PANEL_JOURNAL);
    SelectObject(d,getFont(FONT_SMALL));
    for(int k=0;k<6;k++)alphaBtn(d,382+k*63,20,60,44,tabs[k],p->hover==J_TAB+k,page==k,0,0);
    if(page<=1){
        int sel=page?j->job:j->slot;
        int count=page?(int)min(6u,p->draft.npcQuestCount):9;
        for(int i=0;i<count;i++){
            int y=114+i*48;
            insetTray(d,16,y,342,44,p->hover==J_ROW+i?GOLD:sel==i?MINT:EDGE);
            const wchar_t *name=page?p->draft.npcQuestTitle[i]:!j->used[i]?L"ว่าง":j->names[i][0]?j->names[i]:L"หมุด";
            swprintf(b,160,L"%d   %ls%ls",i+1,page && !i?L"★ ":L"",name);
            label(d,26,y+6,322,31,b,sel==i?MINT:WHITE,DT_LEFT|DT_END_ELLIPSIS);
        }
        if(!count)label(d,22,144,320,30,L"คุยกับชาวบ้านแล้วกด Y เพื่อรับงาน",MUTE,DT_CENTER);
        if(!page){
            int used=j->used[sel];
            swprintf(b,160,L"ช่อง %d • %ls",sel+1,j->editing?L"พิมพ์ชื่อแล้วกด Enter":used?L"บันทึกแล้ว":L"ยังว่าง");
            label(d,398,108,348,30,b,GOLD,DT_LEFT);
            if(j->editing)swprintf(b,160,L"%ls_",j->edit);
            else if(used)swprintf(b,160,L"X %d    Y %d",j->x[sel],j->y[sel]);
            else wcscpy(b,L"เลือกเก็บตำแหน่งที่ยืนอยู่");
            insetTray(d,398,152,348,54,EDGE);
            label(d,408,163,328,32,b,WHITE,DT_LEFT|DT_END_ELLIPSIS);
            label(d,398,226,348,28,j->ready?L"หมุดใช้ชี้ทางบนแผนที่":L"เปิดมินิแมพด้วย F10 ก่อนบันทึก",CYAN,DT_LEFT);
            const wchar_t *actions[]={used?L"บันทึกทับช่องนี้":L"เก็บตำแหน่งปัจจุบัน",L"ชี้ทางไปจุดนี้",j->editing?L"บันทึกชื่อ":L"ตั้งชื่อ",L"ลบช่องนี้",L"ล้างหมุดบนจอ"};
            for(int k=0;k<5;k++){
                int c=J_SAVE+k;
                alphaBtn(d,398,296+48*k,348,40,j->confirm==c?L"คลิกซ้ำเพื่อยืนยัน":actions[k],p->hover==c,j->confirm==c,k==1,!used && k>0 && k<4);
            }
        }else if(sel<count){
            unsigned type=p->draft.npcQuestType[sel];
            label(d,398,120,348,32,p->draft.npcQuestTitle[sel],GOLD,DT_LEFT|DT_END_ELLIPSIS);
            const wchar_t *goal=type==NQ_CASTLE?castleGoal(p->draft.castle):villageJob(type)?jobLine(type):type==NQ_WILD?L"ค้นหารอยเท้าสัตว์พิเศษให้ครบ":L"ดูจุดหมายบนแผนที่โลก [M]";
            RECT area={398,175,746,263};SetTextColor(d,WHITE);DrawTextW(d,goal,-1,&area,DT_WORDBREAK|DT_NOPREFIX);
            if(villageJob(type))journalBar(d,398,276,348,p->draft.jobProgress,jobGoal(type),MINT);
            if(type==NQ_WILD)journalBar(d,398,276,348,wildCount(p->draft.wildQuest),6,MINT);
            swprintf(b,160,L"ประมาณ %u EXP   •   %u ทอง",nqRewardExp(&p->draft,type),nqRewardGold(&p->draft,type));
            label(d,398,320,348,28,b,CYAN,DT_LEFT);
            alphaBtn(d,398,440,348,40,sel?L"ติดตามงานนี้":L"กำลังติดตาม",p->hover==J_TRACK,!sel,0,0);
        }
    }else if(page==2){
        const HuntSession *h=&j->hunt;
        const wchar_t *keys[]={L"กำจัดทั้งหมด",L"Elite ขึ้นไป",L"บอส",L"สัตว์เลี้ยงกำจัด",L"เสียชีวิต"};
        unsigned values[]={h->kills,h->elite,h->boss,h->pet,h->deaths};
        for(int i=0;i<5;i++){
            int y=118+i*82;
            insetTray(d,16,y,340,68,EDGE);
            label(d,30,y+17,212,32,keys[i],WHITE,DT_LEFT);
            swprintf(b,160,L"%u",values[i]);label(d,242,y+17,98,32,b,i==4?CORAL:MINT,DT_RIGHT);
        }
        SelectObject(d,getFont(FONT_TITLE));
        swprintf(b,160,L"%02llu:%02llu:%02llu",j->seconds/3600,j->seconds/60%60,j->seconds%60);
        label(d,398,130,348,42,b,WHITE,DT_CENTER);
        swprintf(b,160,L"%llu EXP",h->exp);label(d,398,198,348,44,b,GOLD,DT_CENTER);
        swprintf(b,160,L"%.1f EXP / นาที",huntRate(h,j->seconds*1000));
        label(d,398,256,348,40,b,MINT,DT_CENTER);
        SelectObject(d,getFont(FONT_SMALL));
        alphaBtn(d,398,392,348,40,j->hud?L"ซ่อนสรุปบน HUD":L"แสดงสรุปบน HUD",p->hover==J_HUD,j->hud,0,0);
        alphaBtn(d,398,440,348,40,j->confirm==J_RESET?L"คลิกซ้ำเพื่อเริ่มรอบใหม่":L"เริ่มรอบล่าใหม่",p->hover==J_RESET,0,0,0);
    }else if(page==5){
        const GuildView *v=&j->guild;
        Trial43 t=v->trial;
        static const wchar_t *actions[]={L"เปิดอารีนา • 3 เวฟ",L"ปิดประตูปีศาจ",L"ป้องกันเมืองจากโจร",L"ยกเลิกกิจกรรม",
            L"ค่าหัว • อีลิตขึ้นไป 3 ตัว",L"ค่าหัว • บอส 1 ตัว",L"นักพรตหมัดวายุ",L"เนโครแมนเซอร์",L"ปิดสายปลุกพลัง"};
        for(int i=0;i<9;i++){
            int selected=i<3?t.kind==i+1:i==3?0:i<6?v->bounty==i-3:v->stance==(i==8?0:i-5);
            int cost=(i==6 || i==7) && !(v->unlocked&(1u<<(i-6)));
            swprintf(b,160,L"%ls%ls",actions[i],cost?L" • ใช้หิน 2":L"");
            alphaBtn(d,398,94+i*48,348,40,b,p->hover==J_GUILD+i,selected,0,0);
        }
        swprintf(b,160,L"%ls   •   เกียรติยศ %u   •   หิน %u",lwRank(v->honor),v->honor,v->stones);
        label(d,20,106,330,30,v->ready?b:L"กิลด์ยังไม่พร้อม",GOLD,DT_LEFT);
        journalBar(d,20,141,326,min(100u,v->honor),100,CYAN);
        swprintf(b,160,L"ชื่อเสียง %u   •   ลดราคาซื้อ %u%%",v->rep,lwDiscount(v->rep));
        label(d,20,164,330,28,v->nearTown?b:L"นอกเขตหมู่บ้าน",WHITE,DT_LEFT);
        swprintf(b,160,L"สายปลุกพลัง • %ls",lwPaths[v->stance]);
        label(d,20,198,330,28,b,CYAN,DT_LEFT);
        if(t.kind && !t.end)swprintf(b,160,L"%ls • เตรียมเวฟ %d",lwNames[t.kind],t.wave);
        else if(t.kind)swprintf(b,160,L"%ls   เวฟ %d   •   %u:%02u",lwNames[t.kind],t.wave,v->seconds/60,v->seconds%60);
        else wcscpy(b,L"ยังไม่มีกิจกรรม");
        label(d,20,246,330,28,b,GOLD,DT_LEFT);
        if(t.kind && !t.end)wcscpy(b,L"ปิดเมนูเพื่อเริ่ม • ยังไม่จับเวลา");
        else if(t.kind)swprintf(b,160,L"%ls %d/%d • เขต 256 บล็อก",lwTarget(t),t.count,lwGoal(t));
        else wcscpy(b,L"เลือกกิจกรรมทางขวา");
        label(d,20,278,330,28,b,WHITE,DT_LEFT);
        if(v->bounty)swprintf(b,160,L"ค่าหัว • %ls %u/%u",v->bounty==1?L"อีลิต+":L"บอส",v->progress,v->bounty==1?3:1);
        else wcscpy(b,L"ยังไม่ได้รับค่าหัว");
        label(d,20,310,330,28,b,CYAN,DT_LEFT);
        swprintf(b,160,L"สารานุกรม • %u สายพันธุ์",v->species);
        label(d,20,362,330,28,b,GOLD,DT_LEFT);
        for(int i=0;i<4 && i<v->species;i++){
            swprintf(b,160,L"มอนสเตอร์ #%u   •   ปราบ %u ตัว",v->ids[i],v->kills[i]);
            label(d,20,393+i*29,330,28,b,WHITE,DT_LEFT);
        }
        label(d,20,517,330,26,L"/guild book ตามด้วยเลขหน้า",MUTE,DT_LEFT);
        label(d,398,532,348,26,L"วีรบุรุษ 30 • ตำนาน 100 เกียรติยศ",CYAN,DT_CENTER);
    }else if(page==4){
        static const wchar_t *groups[]={L"หมู่บ้าน",L"คู่หู",L"ชายแดน",L"ตำนาน"};
        unsigned complete=0;
        for(unsigned i=0;i<CONTRACT_COUNT;i++)complete+=j->contracts.done[i]>=contracts[i].count;
        for(int i=0;i<6;i++){
            int n=j->chapter*6+i,y=114+i*48;
            unsigned progress=j->contracts.done[n]&~CT_PENDING;
            int done=progress>=contracts[n].count;
            insetTray(d,16,y,342,44,p->hover==J_ROW+i?GOLD:i==j->contract?MINT:EDGE);
            label(d,26,y+6,229,31,contracts[n].title,done?MINT:WHITE,DT_LEFT|DT_END_ELLIPSIS);
            swprintf(b,160,L"%u / %u",progress,contracts[n].count);
            label(d,258,y+6,88,31,b,done?MINT:CYAN,DT_RIGHT);
        }
        for(int k=0;k<4;k++)alphaBtn(d,16+k*85,440,81,42,groups[k],p->hover==J_CHAPTER+k,j->chapter==k,0,0);
        swprintf(b,160,L"สำเร็จ %u / %u สัญญา",complete,(unsigned)CONTRACT_COUNT);
        label(d,18,496,330,30,b,MINT,DT_CENTER);
        int n=j->chapter*6+j->contract;
        const HuntContract *c=contracts+n;
        unsigned done=j->contracts.done[n]&~CT_PENDING;
        int pending=j->contracts.done[n]&CT_PENDING;
        SelectObject(d,getFont(FONT_TITLE));
        label(d,398,114,348,38,c->title,GOLD,DT_LEFT);
        SelectObject(d,getFont(FONT_SMALL));
        RECT desc={398,177,746,250};SetTextColor(d,WHITE);DrawTextW(d,c->goal,-1,&desc,DT_WORDBREAK);
        if(c->ring)swprintf(b,160,L"โซน Ring %u ขึ้นไป • ปัจจุบัน %u",c->ring,p->draft.zoneRing);
        else wcscpy(b,L"ทำได้ทุกโซน");
        label(d,398,245,348,30,b,CYAN,DT_LEFT);
        journalBar(d,398,294,348,done,c->count,MINT);
        swprintf(b,160,L"%ls %u ทอง",pending?L"รอรับ":done>=c->count?L"รับแล้ว":L"รางวัล",c->gold);
        label(d,398,324,348,34,b,GOLD,DT_LEFT);
        label(d,398,410,348,28,pending?L"ใช้ทองแล้วล่าอีกครั้งเพื่อรับรางวัล":j->contractsReady?L"นับทุกสัญญาพร้อมกันโดยไม่ต้องกดรับ":L"อ่านข้อมูลไม่ได้ • ตรวจไฟล์ INI",CYAN,DT_LEFT);
        label(d,398,445,348,28,L"รับรางวัลอัตโนมัติครั้งเดียวต่อโลกและตัวละคร",MUTE,DT_LEFT);
    }else{
        const SetBonusSummary *s=&p->draft.setBonus;
        for(unsigned i=1;i<=6;i++){
            int y=112+68*(i-1);
            swprintf(b,160,L"%lsขึ้นไป   %u ชิ้น",rarityNames[i],s->rarPieces[i]);
            label(d,22,y,320,28,b,i==s->rarTier?GOLD:WHITE,DT_LEFT);
            journalBar(d,22,y+36,324,s->rarPieces[i],8,rarityColors[i]);
            for(int n=4;n<=6;n+=2)box(d,22+324*n/8,y+34,2,12,WHITE);
        }
        label(d,22,535,320,28,L"ขั้น 4 / 6 / 8 ชิ้น • สีทองคือเซ็ตที่ใช้",CYAN,DT_LEFT);
        for(unsigned i=1;i<=5;i++){
            int y=98+68*(i-1);
            swprintf(b,160,L"%ls   %u ชิ้น",p3MaterialGroupName(i),s->matPieces[i]);
            label(d,398,y,348,28,b,i==s->matGroup?GOLD:WHITE,DT_LEFT);
            journalBar(d,398,y+36,344,s->matPieces[i],4,MINT);box(d,570,y+34,2,12,WHITE);
        }
        label(d,398,437,348,24,L"โบนัสวัสดุ 2 / 4 ชิ้น",CYAN,DT_LEFT);
        swprintf(b,160,L"ตีบวก +%u   •   ขั้น +5 / +8 / +10",s->temperRank);
        label(d,398,491,348,30,b,GOLD,DT_LEFT);
        journalBar(d,398,530,344,s->temperRank,10,GOLD);
    }
    label(d,398,559,348,28,j->note,CYAN,DT_CENTER|DT_END_ELLIPSIS);
    label(d,18,565,330,30,L"Esc   ปิดบันทึก",MUTE,DT_CENTER);
}
