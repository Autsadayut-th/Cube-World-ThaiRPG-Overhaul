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
    NQ_MAX    = 6
};

static volatile LONG g_nqSoundNew, g_nqSoundDone;
static wchar_t g_nqLastSpeech[256];
static ULONGLONG g_nqLastCompleteMs;
static unsigned g_nqLastCompleteType;

static int nqContains(const wchar_t *hay, const wchar_t *needle){
    return (hay && needle && wcsstr(hay, needle)) ? 1 : 0;
}

static const wchar_t *nqTitleFor(unsigned type){
    switch(type){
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

static void saveNpcQuests(const State *s){
    if(!s || !s->key[0]) return;
    wchar_t key[80], buf[256];
    nqIniKey(key, 80);
    int n = swprintf(buf, 256, L"%u,%u,%u", s->npcQuestCount, s->npcQuestsDone, s->npcOfferPending ? s->npcOfferType : 0);
    for(unsigned i = 0; i < s->npcQuestCount && i < NQ_MAX && n > 0 && n < 240; i++)
        n += swprintf(buf + n, 256 - n, L",%u,%u", s->npcQuestType[i], s->npcQuestStatus[i]);
    WritePrivateProfileStringW(s->key, key, buf, file);
}

static void loadNpcQuests(State *s){
    if(!s) return;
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
    GetPrivateProfileStringW(s->key, key, L"", buf, 256, file);
    unsigned count = 0, done = 0, offer = 0;
    int got = swscanf(buf, L"%u,%u,%u", &count, &done, &offer);
    if(got < 2) return;
    s->npcQuestsDone = done;
    if(offer){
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
        if(type && status == 1){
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
    queueChat(msg, 0.45f, 0.92f, 1.0f);
    queueSound(SFX_QUEST_COMPLETE);
    report("npc quest accepted", s->npcQuestType[slot]);
    return 1;
}

static void nqDecline(State *s){
    if(!s || !s->npcOfferPending) return;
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
    unsigned doneType = s->npcQuestType[slot];
    unsigned rewardExp = nqRewardExp(s, doneType);
    unsigned rewardGold = 40u + s->level * 4u + s->zoneRing * 15u;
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

static void nqPollSpeech(State *s, BYTE *game, BYTE *player){
    if(!s || !game || retouch) return;
    if(strcmp(s->npcWorldId, g_activeWorldId) != 0) loadNpcQuests(s);
    wchar_t text[256];
    if(!nqReadSpeechText(game, text, 256)) return;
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
}

static void nqPollSounds(State *s, BYTE *player){
    if(!s || !player || retouch) return;
    if(InterlockedExchange(&g_nqSoundNew, 0) && !s->npcOfferPending)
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
