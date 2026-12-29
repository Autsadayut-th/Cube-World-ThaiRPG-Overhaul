#pragma once
// One shop-supplied jewel per weapon. No writes to the native item or stash.
typedef struct LegendView LegendView;
typedef struct { unsigned rolls,gem; } LegendSave;
typedef struct {
    wchar_t character[80],key[64];
    BYTE identity[29];
    LegendSave save;
    LegendView view;
} LegendHand;
static LegendHand legendHands[2];
static int legendEnabled;
static unsigned legendSerial;
static volatile LONG64 legendPending;
static const struct { const wchar_t *name; unsigned stat,pct; } legendGems[]={
    {L"ช่องว่าง",0,0},{L"ทับทิม • โจมตี",1,4},{L"ไพลิน • เวท",2,4},
    {L"บุษราคัม • คริ",5,2},{L"มรกต • ความเร็ว",6,3},{L"นิล • เกราะ",3,4}
};
static void legendKey(wchar_t key[64],const BYTE *it){
    // Region is rewritten by the shared stash. Spirits, padding and temper
    // rank may change independently. Encode the remaining fields verbatim.
    swprintf(key,64,L"Jewel45_%02X_%08X_%08X_%02X_%08X_%02X",
        it[0],*(const unsigned*)(it+4),*(const unsigned*)(it+8),it[20],
        *(const unsigned*)(it+24),it[28]);
}
static int legendSame(const BYTE *a,const BYTE *b){
    return a[0]==b[0] && !memcmp(a+4,b+4,8) && a[20]==b[20] && !memcmp(a+24,b+24,5);
}
static int legendUnique(const BYTE *p,int slot,const BYTE *it){
    int other=slot==5?6:5;
    if(!g_stashLoaded || legendSame(it,p+0x278+(other+1)*0xa0))return 0;
    for(int j=0;j<STASH_SLOTS;j++)
        if(g_stash.slots[j].used && legendSame(it,g_stash.slots[j].item))return 0;
    __try {
        const MsvcVec *tabs=(const MsvcVec*)(p+0x9f0);
        uintptr_t a=(uintptr_t)tabs->first,b=(uintptr_t)tabs->last;
        if(!a || b<=a || b>(uintptr_t)tabs->end || (b-a)%sizeof(MsvcVec) || b-a>16*sizeof(MsvcVec))return 0;
        const MsvcVec *bag=(const MsvcVec*)tabs->first;
        a=(uintptr_t)bag->first;b=(uintptr_t)bag->last;
        if((!a && b) || b<a || b>(uintptr_t)bag->end || (b-a)%0xa4 || b-a>1024*0xa4)return 0;
        for(size_t i=0;i<(b-a)/0xa4;i++){
            const BYTE *stack=bag->first+i*0xa4;
            if(*(const int*)stack>0 && legendSame(it,stack+4))return 0;
        }
        return 1;
    }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static unsigned legendNext(const BYTE *it,LegendSave prev){
    // Keep the quoted roll stable across reopen/reload. Material families
    // use SDK values for wood, iron, steel and obsidian.
    static const unsigned pool[][4]={{1,2,3,4},{2,3,4,5},{1,3,4,5}};
    unsigned mat=it[28],family=mat==2?1:(mat==1 || mat==4 || mat==5)?2:0;
    unsigned x=*(const unsigned*)(it+8) ^ (*(const unsigned*)(it+4)*2654435761u)
        ^ ((prev.rolls+1)*2246822519u);
    x^=x>>16;x*=0x7feb352du;x^=x>>15;
    unsigned i=x%4;
    return pool[family][i]==prev.gem?pool[family][(i+1+x/4%3)%4]:pool[family][i];
}
static void legendRefresh(State *s,BYTE *p,int slot){
    LegendHand *h=&legendHands[slot-5];
    LegendView *v=&s->forge[slot].legend;
    const BYTE *it=p+0x278+(slot+1)*0xa0;
    *v=(LegendView){0};
    if(!legendEnabled || retouch || g_wgMpClientBypass || inventoryCoversMap ||
       !s->key[0] || !file[0] || it[0]!=3 || it[20]>6){
        *h=(LegendHand){0};return;
    }
    wchar_t key[64];legendKey(key,it);
    if(wcscmp(h->key,key) || wcscmp(h->character,s->key)){
        *h=(LegendHand){0};wcscpy(h->key,key);wcscpy(h->character,s->key);
        memcpy(h->identity,it,sizeof h->identity);
        wchar_t check[4];
        GetPrivateProfileStringW(s->key,key,L"-",check,4,file);
        if(wcscmp(check,L"-") && (!GetPrivateProfileStructW(s->key,key,&h->save,sizeof h->save,file)
           || !h->save.gem || h->save.gem>=6 || !h->save.rolls || h->save.rolls==UINT_MAX))
            h->view.blocked=2;
    }
    if(h->view.blocked==2){v->blocked=2;return;}
    if(!legendUnique(p,slot,it)){
        h->view=(LegendView){.blocked=1};*v=h->view;return;
    }
    if(!h->view.token){
        if(!++legendSerial)++legendSerial;
        h->view=(LegendView){legendSerial,h->save.gem,legendNext(it,h->save),h->save.gem?150:300,0};
    }
    *v=h->view;
    // Two guild stones act as a catalyst. Never debit a second save record.
    v->setReady=s->forge[slot].rank==10 && !s->forge[slot].cracked &&
                s->stats.bosses && lwAvailable() && lw.book.stones>=2;
}
static int legendPair(const State *s,int previewSlot){
    const LegendView *l=&s->forge[5].legend,*r=&s->forge[6].legend;
    unsigned a=previewSlot==5?l->next:l->gem,b=previewSlot==6?r->next:r->gem;
    return l->setReady && r->setReady && a && b && a!=b;
}
static int legendBuy(State *s,BYTE *p,int slot,unsigned token){
    if(!token || !forgeHand(slot) || !p || p!=s->player || !s->nearSmith ||
       opened!=PANEL_FORGE || !legendEnabled || retouch || g_wgMpClientBypass || inventoryCoversMap)return 0;
    legendRefresh(s,p,slot);
    LegendHand *h=&legendHands[slot-5];
    int *gold=(int*)(p+0xaac);
    if(h->view.token!=token || *gold<(int)h->view.price)return 0;
    LegendSave next={h->save.rolls+1,h->view.next};
    if(!WritePrivateProfileStructW(h->character,h->key,&next,sizeof next,file))return 0;
    s->gold=(*gold-=(int)h->view.price);
    h->save=next;h->view=(LegendView){0};
    legendRefresh(s,p,slot);
    return 1;
}
static void legendTick(State *s,BYTE *p,int force){
    static ULONGLONG due;
    uint64_t req=InterlockedExchange64(&legendPending,0);
    if(!legendEnabled || !p)return;
    ULONGLONG now=GetTickCount64();
    if(!force && !req && now<due)return;
    due=now+250;
    for(int j=5;j<=6;j++)legendRefresh(s,p,j);
    if(req){
        int ok=legendBuy(s,p,(int)(req&255),(unsigned)(req>>32));
        queueChat(ok?L"[ช่าง] ฝังอัญมณีแล้ว":L"[ช่าง] ยกเลิกการฝัง • ไม่เสียทอง",1,.8f,.4f);
    }
}
static unsigned legendBonus(const State *s,const BYTE *p,int stat){
    if(!legendEnabled || retouch || g_wgMpClientBypass || inventoryCoversMap || s->player!=p)return 0;
    if(stat==4 && legendPair(s,-1) && lwAvailable() && lw.book.stones>=2){
        for(int j=5;j<=6;j++){
            const LegendHand *h=&legendHands[j-5];
            if(!h->view.token || h->view.token!=s->forge[j].legend.token || wcscmp(s->key,h->character) ||
               !legendSame(h->identity,p+0x278+(j+1)*0xa0))return 0;
        }
        return 200;
    }
    // One active socket, right hand first. Check live item before using a cached view.
    for(int j=6;j>=5;j--){
        const LegendHand *h=&legendHands[j-5];
        unsigned g=s->forge[j].legend.gem;
        if(!g || g>=6 || !h->view.token || h->view.token!=s->forge[j].legend.token)continue;
        if(!legendSame(h->identity,p+0x278+(j+1)*0xa0) || wcscmp(s->key,h->character))continue;
        return legendGems[g].stat==(unsigned)stat?100*legendGems[g].pct:0;
    }
    return 0;
}
