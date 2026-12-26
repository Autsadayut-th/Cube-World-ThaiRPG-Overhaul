// ThaiRPG NPC map-quests: talk to villagers, accept, complete for primary EXP.
#pragma once

enum {
    NQ_NONE   = 0,
    NQ_MAP    = 1,
    NQ_WITCH  = 2,
    NQ_PORTAL = 3,
    NQ_GNOME  = 4,
    NQ_GATHER = 5,
    NQ_HUNT   = 6,
    NQ_BOSS   = 7,
    NQ_WILD   = 8,
    NQ_WATCH=9, NQ_SMITH=10, NQ_WARDEN=11,
    NQ_CASTLE = 12,
    NQ_MAX    = 6
};

static volatile LONG g_nqSoundNew, g_nqSoundDone;
static wchar_t g_nqLastSpeech[256];
static ULONGLONG g_nqLastCompleteMs;
static unsigned g_nqLastCompleteType;

static int nqContains(const wchar_t *hay, const wchar_t *needle){
    return (hay && needle && wcsstr(hay, needle)) ? 1 : 0;
}

static int villageJob(unsigned t){return t>=NQ_WATCH && t<=NQ_WARDEN;}
static unsigned jobGoal(unsigned t){return t==NQ_WATCH?5u:1u;}
static const wchar_t *jobLine(unsigned t){
    switch(t){
        case NQ_WATCH:return L"พอฟ้ามืด ไม่มีใครกล้าเดินกลับบ้าน ช่วยกำจัดศัตรูตอนกลางคืน 5 ตัวที";
        case NQ_SMITH:return L"ข้าอยากรู้ว่าเตายังร้อนพอไหม ลองตีบวกอุปกรณ์ให้สำเร็จ 1 ครั้งที่ช่าง";
        default:return L"กองคาราวานยังไม่กล้าออกเดินทาง ช่วยปราบบอสหรือมินิบอส 1 ตัว";
    }
}
static const wchar_t *nqTitleFor(unsigned type){
    switch(type){
        case NQ_CASTLE:return L"คำสาปปราสาทร้าง";
        case NQ_WATCH: return L"ยามสุดท้ายก่อนรุ่งสาง";
        case NQ_SMITH: return L"ประกายแรกจากเตาหลอม";
        case NQ_WARDEN: return L"เปิดทางให้คาราวาน";
        case NQ_WILD:   return L"รอยเท้าทั้งหก";
        case NQ_WITCH:  return L"ปราบแม่มด";
        case NQ_PORTAL: return L"ทำลายประตูมิติปีศาจ";
        case NQ_GNOME:  return L"ช่วยโนมเสบียง";
        case NQ_GATHER: return L"รวบรวมของให้ชาวบ้าน";
        case NQ_HUNT:   return L"ปราบมอนที่ถูกพบเห็น";
        case NQ_BOSS:   return L"ปราบบอสตามเบาะแส";
        default:        return L"ภารกิจแผนที่";
    }
}

static unsigned nqExpPct(unsigned type){
    switch(type){
        case NQ_CASTLE:return 125;
        case NQ_WATCH:return 65;
        case NQ_SMITH:return 40;
        case NQ_WARDEN:return 95;
        case NQ_WILD:   return 100;
        case NQ_GATHER: return 45;
        case NQ_GNOME:  return 60;
        case NQ_HUNT:   return 60;
        case NQ_MAP:    return 60;
        case NQ_WITCH:  return 75;
        case NQ_PORTAL: return 75;
        case NQ_BOSS:   return 90;
        default:        return 60;
    }
}

static unsigned nqClassifySpeech(const wchar_t *text){
    if(!text || !text[0]) return NQ_NONE;
    if(nqContains(text, L"แม่มด") || nqContains(text, L"witch") || nqContains(text, L"Witch"))
        return NQ_WITCH;
    if(nqContains(text, L"ประตูมิติ") || nqContains(text, L"ประตูอสูร") ||
       nqContains(text, L"demon portal") || nqContains(text, L"Demon portal"))
        return NQ_PORTAL;
    if(nqContains(text, L"โนมเสบียง") || nqContains(text, L"supplier gnome") || nqContains(text, L"Supplier gnome"))
        return NQ_GNOME;
    if(nqContains(text, L"gather some") || nqContains(text, L"help me gather") ||
       nqContains(text, L"please gather") ||
       ((nqContains(text, L"รวบรวม") || nqContains(text, L"ช่วยเก็บ") || nqContains(text, L"ช่วยหา")) &&
        (nqContains(text, L"ช่วย") || nqContains(text, L"ได้โปรด") || nqContains(text, L"ควร") ||
         nqContains(text, L"มาสัก") || nqContains(text, L"สักหน่อย"))))
        return NQ_GATHER;
    if(nqContains(text, L"บอส") || nqContains(text, L"boss") || nqContains(text, L"Boss"))
        return NQ_BOSS;
    if(nqContains(text, L"ถูกพบเห็น") || nqContains(text, L"was sighted") || nqContains(text, L"was seen"))
        return NQ_HUNT;
    if(nqContains(text, L"ทำเครื่องหมายตำแหน่ง") || nqContains(text, L"marked the location") ||
       nqContains(text, L"on your map") ||
       (nqContains(text, L"บนแผนที่") && nqContains(text, L"เครื่องหมาย")))
        return NQ_MAP;
    return NQ_NONE;
}

static unsigned nqClassifyComplete(const wchar_t *text){
    if(!text || !text[0]) return NQ_NONE;
    if((nqContains(text, L"เอาชนะ") || nqContains(text, L"ปราบ") || nqContains(text, L"defeated")) &&
       (nqContains(text, L"แม่มด") || nqContains(text, L"witch")))
        return NQ_WITCH;
    if((nqContains(text, L"ทำลาย") || nqContains(text, L"ปิด") || nqContains(text, L"โค่น") ||
        nqContains(text, L"destroyed") || nqContains(text, L"closed")) &&
       (nqContains(text, L"ประตูมิติ") || nqContains(text, L"ประตูอสูร") || nqContains(text, L"demon portal")))
        return NQ_PORTAL;
    if((nqContains(text, L"ช่วย") || nqContains(text, L"ช่วยชีวิต") || nqContains(text, L"ปลดปล่อย") ||
        nqContains(text, L"rescued") || nqContains(text, L"freed") || nqContains(text, L"helped")) &&
       (nqContains(text, L"โนมเสบียง") || nqContains(text, L"supplier gnome")))
        return NQ_GNOME;
    if(nqContains(text, L"คุณรวบรวม") || nqContains(text, L"gathered enough") ||
       ((nqContains(text, L"รวบรวม") || nqContains(text, L"gathered")) &&
        (nqContains(text, L"มาพอแล้ว") || nqContains(text, L"มาครบแล้ว") || nqContains(text, L"แล้ว"))))
        return NQ_GATHER;
    if(nqContains(text, L"คุณเอาชนะ") || nqContains(text, L"คุณกำจัด") || nqContains(text, L"You defeated"))
        return NQ_HUNT;
    return NQ_NONE;
}

static void nqIniKey(wchar_t *out, size_t cap){
    wchar_t wid[64];
    MultiByteToWideChar(CP_UTF8, 0, g_activeWorldId[0] ? g_activeWorldId : "world_default", -1, wid, 64);
    swprintf(out, cap, L"npcq_%ls", wid);
}

static volatile LONG64 wildMovie;
static volatile LONG castleScene;
static void playStory(int chapter){
    InterlockedExchange(&castleScene,chapter);
    InterlockedExchange64(&wildMovie,(LONG64)GetTickCount64());
}
static const wchar_t *castleGoal(unsigned stage){
    if(!stage)return L"รับงานจากชาวบ้านด้วย Y • กด N เพื่อขอผ่าน";
    if(stage<=3)return L"กำจัดศัตรูตอนกลางคืน เก็บเศษระฆัง 3 ชิ้น";
    if(stage==4)return L"เปิดโรงตีเหล็ก [U] ใกล้ช่างเพื่อหลอมระฆัง";
    if(stage==5)return L"ปราบบอสหรือมินิบอสที่ถูกคำสาป 1 ตัว";
    if(stage==6)return L"กลับไปคุยกับชาวบ้านเพื่อคืนระฆัง";
    return L"คำสาปถูกถอนแล้ว";
}
static int nqFindSlot(const State *s,unsigned type);
static unsigned activeJob(const State *s){
    for(unsigned t=NQ_WATCH;t<=NQ_WARDEN;t++)if(nqFindSlot(s,t)>=0)return t;
    return 0;
}
static unsigned wildCount(unsigned mask){
    unsigned n=0;for(int j=0;j<6;j++)n+=(mask>>j)&1u;return n;
}
static int wildSave(State *s,unsigned value){
    wchar_t key[96];nqIniKey(key,80);wcscat(key,L"_tracks");
    if(!storeCount(s,key,value))return 0;
    s->wildQuest=value;return 1;
}
static void saveNpcQuests(const State *s){
    if(!s || !s->key[0]) return;
    wchar_t key[80], buf[256];
    nqIniKey(key, 80);
    int n = swprintf(buf, 256, L"%u,%u,%u", s->npcQuestCount, s->npcQuestsDone, s->npcOfferPending ? s->npcOfferType : 0);
    for(unsigned i = 0; i < s->npcQuestCount && i < NQ_MAX && n > 0 && n < 240; i++)
        n += swprintf(buf + n, 256 - n, L",%u,%u", s->npcQuestType[i], s->npcQuestStatus[i]);
    if(n>0 && n<220)swprintf(buf+n,256-n,L";%u,%u,%u,%u,%u",s->jobProgress,s->jobDone,s->jobNext,s->castle,s->castleLater);
    WritePrivateProfileStringW(s->key, key, buf, file);
}

static void loadNpcQuests(State *s){
    if(!s) return;
    s->jobProgress=s->jobDone=s->jobNext=0;
    s->castle=s->castleLater=0;
    s->wildQuest=0;
    InterlockedExchange64(&wildMovie,0);
    g_nqLastSpeech[0]=0;
    s->npcOfferType = 0;
    s->npcOfferPending = 0;
    s->npcQuestCount = 0;
    s->npcQuestsDone = 0;
    s->npcOfferTitle[0] = 0;
    memset(s->npcQuestType, 0, sizeof s->npcQuestType);
    memset(s->npcQuestStatus, 0, sizeof s->npcQuestStatus);
    memset(s->npcQuestTitle, 0, sizeof s->npcQuestTitle);
    strncpy(s->npcWorldId, g_activeWorldId[0] ? g_activeWorldId : "world_default", 63);
    s->npcWorldId[63] = 0;
    if(!s->key[0]) return;
    wchar_t key[80], buf[256] = {0};
    nqIniKey(key, 80);
    wchar_t trackKey[96];swprintf(trackKey,96,L"%ls_tracks",key);
    s->wildQuest=GetPrivateProfileIntW(s->key,trackKey,0,file)&127u;
    GetPrivateProfileStringW(s->key, key, L"", buf, 256, file);
    wchar_t *tail=wcschr(buf,L';');
    if(tail){
        *tail++=0;
        swscanf(tail,L"%u,%u,%u,%u,%u",&s->jobProgress,&s->jobDone,&s->jobNext,&s->castle,&s->castleLater);
        if(s->castle>7)s->castle=0;
        s->jobDone&=7u;s->jobNext%=4u;
    }
    unsigned count = 0, done = 0, offer = 0;
    int got = swscanf(buf, L"%u,%u,%u", &count, &done, &offer);
    if(got < 2) return;
    s->npcQuestsDone = done;
    if(offer && !(offer==NQ_CASTLE && s->castle) && !(offer==NQ_WILD && (s->wildQuest&64))){
        s->npcOfferPending = 1;
        s->npcOfferType = offer;
        wcsncpy(s->npcOfferTitle, nqTitleFor(offer), 47);
        s->npcOfferTitle[47] = 0;
    }
    if(count > NQ_MAX) count = NQ_MAX;
    const wchar_t *p = buf;
    int commas = 0;
    while(*p && commas < 3){ if(*p == L',') commas++; p++; }
    for(unsigned i = 0; i < count && *p; i++){
        unsigned type = 0, status = 0;
        if(swscanf(p, L"%u,%u", &type, &status) < 2) break;
        if(type && status == 1 && !(type==NQ_CASTLE && s->castle==7) && !(type==NQ_WILD && (s->wildQuest&64))){
            unsigned slot = s->npcQuestCount++;
            s->npcQuestType[slot] = type;
            s->npcQuestStatus[slot] = 1;
            wcsncpy(s->npcQuestTitle[slot], nqTitleFor(type), 47);
            s->npcQuestTitle[slot][47] = 0;
        }
        commas = 0;
        while(*p && commas < 2){ if(*p == L',') commas++; p++; }
    }
}

static int nqHasActive(const State *s){
    return s && s->npcQuestCount > 0;
}

static const wchar_t *nqActiveTitle(const State *s){
    if(!s || !s->npcQuestCount) return L"";
    return s->npcQuestTitle[0][0] ? s->npcQuestTitle[0] : nqTitleFor(s->npcQuestType[0]);
}

static void nqOffer(State *s, unsigned type){
    if(!s || !type || retouch) return;
    if(s->npcOfferPending && s->npcOfferType == type) return;
    if(type==NQ_WILD && (s->npcOfferPending || (s->wildQuest&64) || nqFindSlot(s,type)>=0))return;
    s->npcOfferPending = 1;
    s->npcOfferType = type;
    wcsncpy(s->npcOfferTitle, nqTitleFor(type), 47);
    s->npcOfferTitle[47] = 0;
    saveNpcQuests(s);
    wchar_t msg[180];
    swprintf(msg, 180, L"[ThaiRPG] ชาวบ้านมีเควส: %ls  • กด [Y] รับเควส หรือ [N] ไว้ทีหลัง", s->npcOfferTitle);
    queueChat(msg, 1.0f, 0.88f, 0.32f);
    report("npc quest offer", type);
}

static int nqAccept(State *s){
    if(!s || !s->npcOfferPending || !s->npcOfferType) return 0;
    if(s->npcQuestCount >= NQ_MAX){
        queueChat(L"[ThaiRPG] รับเควสไว้ครบแล้ว ทำอันที่มีอยู่ให้เสร็จก่อน", 1.0f, 0.55f, 0.35f);
        return 0;
    }
    if(s->npcOfferType==NQ_WILD && (nqFindSlot(s,NQ_WILD)>=0 || (s->wildQuest&64)))return 0;
    if(s->npcOfferType==NQ_CASTLE){
        if(s->castle || nqFindSlot(s,NQ_CASTLE)>=0)return 0;
        s->castle=1;s->castleLater=0;
    }
    if(villageJob(s->npcOfferType)){
        if(activeJob(s) || (s->jobDone & (1u<<(s->npcOfferType-NQ_WATCH))))return 0;
        s->jobProgress=0;
    }
    if(s->npcOfferType>=NQ_WILD && s->npcOfferType<NQ_CASTLE)s->jobNext=(s->npcOfferType-NQ_WILD+1)%4;
    unsigned slot = s->npcQuestCount++;
    s->npcQuestType[slot] = s->npcOfferType;
    s->npcQuestStatus[slot] = 1;
    wcsncpy(s->npcQuestTitle[slot], s->npcOfferTitle[0] ? s->npcOfferTitle : nqTitleFor(s->npcOfferType), 47);
    s->npcQuestTitle[slot][47] = 0;
    s->npcOfferPending = 0;
    s->npcOfferType = 0;
    s->npcOfferTitle[0] = 0;
    saveNpcQuests(s);
    wchar_t msg[180];
    swprintf(msg, 180, L"[ThaiRPG] รับเควสแล้ว: %ls  • เปิดแผนที่ [M] แล้วไปทำให้สำเร็จ", s->npcQuestTitle[slot]);
    if(villageJob(s->npcQuestType[slot]))
        swprintf(msg,180,L"[รับงานแล้ว] %ls • ทำครบแล้วคุยกับชาวบ้าน",jobLine(s->npcQuestType[slot]));
    if(s->npcQuestType[slot]==NQ_CASTLE){
        playStory(1);
        swprintf(msg,180,L"[คำสาปปราสาทร้าง] %ls",castleGoal(1));
    }
    if(s->npcQuestType[slot]==NQ_WILD){
        playStory(0);
        wcscpy(msg,L"[ชาวบ้าน] ช่วยจดรอยเท้าสัตว์พิเศษทั้งหกให้ข้าที • เข้าใกล้ 25 บล็อก • ใช้ /wild");
    }
    queueChat(msg, 0.45f, 0.92f, 1.0f);
    queueSound(SFX_QUEST_COMPLETE);
    report("npc quest accepted", s->npcQuestType[slot]);
    return 1;
}

static void nqDecline(State *s){
    if(!s || !s->npcOfferPending) return;
    if(s->npcOfferType==NQ_CASTLE)s->castleLater=1;
    if(s->npcOfferType>=NQ_WILD && s->npcOfferType<NQ_CASTLE)s->jobNext=(s->npcOfferType-NQ_WILD+1)%4;
    s->npcOfferPending = 0;
    s->npcOfferType = 0;
    s->npcOfferTitle[0] = 0;
    saveNpcQuests(s);
    queueChat(L"[ThaiRPG] ยังไม่รับเควสนี้ คุยกับชาวบ้านอีกครั้งได้", 0.75f, 0.82f, 0.90f);
}

static int nqFindSlot(const State *s, unsigned type){
    if(!s || !type) return -1;
    for(unsigned i = 0; i < s->npcQuestCount; i++)
        if(s->npcQuestType[i] == type && s->npcQuestStatus[i] == 1) return (int)i;
    return -1;
}

static unsigned nqRewardExp(const State *s, unsigned type){
    unsigned level = (s && s->level) ? s->level : 1;
    unsigned exp = needed(level) * nqExpPct(type) / 100u;
    unsigned ring = s ? s->zoneRing : 0;
    if(ring) exp = exp * (100u + ring * 10u) / 100u;
    if(exp < 40) exp = 40;
    return exp;
}

static int nqComplete(State *s, BYTE *p, unsigned type){
    if(!s || !p) return 0;
    ULONGLONG now = GetTickCount64();
    if(now - g_nqLastCompleteMs < 1200 && (!type || type == g_nqLastCompleteType)) return 0;
    int slot = nqFindSlot(s, type);
    if(slot < 0) return 0;
    if(type==NQ_CASTLE){
        if(s->castle!=6)return 0;
        s->castle=7;playStory(3);
    }
    if(type==NQ_WILD && (s->wildQuest!=63 || !wildSave(s,127)))return 0;
    if(villageJob(type)){
        unsigned bit=1u<<(type-NQ_WATCH);
        if(s->jobProgress<jobGoal(type) || (s->jobDone&bit))return 0;
        s->jobDone|=bit;s->jobProgress=0;
    }
    unsigned doneType = s->npcQuestType[slot];
    unsigned rewardExp = nqRewardExp(s, doneType);
    unsigned rewardGold = (type==NQ_CASTLE?500u:40u) + s->level * 4u + s->zoneRing * 15u;
    addPlayerGold(p, rewardGold);
    awardKillFull(s, rewardExp, 1, doneType == NQ_BOSS || doneType == NQ_WITCH, 0);
    for(unsigned i = (unsigned)slot; i + 1 < s->npcQuestCount; i++){
        s->npcQuestType[i] = s->npcQuestType[i + 1];
        s->npcQuestStatus[i] = s->npcQuestStatus[i + 1];
        wcsncpy(s->npcQuestTitle[i], s->npcQuestTitle[i + 1], 47);
        s->npcQuestTitle[i][47] = 0;
    }
    if(s->npcQuestCount) s->npcQuestCount--;
    s->npcQuestsDone++;
    s->questBanner = 1;
    s->questUntil = now + 2800;
    saveNpcQuests(s);
    g_nqLastCompleteMs = now;
    g_nqLastCompleteType = doneType;
    wchar_t msg[180];
    swprintf(msg, 180, L"[ThaiRPG] เควสสำเร็จ: %ls! (+%u EXP, +%u ทอง)", nqTitleFor(doneType), rewardExp, rewardGold);
    queueChat(msg, 0.45f, 0.92f, 1.0f);
    queueSound(SFX_QUEST_COMPLETE);
    report("npc quest completed", doneType);
    return 1;
}

static int nqReadWStr(const BYTE *ws, wchar_t *out, size_t cap){
    if(!ws || !out || cap < 2) return 0;
    size_t size = *(const size_t*)(ws + 16);
    size_t res = *(const size_t*)(ws + 24);
    const wchar_t *src = (res >= 8) ? *(const wchar_t* const*)ws : (const wchar_t*)ws;
    if(!src || size == 0 || size >= cap || size > 240) return 0;
    wmemcpy(out, src, size);
    out[size] = 0;
    return (int)size;
}

static int nqReadSpeechText(BYTE *game, wchar_t *out, size_t cap){
    if(!game || !out || cap < 2) return 0;
    out[0] = 0;
    __try {
        BYTE *node = *(BYTE**)(game + 0x118 + 0x318);
        if(!nodeVisible(node)) return 0;
        BYTE *speech = *(BYTE**)(game + 0x118 + 0x300);
        if(!speech) return 0;
        BYTE *first = *(BYTE**)(speech + 0x1E8);
        BYTE *last = *(BYTE**)(speech + 0x1F0);
        if(!first || !last || last <= first) return 0;
        size_t bytes = (size_t)(last - first);
        if(bytes % 0x1B0) return 0;
        int count = (int)(bytes / 0x1B0);
        if(count <= 0 || count > 32) return 0;
        int idx = *(int*)(speech + 0x204);
        if(idx < 0 || idx >= count) idx = 0;
        BYTE *dlg = first + idx * 0x1B0;
        BYTE *head = *(BYTE**)dlg;
        if(!head) return 0;
        BYTE *nodePhrase = *(BYTE**)head;
        size_t used = 0;
        for(int n = 0; n < 12 && nodePhrase && nodePhrase != head; n++){
            wchar_t piece[192];
            if(nqReadWStr(nodePhrase + 16, piece, 192) > 0){
                size_t len = wcslen(piece);
                if(used && used + 1 < cap){ out[used++] = L' '; out[used] = 0; }
                if(used + len >= cap) len = cap - used - 1;
                wmemcpy(out + used, piece, len);
                used += len;
                out[used] = 0;
            }
            nodePhrase = *(BYTE**)nodePhrase;
        }
        return out[0] ? 1 : 0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        out[0] = 0;
        return 0;
    }
}

static volatile LONG g_nqSpeechCompleted;

static int nqTryCompleteSpeech(State *s, BYTE *player, unsigned type){
    if(!type) return 0;
    if(nqComplete(s, player, type)) return 1;
    if(type == NQ_HUNT) return nqComplete(s, player, NQ_BOSS);
    return 0;
}

static void trackWildNpc(State *s){
    if(retouch || g_wgMpClientBypass || !wildEnabled || nqFindSlot(s,NQ_WILD)<0 || s->wildQuest>=63)return;
    for(int i=0;i<WILD_COUNT;i++){
        WildSight sight=wildNearby[i];
        if(!sight.seen || sight.tamed || sight.dist>25 || (s->wildQuest&(1u<<i)))continue;
        if(!wildSave(s,s->wildQuest|(1u<<i)))return;
        wchar_t message[160];
        swprintf(message,160,L"[รอยเท้าทั้งหก] พบ%ls • %u/6%ls",wildBreeds[i].name,wildCount(s->wildQuest),
            s->wildQuest==63?L" • กลับไปคุยกับชาวบ้านเพื่อส่งงาน":L"");
        queueChat(message,.5f,1.f,.84f);
        report("NPC tracks mask",s->wildQuest);
    }
}
static void jobEvent(State *s,unsigned t){
    if(!villageJob(t) || retouch || g_wgMpClientBypass || nqFindSlot(s,t)<0 ||
       s->jobProgress>=jobGoal(t) || strcmp(s->npcWorldId,g_activeWorldId))return;
    s->jobProgress++;
    saveNpcQuests(s);
    wchar_t msg[150];swprintf(msg,150,L"[%ls] %u/%u%ls",nqTitleFor(t),s->jobProgress,jobGoal(t),
        s->jobProgress==jobGoal(t)?L" • กลับไปคุยกับชาวบ้าน":L"");
    queueChat(msg,.5f,1.f,.85f);
}
static void castleAdvance(State *s,int forge,int boss){
    if(!s->castle || s->castle>=6 || retouch || g_wgMpClientBypass ||
       strcmp(s->npcWorldId,g_activeWorldId) || nqFindSlot(s,NQ_CASTLE)<0)return;
    if(forge){
        if(s->castle!=4 || !s->nearSmith)return;
        playStory(2);
    }else if(s->castle<=3){
        if(!s->isNight)return;
    }else if(s->castle!=5 || !boss)return;
    ++s->castle;
    saveNpcQuests(s);
    wchar_t msg[170];
    if(s->castle<=3)swprintf(msg,170,L"[คำสาปปราสาทร้าง] เศษระฆัง %u/3",s->castle-1);
    else swprintf(msg,170,L"[คำสาปปราสาทร้าง] %ls",castleGoal(s->castle));
    queueChat(msg,1.f,.83f,.45f);
    report("castle stage",s->castle);
}
static void villageKill(State *s,int kind,int boss){
    if(kind!=HOSTILE)return;
    castleAdvance(s,0,boss);
    if(s->isNight)jobEvent(s,NQ_WATCH);
    if(boss)jobEvent(s,NQ_WARDEN);
}
static void wildVillager(State *s,BYTE *p){
    if(retouch || g_wgMpClientBypass || !p || s->npcOfferPending)return;
    if(s->castle==6){nqComplete(s,p,NQ_CASTLE);return;}
    unsigned current=activeJob(s);
    if(current && s->jobProgress>=jobGoal(current)){nqComplete(s,p,current);return;}
    if(nqFindSlot(s,NQ_WILD)>=0 && s->wildQuest==63){nqComplete(s,p,NQ_WILD);return;}
    if(s->npcQuestCount>=NQ_MAX)return;
    if(!s->castle && !s->castleLater){
        queueChat(L"[ชาวบ้าน] หอระฆังพังไปสิบปีแล้ว แต่เมื่อคืนข้าได้ยินมันเรียกชื่อลูกชายข้า",1,.8f,.45f);
        nqOffer(s,NQ_CASTLE);return;
    }
    s->castleLater=0;
    for(unsigned j=0;j<4;j++){
        unsigned t=NQ_WILD+(s->jobNext+j)%4;
        if(t==NQ_WILD){
            if(!wildEnabled || s->wildQuest>=64 || nqFindSlot(s,t)>=0)continue;
            queueChat(L"[ชาวบ้าน] เมื่อคืนข้าเห็นสัตว์เดินคู่กัน แต่รอยเท้าไม่เหมือนกันเลย เจ้าช่วยตามดูได้ไหม",1,.9f,.6f);
        }else{
            if(current || (s->jobDone & (1u<<(t-NQ_WATCH))))continue;
            queueChat(jobLine(t),1,.9f,.6f);
        }
        nqOffer(s,t);return;
    }
}
static void nqPollSpeech(State *s, BYTE *game, BYTE *player){
    if(!s || !game || retouch) return;
    if(strcmp(s->npcWorldId, g_activeWorldId) != 0) loadNpcQuests(s);
    wchar_t text[256];
    if(!nqReadSpeechText(game, text, 256)){g_nqLastSpeech[0]=0;return;}
    if(!wcscmp(text, g_nqLastSpeech)) return;
    wcsncpy(g_nqLastSpeech, text, 255);
    g_nqLastSpeech[255] = 0;
    unsigned done = nqClassifyComplete(text);
    if(done){
        if(nqTryCompleteSpeech(s, player, done))
            InterlockedExchange(&g_nqSpeechCompleted, 1);
        return;
    }
    unsigned offer = nqClassifySpeech(text);
    if(offer) nqOffer(s, offer);
    else if(!g_nqSoundNew && !g_nqSoundDone)wildVillager(s,player);
}

static void nqPollSounds(State *s, BYTE *player){
    if(!s || !player || retouch) return;
    if(InterlockedExchange(&g_nqSoundNew, 0) && (!s->npcOfferPending || s->npcOfferType>=NQ_WILD))
        nqOffer(s, NQ_MAP);
    if(InterlockedExchange(&g_nqSoundDone, 0)){
        if(InterlockedExchange(&g_nqSpeechCompleted, 0)) return;
        nqComplete(s, player, NQ_MAP);
    } else {
        InterlockedExchange(&g_nqSpeechCompleted, 0);
    }
}

static void hookPlaySfx(void *game, unsigned sfx, void *pos, float vol, float speed, char unk){
    typedef void (*Fn)(void*, unsigned, void*, float, float, char);
    if(!InterlockedCompareExchange(&g_nqSelfSfx, 0, 0)){
        if(sfx == 0x21) InterlockedExchange(&g_nqSoundNew, 1);
        else if(sfx == 0x1F) InterlockedExchange(&g_nqSoundDone, 1);
    }
    if(g_origPlaySfx) ((Fn)g_origPlaySfx)(game, sfx, pos, vol, speed, unk);
}

static void installNpcQuestHooks(void){
    if(!g_isGameExe || !g_gameBase || retouch) return;
    wgInstallHook(g_gameBase + 0x0A0420, (void*)hookPlaySfx, &g_origPlaySfx, "npc quest sound hook");
}
